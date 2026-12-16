#include "test_runner.h"

#include "types.h"
#include "canvas.h"
#include "algo_draw.h"
#include "algo_fill.h"
#include "algo_clip.h"
#include "algo_transform.h"
#include "io_manager.h"

#include <cmath>
#include <cstdio>

namespace fp2d {

namespace {
    bool approxEq(double a, double b, double eps = 1e-5) {
        return std::fabs(a - b) <= eps;
    }

    bool matchPt(const Point2D& p, double ex, double ey) {
        return approxEq(p.x, ex) && approxEq(p.y, ey);
    }
}

TestReport runTransformTestSuite() {
    TestReport rep;
    rep.suiteName = "test_transform (2D Matrix 3x3)";

    Point2D c(100.0, 100.0);

    Point2D t1 = translatePoint(Point2D(100.0, 200.0), 50.0, -40.0);
    rep.add("Translate (+50,-40) -> (150,160)", matchPt(t1, 150.0, 160.0));

    Point2D r90 = rotatePointAround(Point2D(150.0, 100.0), 90.0, c);
    rep.add("Rotate +90 deg around (100,100)", matchPt(r90, 100.0, 150.0));

    Point2D r180 = rotatePointAround(Point2D(150.0, 100.0), 180.0, c);
    rep.add("Rotate +180 deg around (100,100)", matchPt(r180, 50.0, 100.0));

    Point2D s1 = scalePointAround(Point2D(120.0, 140.0), 2.0, 0.5, c);
    rep.add("Scale (2.0, 0.5) around (100,100)", matchPt(s1, 140.0, 120.0));

    Point2D rf1 = reflectPointLine(Point2D(100.0, 250.0), Point2D(0.0, 0.0), Point2D(100.0, 100.0));
    rep.add("Reflect across y = x -> (250,100)", matchPt(rf1, 250.0, 100.0));

    Point2D rf2 = reflectPointLine(Point2D(120.0, 260.0), Point2D(0.0, 200.0), Point2D(300.0, 200.0));
    rep.add("Reflect across y = 200 -> (120,140)", matchPt(rf2, 120.0, 140.0));

    Wall w(1, Point2D(100.0, 100.0), Point2D(200.0, 100.0));
    transformWall(w, makeRotationAround(90.0, getWallCenter(w)));
    rep.add("Wall.p1 after 90 deg rot -> (150,50)", matchPt(w.p1, 150.0, 50.0));
    rep.add("Wall.p2 after 90 deg rot -> (150,150)", matchPt(w.p2, 150.0, 150.0));

    Matrix3x3 M = multiplyMatrix3x3(makeScale(2.0, 2.0), makeTranslation(10.0, 20.0));
    Point2D comp = applyMatrix(M, Point2D(5.0, 5.0));
    rep.add("Composite S(2,2)*T(10,20) -> (30,50)", matchPt(comp, 30.0, 50.0));

    return rep;
}

TestReport runClipIOTestSuite() {
    TestReport rep;
    rep.suiteName = "test_clip_io (Cohen-Sutherland + IO)";

    ClipWindow cw;
    cw.enabled = true;
    cw.xmin = 100; cw.ymin = 100; cw.xmax = 300; cw.ymax = 300;

    Point2D c1, c2;
    bool vis1 = clipCohenSutherland(Point2D(150, 150), Point2D(250, 250), cw, c1, c2);
    rep.add("Cohen-Sutherland: fully inside", vis1 && approxEq(c1.x, 150) && approxEq(c2.x, 250));

    bool vis2 = clipCohenSutherland(Point2D(10, 10), Point2D(50, 50), cw, c1, c2);
    rep.add("Cohen-Sutherland: trivial reject", !vis2);

    bool vis3 = clipCohenSutherland(Point2D(0, 200), Point2D(400, 200), cw, c1, c2);
    rep.add("Cohen-Sutherland: cross (100,200)-(300,200)",
            vis3 && approxEq(c1.x, 100) && approxEq(c1.y, 200) && approxEq(c2.x, 300) && approxEq(c2.y, 200));

    AppState st;
    HistoryManager hist(20);
    st.walls.push_back(Wall(1, Point2D(100, 100), Point2D(200, 100), 6));
    hist.pushSnapshot(st);
    st.walls.push_back(Wall(2, Point2D(200, 100), Point2D(200, 200), 6));
    bool undoOk = hist.undo(st) && st.walls.size() == 1;
    bool redoOk = hist.redo(st) && st.walls.size() == 2;
    rep.add("HistoryManager Undo/Redo snapshot", undoOk && redoOk);

    st.roomLabels.push_back(RoomLabel(10, "Living Room", Point2D(150, 150)));
    st.roomSeeds.push_back(RoomSeed(11, 150, 150, Colors::ROOM_BLUE));
    const char* tmpPath = "floorplan_test_tmp.txt";
    bool saved = saveFloorPlan(tmpPath, st);
    AppState loaded;
    bool got = loadFloorPlan(tmpPath, loaded);
    std::remove(tmpPath);
    bool ioOk = saved && got &&
                loaded.walls.size() == 2 &&
                loaded.roomLabels.size() == 1 &&
                loaded.roomLabels[0].text == "Living Room" &&
                loaded.roomSeeds.size() == 1 &&
                loaded.roomSeeds[0].fillColor == Colors::ROOM_BLUE;
    rep.add("Save/Load round-trip (multi-word label)", ioOk);

    return rep;
}

TestReport runQAAllTestSuite() {
    TestReport rep;
    rep.suiteName = "test_qa_all (Draw + Flood/Boundary Fill)";

    Canvas canvas(1200, 800);
    canvas.clearCanvas(Colors::CANVAS_BG);

    // 1. Bresenham 8 octants
    const int cx = 400, cy = 400;
    const int targets[8][2] = {
        { 500, 440 }, { 440, 500 }, { 360, 500 }, { 300, 440 },
        { 300, 360 }, { 360, 300 }, { 440, 300 }, { 500, 360 }
    };
    bool bresOk = true;
    for (int i = 0; i < 8; ++i) {
        drawLineBresenham(canvas, cx, cy, targets[i][0], targets[i][1], Colors::WALL_DEFAULT);
        if (canvas.getPixel(targets[i][0], targets[i][1]) != Colors::WALL_DEFAULT) {
            bresOk = false;
        }
    }
    rep.add("Bresenham all 8 octants continuity", bresOk);

    // 2. Midpoint Circle
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawCircleMidpoint(canvas, 600, 400, 50, Colors::FURNITURE);
    bool circOk = (canvas.getPixel(650, 400) == Colors::FURNITURE) &&
                  (canvas.getPixel(550, 400) == Colors::FURNITURE) &&
                  (canvas.getPixel(600, 450) == Colors::FURNITURE) &&
                  (canvas.getPixel(600, 350) == Colors::FURNITURE);
    rep.add("Midpoint Circle 4-pole symmetry", circOk);

    // 3. Midpoint Ellipse
    drawEllipseMidpoint(canvas, 800, 400, 60, 30, Colors::DOOR_ORANGE);
    bool ellipOk = (canvas.getPixel(860, 400) == Colors::DOOR_ORANGE) &&
                   (canvas.getPixel(740, 400) == Colors::DOOR_ORANGE) &&
                   (canvas.getPixel(800, 430) == Colors::DOOR_ORANGE) &&
                   (canvas.getPixel(800, 370) == Colors::DOOR_ORANGE);
    rep.add("Midpoint Ellipse 4-pole symmetry", ellipOk);

    // 4. Flood Fill BFS large room (300x300)
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawRectBresenham(canvas, 200, 200, 500, 500, 5, Colors::WALL_DEFAULT);
    FillResult floodRes = floodFillQueue(canvas, 350, 350, Colors::ROOM_BLUE);
    bool floodOk = (!floodRes.hitCanvasEdge) &&
                   (floodRes.pixelsFilled > 80000) &&
                   (canvas.getPixel(350, 350) == Colors::ROOM_BLUE) &&
                   (canvas.getPixel(150, 150) == Colors::CANVAS_BG);
    char floodBuf[96];
    std::snprintf(floodBuf, sizeof(floodBuf), "Flood Fill BFS 300x300 (%d px)", floodRes.pixelsFilled);
    rep.add(floodBuf, floodOk);

    // 5. Open boundary detection
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawThickLineBresenham(canvas, 200, 200, 500, 200, 5, Colors::WALL_DEFAULT);
    FillResult openRes = floodFillQueue(canvas, 350, 350, Colors::ROOM_CREAM);
    rep.add("Flood Fill open-boundary detection", openRes.hitCanvasEdge);

    // 6. Boundary Fill DFS Stack
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawRectBresenham(canvas, 600, 200, 760, 360, 5, Colors::WALL_DEFAULT);
    FillResult bndRes = boundaryFillStack(canvas, 680, 280, Colors::ROOM_GREEN, Colors::WALL_DEFAULT);
    bool bndOk = (!bndRes.hitCanvasEdge) && (bndRes.pixelsFilled > 20000) &&
                 (canvas.getPixel(680, 280) == Colors::ROOM_GREEN);
    char bndBuf[96];
    std::snprintf(bndBuf, sizeof(bndBuf), "Boundary Fill DFS Stack (%d px)", bndRes.pixelsFilled);
    rep.add(bndBuf, bndOk);

    return rep;
}

TestReport runAllTestSuites() {
    TestReport combined;
    combined.suiteName = "All Test Suites (Transform + Clip/IO + QA)";

    TestReport r1 = runTransformTestSuite();
    TestReport r2 = runClipIOTestSuite();
    TestReport r3 = runQAAllTestSuite();

    for (size_t i = 0; i < r1.items.size(); ++i) combined.add(r1.items[i].label, r1.items[i].passed);
    for (size_t i = 0; i < r2.items.size(); ++i) combined.add(r2.items[i].label, r2.items[i].passed);
    for (size_t i = 0; i < r3.items.size(); ++i) combined.add(r3.items[i].label, r3.items[i].passed);

    return combined;
}

} // namespace fp2d
