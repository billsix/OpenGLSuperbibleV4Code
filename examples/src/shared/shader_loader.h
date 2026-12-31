// shader_loader.h
// Reads, compiles, links and validates the GLSL shaders of a demo.
//
// Each function does one step of the sequence that chapt15/shaders writes out
// in full. A demo cannot go on without its shaders, so a step that fails prints
// OpenGL's info log to stderr and ends the program with status 1.

#ifndef SHADER_LOADER_HEADER
#define SHADER_LOADER_HEADER

#include "gltools.h"

#include <initializer_list>
#include <string>

// Reads a shader's source from a file and compiles it. The type is
// GL_VERTEX_SHADER or GL_FRAGMENT_SHADER. Returns the shader's name.
[[nodiscard]] GLuint gltLoadShader(GLenum type, const std::string& fileName);

// Attaches the shaders to a new program object and links it. Returns the
// program's name.
[[nodiscard]] GLuint gltLinkProgram(std::initializer_list<GLuint> shaders);

// Checks that the program can run with OpenGL's state as it is now. Call it
// before the first use, with the textures and uniforms already set.
void gltValidateProgram(GLuint program);

#endif  // SHADER_LOADER_HEADER
