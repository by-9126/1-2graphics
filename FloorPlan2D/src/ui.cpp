#include "ui.h"

#include <GL/glut.h>
#include <cstdio>

namespace fp2d {

namespace {
    const Color UI_BAR_BG      ( 15,  23,  42); // Slate 900
    const Color UI_BAR_BORDER  ( 51,  65,  85); // Slate 700
    const Color UI_BTN_NORMAL  ( 30,  41,  59); // Slate 800
    const Color UI_BTN_HOVER   ( 51,  65,  85); // Slate 700
    const Color UI_BTN_BORDER  ( 71,  85, 105); // Slate 600
    const Color UI_TEXT_LIGHT  (241, 245, 249); // Slate 100
    const Color UI_TEXT_MUTED  (148, 163, 184); // Slate 400
    const Color UI_ACCENT_BLUE ( 37,  99, 235);
    const Color UI_ACCENT_GREEN( 16, 185, 129);
    const Color UI_ACCENT_RED  (220,  38,  38);
    const Color UI_ACCENT_AMBER(217, 119,   6);

    void setGLColor(const Color& c) {
        glColor3ub(c.r, c.g, c.b);
    }

    int measureTextWidth(const std::string& text, void* font) {
        int width = 0;
        for (size_t i = 0; i < text.size(); ++i) {
            width += glutBitmapWidth(font, static_cast<unsigned char>(text[i]));
        }
        return width;
    }
}

bool isPointInRect(int px, int py, const Rect& rect) {
    return px >= rect.x && px <= (rect.x + rect.w) &&
           py >= rect.y && py <= (rect.y + rect.h);
}

void drawText(float x, float y, const std::string& text, const Color& color, void* font) {
    void* activeFont = (font != NULL) ? font : GLUT_BITMAP_HELVETICA_12;
    setGLColor(color);
    glRasterPos2f(x, y);
    for (size_t i = 0; i < text.size(); ++i) {
        glutBitmapCharacter(activeFont, static_cast<unsigned char>(text[i]));
    }
}

void drawRectFilledGL(const Rect& rect, const Color& color) {
    setGLColor(color);
    glBegin(GL_QUADS);
        glVertex2i(rect.x, rect.y);
        glVertex2i(rect.x + rect.w, rect.y);
        glVertex2i(rect.x + rect.w, rect.y + rect.h);
        glVertex2i(rect.x, rect.y + rect.h);
    glEnd();
}

void drawRectBorderGL(const Rect& rect, const Color& color, float lineWidth) {
    setGLColor(color);
    glLineWidth(lineWidth);
    glBegin(GL_LINE_LOOP);
        glVertex2i(rect.x, rect.y);
        glVertex2i(rect.x + rect.w, rect.y);
        glVertex2i(rect.x + rect.w, rect.y + rect.h);
        glVertex2i(rect.x, rect.y + rect.h);
    glEnd();
    glLineWidth(1.0f);
}

void drawButton(const UIButton& btn, bool isActive, bool isHovered) {
    Color bg = UI_BTN_NORMAL;
    Color border = UI_BTN_BORDER;

    if (isActive) {
        bg = btn.accentColor;
        border = UI_TEXT_LIGHT;
    } else if (isHovered) {
        bg = UI_BTN_HOVER;
        border = btn.accentColor;
    }

    drawRectFilledGL(btn.bounds, bg);
    drawRectBorderGL(btn.bounds, border, isActive ? 2.0f : 1.0f);

    // Subtle top highlight bar for active buttons
    if (isActive) {
        Rect topAccent(btn.bounds.x + 2, btn.bounds.y + btn.bounds.h - 4, btn.bounds.w - 4, 3);
        drawRectFilledGL(topAccent, UI_TEXT_LIGHT);
    }

    void* font = GLUT_BITMAP_HELVETICA_12;
    int textW = measureTextWidth(btn.label, font);
    float textX = static_cast<float>(btn.bounds.x + (btn.bounds.w - textW) / 2);
    float textY = static_cast<float>(btn.bounds.y + (btn.bounds.h - 10) / 2);
    drawText(textX, textY, btn.label, UI_TEXT_LIGHT, font);
}

UIManager::UIManager()
    : m_testPanelOpen(false), m_hasReport(false), m_hoveredId(BTN_NONE), m_hoveredSwatchIndex(-1) {
    layout(WINDOW_WIDTH, WINDOW_HEIGHT);
}

void UIManager::layout(int windowWidth, int windowHeight) {
    m_topButtons.clear();
    m_bottomButtons.clear();
    m_testPanelButtons.clear();
    m_paletteSwatches.clear();

    // --- Topbar Layout: y in [windowHeight - TOPBAR_HEIGHT, windowHeight] ---
    int topY = windowHeight - TOPBAR_HEIGHT + 10;
    int topBtnH = TOPBAR_HEIGHT - 20; // 32px
    int topBtnW = 60;
    int gap = 6;

    int startX = 160;
    m_topButtons.push_back(UIButton(BTN_UNDO,  "Undo",  Rect(startX + (topBtnW + gap) * 0, topY, topBtnW, topBtnH), false, UI_ACCENT_BLUE));
    m_topButtons.push_back(UIButton(BTN_REDO,  "Redo",  Rect(startX + (topBtnW + gap) * 1, topY, topBtnW, topBtnH), false, UI_ACCENT_BLUE));
    m_topButtons.push_back(UIButton(BTN_GRID,  "Grid",  Rect(startX + (topBtnW + gap) * 2, topY, topBtnW, topBtnH), true,  UI_ACCENT_GREEN));
    m_topButtons.push_back(UIButton(BTN_CLIP,  "Clip",  Rect(startX + (topBtnW + gap) * 3, topY, topBtnW, topBtnH), true,  UI_ACCENT_AMBER));
    m_topButtons.push_back(UIButton(BTN_SAVE,  "Save",  Rect(startX + (topBtnW + gap) * 4, topY, topBtnW, topBtnH), false, UI_ACCENT_GREEN));
    m_topButtons.push_back(UIButton(BTN_LOAD,  "Load",  Rect(startX + (topBtnW + gap) * 5, topY, topBtnW, topBtnH), false, UI_ACCENT_BLUE));
    m_topButtons.push_back(UIButton(BTN_TESTS, "Tests", Rect(startX + (topBtnW + gap) * 6, topY, topBtnW, topBtnH), true,  Color(124, 58, 237)));
    m_topButtons.push_back(UIButton(BTN_RESET, "Reset", Rect(startX + (topBtnW + gap) * 7, topY, topBtnW, topBtnH), false, UI_ACCENT_RED));

    // --- Built-in Test Runner Panel Layout (right side overlay inside Canvas) ---
    int panelW = 440;
    int panelH = 540;
    int panelX = windowWidth - panelW - 16;
    int panelY = windowHeight - TOPBAR_HEIGHT - panelH - 12;
    if (panelY < BOTTOMBAR_HEIGHT + 30) {
        panelY = BOTTOMBAR_HEIGHT + 30;
        panelH = windowHeight - TOPBAR_HEIGHT - panelY - 12;
    }
    m_testPanelRect = Rect(panelX, panelY, panelW, panelH);

    // Close button [X] top-right of panel
    m_testPanelButtons.push_back(UIButton(BTN_TEST_CLOSE, "X",
        Rect(panelX + panelW - 34, panelY + panelH - 32, 24, 24), false, UI_ACCENT_RED));

    // 4 test option buttons in a row below header
    int tbY = panelY + panelH - 74;
    int tbH = 30;
    int tbGap = 8;
    int tbW = (panelW - 24 - 3 * tbGap) / 4; // 98px each
    int tbX = panelX + 12;
    m_testPanelButtons.push_back(UIButton(BTN_TEST_TRANSFORM, "Transform", Rect(tbX + (tbW + tbGap) * 0, tbY, tbW, tbH), false, UI_ACCENT_BLUE));
    m_testPanelButtons.push_back(UIButton(BTN_TEST_CLIP_IO,   "Clip & IO", Rect(tbX + (tbW + tbGap) * 1, tbY, tbW, tbH), false, UI_ACCENT_AMBER));
    m_testPanelButtons.push_back(UIButton(BTN_TEST_QA_ALL,    "QA All",    Rect(tbX + (tbW + tbGap) * 2, tbY, tbW, tbH), false, UI_ACCENT_GREEN));
    m_testPanelButtons.push_back(UIButton(BTN_TEST_RUN_ALL,   "Run All",   Rect(tbX + (tbW + tbGap) * 3, tbY, tbW, tbH), false, Color(124, 58, 237)));

    // --- Bottom Toolbar Layout: y in [0, BOTTOMBAR_HEIGHT] ---
    int botY = 12;
    int botBtnH = BOTTOMBAR_HEIGHT - 24; // 40px
    int botBtnW = 88;
    int botGap = 8;
    int botStartX = 20;

    m_bottomButtons.push_back(UIButton(BTN_ROOM,      "Room",        Rect(botStartX + (botBtnW + botGap) * 0, botY, botBtnW, botBtnH), true, UI_ACCENT_BLUE));
    m_bottomButtons.push_back(UIButton(BTN_WALL,      "Draw wall",   Rect(botStartX + (botBtnW + botGap) * 1, botY, botBtnW, botBtnH), true, UI_ACCENT_BLUE));
    m_bottomButtons.push_back(UIButton(BTN_DOOR,      "Door",        Rect(botStartX + (botBtnW + botGap) * 2, botY, botBtnW, botBtnH), true, Colors::DOOR_ORANGE));
    m_bottomButtons.push_back(UIButton(BTN_WINDOW,    "Window",      Rect(botStartX + (botBtnW + botGap) * 3, botY, botBtnW, botBtnH), true, Colors::WINDOW_BLUE));
    m_bottomButtons.push_back(UIButton(BTN_CLOSET,    "Closet",      Rect(botStartX + (botBtnW + botGap) * 4, botY, botBtnW, botBtnH), true, Colors::FURNITURE));
    m_bottomButtons.push_back(UIButton(BTN_DIMENSION, "Dimension",   Rect(botStartX + (botBtnW + botGap) * 5, botY, botBtnW, botBtnH), true, UI_ACCENT_GREEN));
    m_bottomButtons.push_back(UIButton(BTN_FILL,      "Fill",        Rect(botStartX + (botBtnW + botGap) * 6, botY, botBtnW, botBtnH), true, UI_ACCENT_AMBER));
    m_bottomButtons.push_back(UIButton(BTN_SELECT,    "Select wall", Rect(botStartX + (botBtnW + botGap) * 7, botY, botBtnW, botBtnH), true, UI_ACCENT_GREEN));

    // --- Pastel Color Palette on right side of Bottom Toolbar (6 room colors) ---
    int swatchSize = 28;
    int swatchGap  = 8;
    int numSwatches = 6;
    int paletteW = numSwatches * swatchSize + (numSwatches - 1) * swatchGap;
    int palStartX = windowWidth - paletteW - 20;
    int palY = (BOTTOMBAR_HEIGHT - swatchSize) / 2;

    const Color palColors[6] = {
        Colors::ROOM_BLUE,
        Colors::ROOM_CREAM,
        Colors::ROOM_GREEN,
        Colors::ROOM_PINK,
        Colors::ROOM_PURPLE,
        Colors::ROOM_GRAY
    };
    const char* palNames[6] = {
        "Living (Blue)",
        "Bedroom (Cream)",
        "Kitchen (Green)",
        "WC (Pink)",
        "Study (Purple)",
        "Balcony (Gray)"
    };
    for (int i = 0; i < numSwatches; ++i) {
        Rect r(palStartX + i * (swatchSize + swatchGap), palY, swatchSize, swatchSize);
        m_paletteSwatches.push_back(ColorSwatch(palColors[i], palNames[i], r));
    }
}

bool UIManager::isButtonActive(const UIButton& btn, const AppState& state) const {
    switch (btn.id) {
        case BTN_GRID:      return state.showGrid;
        case BTN_CLIP:      return state.clipWindow.enabled;
        case BTN_TESTS:     return m_testPanelOpen;
        case BTN_DIMENSION: return state.showDimensions;
        case BTN_ROOM:      return state.activeTool == TOOL_ROOM;
        case BTN_WALL:      return state.activeTool == TOOL_WALL;
        case BTN_DOOR:      return state.activeTool == TOOL_DOOR;
        case BTN_WINDOW:    return state.activeTool == TOOL_WINDOW;
        case BTN_CLOSET:    return state.activeTool == TOOL_CLOSET;
        case BTN_FILL:      return state.activeTool == TOOL_FILL;
        case BTN_SELECT:    return state.activeTool == TOOL_SELECT;
        default:            return false;
    }
}

std::string UIManager::getToolName(ToolMode tool) const {
    switch (tool) {
        case TOOL_SELECT:    return "Select";
        case TOOL_ROOM:      return "Room";
        case TOOL_WALL:      return "Wall";
        case TOOL_DOOR:      return "Door";
        case TOOL_WINDOW:    return "Window";
        case TOOL_CLOSET:    return "Closet";
        case TOOL_FILL:      return "Fill";
        case TOOL_CLIP_EDIT: return "Clip Window";
        default:             return "Unknown";
    }
}

std::string UIManager::getFurnitureName(FurnitureType type) const {
    switch (type) {
        case FURN_CLOSET:        return "Closet";
        case FURN_ROUND_TABLE:   return "Round Table";
        case FURN_ELLIPSE_TABLE: return "Oval Table";
        case FURN_SINK:          return "Sink";
        default:                 return "Furniture";
    }
}

std::string UIManager::getShortcutHint(const AppState& state) const {
    if (state.selectedType != SEL_NONE) {
        return "Drag/Arrows: Move | Q/E: Rotate | +/-: Scale | F: Flip | Del: Delete | Z/Y: Undo/Redo";
    }
    switch (state.activeTool) {
        case TOOL_ROOM:      return "Drag to draw 4-wall room | D: Dimension | M: Sample | Z/Y: Undo/Redo";
        case TOOL_WALL:      return "Drag or click 2 points to draw wall | Right-click: Cancel | G: Grid | S: Snap";
        case TOOL_DOOR:      return "Click near a wall to snap Door + Midpoint arc | Select + F to flip swing";
        case TOOL_WINDOW:    return "Click near a wall to snap Blue Window | D: Dimension | C: Clip";
        case TOOL_CLOSET:    return "Click to place | Tab/Right-click: Closet / Round Table / Oval Table";
        case TOOL_FILL:      return "Pick a pastel color on Palette, then click inside a closed room (Flood Fill BFS)";
        case TOOL_SELECT:    return "Click any Wall/Door/Window/Furniture to select & transform (Q/E, +/-, F, Del)";
        case TOOL_CLIP_EDIT: return "Drag rectangle for Clipping Window | H: Toggle Ghost | C: Clip OFF";
        default:             return "1-7: Tools | G: Grid | C: Clip | D: Dimension | M: Sample | P: Save | L: Load";
    }
}

void UIManager::render(const AppState& state, int windowWidth, int windowHeight) const {
    // Topbar background & bottom border
    Rect topBar(0, windowHeight - TOPBAR_HEIGHT, windowWidth, TOPBAR_HEIGHT);
    drawRectFilledGL(topBar, UI_BAR_BG);
    drawRectBorderGL(Rect(0, windowHeight - TOPBAR_HEIGHT, windowWidth, 1), UI_BAR_BORDER);

    // App Title on left of Topbar
    drawText(18.0f, static_cast<float>(windowHeight - TOPBAR_HEIGHT + 21),
             "FloorPlan 2D", UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_18);

    // Render Topbar buttons
    for (size_t i = 0; i < m_topButtons.size(); ++i) {
        const UIButton& btn = m_topButtons[i];
        drawButton(btn, isButtonActive(btn, state), btn.id == m_hoveredId);
    }

    // Live coordinates & status on right side of Topbar
    char hudBuf[200];
    std::string toolLabel = getToolName(state.activeTool);
    if (state.activeTool == TOOL_CLOSET) {
        toolLabel += " (" + getFurnitureName(state.activeFurnitureType) + ", Tab)";
    }
    if (state.cursorInCanvas) {
        std::snprintf(hudBuf, sizeof(hudBuf),
                      "Tool: %s | Pos: (%d,%d) | Snap: (%d,%d)",
                      toolLabel.c_str(),
                      static_cast<int>(state.cursorCanvasPos.x),
                      static_cast<int>(state.cursorCanvasPos.y),
                      static_cast<int>(state.cursorSnappedPos.x),
                      static_cast<int>(state.cursorSnappedPos.y));
    } else {
        std::snprintf(hudBuf, sizeof(hudBuf),
                      "Tool: %s | %s",
                      toolLabel.c_str(),
                      state.statusMessage.c_str());
    }
    int hudW = measureTextWidth(hudBuf, GLUT_BITMAP_HELVETICA_12);
    float hudX = static_cast<float>(windowWidth - hudW - 16);
    if (hudX < 706.0f) {
        hudX = 706.0f;
    }
    drawText(hudX, static_cast<float>(windowHeight - TOPBAR_HEIGHT + 21),
             hudBuf, UI_TEXT_MUTED, GLUT_BITMAP_HELVETICA_12);

    // Slim Status Bar right above Bottom Toolbar
    Rect statusBar(0, BOTTOMBAR_HEIGHT, windowWidth, 22);
    drawRectFilledGL(statusBar, Color(241, 245, 249));
    drawRectBorderGL(Rect(0, BOTTOMBAR_HEIGHT + 21, windowWidth, 1), Color(203, 213, 225));
    drawText(14.0f, static_cast<float>(BOTTOMBAR_HEIGHT + 6),
             state.statusMessage, Colors::BLACK, GLUT_BITMAP_HELVETICA_10);

    std::string hint = getShortcutHint(state);
    int hintW = measureTextWidth(hint, GLUT_BITMAP_HELVETICA_10);
    float hintX = static_cast<float>(windowWidth - hintW - 14);
    if (hintX > 420.0f) {
        drawText(hintX, static_cast<float>(BOTTOMBAR_HEIGHT + 6),
                 hint, Color(71, 85, 105), GLUT_BITMAP_HELVETICA_10);
    }

    // Bottom Toolbar background & top border
    Rect bottomBar(0, 0, windowWidth, BOTTOMBAR_HEIGHT);
    drawRectFilledGL(bottomBar, UI_BAR_BG);
    drawRectBorderGL(Rect(0, BOTTOMBAR_HEIGHT - 1, windowWidth, 1), UI_BAR_BORDER);

    // Render Bottom Toolbar buttons
    for (size_t i = 0; i < m_bottomButtons.size(); ++i) {
        const UIButton& btn = m_bottomButtons[i];
        drawButton(btn, isButtonActive(btn, state), btn.id == m_hoveredId);
    }

    // Render Pastel Color Palette Swatches
    if (!m_paletteSwatches.empty()) {
        int labelX = m_paletteSwatches[0].bounds.x - 52;
        drawText(static_cast<float>(labelX), 26.0f, "Palette:", UI_TEXT_MUTED, GLUT_BITMAP_HELVETICA_12);
        for (size_t i = 0; i < m_paletteSwatches.size(); ++i) {
            const ColorSwatch& sw = m_paletteSwatches[i];
            bool isSelected = (state.activeFillColor == sw.color);
            bool isHovered  = (static_cast<int>(i) == m_hoveredSwatchIndex);
            drawRectFilledGL(sw.bounds, sw.color);
            if (isSelected) {
                drawRectBorderGL(sw.bounds, UI_TEXT_LIGHT, 2.5f);
            } else if (isHovered) {
                drawRectBorderGL(sw.bounds, UI_ACCENT_BLUE, 2.0f);
            } else {
                drawRectBorderGL(sw.bounds, UI_BTN_BORDER, 1.0f);
            }
        }
    }

    // Render floating Test Runner Panel if open
    if (m_testPanelOpen) {
        renderTestPanel();
    }
}

void UIManager::renderTestPanel() const {
    // Panel background & border
    drawRectFilledGL(m_testPanelRect, Color(15, 23, 42));
    drawRectBorderGL(m_testPanelRect, Color(124, 58, 237), 2.0f);

    // Header strip
    Rect header(m_testPanelRect.x, m_testPanelRect.y + m_testPanelRect.h - 38, m_testPanelRect.w, 38);
    drawRectFilledGL(header, Color(30, 41, 59));
    drawText(static_cast<float>(m_testPanelRect.x + 14),
             static_cast<float>(m_testPanelRect.y + m_testPanelRect.h - 24),
             "Built-in Test Runner (Transform / Clip&IO / QA)",
             UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_12);

    // Panel buttons
    for (size_t i = 0; i < m_testPanelButtons.size(); ++i) {
        const UIButton& btn = m_testPanelButtons[i];
        drawButton(btn, false, btn.id == m_hoveredId);
    }

    // Results box
    Rect body(m_testPanelRect.x + 12, m_testPanelRect.y + 44,
              m_testPanelRect.w - 24, m_testPanelRect.h - 128);
    drawRectFilledGL(body, Color(9, 14, 26));
    drawRectBorderGL(body, UI_BAR_BORDER, 1.0f);

    int cursorY = body.y + body.h - 18;
    if (!m_hasReport) {
        drawText(static_cast<float>(body.x + 12), static_cast<float>(cursorY),
                 "Click a test option above to run live verification:",
                 UI_TEXT_MUTED, GLUT_BITMAP_HELVETICA_12);
        drawText(static_cast<float>(body.x + 12), static_cast<float>(cursorY - 22),
                 "- Transform : 9 tests (3x3 2D Matrices)",
                 UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_10);
        drawText(static_cast<float>(body.x + 12), static_cast<float>(cursorY - 38),
                 "- Clip & IO : 5 tests (Cohen-Sutherland, Undo/Redo, Save/Load)",
                 UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_10);
        drawText(static_cast<float>(body.x + 12), static_cast<float>(cursorY - 54),
                 "- QA All    : 6 tests (Bresenham, Midpoint, Flood/Boundary Fill)",
                 UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_10);
        drawText(static_cast<float>(body.x + 12), static_cast<float>(cursorY - 70),
                 "- Run All   : Run all 20 automated tests together",
                 UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_10);
    } else {
        drawText(static_cast<float>(body.x + 10), static_cast<float>(cursorY),
                 "Suite: " + m_lastReport.suiteName,
                 Color(196, 181, 253), GLUT_BITMAP_HELVETICA_12);
        cursorY -= 20;

        for (size_t i = 0; i < m_lastReport.items.size(); ++i) {
            if (cursorY < body.y + 8) break;
            const TestCaseResult& tc = m_lastReport.items[i];
            Color badgeCol = tc.passed ? UI_ACCENT_GREEN : UI_ACCENT_RED;
            drawText(static_cast<float>(body.x + 10), static_cast<float>(cursorY),
                     tc.passed ? "[PASS]" : "[FAIL]", badgeCol, GLUT_BITMAP_HELVETICA_10);
            drawText(static_cast<float>(body.x + 54), static_cast<float>(cursorY),
                     tc.label, UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_10);
            cursorY -= 17;
        }
    }

    // Bottom summary bar
    Rect footer(m_testPanelRect.x + 12, m_testPanelRect.y + 10, m_testPanelRect.w - 24, 26);
    if (m_hasReport) {
        bool allPass = (m_lastReport.passedCount == m_lastReport.totalCount);
        drawRectFilledGL(footer, allPass ? Color(6, 78, 59) : Color(127, 29, 29));
        drawRectBorderGL(footer, allPass ? UI_ACCENT_GREEN : UI_ACCENT_RED, 1.0f);
        char sumBuf[96];
        std::snprintf(sumBuf, sizeof(sumBuf), "Result: %d / %d PASSED (%s)",
                      m_lastReport.passedCount, m_lastReport.totalCount,
                      allPass ? "ALL TESTS PASSED" : "SOME FAILED");
        drawText(static_cast<float>(footer.x + 12), static_cast<float>(footer.y + 8),
                 sumBuf, UI_TEXT_LIGHT, GLUT_BITMAP_HELVETICA_12);
    } else {
        drawRectFilledGL(footer, Color(30, 41, 59));
        drawText(static_cast<float>(footer.x + 12), static_cast<float>(footer.y + 8),
                 "Status: Ready (0 tests run yet)", UI_TEXT_MUTED, GLUT_BITMAP_HELVETICA_10);
    }
}

bool UIManager::updateHover(int canvasX, int canvasY) {
    UIButtonId newHover = BTN_NONE;
    int newSwatchHover = -1;

    for (size_t i = 0; i < m_topButtons.size(); ++i) {
        if (isPointInRect(canvasX, canvasY, m_topButtons[i].bounds)) {
            newHover = m_topButtons[i].id;
            break;
        }
    }
    if (newHover == BTN_NONE) {
        for (size_t i = 0; i < m_bottomButtons.size(); ++i) {
            if (isPointInRect(canvasX, canvasY, m_bottomButtons[i].bounds)) {
                newHover = m_bottomButtons[i].id;
                break;
            }
        }
    }
    if (newHover == BTN_NONE && m_testPanelOpen) {
        for (size_t i = 0; i < m_testPanelButtons.size(); ++i) {
            if (isPointInRect(canvasX, canvasY, m_testPanelButtons[i].bounds)) {
                newHover = m_testPanelButtons[i].id;
                break;
            }
        }
    }
    if (newHover == BTN_NONE) {
        for (size_t i = 0; i < m_paletteSwatches.size(); ++i) {
            if (isPointInRect(canvasX, canvasY, m_paletteSwatches[i].bounds)) {
                newSwatchHover = static_cast<int>(i);
                break;
            }
        }
    }

    bool changed = (newHover != m_hoveredId) || (newSwatchHover != m_hoveredSwatchIndex);
    m_hoveredId = newHover;
    m_hoveredSwatchIndex = newSwatchHover;
    return changed;
}

bool UIManager::isPointInUI(int canvasX, int canvasY, int windowHeight) const {
    if (m_testPanelOpen && isPointInRect(canvasX, canvasY, m_testPanelRect)) {
        return true;
    }
    return (canvasY < BOTTOMBAR_HEIGHT) || (canvasY >= windowHeight - TOPBAR_HEIGHT);
}

bool UIManager::handleClick(int canvasX, int canvasY, AppState& state, UIButtonId& outClickedId) {
    outClickedId = BTN_NONE;

    if (m_testPanelOpen) {
        for (size_t i = 0; i < m_testPanelButtons.size(); ++i) {
            if (isPointInRect(canvasX, canvasY, m_testPanelButtons[i].bounds)) {
                outClickedId = m_testPanelButtons[i].id;
                break;
            }
        }
        if (outClickedId == BTN_TEST_CLOSE) {
            m_testPanelOpen = false;
            state.statusMessage = "Closed Test Runner";
            return true;
        }
        if (outClickedId != BTN_NONE) {
            return true;
        }
        // Consume clicks inside the open Test Panel so canvas underneath is unaffected
        if (isPointInRect(canvasX, canvasY, m_testPanelRect)) {
            return true;
        }
    }

    for (size_t i = 0; i < m_topButtons.size(); ++i) {
        if (isPointInRect(canvasX, canvasY, m_topButtons[i].bounds)) {
            outClickedId = m_topButtons[i].id;
            break;
        }
    }
    if (outClickedId == BTN_NONE) {
        for (size_t i = 0; i < m_bottomButtons.size(); ++i) {
            if (isPointInRect(canvasX, canvasY, m_bottomButtons[i].bounds)) {
                outClickedId = m_bottomButtons[i].id;
                break;
            }
        }
    }

    if (outClickedId == BTN_NONE) {
        for (size_t i = 0; i < m_paletteSwatches.size(); ++i) {
            if (isPointInRect(canvasX, canvasY, m_paletteSwatches[i].bounds)) {
                state.activeFillColor = m_paletteSwatches[i].color;
                state.statusMessage = "Fill Color: " + m_paletteSwatches[i].name;
                return true;
            }
        }
        return false;
    }

    switch (outClickedId) {
        case BTN_UNDO:
        case BTN_REDO:
        case BTN_SAVE:
        case BTN_LOAD:
        case BTN_RESET:
            // Handled by main.cpp with HistoryManager / IO Manager
            break;
        case BTN_TESTS:
            m_testPanelOpen = !m_testPanelOpen;
            state.statusMessage = m_testPanelOpen ? "Opened Built-in Test Runner" : "Closed Test Runner";
            break;
        case BTN_GRID:
            state.showGrid = !state.showGrid;
            state.statusMessage = state.showGrid ? "Grid ON" : "Grid OFF";
            break;
        case BTN_CLIP:
            state.clipWindow.enabled = !state.clipWindow.enabled;
            state.statusMessage = state.clipWindow.enabled ? "Clipping Window ON (Drag red corners to resize)" : "Clipping Window OFF";
            break;
        case BTN_ROOM:
            state.activeTool = TOOL_ROOM;
            state.statusMessage = "Tool: Room";
            break;
        case BTN_WALL:
            state.activeTool = TOOL_WALL;
            state.statusMessage = "Tool: Wall";
            break;
        case BTN_DOOR:
            state.activeTool = TOOL_DOOR;
            state.statusMessage = "Tool: Door";
            break;
        case BTN_WINDOW:
            state.activeTool = TOOL_WINDOW;
            state.statusMessage = "Tool: Window";
            break;
        case BTN_CLOSET:
            state.activeTool = TOOL_CLOSET;
            state.statusMessage = "Tool: Closet";
            break;
        case BTN_DIMENSION:
            state.showDimensions = !state.showDimensions;
            state.statusMessage = state.showDimensions ? "Dimension ON" : "Dimension OFF";
            break;
        case BTN_FILL:
            state.activeTool = TOOL_FILL;
            state.statusMessage = "Tool: Fill";
            break;
        case BTN_SELECT:
            state.activeTool = TOOL_SELECT;
            state.statusMessage = "Tool: Select";
            break;
        default:
            break;
    }

    return true;
}

} // namespace fp2d
