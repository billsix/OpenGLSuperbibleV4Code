// Anisotropic.cpp
// Demonstrates anisotropic texture filtering
// OpenGL SuperBible
// Richard S. Wright Jr.

#include "../../shared/gltools.h"   // GLTools
#include "../../shared/gl_state.h"  // Scope guards

// Rotation amounts
static GLfloat zPos = -60.0f;

// Texture objects
constexpr int TEXTURE_BRICK = 0;
constexpr int TEXTURE_FLOOR = 1;
constexpr int TEXTURE_CEILING = 2;
constexpr int TEXTURE_COUNT = 3;
GLuint textures[TEXTURE_COUNT];
constexpr const char* szTextureFiles[TEXTURE_COUNT] = {"brick.tga",
                                                       "floor.tga",
                                                       "ceiling.tga"};

// What each menu entry passes to ProcessMenu
constexpr int MENU_NEAREST = 0;
constexpr int MENU_LINEAR = 1;
constexpr int MENU_NEAREST_MIPMAP_NEAREST = 2;
constexpr int MENU_NEAREST_MIPMAP_LINEAR = 3;
constexpr int MENU_LINEAR_MIPMAP_NEAREST = 4;
constexpr int MENU_LINEAR_MIPMAP_LINEAR = 5;
constexpr int MENU_ANISOTROPIC_ON = 6;
constexpr int MENU_ANISOTROPIC_OFF = 7;

///////////////////////////////////////////////////////////////////////////////
// Change texture filter for each texture object
void ProcessMenu(int value) {
  GLfloat fLargest;

  for (GLint iLoop = 0; iLoop < TEXTURE_COUNT; iLoop++) {
    glBindTexture(GL_TEXTURE_2D, textures[iLoop]);

    switch (value) {
      case MENU_NEAREST:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        break;

      case MENU_LINEAR:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        break;

      case MENU_NEAREST_MIPMAP_NEAREST:
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER,
                        GL_NEAREST_MIPMAP_NEAREST);
        break;

      case MENU_NEAREST_MIPMAP_LINEAR:
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER,
                        GL_NEAREST_MIPMAP_LINEAR);
        break;

      case MENU_LINEAR_MIPMAP_NEAREST:
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER,
                        GL_LINEAR_MIPMAP_NEAREST);
        break;

      case MENU_LINEAR_MIPMAP_LINEAR:
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER,
                        GL_LINEAR_MIPMAP_LINEAR);
        break;

      case MENU_ANISOTROPIC_ON:
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &fLargest);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, fLargest);
        break;

      case MENU_ANISOTROPIC_OFF:
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.0f);
        break;
      default:
        break;
    }
  }

  // Trigger Redraw
  glutPostRedisplay();
}

//////////////////////////////////////////////////////////////////
// This function does any needed initialization on the rendering
// context.  Here it sets up and initializes the texture objects.
void SetupRC() {
  // Black background
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

  // Textures applied as decals, no lighting or coloring effects
  glEnable(GL_TEXTURE_2D);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);

  // Load textures
  glGenTextures(TEXTURE_COUNT, textures);
  for (GLint iLoop = 0; iLoop < TEXTURE_COUNT; iLoop++) {
    // Bind to next texture object
    glBindTexture(GL_TEXTURE_2D, textures[iLoop]);

    // Load texture, set filter and wrap modes
    const GltImage image = gltLoadImage(szTextureFiles[iLoop]);
    gluBuild2DMipmaps(GL_TEXTURE_2D,
                      image.components,
                      image.width,
                      image.height,
                      image.format,
                      GL_UNSIGNED_BYTE,
                      image.pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,
                    GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Don't need original texture data any more
  }
}

///////////////////////////////////////////////////
// Shutdown the rendering context. Just deletes the
// texture objects
void ShutdownRC(void) { glDeleteTextures(TEXTURE_COUNT, textures); }

///////////////////////////////////////////////////
// Respond to arrow keys, move the viewpoint back
// and forth
void SpecialKeys(int key, int x, int y) {
  if (key == GLUT_KEY_UP) zPos += 1.0f;

  if (key == GLUT_KEY_DOWN) zPos -= 1.0f;

  // Refresh the Window
  glutPostRedisplay();
}

/////////////////////////////////////////////////////////////////////
// Change viewing volume and viewport.  Called when window is resized
void ChangeSize(int w, int h) {
  // Prevent a divide by zero
  if (h == 0) h = 1;

  // Set Viewport to window dimensions
  glViewport(0, 0, w, h);

  const GLfloat fAspect = (GLfloat)w / (GLfloat)h;

  // Reset coordinate system
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  // Produce the perspective projection
  gluPerspective(90.0f, fAspect, 1, 120);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}

///////////////////////////////////////////////////////
// Called to draw scene
void RenderScene(void) {
  GLfloat z;

  // Clear the window with current clearing color
  glClear(GL_COLOR_BUFFER_BIT);

  // Save the matrix state and do the rotations
  {
    const gl_state::PushedMatrix pushed_matrix;
    // Move object back and do in place rotation
    glTranslatef(0.0f, 0.0f, zPos);

    // Floor
    for (z = 60.0f; z >= 0.0f; z -= 10) {
      glBindTexture(GL_TEXTURE_2D, textures[TEXTURE_FLOOR]);
      glBegin(GL_QUADS);
      glTexCoord2f(0.0f, 0.0f);
      glVertex3f(-10.0f, -10.0f, z);

      glTexCoord2f(1.0f, 0.0f);
      glVertex3f(10.0f, -10.0f, z);

      glTexCoord2f(1.0f, 1.0f);
      glVertex3f(10.0f, -10.0f, z - 10.0f);

      glTexCoord2f(0.0f, 1.0f);
      glVertex3f(-10.0f, -10.0f, z - 10.0f);
      glEnd();

      // Ceiling
      glBindTexture(GL_TEXTURE_2D, textures[TEXTURE_CEILING]);
      glBegin(GL_QUADS);
      glTexCoord2f(0.0f, 1.0f);
      glVertex3f(-10.0f, 10.0f, z - 10.0f);

      glTexCoord2f(1.0f, 1.0f);
      glVertex3f(10.0f, 10.0f, z - 10.0f);

      glTexCoord2f(1.0f, 0.0f);
      glVertex3f(10.0f, 10.0f, z);

      glTexCoord2f(0.0f, 0.0f);
      glVertex3f(-10.0f, 10.0f, z);
      glEnd();

      // Left Wall
      glBindTexture(GL_TEXTURE_2D, textures[TEXTURE_BRICK]);
      glBegin(GL_QUADS);
      glTexCoord2f(0.0f, 0.0f);
      glVertex3f(-10.0f, -10.0f, z);

      glTexCoord2f(1.0f, 0.0f);
      glVertex3f(-10.0f, -10.0f, z - 10.0f);

      glTexCoord2f(1.0f, 1.0f);
      glVertex3f(-10.0f, 10.0f, z - 10.0f);

      glTexCoord2f(0.0f, 1.0f);
      glVertex3f(-10.0f, 10.0f, z);
      glEnd();

      // Right Wall
      glBegin(GL_QUADS);
      glTexCoord2f(0.0f, 1.0f);
      glVertex3f(10.0f, 10.0f, z);

      glTexCoord2f(1.0f, 1.0f);
      glVertex3f(10.0f, 10.0f, z - 10.0f);

      glTexCoord2f(1.0f, 0.0f);
      glVertex3f(10.0f, -10.0f, z - 10.0f);

      glTexCoord2f(0.0f, 0.0f);
      glVertex3f(10.0f, -10.0f, z);
      glEnd();
    }

    // Restore the matrix state
  }

  // Buffer swap
  glutSwapBuffers();
}

//////////////////////////////////////////////////////
// Program entry point
int main(int argc, char* argv[]) {
  // Standard initialization stuff
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
  glutInitWindowSize(800, 600);
  glutCreateWindow("Anisotropic Tunnel");
  glutReshapeFunc(ChangeSize);
  glutSpecialFunc(SpecialKeys);
  glutDisplayFunc(RenderScene);

  // Add menu entries to change filter
  glutCreateMenu(ProcessMenu);
  glutAddMenuEntry("GL_NEAREST", MENU_NEAREST);
  glutAddMenuEntry("GL_LINEAR", MENU_LINEAR);
  glutAddMenuEntry("GL_NEAREST_MIPMAP_NEAREST", MENU_NEAREST_MIPMAP_NEAREST);
  glutAddMenuEntry("GL_NEAREST_MIPMAP_LINEAR", MENU_NEAREST_MIPMAP_LINEAR);
  glutAddMenuEntry("GL_LINEAR_MIPMAP_NEAREST", MENU_LINEAR_MIPMAP_NEAREST);
  glutAddMenuEntry("GL_LINEAR_MIPMAP_LINEAR", MENU_LINEAR_MIPMAP_LINEAR);
  glutAddMenuEntry("Anisotropic Filter", MENU_ANISOTROPIC_ON);
  glutAddMenuEntry("Anisotropic Off", MENU_ANISOTROPIC_OFF);
  glutAttachMenu(GLUT_RIGHT_BUTTON);

  // Startup, loop, shutdown
  SetupRC();
  glutMainLoop();
  ShutdownRC();

  return 0;
}
