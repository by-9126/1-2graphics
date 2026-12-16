#ifndef FLOORPLAN2D_ALGO_FILL_H
#define FLOORPLAN2D_ALGO_FILL_H

#include "canvas.h"
#include "types.h"

namespace fp2d {

struct FillResult {
    int pixelsFilled;
    bool hitCanvasEdge;

    FillResult() : pixelsFilled(0), hitCanvasEdge(false) {}
};

// Non-recursive 4-connected Flood Fill using BFS Queue (std::queue)
// Replaces contiguous pixels matching the seed pixel's original color with fillColor.
// Strictly bounded inside canvas.getCanvasRegion().
FillResult floodFillQueue(Canvas& canvas, int seedX, int seedY, const Color& fillColor);

// Non-recursive 4-connected Boundary Fill using DFS Stack (std::stack)
// Fills pixels until hitting boundaryColor or fillColor.
// Strictly bounded inside canvas.getCanvasRegion().
FillResult boundaryFillStack(Canvas& canvas, int seedX, int seedY,
                             const Color& fillColor, const Color& boundaryColor);

} // namespace fp2d

#endif // FLOORPLAN2D_ALGO_FILL_H
