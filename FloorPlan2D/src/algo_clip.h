#ifndef FLOORPLAN2D_ALGO_CLIP_H
#define FLOORPLAN2D_ALGO_CLIP_H

#include "types.h"

namespace fp2d {

// Cohen-Sutherland 4-bit region outcodes
const int CS_INSIDE = 0; // 0000
const int CS_LEFT   = 1; // 0001
const int CS_RIGHT  = 2; // 0010
const int CS_BOTTOM = 4; // 0100
const int CS_TOP    = 8; // 1000

int computeOutCode(double x, double y, const ClipWindow& win);

// Clips segment (x1, y1)-(x2, y2) against ClipWindow using Cohen-Sutherland.
// Returns true if any portion of the segment lies inside the window,
// writing the clipped endpoints into (cx1, cy1)-(cx2, cy2).
bool clipCohenSutherland(double x1, double y1, double x2, double y2,
                         const ClipWindow& win,
                         double& cx1, double& cy1, double& cx2, double& cy2);

// Convenience Point2D overload
bool clipCohenSutherland(const Point2D& p1, const Point2D& p2,
                         const ClipWindow& win,
                         Point2D& outP1, Point2D& outP2);

// Point visibility check inside ClipWindow
bool isPointInClipWindow(double x, double y, const ClipWindow& win);

} // namespace fp2d

#endif // FLOORPLAN2D_ALGO_CLIP_H
