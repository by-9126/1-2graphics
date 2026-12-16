#include "io_manager.h"

#include <fstream>
#include <sstream>

namespace fp2d {

HistoryManager::HistoryManager(size_t maxHistory)
    : m_maxHistory(maxHistory) {}

StateSnapshot HistoryManager::capture(const AppState& state) {
    StateSnapshot snap;
    snap.walls          = state.walls;
    snap.doors          = state.doors;
    snap.windows        = state.windows;
    snap.furnitures     = state.furnitures;
    snap.roomSeeds      = state.roomSeeds;
    snap.roomLabels     = state.roomLabels;
    snap.nextEntityId   = state.nextEntityId;
    snap.nextRoomNumber = state.nextRoomNumber;
    return snap;
}

void HistoryManager::restore(const StateSnapshot& snap, AppState& state) {
    state.walls          = snap.walls;
    state.doors          = snap.doors;
    state.windows        = snap.windows;
    state.furnitures     = snap.furnitures;
    state.roomSeeds      = snap.roomSeeds;
    state.roomLabels     = snap.roomLabels;
    state.nextEntityId   = snap.nextEntityId;
    state.nextRoomNumber = snap.nextRoomNumber;

    // Clear selection flags after restoring a snapshot
    for (size_t i = 0; i < state.walls.size(); ++i)      state.walls[i].selected = false;
    for (size_t i = 0; i < state.doors.size(); ++i)      state.doors[i].selected = false;
    for (size_t i = 0; i < state.windows.size(); ++i)    state.windows[i].selected = false;
    for (size_t i = 0; i < state.furnitures.size(); ++i) state.furnitures[i].selected = false;
    state.selectedType = SEL_NONE;
    state.selectedId   = -1;
}

void HistoryManager::pushSnapshot(const AppState& state) {
    m_undoStack.push_back(capture(state));
    if (m_undoStack.size() > m_maxHistory) {
        m_undoStack.erase(m_undoStack.begin());
    }
    m_redoStack.clear();
}

bool HistoryManager::undo(AppState& state) {
    if (m_undoStack.empty()) {
        return false;
    }
    m_redoStack.push_back(capture(state));
    StateSnapshot prev = m_undoStack.back();
    m_undoStack.pop_back();
    restore(prev, state);
    return true;
}

bool HistoryManager::redo(AppState& state) {
    if (m_redoStack.empty()) {
        return false;
    }
    m_undoStack.push_back(capture(state));
    StateSnapshot next = m_redoStack.back();
    m_redoStack.pop_back();
    restore(next, state);
    return true;
}

void HistoryManager::clear() {
    m_undoStack.clear();
    m_redoStack.clear();
}

// ============================================================================
// Save / Load FloorPlan (.txt)
// ============================================================================
bool saveFloorPlan(const std::string& filePath, const AppState& state) {
    std::ofstream out(filePath.c_str());
    if (!out.is_open()) {
        return false;
    }

    out << "# FloorPlan2D Save File v1\n";
    out << "META " << state.nextEntityId << " " << state.nextRoomNumber << "\n";

    for (size_t i = 0; i < state.walls.size(); ++i) {
        const Wall& w = state.walls[i];
        out << "WALL " << w.id << " "
            << w.p1.x << " " << w.p1.y << " "
            << w.p2.x << " " << w.p2.y << " "
            << w.thickness << " "
            << static_cast<int>(w.color.r) << " "
            << static_cast<int>(w.color.g) << " "
            << static_cast<int>(w.color.b) << "\n";
    }

    for (size_t i = 0; i < state.doors.size(); ++i) {
        const Door& d = state.doors[i];
        out << "DOOR " << d.id << " " << d.wallId << " "
            << d.hinge.x << " " << d.hinge.y << " "
            << d.endPoint.x << " " << d.endPoint.y << " "
            << d.radius << " " << d.startAngle << " " << d.endAngle << " "
            << d.swingDir << " "
            << static_cast<int>(d.color.r) << " "
            << static_cast<int>(d.color.g) << " "
            << static_cast<int>(d.color.b) << "\n";
    }

    for (size_t i = 0; i < state.windows.size(); ++i) {
        const WindowOpening& w = state.windows[i];
        out << "WINDOW " << w.id << " " << w.wallId << " "
            << w.p1.x << " " << w.p1.y << " "
            << w.p2.x << " " << w.p2.y << " "
            << w.thickness << " "
            << static_cast<int>(w.color.r) << " "
            << static_cast<int>(w.color.g) << " "
            << static_cast<int>(w.color.b) << "\n";
    }

    for (size_t i = 0; i < state.furnitures.size(); ++i) {
        const Furniture& f = state.furnitures[i];
        out << "FURNITURE " << f.id << " " << static_cast<int>(f.type) << " "
            << f.center.x << " " << f.center.y << " "
            << f.width << " " << f.height << " " << f.radius << " " << f.angleDeg << " "
            << static_cast<int>(f.color.r) << " "
            << static_cast<int>(f.color.g) << " "
            << static_cast<int>(f.color.b) << "\n";
    }

    for (size_t i = 0; i < state.roomSeeds.size(); ++i) {
        const RoomSeed& s = state.roomSeeds[i];
        out << "SEED " << s.id << " " << s.x << " " << s.y << " "
            << static_cast<int>(s.fillColor.r) << " "
            << static_cast<int>(s.fillColor.g) << " "
            << static_cast<int>(s.fillColor.b) << "\n";
    }

    for (size_t i = 0; i < state.roomLabels.size(); ++i) {
        const RoomLabel& l = state.roomLabels[i];
        out << "LABEL " << l.id << " " << l.pos.x << " " << l.pos.y << " " << l.text << "\n";
    }

    out.flush();
    return out.good();
}

bool loadFloorPlan(const std::string& filePath, AppState& state) {
    std::ifstream in(filePath.c_str());
    if (!in.is_open()) {
        return false;
    }

    std::vector<Wall> walls;
    std::vector<Door> doors;
    std::vector<WindowOpening> windows;
    std::vector<Furniture> furnitures;
    std::vector<RoomSeed> seeds;
    std::vector<RoomLabel> labels;
    int nextId = 1;
    int nextRoom = 1;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream iss(line);
        std::string tag;
        iss >> tag;

        if (tag == "META") {
            iss >> nextId >> nextRoom;
        } else if (tag == "WALL") {
            Wall w;
            int r = 30, g = 41, b = 59;
            if (iss >> w.id >> w.p1.x >> w.p1.y >> w.p2.x >> w.p2.y >> w.thickness >> r >> g >> b) {
                w.color = Color(static_cast<unsigned char>(r),
                                static_cast<unsigned char>(g),
                                static_cast<unsigned char>(b));
                walls.push_back(w);
            }
        } else if (tag == "DOOR") {
            Door d;
            int r = 234, g = 88, b = 12;
            if (iss >> d.id >> d.wallId >> d.hinge.x >> d.hinge.y
                    >> d.endPoint.x >> d.endPoint.y >> d.radius
                    >> d.startAngle >> d.endAngle >> d.swingDir >> r >> g >> b) {
                d.color = Color(static_cast<unsigned char>(r),
                                static_cast<unsigned char>(g),
                                static_cast<unsigned char>(b));
                doors.push_back(d);
            }
        } else if (tag == "WINDOW") {
            WindowOpening w;
            int r = 37, g = 99, b = 235;
            if (iss >> w.id >> w.wallId >> w.p1.x >> w.p1.y >> w.p2.x >> w.p2.y >> w.thickness >> r >> g >> b) {
                w.color = Color(static_cast<unsigned char>(r),
                                static_cast<unsigned char>(g),
                                static_cast<unsigned char>(b));
                windows.push_back(w);
            }
        } else if (tag == "FURNITURE") {
            Furniture f;
            int typeInt = 0;
            int r = 100, g = 116, b = 139;
            if (iss >> f.id >> typeInt >> f.center.x >> f.center.y
                    >> f.width >> f.height >> f.radius >> f.angleDeg >> r >> g >> b) {
                f.type = static_cast<FurnitureType>(typeInt);
                f.color = Color(static_cast<unsigned char>(r),
                                static_cast<unsigned char>(g),
                                static_cast<unsigned char>(b));
                furnitures.push_back(f);
            }
        } else if (tag == "SEED") {
            RoomSeed s;
            int r = 254, g = 243, b = 199;
            if (iss >> s.id >> s.x >> s.y >> r >> g >> b) {
                s.fillColor = Color(static_cast<unsigned char>(r),
                                    static_cast<unsigned char>(g),
                                    static_cast<unsigned char>(b));
                seeds.push_back(s);
            }
        } else if (tag == "LABEL") {
            RoomLabel l;
            if (iss >> l.id >> l.pos.x >> l.pos.y) {
                std::string text;
                std::getline(iss, text);
                if (!text.empty() && text[0] == ' ') {
                    text.erase(0, 1);
                }
                l.text = text;
                labels.push_back(l);
            }
        }
    }

    state.walls          = walls;
    state.doors          = doors;
    state.windows        = windows;
    state.furnitures     = furnitures;
    state.roomSeeds      = seeds;
    state.roomLabels     = labels;
    state.nextEntityId   = nextId;
    state.nextRoomNumber = nextRoom;
    state.selectedType   = SEL_NONE;
    state.selectedId     = -1;
    return true;
}

} // namespace fp2d
