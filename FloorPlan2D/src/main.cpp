#include "types.h"
#include "canvas.h"
#include "ui.h"

#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Compatibility shim for linking newer libfreeglut_static.a with TDM-GCC 4.9.2 (Dev-C++)
#if defined(__MINGW32__) && defined(FREEGLUT_STATIC) && (__GNUC__ < 6)
extern "C" {
    static FILE* __cdecl fp2d_acrt_iob_func(unsigned index) {
        return &__iob_func()[index];
    }
    FILE* (__cdecl *__imp___acrt_iob_func)(unsigned) = fp2d_acrt_iob_func;
}
#endif

using namespace fp2d;

// ============================================================================
// Global State (Day 1 Core Skeleton)
// ============================================================================
static int g_winWidth  = WINDOW_WIDTH;
static int g_winHeight = WINDOW_HEIGHT;

static AppState  g_state;
static Canvas    g_canvas(WINDOW_WIDTH, WINDOW_HEIGHT);
static UIManager g_ui;

// ============================================================================
// Coordinate Conversion & Snap-to-Grid (TV2 - Day 1)
// ============================================================================

// Convert GLUT screen coordinates (top-left origin) to unified Canvas coordinates (bottom-left origin)
Point2D screenToCanvas(int mouseX, int mouseY) {
    return Point2D(static_cast<double>(mouseX),
                   static_cast<double>(g_winHeight - 1 - mouseY));
}

// Snap a Canvas point to the nearest grid intersection aligned with canvasRegion origin
Point2D snapToGrid(const Point2D& pt, int gridSize) {
    if (gridSize <= 1) {
        return pt;
    }
    Rect region = g_canvas.getCanvasRegion();
    double relX = pt.x - static_cast<double>(region.x);
    double relY = pt.y - static_cast<double>(region.y);

    double snappedX = std::floor(relX / gridSize + 0.5) * gridSize + static_cast<double>(region.x);
    double snappedY = std::floor(relY / gridSize + 0.5) * gridSize + static_cast<double>(region.y);

    return Point2D(snappedX, snappedY);
}

static Point2D applySnapIfEnabled(const Point2D& pt) {
    return g_state.snapEnabled ? snapToGrid(pt, g_state.gridSize) : pt;
}

// ============================================================================
// GLUT Callbacks
// ============================================================================

static void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // 1. Clear software PixelBuffer & draw background grid
    g_canvas.clearCanvas(Colors::CANVAS_BG);
    if (g_state.showGrid) {
        g_canvas.drawGrid(g_state.gridSize, Colors::GRID_MINOR, Colors::GRID_MAJOR);
    }

    // 2. Draw live snap crosshair when cursor is inside the Canvas region
    if (g_state.cursorInCanvas) {
        int sx = static_cast<int>(g_state.cursorSnappedPos.x);
        int sy = static_cast<int>(g_state.cursorSnappedPos.y);
        g_canvas.drawCrosshair(sx, sy, 6, Colors::SELECT_HL);
    }

    // 3. Flush PixelBuffer to OpenGL framebuffer
    g_canvas.render();

    // 4. Optional Clipping Window preview overlay (Day 4/5 will hook Cohen-Sutherland)
    if (g_state.clipWindow.enabled) {
        Rect clipRect(
            g_state.clipWindow.xmin,
            g_state.clipWindow.ymin,
            g_state.clipWindow.xmax - g_state.clipWindow.xmin,
            g_state.clipWindow.ymax - g_state.clipWindow.ymin
        );
        drawRectBorderGL(clipRect, Colors::CLIP_BORDER, 2.0f);
        drawText(static_cast<float>(clipRect.x + 6),
                 static_cast<float>(clipRect.y + clipRect.h - 16),
                 "Clipping Window (Cohen-Sutherland)",
                 Colors::CLIP_BORDER,
                 GLUT_BITMAP_HELVETICA_12);
    }

    // 5. Render Topbar, Bottom Toolbar & HUD on top
    g_ui.render(g_state, g_winWidth, g_winHeight);

    glutSwapBuffers();
}

static void reshape(int w, int h) {
    if (w < 1) w = 1;
    if (h < 1) h = 1;

    g_winWidth  = w;
    g_winHeight = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<double>(w), 0.0, static_cast<double>(h));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    g_canvas.resize(w, h);
    g_ui.layout(w, h);
    glutPostRedisplay();
}

static void mouse(int button, int state, int x, int y) {
    Point2D canvasPt = screenToCanvas(x, y);
    int cx = static_cast<int>(canvasPt.x);
    int cy = static_cast<int>(canvasPt.y);

    g_state.cursorCanvasPos  = canvasPt;
    g_state.cursorSnappedPos = applySnapIfEnabled(canvasPt);
    g_state.cursorInCanvas   = g_canvas.isInsideCanvasRegion(cx, cy);

    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            UIButtonId clickedId = BTN_NONE;
            if (g_ui.handleClick(cx, cy, g_state, clickedId)) {
                glutPostRedisplay();
                return;
            }

            if (g_state.cursorInCanvas) {
                g_state.isDragging = true;
                g_state.dragStartPos = g_state.cursorSnappedPos;

                char buf[96];
                std::snprintf(buf, sizeof(buf), "Click at (%d, %d)",
                              static_cast<int>(g_state.dragStartPos.x),
                              static_cast<int>(g_state.dragStartPos.y));
                g_state.statusMessage = buf;
            }
        } else if (state == GLUT_UP) {
            g_state.isDragging = false;
        }
    }

    glutPostRedisplay();
}

static void motion(int x, int y) {
    Point2D canvasPt = screenToCanvas(x, y);
    int cx = static_cast<int>(canvasPt.x);
    int cy = static_cast<int>(canvasPt.y);

    g_state.cursorCanvasPos  = canvasPt;
    g_state.cursorSnappedPos = applySnapIfEnabled(canvasPt);
    g_state.cursorInCanvas   = g_canvas.isInsideCanvasRegion(cx, cy);

    glutPostRedisplay();
}

static void passiveMotion(int x, int y) {
    Point2D canvasPt = screenToCanvas(x, y);
    int cx = static_cast<int>(canvasPt.x);
    int cy = static_cast<int>(canvasPt.y);

    g_state.cursorCanvasPos  = canvasPt;
    g_state.cursorSnappedPos = applySnapIfEnabled(canvasPt);
    g_state.cursorInCanvas   = g_canvas.isInsideCanvasRegion(cx, cy);

    g_ui.updateHover(cx, cy);
    glutPostRedisplay();
}

static void keyboard(unsigned char key, int x, int y) {
    (void)x;
    (void)y;

    switch (key) {
        case 27: // ESC
            std::exit(0);
            break;
        case 'g':
        case 'G':
            g_state.showGrid = !g_state.showGrid;
            g_state.statusMessage = g_state.showGrid ? "Grid ON" : "Grid OFF";
            break;
        case 's':
        case 'S':
            g_state.snapEnabled = !g_state.snapEnabled;
            g_state.statusMessage = g_state.snapEnabled ? "Snap-to-Grid ON" : "Snap-to-Grid OFF";
            break;
        case 'c':
        case 'C':
            g_state.clipWindow.enabled = !g_state.clipWindow.enabled;
            g_state.statusMessage = g_state.clipWindow.enabled ? "Clipping Window ON" : "Clipping Window OFF";
            break;
        case 'd':
        case 'D':
            g_state.showDimensions = !g_state.showDimensions;
            g_state.statusMessage = g_state.showDimensions ? "Dimension ON" : "Dimension OFF";
            break;
        case '1': g_state.activeTool = TOOL_ROOM;   g_state.statusMessage = "Tool: Room";   break;
        case '2': g_state.activeTool = TOOL_WALL;   g_state.statusMessage = "Tool: Wall";   break;
        case '3': g_state.activeTool = TOOL_DOOR;   g_state.statusMessage = "Tool: Door";   break;
        case '4': g_state.activeTool = TOOL_WINDOW; g_state.statusMessage = "Tool: Window"; break;
        case '5': g_state.activeTool = TOOL_CLOSET; g_state.statusMessage = "Tool: Closet"; break;
        case '6': g_state.activeTool = TOOL_FILL;   g_state.statusMessage = "Tool: Fill";   break;
        case '7': g_state.activeTool = TOOL_SELECT; g_state.statusMessage = "Tool: Select"; break;
        default:
            break;
    }

    glutPostRedisplay();
}

static void specialKeys(int key, int x, int y) {
    (void)x;
    (void)y;

    switch (key) {
        case GLUT_KEY_UP:    g_state.statusMessage = "Special Key: UP (2D Translate in Day 4)";    break;
        case GLUT_KEY_DOWN:  g_state.statusMessage = "Special Key: DOWN (2D Translate in Day 4)";  break;
        case GLUT_KEY_LEFT:  g_state.statusMessage = "Special Key: LEFT (2D Translate in Day 4)";  break;
        case GLUT_KEY_RIGHT: g_state.statusMessage = "Special Key: RIGHT (2D Translate in Day 4)"; break;
        default:
            break;
    }

    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(80, 40);
    glutCreateWindow("FloorPlan 2D - Do Hoa May Tinh");

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    g_canvas.init(WINDOW_WIDTH, WINDOW_HEIGHT);
    g_ui.layout(WINDOW_WIDTH, WINDOW_HEIGHT);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutPassiveMotionFunc(passiveMotion);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}
