// glut_shim.cpp: the GLUT subset the SuperBible demos use, on GLFW (built with
// SB4_GLUT=glfw). One window, freeglut's callback semantics, and the menus as a
// Dear ImGui pop-up on the attached mouse button. GLFW chooses the window
// system: native Wayland when the session is Wayland, else X11; Windows and
// macOS natively. SB4_GLFW_PLATFORM=x11 or wayland overrides the choice.
//
// The loop, once glutMainLoop starts: wait for events (or until the next timer
// is due), fire due timers, run the idle callback, and call the display
// callback when a redisplay is pending. The window is always double-buffered:
// a GLUT_SINGLE demo draws and flushes, and the shim swaps after its display
// callback returns (a single-buffered window may never show on Wayland).

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <GL/glut.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "imgui.h"
#include "imgui_impl_opengl2.h"

namespace {

struct Timer {
  double due{0.0};
  void (*callback)(int){nullptr};
  int value{0};
};

// An entry of a GLUT menu: a value passed to the menu's callback, or, when
// submenu is not 0, the id of a menu that opens beside it.
struct MenuItem {
  std::string label{};
  int value{0};
  int submenu{0};
};

struct Menu {
  void (*callback)(int){nullptr};
  std::vector<MenuItem> items{};
};

constexpr int kButtonCount{3};

struct Shim {
  unsigned int display_mode{GLUT_RGB | GLUT_SINGLE};
  int initial_width{300};
  int initial_height{300};
  int initial_x{-1};
  int initial_y{-1};
  GLFWwindow* window{nullptr};
  double start_time{0.0};
  bool redisplay{false};
  bool leave{false};
  int close_action{GLUT_ACTION_EXIT};
  // The modifier bits for glutGetModifiers, valid inside an input callback.
  int modifiers{0};
  // The cursor, in framebuffer pixels from the window's top left corner.
  int cursor_x{0};
  int cursor_y{0};
  bool buttons_down[kButtonCount]{false, false, false};

  void (*display)(void){nullptr};
  void (*reshape)(int, int){nullptr};
  void (*keyboard)(unsigned char, int, int){nullptr};
  void (*keyboard_up)(unsigned char, int, int){nullptr};
  void (*special)(int, int, int){nullptr};
  void (*special_up)(int, int, int){nullptr};
  void (*mouse)(int, int, int, int){nullptr};
  void (*motion)(int, int){nullptr};
  void (*passive_motion)(int, int){nullptr};
  void (*wheel)(int, int, int, int){nullptr};
  void (*idle)(void){nullptr};

  std::vector<Timer> timers{};
  // The character each held GLFW key produced, for glutKeyboardUpFunc.
  std::map<int, unsigned char> key_characters{};
  int last_pressed_key{GLFW_KEY_UNKNOWN};

  // Menus: ids are indexes + 1; 0 means none.
  std::vector<Menu> menus{};
  int current_menu{0};
  int attached_menus[kButtonCount]{0, 0, 0};
  // The open pop-up: the menu shown, whether ImGui still has to open it, the
  // pointer state fed to ImGui, and the entry chosen (run after display).
  ImGuiContext* imgui{nullptr};
  GLuint font_texture{0};
  int open_menu{0};
  bool open_requested{false};
  bool close_requested{false};
  int opening_button{-1};
  bool menu_mouse_down{false};
  bool menu_mouse_release_pending{false};
  double last_menu_frame{0.0};
  int chosen_menu{0};
  int chosen_value{0};
};

Shim shim{};

[[noreturn]] void fatal(const char* message) {
  std::fprintf(stderr, "glut shim: %s\n", message);
  std::exit(EXIT_FAILURE);
}

void report_glfw_error(int code, const char* description) {
  std::fprintf(stderr, "glut shim: GLFW error 0x%x: %s\n", code, description);
}

// The ratio of framebuffer pixels to window coordinates (2 on a Retina
// display, 1 elsewhere), so reshape, the mouse and the menu all use pixels.
double framebuffer_scale() {
  int window_width{0};
  int window_height{0};
  int framebuffer_width{0};
  int framebuffer_height{0};
  glfwGetWindowSize(shim.window, &window_width, &window_height);
  glfwGetFramebufferSize(shim.window, &framebuffer_width, &framebuffer_height);
  return window_width > 0
             ? static_cast<double>(framebuffer_width) / window_width
             : 1.0;
}

int glut_modifiers(int glfw_mods) {
  return ((glfw_mods & GLFW_MOD_SHIFT) != 0 ? GLUT_ACTIVE_SHIFT : 0) |
         ((glfw_mods & GLFW_MOD_CONTROL) != 0 ? GLUT_ACTIVE_CTRL : 0) |
         ((glfw_mods & GLFW_MOD_ALT) != 0 ? GLUT_ACTIVE_ALT : 0);
}

Menu* menu_by_id(int id) {
  return id >= 1 && id <= static_cast<int>(shim.menus.size())
             ? &shim.menus[id - 1]
             : nullptr;
}

// ---- The menu pop-up -------------------------------------------------------

void create_menu_context() {
  ImGuiContext* const previous{ImGui::GetCurrentContext()};
  shim.imgui = ImGui::CreateContext();
  ImGui::SetCurrentContext(shim.imgui);
  ImGuiIO& io{ImGui::GetIO()};
  io.IniFilename = nullptr;
  io.FontGlobalScale = static_cast<float>(framebuffer_scale());
  unsigned char* pixels{nullptr};
  int width{0};
  int height{0};
  io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

  GLint last_texture{0};
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &last_texture);
  GLint last_unpack_buffer{0};
  if (GLAD_GL_VERSION_2_1) {
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &last_unpack_buffer);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
  }
  glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glGenTextures(1, &shim.font_texture);
  glBindTexture(GL_TEXTURE_2D, shim.font_texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D,
               0,
               GL_RGBA,
               width,
               height,
               0,
               GL_RGBA,
               GL_UNSIGNED_BYTE,
               pixels);
  glPopClientAttrib();
  if (GLAD_GL_VERSION_2_1) {
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,
                 static_cast<GLuint>(last_unpack_buffer));
  }
  glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(last_texture));
  io.Fonts->TexID = reinterpret_cast<ImTextureID>(
      static_cast<std::intptr_t>(shim.font_texture));
  ImGui::SetCurrentContext(previous);
}

// Draws the entries of a menu; a sub-menu opens beside its entry. Records the
// entry chosen, whose callback runs after the display callback returns.
void draw_menu_items(int menu_id, int depth) {
  const Menu* const menu{menu_by_id(menu_id)};
  if (menu == nullptr || depth > 8) {  // a menu that contains itself stops here
    return;
  }
  for (std::size_t index{0}; index < menu->items.size(); ++index) {
    const MenuItem& item{menu->items[index]};
    ImGui::PushID(static_cast<int>(index));
    if (item.submenu != 0) {
      if (ImGui::BeginMenu(item.label.c_str())) {
        draw_menu_items(item.submenu, depth + 1);
        ImGui::EndMenu();
      }
    } else if (ImGui::MenuItem(item.label.c_str())) {
      shim.chosen_menu = menu_id;
      shim.chosen_value = item.value;
    }
    ImGui::PopID();
  }
}

// Renders ImGui's draw data over whatever the demo left bound: no shader, no
// framebuffer object, no buffer objects, texture unit 0 with no texture
// generation, and every other piece of state restored afterwards.
void render_menu(ImDrawData* draw_data) {
  GLint program{0};
  if (GLAD_GL_VERSION_2_0) {
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    glUseProgram(0);
  }
  GLint framebuffer{0};
  if (GLAD_GL_EXT_framebuffer_object) {
    glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &framebuffer);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
  }
  GLint array_buffer{0};
  GLint element_buffer{0};
  if (GLAD_GL_VERSION_1_5) {
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &array_buffer);
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &element_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  }
  GLint active_texture{GL_TEXTURE0};
  GLint client_active_texture{GL_TEXTURE0};
  if (GLAD_GL_VERSION_1_3) {
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active_texture);
    glGetIntegerv(GL_CLIENT_ACTIVE_TEXTURE, &client_active_texture);
    glActiveTexture(GL_TEXTURE0);
    glClientActiveTexture(GL_TEXTURE0);
  }
  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
  glDisable(GL_TEXTURE_GEN_S);
  glDisable(GL_TEXTURE_GEN_T);
  glDisable(GL_TEXTURE_GEN_R);
  glDisable(GL_TEXTURE_GEN_Q);
  glDisable(GL_TEXTURE_1D);
  if (GLAD_GL_VERSION_1_3) {
    glDisable(GL_TEXTURE_3D);
    glDisable(GL_TEXTURE_CUBE_MAP);
  }
  glDisable(GL_FOG);
  glDisable(GL_ALPHA_TEST);
  glDisable(GL_STENCIL_TEST);
  glDisableClientState(GL_NORMAL_ARRAY);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glDrawBuffer(GL_BACK);
  glMatrixMode(GL_TEXTURE);
  glPushMatrix();
  glLoadIdentity();

  ImGui_ImplOpenGL2_RenderDrawData(draw_data);

  glMatrixMode(GL_TEXTURE);
  glPopMatrix();
  glPopClientAttrib();
  glPopAttrib();
  if (GLAD_GL_VERSION_1_3) {
    glActiveTexture(static_cast<GLenum>(active_texture));
    glClientActiveTexture(static_cast<GLenum>(client_active_texture));
  }
  if (GLAD_GL_VERSION_1_5) {
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(array_buffer));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLuint>(element_buffer));
  }
  if (GLAD_GL_EXT_framebuffer_object) {
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, static_cast<GLuint>(framebuffer));
  }
  if (GLAD_GL_VERSION_2_0) {
    glUseProgram(static_cast<GLuint>(program));
  }
}

// One ImGui frame of the open pop-up, drawn into the back buffer just before a
// swap. Closing the pop-up (a click outside it, a chosen entry) ends the
// frames and asks for one more redisplay to clear it away.
void draw_open_menu() {
  if (shim.open_menu == 0) {
    return;
  }
  if (shim.imgui == nullptr) {
    create_menu_context();
  }
  ImGuiContext* const previous{ImGui::GetCurrentContext()};
  ImGui::SetCurrentContext(shim.imgui);
  ImGuiIO& io{ImGui::GetIO()};
  int framebuffer_width{0};
  int framebuffer_height{0};
  glfwGetFramebufferSize(shim.window, &framebuffer_width, &framebuffer_height);
  io.DisplaySize = ImVec2(static_cast<float>(framebuffer_width),
                          static_cast<float>(framebuffer_height));
  const double now{glfwGetTime()};
  io.DeltaTime = shim.last_menu_frame > 0.0 && now > shim.last_menu_frame
                     ? static_cast<float>(now - shim.last_menu_frame)
                     : 1.0f / 60.0f;
  shim.last_menu_frame = now;
  io.MousePos = ImVec2(static_cast<float>(shim.cursor_x),
                       static_cast<float>(shim.cursor_y));
  io.MouseDown[0] = shim.menu_mouse_down;
  if (shim.menu_mouse_release_pending) {
    shim.menu_mouse_down = false;
    shim.menu_mouse_release_pending = false;
  }

  ImGui::NewFrame();
  if (shim.open_requested) {
    ImGui::OpenPopup("glut menu");
    shim.open_requested = false;
  }
  if (ImGui::BeginPopup("glut menu")) {
    draw_menu_items(shim.open_menu, 0);
    if (shim.close_requested) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  } else {
    shim.open_menu = 0;
    shim.close_requested = false;
    shim.redisplay = true;
  }
  ImGui::Render();
  render_menu(ImGui::GetDrawData());
  ImGui::SetCurrentContext(previous);
}

void open_menu(int button) {
  shim.open_menu = shim.attached_menus[button];
  shim.open_requested = true;
  shim.close_requested = false;
  shim.opening_button = button;
  shim.menu_mouse_down = false;
  shim.menu_mouse_release_pending = false;
  shim.last_menu_frame = 0.0;
  shim.redisplay = true;
}

void run_chosen_menu_entry() {
  if (shim.chosen_menu == 0) {
    return;
  }
  const int menu_id{shim.chosen_menu};
  shim.chosen_menu = 0;
  const Menu* const menu{menu_by_id(menu_id)};
  if (menu != nullptr && menu->callback != nullptr) {
    // GLUT makes the menu whose entry was chosen current while its callback
    // runs, so the callback's glutChangeToMenuEntry edits that menu.
    shim.current_menu = menu_id;
    menu->callback(shim.chosen_value);
  }
}

// ---- Input -----------------------------------------------------------------

int glut_special_key(int key) {
  switch (key) {
    case GLFW_KEY_F1:
      return GLUT_KEY_F1;
    case GLFW_KEY_F2:
      return GLUT_KEY_F2;
    case GLFW_KEY_F3:
      return GLUT_KEY_F3;
    case GLFW_KEY_F4:
      return GLUT_KEY_F4;
    case GLFW_KEY_F5:
      return GLUT_KEY_F5;
    case GLFW_KEY_F6:
      return GLUT_KEY_F6;
    case GLFW_KEY_F7:
      return GLUT_KEY_F7;
    case GLFW_KEY_F8:
      return GLUT_KEY_F8;
    case GLFW_KEY_F9:
      return GLUT_KEY_F9;
    case GLFW_KEY_F10:
      return GLUT_KEY_F10;
    case GLFW_KEY_F11:
      return GLUT_KEY_F11;
    case GLFW_KEY_F12:
      return GLUT_KEY_F12;
    case GLFW_KEY_LEFT:
      return GLUT_KEY_LEFT;
    case GLFW_KEY_UP:
      return GLUT_KEY_UP;
    case GLFW_KEY_RIGHT:
      return GLUT_KEY_RIGHT;
    case GLFW_KEY_DOWN:
      return GLUT_KEY_DOWN;
    case GLFW_KEY_PAGE_UP:
      return GLUT_KEY_PAGE_UP;
    case GLFW_KEY_PAGE_DOWN:
      return GLUT_KEY_PAGE_DOWN;
    case GLFW_KEY_HOME:
      return GLUT_KEY_HOME;
    case GLFW_KEY_END:
      return GLUT_KEY_END;
    case GLFW_KEY_INSERT:
      return GLUT_KEY_INSERT;
    case GLFW_KEY_NUM_LOCK:
      return GLUT_KEY_NUM_LOCK;
    case GLFW_KEY_LEFT_SHIFT:
      return GLUT_KEY_SHIFT_L;
    case GLFW_KEY_RIGHT_SHIFT:
      return GLUT_KEY_SHIFT_R;
    case GLFW_KEY_LEFT_CONTROL:
      return GLUT_KEY_CTRL_L;
    case GLFW_KEY_RIGHT_CONTROL:
      return GLUT_KEY_CTRL_R;
    case GLFW_KEY_LEFT_ALT:
      return GLUT_KEY_ALT_L;
    case GLFW_KEY_RIGHT_ALT:
      return GLUT_KEY_ALT_R;
    default:
      return -1;  // not a GLUT special key
  }
}

// The character GLUT's keyboard callback gets for a key that GLFW reports
// with no text: the control characters, and Ctrl+letter as its control code.
int glut_control_character(int key, int mods) {
  switch (key) {
    case GLFW_KEY_ESCAPE:
      return 27;
    case GLFW_KEY_ENTER:
    case GLFW_KEY_KP_ENTER:
      return 13;
    case GLFW_KEY_BACKSPACE:
      return 8;
    case GLFW_KEY_TAB:
      return 9;
    case GLFW_KEY_DELETE:
      return 127;
    default:
      if ((mods & GLFW_MOD_CONTROL) != 0 && key >= GLFW_KEY_A &&
          key <= GLFW_KEY_Z) {
        return key - GLFW_KEY_A + 1;
      }
      return -1;  // GLFW's character callback reports it, or GLUT ignores it
  }
}

void on_key(GLFWwindow* /*window*/,
            int key,
            int /*scancode*/,
            int action,
            int mods) {
  shim.modifiers = glut_modifiers(mods);
  if (shim.open_menu != 0) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
      shim.close_requested = true;
      shim.redisplay = true;
    }
    return;
  }
  const bool down{action == GLFW_PRESS || action == GLFW_REPEAT};
  if (const int special{glut_special_key(key)}; special >= 0) {
    if (down && shim.special != nullptr) {
      shim.special(special, shim.cursor_x, shim.cursor_y);
    } else if (action == GLFW_RELEASE && shim.special_up != nullptr) {
      shim.special_up(special, shim.cursor_x, shim.cursor_y);
    }
    return;
  }
  if (down) {
    shim.last_pressed_key = key;
    if (const int control{glut_control_character(key, mods)}; control >= 0) {
      shim.key_characters[key] = static_cast<unsigned char>(control);
      if (shim.keyboard != nullptr) {
        shim.keyboard(static_cast<unsigned char>(control),
                      shim.cursor_x,
                      shim.cursor_y);
      }
    }
    return;
  }
  if (const auto held{shim.key_characters.find(key)};
      held != shim.key_characters.end()) {
    const unsigned char character{held->second};
    shim.key_characters.erase(held);
    if (shim.keyboard_up != nullptr) {
      shim.keyboard_up(character, shim.cursor_x, shim.cursor_y);
    }
  }
}

void on_character(GLFWwindow* /*window*/, unsigned int codepoint) {
  // GLUT's keyboard callback takes one byte: Latin-1 characters only.
  if (shim.open_menu != 0 || codepoint > 0xFF) {
    return;
  }
  const auto character{static_cast<unsigned char>(codepoint)};
  shim.key_characters[shim.last_pressed_key] = character;
  if (shim.keyboard != nullptr) {
    shim.keyboard(character, shim.cursor_x, shim.cursor_y);
  }
}

int glut_button(int glfw_button) {
  switch (glfw_button) {
    case GLFW_MOUSE_BUTTON_LEFT:
      return GLUT_LEFT_BUTTON;
    case GLFW_MOUSE_BUTTON_MIDDLE:
      return GLUT_MIDDLE_BUTTON;
    case GLFW_MOUSE_BUTTON_RIGHT:
      return GLUT_RIGHT_BUTTON;
    default:
      return -1;  // GLUT has no other buttons (the wheel is separate)
  }
}

void on_mouse_button(GLFWwindow* /*window*/,
                     int glfw_button,
                     int action,
                     int mods) {
  const int button{glut_button(glfw_button)};
  if (button < 0) {
    return;
  }
  shim.modifiers = glut_modifiers(mods);
  const bool pressed{action == GLFW_PRESS};
  shim.buttons_down[button] = pressed;
  if (shim.open_menu != 0) {
    // Any button works the open pop-up; the release of the press that opened
    // it is not a click on an entry.
    if (!pressed && button == shim.opening_button) {
      shim.opening_button = -1;
    } else if (pressed) {
      shim.menu_mouse_down = true;
      shim.menu_mouse_release_pending = false;
    } else {
      shim.menu_mouse_release_pending = true;
    }
    shim.redisplay = true;
    return;
  }
  if (pressed && shim.attached_menus[button] != 0) {
    open_menu(button);
    return;
  }
  if (shim.mouse != nullptr) {
    shim.mouse(button,
               pressed ? GLUT_DOWN : GLUT_UP,
               shim.cursor_x,
               shim.cursor_y);
  }
}

void on_cursor(GLFWwindow* /*window*/, double x, double y) {
  const double scale{framebuffer_scale()};
  shim.cursor_x = static_cast<int>(std::lround(x * scale));
  shim.cursor_y = static_cast<int>(std::lround(y * scale));
  if (shim.open_menu != 0) {
    shim.redisplay = true;
    return;
  }
  const bool dragging{shim.buttons_down[0] || shim.buttons_down[1] ||
                      shim.buttons_down[2]};
  if (dragging && shim.motion != nullptr) {
    shim.motion(shim.cursor_x, shim.cursor_y);
  } else if (!dragging && shim.passive_motion != nullptr) {
    shim.passive_motion(shim.cursor_x, shim.cursor_y);
  }
}

// One callback per wheel notch, as freeglut does; with no wheel callback,
// freeglut reports a notch as a press and release of button 3 (up) or 4 (down).
void on_scroll(GLFWwindow* /*window*/, double /*x_offset*/, double y_offset) {
  if (shim.open_menu != 0) {
    return;
  }
  const int direction{y_offset > 0.0 ? 1 : -1};
  const long notches{std::max(1L, std::lround(std::fabs(y_offset)))};
  for (long notch{0}; notch < notches; ++notch) {
    if (shim.wheel != nullptr) {
      shim.wheel(0, direction, shim.cursor_x, shim.cursor_y);
    } else if (shim.mouse != nullptr) {
      const int button{direction > 0 ? 3 : 4};
      shim.mouse(button, GLUT_DOWN, shim.cursor_x, shim.cursor_y);
      shim.mouse(button, GLUT_UP, shim.cursor_x, shim.cursor_y);
    }
  }
}

void reshape_to_framebuffer() {
  int width{0};
  int height{0};
  glfwGetFramebufferSize(shim.window, &width, &height);
  if (shim.reshape != nullptr) {
    shim.reshape(width, height);
  } else {
    glViewport(0, 0, width, height);  // GLUT's default reshape
  }
  shim.redisplay = true;
}

void on_framebuffer_size(GLFWwindow* /*window*/,
                         int /*width*/,
                         int /*height*/) {
  reshape_to_framebuffer();
}

void on_refresh(GLFWwindow* /*window*/) { shim.redisplay = true; }

// ---- The loop
// ----------------------------------------------------------------

void wait_for_events() {
  if (shim.idle != nullptr || shim.redisplay || shim.open_menu != 0 ||
      shim.chosen_menu != 0) {
    glfwPollEvents();
    return;
  }
  if (shim.timers.empty()) {
    glfwWaitEvents();
    return;
  }
  double next_due{shim.timers.front().due};
  for (const Timer& timer : shim.timers) {
    next_due = std::min(next_due, timer.due);
  }
  const double wait{next_due - glfwGetTime()};
  if (wait > 0.0) {
    glfwWaitEventsTimeout(wait);
  } else {
    glfwPollEvents();
  }
}

// Fires every timer that is due, earliest first. A callback may register new
// timers (most re-arm themselves); those wait for the next pass.
void fire_due_timers() {
  const double now{glfwGetTime()};
  std::vector<Timer> due{};
  std::vector<Timer> waiting{};
  for (const Timer& timer : shim.timers) {
    (timer.due <= now ? due : waiting).push_back(timer);
  }
  if (due.empty()) {
    return;
  }
  shim.timers = waiting;
  std::stable_sort(due.begin(), due.end(), [](const Timer& a, const Timer& b) {
    return a.due < b.due;
  });
  for (const Timer& timer : due) {
    timer.callback(timer.value);
  }
}

void present_single_buffered() {
  draw_open_menu();
  glfwSwapBuffers(shim.window);
}

}  // namespace

// ---- The GLUT API
// ------------------------------------------------------------

extern "C" {

void glutInit(int* /*argc*/, char** /*argv*/) {
  glfwSetErrorCallback(report_glfw_error);
#if GLFW_VERSION_MAJOR > 3 || \
    (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
  if (const char* const platform{std::getenv("SB4_GLFW_PLATFORM")};
      platform != nullptr) {
    if (std::strcmp(platform, "x11") == 0) {
      glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
    } else if (std::strcmp(platform, "wayland") == 0) {
      glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_WAYLAND);
    } else {
      std::fprintf(stderr,
                   "glut shim: SB4_GLFW_PLATFORM=%s ignored (x11 or wayland)\n",
                   platform);
    }
  }
#endif
  if (glfwInit() == GLFW_FALSE) {
    fatal("glfwInit failed (no display?)");
  }
  shim.start_time = glfwGetTime();
}

void glutInitDisplayMode(unsigned int mode) { shim.display_mode = mode; }

void glutInitWindowSize(int width, int height) {
  shim.initial_width = width;
  shim.initial_height = height;
}

void glutInitWindowPosition(int x, int y) {
  shim.initial_x = x;
  shim.initial_y = y;
}

int glutCreateWindow(const char* title) {
  if (shim.window != nullptr) {
    fatal("one window only: glutCreateWindow was called twice");
  }
  glfwDefaultWindowHints();
  glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);
  glfwWindowHint(GLFW_DEPTH_BITS,
                 (shim.display_mode & GLUT_DEPTH) != 0 ? 24 : 0);
  glfwWindowHint(GLFW_STENCIL_BITS,
                 (shim.display_mode & GLUT_STENCIL) != 0 ? 8 : 0);
  // freeglut's default sample count is 4.
  glfwWindowHint(GLFW_SAMPLES,
                 (shim.display_mode & GLUT_MULTISAMPLE) != 0 ? 4 : 0);
  shim.window = glfwCreateWindow(shim.initial_width,
                                 shim.initial_height,
                                 title,
                                 nullptr,
                                 nullptr);
  if (shim.window == nullptr) {
    fatal("glfwCreateWindow failed");
  }
  glfwMakeContextCurrent(shim.window);
  if (gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)) == 0) {
    fatal("could not load the OpenGL entry points (glad)");
  }
#if GLFW_VERSION_MAJOR > 3 || \
    (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
  const bool can_place{glfwGetPlatform() != GLFW_PLATFORM_WAYLAND};
#else
  const bool can_place{true};
#endif
  if (shim.initial_x >= 0 && shim.initial_y >= 0 && can_place) {
    glfwSetWindowPos(shim.window, shim.initial_x, shim.initial_y);
  }
  glfwSetKeyCallback(shim.window, on_key);
  glfwSetCharCallback(shim.window, on_character);
  glfwSetMouseButtonCallback(shim.window, on_mouse_button);
  glfwSetCursorPosCallback(shim.window, on_cursor);
  glfwSetScrollCallback(shim.window, on_scroll);
  glfwSetFramebufferSizeCallback(shim.window, on_framebuffer_size);
  glfwSetWindowRefreshCallback(shim.window, on_refresh);
  return 1;
}

void glutMainLoop(void) {
  if (shim.window == nullptr) {
    fatal("glutMainLoop called with no window");
  }
  if (shim.display == nullptr) {
    fatal("no display callback registered for the window");
  }
  reshape_to_framebuffer();
  while (!shim.leave && glfwWindowShouldClose(shim.window) == GLFW_FALSE) {
    run_chosen_menu_entry();
    wait_for_events();
    fire_due_timers();
    if (shim.idle != nullptr) {
      shim.idle();
    }
    if (shim.redisplay || shim.open_menu != 0) {
      shim.redisplay = false;
      shim.display();
      if ((shim.display_mode & GLUT_DOUBLE) == 0) {
        present_single_buffered();
      }
    }
  }
  if (shim.close_action == GLUT_ACTION_EXIT) {
    glfwTerminate();
    std::exit(EXIT_SUCCESS);
  }
  shim.leave = false;
}

void glutLeaveMainLoop(void) { shim.leave = true; }

void glutSetOption(GLenum option, int value) {
  if (option == GLUT_ACTION_ON_WINDOW_CLOSE) {
    shim.close_action = value;
  } else {
    std::fprintf(stderr,
                 "glut shim: glutSetOption(0x%x) is not supported\n",
                 option);
  }
}

int glutGet(GLenum query) {
  switch (query) {
    case GLUT_ELAPSED_TIME:
      return static_cast<int>((glfwGetTime() - shim.start_time) * 1000.0);
    case GLUT_DISPLAY_MODE_POSSIBLE:
      // GLFW cannot ask before it creates the window, and an accumulation
      // buffer exists on few current drivers (none under Wayland's EGL): say no
      // to it.
      return (shim.display_mode & GLUT_ACCUM) != 0 ? 0 : 1;
    case GLUT_WINDOW_WIDTH:
    case GLUT_WINDOW_HEIGHT: {
      int width{0};
      int height{0};
      if (shim.window != nullptr) {
        glfwGetFramebufferSize(shim.window, &width, &height);
      }
      return query == GLUT_WINDOW_WIDTH ? width : height;
    }
    default:
      std::fprintf(stderr,
                   "glut shim: glutGet(0x%x) is not supported\n",
                   query);
      return -1;
  }
}

void glutPostRedisplay(void) { shim.redisplay = true; }

void glutSwapBuffers(void) {
  draw_open_menu();
  glfwSwapBuffers(shim.window);
}

void glutSetWindowTitle(const char* title) {
  if (shim.window != nullptr) {
    glfwSetWindowTitle(shim.window, title);
  }
}

void glutDisplayFunc(void (*callback)(void)) { shim.display = callback; }
void glutReshapeFunc(void (*callback)(int, int)) { shim.reshape = callback; }
void glutKeyboardFunc(void (*callback)(unsigned char, int, int)) {
  shim.keyboard = callback;
}
void glutKeyboardUpFunc(void (*callback)(unsigned char, int, int)) {
  shim.keyboard_up = callback;
}
void glutSpecialFunc(void (*callback)(int, int, int)) {
  shim.special = callback;
}
void glutSpecialUpFunc(void (*callback)(int, int, int)) {
  shim.special_up = callback;
}
void glutMouseFunc(void (*callback)(int, int, int, int)) {
  shim.mouse = callback;
}
void glutMotionFunc(void (*callback)(int, int)) { shim.motion = callback; }
void glutPassiveMotionFunc(void (*callback)(int, int)) {
  shim.passive_motion = callback;
}
void glutMouseWheelFunc(void (*callback)(int, int, int, int)) {
  shim.wheel = callback;
}
void glutIdleFunc(void (*callback)(void)) { shim.idle = callback; }

void glutTimerFunc(unsigned int milliseconds,
                   void (*callback)(int),
                   int value) {
  shim.timers.push_back(
      Timer{glfwGetTime() + milliseconds / 1000.0, callback, value});
}

int glutGetModifiers(void) { return shim.modifiers; }

int glutCreateMenu(void (*callback)(int)) {
  shim.menus.push_back(Menu{callback, {}});
  shim.current_menu = static_cast<int>(shim.menus.size());
  return shim.current_menu;
}

void glutSetMenu(int menu) {
  if (menu_by_id(menu) == nullptr) {
    std::fprintf(stderr, "glut shim: glutSetMenu(%d): no such menu\n", menu);
    return;
  }
  shim.current_menu = menu;
}

int glutGetMenu(void) { return shim.current_menu; }

void glutAddMenuEntry(const char* label, int value) {
  if (Menu* const menu{menu_by_id(shim.current_menu)}; menu != nullptr) {
    menu->items.push_back(MenuItem{label, value, 0});
  }
}

void glutAddSubMenu(const char* label, int submenu) {
  if (Menu* const menu{menu_by_id(shim.current_menu)}; menu != nullptr) {
    menu->items.push_back(MenuItem{label, 0, submenu});
  }
}

// Items are numbered from 1, as GLUT numbers them.
void glutChangeToMenuEntry(int item, const char* label, int value) {
  Menu* const menu{menu_by_id(shim.current_menu)};
  if (menu == nullptr || item < 1 ||
      item > static_cast<int>(menu->items.size())) {
    std::fprintf(stderr,
                 "glut shim: glutChangeToMenuEntry(%d): no such item\n",
                 item);
    return;
  }
  menu->items[static_cast<std::size_t>(item - 1)] = MenuItem{label, value, 0};
}

void glutChangeToSubMenu(int item, const char* label, int submenu) {
  Menu* const menu{menu_by_id(shim.current_menu)};
  if (menu == nullptr || item < 1 ||
      item > static_cast<int>(menu->items.size())) {
    std::fprintf(stderr,
                 "glut shim: glutChangeToSubMenu(%d): no such item\n",
                 item);
    return;
  }
  menu->items[static_cast<std::size_t>(item - 1)] = MenuItem{label, 0, submenu};
}

void glutAttachMenu(int button) {
  if (button >= 0 && button < kButtonCount) {
    shim.attached_menus[button] = shim.current_menu;
  }
}

void glutDetachMenu(int button) {
  if (button >= 0 && button < kButtonCount) {
    shim.attached_menus[button] = 0;
  }
}

}  // extern "C"
