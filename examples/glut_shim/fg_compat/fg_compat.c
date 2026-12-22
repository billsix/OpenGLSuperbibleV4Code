// fg_compat.c: the definitions behind fg_internal.h for freeglut's geometry and
// teapot sources inside the GLUT shim. The OpenGL 2.0 buffer and attribute
// pointers that fg_gl2.h declares stay null: fgState.HasOpenGL20 is false, so
// the shapes never reach them.

#include "fg_internal.h"

#include "fg_gl2.h"

SFG_Structure fgStructure = {NULL};
SFG_State fgState = {GL_FALSE};

FGH_PFNGLGENBUFFERSPROC fghGenBuffers = NULL;
FGH_PFNGLDELETEBUFFERSPROC fghDeleteBuffers = NULL;
FGH_PFNGLBINDBUFFERPROC fghBindBuffer = NULL;
FGH_PFNGLBUFFERDATAPROC fghBufferData = NULL;
FGH_PFNGLENABLEVERTEXATTRIBARRAYPROC fghEnableVertexAttribArray = NULL;
FGH_PFNGLDISABLEVERTEXATTRIBARRAYPROC fghDisableVertexAttribArray = NULL;
FGH_PFNGLVERTEXATTRIBPOINTERPROC fghVertexAttribPointer = NULL;

void fgError(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  fputs("glut shim: ", stderr);
  vfprintf(stderr, fmt, args);
  fputc('\n', stderr);
  va_end(args);
  exit(EXIT_FAILURE);
}

void fgWarning(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  fputs("glut shim: ", stderr);
  vfprintf(stderr, fmt, args);
  fputc('\n', stderr);
  va_end(args);
}
