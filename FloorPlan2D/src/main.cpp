#include "types.h"
#include "canvas.h"
#include "ui.h"
#include "algo_draw.h"
#include "algo_transform.h"
#include "algo_fill.h"
#include "algo_clip.h"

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

    int toPixel(double v) {
        return static_cast<int>(std::floor(v + 0.5));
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

// Two-click wall drawing & drag translation tracking
static bool    g_wallPendingStart = false;
static Point2D g_wallStartPt;
static bool    g_draggingSelected = false;
static Point2D g_lastDragPos;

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

// ============================================================================
// Selection & Hit-Testing (TV2 - Day 4)
// ============================================================================
static void clearSelection() {
    for (size_t i = 0; i < g_state.walls.size(); ++i)      g_state.walls[i].selected = false;
    for (size_t i = 0; i < g_state.doors.size(); ++i)      g_state.doors[i].selected = false;
    for (size_t i = 0; i < g_state.windows.size(); ++i)    g_state.windows[i].selected = false;
    for (size_t i = 0; i < g_state.furnitures.size(); ++i) g_state.furnitures[i].selected = false;
    g_state.selectedType = SEL_NONE;
    g_state.selectedId   = -1;
}

static bool selectObjectAt(const Point2D& clickPt) {
    clearSelection();

    // 1. Check Doors first (small overlay objects)
    double bestDist = 16.0;
    int bestIdx = -1;
    for (size_t i = 0; i < g_state.doors.size(); ++i) {
        const Door& d = g_state.doors[i];
        Point2D proj;
        double t = 0.0;
        double distBase = closestPointOnSegment(clickPt, d.hinge, d.endPoint, proj, t);

        double rad = d.endAngle * PI / 180.0;
        Point2D leafEnd(d.hinge.x + d.radius * std::cos(rad),
                        d.hinge.y + d.radius * std::sin(rad));
        double distLeaf = closestPointOnSegment(clickPt, d.hinge, leafEnd, proj, t);
        double dist = std::min(distBase, distLeaf);

        if (dist <= bestDist) {
            bestDist = dist;
            bestIdx = static_cast<int>(i);
        }
    }
    if (bestIdx >= 0) {
        g_state.doors[bestIdx].selected = true;
        g_state.selectedType = SEL_DOOR;
        g_state.selectedId   = g_state.doors[bestIdx].id;
        g_state.statusMessage = "Selected Door (Drag/Arrows: Move, Q/E: Rotate, +/-: Scale, F: Flip)";
        return true;
    }

    // 2. Check Windows
    bestDist = 15.0;
    bestIdx = -1;
    for (size_t i = 0; i < g_state.windows.size(); ++i) {
        Point2D proj;
        double t = 0.0;
        double dist = closestPointOnSegment(clickPt, g_state.windows[i].p1, g_state.windows[i].p2, proj, t);
        if (dist <= bestDist) {
            bestDist = dist;
            bestIdx = static_cast<int>(i);
        }
    }
    if (bestIdx >= 0) {
        g_state.windows[bestIdx].selected = true;
        g_state.selectedType = SEL_WINDOW;
        g_state.selectedId   = g_state.windows[bestIdx].id;
        g_state.statusMessage = "Selected Window (Drag/Arrows: Move, Q/E: Rotate, +/-: Scale, F: Flip)";
        return true;
    }

    // 3. Check Furniture
    for (int i = static_cast<int>(g_state.furnitures.size()) - 1; i >= 0; --i) {
        const Furniture& f = g_state.furnitures[i];
        bool hit = false;
        if (f.type == FURN_ROUND_TABLE) {
            hit = (pointDist(clickPt, f.center) <= f.radius + 8.0);
        } else if (f.type == FURN_ELLIPSE_TABLE || f.type == FURN_SINK) {
            double rx = std::max(8.0, f.width * 0.5 + 6.0);
            double ry = std::max(8.0, f.height * 0.5 + 6.0);
            double dx = (clickPt.x - f.center.x) / rx;
            double dy = (clickPt.y - f.center.y) / ry;
            hit = (dx * dx + dy * dy <= 1.0);
        } else {
            // Rotate click point into closet's local unrotated frame
            Point2D local = rotatePointAround(clickPt, -f.angleDeg, f.center);
            double hw = f.width * 0.5 + 8.0;
            double hh = f.height * 0.5 + 8.0;
            hit = (std::fabs(local.x - f.center.x) <= hw && std::fabs(local.y - f.center.y) <= hh);
        }

        if (hit) {
            g_state.furnitures[i].selected = true;
            g_state.selectedType = SEL_FURNITURE;
            g_state.selectedId   = g_state.furnitures[i].id;
            g_state.statusMessage = "Selected Furniture (Drag/Arrows: Move, Q/E: Rotate, +/-: Scale, F: Flip)";
            return true;
        }
    }

    // 4. Check Walls
    bestDist = 14.0;
    bestIdx = -1;
    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        Point2D proj;
        double t = 0.0;
        double dist = closestPointOnSegment(clickPt, g_state.walls[i].p1, g_state.walls[i].p2, proj, t);
        if (dist <= bestDist) {
            bestDist = dist;
            bestIdx = static_cast<int>(i);
        }
    }
    if (bestIdx >= 0) {
        g_state.walls[bestIdx].selected = true;
        g_state.selectedType = SEL_WALL;
        g_state.selectedId   = g_state.walls[bestIdx].id;
        g_state.statusMessage = "Selected Wall (Drag/Arrows: Move, Q/E: Rotate, +/-: Scale, F: Flip)";
        return true;
    }

    g_state.statusMessage = "No object at click position";
    return false;
}

// ============================================================================
// Interactive 2D Transformations on Selected Object (TV2 - Day 4)
// ============================================================================
static void translateSelected(double tx, double ty) {
    if (g_state.selectedType == SEL_NONE) return;
    Matrix3x3 M = makeTranslation(tx, ty);

    if (g_state.selectedType == SEL_WALL) {
        for (size_t i = 0; i < g_state.walls.size(); ++i) {
            if (g_state.walls[i].id == g_state.selectedId) {
                transformWall(g_state.walls[i], M);
                break;
            }
        }
    } else if (g_state.selectedType == SEL_DOOR) {
        for (size_t i = 0; i < g_state.doors.size(); ++i) {
            if (g_state.doors[i].id == g_state.selectedId) {
                transformDoor(g_state.doors[i], M, false);
                break;
            }
        }
    } else if (g_state.selectedType == SEL_WINDOW) {
        for (size_t i = 0; i < g_state.windows.size(); ++i) {
            if (g_state.windows[i].id == g_state.selectedId) {
                transformWindow(g_state.windows[i], M);
                break;
            }
        }
    } else if (g_state.selectedType == SEL_FURNITURE) {
        for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
            if (g_state.furnitures[i].id == g_state.selectedId) {
                transformFurniture(g_state.furnitures[i], M, 0.0, 1.0, 1.0);
                break;
            }
        }
    }
}

static void rotateSelected(double angleDeg) {
    if (g_state.selectedType == SEL_NONE) return;

    if (g_state.selectedType == SEL_WALL) {
        for (size_t i = 0; i < g_state.walls.size(); ++i) {
            if (g_state.walls[i].id == g_state.selectedId) {
                Point2D c = getWallCenter(g_state.walls[i]);
                transformWall(g_state.walls[i], makeRotationAround(angleDeg, c));
                g_state.statusMessage = "Rotated Wall around center";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_DOOR) {
        for (size_t i = 0; i < g_state.doors.size(); ++i) {
            if (g_state.doors[i].id == g_state.selectedId) {
                Point2D c = g_state.doors[i].hinge;
                transformDoor(g_state.doors[i], makeRotationAround(angleDeg, c), false);
                g_state.statusMessage = "Rotated Door around hinge";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_WINDOW) {
        for (size_t i = 0; i < g_state.windows.size(); ++i) {
            if (g_state.windows[i].id == g_state.selectedId) {
                Point2D c((g_state.windows[i].p1.x + g_state.windows[i].p2.x) * 0.5,
                          (g_state.windows[i].p1.y + g_state.windows[i].p2.y) * 0.5);
                transformWindow(g_state.windows[i], makeRotationAround(angleDeg, c));
                g_state.statusMessage = "Rotated Window around center";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_FURNITURE) {
        for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
            if (g_state.furnitures[i].id == g_state.selectedId) {
                transformFurniture(g_state.furnitures[i], makeIdentity(), angleDeg, 1.0, 1.0);
                g_state.statusMessage = "Rotated Furniture around center";
                break;
            }
        }
    }
}

static void scaleSelected(double factor) {
    if (g_state.selectedType == SEL_NONE || factor <= 0.0) return;

    if (g_state.selectedType == SEL_WALL) {
        for (size_t i = 0; i < g_state.walls.size(); ++i) {
            if (g_state.walls[i].id == g_state.selectedId) {
                double curLen = pointDist(g_state.walls[i].p1, g_state.walls[i].p2);
                if ((factor < 1.0 && curLen < 20.0) || (factor > 1.0 && curLen > 1000.0)) return;
                Point2D c = getWallCenter(g_state.walls[i]);
                transformWall(g_state.walls[i], makeScaleAround(factor, factor, c));
                g_state.statusMessage = (factor > 1.0) ? "Scaled Wall UP" : "Scaled Wall DOWN";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_DOOR) {
        for (size_t i = 0; i < g_state.doors.size(); ++i) {
            if (g_state.doors[i].id == g_state.selectedId) {
                double r = g_state.doors[i].radius;
                if ((factor < 1.0 && r < 20.0) || (factor > 1.0 && r > 160.0)) return;
                Point2D c = g_state.doors[i].hinge;
                transformDoor(g_state.doors[i], makeScaleAround(factor, factor, c), false);
                g_state.statusMessage = (factor > 1.0) ? "Scaled Door UP" : "Scaled Door DOWN";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_WINDOW) {
        for (size_t i = 0; i < g_state.windows.size(); ++i) {
            if (g_state.windows[i].id == g_state.selectedId) {
                double len = pointDist(g_state.windows[i].p1, g_state.windows[i].p2);
                if ((factor < 1.0 && len < 20.0) || (factor > 1.0 && len > 400.0)) return;
                Point2D c((g_state.windows[i].p1.x + g_state.windows[i].p2.x) * 0.5,
                          (g_state.windows[i].p1.y + g_state.windows[i].p2.y) * 0.5);
                transformWindow(g_state.windows[i], makeScaleAround(factor, factor, c));
                g_state.statusMessage = (factor > 1.0) ? "Scaled Window UP" : "Scaled Window DOWN";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_FURNITURE) {
        for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
            if (g_state.furnitures[i].id == g_state.selectedId) {
                Furniture& f = g_state.furnitures[i];
                if (factor < 1.0 && (f.width < 20.0 || f.height < 16.0 || f.radius < 12.0)) return;
                if (factor > 1.0 && (f.width > 300.0 || f.height > 250.0 || f.radius > 140.0)) return;
                transformFurniture(f, makeIdentity(), 0.0, factor, factor);
                g_state.statusMessage = (factor > 1.0) ? "Scaled Furniture UP" : "Scaled Furniture DOWN";
                break;
            }
        }
    }
}

static void reflectSelected() {
    if (g_state.selectedType == SEL_NONE) return;

    if (g_state.selectedType == SEL_DOOR) {
        for (size_t i = 0; i < g_state.doors.size(); ++i) {
            if (g_state.doors[i].id == g_state.selectedId) {
                transformDoor(g_state.doors[i], makeIdentity(), true);
                g_state.statusMessage = "Flipped Door swing direction (2D Reflection)";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_WALL) {
        for (size_t i = 0; i < g_state.walls.size(); ++i) {
            if (g_state.walls[i].id == g_state.selectedId) {
                Point2D c = getWallCenter(g_state.walls[i]);
                Matrix3x3 M = makeReflectionLine(c, Point2D(c.x, c.y + 100.0));
                transformWall(g_state.walls[i], M);
                g_state.statusMessage = "Reflected Wall across vertical axis";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_WINDOW) {
        for (size_t i = 0; i < g_state.windows.size(); ++i) {
            if (g_state.windows[i].id == g_state.selectedId) {
                Point2D c((g_state.windows[i].p1.x + g_state.windows[i].p2.x) * 0.5,
                          (g_state.windows[i].p1.y + g_state.windows[i].p2.y) * 0.5);
                Matrix3x3 M = makeReflectionLine(c, Point2D(c.x, c.y + 100.0));
                transformWindow(g_state.windows[i], M);
                g_state.statusMessage = "Reflected Window across vertical axis";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_FURNITURE) {
        for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
            if (g_state.furnitures[i].id == g_state.selectedId) {
                g_state.furnitures[i].angleDeg = -g_state.furnitures[i].angleDeg;
                g_state.statusMessage = "Reflected Furniture orientation";
                break;
            }
        }
    }
}

// ============================================================================
// Day 3 Helper: Snap Door / Window to Nearest Wall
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
        if (wallLen < 12.0) return;

        double ux = (w.p2.x - w.p1.x) / wallLen;
        double uy = (w.p2.y - w.p1.y) / wallLen;
        double len = std::min(defaultLen, wallLen * 0.7);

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
        if (wallLen < 12.0) return;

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
        g_state.statusMessage = "Placed Closet (Tab to switch furniture type)";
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
    clearSelection();
    g_state.nextEntityId   = 1;
    g_state.nextRoomNumber = 1;

    // Set a clear default Clipping Window that slices across the sample floorplan
    g_state.clipWindow.xmin = 300;
    g_state.clipWindow.ymin = 224;
    g_state.clipWindow.xmax = 680;
    g_state.clipWindow.ymax = 524;

    // Outer walls (2 rooms)
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(200, 184), Point2D(760, 184), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(760, 184), Point2D(760, 564), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(760, 564), Point2D(200, 564), 6));
    g_state.walls.push_back(Wall(g_state.nextEntityId++, Point2D(200, 564), Point2D(200, 184), 6));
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

    // Furniture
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

    // Initial pastel fill seeds
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 240, 240, Colors::ROOM_CREAM));
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 520, 240, Colors::ROOM_BLUE));

    g_state.statusMessage = "Day 4 Ready: Select (7) to Move/Rotate(Q/E)/Scale(+/-)/Flip(F), or Clip(C)";
}

// ============================================================================
// Cohen-Sutherland Clipped Segment Drawing Helper (TV1 - Day 4)
// ============================================================================
static void drawSegmentClipped(const Point2D& p1, const Point2D& p2,
                               int thickness, const Color& color) {
    if (!g_state.clipWindow.enabled) {
        drawThickLineBresenham(g_canvas,
                               toPixel(p1.x), toPixel(p1.y),
                               toPixel(p2.x), toPixel(p2.y),
                               thickness, color);
        return;
    }

    // Draw faint dashed ghost line for the unclipped segment so clipped parts are visually verifiable
    drawDashedLineBresenham(g_canvas,
                            toPixel(p1.x), toPixel(p1.y),
                            toPixel(p2.x), toPixel(p2.y),
                            Colors::GRID_MAJOR, 4, 6);

    Point2D cp1, cp2;
    if (clipCohenSutherland(p1, p2, g_state.clipWindow, cp1, cp2)) {
        drawThickLineBresenham(g_canvas,
                               toPixel(cp1.x), toPixel(cp1.y),
                               toPixel(cp2.x), toPixel(cp2.y),
                               thickness, color);
    }
}

// ============================================================================
// Entity Rendering Pipeline
// ============================================================================
static void drawStructuralBoundariesForFill() {
    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        const Wall& w = g_state.walls[i];
        drawThickLineBresenham(g_canvas,
                               toPixel(w.p1.x), toPixel(w.p1.y),
                               toPixel(w.p2.x), toPixel(w.p2.y),
                               w.thickness, w.color);
    }
    for (size_t i = 0; i < g_state.windows.size(); ++i) {
        const WindowOpening& win = g_state.windows[i];
        drawThickLineBresenham(g_canvas,
                               toPixel(win.p1.x), toPixel(win.p1.y),
                               toPixel(win.p2.x), toPixel(win.p2.y),
                               win.thickness, win.color);
    }
    for (size_t i = 0; i < g_state.doors.size(); ++i) {
        const Door& d = g_state.doors[i];
        drawThickLineBresenham(g_canvas,
                               toPixel(d.hinge.x), toPixel(d.hinge.y),
                               toPixel(d.endPoint.x), toPixel(d.endPoint.y),
                               4, d.color);
    }
}

static void drawFinalEntities() {
    // 1. Walls (with Cohen-Sutherland filter when Clip is ON)
    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        const Wall& w = g_state.walls[i];
        Color col = w.selected ? Colors::SELECT_HL : w.color;
        drawSegmentClipped(w.p1, w.p2, w.thickness, col);
        if (w.selected) {
            Point2D c = getWallCenter(w);
            g_canvas.drawCrosshair(toPixel(c.x), toPixel(c.y), 5, Colors::CLIP_BORDER);
        }
    }

    // 2. Windows
    for (size_t i = 0; i < g_state.windows.size(); ++i) {
        const WindowOpening& win = g_state.windows[i];
        Color col = win.selected ? Colors::SELECT_HL : win.color;
        drawSegmentClipped(win.p1, win.p2, win.thickness, col);
    }

    // 3. Doors (threshold + open leaf + Midpoint 1/4 swing arc)
    for (size_t i = 0; i < g_state.doors.size(); ++i) {
        const Door& d = g_state.doors[i];
        Color col = d.selected ? Colors::SELECT_HL : d.color;

        drawSegmentClipped(d.hinge, d.endPoint, 4, col);

        double rad = d.endAngle * PI / 180.0;
        Point2D leafEnd(d.hinge.x + d.radius * std::cos(rad),
                        d.hinge.y + d.radius * std::sin(rad));
        drawSegmentClipped(d.hinge, leafEnd, 3, col);

        if (!g_state.clipWindow.enabled || isPointInClipWindow(d.hinge.x, d.hinge.y, g_state.clipWindow)) {
            drawArcMidpoint(g_canvas, toPixel(d.hinge.x), toPixel(d.hinge.y),
                            toPixel(d.radius), d.startAngle, d.endAngle, col, false);
        }
    }

    // 4. Furniture (supports rotation via 3x3 matrix + Cohen-Sutherland clipping)
    for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
        const Furniture& f = g_state.furnitures[i];
        Color col = f.selected ? Colors::SELECT_HL : f.color;
        int cx = toPixel(f.center.x);
        int cy = toPixel(f.center.y);

        if (f.type == FURN_ROUND_TABLE) {
            if (!g_state.clipWindow.enabled || isPointInClipWindow(f.center.x, f.center.y, g_state.clipWindow)) {
                int r = toPixel(f.radius);
                drawCircleMidpoint(g_canvas, cx, cy, r, col);
                if (r > 6) {
                    drawCircleMidpoint(g_canvas, cx, cy, r - 4, col);
                }
            }
        } else if (f.type == FURN_ELLIPSE_TABLE || f.type == FURN_SINK) {
            if (!g_state.clipWindow.enabled || isPointInClipWindow(f.center.x, f.center.y, g_state.clipWindow)) {
                int rx = toPixel(f.width * 0.5);
                int ry = toPixel(f.height * 0.5);
                drawEllipseMidpoint(g_canvas, cx, cy, rx, ry, col);
                if (rx > 6 && ry > 6) {
                    drawEllipseMidpoint(g_canvas, cx, cy, rx - 5, ry - 5, col);
                }
            }
        } else {
            double hw = f.width * 0.5;
            double hh = f.height * 0.5;
            Matrix3x3 rot = makeRotationAround(f.angleDeg, f.center);
            Point2D c0 = applyMatrix(rot, Point2D(f.center.x - hw, f.center.y - hh));
            Point2D c1 = applyMatrix(rot, Point2D(f.center.x + hw, f.center.y - hh));
            Point2D c2 = applyMatrix(rot, Point2D(f.center.x + hw, f.center.y + hh));
            Point2D c3 = applyMatrix(rot, Point2D(f.center.x - hw, f.center.y + hh));

            drawSegmentClipped(c0, c1, 2, col);
            drawSegmentClipped(c1, c2, 2, col);
            drawSegmentClipped(c2, c3, 2, col);
            drawSegmentClipped(c3, c0, 2, col);
            drawSegmentClipped(c0, c2, 1, col);
            drawSegmentClipped(c1, c3, 1, col);
        }

        if (f.selected) {
            g_canvas.drawCrosshair(cx, cy, 5, Colors::CLIP_BORDER);
        }
    }
}

static void drawLivePreviews() {
    if (!g_state.cursorInCanvas) return;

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

    // Layer 1: Clear PixelBuffer
    g_canvas.clearCanvas(Colors::CANVAS_BG);

    // Layer 2 & 3: When clipping is OFF, run Flood Fill cleanly inside closed boundaries
    if (!g_state.clipWindow.enabled) {
        drawStructuralBoundariesForFill();
        for (size_t i = 0; i < g_state.roomSeeds.size(); ++i) {
            const RoomSeed& seed = g_state.roomSeeds[i];
            floodFillQueue(g_canvas, seed.x, seed.y, seed.fillColor);
        }
    }

    // Layer 4: Grid on unfilled background
    if (g_state.showGrid) {
        g_canvas.drawGrid(g_state.gridSize, Colors::GRID_MINOR, Colors::GRID_MAJOR, true, Colors::CANVAS_BG);
    }

    // Layer 5: Render crisp walls, windows, doors & furniture (with Cohen-Sutherland if Clip ON)
    drawFinalEntities();

    // Layer 6: Previews & snap crosshair
    drawLivePreviews();
    if (g_state.cursorInCanvas) {
        g_canvas.drawCrosshair(toPixel(g_state.cursorSnappedPos.x),
                               toPixel(g_state.cursorSnappedPos.y),
                               6, Colors::SELECT_HL);
    }

    // Flush PixelBuffer
    g_canvas.render();

    // Layer 7: Room Labels
    for (size_t i = 0; i < g_state.roomLabels.size(); ++i) {
        const RoomLabel& lbl = g_state.roomLabels[i];
        if (!g_state.clipWindow.enabled || isPointInClipWindow(lbl.pos.x, lbl.pos.y, g_state.clipWindow)) {
            drawText(static_cast<float>(lbl.pos.x - 24.0),
                     static_cast<float>(lbl.pos.y - 4.0),
                     lbl.text, Colors::BLACK, GLUT_BITMAP_HELVETICA_12);
        }
    }

    // Clipping Window border overlay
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

    // Layer 8: UI Toolbar & Palette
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
    g_canvas.clearCanvas(Colors::CANVAS_BG);
    drawStructuralBoundariesForFill();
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
        } else if (g_state.activeTool == TOOL_SELECT) {
            clearSelection();
            g_state.statusMessage = "Selection cleared";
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
                g_draggingSelected = false;
                if (g_state.activeTool != TOOL_SELECT) {
                    clearSelection();
                }
                glutPostRedisplay();
                return;
            }

            if (!g_state.cursorInCanvas) return;

            switch (g_state.activeTool) {
                case TOOL_SELECT:
                    if (selectObjectAt(canvasPt)) {
                        g_draggingSelected = true;
                        g_lastDragPos = g_state.cursorSnappedPos;
                    }
                    break;

                case TOOL_WALL:
                    if (g_wallPendingStart) {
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
            if (g_draggingSelected) {
                g_draggingSelected = false;
            }
            if (g_state.isDragging && g_state.cursorInCanvas) {
                Point2D endPt = g_state.cursorSnappedPos;
                if (g_state.activeTool == TOOL_WALL) {
                    if (pointDist(g_state.dragStartPos, endPt) >= 6.0) {
                        g_state.walls.push_back(Wall(g_state.nextEntityId++,
                                                     g_state.dragStartPos, endPt, 6));
                        g_state.statusMessage = "Added Wall (Bresenham)";
                    } else {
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

    if (g_draggingSelected && g_state.cursorInCanvas) {
        double dx = g_state.cursorSnappedPos.x - g_lastDragPos.x;
        double dy = g_state.cursorSnappedPos.y - g_lastDragPos.y;
        if (std::fabs(dx) > 1e-6 || std::fabs(dy) > 1e-6) {
            translateSelected(dx, dy);
            g_lastDragPos = g_state.cursorSnappedPos;
        }
    }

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
            if (g_wallPendingStart || g_state.isDragging || g_state.selectedType != SEL_NONE) {
                g_wallPendingStart = false;
                g_state.isDragging = false;
                g_draggingSelected = false;
                clearSelection();
                g_state.statusMessage = "Cancelled / Cleared selection";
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

        // 2D Transformations on selected object
        case 'q':
        case 'Q':
        case '[':
            rotateSelected(15.0);
            break;
        case 'e':
        case 'E':
        case ']':
            rotateSelected(-15.0);
            break;
        case '+':
        case '=':
            scaleSelected(1.1);
            break;
        case '-':
        case '_':
            scaleSelected(1.0 / 1.1);
            break;
        case 'f':
        case 'F':
            reflectSelected();
            break;

        // Toggles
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
            g_state.statusMessage = g_state.clipWindow.enabled ? "Clipping Window ON (Cohen-Sutherland)" : "Clipping Window OFF";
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

        // Tool shortcuts
        case '1': g_state.activeTool = TOOL_ROOM;   g_wallPendingStart = false; clearSelection(); g_state.statusMessage = "Tool: Room";   break;
        case '2': g_state.activeTool = TOOL_WALL;   g_wallPendingStart = false; clearSelection(); g_state.statusMessage = "Tool: Wall";   break;
        case '3': g_state.activeTool = TOOL_DOOR;   g_wallPendingStart = false; clearSelection(); g_state.statusMessage = "Tool: Door";   break;
        case '4': g_state.activeTool = TOOL_WINDOW; g_wallPendingStart = false; clearSelection(); g_state.statusMessage = "Tool: Window"; break;
        case '5': g_state.activeTool = TOOL_CLOSET; g_wallPendingStart = false; clearSelection(); g_state.statusMessage = "Tool: Closet (Tab to cycle)"; break;
        case '6': g_state.activeTool = TOOL_FILL;   g_wallPendingStart = false; clearSelection(); g_state.statusMessage = "Tool: Fill";   break;
        case '7': g_state.activeTool = TOOL_SELECT; g_wallPendingStart = false; g_state.statusMessage = "Tool: Select (Click object to transform)"; break;
        default:
            break;
    }

    glutPostRedisplay();
}

static void specialKeys(int key, int x, int y) {
    (void)x;
    (void)y;

    double step = g_state.snapEnabled ? static_cast<double>(g_state.gridSize) : 10.0;
    if (g_state.selectedType == SEL_NONE) {
        g_state.statusMessage = "Select an object first (Tool 7 / Select wall) to translate";
        glutPostRedisplay();
        return;
    }

    switch (key) {
        case GLUT_KEY_UP:    translateSelected(0.0,  step); g_state.statusMessage = "Translated UP";    break;
        case GLUT_KEY_DOWN:  translateSelected(0.0, -step); g_state.statusMessage = "Translated DOWN";  break;
        case GLUT_KEY_LEFT:  translateSelected(-step, 0.0); g_state.statusMessage = "Translated LEFT";  break;
        case GLUT_KEY_RIGHT: translateSelected( step, 0.0); g_state.statusMessage = "Translated RIGHT"; break;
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
