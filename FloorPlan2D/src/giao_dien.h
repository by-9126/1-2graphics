#ifndef FLOORPLAN2D_UI_H
#define FLOORPLAN2D_UI_H

#include "kieu_du_lieu.h"
#include "trinh_kiem_thu.h"
#include <string>
#include <vector>

namespace mb2d {

enum MaNutBam {
    NUT_KHONG = 0,
    // Thanh cong cu tren
    NUT_HOAN_TAC,
    NUT_LAM_LAI,
    NUT_LUOI,
    NUT_XEN,
    NUT_LUU,
    NUT_TAI,
    NUT_KIEM_THU,
    NUT_DAT_LAI,
    // Thanh cong cu duoi
    NUT_PHONG,
    NUT_TUONG,
    NUT_CUA_DI,
    NUT_CUA_SO,
    NUT_TU,
    NUT_KICH_THUOC,
    NUT_TO_MAU,
    NUT_CHON,
    // Bang kiem thu tich hop
    NUT_KT_BIEN_DOI,
    NUT_KT_XEN_TEP,
    NUT_KT_TONG_HOP,
    NUT_KT_TAT_CA,
    NUT_KT_DONG
};

struct NutBam {
    MaNutBam ma;
    std::string nhan;
    HinhChuNhat khung;
    bool laNutBatTat;
    MauSac mauNhan;

    NutBam()
        : ma(NUT_KHONG), nhan(""), khung(), laNutBatTat(false), mauNhan(BangMau::CUA_SO_XANH) {}

    NutBam(MaNutBam giaTriMa, const std::string& chu, const HinhChuNhat& hcn,
           bool batTat = false, MauSac mau = BangMau::CUA_SO_XANH)
        : ma(giaTriMa), nhan(chu), khung(hcn), laNutBatTat(batTat), mauNhan(mau) {}
};

struct OMau {
    MauSac mau;
    std::string ten;
    HinhChuNhat khung;

    OMau() : mau(BangMau::PHONG_VANG_KEM), ten(""), khung() {}
    OMau(const MauSac& m, const std::string& t, const HinhChuNhat& k)
        : mau(m), ten(t), khung(k) {}
};

// Cac ham tien ich ve giao dien 2D
bool diemNamTrongHCN(int px, int py, const HinhChuNhat& hcn);
void veChu(float x, float y, const std::string& chu, const MauSac& mau, void* phongChu = NULL);
void veHCNToMauGL(const HinhChuNhat& hcn, const MauSac& mau);
void veVienHCNGL(const HinhChuNhat& hcn, const MauSac& mau, float doDayVien = 1.0f);
void veNutBam(const NutBam& nut, bool dangBat, bool dangDiChuot);

class QuanLyGiaoDien {
public:
    QuanLyGiaoDien();

    void boTri(int rongCuaSo, int caoCuaSo);
    void hienThi(const TrangThaiUngDung& trangThai, int rongCuaSo, int caoCuaSo) const;

    bool capNhatDiChuot(int bangVeX, int bangVeY);
    bool xuLyClick(int bangVeX, int bangVeY, TrangThaiUngDung& trangThai, MaNutBam& maNutDuocClick);
    bool diemNamTrongGiaoDien(int bangVeX, int bangVeY, int caoCuaSo) const;

    bool dangMoBangKiemThu() const { return m_moBangKiemThu; }
    void datMoBangKiemThu(bool mo) { m_moBangKiemThu = mo; }
    void datBaoCaoKiemThu(const BaoCaoKiemThu& baoCao) { m_baoCaoCuoi = baoCao; m_coBaoCao = true; }

private:
    bool kiemTraNutDangBat(const NutBam& nut, const TrangThaiUngDung& trangThai) const;
    std::string layTenCongCu(CheDoCongCu congCu) const;
    std::string layTenNoiThat(LoaiNoiThat loai) const;
    std::string layGoiYPhimTat(const TrangThaiUngDung& trangThai) const;
    void veBangKiemThu() const;

    std::vector<NutBam> m_dsNutTren;
    std::vector<NutBam> m_dsNutDuoi;
    std::vector<NutBam> m_dsNutBangKiemThu;
    std::vector<OMau> m_dsOMau;
    HinhChuNhat m_khungBangKiemThu;
    bool m_moBangKiemThu;
    bool m_coBaoCao;
    BaoCaoKiemThu m_baoCaoCuoi;
    MaNutBam m_maNutDiChuot;
    int m_chiSoOMauDiChuot;
};

} // namespace mb2d

#endif // FLOORPLAN2D_UI_H
