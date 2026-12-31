// GLTools.h
// OpenGL SuperBible
// Copyright 1998 - 2003 Richard S. Wright Jr.
// Code by Richard S. Wright Jr.
// All Macros prefixed with GLT_, all functions prefixed with glt... This
// should avoid most namespace problems
// Report bugs to rwright@starstonesoftware.com

#ifndef __GLTOOLS__LIBRARY
#define __GLTOOLS__LIBRARY

// #define FREEGLUT_STATIC

// Bring in OpenGL
// Windows
#ifdef WIN32
#include <windows.h>        // Must have for Windows platform builds
#include "sb4_gl_loader.h"  // OpenGL extension loader (glad)
#include <gl\gl.h>    // Microsoft OpenGL headers (version 1.1 by themselves)
#include <gl\glu.h>   // OpenGL Utilities
#include <gl\glut.h>  // Glut (Free-Glut on Windows)
#endif

// Mac OS X
#ifdef __APPLE__
#include "sb4_gl_loader.h"  // OpenGL extension loader (glad)
#include <Carbon/Carbon.h>  // Brings in most Apple specific stuff
#include <GLUT/glut.h>      // Apples Implementation of GLUT
#include <OpenGL/gl.h>  // Apple OpenGL haders (version depends on OS X SDK version)
#include <OpenGL/glu.h>  // OpenGL Utilities

// Just ignore sleep on Apple
#define Sleep(x)

#endif

#ifdef linux
#include "sb4_gl_loader.h"  // OpenGL extension loader (glad)
#include <GL/gl.h>
#include <GL/glu.h>
#include <glut.h>
#include <stdlib.h>

// Just ignore sleep in linux too
#define Sleep(x)
#endif

// The demos call glutCreateWindow; glad needs the new context before it can
// load, so the call goes through the loader (sb4_gl_loader.h). freeglut's
// header on Windows already defines glutCreateWindow as a macro (its atexit
// wrapper, which sb4_gl_loader.c still reaches).
#undef glutCreateWindow
#define glutCreateWindow sb4CreateWindowAndLoadGL

#ifdef linux
typedef GLvoid (*CallBack)();
#else

#ifndef WIN32
typedef GLvoid (*CallBack)(...);  //  XCode (GNU) style
#else
typedef GLvoid(_stdcall* CallBack)();  // Visual C++ style
#endif

#endif

// Needed for NURBS callbacks... VC++ vs. GNU
/*#ifndef WIN32
#define CALLBACK (GLvoid (*)(...))
#else
#define CALLBACK (GLvoid (__stdcall*)())
#endif
*/

// Universal includes
#include <math.h>

#include <vector>

///////////////////////////////////////////////////////
// Macros for big/little endian happiness
// These are intentionally written to be easy to understand what they
// are doing... no flames please on the inefficiency of these.
#ifdef __BIG_ENDIAN__
///////////////////////////////////////////////////////////
// This function says, "this pointer is a little endian value"
// If the value must be changed it is... otherwise, this
// function is defined away below (on Intel systems for example)
inline void LITTLE_ENDIAN_WORD(void* pWord) {
  unsigned char* pBytes = (unsigned char*)pWord;
  unsigned char temp;

  temp = pBytes[0];
  pBytes[0] = pBytes[1];
  pBytes[1] = temp;
}

///////////////////////////////////////////////////////////
// This function says, "this pointer is a little endian value"
// If the value must be changed it is... otherwise, this
// function is defined away below (on Intel systems for example)
inline void LITTLE_ENDIAN_DWORD(void* pWord) {
  unsigned char* pBytes = (unsigned char*)pWord;
  unsigned char temp;

  // Swap outer bytes
  temp = pBytes[3];
  pBytes[3] = pBytes[0];
  pBytes[0] = temp;

  // Swap inner bytes
  temp = pBytes[1];
  pBytes[1] = pBytes[2];
  pBytes[2] = temp;
}
#else

// Define them away on little endian systems
#define LITTLE_ENDIAN_WORD
#define LITTLE_ENDIAN_DWORD
#endif

///////////////////////////////////////////////////////////////////////////////
//         THE LIBRARY....
///////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////////////
// A picture read from a .TGA file, as glTexImage2D and glDrawPixels take it
struct GltImage {
  GLint width = 0;
  GLint height = 0;
  GLint components = GL_RGB8;     // internal format of the texture
  GLenum format = GL_BGR_EXT;     // order of the channels in pixels
  std::vector<GLubyte> pixels{};  // rows from the bottom up, tightly packed
};

// Load a .TGA file: 8, 24 or 32 bits a pixel, no palette, no RLE encoding. A
// demo cannot go on without its picture, so a file that cannot be read is named
// on stderr and ends the program with status 1.
[[nodiscard]] GltImage gltLoadImage(const char* szFileName);

// The same as in the book: returns a block from malloc, which the caller frees,
// or NULL. Only the programs of chapters 19 and 20 call it.
GLbyte* gltLoadTGA(const char* szFileName,
                   GLint* iWidth,
                   GLint* iHeight,
                   GLint* iComponents,
                   GLenum* eFormat);

// Capute the frame buffer and write it as a .tga
GLint gltWriteTGA(const char* szFileName);

// Draw a Torus
void gltDrawTorus(GLfloat majorRadius,
                  GLfloat minorRadius,
                  GLint numMajor,
                  GLint numMinor);

// Just draw a simple sphere with normals and texture coordinates
void gltDrawSphere(GLfloat fRadius, GLint iSlices, GLint iStacks);

// Draw a 3D unit Axis set
void gltDrawUnitAxes(void);

// Get the OpenGL version, returns fals on error
bool gltGetOpenGLVersion(int& nMajor, int& nMinor);

// Check to see if an exension is supported
int gltIsExtSupported(const char* szExtension);

// Get the function pointer for an extension
void* gltGetExtensionPointer(const char* szFunctionName);

///////////////////////////////////////////////////////////////////////////////
// Win32 Only
#ifdef WIN32
int gltIsWGLExtSupported(HDC hDC, const char* szExtension);
#endif

#endif
