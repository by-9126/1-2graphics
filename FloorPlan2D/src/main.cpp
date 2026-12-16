#include "types.h"
#include "canvas.h"
#include "ui.h"
#include "algo_draw.h"
#include "algo_transform.h"
#include "algo_fill.h"
#include "algo_clip.h"
#include "io_manager.h"
#include "test_runner.h"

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
    const double PIXELS_PER_METER = 20.0; // 20px = 1.0m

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

static AppState       g_state;
static Canvas         g_canvas(WINDOW_WIDTH, WINDOW_HEIGHT);
static UIManager      g_ui;
static HistoryManager g_history(60);

// Interactive drawing / dragging states
static bool    g_wallPendingStart  = false;
static Point2D g_wallStartPt;
static bool    g_draggingSelected  = false;
static Point2D g_lastDragPos;
static bool    g_showClippedGhost  = true;

// Clipping window corner handle drag: -1=none, 0=BL, 1=BR, 2=TR, 3=TL
static int     g_clipHandleDrag    = -1;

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
// Selection, Hit-Testing & Delete (TV2 - Day 4 & Day 5)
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

    // 1. Doors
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
        g_state.statusMessage = "Selected Door (Move/Q-E/+-/F/Del)";
        return true;
    }

    // 2. Windows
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
        g_state.statusMessage = "Selected Window (Move/Q-E/+-/F/Del)";
        return true;
    }

    // 3. Furniture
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
            Point2D local = rotatePointAround(clickPt, -f.angleDeg, f.center);
            double hw = f.width * 0.5 + 8.0;
            double hh = f.height * 0.5 + 8.0;
            hit = (std::fabs(local.x - f.center.x) <= hw && std::fabs(local.y - f.center.y) <= hh);
        }

        if (hit) {
            g_state.furnitures[i].selected = true;
            g_state.selectedType = SEL_FURNITURE;
            g_state.selectedId   = g_state.furnitures[i].id;
            g_state.statusMessage = "Selected Furniture (Move/Q-E/+-/F/Del)";
            return true;
        }
    }

    // 4. Walls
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
        g_state.statusMessage = "Selected Wall (Move/Q-E/+-/F/Del)";
        return true;
    }

    g_state.statusMessage = "No object at click position";
    return false;
}

static void deleteSelected() {
    if (g_state.selectedType == SEL_NONE) {
        g_state.statusMessage = "Select an object first to delete";
        return;
    }

    g_history.pushSnapshot(g_state);

    if (g_state.selectedType == SEL_WALL) {
        for (size_t i = 0; i < g_state.walls.size(); ++i) {
            if (g_state.walls[i].id == g_state.selectedId) {
                g_state.walls.erase(g_state.walls.begin() + i);
                g_state.statusMessage = "Deleted Wall";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_DOOR) {
        for (size_t i = 0; i < g_state.doors.size(); ++i) {
            if (g_state.doors[i].id == g_state.selectedId) {
                g_state.doors.erase(g_state.doors.begin() + i);
                g_state.statusMessage = "Deleted Door";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_WINDOW) {
        for (size_t i = 0; i < g_state.windows.size(); ++i) {
            if (g_state.windows[i].id == g_state.selectedId) {
                g_state.windows.erase(g_state.windows.begin() + i);
                g_state.statusMessage = "Deleted Window";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_FURNITURE) {
        for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
            if (g_state.furnitures[i].id == g_state.selectedId) {
                g_state.furnitures.erase(g_state.furnitures.begin() + i);
                g_state.statusMessage = "Deleted Furniture";
                break;
            }
        }
    }

    clearSelection();
}

static const char* DEFAULT_SAVE_FILE = "floorplan_save.txt";

// ============================================================================
// Interactive 2D Transformations on Selected Object (TV2)
// ============================================================================
static void applyMatrixToAttachedOpenings(int wallId, const Matrix3x3& M, bool flipDoor = false) {
    if (wallId <= 0) return;
    for (size_t i = 0; i < g_state.doors.size(); ++i) {
        if (g_state.doors[i].wallId == wallId) {
            transformDoor(g_state.doors[i], M, flipDoor);
        }
    }
    for (size_t i = 0; i < g_state.windows.size(); ++i) {
        if (g_state.windows[i].wallId == wallId) {
            transformWindow(g_state.windows[i], M);
        }
    }
}

static bool isWithinCanvasBounds(const Point2D& p) {
    Rect r = g_canvas.getCanvasRegion();
    return p.x >= r.x + 4 && p.x <= r.x + r.w - 4 &&
           p.y >= r.y + 26 && p.y <= r.y + r.h - 4;
}

static void translateSelected(double tx, double ty, bool recordHistory) {
    if (g_state.selectedType == SEL_NONE) return;
    Matrix3x3 M = makeTranslation(tx, ty);

    if (g_state.selectedType == SEL_WALL) {
        for (size_t i = 0; i < g_state.walls.size(); ++i) {
            if (g_state.walls[i].id == g_state.selectedId) {
                Point2D np1 = applyMatrix(M, g_state.walls[i].p1);
                Point2D np2 = applyMatrix(M, g_state.walls[i].p2);
                if (!isWithinCanvasBounds(np1) && !isWithinCanvasBounds(np2)) return;
                if (recordHistory) g_history.pushSnapshot(g_state);
                transformWall(g_state.walls[i], M);
                applyMatrixToAttachedOpenings(g_state.walls[i].id, M, false);
                break;
            }
        }
    } else if (g_state.selectedType == SEL_DOOR) {
        for (size_t i = 0; i < g_state.doors.size(); ++i) {
            if (g_state.doors[i].id == g_state.selectedId) {
                Point2D nh = applyMatrix(M, g_state.doors[i].hinge);
                if (!isWithinCanvasBounds(nh)) return;
                if (recordHistory) g_history.pushSnapshot(g_state);
                transformDoor(g_state.doors[i], M, false);
                break;
            }
        }
    } else if (g_state.selectedType == SEL_WINDOW) {
        for (size_t i = 0; i < g_state.windows.size(); ++i) {
            if (g_state.windows[i].id == g_state.selectedId) {
                Point2D np1 = applyMatrix(M, g_state.windows[i].p1);
                Point2D np2 = applyMatrix(M, g_state.windows[i].p2);
                if (!isWithinCanvasBounds(np1) && !isWithinCanvasBounds(np2)) return;
                if (recordHistory) g_history.pushSnapshot(g_state);
                transformWindow(g_state.windows[i], M);
                break;
            }
        }
    } else if (g_state.selectedType == SEL_FURNITURE) {
        for (size_t i = 0; i < g_state.furnitures.size(); ++i) {
            if (g_state.furnitures[i].id == g_state.selectedId) {
                Point2D nc = applyMatrix(M, g_state.furnitures[i].center);
                if (!isWithinCanvasBounds(nc)) return;
                if (recordHistory) g_history.pushSnapshot(g_state);
                transformFurniture(g_state.furnitures[i], M, 0.0, 1.0, 1.0);
                break;
            }
        }
    }
}

static void rotateSelected(double angleDeg) {
    if (g_state.selectedType == SEL_NONE) return;
    g_history.pushSnapshot(g_state);

    if (g_state.selectedType == SEL_WALL) {
        for (size_t i = 0; i < g_state.walls.size(); ++i) {
            if (g_state.walls[i].id == g_state.selectedId) {
                Point2D c = getWallCenter(g_state.walls[i]);
                Matrix3x3 M = makeRotationAround(angleDeg, c);
                transformWall(g_state.walls[i], M);
                applyMatrixToAttachedOpenings(g_state.walls[i].id, M, false);
                g_state.statusMessage = "Rotated Wall (+ attached openings) around center";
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
                g_history.pushSnapshot(g_state);
                Point2D c = getWallCenter(g_state.walls[i]);
                Matrix3x3 M = makeScaleAround(factor, factor, c);
                transformWall(g_state.walls[i], M);
                applyMatrixToAttachedOpenings(g_state.walls[i].id, M, false);
                g_state.statusMessage = (factor > 1.0) ? "Scaled Wall UP" : "Scaled Wall DOWN";
                break;
            }
        }
    } else if (g_state.selectedType == SEL_DOOR) {
        for (size_t i = 0; i < g_state.doors.size(); ++i) {
            if (g_state.doors[i].id == g_state.selectedId) {
                double r = g_state.doors[i].radius;
                if ((factor < 1.0 && r < 20.0) || (factor > 1.0 && r > 160.0)) return;
                g_history.pushSnapshot(g_state);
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
                g_history.pushSnapshot(g_state);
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
                g_history.pushSnapshot(g_state);
                transformFurniture(f, makeIdentity(), 0.0, factor, factor);
                g_state.statusMessage = (factor > 1.0) ? "Scaled Furniture UP" : "Scaled Furniture DOWN";
                break;
            }
        }
    }
}

static void reflectSelected() {
    if (g_state.selectedType == SEL_NONE) return;
    g_history.pushSnapshot(g_state);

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
                applyMatrixToAttachedOpenings(g_state.walls[i].id, M, true);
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
// Interactive Clipping Window Corner Hit-Testing (TV1 - Day 5)
// ============================================================================
static int hitTestClipHandle(const Point2D& pt) {
    if (!g_state.clipWindow.enabled) return -1;
    const Point2D corners[4] = {
        Point2D(g_state.clipWindow.xmin, g_state.clipWindow.ymin), // 0: BL
        Point2D(g_state.clipWindow.xmax, g_state.clipWindow.ymin), // 1: BR
        Point2D(g_state.clipWindow.xmax, g_state.clipWindow.ymax), // 2: TR
        Point2D(g_state.clipWindow.xmin, g_state.clipWindow.ymax)  // 3: TL
    };
    for (int i = 0; i < 4; ++i) {
        if (pointDist(pt, corners[i]) <= 14.0) {
            return i;
        }
    }
    return -1;
}

static void updateClipHandle(int handleIdx, const Point2D& pt) {
    Rect reg = g_canvas.getCanvasRegion();
    int px = std::max(reg.x + 10, std::min(reg.x + reg.w - 10, toPixel(pt.x)));
    int py = std::max(reg.y + 10, std::min(reg.y + reg.h - 10, toPixel(pt.y)));
    const int minSize = 40;

    if (handleIdx == 0) { // BL
        g_state.clipWindow.xmin = std::min(px, g_state.clipWindow.xmax - minSize);
        g_state.clipWindow.ymin = std::min(py, g_state.clipWindow.ymax - minSize);
    } else if (handleIdx == 1) { // BR
        g_state.clipWindow.xmax = std::max(px, g_state.clipWindow.xmin + minSize);
        g_state.clipWindow.ymin = std::min(py, g_state.clipWindow.ymax - minSize);
    } else if (handleIdx == 2) { // TR
        g_state.clipWindow.xmax = std::max(px, g_state.clipWindow.xmin + minSize);
        g_state.clipWindow.ymax = std::max(py, g_state.clipWindow.ymin + minSize);
    } else if (handleIdx == 3) { // TL
        g_state.clipWindow.xmin = std::min(px, g_state.clipWindow.xmax - minSize);
        g_state.clipWindow.ymax = std::max(py, g_state.clipWindow.ymin + minSize);
    }
}

// ============================================================================
// Snap Door / Window to Nearest Wall & Furniture Placement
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
    g_history.pushSnapshot(g_state);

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
    g_history.pushSnapshot(g_state);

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
    g_history.pushSnapshot(g_state);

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
// Sample Floorplan: Future_Apartment (TV3 - Day 5, Press M to load)
// ============================================================================
static void loadSampleApartment(bool recordHistory = false) {
    if (recordHistory) {
        g_history.pushSnapshot(g_state);
    }

    g_state.walls.clear();
    g_state.doors.clear();
    g_state.windows.clear();
    g_state.furnitures.clear();
    g_state.roomSeeds.clear();
    g_state.roomLabels.clear();
    clearSelection();
    g_state.nextEntityId   = 1;
    g_state.nextRoomNumber = 1;

    // Default Clipping Window slicing across apartment for instant Cohen-Sutherland demo
    g_state.clipWindow.xmin = 340;
    g_state.clipWindow.ymin = 224;
    g_state.clipWindow.xmax = 820;
    g_state.clipWindow.ymax = 584;

    // Outer perimeter walls (720 x 480 px -> 36.0m x 24.0m at 20px/m)
    int wBottom = g_state.nextEntityId++;
    int wRight  = g_state.nextEntityId++;
    int wTop    = g_state.nextEntityId++;
    int wLeft   = g_state.nextEntityId++;
    g_state.walls.push_back(Wall(wBottom, Point2D(220, 164), Point2D(940, 164), 6)); // Bottom
    g_state.walls.push_back(Wall(wRight,  Point2D(940, 164), Point2D(940, 644), 6)); // Right
    g_state.walls.push_back(Wall(wTop,    Point2D(940, 644), Point2D(220, 644), 6)); // Top
    g_state.walls.push_back(Wall(wLeft,   Point2D(220, 644), Point2D(220, 164), 6)); // Left

    // Interior partitions forming 5 closed rooms
    int wMidHoriz = g_state.nextEntityId++;
    int wBedWC    = g_state.nextEntityId++;
    int wWCKitch  = g_state.nextEntityId++;
    int wLivStudy = g_state.nextEntityId++;
    g_state.walls.push_back(Wall(wMidHoriz, Point2D(220, 404), Point2D(940, 404), 5)); // Mid horizontal
    g_state.walls.push_back(Wall(wBedWC,    Point2D(500, 404), Point2D(500, 644), 5)); // Bedroom1 | WC
    g_state.walls.push_back(Wall(wWCKitch,  Point2D(660, 404), Point2D(660, 644), 5)); // WC | Kitchen
    g_state.walls.push_back(Wall(wLivStudy, Point2D(620, 164), Point2D(620, 404), 5)); // Living | Study

    // Room Labels
    g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++, "Living Room", Point2D(420, 210)));
    g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++, "Bedroom 1",   Point2D(360, 470)));
    g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++, "WC",          Point2D(580, 470)));
    g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++, "Kitchen",     Point2D(800, 450)));
    g_state.roomLabels.push_back(RoomLabel(g_state.nextEntityId++, "Study",       Point2D(760, 210)));
    g_state.nextRoomNumber = 6;

    // Doors (Orange + Midpoint 1/4 swing arc, linked to host wallId)
    auto addDoor = [&](int hostWallId, Point2D hinge, Point2D endPt, int swingDir) {
        Door d;
        d.id       = g_state.nextEntityId++;
        d.wallId   = hostWallId;
        d.hinge    = hinge;
        d.endPoint = endPt;
        d.radius   = pointDist(hinge, endPt);
        d.swingDir = swingDir;
        double base = std::atan2(endPt.y - hinge.y, endPt.x - hinge.x) * 180.0 / PI;
        d.startAngle = base;
        d.endAngle   = base + (swingDir >= 0 ? 90.0 : -90.0);
        d.color      = Colors::DOOR_ORANGE;
        g_state.doors.push_back(d);
    };

    addDoor(wBottom,   Point2D(280, 164), Point2D(340, 164),  1); // Main entrance
    addDoor(wMidHoriz, Point2D(400, 404), Point2D(456, 404),  1); // Bedroom 1
    addDoor(wMidHoriz, Point2D(540, 404), Point2D(592, 404),  1); // WC
    addDoor(wMidHoriz, Point2D(700, 404), Point2D(756, 404),  1); // Kitchen
    addDoor(wLivStudy, Point2D(620, 254), Point2D(620, 310), -1); // Study (opens right into Study)

    // Windows (Blue, linked to host wallId)
    auto addWin = [&](int hostWallId, Point2D p1, Point2D p2) {
        WindowOpening w;
        w.id        = g_state.nextEntityId++;
        w.wallId    = hostWallId;
        w.p1        = p1;
        w.p2        = p2;
        w.thickness = 6;
        w.color     = Colors::WINDOW_BLUE;
        g_state.windows.push_back(w);
    };

    addWin(wBottom, Point2D(420, 164), Point2D(560, 164)); // Living front
    addWin(wTop,    Point2D(280, 644), Point2D(420, 644)); // Bedroom 1 top
    addWin(wTop,    Point2D(740, 644), Point2D(880, 644)); // Kitchen top
    addWin(wRight,  Point2D(940, 224), Point2D(940, 344)); // Study right

    // Furniture (Closet + Round Table + Oval Dining Table + Oval Sink)
    Furniture sofa;
    sofa.id = g_state.nextEntityId++;
    sofa.type = FURN_CLOSET;
    sofa.center = Point2D(280, 304);
    sofa.width = 48.0;
    sofa.height = 110.0;
    g_state.furnitures.push_back(sofa);

    Furniture coffeeTable;
    coffeeTable.id = g_state.nextEntityId++;
    coffeeTable.type = FURN_ROUND_TABLE;
    coffeeTable.center = Point2D(420, 304);
    coffeeTable.radius = 36.0;
    g_state.furnitures.push_back(coffeeTable);

    Furniture wardrobe;
    wardrobe.id = g_state.nextEntityId++;
    wardrobe.type = FURN_CLOSET;
    wardrobe.center = Point2D(340, 584);
    wardrobe.width = 130.0;
    wardrobe.height = 40.0;
    g_state.furnitures.push_back(wardrobe);

    Furniture sink;
    sink.id = g_state.nextEntityId++;
    sink.type = FURN_SINK;
    sink.center = Point2D(580, 564);
    sink.width = 66.0;
    sink.height = 42.0;
    g_state.furnitures.push_back(sink);

    Furniture diningTable;
    diningTable.id = g_state.nextEntityId++;
    diningTable.type = FURN_ELLIPSE_TABLE;
    diningTable.center = Point2D(800, 534);
    diningTable.width = 116.0;
    diningTable.height = 64.0;
    g_state.furnitures.push_back(diningTable);

    Furniture studyDesk;
    studyDesk.id = g_state.nextEntityId++;
    studyDesk.type = FURN_CLOSET;
    studyDesk.center = Point2D(840, 294);
    studyDesk.width = 50.0;
    studyDesk.height = 104.0;
    g_state.furnitures.push_back(studyDesk);

    // Pastel Flood Fill seeds for all 5 rooms
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 260, 200, Colors::ROOM_BLUE));
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 260, 440, Colors::ROOM_CREAM));
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 530, 440, Colors::ROOM_PINK));
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 700, 440, Colors::ROOM_GREEN));
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, 660, 200, Colors::ROOM_PURPLE));

    g_state.statusMessage = "Future_Apartment loaded! (M: Sample, D: Dimension, C/K: Clip, Z/Y: Undo/Redo)";
}

// ============================================================================
// Cohen-Sutherland Clipped Segment Drawing Helper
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

    if (g_showClippedGhost) {
        drawDashedLineBresenham(g_canvas,
                                toPixel(p1.x), toPixel(p1.y),
                                toPixel(p2.x), toPixel(p2.y),
                                Colors::GRID_MAJOR, 4, 6);
    }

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
        // Use thickness 6 to seal wall-door junctions completely for Flood Fill
        drawThickLineBresenham(g_canvas,
                               toPixel(d.hinge.x), toPixel(d.hinge.y),
                               toPixel(d.endPoint.x), toPixel(d.endPoint.y),
                               6, d.color);
    }
}

static void drawFinalEntities() {
    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        const Wall& w = g_state.walls[i];
        Color col = w.selected ? Colors::SELECT_HL : w.color;
        drawSegmentClipped(w.p1, w.p2, w.thickness, col);
        if (w.selected) {
            Point2D c = getWallCenter(w);
            g_canvas.drawCrosshair(toPixel(c.x), toPixel(c.y), 5, Colors::CLIP_BORDER);
        }
    }

    for (size_t i = 0; i < g_state.windows.size(); ++i) {
        const WindowOpening& win = g_state.windows[i];
        Color col = win.selected ? Colors::SELECT_HL : win.color;
        drawSegmentClipped(win.p1, win.p2, win.thickness, col);
    }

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
    } else if ((g_state.activeTool == TOOL_ROOM || g_state.activeTool == TOOL_CLIP_EDIT) && g_state.isDragging) {
        int x1 = toPixel(g_state.dragStartPos.x);
        int y1 = toPixel(g_state.dragStartPos.y);
        Color col = (g_state.activeTool == TOOL_CLIP_EDIT) ? Colors::CLIP_BORDER : Colors::WINDOW_BLUE;
        drawDashedLineBresenham(g_canvas, x1, y1, curX, y1, col, 8, 5);
        drawDashedLineBresenham(g_canvas, curX, y1, curX, curY, col, 8, 5);
        drawDashedLineBresenham(g_canvas, curX, curY, x1, curY, col, 8, 5);
        drawDashedLineBresenham(g_canvas, x1, curY, x1, y1, col, 8, 5);
    }
}

// ============================================================================
// Dimension Overlay (TV3 - Day 5)
// ============================================================================
static void renderDimensions() {
    if (!g_state.showDimensions) return;

    const Color pillBg(255, 255, 255);
    const Color pillBorder(148, 163, 184);

    for (size_t i = 0; i < g_state.walls.size(); ++i) {
        const Wall& w = g_state.walls[i];
        Point2D p1 = w.p1;
        Point2D p2 = w.p2;

        if (g_state.clipWindow.enabled) {
            if (!clipCohenSutherland(w.p1, w.p2, g_state.clipWindow, p1, p2)) {
                continue;
            }
        }

        double lenPx = pointDist(p1, p2);
        if (lenPx < 15.0) continue;

        double lenMeters = lenPx / PIXELS_PER_METER;
        char buf[24];
        std::snprintf(buf, sizeof(buf), "%.1fm", lenMeters);

        double mx = (p1.x + p2.x) * 0.5;
        double my = (p1.y + p2.y) * 0.5;
        double ux = (p2.x - p1.x) / lenPx;
        double uy = (p2.y - p1.y) / lenPx;

        // Offset slightly along perpendicular normal so text doesn't collide with wall
        double nx = -uy;
        double ny =  ux;
        int tx = toPixel(mx + nx * 16.0) - 14;
        int ty = toPixel(my + ny * 16.0) - 5;

        Rect pill(tx - 3, ty - 3, 38, 16);
        drawRectFilledGL(pill, pillBg);
        drawRectBorderGL(pill, pillBorder, 1.0f);
        drawText(static_cast<float>(tx), static_cast<float>(ty + 1),
                 buf, Colors::WINDOW_BLUE, GLUT_BITMAP_HELVETICA_10);
    }
}

// ============================================================================
// GLUT Callbacks
// ============================================================================

static void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Layer 1: Clear PixelBuffer
    g_canvas.clearCanvas(Colors::CANVAS_BG);

    // Layer 2 & 3: Seal structural boundaries and run non-recursive Flood Fill
    drawStructuralBoundariesForFill();
    for (size_t i = 0; i < g_state.roomSeeds.size(); ++i) {
        const RoomSeed& seed = g_state.roomSeeds[i];
        floodFillQueue(g_canvas, seed.x, seed.y, seed.fillColor);
    }

    // If Clipping Window is active, mask room fills outside the clip region cleanly
    if (g_state.clipWindow.enabled) {
        Rect clipRect(
            g_state.clipWindow.xmin,
            g_state.clipWindow.ymin,
            g_state.clipWindow.xmax - g_state.clipWindow.xmin,
            g_state.clipWindow.ymax - g_state.clipWindow.ymin
        );
        g_canvas.maskOutsideRect(clipRect, Colors::CANVAS_BG);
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

    // Layer 7: Room Labels & Dimensions
    for (size_t i = 0; i < g_state.roomLabels.size(); ++i) {
        const RoomLabel& lbl = g_state.roomLabels[i];
        if (!g_state.clipWindow.enabled || isPointInClipWindow(lbl.pos.x, lbl.pos.y, g_state.clipWindow)) {
            drawText(static_cast<float>(lbl.pos.x - 28.0),
                     static_cast<float>(lbl.pos.y - 4.0),
                     lbl.text, Colors::BLACK, GLUT_BITMAP_HELVETICA_12);
        }
    }
    renderDimensions();

    // Clipping Window border & interactive corner handles
    if (g_state.clipWindow.enabled) {
        Rect clipRect(
            g_state.clipWindow.xmin,
            g_state.clipWindow.ymin,
            g_state.clipWindow.xmax - g_state.clipWindow.xmin,
            g_state.clipWindow.ymax - g_state.clipWindow.ymin
        );
        drawRectBorderGL(clipRect, Colors::CLIP_BORDER, 2.0f);

        // 4 draggable corner handles
        const int hs = 10;
        const int hx[4] = { g_state.clipWindow.xmin, g_state.clipWindow.xmax, g_state.clipWindow.xmax, g_state.clipWindow.xmin };
        const int hy[4] = { g_state.clipWindow.ymin, g_state.clipWindow.ymin, g_state.clipWindow.ymax, g_state.clipWindow.ymax };
        for (int i = 0; i < 4; ++i) {
            drawRectFilledGL(Rect(hx[i] - hs / 2, hy[i] - hs / 2, hs, hs), Colors::CLIP_BORDER);
        }

        drawText(static_cast<float>(clipRect.x + 8),
                 static_cast<float>(clipRect.y + clipRect.h - 16),
                 "Clipping Window (Drag corners | K: Redraw | H: Ghost)",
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

    g_history.pushSnapshot(g_state);
    g_state.roomSeeds.push_back(RoomSeed(g_state.nextEntityId++, cx, cy, g_state.activeFillColor));
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Filled room (%d pixels) with Flood Fill BFS", res.pixelsFilled);
    g_state.statusMessage = buf;
}

static void performUndo() {
    if (g_history.undo(g_state)) {
        g_state.statusMessage = "Undo completed";
    } else {
        g_state.statusMessage = "Nothing to Undo";
    }
}

static void performRedo() {
    if (g_history.redo(g_state)) {
        g_state.statusMessage = "Redo completed";
    } else {
        g_state.statusMessage = "Nothing to Redo";
    }
}

static void performSave() {
    if (saveFloorPlan(DEFAULT_SAVE_FILE, g_state)) {
        g_state.statusMessage = std::string("Saved floorplan to ") + DEFAULT_SAVE_FILE;
    } else {
        g_state.statusMessage = std::string("Failed to save ") + DEFAULT_SAVE_FILE;
    }
}

static void performLoad() {
    AppState temp = g_state;
    if (loadFloorPlan(DEFAULT_SAVE_FILE, temp)) {
        g_history.pushSnapshot(g_state);
        g_state.walls          = temp.walls;
        g_state.doors          = temp.doors;
        g_state.windows        = temp.windows;
        g_state.furnitures     = temp.furnitures;
        g_state.roomSeeds      = temp.roomSeeds;
        g_state.roomLabels     = temp.roomLabels;
        g_state.nextEntityId   = temp.nextEntityId;
        g_state.nextRoomNumber = temp.nextRoomNumber;
        clearSelection();
        g_state.statusMessage  = std::string("Loaded floorplan from ") + DEFAULT_SAVE_FILE;
    } else {
        g_state.statusMessage = std::string("File not found: ") + DEFAULT_SAVE_FILE + " (Save first!)";
    }
}

static void performReset() {
    g_history.pushSnapshot(g_state);
    g_state.walls.clear();
    g_state.doors.clear();
    g_state.windows.clear();
    g_state.furnitures.clear();
    g_state.roomSeeds.clear();
    g_state.roomLabels.clear();
    clearSelection();
    g_state.nextRoomNumber = 1;
    g_state.statusMessage = "Canvas Reset (Press Z / Undo to restore)";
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
                g_clipHandleDrag   = -1;

                if (clickedId == BTN_UNDO) {
                    performUndo();
                } else if (clickedId == BTN_REDO) {
                    performRedo();
                } else if (clickedId == BTN_SAVE) {
                    performSave();
                } else if (clickedId == BTN_LOAD) {
                    performLoad();
                } else if (clickedId == BTN_RESET) {
                    performReset();
                } else if (clickedId == BTN_TEST_TRANSFORM) {
                    TestReport rep = runTransformTestSuite();
                    g_ui.setTestReport(rep);
                    char buf[96];
                    std::snprintf(buf, sizeof(buf), "test_transform: %d/%d PASSED", rep.passedCount, rep.totalCount);
                    g_state.statusMessage = buf;
                } else if (clickedId == BTN_TEST_CLIP_IO) {
                    TestReport rep = runClipIOTestSuite();
                    g_ui.setTestReport(rep);
                    char buf[96];
                    std::snprintf(buf, sizeof(buf), "test_clip_io: %d/%d PASSED", rep.passedCount, rep.totalCount);
                    g_state.statusMessage = buf;
                } else if (clickedId == BTN_TEST_QA_ALL) {
                    TestReport rep = runQAAllTestSuite();
                    g_ui.setTestReport(rep);
                    char buf[96];
                    std::snprintf(buf, sizeof(buf), "test_qa_all: %d/%d PASSED", rep.passedCount, rep.totalCount);
                    g_state.statusMessage = buf;
                } else if (clickedId == BTN_TEST_RUN_ALL) {
                    TestReport rep = runAllTestSuites();
                    g_ui.setTestReport(rep);
                    char buf[96];
                    std::snprintf(buf, sizeof(buf), "All Tests: %d/%d PASSED", rep.passedCount, rep.totalCount);
                    g_state.statusMessage = buf;
                }

                if (g_state.activeTool != TOOL_SELECT) {
                    clearSelection();
                }
                glutPostRedisplay();
                return;
            }

            if (!g_state.cursorInCanvas) return;

            // Priority check: dragging one of the 4 Clipping Window corner handles
            int handle = hitTestClipHandle(canvasPt);
            if (handle >= 0) {
                g_clipHandleDrag = handle;
                g_state.statusMessage = "Resizing Clipping Window...";
                glutPostRedisplay();
                return;
            }

            switch (g_state.activeTool) {
                case TOOL_CLIP_EDIT:
                    g_state.isDragging = true;
                    g_state.dragStartPos = g_state.cursorSnappedPos;
                    break;

                case TOOL_SELECT:
                    if (selectObjectAt(canvasPt)) {
                        g_history.pushSnapshot(g_state);
                        g_draggingSelected = true;
                        g_lastDragPos = g_state.cursorSnappedPos;
                    }
                    break;

                case TOOL_WALL:
                    if (g_wallPendingStart) {
                        if (pointDist(g_wallStartPt, g_state.cursorSnappedPos) >= 4.0) {
                            g_history.pushSnapshot(g_state);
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
            if (g_clipHandleDrag >= 0) {
                g_clipHandleDrag = -1;
                g_state.statusMessage = "Clipping Window updated";
            }
            if (g_draggingSelected) {
                g_draggingSelected = false;
            }
            if (g_state.isDragging && g_state.cursorInCanvas) {
                Point2D endPt = g_state.cursorSnappedPos;
                if (g_state.activeTool == TOOL_CLIP_EDIT) {
                    int x1 = toPixel(std::min(g_state.dragStartPos.x, endPt.x));
                    int y1 = toPixel(std::min(g_state.dragStartPos.y, endPt.y));
                    int x2 = toPixel(std::max(g_state.dragStartPos.x, endPt.x));
                    int y2 = toPixel(std::max(g_state.dragStartPos.y, endPt.y));
                    if ((x2 - x1) >= 40 && (y2 - y1) >= 40) {
                        g_state.clipWindow.enabled = true;
                        g_state.clipWindow.xmin = x1;
                        g_state.clipWindow.ymin = y1;
                        g_state.clipWindow.xmax = x2;
                        g_state.clipWindow.ymax = y2;
                        g_state.statusMessage = "Updated Clipping Window (Cohen-Sutherland)";
                    }
                } else if (g_state.activeTool == TOOL_WALL) {
                    if (pointDist(g_state.dragStartPos, endPt) >= 6.0) {
                        g_history.pushSnapshot(g_state);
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
                        g_history.pushSnapshot(g_state);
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

    if (g_clipHandleDrag >= 0) {
        updateClipHandle(g_clipHandleDrag, g_state.cursorSnappedPos);
        glutPostRedisplay();
        return;
    }

    if (g_draggingSelected && g_state.cursorInCanvas) {
        double dx = g_state.cursorSnappedPos.x - g_lastDragPos.x;
        double dy = g_state.cursorSnappedPos.y - g_lastDragPos.y;
        if (std::fabs(dx) > 1e-6 || std::fabs(dy) > 1e-6) {
            translateSelected(dx, dy, false);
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

        case 8:   // Backspace
        case 127: // Delete
            deleteSelected();
            break;

        case 26:  // Ctrl+Z
        case 'z':
        case 'Z':
            performUndo();
            break;

        case 25:  // Ctrl+Y
        case 'y':
        case 'Y':
            performRedo();
            break;

        case 19:  // Ctrl+S
        case 'p':
        case 'P':
            performSave();
            break;

        case 15:  // Ctrl+O
        case 'l':
        case 'L':
            performLoad();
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

        // Toggles & modes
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
            g_state.statusMessage = g_state.clipWindow.enabled ? "Clipping Window ON (Drag red corners to resize)" : "Clipping Window OFF";
            break;
        case 'k':
        case 'K':
            g_state.clipWindow.enabled = true;
            g_state.activeTool = TOOL_CLIP_EDIT;
            clearSelection();
            g_state.statusMessage = "Drag on canvas to draw a new Clipping Window";
            break;
        case 'h':
        case 'H':
            g_showClippedGhost = !g_showClippedGhost;
            g_state.statusMessage = g_showClippedGhost ? "Clipped-out dashed ghost lines ON" : "Clipped-out lines HIDDEN";
            break;
        case 'd':
        case 'D':
            g_state.showDimensions = !g_state.showDimensions;
            g_state.statusMessage = g_state.showDimensions ? "Dimension ON (20px = 1.0m)" : "Dimension OFF";
            break;
        case 'm':
        case 'M':
            loadSampleApartment(true);
            break;
        case 't':
        case 'T':
            g_ui.setTestPanelOpen(!g_ui.isTestPanelOpen());
            g_state.statusMessage = g_ui.isTestPanelOpen() ? "Opened Built-in Test Runner" : "Closed Test Runner";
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
        case GLUT_KEY_UP:    translateSelected(0.0,  step, true); g_state.statusMessage = "Translated UP";    break;
        case GLUT_KEY_DOWN:  translateSelected(0.0, -step, true); g_state.statusMessage = "Translated DOWN";  break;
        case GLUT_KEY_LEFT:  translateSelected(-step, 0.0, true); g_state.statusMessage = "Translated LEFT";  break;
        case GLUT_KEY_RIGHT: translateSelected( step, 0.0, true); g_state.statusMessage = "Translated RIGHT"; break;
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
    glutCreateWindow("FloorPlan 2D - Future_Apartment");

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    g_canvas.init(WINDOW_WIDTH, WINDOW_HEIGHT);
    g_ui.layout(WINDOW_WIDTH, WINDOW_HEIGHT);
    loadSampleApartment(false);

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
