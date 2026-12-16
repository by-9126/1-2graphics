#include "algo_fill.h"

#include <queue>
#include <stack>
#include <utility>

namespace fp2d {

FillResult floodFillQueue(Canvas& canvas, int seedX, int seedY, const Color& fillColor) {
    FillResult result;
    if (!canvas.isInsideCanvasRegion(seedX, seedY)) {
        return result;
    }

    Color targetColor = canvas.getPixel(seedX, seedY);
    if (targetColor == fillColor) {
        return result;
    }

    Rect region = canvas.getCanvasRegion();
    int minX = region.x;
    int maxX = region.x + region.w - 1;
    int minY = region.y;
    int maxY = region.y + region.h - 1;

    std::queue<std::pair<int, int> > q;
    canvas.setPixel(seedX, seedY, fillColor);
    q.push(std::make_pair(seedX, seedY));
    ++result.pixelsFilled;

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    while (!q.empty()) {
        std::pair<int, int> cur = q.front();
        q.pop();

        int cx = cur.first;
        int cy = cur.second;
        if (cx == minX || cx == maxX || cy == minY || cy == maxY) {
            result.hitCanvasEdge = true;
        }

        for (int i = 0; i < 4; ++i) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx < minX || nx > maxX || ny < minY || ny > maxY) {
                continue;
            }
            if (canvas.getPixel(nx, ny) == targetColor) {
                canvas.setPixel(nx, ny, fillColor);
                q.push(std::make_pair(nx, ny));
                ++result.pixelsFilled;
            }
        }
    }

    return result;
}

FillResult boundaryFillStack(Canvas& canvas, int seedX, int seedY,
                             const Color& fillColor, const Color& boundaryColor) {
    FillResult result;
    if (!canvas.isInsideCanvasRegion(seedX, seedY)) {
        return result;
    }

    Color startColor = canvas.getPixel(seedX, seedY);
    if (startColor == boundaryColor || startColor == fillColor) {
        return result;
    }

    Rect region = canvas.getCanvasRegion();
    int minX = region.x;
    int maxX = region.x + region.w - 1;
    int minY = region.y;
    int maxY = region.y + region.h - 1;

    std::stack<std::pair<int, int> > st;
    canvas.setPixel(seedX, seedY, fillColor);
    st.push(std::make_pair(seedX, seedY));
    ++result.pixelsFilled;

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    while (!st.empty()) {
        std::pair<int, int> cur = st.top();
        st.pop();

        int cx = cur.first;
        int cy = cur.second;
        if (cx == minX || cx == maxX || cy == minY || cy == maxY) {
            result.hitCanvasEdge = true;
        }

        for (int i = 0; i < 4; ++i) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx < minX || nx > maxX || ny < minY || ny > maxY) {
                continue;
            }
            Color c = canvas.getPixel(nx, ny);
            if (c != boundaryColor && c != fillColor) {
                canvas.setPixel(nx, ny, fillColor);
                st.push(std::make_pair(nx, ny));
                ++result.pixelsFilled;
            }
        }
    }

    return result;
}

} // namespace fp2d
