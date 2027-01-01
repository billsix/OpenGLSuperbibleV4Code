// bumpmap.cpp
// OpenGL SuperBible, Chapter 17
// Demonstrates shader-based bump mapping
// Program by Benjamin Lipchak

#include "../../shared/gltools.h"  // OpenGL toolkit
#include "../../shared/shader_loader.h"

#include "../../shared/glframe.h"  // OpenGL toolkit

#include <stdio.h>

#include <numbers>

#include <format>

constexpr float PI = std::numbers::pi_v<float>;
constexpr int BUMPMAP = 0;
constexpr int SHOWBUMP = 1;
constexpr int TOTAL_SHADER_SETS = 2;

constexpr int BOX = 0;
constexpr int CYLINDER = 1;
constexpr int TORUS = 2;
constexpr int TOTAL_SHAPES = 3;

constexpr int RIVETS = 0;
constexpr int PYRAMIDS = 1;
constexpr int TOTAL_BUMPMAPS = 2;

GLuint fShader[TOTAL_SHADER_SETS];  // shader object names
GLuint vShader[TOTAL_SHADER_SETS];
GLuint progObj[TOTAL_SHADER_SETS];
GLboolean needsValidation[TOTAL_SHADER_SETS];
constexpr const char* shaderNames[TOTAL_SHADER_SETS] = {"bumpmap", "showbump"};
constexpr const char* shapeNames[TOTAL_SHAPES] = {"box", "cylinder", "torus"};
constexpr const char* bumpmapNames[TOTAL_BUMPMAPS] = {"rivets", "pyramids"};

GLint whichShader = BUMPMAP;  // current shader
GLint whichShape = BOX;       // current shape
GLint whichBumpmap = RIVETS;  // current bumpmap

GLint windowWidth = 512;  // window size
GLint windowHeight = 512;

GLint mainMenu, shapeMenu, shaderMenu, bumpmapMenu;

GLint maxTexSize;  // maximum allowed size for 1D/2D texture

GLfloat cameraPos[] = {0.0f, 125.0f, -200.0f, 1.0f};
GLfloat lightPos0[3];

GLfloat lightRotation = 90.0f;

// 2D raised rivets and divets
GLvoid CreateRivetMap() {
  GLfloat texels[128 * 128 * 4];
  const GLint texSize = (maxTexSize > 128) ? 128 : maxTexSize;

  for (GLint v = 0; v < texSize; v++) {
    const GLfloat y = ((GLfloat)v - (((GLfloat)texSize - 1.0f) * 0.5f)) /
                      (((GLfloat)texSize - 1.0f) * 0.5f);

    for (GLint u = 0; u < texSize; u++) {
      const GLfloat x = ((GLfloat)u - (((GLfloat)texSize - 1.0f) * 0.5f)) /
                        (((GLfloat)texSize - 1.0f) * 0.5f);
      const GLfloat radius = (x * x) + (y * y);

      if (radius <= 0.64f) {
        const GLfloat nx = x * 1.25f;
        const GLfloat ny = y * 1.25f;
        const GLfloat nz = (GLfloat)sqrt(0.64 - radius) * 1.25f;
        const GLfloat scale = 1.0f / sqrt((nx * nx) + (ny * ny) + (nz * nz));

        texels[(v * texSize * 4) + (u * 4) + 0] = (nx * scale * 0.5f) + 0.5f;
        texels[(v * texSize * 4) + (u * 4) + 1] = (ny * scale * 0.5f) + 0.5f;
        texels[(v * texSize * 4) + (u * 4) + 2] = (nz * scale * 0.5f) + 0.5f;
        texels[(v * texSize * 4) + (u * 4) + 3] = 1.0f;
      } else {
        texels[(v * texSize * 4) + (u * 4) + 0] = 0.0f;
        texels[(v * texSize * 4) + (u * 4) + 1] = 0.0f;
        texels[(v * texSize * 4) + (u * 4) + 2] = 1.0f;
        texels[(v * texSize * 4) + (u * 4) + 3] = 1.0f;
      }
    }
  }

  glTexImage2D(GL_TEXTURE_2D,
               0,
               GL_RGBA16,
               texSize,
               texSize,
               0,
               GL_RGBA,
               GL_FLOAT,
               texels);
}

// 2D raised pyramids
GLvoid CreatePyramidMap() {
  GLfloat texels[128 * 128 * 4];
  const GLint texSize = (maxTexSize > 128) ? 128 : maxTexSize;
  GLfloat nx, ny;

  for (GLint v = 0; v < texSize; v++) {
    const GLfloat y = ((GLfloat)v - (((GLfloat)texSize - 1.0f) * 0.5f)) /
                      (((GLfloat)texSize - 1.0f) * 0.5f);

    for (GLint u = 0; u < texSize; u++) {
      const GLfloat x = ((GLfloat)u - (((GLfloat)texSize - 1.0f) * 0.5f)) /
                        (((GLfloat)texSize - 1.0f) * 0.5f);

      if ((fabs(x) + fabs(y)) <= 0.8f) {
        if ((x >= 0) && (y >= 0)) {
          nx = 0.75f;
          ny = 0.75f;
        } else if ((x < 0) && (y >= 0)) {
          nx = -0.75f;
          ny = 0.75f;
        } else if ((x >= 0) && (y < 0)) {
          nx = 0.75f;
          ny = -0.75f;
        } else {
          nx = -0.75f;
          ny = -0.75f;
        }
        constexpr GLfloat nz = 1.0f;
        const GLfloat scale = 1.0f / sqrt((nx * nx) + (ny * ny) + (nz * nz));

        texels[(v * texSize * 4) + (u * 4) + 0] = (nx * scale * 0.5f) + 0.5f;
        texels[(v * texSize * 4) + (u * 4) + 1] = (ny * scale * 0.5f) + 0.5f;
        texels[(v * texSize * 4) + (u * 4) + 2] = (nz * scale * 0.5f) + 0.5f;
        texels[(v * texSize * 4) + (u * 4) + 3] = 1.0f;
      } else {
        texels[(v * texSize * 4) + (u * 4) + 0] = 0.0f;
        texels[(v * texSize * 4) + (u * 4) + 1] = 0.0f;
        texels[(v * texSize * 4) + (u * 4) + 2] = 1.0f;
        texels[(v * texSize * 4) + (u * 4) + 3] = 1.0f;
      }
    }
  }

  glTexImage2D(GL_TEXTURE_2D,
               0,
               GL_RGBA16,
               texSize,
               texSize,
               0,
               GL_RGBA,
               GL_FLOAT,
               texels);
}

// Compile shaders
void PrepareShader(GLint shaderNum) {
  const std::string name = shaderNames[shaderNum];
  vShader[shaderNum] =
      gltLoadShader(GL_VERTEX_SHADER, "./shaders/" + name + ".vs");
  fShader[shaderNum] =
      gltLoadShader(GL_FRAGMENT_SHADER, "./shaders/" + name + ".fs");
  progObj[shaderNum] = gltLinkProgram({vShader[shaderNum], fShader[shaderNum]});

  // Program object has changed, so we should revalidate
  needsValidation[shaderNum] = GL_TRUE;
}

void DrawCylinder(GLfloat radius,
                  GLfloat height,
                  GLint slices,
                  GLfloat xTexScale,
                  GLfloat yTexScale) {
  const GLfloat angleInc = (2.0f * PI) / (GLfloat)slices;

  glBegin(GL_QUAD_STRIP);

  for (GLint i = 0; i <= slices; i++) {
    glMultiTexCoord2f(GL_TEXTURE0, xTexScale * i / (GLfloat)slices, 0.0f);
    glMultiTexCoord3f(GL_TEXTURE1,
                      cos((angleInc * i) + (PI * 0.5f)),
                      0.0f,
                      sin((angleInc * i) + (PI * 0.5f)));  // tangent
    glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 1.0f, 0.0f);      // binormal
    glMultiTexCoord3f(GL_TEXTURE3,
                      cos(angleInc * i),
                      0.0f,
                      sin(angleInc * i));  // normal
    glVertex3f(radius * cos(angleInc * i),
               -height * 0.5f,
               radius * sin(angleInc * i));
    glMultiTexCoord2f(GL_TEXTURE0, xTexScale * i / (GLfloat)slices, yTexScale);
    glVertex3f(radius * cos(angleInc * i),
               height * 0.5f,
               radius * sin(angleInc * i));
  }

  glEnd();

  glBegin(GL_TRIANGLE_FAN);

  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, 1.0f, 0.0f, 0.0f);  // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 0.0f, 1.0f);  // binormal
  glMultiTexCoord3f(GL_TEXTURE3, 0.0f, 1.0f, 0.0f);  // normal
  glVertex3f(0.0f, height * 0.5f, 0.0f);

  for (GLint i = 0; i <= slices; i++) {
    glMultiTexCoord2f(GL_TEXTURE0,
                      xTexScale * cos(angleInc * i) * 0.159155f,
                      xTexScale * sin(angleInc * i) * 0.159155f);
    glVertex3f(radius * cos(angleInc * -i),
               height * 0.5f,
               radius * sin(angleInc * -i));
  }

  glEnd();

  glBegin(GL_TRIANGLE_FAN);

  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, -1.0f, 0.0f, 0.0f);  // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 0.0f, -1.0f);  // binormal
  glMultiTexCoord3f(GL_TEXTURE3, 0.0f, -1.0f, 0.0f);  // normal
  glVertex3f(0.0f, -height * 0.5f, 0.0f);

  for (GLint i = 0; i <= slices; i++) {
    glMultiTexCoord2f(GL_TEXTURE0,
                      xTexScale * cos(angleInc * i) * 0.159155f,
                      xTexScale * sin(angleInc * i) * 0.159155f);
    glVertex3f(radius * cos(angleInc * i),
               -height * 0.5f,
               radius * sin(angleInc * i));
  }

  glEnd();
}

void DrawTorus(GLfloat innerRadius,
               GLfloat ringRadius,
               GLint rings,
               GLint slices,
               GLfloat xTexScale,
               GLfloat yTexScale) {
  const GLfloat sliceAngleInc = (2.0f * PI) / (GLfloat)slices;
  const GLfloat ringAngleInc = (2.0f * PI) / (GLfloat)rings;

  for (GLint i = 0; i <= rings; i++) {
    glBegin(GL_QUAD_STRIP);

    for (GLint j = 0; j <= slices; j++) {
      glMultiTexCoord2f(GL_TEXTURE0,
                        xTexScale * (i + 1) / (GLfloat)rings,
                        yTexScale * j / (GLfloat)slices);
      glMultiTexCoord3f(
          GL_TEXTURE1,
          cos((ringAngleInc * (i + 1)) + (PI * 0.5f)),
          0.0f,
          sin((ringAngleInc * (i + 1)) + (PI * 0.5f)));  // tangent
      glMultiTexCoord3f(GL_TEXTURE2,
                        0.0f,
                        sin((sliceAngleInc * j) + (PI * 0.5f)),
                        0.0f);  // binormal
      glMultiTexCoord3f(GL_TEXTURE3,
                        cos(ringAngleInc * (i + 1)),
                        sin(sliceAngleInc * j),
                        sin(ringAngleInc * (i + 1)));  // normal
      glVertex3f(
          (innerRadius + ringRadius + (ringRadius * cos(sliceAngleInc * j))) *
              cos(ringAngleInc * (i + 1)),
          (ringRadius * sin(sliceAngleInc * j)),
          (innerRadius + ringRadius + (ringRadius * cos(sliceAngleInc * j))) *
              sin(ringAngleInc * (i + 1)));
      glMultiTexCoord2f(GL_TEXTURE0,
                        xTexScale * i / (GLfloat)rings,
                        yTexScale * j / (GLfloat)slices);
      glMultiTexCoord3f(GL_TEXTURE1,
                        cos((ringAngleInc * i) + (PI * 0.5f)),
                        0.0f,
                        sin((ringAngleInc * i) + (PI * 0.5f)));  // tangent
      glMultiTexCoord3f(GL_TEXTURE2,
                        0.0f,
                        sin((sliceAngleInc * j) + (PI * 0.5f)),
                        0.0f);  // binormal
      glMultiTexCoord3f(GL_TEXTURE3,
                        cos(ringAngleInc * i),
                        sin(sliceAngleInc * j),
                        sin(ringAngleInc * i));  // normal
      glVertex3f(
          (innerRadius + ringRadius + (ringRadius * cos(sliceAngleInc * j))) *
              cos(ringAngleInc * i),
          (ringRadius * sin(sliceAngleInc * j)),
          (innerRadius + ringRadius + (ringRadius * cos(sliceAngleInc * j))) *
              sin(ringAngleInc * i));
    }

    glEnd();
  }
}

void DrawBox(GLfloat size, GLfloat texScale) {
  size *= 0.5f;

  glBegin(GL_QUADS);
  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, 1.0f, 0.0f, 0.0f);   // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 1.0f, 0.0f);   // binormal
  glMultiTexCoord3f(GL_TEXTURE3, 0.0f, 0.0f, -1.0f);  // normal
  glVertex3f(-size, -size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, texScale);
  glVertex3f(-size, size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, texScale);
  glVertex3f(size, size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, 0.0f);
  glVertex3f(size, -size, -size);

  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, -1.0f, 0.0f, 0.0f);  // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 1.0f, 0.0f);   // binormal
  glMultiTexCoord3f(GL_TEXTURE3, 0.0f, 0.0f, 1.0f);   // normal
  glVertex3f(size, -size, size);
  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, texScale);
  glVertex3f(size, size, size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, texScale);
  glVertex3f(-size, size, size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, 0.0f);
  glVertex3f(-size, -size, size);

  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, 0.0f, 0.0f, 1.0f);  // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 1.0f, 0.0f);  // binormal
  glMultiTexCoord3f(GL_TEXTURE3, 1.0f, 0.0f, 0.0f);  // normal
  glVertex3f(size, -size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, texScale);
  glVertex3f(size, size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, texScale);
  glVertex3f(size, size, size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, 0.0f);
  glVertex3f(size, -size, size);

  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, 0.0f, 0.0f, -1.0f);  // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 1.0f, 0.0f);   // binormal
  glMultiTexCoord3f(GL_TEXTURE3, -1.0f, 0.0f, 0.0f);  // normal
  glVertex3f(-size, -size, size);
  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, texScale);
  glVertex3f(-size, size, size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, texScale);
  glVertex3f(-size, size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, 0.0f);
  glVertex3f(-size, -size, -size);

  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, 1.0f, 0.0f, 0.0f);  // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 0.0f, 1.0f);  // binormal
  glMultiTexCoord3f(GL_TEXTURE3, 0.0f, 1.0f, 0.0f);  // normal
  glVertex3f(-size, size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, texScale);
  glVertex3f(-size, size, size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, texScale);
  glVertex3f(size, size, size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, 0.0f);
  glVertex3f(size, size, -size);

  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, 0.0f);
  glMultiTexCoord3f(GL_TEXTURE1, 1.0f, 0.0f, 0.0f);   // tangent
  glMultiTexCoord3f(GL_TEXTURE2, 0.0f, 0.0f, -1.0f);  // binormal
  glMultiTexCoord3f(GL_TEXTURE3, 0.0f, -1.0f, 0.0f);  // normal
  glVertex3f(-size, -size, size);
  glMultiTexCoord2f(GL_TEXTURE0, 0.0f, texScale);
  glVertex3f(-size, -size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, texScale);
  glVertex3f(size, -size, -size);
  glMultiTexCoord2f(GL_TEXTURE0, texScale, 0.0f);
  glVertex3f(size, -size, size);
  glEnd();
}

// Called to draw scene objects
void DrawModels() {
  GLint uniformLoc = glGetUniformLocation(progObj[whichShader], "sampler0");
  if (uniformLoc != -1) {
    glUniform1i(uniformLoc, 0);
  }
  uniformLoc = glGetUniformLocation(progObj[whichShader], "lightPos0");
  if (uniformLoc != -1) {
    glUniform3fv(uniformLoc, 1, lightPos0);
  }

  // Draw box to demonstrate low-geometry, high-detail
  glColor3f(0.8f, 0.5f, 0.3f);
  switch (whichShape) {
    case CYLINDER:
      DrawCylinder(25.0f, 70.0f, 25, 20.0f, 10.0f);
      break;
    case TORUS:
      DrawTorus(20.0f, 15.0f, 50, 25, 40.0f, 12.0f);
      break;
    default:
      DrawBox(70.0f, 10.0f);
      break;
  }
}

// Called to draw scene
void RenderScene() {
  // Track camera angle
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(45.0f, 1.0f, 1.0f, 1000.0f);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  gluLookAt(cameraPos[0],
            cameraPos[1],
            cameraPos[2],
            0.0f,
            0.0f,
            0.0f,
            0.0f,
            1.0f,
            0.0f);

  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

  // Clear the window with current clearing color
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  // Validate our shader before first use
  if (needsValidation[whichShader]) {
    gltValidateProgram(progObj[whichShader]);
    needsValidation[whichShader] = GL_FALSE;
  }

  // Draw objects in the scene
  DrawModels();

  if (glGetError() != GL_NO_ERROR) fprintf(stderr, "GL Error!\n");

  // Flush drawing commands
  glutSwapBuffers();
}

// This function does any needed initialization on the rendering
// context.
void SetupRC() {
  fprintf(stdout, "Bump Mapping Demo\n\n");

  // Make sure required functionality is available!
  if (!GLEE_VERSION_2_0 &&
      (!GLEE_ARB_fragment_shader || !GLEE_ARB_vertex_shader ||
       !GLEE_ARB_shader_objects || !GLEE_ARB_shading_language_100)) {
    fprintf(stderr, "GLSL extensions not available!\n");
    Sleep(2000);
    exit(1);
  }

  // Make sure we have multitexture!
  if (!GLEE_VERSION_1_3 && !GLEE_ARB_multitexture) {
    fprintf(stderr,
            "Neither OpenGL 1.3 nor necessary"
            " extensions are available!\n");
    Sleep(2000);
    exit(1);
  }

  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);

  fprintf(stdout, "Controls:\n");
  fprintf(stdout, "\tRight-click for menu\n\n");
  fprintf(stdout, "\tR/L arrows\t+/- rotate lights\n\n");
  fprintf(stdout, "\tx/X\t\tMove +/- in x direction\n");
  fprintf(stdout, "\ty/Y\t\tMove +/- in y direction\n");
  fprintf(stdout, "\tz/Z\t\tMove +/- in z direction\n\n");
  fprintf(stdout, "\tq\t\tExit demo\n\n");

  // Black background
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

  // Misc. state
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glShadeModel(GL_SMOOTH);
  glEnable(GL_CULL_FACE);

  // Texture state
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, 0);
  glTexParameteri(GL_TEXTURE_2D,
                  GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
  CreateRivetMap();
  glBindTexture(GL_TEXTURE_2D, 1);
  glTexParameteri(GL_TEXTURE_2D,
                  GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
  CreatePyramidMap();
  glBindTexture(GL_TEXTURE_2D, 0);

  lightPos0[0] = 300.0f * cos(-lightRotation * PI / 180.0f);
  lightPos0[1] = 0.0f;
  lightPos0[2] = 300.0f * sin(-lightRotation * PI / 180.0f);

  // Load and compile shaders
  for (GLint i = 0; i < TOTAL_SHADER_SETS; i++) {
    PrepareShader(i);
  }

  // Install first shader
  glUseProgram(progObj[whichShader]);
}

void ProcessMenu(int value) {
  if (value >= (TOTAL_SHAPES + TOTAL_SHADER_SETS + 1)) {
    whichBumpmap = value - TOTAL_SHAPES - TOTAL_SHADER_SETS - 1;
    glutSetMenu(mainMenu);
    glutChangeToSubMenu(3,
                        std::format("Choose bumpmap (currently \"{}\")",
                                    bumpmapNames[whichBumpmap])
                            .c_str(),
                        bumpmapMenu);
    glBindTexture(GL_TEXTURE_2D, whichBumpmap);
  } else if (value >= (TOTAL_SHAPES + 1)) {
    whichShader = value - TOTAL_SHAPES - 1;
    glutSetMenu(mainMenu);
    glutChangeToSubMenu(2,
                        std::format("Choose shader (currently \"{}\")",
                                    shaderNames[whichShader])
                            .c_str(),
                        shaderMenu);
    glUseProgram(progObj[whichShader]);
  } else {
    whichShape = value - 1;
    glutSetMenu(mainMenu);
    glutChangeToSubMenu(
        1,
        std::format("Choose shape (currently \"{}\")", shapeNames[whichShape])
            .c_str(),
        shapeMenu);
  }

  // Refresh the Window
  glutPostRedisplay();
}

void KeyPressFunc(unsigned char key, int x, int y) {
  switch (key) {
    case 'x':
      cameraPos[0] += 5.0f;
      break;
    case 'X':
      cameraPos[0] -= 5.0f;
      break;
    case 'y':
      cameraPos[1] += 5.0f;
      break;
    case 'Y':
      cameraPos[1] -= 5.0f;
      break;
    case 'z':
      cameraPos[2] += 5.0f;
      break;
    case 'Z':
      cameraPos[2] -= 5.0f;
      break;
    case 'q':
    case 'Q':
    case 27: /* ESC */
      exit(0);
    default:
      break;
  }

  // Refresh the Window
  glutPostRedisplay();
}

void SpecialKeys(int key, int x, int y) {
  switch (key) {
    case GLUT_KEY_LEFT:
      lightRotation -= 5.0f;
      break;
    case GLUT_KEY_RIGHT:
      lightRotation += 5.0f;
      break;
    case GLUT_KEY_UP:
      cameraPos[1] += 5.0f;
      break;
    case GLUT_KEY_DOWN:
      cameraPos[1] -= 5.0f;
      break;
    default:
      break;
  }

  lightPos0[0] = 300.0f * cos(-lightRotation * PI / 180.0f);
  lightPos0[1] = 0.0f;
  lightPos0[2] = 300.0f * sin(-lightRotation * PI / 180.0f);

  // Refresh the Window
  glutPostRedisplay();
}

void ChangeSize(int w, int h) {
  windowWidth = w;
  windowHeight = h;
  glViewport(0, 0, windowWidth, windowHeight);
}

int main(int argc, char* argv[]) {
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
  glutInitWindowSize(windowWidth, windowHeight);
  glutCreateWindow("Bump Mapping Demo");
  glutReshapeFunc(ChangeSize);
  glutKeyboardFunc(KeyPressFunc);
  glutSpecialFunc(SpecialKeys);
  glutDisplayFunc(RenderScene);

  SetupRC();

  // Create the menus
  shapeMenu = glutCreateMenu(ProcessMenu);
  for (GLint i = 0; i < TOTAL_SHAPES; i++) {
    glutAddMenuEntry(std::format("\"{}\"", shapeNames[i]).c_str(), 1 + i);
  }

  shaderMenu = glutCreateMenu(ProcessMenu);
  for (GLint i = 0; i < TOTAL_SHADER_SETS; i++) {
    glutAddMenuEntry(std::format("\"{}\"", shaderNames[i]).c_str(),
                     1 + TOTAL_SHAPES + i);
  }

  bumpmapMenu = glutCreateMenu(ProcessMenu);
  for (GLint i = 0; i < TOTAL_BUMPMAPS; i++) {
    glutAddMenuEntry(std::format("\"{}\"", bumpmapNames[i]).c_str(),
                     1 + TOTAL_SHAPES + TOTAL_SHADER_SETS + i);
  }

  mainMenu = glutCreateMenu(ProcessMenu);
  glutAddSubMenu(
      std::format("Choose shape (currently \"{}\")", shapeNames[0]).c_str(),
      shapeMenu);
  glutAddSubMenu(
      std::format("Choose shader (currently \"{}\")", shaderNames[0]).c_str(),
      shaderMenu);
  glutAddSubMenu(
      std::format("Choose bumpmap (currently \"{}\")", bumpmapNames[0]).c_str(),
      bumpmapMenu);
  glutAttachMenu(GLUT_RIGHT_BUTTON);

  glutMainLoop();

  if (glDeleteProgram && glDeleteShader) {
    for (GLint i = 0; i < TOTAL_SHADER_SETS; i++) {
      glDeleteProgram(progObj[i]);
      glDeleteShader(vShader[i]);
      glDeleteShader(fShader[i]);
    }
  }

  return 0;
}
