// sb4_gl_loader.c
// Loads the glad 2 OpenGL entry points (sb4_gl_loader.h) for the window GLUT
// just made current. Under the GLFW shim (SB4_GLUT_GLFW) the addresses come
// from glfwGetProcAddress, which asks whichever of GLX, EGL, WGL or NSGL made
// the context, so a native Wayland window loads through EGL. Under freeglut and
// Apple's GLUT they come from glad's own loader (GLX on Linux, WGL with the
// opengl32.dll exports on Windows, the OpenGL framework on macOS).

#include "sb4_gl_loader.h"

#include <stdio.h>
#include <stdlib.h>

#if defined(SB4_GLUT_GLFW)
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <GL/glut.h>
#elif defined(__APPLE__)
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

int sb4LoadGL(void) {
#if defined(SB4_GLUT_GLFW)
  return gladLoadGL((GLADloadfunc)glfwGetProcAddress);
#else
  return gladLoaderLoadGL();
#endif
}

int sb4CreateWindowAndLoadGL(const char* title) {
  const int window = glutCreateWindow(title);
  if (sb4LoadGL() == 0) {
    fprintf(stderr, "Could not load the OpenGL entry points (glad).\n");
    exit(EXIT_FAILURE);
  }
  return window;
}
