#include "algo_draw.h"

#include <cmath>
#include <cstdlib>

namespace fp2d {

namespace {
    const double PI = 3.14159265358979323846;

    // Stamp a solid square brush centered at (cx, cy) with side = thickness
    void plotThickPixel(Canvas& canvas, int cx, int cy, int thickness, const Color& color) {
        if (thickness <= 1) {
            canvas.setPixelClipped(cx, cy, color);
            return;
        }
        int halfLow  = -(thickness / 2);
        int halfHigh = halfLow + thickness - 1;
        for (int dy = halfLow; dy <= halfHigh; ++dy) {
            for (int dx = halfLow; dx <= halfHigh; ++dx) {
                canvas.setPixelClipped(cx + dx, cy + dy, color);
            }
        }
    }

    // Normalize angle to [0, 360)
    double normalizeAngle360(double deg) {
        double a = std::fmod(deg, 360.0);
        if (a < 0.0) {
            a += 360.0;
        }
        return a;
    }

    // Check if point (dx, dy) relative to circle center lies within [startDeg, endDeg] (CCW)
    bool isPointInArc(int dx, int dy, double startDeg, double endDeg) {
        double span = endDeg - startDeg;
        if (span >= 360.0 || span <= -360.0) {
            return true;
        }

        // Handle clockwise intervals by swapping
        double s = startDeg;
        double e = endDeg;
        if (e < s) {
            double tmp = s;
            s = e;
            e = tmp;
        }

        double angle = std::atan2(static_cast<double>(dy), static_cast<double>(dx)) * 180.0 / PI;
        double normAngle = normalizeAngle360(angle);
        double normStart = normalizeAngle360(s);
        double normSpan  = e - s;

        double delta = normalizeAngle360(normAngle - normStart);
        // Small epsilon (0.5 deg) ensures arc endpoints connect cleanly without 1px gaps
        return delta <= normSpan + 0.5 || delta >= 359.5;
    }

    void plotArcOctantPoints(Canvas& canvas, int xc, int yc, int x, int y,
                             double startDeg, double endDeg, const Color& color) {
        const int pts[8][2] = {
            {  x,  y }, {  y,  x },
            { -y,  x }, { -x,  y },
            { -x, -y }, { -y, -x },
            {  y, -x }, {  x, -y }
        };
        for (int i = 0; i < 8; ++i) {
            int dx = pts[i][0];
            int dy = pts[i][1];
            if (isPointInArc(dx, dy, startDeg, endDeg)) {
                canvas.setPixelClipped(xc + dx, yc + dy, color);
            }
        }
    }
}

void drawLineBresenham(Canvas& canvas, int x1, int y1, int x2, int y2, const Color& color) {
    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    int x = x1;
    int y = y1;
    while (true) {
        canvas.setPixelClipped(x, y, color);
        if (x == x2 && y == y2) {
            break;
        }
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }
        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

void drawDashedLineBresenham(Canvas& canvas, int x1, int y1, int x2, int y2,
                             const Color& color, int dashLen, int gapLen) {
    if (dashLen <= 0) dashLen = 4;
    if (gapLen < 0)   gapLen = 0;
    int period = dashLen + gapLen;

    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    int x = x1;
    int y = y1;
    int step = 0;
    while (true) {
        if (period == 0 || (step % period) < dashLen) {
            canvas.setPixelClipped(x, y, color);
        }
        if (x == x2 && y == y2) {
            break;
        }
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }
        if (e2 < dx) {
            err += dx;
            y += sy;
        }
        ++step;
    }
}

void drawThickLineBresenham(Canvas& canvas, int x1, int y1, int x2, int y2,
                            int thickness, const Color& color) {
    if (thickness <= 1) {
        drawLineBresenham(canvas, x1, y1, x2, y2, color);
        return;
    }

    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    int x = x1;
    int y = y1;
    while (true) {
        plotThickPixel(canvas, x, y, thickness, color);
        if (x == x2 && y == y2) {
            break;
        }
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }
        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

void drawRectBresenham(Canvas& canvas, int x1, int y1, int x2, int y2,
                       int thickness, const Color& color) {
    drawThickLineBresenham(canvas, x1, y1, x2, y1, thickness, color);
    drawThickLineBresenham(canvas, x2, y1, x2, y2, thickness, color);
    drawThickLineBresenham(canvas, x2, y2, x1, y2, thickness, color);
    drawThickLineBresenham(canvas, x1, y2, x1, y1, thickness, color);
}

void drawCircleMidpoint(Canvas& canvas, int xc, int yc, int radius, const Color& color) {
    if (radius < 0) {
        return;
    }
    if (radius == 0) {
        canvas.setPixelClipped(xc, yc, color);
        return;
    }

    int x = 0;
    int y = radius;
    int p = 1 - radius;

    auto plot8 = [&](int px, int py) {
        canvas.setPixelClipped(xc + px, yc + py, color);
        canvas.setPixelClipped(xc - px, yc + py, color);
        canvas.setPixelClipped(xc + px, yc - py, color);
        canvas.setPixelClipped(xc - px, yc - py, color);
        canvas.setPixelClipped(xc + py, yc + px, color);
        canvas.setPixelClipped(xc - py, yc + px, color);
        canvas.setPixelClipped(xc + py, yc - px, color);
        canvas.setPixelClipped(xc - py, yc - px, color);
    };

    plot8(x, y);
    while (x < y) {
        ++x;
        if (p < 0) {
            p += 2 * x + 1;
        } else {
            --y;
            p += 2 * (x - y) + 1;
        }
        plot8(x, y);
    }
}

void drawArcMidpoint(Canvas& canvas, int xc, int yc, int radius,
                     double startAngleDeg, double endAngleDeg,
                     const Color& color, bool dashed) {
    if (radius < 0) {
        return;
    }
    if (radius == 0) {
        canvas.setPixelClipped(xc, yc, color);
        return;
    }

    int x = 0;
    int y = radius;
    int p = 1 - radius;
    int step = 0;

    plotArcOctantPoints(canvas, xc, yc, x, y, startAngleDeg, endAngleDeg, color);
    while (x < y) {
        ++x;
        if (p < 0) {
            p += 2 * x + 1;
        } else {
            --y;
            p += 2 * (x - y) + 1;
        }
        ++step;
        if (!dashed || ((step % 6) < 4)) {
            plotArcOctantPoints(canvas, xc, yc, x, y, startAngleDeg, endAngleDeg, color);
        }
    }
}

void drawEllipseMidpoint(Canvas& canvas, int xc, int yc, int rx, int ry, const Color& color) {
    if (rx < 0 || ry < 0) {
        return;
    }
    if (rx == 0 && ry == 0) {
        canvas.setPixelClipped(xc, yc, color);
        return;
    }

    auto plot4 = [&](int px, int py) {
        canvas.setPixelClipped(xc + px, yc + py, color);
        canvas.setPixelClipped(xc - px, yc + py, color);
        canvas.setPixelClipped(xc + px, yc - py, color);
        canvas.setPixelClipped(xc - px, yc - py, color);
    };

    double rx2 = static_cast<double>(rx) * static_cast<double>(rx);
    double ry2 = static_cast<double>(ry) * static_cast<double>(ry);
    double twoRx2 = 2.0 * rx2;
    double twoRy2 = 2.0 * ry2;

    int x = 0;
    int y = ry;
    double px = 0.0;
    double py = twoRx2 * y;

    // Region 1: |slope| < 1
    double p1 = ry2 - (rx2 * ry) + (0.25 * rx2);
    plot4(x, y);
    while (px < py) {
        ++x;
        px += twoRy2;
        if (p1 < 0.0) {
            p1 += ry2 + px;
        } else {
            --y;
            py -= twoRx2;
            p1 += ry2 + px - py;
        }
        plot4(x, y);
    }

    // Region 2: |slope| >= 1
    double p2 = ry2 * (x + 0.5) * (x + 0.5) +
                rx2 * (y - 1.0) * (y - 1.0) -
                rx2 * ry2;
    while (y > 0) {
        --y;
        py -= twoRx2;
        if (p2 > 0.0) {
            p2 += rx2 - py;
        } else {
            ++x;
            px += twoRy2;
            p2 += rx2 - py + px;
        }
        plot4(x, y);
    }
}

} // namespace fp2d
