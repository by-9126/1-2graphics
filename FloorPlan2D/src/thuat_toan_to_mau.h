#ifndef FLOORPLAN2D_ALGO_FILL_H
#define FLOORPLAN2D_ALGO_FILL_H

#include "bang_ve.h"
#include "kieu_du_lieu.h"

namespace mb2d {

struct KetQuaToMau {
    int soDiemAnhDaTo;
    bool chamBienBangVe;

    KetQuaToMau() : soDiemAnhDaTo(0), chamBienBangVe(false) {}
};

// To mau loang 4 huong khu de quy dung hang doi BFS (std::queue)
KetQuaToMau toMauLoangHangDoi(BangVe& bangVe, int hatX, int hatY, const MauSac& mauTo);

// To mau theo bien 4 huong khu de quy dung ngan xep DFS (std::stack)
KetQuaToMau toMauBienNganXep(BangVe& bangVe, int hatX, int hatY,
                             const MauSac& mauTo, const MauSac& mauBien);

} // namespace mb2d

#endif // FLOORPLAN2D_ALGO_FILL_H
