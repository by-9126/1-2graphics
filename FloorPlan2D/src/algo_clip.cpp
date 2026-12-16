#include "algo_clip.h"

#include <cmath>

namespace fp2d {

int computeOutCode(double x, double y, const ClipWindow& win) {
    int code = CS_INSIDE;
    if (x < static_cast<double>(win.xmin)) {
        code |= CS_LEFT;
    } else if (x > static_cast<double>(win.xmax)) {
        code |= CS_RIGHT;
    }
    if (y < static_cast<double>(win.ymin)) {
        code |= CS_BOTTOM;
    } else if (y > static_cast<double>(win.ymax)) {
        code |= CS_TOP;
    }
    return code;
}

bool clipCohenSutherland(double x1, double y1, double x2, double y2,
                         const ClipWindow& win,
                         double& cx1, double& cy1, double& cx2, double& cy2) {
    double xmin = static_cast<double>(win.xmin);
    double xmax = static_cast<double>(win.xmax);
    double ymin = static_cast<double>(win.ymin);
    double ymax = static_cast<double>(win.ymax);

    int outcode1 = computeOutCode(x1, y1, win);
    int outcode2 = computeOutCode(x2, y2, win);
    bool accept = false;

    while (true) {
        if ((outcode1 | outcode2) == 0) {
            // Both endpoints inside -> trivial accept
            accept = true;
            break;
        } else if ((outcode1 & outcode2) != 0) {
            // Both endpoints share an outside region -> trivial reject
            break;
        } else {
            // At least one endpoint is outside; pick it
            int outcodeOut = (outcode1 != 0) ? outcode1 : outcode2;
            double x = 0.0;
            double y = 0.0;
            double dx = x2 - x1;
            double dy = y2 - y1;

            if (outcodeOut & CS_TOP) {
                x = (std::fabs(dy) > 1e-9) ? (x1 + dx * (ymax - y1) / dy) : x1;
                y = ymax;
            } else if (outcodeOut & CS_BOTTOM) {
                x = (std::fabs(dy) > 1e-9) ? (x1 + dx * (ymin - y1) / dy) : x1;
                y = ymin;
            } else if (outcodeOut & CS_RIGHT) {
                y = (std::fabs(dx) > 1e-9) ? (y1 + dy * (xmax - x1) / dx) : y1;
                x = xmax;
            } else if (outcodeOut & CS_LEFT) {
                y = (std::fabs(dx) > 1e-9) ? (y1 + dy * (xmin - x1) / dx) : y1;
                x = xmin;
            }

            if (outcodeOut == outcode1) {
                x1 = x;
                y1 = y;
                outcode1 = computeOutCode(x1, y1, win);
            } else {
                x2 = x;
                y2 = y;
                outcode2 = computeOutCode(x2, y2, win);
            }
        }
    }

    if (accept) {
        cx1 = x1;
        cy1 = y1;
        cx2 = x2;
        cy2 = y2;
    }
    return accept;
}

bool clipCohenSutherland(const Point2D& p1, const Point2D& p2,
                         const ClipWindow& win,
                         Point2D& outP1, Point2D& outP2) {
    return clipCohenSutherland(p1.x, p1.y, p2.x, p2.y, win,
                               outP1.x, outP1.y, outP2.x, outP2.y);
}

bool isPointInClipWindow(double x, double y, const ClipWindow& win) {
    return computeOutCode(x, y, win) == CS_INSIDE;
}

} // namespace fp2d
