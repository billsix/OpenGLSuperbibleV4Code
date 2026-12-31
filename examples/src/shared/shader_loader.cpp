// shader_loader.cpp
// Reads, compiles, links and validates the GLSL shaders of a demo.

#include "shader_loader.h"

#include <stdio.h>
#include <stdlib.h>

#include <fstream>
#include <iterator>
#include <vector>

namespace {

// Prints what went wrong and OpenGL's info log, then ends the program. The
// Sleep keeps the console window of a Windows build open long enough to read.
[[noreturn]] void FailWithInfoLog(const std::string& what,
                                  const std::vector<GLchar>& infoLog) {
  fprintf(stderr, "%s\nInfo log: %s\n", what.c_str(), infoLog.data());
  Sleep(10000);
  exit(1);
}

// The info log of a shader or a program object. Its length counts the null at
// the end and is 0 when there is no log, so there is always room for a null.
std::vector<GLchar> ShaderInfoLog(GLuint shader) {
  GLint length = 0;
  glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
  std::vector<GLchar> infoLog(length + 1);
  glGetShaderInfoLog(shader, length + 1, nullptr, infoLog.data());
  return infoLog;
}

std::vector<GLchar> ProgramInfoLog(GLuint program) {
  GLint length = 0;
  glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
  std::vector<GLchar> infoLog(length + 1);
  glGetProgramInfoLog(program, length + 1, nullptr, infoLog.data());
  return infoLog;
}

}  // namespace

GLuint gltLoadShader(GLenum type, const std::string& fileName) {
  std::ifstream file{fileName};
  if (!file) {
    fprintf(stderr, "Unable to load \"%s\"\n", fileName.c_str());
    Sleep(5000);
    exit(1);
  }
  const std::string source{std::istreambuf_iterator<char>{file},
                           std::istreambuf_iterator<char>{}};

  const GLuint shader = glCreateShader(type);
  const GLchar* const sourceStart = source.c_str();
  glShaderSource(shader, 1, &sourceStart, nullptr);
  glCompileShader(shader);

  GLint success = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (!success) {
    FailWithInfoLog("Error compiling \"" + fileName + "\"!",
                    ShaderInfoLog(shader));
  }
  return shader;
}

GLuint gltLinkProgram(std::initializer_list<GLuint> shaders) {
  const GLuint program = glCreateProgram();
  for (const GLuint shader : shaders) glAttachShader(program, shader);
  glLinkProgram(program);

  GLint success = GL_FALSE;
  glGetProgramiv(program, GL_LINK_STATUS, &success);
  if (!success) {
    FailWithInfoLog("Error in program linkage!", ProgramInfoLog(program));
  }
  return program;
}

void gltValidateProgram(GLuint program) {
  glValidateProgram(program);

  GLint success = GL_FALSE;
  glGetProgramiv(program, GL_VALIDATE_STATUS, &success);
  if (!success) {
    FailWithInfoLog("Error in program validation!", ProgramInfoLog(program));
  }
}
