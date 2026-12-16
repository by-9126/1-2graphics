#include "io_manager.h"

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

} // namespace fp2d
