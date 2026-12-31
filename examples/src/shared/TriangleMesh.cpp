/*
 *  TriangleMesh.cpp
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

#include "TriangleMesh.h"

////////////////////////////////////////////////////////////
// Start assembling a mesh. You need to specify a maximum amount
// of indexes that you expect, so that the arrays are allocated once.
// EndMesh gives back any unneeded memory.
void CTriangleMesh::BeginMesh(GLuint nMaxVerts) {
  // Just in case this gets called more than once...
  indexes.clear();
  verts.clear();
  norms.clear();
  texCoords.clear();

  indexes.reserve(nMaxVerts);
  verts.reserve(nMaxVerts);
  norms.reserve(nMaxVerts);
  texCoords.reserve(nMaxVerts);
}

/////////////////////////////////////////////////////////////////
// Add a triangle to the mesh. This searches the current list for identical
// (well, almost identical - these are floats you know...) verts. If one is
// found, it is added to the index array. If not, it is added to both the index
// array and the vertex array grows by one as well.
void CTriangleMesh::AddTriangle(M3DVector3f vVerts[3],
                                M3DVector3f vNorms[3],
                                M3DVector2f vTexCoords[3]) {
  constexpr float e = 0.000001;  // How small a difference to equate

  // First thing we do is make sure the normals are unit length!
  // It's almost always a good idea to work with pre-normalized normals
  m3dNormalizeVector(vNorms[0]);
  m3dNormalizeVector(vNorms[1]);
  m3dNormalizeVector(vNorms[2]);

  // Search for match - triangle consists of three verts
  for (GLuint iVertex = 0; iVertex < 3; iVertex++) {
    size_t iMatch = 0;
    for (iMatch = 0; iMatch < verts.size(); iMatch++) {
      // If the vertex positions are the same
      if (m3dCloseEnough(verts[iMatch][0], vVerts[iVertex][0], e) &&
          m3dCloseEnough(verts[iMatch][1], vVerts[iVertex][1], e) &&
          m3dCloseEnough(verts[iMatch][2], vVerts[iVertex][2], e) &&

          // AND the Normal is the same...
          m3dCloseEnough(norms[iMatch][0], vNorms[iVertex][0], e) &&
          m3dCloseEnough(norms[iMatch][1], vNorms[iVertex][1], e) &&
          m3dCloseEnough(norms[iMatch][2], vNorms[iVertex][2], e) &&

          // And Texture is the same...
          m3dCloseEnough(texCoords[iMatch][0], vTexCoords[iVertex][0], e) &&
          m3dCloseEnough(texCoords[iMatch][1], vTexCoords[iVertex][1], e)) {
        // Then add the index only
        indexes.push_back(static_cast<GLushort>(iMatch));
        break;
      }
    }

    // No match for this vertex, add to end of list
    if (iMatch == verts.size()) {
      const GLfloat* v = vVerts[iVertex];
      const GLfloat* n = vNorms[iVertex];
      const GLfloat* s = vTexCoords[iVertex];
      verts.push_back({v[0], v[1], v[2]});
      norms.push_back({n[0], n[1], n[2]});
      texCoords.push_back({s[0], s[1]});
      indexes.push_back(static_cast<GLushort>(iMatch));
    }
  }
}

//////////////////////////////////////////////////////////////////
// Compact the data. This is a nice utility, but you should really
// save the results of the indexing for future use if the model data
// is static (doesn't change).
void CTriangleMesh::EndMesh(void) {
  indexes.shrink_to_fit();
  verts.shrink_to_fit();
  norms.shrink_to_fit();
  texCoords.shrink_to_fit();
}
