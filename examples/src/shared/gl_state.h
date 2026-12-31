// gl_state.h
// Scope guards for the OpenGL state a demo sets and then puts back.
//
// A guard is an object that makes one change to OpenGL's state when it is
// created and undoes it when it is destroyed, at the closing brace of the block
// it is in. The braces show how long the change lasts:
//
//   {
//     const gl_state::Disabled disabled{GL_DEPTH_TEST, GL_LIGHTING};
//     const gl_state::PushedMatrix pushed_matrix;
//     glMultMatrixf(mShadowMatrix);
//     DrawInhabitants(1);
//   }  // here glPopMatrix, and then both capabilities as they were
//
// Give every guard a name. "gl_state::PushedMatrix{};" makes an object that is
// destroyed at the semicolon, so the matrix is popped before anything is drawn;
// the compiler warns about it. Guards in one block are undone last first.
//
// github.com/billsix/geometricalgebra has the same guards for Python, as
// context managers (src/gacalc/gl/gl_state.py).

#ifndef GL_STATE_HEADER
#define GL_STATE_HEADER

#include "gltools.h"

#include <initializer_list>
#include <utility>
#include <vector>

namespace gl_state {

// glPushMatrix, then glPopMatrix. The pop acts on the matrix stack that is
// current at the closing brace: a block that changes glMatrixMode changes it
// back before it ends.
class PushedMatrix {
 public:
  [[nodiscard]] PushedMatrix() { glPushMatrix(); }
  ~PushedMatrix() { glPopMatrix(); }
  PushedMatrix(const PushedMatrix&) = delete;
  PushedMatrix& operator=(const PushedMatrix&) = delete;
};

// glPushAttrib, then glPopAttrib.
class PushedAttributes {
 public:
  [[nodiscard]] explicit PushedAttributes(GLbitfield groups) {
    glPushAttrib(groups);
  }
  ~PushedAttributes() { glPopAttrib(); }
  PushedAttributes(const PushedAttributes&) = delete;
  PushedAttributes& operator=(const PushedAttributes&) = delete;
};

// Remembers whether each capability is on, and at the end of the block turns it
// on or off to match. Enabled and Disabled, below, are the two ways to use it.
class SavedCapabilities {
 public:
  SavedCapabilities(const SavedCapabilities&) = delete;
  SavedCapabilities& operator=(const SavedCapabilities&) = delete;

 protected:
  explicit SavedCapabilities(std::initializer_list<GLenum> capabilities) {
    for (const GLenum capability : capabilities) {
      saved_.emplace_back(capability, glIsEnabled(capability) == GL_TRUE);
    }
  }
  ~SavedCapabilities() {
    for (const auto& [capability, was_on] : saved_) {
      if (was_on) {
        glEnable(capability);
      } else {
        glDisable(capability);
      }
    }
  }

 private:
  std::vector<std::pair<GLenum, bool>> saved_;
};

// Texture capabilities (GL_TEXTURE_2D, GL_TEXTURE_GEN_S, ...) belong to the
// active texture unit, so with Enabled and Disabled the unit that is active at
// the closing brace has to be the one that was active at the guard.

// Turns capabilities on; afterwards each is as it was.
class Enabled : public SavedCapabilities {
 public:
  [[nodiscard]] Enabled(std::initializer_list<GLenum> capabilities)
      : SavedCapabilities{capabilities} {
    for (const GLenum capability : capabilities) glEnable(capability);
  }
};

// Turns capabilities off; afterwards each is as it was.
class Disabled : public SavedCapabilities {
 public:
  [[nodiscard]] Disabled(std::initializer_list<GLenum> capabilities)
      : SavedCapabilities{capabilities} {
    for (const GLenum capability : capabilities) glDisable(capability);
  }
};

// Makes a shader program current; afterwards none is.
class UsedProgram {
 public:
  [[nodiscard]] explicit UsedProgram(GLuint program) { glUseProgram(program); }
  ~UsedProgram() { glUseProgram(0); }
  UsedProgram(const UsedProgram&) = delete;
  UsedProgram& operator=(const UsedProgram&) = delete;
};

// Binds a buffer to a target; afterwards none is bound to it.
class BoundBuffer {
 public:
  [[nodiscard]] BoundBuffer(GLenum target, GLuint buffer) : target_{target} {
    glBindBuffer(target, buffer);
  }
  ~BoundBuffer() { glBindBuffer(target_, 0); }
  BoundBuffer(const BoundBuffer&) = delete;
  BoundBuffer& operator=(const BoundBuffer&) = delete;

 private:
  GLenum target_;
};

// Draws into a framebuffer object; afterwards into the window again. The
// viewport is not changed.
class BoundFramebuffer {
 public:
  [[nodiscard]] explicit BoundFramebuffer(GLuint framebuffer) {
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, framebuffer);
  }
  ~BoundFramebuffer() { glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0); }
  BoundFramebuffer(const BoundFramebuffer&) = delete;
  BoundFramebuffer& operator=(const BoundFramebuffer&) = delete;
};

}  // namespace gl_state

#endif  // GL_STATE_HEADER
