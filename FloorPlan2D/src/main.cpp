#include "types.h"
#include "canvas.h"
#include "ui.h"
#include "algo_draw.h"
#include "algo_transform.h"
#include "algo_fill.h"

#include <GL/glut.h>
#include <algorithm>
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

namespace {
    const double PI = 3.14159265358979323846;

    double pointDist(const Point2D& a, const Point2D& b) {
        double dx = b.x - a.x;
        double dy = b.y - a.y;
        return std::sqrt(dx * dx + dy * dy);
    }

    // Closest point on segment AB to point P; returns perpendicular distance
    double closestPointOnSegment(const Point2D& p, const Point2D& a, const Point2D& b,
                                 Point2D& outClosest, double& outT) {
        double dx = b.x - a.x;
        double dy = b.y - a.y;
        double len2 = dx * dx + dy * dy;
        if (len2 < 1e-9) {
            outClosest = a;
            outT = 0.0;
            return pointDist(p, a);
        }
        double t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / len2;
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;
        outT = t;
        outClosest = Point2D(a.x + t * dx, a.y + t * dy);
        return pointDist(p, outClosest);
    }
}

// ============================================================================
// Global State
// ============================================================================
static int g_winWidth  = WINDOW_WIDTH;
static int g_winHeight = WINDOW_HEIGHT;

static AppState  g_state;
static Canvas    g_canvas(WINDOW_WIDTH, WINDOW_HEIGHT);
static UIManager g_ui;

// Two-click wall drawing state
static bool    g_wallPendingStart = false;
static Point2D g_wallStartPt;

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
// Day 3 Helper: Snap Door / Window to Nearest Wall (TV2)
// ============================================================================
struct WallHit {
    int wallIndex;
    Point2D projectedPt;
    double distance;

    WallHit() : wallIndex(-1), projectedPt(), distance(1e9) {}
};

static WallHit findNearestWall(const Point2D& pt, double maxDist) {
    WallHit best;
    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        Point2D proj;
        double t = 0.0;
        double d = closestPointOnSegment(pt, g_state.walls[i].p1, g_state.walls[i].p2, proj, t);
        if (d <= maxDist && d < best.distance) {
            best.wallIndex   = static_cast<int>(i);
            best.projectedPt = proj;
            best.distance    = d;
        }
    }
    return best;
}

static void placeDoorAt(const Point2D& clickPt) {
    const double defaultLen = 48.0;
    WallHit hit = findNearestWall(clickPt, 30.0);

    Door d;
    d.id = g_state.nextEntityId++;
    d.color = Colors::DOOR_ORANGE;
    d.swingDir = 1;

    if (hit.wallIndex >= 0) {
        const Wall& w = g_state.walls[hit.wallIndex];
        double wallLen = pointDist(w.p1, w.p2);
        if (wallLen < 12.0) {
            return;
        }
        double ux = (w.p2.x - w.p1.x) / wallLen;
        double uy = (w.p2.y - w.p1.y) / wallLen;
        double len = std::min(defaultLen, wallLen * 0.7);

        // Clamp center along wall so door stays within [p1, p2]
        double projDist = (hit.projectedPt.x - w.p1.x) * ux + (hit.projectedPt.y - w.p1.y) * uy;
        double half = len * 0.5;
        if (projDist < half) projDist = half;
        if (projDist > wallLen - half) projDist = wallLen - half;

        d.wallId   = w.id;
        d.hinge    = Point2D(w.p1.x + (projDist - half) * ux, w.p1.y + (projDist - half) * uy);
        d.endPoint = Point2D(w.p1.x + (projDist + half) * ux, w.p1.y + (projDist + half) * uy);
        d.radius   = len;

        double baseAngle = std::atan2(uy, ux) * 180.0 / PI;
        d.startAngle = baseAngle;
        d.endAngle   = baseAngle + 90.0;
        g_state.statusMessage = "Placed Door snapped to wall";
    } else {
        Point2D p = applySnapIfEnabled(clickPt);
        d.wallId     = -1;
        d.hinge      = p;
        d.endPoint   = Point2D(p.x + defaultLen, p.y);
        d.radius     = defaultLen;
        d.startAngle = 0.0;
        d.endAngle   = 90.0;
        g_state.statusMessage = "Placed standalone Door";
    }

    g_state.doors.push_back(d);
}

static void placeWindowAt(const Point2D& clickPt) {
    const double defaultLen = 64.0;
    WallHit hit = findNearestWall(clickPt, 30.0);

    WindowOpening win;
    win.id        = g_state.nextEntityId++;
    win.thickness = 6;
    win.color     = Colors::WINDOW_BLUE;

    if (hit.wallIndex >= 0) {
        const Wall& w = g_state.walls[hit.wallIndex];
        double wallLen = pointDist(w.p1, w.p2);
        if (wallLen < 12.0) {
            return;
        }
        double ux = (w.p2.x - w.p1.x) / wallLen;
        double uy = (w.p2.y - w.p1.y) / wallLen;
        double len = std::min(defaultLen, wallLen * 0.75);

        double projDist = (hit.projectedPt.x - w.p1.x) * ux + (hit.projectedPt.y - w.p1.y) * uy;
        double half = len * 0.5;
        if (projDist < half) projDist = half;
        if (projDist > wallLen - half) projDist = wallLen - half;

        win.wallId = w.id;
        win.p1 = Point2D(w.p1.x + (projDist - half) * ux, w.p1.y + (projDist - half) * uy);
        win.p2 = Point2D(w.p1.x + (projDist + half) * ux, w.p1.y + (projDist + half) * uy);
        g_state.statusMessage = "Placed Window snapped to wall";
    } else {
        Point2D p = applySnapIfEnabled(clickPt);
        win.wallId = -1;
        win.p1 = Point2D(p.x - defaultLen * 0.5, p.y);
        win.p2 = Point2D(p.x + defaultLen * 0.5, p.y);
        g_state.statusMessage = "Placed standalone Window";
    }

    g_state.windows.push_back(win);
}

static void placeFurnitureAt(const Point2D& snappedPt) {
    Furniture f;
    f.id     = g_state.nextEntityId++;
    f.type   = g_state.activeFurnitureType;
    f.center = snappedPt;
    f.color  = Colors::FURNITURE;

    if (f.type == FURN_CLOSET) {
        f.width  = 80.0;
        f.height = 36.0;
        g_state.statusMessage = "Placed Closet (press Tab to switch furniture type)";
    } else if (f.type == FURN_ROUND_TABLE) {
        f.radius = 34.0;
        g_state.statusMessage = "Placed Round Table (Midpoint Circle)";
    } else {
        f.width  = 96.0;
        f.height = 56.0;
        g_state.statusMessage = "Placed Oval Table (Midpoint Ellipse)";
    }

    g_state.furnitures.push_back(f);
}

// ============================================================================
// Sample Showcase (Press T to load/reload)
// ============================================================================
static void loadShowcase() {
    g_state.walls.clear();
    g_state.doors.clear();
    g_state.windows.clear();
    g_state.furnitures.clear();
    g_state.roomSeeds.clear();
    g_state.roomLabels.clear();
    g_state.nextEntityId   = 1;
    g_state.nextRoomNumber = 1;

    // Outer walls (2 rooms)
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(200, 184), Point2D(760, 184), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(760, 184), Point2D(760, 564), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(760, 564), Point2D(200, 564), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(200, 564), Point2D(200, 184), 6));

    // Interior partition wall
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(480, 184), Point2D(480, 564), 5));

    // Room labels
    g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++, "Room 1", Point2D(340, 374)));
    g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++, "Room 2", Point2D(620, 374)));
    g_state.nextRoomNumber = 3;

    // Doors
    Door d1;
    d1.id = g_state.nextEntityId++;
    d1.hinge = Point2D(280, 184);
    d1.endPoint = Point2D(340, 184);
    d1.radius = 60.0;
    d1.startAngle = 0.0;
    d1.endAngle = 90.0;
    d1.swingDir = 1;
    d1.color = Colors::DOOR_ORANGE;
    g_state.doors.push_back(d1);

    Door d2;
    d2.id = g_state.nextEntityId++;
    d2.hinge = Point2D(480, 324);
    d2.endPoint = Point2D(480, 384);
    d2.radius = 60.0;
    d2.startAngle = 0.0;
    d2.endAngle = 90.0;
    d2.swingDir = 1;
    d2.color = Colors::DOOR_ORANGE;
    g_state.doors.push_back(d2);

    // Window
    WindowOpening win1;
    win1.id = g_state.nextEntityId++;
    win1.p1 = Point2D(540, 564);
    win1.p2 = Point2D(680, 564);
    win1.thickness = 6;
    win1.color = Colors::WINDOW_BLUE;
    g_state.windows.push_back(win1);

    // Oval table (Midpoint Ellipse) & Round table (Midpoint Circle) & Closet
    Furniture oval;
    oval.id = g_state.nextEntityId++;
    oval.type = FURN_ELLIPSE_TABLE;
    oval.center = Point2D(620, 454);
    oval.width = 96.0;
    oval.height = 54.0;
    oval.color = Colors::FURNITURE;
    g_state.furnitures.push_back(oval);

    Furniture table;
    table.id = g_state.nextEntityId++;
    table.type = FURN_ROUND_TABLE;
    table.center = Point2D(620, 284);
    table.radius = 36.0;
    table.color = Colors::FURNITURE;
    g_state.furnitures.push_back(table);

    Furniture closet;
    closet.id = g_state.nextEntityId++;
    closet.type = FURN_CLOSET;
    closet.center = Point2D(340, 504);
    closet.width = 120.0;
    closet.height = 40.0;
    closet.color = Colors::FURNITURE;
    g_state.furnitures.push_back(closet);

    // Initial pastel fill seeds to showcase non-recursive Flood Fill
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 240, 240, Colors::ROOM_CREAM));
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 520, 240, Colors::ROOM_BLUE));

    g_state.statusMessage = "Day 3 Ready: Draw Room/Wall/Door/Window/Closet/Fill (Tab switches furniture, T reloads)";
}

// ============================================================================
// Entity Rendering Pipeline (Layered for clean Flood Fill + crisp walls)
// ============================================================================
static void drawStructuralBoundaries() {
    // Walls
    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        const Wall& w = g_state.walls[i];
        Color col = w.selected ? Colors::SELECT_HL : w.color;
        drawThickLineBresenham(g_canvas,
                               toPixel(w.p1.x), toPixel(w.p1.y),
                               toPixel(w.p2.x), toPixel(w.p2.y),
                               w.thickness, col);
    }
    // Windows (close wall openings for Flood Fill)
    for (size_t i = 0; i < g_state.windows.size(); ++i) {
        const WindowOpening& win = g_state.windows[i];
        Color col = win.selected ? Colors::SELECT_HL : win.color;
        drawThickLineBresenham(g_canvas,
                               toPixel(win.p1.x), toPixel(win.p1.y),
                               toPixel(win.p2.x), toPixel(win.p2.y),
                               win.thickness, col);
    }
    // Door thresholds (close wall openings for Flood Fill)
    for (size_t i = 0; i < g_state.doors.size(); ++i) {
        const Door& d = g_state.doors[i];
        Color col = d.selected ? Colors::SELECT_HL : d.color;
        drawThickLineBresenham(g_canvas,
                               toPixel(d.hinge.x), toPixel(d.hinge.y),
                               toPixel(d.endPoint.x), toPixel(d.endPoint.y),
                               4, col);
    }
}

static void drawDoorsAndFurniture() {
    // Doors (open leaf + Midpoint 1/4 swing arc)
    for (size_t i = 0; i < g_state.doors.size(); ++i) {
        const Door& d = g_state.doors[i];
        Color col = d.selected ? Colors::SELECT_HL : d.color;
        int hx = toPixel(d.hinge.x);
        int hy = toPixel(d.hinge.y);
        int ex = toPixel(d.endPoint.x);
        int ey = toPixel(d.endPoint.y);

        drawThickLineBresenham(g_canvas, hx, hy, ex, ey, 4, col);

        double rad = d.endAngle * PI / 180.0;
        int lx = hx + toPixel(d.radius * std::cos(rad));
        int ly = hy + toPixel(d.radius * std::sin(rad));
        drawThickLineBresenham(g_canvas, hx, hy, lx, ly, 3, col);

        drawArcMidpoint(g_canvas, hx, hy, toPixel(d.radius),
                        d.startAngle, d.endAngle, col, false);
    }

    // Furniture (Closet / Round Table / Oval Table)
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
        } else if (f.type == FURN_ELLIPSE_TABLE || f.type == FURN_SINK) {
            int rx = toPixel(f.width * 0.5);
            int ry = toPixel(f.height * 0.5);
            drawEllipseMidpoint(g_canvas, cx, cy, rx, ry, col);
            if (rx > 6 && ry > 6) {
                drawEllipseMidpoint(g_canvas, cx, cy, rx - 5, ry - 5, col);
            }
        } else {
            int hw = toPixel(f.width * 0.5);
            int hh = toPixel(f.height * 0.5);
            drawRectBresenham(g_canvas, cx - hw, cy - hh, cx + hw, cy + hh, 2, col);
            drawLineBresenham(g_canvas, cx - hw, cy - hh, cx + hw, cy + hh, col);
            drawLineBresenham(g_canvas, cx - hw, cy + hh, cx + hw, cy - hh, col);
        }
    }
}

static void drawLivePreviews() {
    if (!g_state.cursorInCanvas) {
        return;
    }
    int curX = toPixel(g_state.cursorSnappedPos.x);
    int curY = toPixel(g_state.cursorSnappedPos.y);

    if (g_state.activeTool == TOOL_WALL) {
        if (g_state.isDragging) {
            drawDashedLineBresenham(g_canvas,
                                    toPixel(g_state.dragStartPos.x), toPixel(g_state.dragStartPos.y),
                                    curX, curY, Colors::WINDOW_BLUE, 8, 5);
        } else if (g_wallPendingStart) {
            drawDashedLineBresenham(g_canvas,
                                    toPixel(g_wallStartPt.x), toPixel(g_wallStartPt.y),
                                    curX, curY, Colors::WINDOW_BLUE, 8, 5);
        }
    } else if (g_state.activeTool == TOOL_ROOM && g_state.isDragging) {
        int x1 = toPixel(g_state.dragStartPos.x);
        int y1 = toPixel(g_state.dragStartPos.y);
        drawDashedLineBresenham(g_canvas, x1, y1, curX, y1, Colors::WINDOW_BLUE, 8, 5);
        drawDashedLineBresenham(g_canvas, curX, y1, curX, curY, Colors::WINDOW_BLUE, 8, 5);
        drawDashedLineBresenham(g_canvas, curX, curY, x1, curY, Colors::WINDOW_BLUE, 8, 5);
        drawDashedLineBresenham(g_canvas, x1, curY, x1, y1, Colors::WINDOW_BLUE, 8, 5);
    }
}

// ============================================================================
// GLUT Callbacks
// ============================================================================

static void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Layer 1: Clear PixelBuffer to clean background
    g_canvas.clearCanvas(Colors::CANVAS_BG);

    // Layer 2: Draw closed structural boundaries (walls + windows + door thresholds)
    drawStructuralBoundaries();

    // Layer 3: Non-recursive Flood Fill for each saved RoomSeed
    for (size_t i = 0; i < g_state.roomSeeds.size(); ++i) {
        const RoomSeed& seed = g_state.roomSeeds[i];
        floodFillQueue(g_canvas, seed.x, seed.y, seed.fillColor);
    }

    // Layer 4: Draw grid on unfilled background so rooms stay crisp pastel
    if (g_state.showGrid) {
        g_canvas.drawGrid(g_state.gridSize, Colors::GRID_MINOR, Colors::GRID_MAJOR, true, Colors::CANVAS_BG);
    }

    // Layer 5: Redraw crisp structural walls + doors (with arcs) + furniture on top
    drawStructuralBoundaries();
    drawDoorsAndFurniture();

    // Layer 6: Interactive dashed previews & snap crosshair
    drawLivePreviews();
    if (g_state.cursorInCanvas) {
        g_canvas.drawCrosshair(toPixel(g_state.cursorSnappedPos.x),
                               toPixel(g_state.cursorSnappedPos.y),
                               6, Colors::SELECT_HL);
    }

    // Flush PixelBuffer to OpenGL framebuffer
    g_canvas.render();

    // Layer 7: Room Labels (GL bitmap text on top of PixelBuffer)
    for (size_t i = 0; i < g_state.roomLabels.size(); ++i) {
        const RoomLabel& lbl = g_state.roomLabels[i];
        drawText(static_cast<float>(lbl.pos.x - 24.0),
                 static_cast<float>(lbl.pos.y - 4.0),
                 lbl.text, Colors::BLACK, GLUT_BITMAP_HELVETICA_12);
    }

    // Optional Clipping Window preview overlay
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

    // Layer 8: Topbar, Bottom Toolbar & Palette UI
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

static void handleFillClick(int cx, int cy) {
    // Test fill on current buffer (prepared with clean background + boundaries)
    g_canvas.clearCanvas(Colors::CANVAS_BG);
    drawStructuralBoundaries();
    for (size_t i = 0; i < g_state.roomSeeds.size(); ++i) {
        floodFillQueue(g_canvas, g_state.roomSeeds[i].x, g_state.roomSeeds[i].y, g_state.roomSeeds[i].fillColor);
    }

    FillResult res = floodFillQueue(g_canvas, cx, cy, g_state.activeFillColor);
    if (res.pixelsFilled == 0) {
        g_state.statusMessage = "Fill skipped (clicked on wall or same color)";
        return;
    }
    if (res.hitCanvasEdge) {
        g_state.statusMessage = "Warning: Open boundary! Close room walls before filling.";
        return;
    }

    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, cx, cy, g_state.activeFillColor));
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Filled room (%d pixels) with Flood Fill BFS", res.pixelsFilled);
    g_state.statusMessage = buf;
}

static void mouse(int button, int state, int x, int y) {
    Point2D canvasPt = screenToCanvas(x, y);
    int cx = toPixel(canvasPt.x);
    int cy = toPixel(canvasPt.y);

    g_state.cursorCanvasPos  = canvasPt;
    g_state.cursorSnappedPos = applySnapIfEnabled(canvasPt);
    g_state.cursorInCanvas   = g_canvas.isInsideCanvasRegion(cx, cy);

    // Right click cancels pending 2-click wall or cycles furniture type
    if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        if (g_wallPendingStart) {
            g_wallPendingStart = false;
            g_state.statusMessage = "Cancelled wall placement";
        } else if (g_state.activeTool == TOOL_CLOSET) {
            if (g_state.activeFurnitureType == FURN_CLOSET) {
                g_state.activeFurnitureType = FURN_ROUND_TABLE;
                g_state.statusMessage = "Furniture: Round Table (Midpoint Circle)";
            } else if (g_state.activeFurnitureType == FURN_ROUND_TABLE) {
                g_state.activeFurnitureType = FURN_ELLIPSE_TABLE;
                g_state.statusMessage = "Furniture: Oval Table (Midpoint Ellipse)";
            } else {
                g_state.activeFurnitureType = FURN_CLOSET;
                g_state.statusMessage = "Furniture: Closet (Bresenham Rect)";
            }
        }
        glutPostRedisplay();
        return;
    }

    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            UIButtonId clickedId = BTN_NONE;
            if (g_ui.handleClick(cx, cy, g_state, clickedId)) {
                g_wallPendingStart = false;
                g_state.isDragging = false;
                glutPostRedisplay();
                return;
            }

            if (!g_state.cursorInCanvas) {
                return;
            }

            switch (g_state.activeTool) {
                case TOOL_WALL:
                    if (g_wallPendingStart) {
                        // Complete 2-click wall
                        if (pointDist(g_wallStartPt, g_state.cursorSnappedPos) >= 4.0) {
                            g_state.walls.push_back(Wall(g_state.nextEntityId++,
                                                         g_wallStartPt,
                                                         g_state.cursorSnappedPos, 6));
                            g_state.statusMessage = "Added Wall (Bresenham)";
                        }
                        g_wallPendingStart = false;
                    } else {
                        g_state.isDragging = true;
                        g_state.dragStartPos = g_state.cursorSnappedPos;
                    }
                    break;

                case TOOL_ROOM:
                    g_state.isDragging = true;
                    g_state.dragStartPos = g_state.cursorSnappedPos;
                    break;

                case TOOL_DOOR:
                    placeDoorAt(canvasPt);
                    break;

                case TOOL_WINDOW:
                    placeWindowAt(canvasPt);
                    break;

                case TOOL_CLOSET:
                    placeFurnitureAt(g_state.cursorSnappedPos);
                    break;

                case TOOL_FILL:
                    handleFillClick(cx, cy);
                    break;

                default:
                    break;
            }
        } else if (state == GLUT_UP) {
            if (g_state.isDragging && g_state.cursorInCanvas) {
                Point2D endPt = g_state.cursorSnappedPos;
                if (g_state.activeTool == TOOL_WALL) {
                    if (pointDist(g_state.dragStartPos, endPt) >= 6.0) {
                        g_state.walls.push_back(Wall(g_state.nextEntityId++,
                                                     g_state.dragStartPos, endPt, 6));
                        g_state.statusMessage = "Added Wall (Bresenham)";
                    } else {
                        // Short click -> enter 2-click wall mode
                        g_wallPendingStart = true;
                        g_wallStartPt = g_state.dragStartPos;
                        g_state.statusMessage = "Click second point to finish Wall (Right-click to cancel)";
                    }
                } else if (g_state.activeTool == TOOL_ROOM) {
                    double w = std::fabs(endPt.x - g_state.dragStartPos.x);
                    double h = std::fabs(endPt.y - g_state.dragStartPos.y);
                    if (w >= 20.0 && h >= 20.0) {
                        double x1 = std::min(g_state.dragStartPos.x, endPt.x);
                        double y1 = std::min(g_state.dragStartPos.y, endPt.y);
                        double x2 = std::max(g_state.dragStartPos.x, endPt.x);
                        double y2 = std::max(g_state.dragStartPos.y, endPt.y);

                        g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(x1, y1), Point2D(x2, y1), 6));
                        g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(x2, y1), Point2D(x2, y2), 6));
                        g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(x2, y2), Point2D(x1, y2), 6));
                        g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(x1, y2), Point2D(x1, y1), 6));

                        char labelBuf[32];
                        std::snprintf(labelBuf, sizeof(labelBuf), "Room %d", g_state.nextRoomNumber++);
                        g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++,
                                                               labelBuf,
                                                               Point2D((x1 + x2) * 0.5, (y1 + y2) * 0.5)));
                        g_state.statusMessage = std::string("Created ") + labelBuf;
                    }
                }
            }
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
            if (g_wallPendingStart || g_state.isDragging) {
                g_wallPendingStart = false;
                g_state.isDragging = false;
                g_state.statusMessage = "Cancelled current drawing";
            } else {
                std::exit(0);
            }
            break;
        case 9: // Tab -> cycle furniture type
            if (g_state.activeFurnitureType == FURN_CLOSET) {
                g_state.activeFurnitureType = FURN_ROUND_TABLE;
                g_state.statusMessage = "Furniture: Round Table (Midpoint Circle)";
            } else if (g_state.activeFurnitureType == FURN_ROUND_TABLE) {
                g_state.activeFurnitureType = FURN_ELLIPSE_TABLE;
                g_state.statusMessage = "Furniture: Oval Table (Midpoint Ellipse)";
            } else {
                g_state.activeFurnitureType = FURN_CLOSET;
                g_state.statusMessage = "Furniture: Closet (Bresenham Rect)";
            }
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
            loadShowcase();
            break;
        case '1': g_state.activeTool = TOOL_ROOM;   g_wallPendingStart = false; g_state.statusMessage = "Tool: Room";   break;
        case '2': g_state.activeTool = TOOL_WALL;   g_wallPendingStart = false; g_state.statusMessage = "Tool: Wall";   break;
        case '3': g_state.activeTool = TOOL_DOOR;   g_wallPendingStart = false; g_state.statusMessage = "Tool: Door";   break;
        case '4': g_state.activeTool = TOOL_WINDOW; g_wallPendingStart = false; g_state.statusMessage = "Tool: Window"; break;
        case '5': g_state.activeTool = TOOL_CLOSET; g_wallPendingStart = false; g_state.statusMessage = "Tool: Closet (Tab to cycle)"; break;
        case '6': g_state.activeTool = TOOL_FILL;   g_wallPendingStart = false; g_state.statusMessage = "Tool: Fill";   break;
        case '7': g_state.activeTool = TOOL_SELECT; g_wallPendingStart = false; g_state.statusMessage = "Tool: Select"; break;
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
    loadShowcase();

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
