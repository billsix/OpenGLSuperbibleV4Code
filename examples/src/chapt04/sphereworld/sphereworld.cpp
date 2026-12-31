// SphereWorld.cpp
// OpenGL SuperBible
// Demonstrates an immersive 3D environment using actors
// and a camera.
// Program by Richard S. Wright Jr.

#include "../../shared/gltools.h"   // OpenGL toolkit
#include "../../shared/gl_state.h"  // Scope guards

#include "../../shared/glframe.h"  // Frame Class

#include <math.h>

#include <stdlib.h>

constexpr int NUM_SPHERES = 50;
GLFrame spheres[NUM_SPHERES];
GLFrame frameCamera;

//////////////////////////////////////////////////////////////////
// This function does any needed initialization on the rendering
// context.
void SetupRC() {
  // Bluish background
  glClearColor(0.0f, 0.0f, .50f, 1.0f);

  // Draw everything as wire frame
  glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

  // Randomly place the sphere inhabitants
  for (int iSphere = 0; iSphere < NUM_SPHERES; iSphere++) {
    // Pick a random location between -20 and 20 at .1 increments
    const float x = ((float)((rand() % 400) - 200) * 0.1f);
    const float z = (float)((rand() % 400) - 200) * 0.1f;
    spheres[iSphere].SetOrigin(x, 0.0f, z);
  }
}

///////////////////////////////////////////////////////////
// Draw a gridded ground
void DrawGround(void) {
  constexpr GLfloat fExtent = 20.0f;
  constexpr GLfloat fStep = 1.0f;
  constexpr GLfloat y = -0.4f;
  GLfloat iLine;

  glBegin(GL_LINES);
  for (iLine = -fExtent; iLine <= fExtent; iLine += fStep) {
    glVertex3f(iLine, y, fExtent);  // Draw Z lines
    glVertex3f(iLine, y, -fExtent);

    glVertex3f(fExtent, y, iLine);
    glVertex3f(-fExtent, y, iLine);
  }

  glEnd();
}

// Called to draw scene
void RenderScene(void) {
  static GLfloat yRot = 0.0f;  // Rotation angle for animation
  yRot += 0.5f;

  // Clear the window with current clearing color
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  {
    const gl_state::PushedMatrix pushed_matrix;
    frameCamera.ApplyCameraTransform();

    // Draw the ground
    DrawGround();

    // Draw the randomly located spheres
    for (int i = 0; i < NUM_SPHERES; i++) {
      const gl_state::PushedMatrix sphere_matrix;
      spheres[i].ApplyActorTransform();
      glutSolidSphere(0.1f, 13, 26);
    }

    {
      const gl_state::PushedMatrix torus_matrix;
      glTranslatef(0.0f, 0.0f, -2.5f);

      {
        const gl_state::PushedMatrix moon_matrix;
        glRotatef(-yRot * 2.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(1.0f, 0.0f, 0.0f);
        glutSolidSphere(0.1f, 13, 26);
      }

      glRotatef(yRot, 0.0f, 1.0f, 0.0f);
      gltDrawTorus(0.35, 0.15, 40, 20);
    }
  }

  // Do the buffer Swap
  glutSwapBuffers();
}

// Respond to arrow keys by moving the camera frame of reference
void SpecialKeys(int key, int x, int y) {
  if (key == GLUT_KEY_UP) frameCamera.MoveForward(0.1f);

  if (key == GLUT_KEY_DOWN) frameCamera.MoveForward(-0.1f);

  if (key == GLUT_KEY_LEFT) frameCamera.RotateLocalY(0.1f);

  if (key == GLUT_KEY_RIGHT) frameCamera.RotateLocalY(-0.1f);

  // Refresh the Window
  glutPostRedisplay();
}

///////////////////////////////////////////////////////////
// Called by GLUT library when idle (window not being
// resized or moved)
void TimerFunction(int value) {
  // Redraw the scene with new coordinates
  glutPostRedisplay();
  glutTimerFunc(3, TimerFunction, 1);
}

void ChangeSize(int w, int h) {
  // Prevent a divide by zero, when window is too short
  // (you cant make a window of zero width).
  if (h == 0) h = 1;

  glViewport(0, 0, w, h);

  const GLfloat fAspect = (GLfloat)w / (GLfloat)h;

  // Reset the coordinate system before modifying
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  // Set the clipping volume
  gluPerspective(35.0f, fAspect, 1.0f, 50.0f);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}

int main(int argc, char* argv[]) {
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
  glutInitWindowSize(800, 600);
  glutCreateWindow("OpenGL SphereWorld Demo");
  glutReshapeFunc(ChangeSize);
  glutDisplayFunc(RenderScene);
  glutSpecialFunc(SpecialKeys);

  SetupRC();
  glutTimerFunc(33, TimerFunction, 1);

  glutMainLoop();

  return 0;
}
