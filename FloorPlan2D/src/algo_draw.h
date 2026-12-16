#ifndef FLOORPLAN2D_ALGO_DRAW_H
#define FLOORPLAN2D_ALGO_DRAW_H

#include "canvas.h"
#include "types.h"

namespace fp2d {

// ============================================================================
// Bresenham Line Algorithms (All 8 Octants)
// ============================================================================

// Standard 1px Bresenham line algorithm (clipped strictly to Canvas region)
void drawLineBresenham(Canvas& canvas, int x1, int y1, int x2, int y2, const Color& color);

// Dashed Bresenham line (useful for previews and clipped-out segments)
void drawDashedLineBresenham(Canvas& canvas, int x1, int y1, int x2, int y2,
                             const Color& color, int dashLen = 6, int gapLen = 4);

// Thick Bresenham line (for solid architectural walls)
// Draws a brush square of size thickness x thickness centered on each Bresenham pixel
void drawThickLineBresenham(Canvas& canvas, int x1, int y1, int x2, int y2,
                            int thickness, const Color& color);

// Rectangle outline using Bresenham (thick or thin)
void drawRectBresenham(Canvas& canvas, int x1, int y1, int x2, int y2,
                       int thickness, const Color& color);

// ============================================================================
// Midpoint Circle & Arc Algorithms
// ============================================================================

// Full circle using Midpoint algorithm (8-way symmetry)
void drawCircleMidpoint(Canvas& canvas, int xc, int yc, int radius, const Color& color);

// Circular arc using Midpoint algorithm with angle filter in degrees [startAngleDeg, endAngleDeg]
// Angles follow standard math convention: 0 deg = +X (right), 90 deg = +Y (up), CCW positive.
void drawArcMidpoint(Canvas& canvas, int xc, int yc, int radius,
                     double startAngleDeg, double endAngleDeg,
                     const Color& color, bool dashed = false);

// ============================================================================
// Midpoint Ellipse Algorithm (Bonus: oval dining table, sink, bathtub)
// ============================================================================
void drawEllipseMidpoint(Canvas& canvas, int xc, int yc, int rx, int ry, const Color& color);

} // namespace fp2d

#endif // FLOORPLAN2D_ALGO_DRAW_H
