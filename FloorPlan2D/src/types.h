#ifndef FLOORPLAN2D_TYPES_H
#define FLOORPLAN2D_TYPES_H

#include <string>
#include <vector>

namespace fp2d {

// ============================================================================
// Window & Layout Constants (Unified Coordinate System: bottom-left origin)
// ============================================================================
const int WINDOW_WIDTH      = 1200;
const int WINDOW_HEIGHT     = 800;
const int TOPBAR_HEIGHT     = 52;
const int BOTTOMBAR_HEIGHT  = 64;
const int DEFAULT_GRID_SIZE = 20; // 20px = 1.0m

// ============================================================================
// Basic Geometry & Color Types
// ============================================================================
struct Point2D {
    double x;
    double y;

    Point2D() : x(0.0), y(0.0) {}
    Point2D(double xVal, double yVal) : x(xVal), y(yVal) {}
};

struct Pixel {
    unsigned char r;
    unsigned char g;
    unsigned char b;

    Pixel() : r(255), g(255), b(255) {}
    Pixel(unsigned char red, unsigned char green, unsigned char blue)
        : r(red), g(green), b(blue) {}

    bool operator==(const Pixel& other) const {
        return r == other.r && g == other.g && b == other.b;
    }

    bool operator!=(const Pixel& other) const {
        return !(*this == other);
    }
};

// Alias Color to Pixel so Canvas and UI share the same RGB representation
typedef Pixel Color;

// Predefined Palette
namespace Colors {
    const Color WHITE        (255, 255, 255);
    const Color CANVAS_BG    (248, 250, 252);
    const Color GRID_MINOR   (228, 234, 240);
    const Color GRID_MAJOR   (203, 213, 225);
    const Color BLACK        ( 30,  41,  59);
    const Color WALL_DEFAULT ( 30,  41,  59);
    const Color DOOR_ORANGE  (234,  88,  12);
    const Color WINDOW_BLUE  ( 37,  99, 235);
    const Color FURNITURE    (100, 116, 139);
    const Color SELECT_HL    ( 16, 185, 129);
    const Color CLIP_BORDER  (220,  38,  38);

    // Room Pastel Fill Colors
    const Color ROOM_BLUE    (219, 234, 254);
    const Color ROOM_CREAM   (254, 243, 199);
    const Color ROOM_GREEN   (209, 250, 229);
    const Color ROOM_PINK    (252, 231, 243);
    const Color ROOM_PURPLE  (237, 233, 254);
    const Color ROOM_GRAY    (226, 232, 240);
}

struct Rect {
    int x; // bottom-left x
    int y; // bottom-left y
    int w;
    int h;

    Rect() : x(0), y(0), w(0), h(0) {}
    Rect(int xVal, int yVal, int wVal, int hVal)
        : x(xVal), y(yVal), w(wVal), h(hVal) {}
};

// ============================================================================
// Floor Plan Domain Entities
// ============================================================================
struct Wall {
    int id;
    Point2D p1;
    Point2D p2;
    int thickness;
    Color color;
    bool selected;

    Wall()
        : id(0), p1(), p2(), thickness(5), color(Colors::WALL_DEFAULT), selected(false) {}

    Wall(int idVal, Point2D a, Point2D b, int thick = 5, Color c = Colors::WALL_DEFAULT)
        : id(idVal), p1(a), p2(b), thickness(thick), color(c), selected(false) {}
};

struct Door {
    int id;
    int wallId;         // -1 if standalone
    Point2D hinge;      // pivot point of the door
    Point2D endPoint;   // closing point along the wall
    double radius;      // door leaf width
    double startAngle;  // degrees
    double endAngle;    // degrees
    int swingDir;       // +1 or -1 for reflection/flipping
    Color color;
    bool selected;

    Door()
        : id(0), wallId(-1), hinge(), endPoint(), radius(40.0),
          startAngle(0.0), endAngle(90.0), swingDir(1),
          color(Colors::DOOR_ORANGE), selected(false) {}
};

struct WindowOpening {
    int id;
    int wallId;         // -1 if standalone
    Point2D p1;
    Point2D p2;
    int thickness;
    Color color;
    bool selected;

    WindowOpening()
        : id(0), wallId(-1), p1(), p2(), thickness(5),
          color(Colors::WINDOW_BLUE), selected(false) {}
};

enum FurnitureType {
    FURN_CLOSET = 0,
    FURN_ROUND_TABLE,
    FURN_ELLIPSE_TABLE,
    FURN_SINK
};

struct Furniture {
    int id;
    FurnitureType type;
    Point2D center;
    double width;
    double height;
    double radius;
    double angleDeg;
    Color color;
    bool selected;

    Furniture()
        : id(0), type(FURN_CLOSET), center(), width(60.0), height(30.0),
          radius(25.0), angleDeg(0.0), color(Colors::FURNITURE), selected(false) {}
};

struct RoomSeed {
    int id;
    int x;
    int y;
    Color fillColor;
    std::string label;
    Point2D labelPos;

    RoomSeed()
        : id(0), x(0), y(0), fillColor(Colors::ROOM_CREAM), label(""), labelPos() {}

    RoomSeed(int idVal, int px, int py, Color c, const std::string& name = "")
        : id(idVal), x(px), y(py), fillColor(c), label(name), labelPos(px, py) {}
};

struct RoomLabel {
    int id;
    std::string text;
    Point2D pos;

    RoomLabel() : id(0), text(""), pos() {}
    RoomLabel(int idVal, const std::string& t, Point2D p)
        : id(idVal), text(t), pos(p) {}
};

// ============================================================================
// Clipping Window & Tool Modes
// ============================================================================
struct ClipWindow {
    bool enabled;
    int xmin;
    int ymin;
    int xmax;
    int ymax;

    ClipWindow()
        : enabled(false),
          xmin(150),
          ymin(BOTTOMBAR_HEIGHT + 80),
          xmax(WINDOW_WIDTH - 150),
          ymax(WINDOW_HEIGHT - TOPBAR_HEIGHT - 80) {}
};

enum ToolMode {
    TOOL_SELECT = 0,
    TOOL_ROOM,
    TOOL_WALL,
    TOOL_DOOR,
    TOOL_WINDOW,
    TOOL_CLOSET,
    TOOL_FILL,
    TOOL_CLIP_EDIT
};

enum SelectedEntityType {
    SEL_NONE = 0,
    SEL_WALL,
    SEL_DOOR,
    SEL_WINDOW,
    SEL_FURNITURE
};

// ============================================================================
// Global Application State (Snapshot-friendly for Undo/Redo)
// ============================================================================
struct AppState {
    std::vector<Wall> walls;
    std::vector<Door> doors;
    std::vector<WindowOpening> windows;
    std::vector<Furniture> furnitures;
    std::vector<RoomSeed> roomSeeds;
    std::vector<RoomLabel> roomLabels;

    ToolMode activeTool;
    FurnitureType activeFurnitureType;
    Color activeFillColor;

    bool showGrid;
    bool showDimensions;
    bool snapEnabled;
    int gridSize;

    ClipWindow clipWindow;

    SelectedEntityType selectedType;
    int selectedId;
    int nextEntityId;
    int nextRoomNumber;

    // Live interaction state (not necessarily persisted in Undo snapshots)
    Point2D cursorCanvasPos;
    Point2D cursorSnappedPos;
    bool cursorInCanvas;
    bool isDragging;
    Point2D dragStartPos;
    std::string statusMessage;

    AppState()
        : activeTool(TOOL_WALL),
          activeFurnitureType(FURN_CLOSET),
          activeFillColor(Colors::ROOM_CREAM),
          showGrid(true),
          showDimensions(false),
          snapEnabled(true),
          gridSize(DEFAULT_GRID_SIZE),
          clipWindow(),
          selectedType(SEL_NONE),
          selectedId(-1),
          nextEntityId(1),
          nextRoomNumber(1),
          cursorCanvasPos(0, 0),
          cursorSnappedPos(0, 0),
          cursorInCanvas(false),
          isDragging(false),
          dragStartPos(0, 0),
          statusMessage("Ready") {}
};

} // namespace fp2d

#endif // FLOORPLAN2D_TYPES_H
