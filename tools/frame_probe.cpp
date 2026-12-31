// A library to load with LD_PRELOAD into a demo: it drives the demo through a
// fixed list of events and prints, for every frame, a hash of the picture and
// the OpenGL state the frame left behind. Two builds of a demo that draw the
// same thing and leave the same state print the same lines.
//
// It replaces the GLUT calls that register callbacks and the main loop. The
// events are three plain frames, then every menu entry, the arrow keys, every
// printable key but q, and five mouse clicks, with a frame after each. Timers
// run once a frame and the clock advances a fixed step, so nothing depends on
// real time.
//
// PROBE_DUMP=<directory> also writes each frame as a PPM picture.

#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glut.h>
#include <dlfcn.h>
#include <sys/time.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#define EXPORTED extern "C" __attribute__((visibility("default")))

namespace {

struct Timer {
  void (*callback)(int);
  int value;
};

struct MenuEntry {
  int menu;
  int value;
};

void (*display)() = nullptr;
void (*idle)() = nullptr;
void (*reshape)(int, int) = nullptr;
void (*keyboard)(unsigned char, int, int) = nullptr;
void (*special)(int, int, int) = nullptr;
void (*mouse)(int, int, int, int) = nullptr;
std::vector<Timer> timers;
std::vector<std::pair<int, void (*)(int)>> menus;
std::vector<MenuEntry> menu_entries;
bool captured = false;
int frame = 0;
long clock_milliseconds = 0;
std::string event = "frame";

template <typename Function>
Function next(const char* name) {
  return reinterpret_cast<Function>(dlsym(RTLD_NEXT, name));
}

std::uint64_t hash(const void* data, std::size_t size) {
  std::uint64_t value = 1469598103934665603ULL;  // FNV-1a
  const auto* bytes = static_cast<const unsigned char*>(data);
  for (std::size_t i = 0; i < size; ++i)
    value = (value ^ bytes[i]) * 1099511628211ULL;
  return value;
}

void print_state() {
  const GLenum capabilities[] = {GL_ALPHA_TEST,
                                 GL_AUTO_NORMAL,
                                 GL_BLEND,
                                 GL_CLIP_PLANE0,
                                 GL_COLOR_LOGIC_OP,
                                 GL_COLOR_MATERIAL,
                                 GL_COLOR_SUM,
                                 GL_CULL_FACE,
                                 GL_DEPTH_TEST,
                                 GL_DITHER,
                                 GL_FOG,
                                 GL_LIGHT0,
                                 GL_LIGHT1,
                                 GL_LIGHT2,
                                 GL_LIGHTING,
                                 GL_LINE_SMOOTH,
                                 GL_LINE_STIPPLE,
                                 GL_MAP2_VERTEX_3,
                                 GL_MULTISAMPLE,
                                 GL_NORMALIZE,
                                 GL_POINT_SMOOTH,
                                 GL_POINT_SPRITE,
                                 GL_POLYGON_OFFSET_FILL,
                                 GL_POLYGON_SMOOTH,
                                 GL_POLYGON_STIPPLE,
                                 GL_RESCALE_NORMAL,
                                 GL_SCISSOR_TEST,
                                 GL_STENCIL_TEST,
                                 GL_TEXTURE_1D,
                                 GL_TEXTURE_2D,
                                 GL_TEXTURE_3D,
                                 GL_TEXTURE_CUBE_MAP,
                                 GL_TEXTURE_GEN_S,
                                 GL_TEXTURE_GEN_T,
                                 GL_TEXTURE_GEN_R,
                                 GL_TEXTURE_GEN_Q,
                                 GL_VERTEX_PROGRAM_POINT_SIZE,
                                 GL_VERTEX_PROGRAM_ARB,
                                 GL_FRAGMENT_PROGRAM_ARB,
                                 GL_VERTEX_ARRAY,
                                 GL_NORMAL_ARRAY,
                                 GL_COLOR_ARRAY,
                                 GL_TEXTURE_COORD_ARRAY,
                                 GL_INDEX_ARRAY,
                                 GL_EDGE_FLAG_ARRAY,
                                 GL_FOG_COORD_ARRAY,
                                 GL_SECONDARY_COLOR_ARRAY};
  std::printf(" on=");
  for (const GLenum capability : capabilities)
    std::putchar(glIsEnabled(capability) ? '1' : '0');
  const GLenum integers[] = {GL_MATRIX_MODE,
                             GL_MODELVIEW_STACK_DEPTH,
                             GL_PROJECTION_STACK_DEPTH,
                             GL_TEXTURE_STACK_DEPTH,
                             GL_ATTRIB_STACK_DEPTH,
                             GL_CLIENT_ATTRIB_STACK_DEPTH,
                             GL_ACTIVE_TEXTURE,
                             GL_CLIENT_ACTIVE_TEXTURE,
                             GL_TEXTURE_BINDING_1D,
                             GL_TEXTURE_BINDING_2D,
                             GL_TEXTURE_BINDING_3D,
                             GL_TEXTURE_BINDING_CUBE_MAP,
                             GL_CURRENT_PROGRAM,
                             GL_ARRAY_BUFFER_BINDING,
                             GL_ELEMENT_ARRAY_BUFFER_BINDING,
                             GL_PIXEL_PACK_BUFFER_BINDING,
                             GL_PIXEL_UNPACK_BUFFER_BINDING,
                             GL_FRAMEBUFFER_BINDING,
                             GL_RENDERBUFFER_BINDING};
  std::printf(" state=");
  for (const GLenum name : integers) {
    GLint value = -1;
    glGetIntegerv(name, &value);
    std::printf("%x,", value);
  }
  for (const GLenum name :
       {GL_MODELVIEW_MATRIX, GL_PROJECTION_MATRIX, GL_TEXTURE_MATRIX}) {
    GLfloat matrix[16] = {};
    glGetFloatv(name, matrix);
    std::printf("%016llx,",
                static_cast<unsigned long long>(hash(matrix, sizeof matrix)));
  }
}

void capture() {
  if (captured) return;
  captured = true;
  GLint viewport_of_window[4] = {
      0,
      0,
      next<int (*)(GLenum)>("glutGet")(GLUT_WINDOW_WIDTH),
      next<int (*)(GLenum)>("glutGet")(GLUT_WINDOW_HEIGHT)};
  const int width = viewport_of_window[2];
  const int height = viewport_of_window[3];
  std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height *
                                    3);
  std::printf("%03d %s size=%dx%d error=%x",
              frame,
              event.c_str(),
              width,
              height,
              glGetError());
  print_state();
  // A pixel buffer that the demo left bound would take the pixels instead of
  // our memory.
  const auto bind_buffer = reinterpret_cast<PFNGLBINDBUFFERPROC>(
      dlsym(RTLD_DEFAULT, "glBindBuffer"));
  GLint pack_buffer = 0;
  glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pack_buffer);
  if (pack_buffer != 0) bind_buffer(GL_PIXEL_PACK_BUFFER, 0);
  glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glPixelStorei(GL_PACK_ROW_LENGTH, 0);
  glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
  glPopClientAttrib();
  if (pack_buffer != 0) bind_buffer(GL_PIXEL_PACK_BUFFER, pack_buffer);
  while (glGetError() != GL_NO_ERROR) {
  }
  std::printf(
      " pixels=%016llx\n",
      static_cast<unsigned long long>(hash(pixels.data(), pixels.size())));
  std::fflush(stdout);
  if (const char* directory = std::getenv("PROBE_DUMP")) {
    char name[32];
    std::snprintf(name, sizeof name, "/%03d.ppm", frame);
    if (std::FILE* file =
            std::fopen((std::string(directory) + name).c_str(), "wb")) {
      std::fprintf(file, "P6\n%d %d\n255\n", width, height);
      for (int row = height - 1; row >= 0; --row)
        std::fwrite(&pixels[static_cast<std::size_t>(row) * width * 3],
                    3,
                    width,
                    file);
      std::fclose(file);
    }
  }
}

void draw_frame(const std::string& name) {
  event = name;
  clock_milliseconds += 33;
  std::vector<Timer> due;
  due.swap(timers);
  for (const Timer& timer : due) timer.callback(timer.value);
  if (idle != nullptr) idle();
  captured = false;
  display();
  capture();  // a single-buffered demo never swaps
  ++frame;
}

}  // namespace

EXPORTED void glutDisplayFunc(void (*callback)()) {
  display = callback;
  next<void (*)(void (*)())>("glutDisplayFunc")([] {});
}
EXPORTED void glutIdleFunc(void (*callback)()) { idle = callback; }
EXPORTED void glutReshapeFunc(void (*callback)(int, int)) {
  reshape = callback;
}
EXPORTED void glutKeyboardFunc(void (*callback)(unsigned char, int, int)) {
  keyboard = callback;
}
EXPORTED void glutSpecialFunc(void (*callback)(int, int, int)) {
  special = callback;
}
EXPORTED void glutMouseFunc(void (*callback)(int, int, int, int)) {
  mouse = callback;
}
EXPORTED void glutTimerFunc(unsigned int, void (*callback)(int), int value) {
  timers.push_back({callback, value});
}
EXPORTED void glutPostRedisplay() {}
EXPORTED int glutGetModifiers() { return 0; }
EXPORTED int glutCreateMenu(void (*callback)(int)) {
  const int menu = next<int (*)(void (*)(int))>("glutCreateMenu")(callback);
  menus.emplace_back(menu, callback);
  return menu;
}
EXPORTED void glutAddMenuEntry(const char* label, int value) {
  menu_entries.push_back({glutGetMenu(), value});
  next<void (*)(const char*, int)>("glutAddMenuEntry")(label, value);
}
EXPORTED int glutGet(GLenum name) {
  return name == GLUT_ELAPSED_TIME ? static_cast<int>(clock_milliseconds)
                                   : next<int (*)(GLenum)>("glutGet")(name);
}
EXPORTED int gettimeofday(timeval* now, void*) noexcept {
  now->tv_sec = 1000 + clock_milliseconds / 1000;
  now->tv_usec = clock_milliseconds % 1000 * 1000;
  return 0;
}
EXPORTED void glutSwapBuffers() {
  capture();
  next<void (*)()>("glutSwapBuffers")();
}

EXPORTED void glutMainLoop() {
  const auto pump = next<void (*)()>("glutMainLoopEvent");
  for (int i = 0; i < 25; ++i) {
    pump();
    usleep(10000);
  }
  const auto get = next<int (*)(GLenum)>("glutGet");
  if (reshape != nullptr)
    reshape(get(GLUT_WINDOW_WIDTH), get(GLUT_WINDOW_HEIGHT));
  for (int i = 0; i < 3; ++i) draw_frame("frame");
  for (const MenuEntry& entry : std::vector<MenuEntry>(menu_entries)) {
    for (const auto& [menu, callback] : menus) {
      if (menu != entry.menu) continue;
      glutSetMenu(menu);
      callback(entry.value);
      draw_frame("menu" + std::to_string(menu) + ":" +
                 std::to_string(entry.value));
    }
  }
  if (special != nullptr) {
    for (const int key :
         {GLUT_KEY_LEFT, GLUT_KEY_UP, GLUT_KEY_RIGHT, GLUT_KEY_DOWN}) {
      for (int i = 0; i < 2; ++i) {
        special(key, 0, 0);
        draw_frame("special" + std::to_string(key));
      }
    }
  }
  if (keyboard != nullptr) {
    for (int key = ' '; key <= '~'; ++key) {
      if (key == 'q' || key == 'Q') continue;
      keyboard(static_cast<unsigned char>(key), 0, 0);
      draw_frame("key" + std::to_string(key));
    }
  }
  if (mouse != nullptr) {
    const int width = get(GLUT_WINDOW_WIDTH);
    const int height = get(GLUT_WINDOW_HEIGHT);
    for (const auto& [x, y] : {std::pair{4, 4},
                               std::pair{2, 4},
                               std::pair{6, 4},
                               std::pair{4, 2},
                               std::pair{4, 6}}) {
      mouse(GLUT_LEFT_BUTTON, GLUT_DOWN, width * x / 8, height * y / 8);
      mouse(GLUT_LEFT_BUTTON, GLUT_UP, width * x / 8, height * y / 8);
      draw_frame("mouse");
    }
  }
  std::printf("end\n");
  std::fflush(stdout);
  _exit(0);
}
