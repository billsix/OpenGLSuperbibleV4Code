# The GLUT shim on GLFW (SB4_GLUT=glfw): sb4_glut, the library the demos link in place of freeglut. include/ holds the
# glut.h the demos compile against (also reachable as GL/glut.h, GL/freeglut.h and GLUT/glut.h); freeglut/ holds
# freeglut 3.8.0's geometry and teapot sources, unchanged, and fg_compat/ the freeglut internals they refer to.
add_library(sb4_glut STATIC
  glut_shim.cpp
  fg_compat/fg_compat.c
  freeglut/fg_geometry.c
  freeglut/fg_teapot.c)
target_include_directories(sb4_glut
  PUBLIC include
  PRIVATE fg_compat freeglut)
# sb4_gl_loader.c loads glad through glfwGetProcAddress when it sees this.
target_compile_definitions(sb4_glut PUBLIC SB4_GLUT_GLFW)
target_link_libraries(sb4_glut
  PUBLIC glfw OpenGL::GL
  PRIVATE sb4_glad imgui_core)
