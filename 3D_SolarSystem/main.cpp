/*
 * ============================================================
 *  Interactive 3D Solar System Simulation
 *  Project: 100% COMPLETE
 *
 *  ALL FEATURES:
 *   [x] 3D Solar System Environment
 *   [x] Sun as Central Light Source (polished)
 *   [x] All 8 Planets Orbiting the Sun
 *   [x] Planet Self-Rotation
 *   [x] Distinct Planet Colors & Sizes (fixed & visible)
 *   [x] Moon Orbiting Earth
 *   [x] Saturn Ring with banded color detail
 *   [x] Keyboard Controls (Zoom, Speed, Pause/Resume)
 *   [x] Arrow Key Camera Rotation
 *   [x] Mouse Drag Camera (NEW)
 *   [x] Planet Name Labels on screen (NEW)
 *   [x] Enhanced Starfield - varied star sizes/brightness (NEW)
 *   [x] Polished Lighting & Ambient (NEW)
 *   [x] Smooth Real-Time Rendering (~60 fps)
 *   [x] Depth Testing & Perspective Projection
 * ============================================================
 *
 *  HOW TO COMPILE IN CODE::BLOCKS:
 *  1. New Console Application (C++) project
 *  2. Project > Build Options > Linker Settings, add:
 *     Windows : freeglut, opengl32, glu32
 *     Linux   : glut, GL, GLU
 *  3. F9 to Build & Run
 * ============================================================
 */

#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ─── Global State ─────────────────────────────────────────────────────────────
static float speedFactor = 1.0f;
static bool  paused      = false;
static float zoom        = -65.0f;
static float rotX        = 25.0f;
static float rotY        = 0.0f;

// Mouse drag state (NEW - 30% completion feature)
static bool  mouseDown   = false;
static int   lastMouseX  = 0;
static int   lastMouseY  = 0;

// ─── Planet Data ──────────────────────────────────────────────────────────────
struct Planet {
    const char* name;
    float orbitRadius;
    float size;
    float orbitSpeed;
    float selfRotSpeed;
    // Diffuse (main) color
    float r, g, b;
    // Specular highlight color
    float sr, sg, sb;
    float shininess;
};

/*
 *  PLANET COLORS (30% feature - now properly applied via full material system):
 *
 *  Mercury : grey/dark rock
 *  Venus   : pale yellow-orange (thick clouds)
 *  Earth   : blue with slight green tint
 *  Mars    : reddish-orange (iron oxide)
 *  Jupiter : orange/brown bands
 *  Saturn  : golden yellow
 *  Uranus  : pale cyan-blue (methane atmosphere)
 *  Neptune : deep cobalt blue
 */
static Planet planets[] = {
//  name       orbit   size  orbSpd  rotSpd    R      G      B      sR    sG    sB    shin
  {"Mercury",   8.0f, 0.38f,  4.74f, 10.0f,  0.60f, 0.60f, 0.60f, 0.3f, 0.3f, 0.3f,  8.0f},
  {"Venus",    11.0f, 0.90f,  1.86f,  6.5f,  0.95f, 0.80f, 0.30f, 0.5f, 0.4f, 0.1f, 12.0f},
  {"Earth",    15.0f, 1.00f,  1.14f,  8.0f,  0.15f, 0.45f, 0.90f, 0.3f, 0.5f, 0.9f, 30.0f},
  {"Mars",     19.0f, 0.55f,  0.61f,  7.5f,  0.80f, 0.28f, 0.10f, 0.4f, 0.1f, 0.0f,  6.0f},
  {"Jupiter",  28.0f, 2.80f,  0.10f, 20.0f,  0.82f, 0.60f, 0.38f, 0.5f, 0.3f, 0.1f, 10.0f},
  {"Saturn",   36.0f, 2.30f,  0.04f, 17.0f,  0.92f, 0.82f, 0.48f, 0.6f, 0.5f, 0.2f, 14.0f},
  {"Uranus",   43.0f, 1.70f,  0.01f, 12.0f,  0.45f, 0.82f, 0.88f, 0.3f, 0.6f, 0.7f, 20.0f},
  {"Neptune",  50.0f, 1.60f, 0.006f, 11.0f,  0.10f, 0.22f, 0.90f, 0.1f, 0.2f, 0.8f, 25.0f},
};
static const int NUM_PLANETS = 8;

static float orbitAngle[8]   = {20, 60, 130, 200, 280, 320, 50, 170};  // staggered starts
static float selfRotAngle[8] = {0};
static float moonOrbit = 0.0f;

// ─── Utility: set full material ───────────────────────────────────────────────
void setMaterial(float r, float g, float b,
                 float sr, float sg, float sb, float shine) {
    GLfloat diff[] = {r,  g,  b,  1.0f};
    GLfloat amb[]  = {r * 0.15f, g * 0.15f, b * 0.15f, 1.0f};
    GLfloat spec[] = {sr, sg, sb, 1.0f};
    glMaterialfv(GL_FRONT, GL_DIFFUSE,   diff);
    glMaterialfv(GL_FRONT, GL_AMBIENT,   amb);
    glMaterialfv(GL_FRONT, GL_SPECULAR,  spec);
    glMaterialf (GL_FRONT, GL_SHININESS, shine);
}

// ─── Orbit Ring ───────────────────────────────────────────────────────────────
void drawOrbitRing(float radius) {
    glColor3f(0.22f, 0.22f, 0.32f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; i++) {
        float rad = i * (float)M_PI / 180.0f;
        glVertex3f(radius * cosf(rad), 0.0f, radius * sinf(rad));
    }
    glEnd();
}

// ─── Enhanced Starfield (30% feature) ─────────────────────────────────────────
// Stars now have 3 size tiers and varied brightness for depth illusion
void drawStars() {
    unsigned int seed = 12345;

    // Tier 1 — small dim stars
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 900; i++) {
        seed = seed * 1664525u + 1013904223u;
        float x = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 220.0f;
        seed = seed * 1664525u + 1013904223u;
        float y = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 220.0f;
        seed = seed * 1664525u + 1013904223u;
        float z = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 220.0f;
        seed = seed * 1664525u + 1013904223u;
        float b = 0.4f + (seed & 0xFF) / 512.0f;
        glColor3f(b, b, b * 0.95f);
        glVertex3f(x, y, z);
    }
    glEnd();

    // Tier 2 — medium bright stars
    glPointSize(1.8f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 250; i++) {
        seed = seed * 1664525u + 1013904223u;
        float x = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 220.0f;
        seed = seed * 1664525u + 1013904223u;
        float y = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 220.0f;
        seed = seed * 1664525u + 1013904223u;
        float z = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 220.0f;
        seed = seed * 1664525u + 1013904223u;
        float r = 0.8f + (seed & 0xFF) / 1280.0f;
        float g = 0.8f + (seed & 0x7F) / 1280.0f;
        glColor3f(r, g, 0.85f);
        glVertex3f(x, y, z);
    }
    glEnd();

    // Tier 3 — large bright stars (few, prominent)
    glPointSize(2.8f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 40; i++) {
        seed = seed * 1664525u + 1013904223u;
        float x = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 200.0f;
        seed = seed * 1664525u + 1013904223u;
        float y = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 200.0f;
        seed = seed * 1664525u + 1013904223u;
        float z = ((seed & 0xFFFF) / 32767.5f - 1.0f) * 200.0f;
        glColor3f(1.0f, 0.98f, 0.90f);
        glVertex3f(x, y, z);
    }
    glEnd();
}

// ─── Saturn Ring with banded colors (30% feature) ────────────────────────────
// Ring is drawn as concentric triangle strips with alternating color bands
void drawSaturnRing(float inner, float outer) {
    int steps = 180;
    int bands = 5;
    float bandW = (outer - inner) / bands;

    // Band colors alternating between golden and slightly darker
    float bandColors[5][3] = {
        {0.90f, 0.80f, 0.55f},
        {0.75f, 0.65f, 0.40f},
        {0.88f, 0.78f, 0.50f},
        {0.70f, 0.60f, 0.38f},
        {0.85f, 0.75f, 0.48f},
    };

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int b = 0; b < bands; b++) {
        float r1 = inner + b * bandW;
        float r2 = r1 + bandW;
        float alpha = (b % 2 == 0) ? 0.70f : 0.50f;

        glColor4f(bandColors[b][0], bandColors[b][1], bandColors[b][2], alpha);
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= steps; i++) {
            float rad = (float)i / steps * 2.0f * (float)M_PI;
            glVertex3f(r2 * cosf(rad), 0.0f, r2 * sinf(rad));
            glVertex3f(r1 * cosf(rad), 0.0f, r1 * sinf(rad));
        }
        glEnd();
    }
    glDisable(GL_BLEND);
}

// ─── Planet Label Pass ────────────────────────────────────────────────────────
// We store each planet's WORLD-space position during the 3D pass,
// then project them all to screen-space ONCE at the end — avoiding
// any modelview contamination from per-planet glPushMatrix/glRotate.

struct LabelEntry {
    const char* name;
    float wx, wy, wz;   // world-space centre of planet
    float size;
};
static LabelEntry labelQueue[8];
static int        labelCount = 0;

// Called once per frame before the planet loop
void resetLabelQueue() { labelCount = 0; }

// Called after computing ox/oz for each planet, BEFORE glPushMatrix
void queueLabel(const char* name, float wx, float wz, float size) {
    if (labelCount >= 8) return;
    labelQueue[labelCount++] = { name, wx, 0.0f, wz, size };
}

// Called once after all 3D drawing is done.
// Reads the CURRENT camera modelview (no planet rotation mixed in),
// projects each world point, and draws text in a single 2D pass.
void flushLabels() {
    GLdouble mv[16], proj[16];
    GLint    vp[4];
    glGetDoublev(GL_MODELVIEW_MATRIX,  mv);
    glGetDoublev(GL_PROJECTION_MATRIX, proj);
    glGetIntegerv(GL_VIEWPORT,         vp);

    // Switch to 2D once for ALL labels
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity();
    gluOrtho2D(vp[0], vp[2], vp[1], vp[3]);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    for (int i = 0; i < labelCount; i++) {
        LabelEntry& e = labelQueue[i];

        // Project the point directly above the planet top
        GLdouble sx, sy, sz;
        if (gluProject(e.wx, e.wy + e.size + 0.6f, e.wz,
                       mv, proj, vp, &sx, &sy, &sz) != GL_TRUE) continue;

        // Skip if behind camera (sz > 1) or off-screen
        if (sz < 0.0 || sz > 1.0) continue;

        int charW = 6; // approx pixel width per char in HELVETICA_12
        int textW = (int)strlen(e.name) * charW;

        // Dot marker just above planet
        glPointSize(3.0f);
        glColor3f(1.0f, 1.0f, 0.5f);
        glBegin(GL_POINTS);
        glVertex2d(sx, sy - 4);
        glEnd();

        // Label — bright yellow-white, centered horizontally
        glColor3f(1.0f, 1.0f, 0.70f);
        glRasterPos2d(sx - textW / 2.0, sy + 4);
        for (const char* c = e.name; *c; c++)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// ─── HUD ──────────────────────────────────────────────────────────────────────
void drawText2D(float x, float y, const char* text, void* font) {
    glRasterPos2f(x, y);
    for (const char* c = text; *c; c++)
        glutBitmapCharacter(font, *c);
}

void drawHUD() {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    // Title
    glColor3f(1.0f, 0.90f, 0.40f);
    drawText2D(10, h - 22, "  Interactive 3D Solar System Simulation", GLUT_BITMAP_HELVETICA_18);

    // Status bar
    char buf[160];
    sprintf(buf, "Speed: %.1fx   Zoom: %.0f   %s",
            speedFactor, zoom, paused ? "|| PAUSED" : "> RUNNING");
    glColor3f(0.75f, 0.90f, 1.0f);
    drawText2D(10, h - 44, buf, GLUT_BITMAP_HELVETICA_12);

    // Controls box
    glColor3f(0.50f, 0.75f, 0.50f);
    drawText2D(10, 95, "CONTROLS:", GLUT_BITMAP_HELVETICA_12);
    glColor3f(0.80f, 0.90f, 0.80f);
    drawText2D(10, 78, "W / S          Zoom In / Out",       GLUT_BITMAP_HELVETICA_12);
    drawText2D(10, 62, "+ / -          Speed Up / Down",      GLUT_BITMAP_HELVETICA_12);
    drawText2D(10, 46, "SPACE          Pause / Resume",       GLUT_BITMAP_HELVETICA_12);
    drawText2D(10, 30, "Arrow Keys     Rotate Camera",        GLUT_BITMAP_HELVETICA_12);
    drawText2D(10, 14, "Mouse Drag     Free Camera Rotation", GLUT_BITMAP_HELVETICA_12);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// ─── Display ──────────────────────────────────────────────────────────────────
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // Camera transform
    glTranslatef(0.0f, 0.0f, zoom);
    glRotatef(rotX, 1, 0, 0);
    glRotatef(rotY, 0, 1, 0);

    // ── Stars (no lighting) ───────────────────────────────────────────────────
    glDisable(GL_LIGHTING);
    drawStars();
    glEnable(GL_LIGHTING);

    // ── Update light at Sun position ──────────────────────────────────────────
    GLfloat lpos[] = {0, 0, 0, 1};
    glLightfv(GL_LIGHT0, GL_POSITION, lpos);

    // ── Sun ───────────────────────────────────────────────────────────────────
    glDisable(GL_LIGHTING);

    // Core
    glColor3f(1.0f, 0.88f, 0.0f);
    glutSolidSphere(3.5, 48, 48);

    // Outer glow (additive-like via blend)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 0.55f, 0.0f, 0.12f);
    glutSolidSphere(4.5, 32, 32);
    glColor4f(1.0f, 0.40f, 0.0f, 0.06f);
    glutSolidSphere(5.5, 24, 24);
    glDisable(GL_BLEND);

    glEnable(GL_LIGHTING);

    // ── Orbit rings ───────────────────────────────────────────────────────────
    glDisable(GL_LIGHTING);
    for (int i = 0; i < NUM_PLANETS; i++)
        drawOrbitRing(planets[i].orbitRadius);
    glEnable(GL_LIGHTING);

    // ── Planets ───────────────────────────────────────────────────────────────
    resetLabelQueue();

    for (int i = 0; i < NUM_PLANETS; i++) {
        Planet& p = planets[i];

        float ox = p.orbitRadius * cosf(orbitAngle[i] * (float)M_PI / 180.0f);
        float oz = p.orbitRadius * sinf(orbitAngle[i] * (float)M_PI / 180.0f);

        // Queue label BEFORE glPushMatrix — world coords only
        queueLabel(p.name, ox, oz, p.size);

        glPushMatrix();
        glTranslatef(ox, 0.0f, oz);
        glRotatef(selfRotAngle[i], 0, 1, 0);

        // ── Planet Color via full material ────────────────────────────────────
        setMaterial(p.r, p.g, p.b, p.sr, p.sg, p.sb, p.shininess);
        glutSolidSphere(p.size, 36, 36);

        // ── Saturn Ring (30% feature - banded) ───────────────────────────────
        if (i == 5) {
            glDisable(GL_LIGHTING);
            glRotatef(27.0f, 1.0f, 0.0f, 0.2f);  // realistic axial tilt
            drawSaturnRing(p.size + 0.45f, p.size + 2.0f);
            glEnable(GL_LIGHTING);
        }

        // ── Moon orbiting Earth ───────────────────────────────────────────────
        if (i == 2) {
            glPushMatrix();
            glRotatef(moonOrbit, 0, 1, 0);
            glTranslatef(2.6f, 0, 0);
            setMaterial(0.72f, 0.72f, 0.72f, 0.2f, 0.2f, 0.2f, 5.0f);
            glutSolidSphere(0.27f, 20, 20);
            glPopMatrix();
        }

        glPopMatrix();
    }

    // ── Planet labels — drawn after all 3D, using camera-only modelview ─────
    flushLabels();

    // ── HUD overlay ───────────────────────────────────────────────────────────
    drawHUD();

    glutSwapBuffers();
}

// ─── Timer ────────────────────────────────────────────────────────────────────
void timer(int) {
    if (!paused) {
        for (int i = 0; i < NUM_PLANETS; i++) {
            orbitAngle[i]   += planets[i].orbitSpeed   * speedFactor;
            selfRotAngle[i] += planets[i].selfRotSpeed  * speedFactor;
            if (orbitAngle[i]   > 360.0f) orbitAngle[i]   -= 360.0f;
            if (selfRotAngle[i] > 360.0f) selfRotAngle[i] -= 360.0f;
        }
        moonOrbit += 3.8f * speedFactor;
        if (moonOrbit > 360.0f) moonOrbit -= 360.0f;
    }
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// ─── Reshape ──────────────────────────────────────────────────────────────────
void reshape(int w, int h) {
    if (!h) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(45.0, (double)w / h, 0.5, 600.0);
    glMatrixMode(GL_MODELVIEW);
}

// ─── Keyboard ─────────────────────────────────────────────────────────────────
void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 'w': case 'W': zoom   += 3.0f; break;
        case 's': case 'S': zoom   -= 3.0f; break;
        case '+': case '=': speedFactor += 0.1f; break;
        case '-': case '_': if (speedFactor > 0.1f) speedFactor -= 0.1f; break;
        case ' ':            paused = !paused; break;
        case 27:             exit(0);
    }
    glutPostRedisplay();
}

void specialKeys(int key, int, int) {
    switch (key) {
        case GLUT_KEY_UP:    rotX -= 3.0f; break;
        case GLUT_KEY_DOWN:  rotX += 3.0f; break;
        case GLUT_KEY_LEFT:  rotY -= 3.0f; break;
        case GLUT_KEY_RIGHT: rotY += 3.0f; break;
    }
    glutPostRedisplay();
}

// ─── Mouse Drag Camera (30% feature) ─────────────────────────────────────────
void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        mouseDown = (state == GLUT_DOWN);
        lastMouseX = x;
        lastMouseY = y;
    }
    // Scroll wheel zoom
    if (button == 3) { zoom += 2.0f; glutPostRedisplay(); }
    if (button == 4) { zoom -= 2.0f; glutPostRedisplay(); }
}

void mouseMotion(int x, int y) {
    if (mouseDown) {
        int dx = x - lastMouseX;
        int dy = y - lastMouseY;
        rotY += dx * 0.4f;
        rotX += dy * 0.4f;
        lastMouseX = x;
        lastMouseY = y;
        glutPostRedisplay();
    }
}

// ─── Lighting Setup (polished - 30% feature) ──────────────────────────────────
void initLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    // Very dark ambient — space is dark; Sun provides almost all light
    GLfloat amb[]  = {0.02f, 0.02f, 0.03f, 1.0f};
    // Warm sunlight diffuse
    GLfloat diff[] = {1.00f, 0.95f, 0.82f, 1.0f};
    // Crisp white specular for planet sheen
    GLfloat spec[] = {1.00f, 1.00f, 0.95f, 1.0f};

    glLightfv(GL_LIGHT0, GL_AMBIENT,  amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec);

    // Slight attenuation so outer planets are subtly dimmer
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION,  1.00f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION,    0.004f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0001f);

    glShadeModel(GL_SMOOTH);

    // Global ambient: nearly zero — true space feel
    GLfloat globalAmb[] = {0.03f, 0.03f, 0.04f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
}

// ─── Main ─────────────────────────────────────────────────────────────────────
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1100, 720);
    glutInitWindowPosition(80, 60);
    glutCreateWindow("Interactive 3D Solar System Simulation - 100% Complete");

    // Deep space background
    glClearColor(0.0f, 0.0f, 0.03f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

    initLighting();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);           // NEW: mouse button
    glutMotionFunc(mouseMotion);    // NEW: mouse drag
    glutTimerFunc(16, timer, 0);

    printf("=========================================\n");
    printf("  Interactive 3D Solar System - 100%%\n");
    printf("=========================================\n");
    printf("  W / S        : Zoom In / Out\n");
    printf("  + / -        : Speed Up / Down\n");
    printf("  SPACE        : Pause / Resume\n");
    printf("  Arrow Keys   : Rotate Camera\n");
    printf("  Mouse Drag   : Free Camera Rotation\n");
    printf("  Scroll Wheel : Zoom\n");
    printf("  ESC          : Quit\n");
    printf("=========================================\n");

    glutMainLoop();
    return 0;
}
