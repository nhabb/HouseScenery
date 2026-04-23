/*
 * Animated City Road Scene
 * OpenGL / GLUT  –  2D orthographic projection (200 x 150 units)
 *
 * Features:
 *   - Sky gradient + 4 drifting clouds
 *   - 8 buildings with lit windows
 *   - 3 cars going right + 2 cars going left (all with rotating wheels)
 *   - Traffic light cycling Red → Yellow → Green
 *     (right-going cars stop at the stop line on Red)
 *   - Pedestrian crosswalk
 *   - Animated walking character on the bottom sidewalk
 */
	
#include <GL/glut.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ─────────────────────────────────────────────────────────────────────────────
//  Layout constants  (y increases upward)
// ─────────────────────────────────────────────────────────────────────────────
//   0 – 30  : grass below road
//  30 – 38  : bottom sidewalk
//  38 – 65  : road  (bottom lane 38-51, top lane 51-65)
//  65 – 72  : top sidewalk
//  72 – 77  : thin grass strip
//  77 – 150 : sky + buildings

// ─────────────────────────────────────────────────────────────────────────────
//  Animation state
// ─────────────────────────────────────────────────────────────────────────────
static float carRX[3]  = { -30.0f,  55.0f, 130.0f }; // right-going cars (x of left edge)
static float carLX[2]  = { 205.0f, 110.0f };           // left-going cars

static float cloudX[4] = {   5.0f,  55.0f, 105.0f, 160.0f };
static float cloudY[4] = { 130.0f, 138.0f, 125.0f, 133.0f };

static float wheelAngleR = 0.0f;  // right-going cars wheel angle
static float wheelAngleL = 0.0f;  // left-going cars wheel angle

static float charX      =   8.0f;  // walking character position
static float charLeg    =   0.0f;  // leg-swing phase (radians)
static bool  charLeft   = false;   // keyboard state: left held
static bool  charRight  = false;   // keyboard state: right held
static bool  charFacing = true;    // true = facing right

static int   lightState = 0;       // 0=Red  1=Yellow  2=Green
static float lightTimer = 0.0f;

// Stop lines (in world x)
static const float STOP_R = 113.0f;  // front of right-going car must not pass this on Red
static const float STOP_L = 140.0f;  // left edge of left-going car must not go below this on Red

// ─────────────────────────────────────────────────────────────────────────────
//  Primitive helpers
// ─────────────────────────────────────────────────────────────────────────────
static void Rect(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
        glVertex2f(x,     y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x,     y + h);
    glEnd();
}

static void Circle(float cx, float cy, float r, int n = 28)
{
    glBegin(GL_POLYGON);
    for (int i = 0; i < n; i++) {
        float a = (float)(2.0 * M_PI * i / n);
        glVertex2f(cx + r * cosf(a), cy + r * sinf(a));
    }
    glEnd();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Sky
// ─────────────────────────────────────────────────────────────────────────────
static void drawSky()
{
    glBegin(GL_QUADS);
        glColor3f(0.53f, 0.81f, 0.98f);   // horizon
        glVertex2f(  0,  75);
        glVertex2f(200,  75);
        glColor3f(0.15f, 0.42f, 0.80f);   // zenith
        glVertex2f(200, 150);
        glVertex2f(  0, 150);
    glEnd();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Ground  (grass, sidewalks, road)
// ─────────────────────────────────────────────────────────────────────────────
static void drawGround()
{
    // Grass below
    glColor3f(0.27f, 0.60f, 0.15f);
    Rect(0, 0, 200, 30);

    // Bottom sidewalk
    glColor3f(0.76f, 0.76f, 0.76f);
    Rect(0, 30, 200, 8);
    // Kerb line
    glColor3f(0.55f, 0.55f, 0.55f);
    glLineWidth(1.0f);
    glBegin(GL_LINES); glVertex2f(0, 38); glVertex2f(200, 38); glEnd();

    // Road surface
    glColor3f(0.21f, 0.21f, 0.24f);
    Rect(0, 38, 200, 37);

    // Lane separator – yellow dashed
    glColor3f(1.0f, 0.85f, 0.0f);
    glLineWidth(1.2f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(3, 0x00FF);
    glBegin(GL_LINES); glVertex2f(0, 56.5f); glVertex2f(200, 56.5f); glEnd();
    glDisable(GL_LINE_STIPPLE);

    // Top sidewalk
    glColor3f(0.76f, 0.76f, 0.76f);
    Rect(0, 75, 200, 7);

    // Thin grass strip
    glColor3f(0.27f, 0.60f, 0.15f);
    Rect(0, 82, 200, 5);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Crosswalk
// ─────────────────────────────────────────────────────────────────────────────
static void drawCrosswalk()
{
    glColor3f(0.90f, 0.90f, 0.90f);
    for (int i = 0; i < 8; i++)
        Rect(116.0f, 38.0f + i * 4.5f, 8.0f, 2.8f);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Clouds
// ─────────────────────────────────────────────────────────────────────────────
static void drawCloud(float x, float y)
{
    glColor3f(1.0f, 1.0f, 1.0f);
    Circle(x,      y,      4.4f, 20);
    Circle(x +  6, y + 1,  5.5f, 20);
    Circle(x + 13, y,      4.4f, 20);
    Circle(x +  7, y - 2,  3.4f, 20);
    Circle(x +  3, y - 1,  3.4f, 20);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Building
// ─────────────────────────────────────────────────────────────────────────────
static void drawBuilding(float x, float w, float h,
                         float r, float g, float b)
{
    const float BASE_Y = 87.0f;

    // Body
    glColor3f(r, g, b);
    Rect(x, BASE_Y, w, h);

    // Roof band
    glColor3f(r * 0.52f, g * 0.52f, b * 0.52f);
    Rect(x, BASE_Y + h, w, 2.5f);

    // Windows  (2 columns, variable rows)
    int rows = (int)(h / 13.0f);
    if (rows < 2) rows = 2;
    float cw = w * 0.22f;
    float ch = h * 0.07f;
    float cs = w / 3.0f;
    float rs = h / (rows + 1.0f);

    for (int col = 0; col < 2; col++) {
        for (int row = 0; row < rows; row++) {
            bool lit = ((col * 3 + row * 2 + (int)(x / 8)) % 4) != 1;
            if (lit)
                glColor3f(1.0f, 0.97f, 0.60f);   // warm yellow – lit
            else
                glColor3f(0.18f, 0.18f, 0.22f);  // dark – off
            Rect(x + cs * (col + 0.40f),
                 BASE_Y + rs * (row + 0.60f),
                 cw, ch);
        }
    }
}

static void drawBuildings()
{
    drawBuilding(  2, 20, 54, 0.54f, 0.54f, 0.62f);
    drawBuilding( 25, 17, 41, 0.62f, 0.51f, 0.50f);
    drawBuilding( 46, 25, 63, 0.48f, 0.55f, 0.68f);
    drawBuilding( 75, 19, 48, 0.65f, 0.60f, 0.52f);
    drawBuilding( 98, 23, 66, 0.52f, 0.60f, 0.62f);
    drawBuilding(125, 20, 43, 0.62f, 0.54f, 0.50f);
    drawBuilding(150, 18, 57, 0.50f, 0.50f, 0.66f);
    drawBuilding(173, 16, 44, 0.58f, 0.62f, 0.54f);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Wheel  (uses global wheelAngle for spoke rotation)
// ─────────────────────────────────────────────────────────────────────────────
static void drawWheel(float cx, float cy, float r, float angle)
{
    // Tyre
    glColor3f(0.12f, 0.12f, 0.12f);
    Circle(cx, cy, r, 24);

    // Rim
    glColor3f(0.72f, 0.72f, 0.78f);
    Circle(cx, cy, r * 0.62f, 24);

    // Spokes
    glPushMatrix();
        glTranslatef(cx, cy, 0.0f);
        glRotatef(angle, 0.0f, 0.0f, 1.0f);
        glColor3f(0.45f, 0.45f, 0.50f);
        glLineWidth(1.2f);
        glBegin(GL_LINES);
        for (int i = 0; i < 4; i++) {
            float a = (float)(M_PI / 4.0 * i);
            glVertex2f(0.0f, 0.0f);
            glVertex2f(r * 0.55f * cosf(a), r * 0.55f * sinf(a));
        }
        glEnd();
    glPopMatrix();

    // Hub
    glColor3f(0.25f, 0.25f, 0.30f);
    Circle(cx, cy, r * 0.15f, 12);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Car  (left edge at x, bottom at y; width=25, total height≈17)
// ─────────────────────────────────────────────────────────────────────────────
static void drawCar(float x, float y,
                    float r, float g, float b,
                    bool facingRight, float wAngle)
{
    // Wheels (drawn behind body)
    drawWheel(x +  5.5f, y + 1.5f, 2.9f, wAngle);
    drawWheel(x + 19.5f, y + 1.5f, 2.9f, wAngle);

    // Lower body
    glColor3f(r, g, b);
    Rect(x, y + 3.5f, 25.0f, 8.0f);

    // Cabin
    float cabX = facingRight ? x + 5.0f : x + 4.0f;
    glColor3f(r * 0.80f, g * 0.80f, b * 0.80f);
    Rect(cabX, y + 11.5f, 15.0f, 5.5f);

    // Windows
    glColor3f(0.60f, 0.86f, 1.0f);
    Rect(cabX + 1.0f, y + 12.5f, 5.5f, 3.8f);
    Rect(cabX + 8.0f, y + 12.5f, 5.5f, 3.8f);

    // Lights
    if (facingRight) {
        glColor3f(1.0f, 1.0f, 0.70f);          // headlight (right end)
        Rect(x + 22.5f, y + 5.5f, 2.5f, 2.0f);
        glColor3f(1.0f, 0.10f, 0.10f);         // taillight (left end)
        Rect(x,         y + 5.5f, 2.0f, 2.0f);
    } else {
        glColor3f(1.0f, 0.10f, 0.10f);         // taillight (right)
        Rect(x + 23.0f, y + 5.5f, 2.0f, 2.0f);
        glColor3f(1.0f, 1.0f, 0.70f);          // headlight (left)
        Rect(x,         y + 5.5f, 2.5f, 2.0f);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Traffic light  (pole base at px, py)
// ─────────────────────────────────────────────────────────────────────────────
static void drawTrafficLight(float px, float py)
{
    // Pole
    glColor3f(0.25f, 0.25f, 0.28f);
    Rect(px - 0.7f, py, 1.4f, 18.0f);

    // Housing
    glColor3f(0.16f, 0.16f, 0.18f);
    Rect(px - 2.8f, py + 16.0f, 5.6f, 16.5f);

    // Red
    glColor3f(lightState == 0 ? 1.0f : 0.32f,
              lightState == 0 ? 0.07f : 0.03f,
              lightState == 0 ? 0.07f : 0.03f);
    Circle(px, py + 29.5f, 1.9f, 20);

    // Yellow
    glColor3f(lightState == 1 ? 1.0f : 0.38f,
              lightState == 1 ? 0.88f : 0.33f,
              0.0f);
    Circle(px, py + 24.5f, 1.9f, 20);

    // Green
    glColor3f(lightState == 2 ? 0.07f : 0.03f,
              lightState == 2 ? 1.0f  : 0.36f,
              lightState == 2 ? 0.10f : 0.04f);
    Circle(px, py + 19.5f, 1.9f, 20);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Walking character  (stick figure on bottom sidewalk)
// ─────────────────────────────────────────────────────────────────────────────
static void drawCharacter(float x)
{
    const float Y = 32.5f;   // foot level

    // Head
    glColor3f(0.93f, 0.70f, 0.47f);
    Circle(x, Y + 9.5f, 1.8f, 20);

    // Body
    glColor3f(0.15f, 0.35f, 0.80f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
        glVertex2f(x, Y + 7.5f);
        glVertex2f(x, Y + 3.5f);
    glEnd();

    // Arms (swing opposite to legs; flip when facing left)
    float swing = sinf(charLeg) * 1.8f;
    if (!charFacing) swing = -swing;
    glBegin(GL_LINES);
        glVertex2f(x,              Y + 6.5f);
        glVertex2f(x - 2.2f - swing, Y + 4.5f);
        glVertex2f(x,              Y + 6.5f);
        glVertex2f(x + 2.2f + swing, Y + 4.5f);
    glEnd();

    // Legs
    glColor3f(0.20f, 0.18f, 0.50f);
    float leg = sinf(charLeg) * 2.0f;
    glBegin(GL_LINES);
        glVertex2f(x,       Y + 3.5f);
        glVertex2f(x - leg, Y);
        glVertex2f(x,       Y + 3.5f);
        glVertex2f(x + leg, Y);
    glEnd();

    // Shoes
    glColor3f(0.18f, 0.12f, 0.08f);
    glLineWidth(1.0f);
    Rect(x - leg - 0.7f, Y - 0.4f, 1.6f, 0.6f);
    Rect(x + leg - 0.7f, Y - 0.4f, 1.6f, 0.6f);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Display
// ─────────────────────────────────────────────────────────────────────────────
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    drawSky();
    drawGround();
    drawCrosswalk();
    drawBuildings();

    // Clouds
    for (int i = 0; i < 4; i++)
        drawCloud(cloudX[i], cloudY[i]);

    // Right-going cars  (bottom lane, car bottom at y=39)
    //  colours: red  /  steel-blue  /  orange
    static const float RC[3][3] = {
        { 0.85f, 0.12f, 0.12f },
        { 0.12f, 0.52f, 0.78f },
        { 0.90f, 0.55f, 0.10f }
    };
    for (int i = 0; i < 3; i++)
        drawCar(carRX[i], 39.0f, RC[i][0], RC[i][1], RC[i][2], true,  wheelAngleR);

    // Left-going cars  (top lane, car bottom at y=52)
    //  colours: purple  /  green
    static const float LC[2][3] = {
        { 0.32f, 0.14f, 0.76f },
        { 0.14f, 0.64f, 0.24f }
    };
    for (int i = 0; i < 2; i++)
        drawCar(carLX[i], 58.0f, LC[i][0], LC[i][1], LC[i][2], false, wheelAngleL);

    // Traffic light (pole base on top sidewalk)
    drawTrafficLight(122.0f, 75.0f);

    // Walking character
    drawCharacter(charX);

    glutSwapBuffers();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Timer  (~60 fps)
// ─────────────────────────────────────────────────────────────────────────────
void update(int /*value*/)
{
    const float DT       = 0.016f;
    const float SPEED_R  = 0.55f;   // right-going car speed
    const float SPEED_L  = 0.45f;   // left-going car speed

    // ── Traffic light cycle ──────────────────────────────────────────────────
    lightTimer += DT;
    if      (lightState == 0 && lightTimer > 4.0f) { lightState = 1; lightTimer = 0; }
    else if (lightState == 1 && lightTimer > 1.0f) { lightState = 2; lightTimer = 0; }
    else if (lightState == 2 && lightTimer > 4.0f) { lightState = 0; lightTimer = 0; }

    // ── Right-going cars ─────────────────────────────────────────────────────
    {
        const float GAP = 2.0f;
        // Each car's effective stop front = STOP_R, unless a car ahead forces it back
        float stopFront[3] = { STOP_R, STOP_R, STOP_R };
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++) {
                if (j == i) continue;
                if (carRX[j] > carRX[i]) {         // car j is ahead of car i
                    float limit = carRX[j] - GAP;  // i's front must not pass here
                    if (limit < stopFront[i]) stopFront[i] = limit;
                }
            }

        for (int i = 0; i < 3; i++) {
            float front  = carRX[i] + 25.0f;
            bool  red    = (lightState == 0);
            bool  atLine = red && (front >= stopFront[i] - 0.5f)
                               && (front <= stopFront[i] + SPEED_R + 1.0f);
            if (!atLine) carRX[i] += SPEED_R;
            if (carRX[i] > 210.0f) carRX[i] = -28.0f;
        }
    }

    // ── Left-going cars ──────────────────────────────────────────────────────
    {
        const float GAP = 2.0f;
        // Each car's effective stop left = STOP_L, unless a car ahead forces it forward
        float stopLeft[2] = { STOP_L, STOP_L };
        for (int i = 0; i < 2; i++)
            for (int j = 0; j < 2; j++) {
                if (j == i) continue;
                if (carLX[j] < carLX[i]) {                    // car j is ahead of car i
                    float limit = carLX[j] + 25.0f + GAP;     // i's left must not go below here
                    if (limit > stopLeft[i]) stopLeft[i] = limit;
                }
            }

        for (int i = 0; i < 2; i++) {
            float front  = carLX[i];
            bool  red    = (lightState == 0);
            bool  atLine = red && (front <= stopLeft[i] + 0.5f)
                               && (front >= stopLeft[i] - SPEED_L - 1.0f);
            if (!atLine) carLX[i] -= SPEED_L;
            if (carLX[i] < -28.0f) carLX[i] = 210.0f;
        }
    }

    // ── Wheels ───────────────────────────────────────────────────────────────
    // Spin wheels only when cars are actually moving (not stopped on red)
    if (lightState != 0) {
        wheelAngleR -= 7.5f;
        if (wheelAngleR < -360.0f) wheelAngleR += 360.0f;
        wheelAngleL += 7.5f;
        if (wheelAngleL >  360.0f) wheelAngleL -= 360.0f;
    }

    // ── Clouds ───────────────────────────────────────────────────────────────
    for (int i = 0; i < 4; i++) {
        cloudX[i] += 0.04f;
        if (cloudX[i] > 215.0f) cloudX[i] = -22.0f;
    }

    // ── Walking character ────────────────────────────────────────────────────
    if (charLeft) {
        charX      -= 0.20f;
        charLeg    -= 0.13f;
        charFacing  = false;
        if (charX < 3.0f) charX = 3.0f;
    } else if (charRight) {
        charX      += 0.20f;
        charLeg    += 0.13f;
        charFacing  = true;
        if (charX > 197.0f) charX = 197.0f;
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Keyboard  (special keys: arrow keys)
// ─────────────────────────────────────────────────────────────────────────────
void specialDown(int key, int /*x*/, int /*y*/)
{
    if (key == GLUT_KEY_LEFT)  charLeft  = true;
    if (key == GLUT_KEY_RIGHT) charRight = true;
}

void specialUp(int key, int /*x*/, int /*y*/)
{
    if (key == GLUT_KEY_LEFT)  charLeft  = false;
    if (key == GLUT_KEY_RIGHT) charRight = false;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Init + main
// ─────────────────────────────────────────────────────────────────────────────
void init()
{
    glClearColor(0.15f, 0.42f, 0.80f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 200.0, 0.0, 150.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1920,  1080);
    glutInitWindowPosition(60, 60);
    glutCreateWindow("Animated City Road Scene");

    init();
    glutDisplayFunc(display);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}
