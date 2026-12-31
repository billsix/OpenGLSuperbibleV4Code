/*
 *  TriangleMesh.h
 *  OpenGL SuperBible
 *
 *  Copyright 2007 Richard S. Wright Jr.. All rights reserved.
 *  This class allows you to simply add triangles as if this class were a
 *  container. The AddTriangle() function searches the current list of triangles
 *  and determines if the vertex/normal/texcoord is a duplicate. If so, it addes
 *  an entry to the index array instead of the list of vertices.
 *  When finished, call EndMesh() to free up extra unneeded memory that is
 * reserved as workspace when you call BeginMesh().
 *
 *  This class can easily be extended to contain other vertex attributes, and to
 *  save itself and load itself from disk (thus forming the beginnings of a
 * custom model file format).
 */

#ifndef TRIANGLEMESH_HEADER
#define TRIANGLEMESH_HEADER

#include "gltools.h"
#include "math3d.h"

#include <array>
#include <vector>

class CTriangleMesh {
 public:
  // Use these three functions to add triangles
  void BeginMesh(GLuint nMaxVerts);
  void AddTriangle(M3DVector3f vVerts[3],
                   M3DVector3f vNorms[3],
                   M3DVector2f vTexCoords[3]);
  void EndMesh(void);

  // Useful for statistics
  inline GLuint GetIndexCount(void) {
    return static_cast<GLuint>(indexes.size());
  }
  inline GLuint GetVertexCount(void) {
    return static_cast<GLuint>(verts.size());
  }

  // In place scale of the vertices
  void Scale(GLfloat fScaleValue) {
    for (std::array<GLfloat, 3>& vert : verts) {
      m3dScaleVector3(vert.data(), fScaleValue);
    }
  }

  // Draw - make sure you call glEnableClientState for these arrays
  void Draw(void) {
    // Here's where the data is now
    glVertexPointer(3, GL_FLOAT, 0, verts.data());
    glNormalPointer(GL_FLOAT, 0, norms.data());
    glTexCoordPointer(2, GL_FLOAT, 0, texCoords.data());

    // Draw them
    glDrawElements(GL_TRIANGLES,
                   GetIndexCount(),
                   GL_UNSIGNED_SHORT,
                   indexes.data());
  }

 protected:
  std::vector<GLushort> indexes;              // Array of indexes
  std::vector<std::array<GLfloat, 3>> verts;  // Array of vertices
  std::vector<std::array<GLfloat, 3>> norms;  // Array of normals
  // Array of texture coordinates
  std::vector<std::array<GLfloat, 2>> texCoords;
};

#endif
