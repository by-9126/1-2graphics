#include "bang_ve.h"

#include <GL/glut.h>
#include <algorithm>

namespace mb2d {

BangVe::BangVe()
    : m_rong(0), m_cao(0) {}

BangVe::BangVe(int rong, int cao)
    : m_rong(0), m_cao(0) {
    khoiTao(rong, cao);
}

void BangVe::khoiTao(int rong, int cao) {
    m_rong = std::max(1, rong);
    m_cao  = std::max(1, cao);
    m_boDem.assign(static_cast<size_t>(m_rong) * static_cast<size_t>(m_cao), BangMau::NEN_BANG_VE);
}

void BangVe::doiKichThuoc(int rong, int cao) {
    if (rong <= 0 || cao <= 0) {
        return;
    }
    if (rong == m_rong && cao == m_cao) {
        return;
    }
    khoiTao(rong, cao);
}

HinhChuNhat BangVe::layVungVe() const {
    int chieuCaoVung = m_cao - CHIEU_CAO_THANH_TREN - CHIEU_CAO_THANH_DUOI;
    if (chieuCaoVung < 0) {
        chieuCaoVung = 0;
    }
    return HinhChuNhat(0, CHIEU_CAO_THANH_DUOI, m_rong, chieuCaoVung);
}

bool BangVe::namTrongCuaSo(int x, int y) const {
    return x >= 0 && x < m_rong && y >= 0 && y < m_cao;
}

bool BangVe::namTrongVungVe(int x, int y) const {
    HinhChuNhat vung = layVungVe();
    return x >= vung.x && x < (vung.x + vung.rong) && y >= vung.y && y < (vung.y + vung.cao);
}

void BangVe::xoaNen(const MauSac& mauNen) {
    std::fill(m_boDem.begin(), m_boDem.end(), mauNen);
}

void BangVe::datDiemAnh(int x, int y, const MauSac& mau) {
    if (!namTrongCuaSo(x, y)) {
        return;
    }
    m_boDem[static_cast<size_t>(y) * static_cast<size_t>(m_rong) + static_cast<size_t>(x)] = mau;
}

void BangVe::datDiemAnhCatVung(int x, int y, const MauSac& mau) {
    if (!namTrongVungVe(x, y)) {
        return;
    }
    m_boDem[static_cast<size_t>(y) * static_cast<size_t>(m_rong) + static_cast<size_t>(x)] = mau;
}

MauSac BangVe::layDiemAnh(int x, int y) const {
    if (!namTrongCuaSo(x, y)) {
        return BangMau::TRANG;
    }
    return m_boDem[static_cast<size_t>(y) * static_cast<size_t>(m_rong) + static_cast<size_t>(x)];
}

void BangVe::veLuoi(int buocLuoi, const MauSac& mauLuoiPhu, const MauSac& mauLuoiChinh,
                    bool chiTrenNen, const MauSac& mauNen) {
    if (buocLuoi <= 1) {
        return;
    }
    HinhChuNhat vung = layVungVe();
    int buocChinh = buocLuoi * 5;

    int xCuoi = vung.x + vung.rong;
    int yCuoi = vung.y + vung.cao;

    // Cac duong luoi doc
    for (int x = vung.x; x < xCuoi; x += buocLuoi) {
        bool laDuongChinh = ((x - vung.x) % buocChinh == 0);
        const MauSac& mau = laDuongChinh ? mauLuoiChinh : mauLuoiPhu;
        for (int y = vung.y; y < yCuoi; ++y) {
            if (!chiTrenNen || layDiemAnh(x, y) == mauNen) {
                datDiemAnh(x, y, mau);
            }
        }
    }

    // Cac duong luoi ngang
    for (int y = vung.y; y < yCuoi; y += buocLuoi) {
        bool laDuongChinh = ((y - vung.y) % buocChinh == 0);
        const MauSac& mau = laDuongChinh ? mauLuoiChinh : mauLuoiPhu;
        for (int x = vung.x; x < xCuoi; ++x) {
            if (!chiTrenNen || layDiemAnh(x, y) == mauNen) {
                datDiemAnh(x, y, mau);
            }
        }
    }
}

void BangVe::veDauThap(int tamX, int tamY, int banKinh, const MauSac& mau) {
    for (int dx = -banKinh; dx <= banKinh; ++dx) {
        datDiemAnhCatVung(tamX + dx, tamY, mau);
    }
    for (int dy = -banKinh; dy <= banKinh; ++dy) {
        datDiemAnhCatVung(tamX, tamY + dy, mau);
    }
}

void BangVe::cheNgoaiHinhChuNhat(const HinhChuNhat& vungGiu, const MauSac& mauNen) {
    HinhChuNhat vung = layVungVe();
    int vMinX = vung.x;
    int vMaxX = vung.x + vung.rong;
    int vMinY = vung.y;
    int vMaxY = vung.y + vung.cao;

    int gMinX = vungGiu.x;
    int gMaxX = vungGiu.x + vungGiu.rong;
    int gMinY = vungGiu.y;
    int gMaxY = vungGiu.y + vungGiu.cao;

    for (int y = vMinY; y < vMaxY; ++y) {
        size_t chiSoHang = static_cast<size_t>(y) * static_cast<size_t>(m_rong);
        if (y < gMinY || y > gMaxY) {
            for (int x = vMinX; x < vMaxX; ++x) {
                m_boDem[chiSoHang + static_cast<size_t>(x)] = mauNen;
            }
        } else {
            for (int x = vMinX; x < std::min(gMinX, vMaxX); ++x) {
                m_boDem[chiSoHang + static_cast<size_t>(x)] = mauNen;
            }
            for (int x = std::max(gMaxX + 1, vMinX); x < vMaxX; ++x) {
                m_boDem[chiSoHang + static_cast<size_t>(x)] = mauNen;
            }
        }
    }
}

void BangVe::hienThi() const {
    if (m_boDem.empty()) {
        return;
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glRasterPos2i(0, 0);
    glDrawPixels(m_rong, m_cao, GL_RGB, GL_UNSIGNED_BYTE, &m_boDem[0]);
}

} // namespace mb2d
