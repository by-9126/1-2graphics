#ifndef FLOORPLAN2D_CANVAS_H
#define FLOORPLAN2D_CANVAS_H

#include "kieu_du_lieu.h"
#include <vector>

namespace mb2d {

class BangVe {
public:
    BangVe();
    BangVe(int rong, int cao);

    void khoiTao(int rong, int cao);
    void doiKichThuoc(int rong, int cao);

    int layChieuRong() const { return m_rong; }
    int layChieuCao() const { return m_cao; }

    // Vung ve hop le (loai tru thanh tren va thanh duoi)
    HinhChuNhat layVungVe() const;

    bool namTrongCuaSo(int x, int y) const;
    bool namTrongVungVe(int x, int y) const;

    void xoaNen(const MauSac& mauNen);
    void datDiemAnh(int x, int y, const MauSac& mau);
    void datDiemAnhCatVung(int x, int y, const MauSac& mau);
    MauSac layDiemAnh(int x, int y) const;

    void veLuoi(int buocLuoi, const MauSac& mauLuoiPhu, const MauSac& mauLuoiChinh,
                bool chiTrenNen = false, const MauSac& mauNen = BangMau::NEN_BANG_VE);
    void veDauThap(int tamX, int tamY, int banKinh, const MauSac& mau);
    void cheNgoaiHinhChuNhat(const HinhChuNhat& vungGiu, const MauSac& mauNen);

    // Xuat bo dem diem anh ra man hinh OpenGL bang glDrawPixels
    void hienThi() const;

    DiemAnh* duLieu() { return m_boDem.empty() ? NULL : &m_boDem[0]; }
    const DiemAnh* duLieu() const { return m_boDem.empty() ? NULL : &m_boDem[0]; }

private:
    int m_rong;
    int m_cao;
    std::vector<DiemAnh> m_boDem; // Luu theo hang, y=0 o duoi, x=0 o trai
};

} // namespace mb2d

#endif // FLOORPLAN2D_CANVAS_H
