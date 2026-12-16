#ifndef FLOORPLAN2D_CANVAS_H
#define FLOORPLAN2D_CANVAS_H

#include "types.h"
#include <vector>

namespace fp2d {

class Canvas {
public:
    Canvas();
    Canvas(int width, int height);

    void init(int width, int height);
    void resize(int width, int height);

    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }

    // Drawable canvas area (excludes Topbar and Bottom Toolbar)
    Rect getCanvasRegion() const;

    bool isInsideWindow(int x, int y) const;
    bool isInsideCanvasRegion(int x, int y) const;

    void clearCanvas(const Color& bgColor);
    void setPixel(int x, int y, const Color& color);
    void setPixelClipped(int x, int y, const Color& color);
    Color getPixel(int x, int y) const;

    void drawGrid(int gridSize, const Color& minorColor, const Color& majorColor,
                  bool onlyOnBg = false, const Color& bgColor = Colors::CANVAS_BG);
    void drawCrosshair(int cx, int cy, int halfSize, const Color& color);
    void maskOutsideRect(const Rect& keepRect, const Color& bgColor);

    // Flush the software PixelBuffer to OpenGL framebuffer via glDrawPixels
    void render() const;

    // Direct access if needed by Fill/Raster algorithms
    Pixel* data() { return m_buffer.empty() ? NULL : &m_buffer[0]; }
    const Pixel* data() const { return m_buffer.empty() ? NULL : &m_buffer[0]; }

private:
    int m_width;
    int m_height;
    std::vector<Pixel> m_buffer; // Row-major, y=0 at bottom, x=0 at left
};

} // namespace fp2d

#endif // FLOORPLAN2D_CANVAS_H
