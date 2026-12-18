#include "thuat_toan_to_mau.h"

#include <queue>
#include <stack>
#include <utility>

namespace mb2d {

KetQuaToMau toMauLoangHangDoi(BangVe& bangVe, int hatX, int hatY, const MauSac& mauTo) {
    KetQuaToMau ketQua;
    if (!bangVe.namTrongVungVe(hatX, hatY)) {
        return ketQua;
    }

    MauSac mauDich = bangVe.layDiemAnh(hatX, hatY);
    if (mauDich == mauTo) {
        return ketQua;
    }

    HinhChuNhat vung = bangVe.layVungVe();
    int minX = vung.x;
    int maxX = vung.x + vung.rong - 1;
    int minY = vung.y;
    int maxY = vung.y + vung.cao - 1;

    std::queue<std::pair<int, int> > hangDoi;
    bangVe.datDiemAnh(hatX, hatY, mauTo);
    hangDoi.push(std::make_pair(hatX, hatY));
    ++ketQua.soDiemAnhDaTo;

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    while (!hangDoi.empty()) {
        std::pair<int, int> hienTai = hangDoi.front();
        hangDoi.pop();

        int cx = hienTai.first;
        int cy = hienTai.second;
        if (cx == minX || cx == maxX || cy == minY || cy == maxY) {
            ketQua.chamBienBangVe = true;
        }

        for (int i = 0; i < 4; ++i) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx < minX || nx > maxX || ny < minY || ny > maxY) {
                continue;
            }
            if (bangVe.layDiemAnh(nx, ny) == mauDich) {
                bangVe.datDiemAnh(nx, ny, mauTo);
                hangDoi.push(std::make_pair(nx, ny));
                ++ketQua.soDiemAnhDaTo;
            }
        }
    }

    return ketQua;
}

KetQuaToMau toMauBienNganXep(BangVe& bangVe, int hatX, int hatY,
                             const MauSac& mauTo, const MauSac& mauBien) {
    KetQuaToMau ketQua;
    if (!bangVe.namTrongVungVe(hatX, hatY)) {
        return ketQua;
    }

    MauSac mauBanDau = bangVe.layDiemAnh(hatX, hatY);
    if (mauBanDau == mauBien || mauBanDau == mauTo) {
        return ketQua;
    }

    HinhChuNhat vung = bangVe.layVungVe();
    int minX = vung.x;
    int maxX = vung.x + vung.rong - 1;
    int minY = vung.y;
    int maxY = vung.y + vung.cao - 1;

    std::stack<std::pair<int, int> > nganXep;
    bangVe.datDiemAnh(hatX, hatY, mauTo);
    nganXep.push(std::make_pair(hatX, hatY));
    ++ketQua.soDiemAnhDaTo;

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    while (!nganXep.empty()) {
        std::pair<int, int> hienTai = nganXep.top();
        nganXep.pop();

        int cx = hienTai.first;
        int cy = hienTai.second;
        if (cx == minX || cx == maxX || cy == minY || cy == maxY) {
            ketQua.chamBienBangVe = true;
        }

        for (int i = 0; i < 4; ++i) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx < minX || nx > maxX || ny < minY || ny > maxY) {
                continue;
            }
            MauSac mau = bangVe.layDiemAnh(nx, ny);
            if (mau != mauBien && mau != mauTo) {
                bangVe.datDiemAnh(nx, ny, mauTo);
                nganXep.push(std::make_pair(nx, ny));
                ++ketQua.soDiemAnhDaTo;
            }
        }
    }

    return ketQua;
}

} // namespace mb2d
