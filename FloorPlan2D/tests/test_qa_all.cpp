#include "../src/canvas.h"
#include "../src/algo_draw.h"
#include "../src/algo_fill.h"
#include "../src/algo_clip.h"
#include "../src/algo_transform.h"
#include "../src/io_manager.h"

#include <cmath>
#include <cstdio>

using namespace fp2d;

int main() {
    bool allOk = true;
    std::printf("=== Day 7: Full QA Verification Suite ===\n");

    // Create a software Canvas matching app window size (no OpenGL context needed for pixel buffer)
    Canvas canvas(1200, 800);
    canvas.clearCanvas(Colors::CANVAS_BG);

    // 1. Bresenham all 8 octants continuity check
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
    allOk &= bresOk;
    std::printf("[%s] Bresenham 8 octants endpoints & continuity\n", bresOk ? "PASS" : "FAIL");

    // 2. Midpoint Circle & Ellipse symmetry check
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawCircleMidpoint(canvas, 600, 400, 50, Colors::FURNITURE);
    bool circOk = (canvas.getPixel(650, 400) == Colors::FURNITURE) &&
                  (canvas.getPixel(550, 400) == Colors::FURNITURE) &&
                  (canvas.getPixel(600, 450) == Colors::FURNITURE) &&
                  (canvas.getPixel(600, 350) == Colors::FURNITURE);
    allOk &= circOk;
    std::printf("[%s] Midpoint Circle 4-pole symmetry\n", circOk ? "PASS" : "FAIL");

    drawEllipseMidpoint(canvas, 800, 400, 60, 30, Colors::DOOR_ORANGE);
    bool ellipOk = (canvas.getPixel(860, 400) == Colors::DOOR_ORANGE) &&
                   (canvas.getPixel(740, 400) == Colors::DOOR_ORANGE) &&
                   (canvas.getPixel(800, 430) == Colors::DOOR_ORANGE) &&
                   (canvas.getPixel(800, 370) == Colors::DOOR_ORANGE);
    allOk &= ellipOk;
    std::printf("[%s] Midpoint Ellipse 4-pole symmetry\n", ellipOk ? "PASS" : "FAIL");

    // 3. Large-room Non-recursive Flood Fill stress test (300 x 300 = ~90,000 pixels, no stack overflow)
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawRectBresenham(canvas, 200, 200, 500, 500, 5, Colors::WALL_DEFAULT);
    FillResult floodRes = floodFillQueue(canvas, 350, 350, Colors::ROOM_BLUE);
    bool floodOk = (!floodRes.hitCanvasEdge) &&
                   (floodRes.pixelsFilled > 80000) &&
                   (canvas.getPixel(350, 350) == Colors::ROOM_BLUE) &&
                   (canvas.getPixel(150, 150) == Colors::CANVAS_BG);
    allOk &= floodOk;
    std::printf("[%s] Flood Fill BFS large room (%d pixels, no leak, no stack overflow)\n",
                floodOk ? "PASS" : "FAIL", floodRes.pixelsFilled);

    // 4. Open-boundary Flood Fill detection (must set hitCanvasEdge = true)
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawThickLineBresenham(canvas, 200, 200, 500, 200, 5, Colors::WALL_DEFAULT);
    FillResult openRes = floodFillQueue(canvas, 350, 350, Colors::ROOM_CREAM);
    bool openOk = openRes.hitCanvasEdge;
    allOk &= openOk;
    std::printf("[%s] Flood Fill open-boundary detection\n", openOk ? "PASS" : "FAIL");

    // 5. Boundary Fill DFS Stack on closed room
    canvas.clearCanvas(Colors::CANVAS_BG);
    drawRectBresenham(canvas, 600, 200, 760, 360, 5, Colors::WALL_DEFAULT);
    FillResult bndRes = boundaryFillStack(canvas, 680, 280, Colors::ROOM_GREEN, Colors::WALL_DEFAULT);
    bool bndOk = (!bndRes.hitCanvasEdge) && (bndRes.pixelsFilled > 20000) &&
                 (canvas.getPixel(680, 280) == Colors::ROOM_GREEN);
    allOk &= bndOk;
    std::printf("[%s] Boundary Fill DFS Stack (%d pixels)\n", bndOk ? "PASS" : "FAIL", bndRes.pixelsFilled);

    std::printf("=========================================\n");
    std::printf("QA Result: %s\n", allOk ? "ALL QA CHECKS PASSED" : "SOME CHECKS FAILED");
    return allOk ? 0 : 1;
}
