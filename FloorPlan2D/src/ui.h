#ifndef FLOORPLAN2D_UI_H
#define FLOORPLAN2D_UI_H

#include "types.h"
#include <string>
#include <vector>

namespace fp2d {

enum UIButtonId {
    BTN_NONE = 0,
    // Topbar buttons
    BTN_UNDO,
    BTN_REDO,
    BTN_GRID,
    BTN_CLIP,
    BTN_SAVE,
    BTN_LOAD,
    BTN_RESET,
    // Bottom toolbar buttons
    BTN_ROOM,
    BTN_WALL,
    BTN_DOOR,
    BTN_WINDOW,
    BTN_CLOSET,
    BTN_DIMENSION,
    BTN_FILL,
    BTN_SELECT
};

struct UIButton {
    UIButtonId id;
    std::string label;
    Rect bounds;
    bool isToggle;
    Color accentColor;

    UIButton()
        : id(BTN_NONE), label(""), bounds(), isToggle(false), accentColor(Colors::WINDOW_BLUE) {}

    UIButton(UIButtonId btnId, const std::string& text, const Rect& rect,
             bool toggle = false, Color accent = Colors::WINDOW_BLUE)
        : id(btnId), label(text), bounds(rect), isToggle(toggle), accentColor(accent) {}
};

struct ColorSwatch {
    Color color;
    std::string name;
    Rect bounds;

    ColorSwatch() : color(Colors::ROOM_CREAM), name(""), bounds() {}
    ColorSwatch(const Color& c, const std::string& n, const Rect& r)
        : color(c), name(n), bounds(r) {}
};

// Core Day 1 UI utility functions
bool isPointInRect(int px, int py, const Rect& rect);
void drawText(float x, float y, const std::string& text, const Color& color, void* font = NULL);
void drawRectFilledGL(const Rect& rect, const Color& color);
void drawRectBorderGL(const Rect& rect, const Color& color, float lineWidth = 1.0f);
void drawButton(const UIButton& btn, bool isActive, bool isHovered);

class UIManager {
public:
    UIManager();

    // Compute pixel layout for Topbar and Bottom Toolbar based on window size
    void layout(int windowWidth, int windowHeight);

    // Render Topbar, Bottom Toolbar, and HUD status info using OpenGL 2D ortho
    void render(const AppState& state, int windowWidth, int windowHeight) const;

    // Update hover state on passive motion; returns true if hover changed
    bool updateHover(int canvasX, int canvasY);

    // Handle left click on UI; returns true if click was consumed by UI
    bool handleClick(int canvasX, int canvasY, AppState& state, UIButtonId& outClickedId);

    // Check whether a point falls inside Topbar or Bottom Toolbar
    bool isPointInUI(int canvasX, int canvasY, int windowHeight) const;

private:
    bool isButtonActive(const UIButton& btn, const AppState& state) const;
    std::string getToolName(ToolMode tool) const;
    std::string getFurnitureName(FurnitureType type) const;
    std::string getShortcutHint(const AppState& state) const;

    std::vector<UIButton> m_topButtons;
    std::vector<UIButton> m_bottomButtons;
    std::vector<ColorSwatch> m_paletteSwatches;
    UIButtonId m_hoveredId;
    int m_hoveredSwatchIndex;
};

} // namespace fp2d

#endif // FLOORPLAN2D_UI_H
