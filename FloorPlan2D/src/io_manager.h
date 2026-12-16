#ifndef FLOORPLAN2D_IO_MANAGER_H
#define FLOORPLAN2D_IO_MANAGER_H

#include "types.h"
#include <string>
#include <vector>

namespace fp2d {

// Snapshot of the document data (excludes ephemeral cursor/drag state)
struct StateSnapshot {
    std::vector<Wall> walls;
    std::vector<Door> doors;
    std::vector<WindowOpening> windows;
    std::vector<Furniture> furnitures;
    std::vector<RoomSeed> roomSeeds;
    std::vector<RoomLabel> roomLabels;
    int nextEntityId;
    int nextRoomNumber;
};

class HistoryManager {
public:
    explicit HistoryManager(size_t maxHistory = 60);

    // Save current state before a mutating action; clears redo stack
    void pushSnapshot(const AppState& state);

    bool canUndo() const { return !m_undoStack.empty(); }
    bool canRedo() const { return !m_redoStack.empty(); }

    // Restore previous state; returns true if undo succeeded
    bool undo(AppState& state);

    // Restore undone state; returns true if redo succeeded
    bool redo(AppState& state);

    void clear();

private:
    static StateSnapshot capture(const AppState& state);
    static void restore(const StateSnapshot& snap, AppState& state);

    size_t m_maxHistory;
    std::vector<StateSnapshot> m_undoStack;
    std::vector<StateSnapshot> m_redoStack;
};

// ============================================================================
// Floor Plan Text File Persistence (floorplan_save.txt)
// ============================================================================
bool saveFloorPlan(const std::string& filePath, const AppState& state);
bool loadFloorPlan(const std::string& filePath, AppState& state);

} // namespace fp2d

#endif // FLOORPLAN2D_IO_MANAGER_H
