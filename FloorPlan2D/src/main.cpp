#include "types.h"
#include "canvas.h"
#include "ui.h"
#include "algo_draw.h"
#include "algo_transform.h"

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
// Global State
// ============================================================================
static int g_winWidth  = WINDOW_WIDTH;
static int g_winHeight = WINDOW_HEIGHT;

static AppState  g_state;
static Canvas    g_canvas(WINDOW_WIDTH, WINDOW_HEIGHT);
static UIManager g_ui;

// ============================================================================
// Coordinate Conversion & Snap-to-Grid (TV2 - Day 1)
// ============================================================================

Point2D screenToCanvas(int mouseX, int mouseY) {
    return Point2D(static_cast<double>(mouseX),
                   static_cast<double>(g_winHeight - 1 - mouseY));
}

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

static int toPixel(double v) {
    return static_cast<int>(std::floor(v + 0.5));
}

// ============================================================================
// Day 2 Visual Showcase: Bresenham Walls (all octants), Midpoint Circle & Arcs
// ============================================================================
static void loadDay2Showcase() {
    g_state.walls.clear();
    g_state.doors.clear();
    g_state.windows.clear();
    g_state.furnitures.clear();
    g_state.roomSeeds.clear();
    g_state.nextEntityId = 1;

    // Outer room walls (thick Bresenham horizontal, vertical, and angled wall)
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(200, 184), Point2D(760, 184), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(760, 184), Point2D(760, 564), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(760, 564), Point2D(320, 564), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(320, 564), Point2D(200, 444), 6)); // 45-deg octant wall
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(200, 444), Point2D(200, 184), 6));

    // Interior partition wall
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(480, 184), Point2D(480, 564), 5));

    // Door 1 on bottom wall (opens upward-right: 0 -> 90 deg)
    Door d1;
    d1.id         = g_state.nextEntityId++;
    d1.hinge      = Point2D(280, 184);
    d1.endPoint   = Point2D(340, 184);
    d1.radius     = 60.0;
    d1.startAngle = 0.0;
    d1.endAngle   = 90.0;
    d1.swingDir   = 1;
    d1.color      = Colors::DOOR_ORANGE;
    g_state.doors.push_back(d1);

    // Door 2 on interior partition wall (opens right-up: 0 -> 90 deg from vertical wall)
    Door d2;
    d2.id         = g_state.nextEntityId++;
    d2.hinge      = Point2D(480, 324);
    d2.endPoint   = Point2D(480, 384);
    d2.radius     = 60.0;
    d2.startAngle = 0.0;
    d2.endAngle   = 90.0;
    d2.swingDir   = 1;
    d2.color      = Colors::DOOR_ORANGE;
    g_state.doors.push_back(d2);

    // Window on top wall (blue thick Bresenham)
    WindowOpening win1;
    win1.id        = g_state.nextEntityId++;
    win1.p1        = Point2D(540, 564);
    win1.p2        = Point2D(680, 564);
    win1.thickness = 6;
    win1.color     = Colors::WINDOW_BLUE;
    g_state.windows.push_back(win1);

    // Round table (Midpoint Circle)
    Furniture table;
    table.id     = g_state.nextEntityId++;
    table.type   = FURN_ROUND_TABLE;
    table.center = Point2D(620, 364);
    table.radius = 45.0;
    table.color  = Colors::FURNITURE;
    g_state.furnitures.push_back(table);

    // Closet (Bresenham Rectangle)
    Furniture closet;
    closet.id     = g_state.nextEntityId++;
    closet.type   = FURN_CLOSET;
    closet.center = Point2D(340, 484);
    closet.width  = 120.0;
    closet.height = 44.0;
    closet.color  = Colors::FURNITURE;
    g_state.furnitures.push_back(closet);

    g_state.statusMessage = "Day 2 Showcase loaded (Bresenham + Midpoint). Press T to reload.";
}

// ============================================================================
// Entity Rendering Pipeline (Day 2: Bresenham & Midpoint on PixelBuffer)
// ============================================================================
static void renderSceneEntities() {
    // 1. Walls (Thick Bresenham)
    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        const Wall& w = g_state.walls[i];
        Color col = w.selected ? Colors::SELECT_HL : w.color;
        drawThickLineBresenham(g_canvas,
                               toPixel(w.p1.x), toPixel(w.p1.y),
                               toPixel(w.p2.x), toPixel(w.p2.y),
                               w.thickness, col);
    }

    // 2. Windows (Thick Bresenham in blue)
    for (size_t i = 0; i < g_state.windows.size(); ++i) {
        const WindowOpening& win = g_state.windows[i];
        Color col = win.selected ? Colors::SELECT_HL : win.color;
        drawThickLineBresenham(g_canvas,
                               toPixel(win.p1.x), toPixel(win.p1.y),
                               toPixel(win.p2.x), toPixel(win.p2.y),
                               win.thickness, col);
    }

    // 3. Doors (Orange leaf + Midpoint 1/4 swing arc)
    for (size_t i = 0; i < g_state.doors.size(); ++i) {
        const Door& d = g_state.doors[i];
        Color col = d.selected ? Colors::SELECT_HL : d.color;
        int hx = toPixel(d.hinge.x);
        int hy = toPixel(d.hinge.y);
        int ex = toPixel(d.endPoint.x);
        int ey = toPixel(d.endPoint.y);

        // Door frame/threshold line along the wall
        drawThickLineBresenham(g_canvas, hx, hy, ex, ey, 4, col);

        // Open door leaf at endAngle
        const double PI = 3.14159265358979323846;
        double rad = d.endAngle * PI / 180.0;
        int lx = hx + toPixel(d.radius * std::cos(rad));
        int ly = hy + toPixel(d.radius * std::sin(rad));
        drawThickLineBresenham(g_canvas, hx, hy, lx, ly, 3, col);

        // Quarter-circle swing arc using Midpoint algorithm
        drawArcMidpoint(g_canvas, hx, hy, toPixel(d.radius),
                        d.startAngle, d.endAngle, col, false);
    }

    // 4. Furniture (Midpoint Circle for round table, Bresenham Rect for closet)
    for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
        const Furniture& f = g_state.furnitures[i];
        Color col = f.selected ? Colors::SELECT_HL : f.color;
        int cx = toPixel(f.center.x);
        int cy = toPixel(f.center.y);

        if (f.type == FURN_ROUND_TABLE) {
            int r = toPixel(f.radius);
            drawCircleMidpoint(g_canvas, cx, cy, r, col);
            if (r > 6) {
                drawCircleMidpoint(g_canvas, cx, cy, r - 4, col);
            }
        } else {
            int hw = toPixel(f.width * 0.5);
            int hh = toPixel(f.height * 0.5);
            drawRectBresenham(g_canvas, cx - hw, cy - hh, cx + hw, cy + hh, 2, col);
            // Cross lines inside closet
            drawLineBresenham(g_canvas, cx - hw, cy - hh, cx + hw, cy + hh, col);
            drawLineBresenham(g_canvas, cx - hw, cy + hh, cx + hw, cy - hh, col);
        }
    }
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

    // 2. Render architectural entities on PixelBuffer (Bresenham + Midpoint)
    renderSceneEntities();

    // 3. Draw live snap crosshair when cursor is inside the Canvas region
    if (g_state.cursorInCanvas) {
        int sx = toPixel(g_state.cursorSnappedPos.x);
        int sy = toPixel(g_state.cursorSnappedPos.y);
        g_canvas.drawCrosshair(sx, sy, 6, Colors::SELECT_HL);
    }

    // 4. Flush PixelBuffer to OpenGL framebuffer
    g_canvas.render();

    // 5. Optional Clipping Window preview overlay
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

    // 6. Render Topbar, Bottom Toolbar & HUD on top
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
    int cx = toPixel(canvasPt.x);
    int cy = toPixel(canvasPt.y);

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
                              toPixel(g_state.dragStartPos.x),
                              toPixel(g_state.dragStartPos.y));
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
    int cx = toPixel(canvasPt.x);
    int cy = toPixel(canvasPt.y);

    g_state.cursorCanvasPos  = canvasPt;
    g_state.cursorSnappedPos = applySnapIfEnabled(canvasPt);
    g_state.cursorInCanvas   = g_canvas.isInsideCanvasRegion(cx, cy);

    glutPostRedisplay();
}

static void passiveMotion(int x, int y) {
    Point2D canvasPt = screenToCanvas(x, y);
    int cx = toPixel(canvasPt.x);
    int cy = toPixel(canvasPt.y);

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
        case 't':
        case 'T':
            loadDay2Showcase();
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
    loadDay2Showcase();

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
