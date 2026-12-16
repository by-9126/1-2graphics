#include "canvas.h"

#include <GL/glut.h>
#include <algorithm>

namespace fp2d {

Canvas::Canvas()
    : m_width(0), m_height(0) {}

Canvas::Canvas(int width, int height)
    : m_width(0), m_height(0) {
    init(width, height);
}

void Canvas::init(int width, int height) {
    m_width = std::max(1, width);
    m_height = std::max(1, height);
    m_buffer.assign(static_cast<size_t>(m_width) * static_cast<size_t>(m_height), Colors::CANVAS_BG);
}

void Canvas::resize(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;
    }
    if (width == m_width && height == m_height) {
        return;
    }
    init(width, height);
}

Rect Canvas::getCanvasRegion() const {
    int regionHeight = m_height - TOPBAR_HEIGHT - BOTTOMBAR_HEIGHT;
    if (regionHeight < 0) {
        regionHeight = 0;
    }
    return Rect(0, BOTTOMBAR_HEIGHT, m_width, regionHeight);
}

bool Canvas::isInsideWindow(int x, int y) const {
    return x >= 0 && x < m_width && y >= 0 && y < m_height;
}

bool Canvas::isInsideCanvasRegion(int x, int y) const {
    Rect r = getCanvasRegion();
    return x >= r.x && x < (r.x + r.w) && y >= r.y && y < (r.y + r.h);
}

void Canvas::clearCanvas(const Color& bgColor) {
    std::fill(m_buffer.begin(), m_buffer.end(), bgColor);
}

void Canvas::setPixel(int x, int y, const Color& color) {
    if (!isInsideWindow(x, y)) {
        return;
    }
    m_buffer[static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)] = color;
}

void Canvas::setPixelClipped(int x, int y, const Color& color) {
    if (!isInsideCanvasRegion(x, y)) {
        return;
    }
    m_buffer[static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)] = color;
}

Color Canvas::getPixel(int x, int y) const {
    if (!isInsideWindow(x, y)) {
        return Colors::WHITE;
    }
    return m_buffer[static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)];
}

void Canvas::drawGrid(int gridSize, const Color& minorColor, const Color& majorColor,
                      bool onlyOnBg, const Color& bgColor) {
    if (gridSize <= 1) {
        return;
    }
    Rect region = getCanvasRegion();
    int majorStep = gridSize * 5; // Every 5th line (e.g. 5m) is emphasized

    int xEnd = region.x + region.w;
    int yEnd = region.y + region.h;

    // Vertical grid lines
    for (int x = region.x; x < xEnd; x += gridSize) {
        bool isMajor = ((x - region.x) % majorStep == 0);
        const Color& col = isMajor ? majorColor : minorColor;
        for (int y = region.y; y < yEnd; ++y) {
            if (!onlyOnBg || getPixel(x, y) == bgColor) {
                setPixel(x, y, col);
            }
        }
    }

    // Horizontal grid lines
    for (int y = region.y; y < yEnd; y += gridSize) {
        bool isMajor = ((y - region.y) % majorStep == 0);
        const Color& col = isMajor ? majorColor : minorColor;
        for (int x = region.x; x < xEnd; ++x) {
            if (!onlyOnBg || getPixel(x, y) == bgColor) {
                setPixel(x, y, col);
            }
        }
    }
}

void Canvas::drawCrosshair(int cx, int cy, int halfSize, const Color& color) {
    for (int dx = -halfSize; dx <= halfSize; ++dx) {
        setPixelClipped(cx + dx, cy, color);
    }
    for (int dy = -halfSize; dy <= halfSize; ++dy) {
        setPixelClipped(cx, cy + dy, color);
    }
}

void Canvas::maskOutsideRect(const Rect& keepRect, const Color& bgColor) {
    Rect region = getCanvasRegion();
    int rMinX = region.x;
    int rMaxX = region.x + region.w;
    int rMinY = region.y;
    int rMaxY = region.y + region.h;

    int kMinX = keepRect.x;
    int kMaxX = keepRect.x + keepRect.w;
    int kMinY = keepRect.y;
    int kMaxY = keepRect.y + keepRect.h;

    for (int y = rMinY; y < rMaxY; ++y) {
        size_t rowOffset = static_cast<size_t>(y) * static_cast<size_t>(m_width);
        if (y < kMinY || y > kMaxY) {
            for (int x = rMinX; x < rMaxX; ++x) {
                m_buffer[rowOffset + static_cast<size_t>(x)] = bgColor;
            }
        } else {
            for (int x = rMinX; x < std::min(kMinX, rMaxX); ++x) {
                m_buffer[rowOffset + static_cast<size_t>(x)] = bgColor;
            }
            for (int x = std::max(kMaxX + 1, rMinX); x < rMaxX; ++x) {
                m_buffer[rowOffset + static_cast<size_t>(x)] = bgColor;
            }
        }
    }
}

void Canvas::render() const {
    if (m_buffer.empty()) {
        return;
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glRasterPos2i(0, 0);
    glDrawPixels(m_width, m_height, GL_RGB, GL_UNSIGNED_BYTE, &m_buffer[0]);
}

} // namespace fp2d
