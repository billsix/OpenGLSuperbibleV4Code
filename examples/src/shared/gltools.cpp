/*
 *  gltools.c
 *  Block
 *
 *  Created by Richard Wright on 10/16/06.
 *  OpenGL SuperBible, 4rth Edition
 *
 */

#include "gltools.h"

#include "math3d.h"

#include <stdio.h>

#include <stdlib.h>

#include <string.h>

#include <fstream>
#include <optional>
#include <utility>

///////////////////////////////////////////////////////////////////////////////
// Get the OpenGL version number
bool gltGetOpenGLVersion(int& nMajor, int& nMinor) {
  const char* szVersionString = (const char*)glGetString(GL_VERSION);
  if (szVersionString == NULL) {
    nMajor = 0;
    nMinor = 0;
    return false;
  }

  // Get major version number. This stops at the first non numeric character
  nMajor = atoi(szVersionString);

  // Get minor version number. Start past the first ".", atoi terminates on
  // first non numeric char.
  nMinor = atoi(strstr(szVersionString, ".") + 1);

  return true;
}

///////////////////////////////////////////////////////////////////////////////
// This function determines if the named OpenGL Extension is supported
// Returns 1 or 0
int gltIsExtSupported(const char* extension) {
  GLubyte* extensions = NULL;
  const GLubyte* start;
  GLubyte *where, *terminator;

  where = (GLubyte*)strchr(extension, ' ');
  if (where || *extension == '\0') return 0;

  extensions = (GLubyte*)glGetString(GL_EXTENSIONS);

  start = extensions;
  for (;;) {
    where = (GLubyte*)strstr((const char*)start, extension);

    if (!where) break;

    terminator = where + strlen(extension);

    if (where == start || *(where - 1) == ' ') {
      if (*terminator == ' ' || *terminator == '\0') return 1;
    }
    start = terminator;
  }
  return 0;
}

#ifdef _WIN32
///////////////////////////////////////////////////////////////////////////////
// Win32 Only, check for WGL extension
#include "wglext.h"
int gltIsWGLExtSupported(HDC hDC, const char* szExtension) {
  GLubyte* extensions = NULL;
  const GLubyte* start;
  GLubyte *where, *terminator;
  PFNWGLGETEXTENSIONSSTRINGARBPROC wglGetExtensionsStringARB;

  // Just look or the entry point
  wglGetExtensionsStringARB =
      (PFNWGLGETEXTENSIONSSTRINGARBPROC)wglGetProcAddress(
          "wglGetExtensionsStringARB");
  if (wglGetExtensionsStringARB == NULL) return 0;

  where = (GLubyte*)strchr(szExtension, ' ');
  if (where || *szExtension == '\0') return 0;

  extensions = (GLubyte*)wglGetExtensionsStringARB(hDC);

  start = extensions;
  for (;;) {
    where = (GLubyte*)strstr((const char*)start, szExtension);

    if (!where) break;

    terminator = where + strlen(szExtension);

    if (where == start || *(where - 1) == ' ') {
      if (*terminator == ' ' || *terminator == '\0') return 1;
    }
    start = terminator;
  }
  return 0;
}
#endif

///////////////////////////////////////////////////////////////////
// Draw the unit axis. A small white sphere represents the origin
// and the three axes are colored Red, Green, and Blue, which
// corresponds to positive X, Y, and Z respectively. Each axis has
// an arrow on the end, and normals are provided should the axes
// be lit. These are all built using the quadric shapes. For best
// results, put this in a display list.
void gltDrawUnitAxes(void) {
  GLUquadricObj* pObj;  // Temporary, used for quadrics

  // Measurements
  float fAxisRadius = 0.025f;
  float fAxisHeight = 1.0f;
  float fArrowRadius = 0.06f;
  float fArrowHeight = 0.1f;

  // Setup the quadric object
  pObj = gluNewQuadric();
  gluQuadricDrawStyle(pObj, GLU_FILL);
  gluQuadricNormals(pObj, GLU_SMOOTH);
  gluQuadricOrientation(pObj, GLU_OUTSIDE);
  gluQuadricTexture(pObj, GLU_FALSE);

  ///////////////////////////////////////////////////////
  // Draw the blue Z axis first, with arrowed head
  glColor3f(0.0f, 0.0f, 1.0f);
  gluCylinder(pObj, fAxisRadius, fAxisRadius, fAxisHeight, 10, 1);
  glPushMatrix();
  glTranslatef(0.0f, 0.0f, 1.0f);
  gluCylinder(pObj, fArrowRadius, 0.0f, fArrowHeight, 10, 1);
  glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
  gluDisk(pObj, fAxisRadius, fArrowRadius, 10, 1);
  glPopMatrix();

  ///////////////////////////////////////////////////////
  // Draw the Red X axis 2nd, with arrowed head
  glColor3f(1.0f, 0.0f, 0.0f);
  glPushMatrix();
  glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
  gluCylinder(pObj, fAxisRadius, fAxisRadius, fAxisHeight, 10, 1);
  glPushMatrix();
  glTranslatef(0.0f, 0.0f, 1.0f);
  gluCylinder(pObj, fArrowRadius, 0.0f, fArrowHeight, 10, 1);
  glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
  gluDisk(pObj, fAxisRadius, fArrowRadius, 10, 1);
  glPopMatrix();
  glPopMatrix();

  ///////////////////////////////////////////////////////
  // Draw the Green Y axis 3rd, with arrowed head
  glColor3f(0.0f, 1.0f, 0.0f);
  glPushMatrix();
  glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
  gluCylinder(pObj, fAxisRadius, fAxisRadius, fAxisHeight, 10, 1);
  glPushMatrix();
  glTranslatef(0.0f, 0.0f, 1.0f);
  gluCylinder(pObj, fArrowRadius, 0.0f, fArrowHeight, 10, 1);
  glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
  gluDisk(pObj, fAxisRadius, fArrowRadius, 10, 1);
  glPopMatrix();
  glPopMatrix();

  ////////////////////////////////////////////////////////
  // White Sphere at origin
  glColor3f(1.0f, 1.0f, 1.0f);
  gluSphere(pObj, 0.05f, 15, 15);

  // Delete the quadric
  gluDeleteQuadric(pObj);
}

// For best results, put this in a display list
// Draw a torus (doughnut)  at z = fZVal... torus is in xy plane
void gltDrawTorus(GLfloat majorRadius,
                  GLfloat minorRadius,
                  GLint numMajor,
                  GLint numMinor) {
  M3DVector3f vNormal;
  double majorStep = 2.0f * M3D_PI / numMajor;
  double minorStep = 2.0f * M3D_PI / numMinor;
  int i, j;

  for (i = 0; i < numMajor; ++i) {
    double a0 = i * majorStep;
    double a1 = a0 + majorStep;
    GLfloat x0 = (GLfloat)cos(a0);
    GLfloat y0 = (GLfloat)sin(a0);
    GLfloat x1 = (GLfloat)cos(a1);
    GLfloat y1 = (GLfloat)sin(a1);

    glBegin(GL_TRIANGLE_STRIP);
    for (j = 0; j <= numMinor; ++j) {
      double b = j * minorStep;
      GLfloat c = (GLfloat)cos(b);
      GLfloat r = minorRadius * c + majorRadius;
      GLfloat z = minorRadius * (GLfloat)sin(b);

      // First point
      glTexCoord2f((float)(i) / (float)(numMajor),
                   (float)(j) / (float)(numMinor));
      vNormal[0] = x0 * c;
      vNormal[1] = y0 * c;
      vNormal[2] = z / minorRadius;
      m3dNormalizeVector(vNormal);
      glNormal3fv(vNormal);
      glVertex3f(x0 * r, y0 * r, z);

      glTexCoord2f((float)(i + 1) / (float)(numMajor),
                   (float)(j) / (float)(numMinor));
      vNormal[0] = x1 * c;
      vNormal[1] = y1 * c;
      vNormal[2] = z / minorRadius;
      m3dNormalizeVector(vNormal);
      glNormal3fv(vNormal);
      glVertex3f(x1 * r, y1 * r, z);
    }
    glEnd();
  }
}

// For best results, put this in a display list
// Draw a sphere at the origin
void gltDrawSphere(GLfloat fRadius, GLint iSlices, GLint iStacks) {
  GLfloat drho = (GLfloat)(3.141592653589) / (GLfloat)iStacks;
  GLfloat dtheta = 2.0f * (GLfloat)(3.141592653589) / (GLfloat)iSlices;
  GLfloat ds = 1.0f / (GLfloat)iSlices;
  GLfloat dt = 1.0f / (GLfloat)iStacks;
  GLfloat t = 1.0f;
  GLfloat s = 0.0f;
  GLint i, j;  // Looping variables

  for (i = 0; i < iStacks; i++) {
    GLfloat rho = (GLfloat)i * drho;
    GLfloat srho = (GLfloat)(sin(rho));
    GLfloat crho = (GLfloat)(cos(rho));
    GLfloat srhodrho = (GLfloat)(sin(rho + drho));
    GLfloat crhodrho = (GLfloat)(cos(rho + drho));

    // Many sources of OpenGL sphere drawing code uses a triangle fan
    // for the caps of the sphere. This however introduces texturing
    // artifacts at the poles on some OpenGL implementations
    glBegin(GL_TRIANGLE_STRIP);
    s = 0.0f;
    for (j = 0; j <= iSlices; j++) {
      GLfloat theta = (j == iSlices) ? 0.0f : j * dtheta;
      GLfloat stheta = (GLfloat)(-sin(theta));
      GLfloat ctheta = (GLfloat)(cos(theta));

      GLfloat x = stheta * srho;
      GLfloat y = ctheta * srho;
      GLfloat z = crho;

      glTexCoord2f(s, t);
      glNormal3f(x, y, z);
      glVertex3f(x * fRadius, y * fRadius, z * fRadius);

      x = stheta * srhodrho;
      y = ctheta * srhodrho;
      z = crhodrho;
      glTexCoord2f(s, t - dt);
      s += ds;
      glNormal3f(x, y, z);
      glVertex3f(x * fRadius, y * fRadius, z * fRadius);
    }
    glEnd();

    t -= dt;
  }
}

// Define targa header. This is only used locally.
#pragma pack(1)
typedef struct {
  GLbyte identsize;     // Size of ID field that follows header (0)
  GLbyte colorMapType;  // 0 = None, 1 = paletted
  GLbyte imageType;     // 0 = none, 1 = indexed, 2 = rgb, 3 = grey, +8=rle
  unsigned short colorMapStart;   // First colour map entry
  unsigned short colorMapLength;  // Number of colors
  unsigned char colorMapBits;     // bits per palette entry
  unsigned short xstart;          // image x origin
  unsigned short ystart;          // image y origin
  unsigned short width;           // width in pixels
  unsigned short height;          // height in pixels
  GLbyte bits;                    // bits per pixel (8 16, 24, 32)
  GLbyte descriptor;              // image descriptor
} TGAHEADER;
#pragma pack(8)

////////////////////////////////////////////////////////////////////
// Capture the current viewport and save it as a targa file.
// Be sure and call SwapBuffers for double buffered contexts or
// glFinish for single buffered contexts before calling this function.
// Returns 0 if an error occurs, or 1 on success.
GLint gltWriteTGA(const char* szFileName) {
  FILE* pFile;          // File pointer
  TGAHEADER tgaHeader;  // TGA file header
  GLint iViewport[4];   // Viewport in pixels
  GLenum lastBuffer;    // Storage for the current read buffer setting

  // Get the viewport dimensions
  glGetIntegerv(GL_VIEWPORT, iViewport);

  // How big is the image going to be (targas are tightly packed)
  std::vector<GLubyte> bits(size_t{3} * iViewport[2] * iViewport[3]);

  // Read bits from color buffer
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glPixelStorei(GL_PACK_ROW_LENGTH, 0);
  glPixelStorei(GL_PACK_SKIP_ROWS, 0);
  glPixelStorei(GL_PACK_SKIP_PIXELS, 0);

  // Get the current read buffer setting and save it. Switch to
  // the front buffer and do the read operation. Finally, restore
  // the read buffer state
  glGetIntegerv(GL_READ_BUFFER, (GLint*)&lastBuffer);
  glReadBuffer(GL_FRONT);
  glReadPixels(0,
               0,
               iViewport[2],
               iViewport[3],
               GL_BGR_EXT,
               GL_UNSIGNED_BYTE,
               bits.data());
  glReadBuffer(lastBuffer);

  // Initialize the Targa header
  tgaHeader.identsize = 0;
  tgaHeader.colorMapType = 0;
  tgaHeader.imageType = 2;
  tgaHeader.colorMapStart = 0;
  tgaHeader.colorMapLength = 0;
  tgaHeader.colorMapBits = 0;
  tgaHeader.xstart = 0;
  tgaHeader.ystart = 0;
  tgaHeader.width = iViewport[2];
  tgaHeader.height = iViewport[3];
  tgaHeader.bits = 24;
  tgaHeader.descriptor = 0;

  // Do byte swap for big vs little endian
#ifdef __APPLE__
  LITTLE_ENDIAN_WORD(&tgaHeader.colorMapStart);
  LITTLE_ENDIAN_WORD(&tgaHeader.colorMapLength);
  LITTLE_ENDIAN_WORD(&tgaHeader.xstart);
  LITTLE_ENDIAN_WORD(&tgaHeader.ystart);
  LITTLE_ENDIAN_WORD(&tgaHeader.width);
  LITTLE_ENDIAN_WORD(&tgaHeader.height);
#endif

  // Attempt to open the file
  pFile = fopen(szFileName, "wb");
  if (pFile == NULL) return 0;

  // Write the header
  fwrite(&tgaHeader, sizeof(TGAHEADER), 1, pFile);

  // Write the image data
  fwrite(bits.data(), bits.size(), 1, pFile);
  fclose(pFile);

  // Success!
  return 1;
}

namespace {

////////////////////////////////////////////////////////////////////
// Read a targa file, or nothing when it is missing, cut short, or not one of
// the pretty vanilla targas this understands: 8, 24, or 32 bit color only, no
// palettes, no RLE encoding.
std::optional<GltImage> ReadTGA(const char* szFileName) {
  std::ifstream file{szFileName, std::ios::binary};
  TGAHEADER tgaHeader;
  if (!file.read(reinterpret_cast<char*>(&tgaHeader), sizeof(tgaHeader))) {
    return std::nullopt;
  }

  GltImage image;
  image.width = tgaHeader.width;
  image.height = tgaHeader.height;

  // Set OpenGL format expected
  switch (tgaHeader.bits) {
    case 24:  // Most likely case
      image.format = GL_BGR_EXT;
      image.components = GL_RGB8;
      break;
    case 32:
      image.format = GL_BGRA_EXT;
      image.components = GL_RGBA8;
      break;
    case 8:
      image.format = GL_LUMINANCE;
      image.components = GL_LUMINANCE8;
      break;
    default:
      return std::nullopt;
  }

  // This should catch RLE or other weird formats that I don't want to
  // recognize
  image.pixels.resize(size_t{tgaHeader.width} * tgaHeader.height *
                      (tgaHeader.bits / 8));
  if (!file.read(reinterpret_cast<char*>(image.pixels.data()),
                 static_cast<std::streamsize>(image.pixels.size()))) {
    return std::nullopt;
  }
  return image;
}

}  // namespace

GltImage gltLoadImage(const char* szFileName) {
  std::optional<GltImage> image = ReadTGA(szFileName);
  if (!image) {
    fprintf(stderr, "Unable to load \"%s\"\n", szFileName);
    Sleep(5000);
    exit(1);
  }
  return *std::move(image);
}

GLbyte* gltLoadTGA(const char* szFileName,
                   GLint* iWidth,
                   GLint* iHeight,
                   GLint* iComponents,
                   GLenum* eFormat) {
  const std::optional<GltImage> image = ReadTGA(szFileName);
  const GltImage found = image.value_or(GltImage{});
  *iWidth = found.width;
  *iHeight = found.height;
  *iComponents = found.components;
  *eFormat = found.format;
  if (!image) return NULL;

  GLbyte* pBits = (GLbyte*)malloc(found.pixels.size());
  if (pBits != NULL) memcpy(pBits, found.pixels.data(), found.pixels.size());
  return pBits;
}
