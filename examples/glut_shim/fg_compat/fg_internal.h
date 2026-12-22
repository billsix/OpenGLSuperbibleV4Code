// fg_internal.h for the GLUT shim: the few freeglut internals that freeglut's
// geometry and teapot sources (examples/glut_shim/freeglut) refer to, so they
// compile unchanged outside freeglut. There is never a current freeglut window
// and no OpenGL 2.0 attribute path, so those sources take their OpenGL 1.1
// vertex-array path, the one freeglut takes in a compatibility context with no
// shader attributes set.

#ifndef SB4_GLUT_SHIM_FG_INTERNAL_H
#define SB4_GLUT_SHIM_FG_INTERNAL_H

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <GL/glut.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
  GLint attribute_v_coord;
  GLint attribute_v_normal;
  GLint attribute_v_texture;
} SFG_PlatformWindow;

typedef struct {
  GLboolean VisualizeNormals;
} SFG_WindowState;

typedef struct {
  SFG_PlatformWindow Window;
  SFG_WindowState State;
} SFG_Window;

typedef struct {
  SFG_Window* CurrentWindow;
} SFG_Structure;

typedef struct {
  GLboolean HasOpenGL20;
} SFG_State;

extern SFG_Structure fgStructure;
extern SFG_State fgState;

// The shim has no uninitialised state that these shapes could reach.
#define FREEGLUT_EXIT_IF_NOT_INITIALISED(string)

void fgError(const char* fmt, ...);
void fgWarning(const char* fmt, ...);

void fghDrawGeometryWire(GLfloat* vertices,
                         GLfloat* normals,
                         GLsizei numVertices,
                         GLushort* vertIdxs,
                         GLsizei numParts,
                         GLsizei numVertPerPart,
                         GLenum vertexMode,
                         GLushort* vertIdxs2,
                         GLsizei numParts2,
                         GLsizei numVertPerPart2);
void fghDrawGeometrySolid(GLfloat* vertices,
                          GLfloat* normals,
                          GLfloat* textcs,
                          GLsizei numVertices,
                          GLushort* vertIdxs,
                          GLsizei numParts,
                          GLsizei numVertIdxsPerPart);

#endif  // SB4_GLUT_SHIM_FG_INTERNAL_H
