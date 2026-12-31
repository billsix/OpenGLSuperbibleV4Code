/*
 *  VBOMesh.h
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
 *
 *  Very similiar to CTriangleMesh, except the final arrays are stored in Vertex
 * buffer objects Before anybody flames me, bear in mind this is not a book on
 * object oriented programming, and I'm trying to be nice to the C people ;-)
 *  Yes, I know all about inheritance, and it's all good....
 */

#ifndef VBOMESH_HEADER
#define VBOMESH_HEADER

#include "gltools.h"
#include "math3d.h"

#include <array>
#include <vector>

constexpr int VERTEX_DATA = 0;
constexpr int NORMAL_DATA = 1;
constexpr int TEXTURE_DATA = 2;
constexpr int INDEX_DATA = 3;

class CVBOMesh {
 public:
  CVBOMesh(void) = default;
  ~CVBOMesh(void);

  // The buffer objects belong to one mesh, so a mesh is never copied
  CVBOMesh(const CVBOMesh&) = delete;
  CVBOMesh& operator=(const CVBOMesh&) = delete;

  // Use these three functions to add triangles
  void BeginMesh(GLuint nMaxVerts);
  void AddTriangle(M3DVector3f vVerts[3],
                   M3DVector3f vNorms[3],
                   M3DVector2f vTexCoords[3]);
  void EndMesh(void);

  // Useful for statistics
  inline GLuint GetIndexCount(void) { return nNumIndexes; }
  inline GLuint GetVertexCount(void) { return nNumVerts; }

  // In place scale of the vertices
  void Scale(GLfloat fScaleValue);

  // Draw - make sure you call glEnableClientState for these arrays
  void Draw(void);

 protected:
  std::vector<GLushort> indexes;              // Array of indexes
  std::vector<std::array<GLfloat, 3>> verts;  // Array of vertices
  std::vector<std::array<GLfloat, 3>> norms;  // Array of normals
  // Array of texture coordinates
  std::vector<std::array<GLfloat, 2>> texCoords;

  // EndMesh moves the arrays to the buffer objects, so the counts are kept
  GLuint nNumIndexes = 0;  // Number of indexes currently used
  GLuint nNumVerts = 0;    // Number of vertices actually used

  GLuint bufferObjects[4] = {0, 0, 0, 0};
};

#endif
