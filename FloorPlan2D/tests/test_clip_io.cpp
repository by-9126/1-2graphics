#include "../src/algo_clip.h"
#include "../src/io_manager.h"

#include <cmath>
#include <cstdio>

using namespace fp2d;

static bool approx(double a, double b, double eps = 1e-5) {
    return std::fabs(a - b) <= eps;
}

int main() {
    bool ok = true;
    std::printf("=== Day 6: Cohen-Sutherland + Undo/Redo + Save/Load Tests ===\n");

    // 1. Cohen-Sutherland Clipping Tests
    ClipWindow cw;
    cw.enabled = true;
    cw.xmin = 100; cw.ymin = 100; cw.xmax = 300; cw.ymax = 300;

    Point2D c1, c2;
    // Fully inside
    bool vis1 = clipCohenSutherland(Point2D(150, 150), Point2D(250, 250), cw, c1, c2);
    ok &= vis1 && approx(c1.x, 150) && approx(c2.x, 250);
    std::printf("[%s] Clip fully inside\n", vis1 ? "PASS" : "FAIL");

    // Fully outside
    bool vis2 = clipCohenSutherland(Point2D(10, 10), Point2D(50, 50), cw, c1, c2);
    ok &= (!vis2);
    std::printf("[%s] Clip trivial reject\n", !vis2 ? "PASS" : "FAIL");

    // Diagonal crossing both left and right edges: (0, 200) -> (400, 200)
    bool vis3 = clipCohenSutherland(Point2D(0, 200), Point2D(400, 200), cw, c1, c2);
    bool pass3 = vis3 && approx(c1.x, 100) && approx(c1.y, 200) && approx(c2.x, 300) && approx(c2.y, 200);
    ok &= pass3;
    std::printf("[%s] Clip horizontal crossing -> (%.1f,%.1f)-(%.1f,%.1f)\n",
                pass3 ? "PASS" : "FAIL", c1.x, c1.y, c2.x, c2.y);

    // 2. HistoryManager Undo/Redo
    AppState st;
    HistoryManager hist(20);
    st.walls.push_back(Wall(1, Point2D(100, 100), Point2D(200, 100), 6));
    hist.pushSnapshot(st);
    st.walls.push_back(Wall(2, Point2D(200, 100), Point2D(200, 200), 6));

    bool undoOk = hist.undo(st) && st.walls.size() == 1;
    bool redoOk = hist.redo(st) && st.walls.size() == 2;
    ok &= undoOk && redoOk;
    std::printf("[%s] HistoryManager Undo/Redo\n", (undoOk && redoOk) ? "PASS" : "FAIL");

    // 3. Save / Load Round-trip
    st.roomLabels.push_back(RoomLabel(10, "Living Room", Point2D(150, 150)));
    st.roomSeeds.push_back(RoomSeed(11, 150, 150, Colors::ROOM_BLUE));
    const char* tmpPath = "build/test_roundtrip.txt";
    bool saved = saveFloorPlan(tmpPath, st);

    AppState loaded;
    bool got = loadFloorPlan(tmpPath, loaded);
    bool ioOk = saved && got &&
                loaded.walls.size() == 2 &&
                loaded.roomLabels.size() == 1 &&
                loaded.roomLabels[0].text == "Living Room" &&
                loaded.roomSeeds.size() == 1 &&
                loaded.roomSeeds[0].fillColor == Colors::ROOM_BLUE;
    ok &= ioOk;
    std::printf("[%s] Save/Load round-trip (including multi-word RoomLabel)\n", ioOk ? "PASS" : "FAIL");

    std::printf("Result: %s\n", ok ? "ALL TESTS PASSED" : "FAILED");
    return ok ? 0 : 1;
}
