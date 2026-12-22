// glut.h for the GLUT shim on GLFW (examples/glut_shim, built with
// SB4_GLUT=glfw): the subset of GLUT and the freeglut extensions the
// SuperBible demos call, with freeglut's names and values, so the demos compile
// unchanged. GL/freeglut.h, GLUT/glut.h and the bare glut.h include this file.
// The shapes are freeglut's own code (examples/glut_shim/freeglut).

#ifndef SB4_GLUT_SHIM_GLUT_H
#define SB4_GLUT_SHIM_GLUT_H

// imgui_impl_glut.cpp installs its wheel handler only when it sees freeglut's
// extension header; the shim provides glutMouseWheelFunc.
#define __FREEGLUT_EXT_H__ 1
#define FREEGLUT 1
#define GLUT_API_VERSION 4

#define FGAPI
#define FGAPIENTRY

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#else
#if defined(_WIN32)
#include <windows.h>  // GL/gl.h needs APIENTRY and WINGDIAPI
#endif
#include <GL/gl.h>
#include <GL/glu.h>
#endif

// Display mode bits (glutInitDisplayMode).
#define GLUT_RGB 0x0000
#define GLUT_RGBA 0x0000
#define GLUT_SINGLE 0x0000
#define GLUT_DOUBLE 0x0002
#define GLUT_ACCUM 0x0004
#define GLUT_ALPHA 0x0008
#define GLUT_DEPTH 0x0010
#define GLUT_STENCIL 0x0020
#define GLUT_MULTISAMPLE 0x0080

// Special keys (glutSpecialFunc, glutSpecialUpFunc).
#define GLUT_KEY_F1 0x0001
#define GLUT_KEY_F2 0x0002
#define GLUT_KEY_F3 0x0003
#define GLUT_KEY_F4 0x0004
#define GLUT_KEY_F5 0x0005
#define GLUT_KEY_F6 0x0006
#define GLUT_KEY_F7 0x0007
#define GLUT_KEY_F8 0x0008
#define GLUT_KEY_F9 0x0009
#define GLUT_KEY_F10 0x000A
#define GLUT_KEY_F11 0x000B
#define GLUT_KEY_F12 0x000C
#define GLUT_KEY_LEFT 0x0064
#define GLUT_KEY_UP 0x0065
#define GLUT_KEY_RIGHT 0x0066
#define GLUT_KEY_DOWN 0x0067
#define GLUT_KEY_PAGE_UP 0x0068
#define GLUT_KEY_PAGE_DOWN 0x0069
#define GLUT_KEY_HOME 0x006A
#define GLUT_KEY_END 0x006B
#define GLUT_KEY_INSERT 0x006C
#define GLUT_KEY_NUM_LOCK 0x006D
#define GLUT_KEY_BEGIN 0x006E
#define GLUT_KEY_DELETE 0x006F
#define GLUT_KEY_SHIFT_L 0x0070
#define GLUT_KEY_SHIFT_R 0x0071
#define GLUT_KEY_CTRL_L 0x0072
#define GLUT_KEY_CTRL_R 0x0073
#define GLUT_KEY_ALT_L 0x0074
#define GLUT_KEY_ALT_R 0x0075

// Mouse buttons and states (glutMouseFunc, glutAttachMenu).
#define GLUT_LEFT_BUTTON 0x0000
#define GLUT_MIDDLE_BUTTON 0x0001
#define GLUT_RIGHT_BUTTON 0x0002
#define GLUT_DOWN 0x0000
#define GLUT_UP 0x0001

// Modifier bits (glutGetModifiers).
#define GLUT_ACTIVE_SHIFT 0x0001
#define GLUT_ACTIVE_CTRL 0x0002
#define GLUT_ACTIVE_ALT 0x0004

// State queries (glutGet).
#define GLUT_WINDOW_WIDTH 0x0066
#define GLUT_WINDOW_HEIGHT 0x0067
#define GLUT_DISPLAY_MODE_POSSIBLE 0x0190
#define GLUT_ELAPSED_TIME 0x02BC

// glutSetOption.
#define GLUT_ACTION_ON_WINDOW_CLOSE 0x01F9
#define GLUT_ACTION_EXIT 0
#define GLUT_ACTION_GLUTMAINLOOP_RETURNS 1
#define GLUT_ACTION_CONTINUE_EXECUTION 2

#ifdef __cplusplus
extern "C" {
#endif

// Setup and the main loop.
void glutInit(int* argc, char** argv);
void glutInitDisplayMode(unsigned int mode);
void glutInitWindowSize(int width, int height);
void glutInitWindowPosition(int x, int y);
int glutCreateWindow(const char* title);
void glutMainLoop(void);
void glutLeaveMainLoop(void);
void glutSetOption(GLenum option, int value);
int glutGet(GLenum query);

// The window.
void glutPostRedisplay(void);
void glutSwapBuffers(void);
void glutSetWindowTitle(const char* title);

// Callbacks.
void glutDisplayFunc(void (*callback)(void));
void glutReshapeFunc(void (*callback)(int width, int height));
void glutKeyboardFunc(void (*callback)(unsigned char key, int x, int y));
void glutKeyboardUpFunc(void (*callback)(unsigned char key, int x, int y));
void glutSpecialFunc(void (*callback)(int key, int x, int y));
void glutSpecialUpFunc(void (*callback)(int key, int x, int y));
void glutMouseFunc(void (*callback)(int button, int state, int x, int y));
void glutMotionFunc(void (*callback)(int x, int y));
void glutPassiveMotionFunc(void (*callback)(int x, int y));
void glutMouseWheelFunc(
    void (*callback)(int wheel, int direction, int x, int y));
void glutIdleFunc(void (*callback)(void));
void glutTimerFunc(unsigned int milliseconds,
                   void (*callback)(int value),
                   int value);
int glutGetModifiers(void);

// Pop-up menus, drawn with Dear ImGui.
int glutCreateMenu(void (*callback)(int value));
void glutSetMenu(int menu);
int glutGetMenu(void);
void glutAddMenuEntry(const char* label, int value);
void glutAddSubMenu(const char* label, int submenu);
void glutChangeToMenuEntry(int item, const char* label, int value);
void glutChangeToSubMenu(int item, const char* label, int submenu);
void glutAttachMenu(int button);
void glutDetachMenu(int button);

// Geometry (freeglut's fg_geometry.c and fg_teapot.c).
void glutWireCube(double size);
void glutSolidCube(double size);
void glutWireSphere(double radius, GLint slices, GLint stacks);
void glutSolidSphere(double radius, GLint slices, GLint stacks);
void glutWireCone(double base, double height, GLint slices, GLint stacks);
void glutSolidCone(double base, double height, GLint slices, GLint stacks);
void glutWireCylinder(double radius, double height, GLint slices, GLint stacks);
void glutSolidCylinder(double radius,
                       double height,
                       GLint slices,
                       GLint stacks);
void glutWireTorus(double inner_radius,
                   double outer_radius,
                   GLint sides,
                   GLint rings);
void glutSolidTorus(double inner_radius,
                    double outer_radius,
                    GLint sides,
                    GLint rings);
void glutWireDodecahedron(void);
void glutSolidDodecahedron(void);
void glutWireOctahedron(void);
void glutSolidOctahedron(void);
void glutWireTetrahedron(void);
void glutSolidTetrahedron(void);
void glutWireIcosahedron(void);
void glutSolidIcosahedron(void);
void glutWireRhombicDodecahedron(void);
void glutSolidRhombicDodecahedron(void);
void glutWireSierpinskiSponge(int levels, double offset[3], double scale);
void glutSolidSierpinskiSponge(int levels, double offset[3], double scale);
void glutWireTeapot(double size);
void glutSolidTeapot(double size);
void glutWireTeacup(double size);
void glutSolidTeacup(double size);
void glutWireTeaspoon(double size);
void glutSolidTeaspoon(double size);

#ifdef __cplusplus
}
#endif

#endif  // SB4_GLUT_SHIM_GLUT_H
