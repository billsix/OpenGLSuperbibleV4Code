/*
 *  VBOMesh.cpp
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

#include "VBOMesh.h"

////////////////////////////////////////////////////////////
// Delete the buffer objects. A name of 0, of a mesh never ended, is ignored.
CVBOMesh::~CVBOMesh() { glDeleteBuffers(4, bufferObjects); }

////////////////////////////////////////////////////////////
// Start assembling a mesh. You need to specify a maximum amount
// of indexes that you expect, so that the arrays are allocated once.
// EndMesh gives back any unneeded memory.
void CVBOMesh::BeginMesh(GLuint nMaxVerts) {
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
void CVBOMesh::AddTriangle(M3DVector3f vVerts[3],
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
void CVBOMesh::EndMesh() {
  nNumIndexes = static_cast<GLuint>(indexes.size());
  nNumVerts = static_cast<GLuint>(verts.size());

  // Create the buffer objects
  glGenBuffers(4, bufferObjects);

  // Copy data to video memory
  // Vertex data
  glBindBuffer(GL_ARRAY_BUFFER, bufferObjects[VERTEX_DATA]);
  glBufferData(GL_ARRAY_BUFFER,
               sizeof(GLfloat) * nNumVerts * 3,
               verts.data(),
               GL_STATIC_DRAW);

  // Normal data
  glBindBuffer(GL_ARRAY_BUFFER, bufferObjects[NORMAL_DATA]);
  glBufferData(GL_ARRAY_BUFFER,
               sizeof(GLfloat) * nNumVerts * 3,
               norms.data(),
               GL_STATIC_DRAW);

  // Texture coordinates
  glBindBuffer(GL_ARRAY_BUFFER, bufferObjects[TEXTURE_DATA]);
  glBufferData(GL_ARRAY_BUFFER,
               sizeof(GLfloat) * nNumVerts * 2,
               texCoords.data(),
               GL_STATIC_DRAW);

  // Indexes
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufferObjects[INDEX_DATA]);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               sizeof(GLushort) * nNumIndexes,
               indexes.data(),
               GL_STATIC_DRAW);

  // The buffer objects have the data now: give the memory back
  indexes.clear();
  indexes.shrink_to_fit();
  verts.clear();
  verts.shrink_to_fit();
  norms.clear();
  norms.shrink_to_fit();
  texCoords.clear();
  texCoords.shrink_to_fit();
}

//////////////////////////////////////////////////////////////////////////
// Draw - make sure you call glEnableClientState for these arrays
void CVBOMesh::Draw() {
  // The last argument of each call is an offset into the bound buffer, not a
  // pointer. NOLINTBEGIN(modernize-use-nullptr)

  // Here's where the data is now
  glBindBuffer(GL_ARRAY_BUFFER, bufferObjects[VERTEX_DATA]);
  glVertexPointer(3, GL_FLOAT, 0, 0);

  // Normal data
  glBindBuffer(GL_ARRAY_BUFFER, bufferObjects[NORMAL_DATA]);
  glNormalPointer(GL_FLOAT, 0, 0);

  // Texture coordinates
  glBindBuffer(GL_ARRAY_BUFFER, bufferObjects[TEXTURE_DATA]);
  glTexCoordPointer(2, GL_FLOAT, 0, 0);

  // Indexes
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufferObjects[INDEX_DATA]);
  glDrawElements(GL_TRIANGLES, nNumIndexes, GL_UNSIGNED_SHORT, 0);
  // NOLINTEND(modernize-use-nullptr)
}

///////////////////////////////////////////////////////////////////////////
// Scale of the vertices. The only way to do this is to map the VBO back
// into client memory, then back again
void CVBOMesh::Scale(GLfloat fScaleValue) {
  glBindBuffer(GL_ARRAY_BUFFER, bufferObjects[VERTEX_DATA]);
  M3DVector3f* pVertexData =
      (M3DVector3f*)glMapBuffer(GL_ARRAY_BUFFER, GL_READ_WRITE);

  if (pVertexData != nullptr) {
    for (GLuint i = 0; i < nNumVerts; i++)
      m3dScaleVector3(pVertexData[i], fScaleValue);

    glUnmapBuffer(GL_ARRAY_BUFFER);
  }
}
