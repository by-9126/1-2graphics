#include "giao_dien.h"

#include <GL/glut.h>
#include <cstdio>

namespace mb2d {

namespace {
    const MauSac GD_NEN_THANH    ( 15,  23,  42);
    const MauSac GD_VIEN_THANH   ( 51,  65,  85);
    const MauSac GD_NUT_THUONG   ( 30,  41,  59);
    const MauSac GD_NUT_DI_CHUOT ( 51,  65,  85);
    const MauSac GD_VIEN_NUT     ( 71,  85, 105);
    const MauSac GD_CHU_SANG     (241, 245, 249);
    const MauSac GD_CHU_MO       (148, 163, 184);
    const MauSac GD_NHAN_XANH    ( 37,  99, 235);
    const MauSac GD_NHAN_LUC     ( 16, 185, 129);
    const MauSac GD_NHAN_DO      (220,  38,  38);
    const MauSac GD_NHAN_VANG    (217, 119,   6);

    void datMauGL(const MauSac& mau) {
        glColor3ub(mau.r, mau.g, mau.b);
    }

    int doChieuRongChu(const std::string& chu, void* phongChu) {
        int rong = 0;
        for (size_t i = 0; i < chu.size(); ++i) {
            rong += glutBitmapWidth(phongChu, static_cast<unsigned char>(chu[i]));
        }
        return rong;
    }
}

bool diemNamTrongHCN(int px, int py, const HinhChuNhat& hcn) {
    return px >= hcn.x && px <= (hcn.x + hcn.rong) &&
           py >= hcn.y && py <= (hcn.y + hcn.cao);
}

void veChu(float x, float y, const std::string& chu, const MauSac& mau, void* phongChu) {
    void* phongDangDung = (phongChu != NULL) ? phongChu : GLUT_BITMAP_HELVETICA_12;
    datMauGL(mau);
    glRasterPos2f(x, y);
    for (size_t i = 0; i < chu.size(); ++i) {
        glutBitmapCharacter(phongDangDung, static_cast<unsigned char>(chu[i]));
    }
}

void veHCNToMauGL(const HinhChuNhat& hcn, const MauSac& mau) {
    datMauGL(mau);
    glBegin(GL_QUADS);
        glVertex2i(hcn.x, hcn.y);
        glVertex2i(hcn.x + hcn.rong, hcn.y);
        glVertex2i(hcn.x + hcn.rong, hcn.y + hcn.cao);
        glVertex2i(hcn.x, hcn.y + hcn.cao);
    glEnd();
}

void veVienHCNGL(const HinhChuNhat& hcn, const MauSac& mau, float doDayVien) {
    datMauGL(mau);
    glLineWidth(doDayVien);
    glBegin(GL_LINE_LOOP);
        glVertex2i(hcn.x, hcn.y);
        glVertex2i(hcn.x + hcn.rong, hcn.y);
        glVertex2i(hcn.x + hcn.rong, hcn.y + hcn.cao);
        glVertex2i(hcn.x, hcn.y + hcn.cao);
    glEnd();
    glLineWidth(1.0f);
}

void veNutBam(const NutBam& nut, bool dangBat, bool dangDiChuot) {
    MauSac nen = GD_NUT_THUONG;
    MauSac vien = GD_VIEN_NUT;

    if (dangBat) {
        nen = nut.mauNhan;
        vien = GD_CHU_SANG;
    } else if (dangDiChuot) {
        nen = GD_NUT_DI_CHUOT;
        vien = nut.mauNhan;
    }

    veHCNToMauGL(nut.khung, nen);
    veVienHCNGL(nut.khung, vien, dangBat ? 2.0f : 1.0f);

    if (dangBat) {
        HinhChuNhat thanhNhan(nut.khung.x + 2, nut.khung.y + nut.khung.cao - 4, nut.khung.rong - 4, 3);
        veHCNToMauGL(thanhNhan, GD_CHU_SANG);
    }

    void* phongChu = GLUT_BITMAP_HELVETICA_12;
    int rongChu = doChieuRongChu(nut.nhan, phongChu);
    float chuX = static_cast<float>(nut.khung.x + (nut.khung.rong - rongChu) / 2);
    float chuY = static_cast<float>(nut.khung.y + (nut.khung.cao - 10) / 2);
    veChu(chuX, chuY, nut.nhan, GD_CHU_SANG, phongChu);
}

QuanLyGiaoDien::QuanLyGiaoDien()
    : m_moBangKiemThu(false), m_coBaoCao(false), m_maNutDiChuot(NUT_KHONG), m_chiSoOMauDiChuot(-1) {
    boTri(CHIEU_RONG_CUA_SO, CHIEU_CAO_CUA_SO);
}

void QuanLyGiaoDien::boTri(int rongCuaSo, int caoCuaSo) {
    m_dsNutTren.clear();
    m_dsNutDuoi.clear();
    m_dsNutBangKiemThu.clear();
    m_dsOMau.clear();

    // --- Thanh tren ---
    int trenY = caoCuaSo - CHIEU_CAO_THANH_TREN + 10;
    int caoNutTren = CHIEU_CAO_THANH_TREN - 20;
    int rongNutTren = 60;
    int khoangCach = 6;

    int batDauX = 160;
    m_dsNutTren.push_back(NutBam(NUT_HOAN_TAC, "Undo",  HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 0, trenY, rongNutTren, caoNutTren), false, GD_NHAN_XANH));
    m_dsNutTren.push_back(NutBam(NUT_LAM_LAI,  "Redo",  HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 1, trenY, rongNutTren, caoNutTren), false, GD_NHAN_XANH));
    m_dsNutTren.push_back(NutBam(NUT_LUOI,     "Grid",  HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 2, trenY, rongNutTren, caoNutTren), true,  GD_NHAN_LUC));
    m_dsNutTren.push_back(NutBam(NUT_XEN,      "Clip",  HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 3, trenY, rongNutTren, caoNutTren), true,  GD_NHAN_VANG));
    m_dsNutTren.push_back(NutBam(NUT_LUU,      "Save",  HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 4, trenY, rongNutTren, caoNutTren), false, GD_NHAN_LUC));
    m_dsNutTren.push_back(NutBam(NUT_TAI,      "Load",  HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 5, trenY, rongNutTren, caoNutTren), false, GD_NHAN_XANH));
    m_dsNutTren.push_back(NutBam(NUT_KIEM_THU, "Tests", HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 6, trenY, rongNutTren, caoNutTren), true,  MauSac(124, 58, 237)));
    m_dsNutTren.push_back(NutBam(NUT_DAT_LAI,  "Reset", HinhChuNhat(batDauX + (rongNutTren + khoangCach) * 7, trenY, rongNutTren, caoNutTren), false, GD_NHAN_DO));

    // --- Bang kiem thu tich hop ---
    int rongBang = 440;
    int caoBang = 540;
    int bangX = rongCuaSo - rongBang - 16;
    int bangY = caoCuaSo - CHIEU_CAO_THANH_TREN - caoBang - 12;
    if (bangY < CHIEU_CAO_THANH_DUOI + 30) {
        bangY = CHIEU_CAO_THANH_DUOI + 30;
        caoBang = caoCuaSo - CHIEU_CAO_THANH_TREN - bangY - 12;
    }
    m_khungBangKiemThu = HinhChuNhat(bangX, bangY, rongBang, caoBang);

    m_dsNutBangKiemThu.push_back(NutBam(NUT_KT_DONG, "X",
        HinhChuNhat(bangX + rongBang - 34, bangY + caoBang - 32, 24, 24), false, GD_NHAN_DO));

    int nutBangY = bangY + caoBang - 74;
    int caoNutBang = 30;
    int cachNutBang = 8;
    int rongNutBang = (rongBang - 24 - 3 * cachNutBang) / 4;
    int nutBangX = bangX + 12;
    m_dsNutBangKiemThu.push_back(NutBam(NUT_KT_BIEN_DOI, "Transform", HinhChuNhat(nutBangX + (rongNutBang + cachNutBang) * 0, nutBangY, rongNutBang, caoNutBang), false, GD_NHAN_XANH));
    m_dsNutBangKiemThu.push_back(NutBam(NUT_KT_XEN_TEP,  "Clip & IO", HinhChuNhat(nutBangX + (rongNutBang + cachNutBang) * 1, nutBangY, rongNutBang, caoNutBang), false, GD_NHAN_VANG));
    m_dsNutBangKiemThu.push_back(NutBam(NUT_KT_TONG_HOP, "QA All",    HinhChuNhat(nutBangX + (rongNutBang + cachNutBang) * 2, nutBangY, rongNutBang, caoNutBang), false, GD_NHAN_LUC));
    m_dsNutBangKiemThu.push_back(NutBam(NUT_KT_TAT_CA,   "Run All",   HinhChuNhat(nutBangX + (rongNutBang + cachNutBang) * 3, nutBangY, rongNutBang, caoNutBang), false, MauSac(124, 58, 237)));

    // --- Thanh duoi ---
    int duoiY = 12;
    int caoNutDuoi = CHIEU_CAO_THANH_DUOI - 24;
    int rongNutDuoi = 88;
    int cachDuoi = 8;
    int batDauDuoiX = 20;

    m_dsNutDuoi.push_back(NutBam(NUT_PHONG,      "Room",        HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 0, duoiY, rongNutDuoi, caoNutDuoi), true, GD_NHAN_XANH));
    m_dsNutDuoi.push_back(NutBam(NUT_TUONG,      "Draw wall",   HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 1, duoiY, rongNutDuoi, caoNutDuoi), true, GD_NHAN_XANH));
    m_dsNutDuoi.push_back(NutBam(NUT_CUA_DI,     "Door",        HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 2, duoiY, rongNutDuoi, caoNutDuoi), true, BangMau::CUA_DI_CAM));
    m_dsNutDuoi.push_back(NutBam(NUT_CUA_SO,     "Window",      HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 3, duoiY, rongNutDuoi, caoNutDuoi), true, BangMau::CUA_SO_XANH));
    m_dsNutDuoi.push_back(NutBam(NUT_TU,         "Closet",      HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 4, duoiY, rongNutDuoi, caoNutDuoi), true, BangMau::NOI_THAT));
    m_dsNutDuoi.push_back(NutBam(NUT_KICH_THUOC, "Dimension",   HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 5, duoiY, rongNutDuoi, caoNutDuoi), true, GD_NHAN_LUC));
    m_dsNutDuoi.push_back(NutBam(NUT_TO_MAU,     "Fill",        HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 6, duoiY, rongNutDuoi, caoNutDuoi), true, GD_NHAN_VANG));
    m_dsNutDuoi.push_back(NutBam(NUT_CHON,       "Select wall", HinhChuNhat(batDauDuoiX + (rongNutDuoi + cachDuoi) * 7, duoiY, rongNutDuoi, caoNutDuoi), true, GD_NHAN_LUC));

    // --- Bang 6 mau pastel ben phai thanh duoi ---
    int coOMau = 28;
    int cachOMau = 8;
    int soOMau = 6;
    int rongBangMau = soOMau * coOMau + (soOMau - 1) * cachOMau;
    int batDauMauX = rongCuaSo - rongBangMau - 20;
    int mauY = (CHIEU_CAO_THANH_DUOI - coOMau) / 2;

    const MauSac dsMau[6] = {
        BangMau::PHONG_XANH_DUONG,
        BangMau::PHONG_VANG_KEM,
        BangMau::PHONG_XANH_LA,
        BangMau::PHONG_HONG,
        BangMau::PHONG_TIM,
        BangMau::PHONG_XAM
    };
    const char* dsTenMau[6] = {
        "Living (Blue)",
        "Bedroom (Cream)",
        "Kitchen (Green)",
        "WC (Pink)",
        "Study (Purple)",
        "Balcony (Gray)"
    };
    for (int i = 0; i < soOMau; ++i) {
        HinhChuNhat khungO(batDauMauX + i * (coOMau + cachOMau), mauY, coOMau, coOMau);
        m_dsOMau.push_back(OMau(dsMau[i], dsTenMau[i], khungO));
    }
}

bool QuanLyGiaoDien::kiemTraNutDangBat(const NutBam& nut, const TrangThaiUngDung& trangThai) const {
    switch (nut.ma) {
        case NUT_LUOI:       return trangThai.hienLuoi;
        case NUT_XEN:        return trangThai.khungXen.dangBat;
        case NUT_KIEM_THU:   return m_moBangKiemThu;
        case NUT_KICH_THUOC: return trangThai.hienKichThuoc;
        case NUT_PHONG:      return trangThai.congCuHienTai == CC_PHONG;
        case NUT_TUONG:      return trangThai.congCuHienTai == CC_TUONG;
        case NUT_CUA_DI:     return trangThai.congCuHienTai == CC_CUA_DI;
        case NUT_CUA_SO:     return trangThai.congCuHienTai == CC_CUA_SO;
        case NUT_TU:         return trangThai.congCuHienTai == CC_TU;
        case NUT_TO_MAU:     return trangThai.congCuHienTai == CC_TO_MAU;
        case NUT_CHON:       return trangThai.congCuHienTai == CC_CHON;
        default:             return false;
    }
}

std::string QuanLyGiaoDien::layTenCongCu(CheDoCongCu congCu) const {
    switch (congCu) {
        case CC_CHON:         return "Select";
        case CC_PHONG:        return "Room";
        case CC_TUONG:        return "Wall";
        case CC_CUA_DI:       return "Door";
        case CC_CUA_SO:       return "Window";
        case CC_TU:           return "Closet";
        case CC_TO_MAU:       return "Fill";
        case CC_VE_KHUNG_XEN: return "Clip Window";
        default:              return "Unknown";
    }
}

std::string QuanLyGiaoDien::layTenNoiThat(LoaiNoiThat loai) const {
    switch (loai) {
        case NT_TU:          return "Closet";
        case NT_BAN_TRON:    return "Round Table";
        case NT_BAN_BAU_DUC: return "Oval Table";
        case NT_BON_RUA:     return "Sink";
        default:             return "Furniture";
    }
}

std::string QuanLyGiaoDien::layGoiYPhimTat(const TrangThaiUngDung& trangThai) const {
    if (trangThai.loaiDangChon != CHON_KHONG) {
        return "Drag/Arrows: Move | Q/E: Rotate | +/-: Scale | F: Flip | Del: Delete | Z/Y: Undo/Redo";
    }
    switch (trangThai.congCuHienTai) {
        case CC_PHONG:        return "Drag to draw 4-wall room | D: Dimension | M: Sample | Z/Y: Undo/Redo";
        case CC_TUONG:        return "Drag or click 2 points to draw wall | Right-click: Cancel | G: Grid | S: Snap";
        case CC_CUA_DI:       return "Click near a wall to snap Door + Midpoint arc | Select + F to flip swing";
        case CC_CUA_SO:       return "Click near a wall to snap Blue Window | D: Dimension | C: Clip";
        case CC_TU:           return "Click to place | Tab/Right-click: Closet / Round Table / Oval Table";
        case CC_TO_MAU:       return "Pick a pastel color on Palette, then click inside a closed room (Flood Fill BFS)";
        case CC_CHON:         return "Click any Wall/Door/Window/Furniture to select & transform (Q/E, +/-, F, Del)";
        case CC_VE_KHUNG_XEN: return "Drag rectangle for Clipping Window | H: Toggle Ghost | C: Clip OFF";
        default:              return "1-7: Tools | G: Grid | C: Clip | D: Dimension | M: Sample | P: Save | L: Load";
    }
}

void QuanLyGiaoDien::hienThi(const TrangThaiUngDung& trangThai, int rongCuaSo, int caoCuaSo) const {
    // Thanh tren
    HinhChuNhat thanhTren(0, caoCuaSo - CHIEU_CAO_THANH_TREN, rongCuaSo, CHIEU_CAO_THANH_TREN);
    veHCNToMauGL(thanhTren, GD_NEN_THANH);
    veVienHCNGL(HinhChuNhat(0, caoCuaSo - CHIEU_CAO_THANH_TREN, rongCuaSo, 1), GD_VIEN_THANH);

    veChu(18.0f, static_cast<float>(caoCuaSo - CHIEU_CAO_THANH_TREN + 21),
          "FloorPlan 2D", GD_CHU_SANG, GLUT_BITMAP_HELVETICA_18);

    for (size_t i = 0; i < m_dsNutTren.size(); ++i) {
        const NutBam& nut = m_dsNutTren[i];
        veNutBam(nut, kiemTraNutDangBat(nut, trangThai), nut.ma == m_maNutDiChuot);
    }

    // HUD toa do ben phai thanh tren
    char boDemHUD[200];
    std::string tenCongCu = layTenCongCu(trangThai.congCuHienTai);
    if (trangThai.congCuHienTai == CC_TU) {
        tenCongCu += " (" + layTenNoiThat(trangThai.loaiNoiThatHienTai) + ", Tab)";
    }
    if (trangThai.chuotTrongBangVe) {
        std::snprintf(boDemHUD, sizeof(boDemHUD),
                      "Tool: %s | Pos: (%d,%d) | Snap: (%d,%d)",
                      tenCongCu.c_str(),
                      static_cast<int>(trangThai.viTriChuotBangVe.x),
                      static_cast<int>(trangThai.viTriChuotBangVe.y),
                      static_cast<int>(trangThai.viTriChuotBatLuoi.x),
                      static_cast<int>(trangThai.viTriChuotBatLuoi.y));
    } else {
        std::snprintf(boDemHUD, sizeof(boDemHUD),
                      "Tool: %s | %s",
                      tenCongCu.c_str(),
                      trangThai.thongBaoTrangThai.c_str());
    }
    int rongHUD = doChieuRongChu(boDemHUD, GLUT_BITMAP_HELVETICA_12);
    float viTriHUDX = static_cast<float>(rongCuaSo - rongHUD - 16);
    if (viTriHUDX < 706.0f) {
        viTriHUDX = 706.0f;
    }
    veChu(viTriHUDX, static_cast<float>(caoCuaSo - CHIEU_CAO_THANH_TREN + 21),
          boDemHUD, GD_CHU_MO, GLUT_BITMAP_HELVETICA_12);

    // Thanh trang thai phia tren thanh duoi
    HinhChuNhat thanhTrangThai(0, CHIEU_CAO_THANH_DUOI, rongCuaSo, 22);
    veHCNToMauGL(thanhTrangThai, MauSac(241, 245, 249));
    veVienHCNGL(HinhChuNhat(0, CHIEU_CAO_THANH_DUOI + 21, rongCuaSo, 1), MauSac(203, 213, 225));
    veChu(14.0f, static_cast<float>(CHIEU_CAO_THANH_DUOI + 6),
          trangThai.thongBaoTrangThai, BangMau::DEN, GLUT_BITMAP_HELVETICA_10);

    std::string goiY = layGoiYPhimTat(trangThai);
    int rongGoiY = doChieuRongChu(goiY, GLUT_BITMAP_HELVETICA_10);
    float viTriGoiYX = static_cast<float>(rongCuaSo - rongGoiY - 14);
    if (viTriGoiYX > 420.0f) {
        veChu(viTriGoiYX, static_cast<float>(CHIEU_CAO_THANH_DUOI + 6),
              goiY, MauSac(71, 85, 105), GLUT_BITMAP_HELVETICA_10);
    }

    // Thanh duoi
    HinhChuNhat thanhDuoi(0, 0, rongCuaSo, CHIEU_CAO_THANH_DUOI);
    veHCNToMauGL(thanhDuoi, GD_NEN_THANH);
    veVienHCNGL(HinhChuNhat(0, CHIEU_CAO_THANH_DUOI - 1, rongCuaSo, 1), GD_VIEN_THANH);

    for (size_t i = 0; i < m_dsNutDuoi.size(); ++i) {
        const NutBam& nut = m_dsNutDuoi[i];
        veNutBam(nut, kiemTraNutDangBat(nut, trangThai), nut.ma == m_maNutDiChuot);
    }

    // Bang 6 o mau pastel
    if (!m_dsOMau.empty()) {
        int nhanMauX = m_dsOMau[0].khung.x - 52;
        veChu(static_cast<float>(nhanMauX), 26.0f, "Palette:", GD_CHU_MO, GLUT_BITMAP_HELVETICA_12);
        for (size_t i = 0; i < m_dsOMau.size(); ++i) {
            const OMau& oMau = m_dsOMau[i];
            bool dangChon = (trangThai.mauToHienTai == oMau.mau);
            bool dangDiChuot = (static_cast<int>(i) == m_chiSoOMauDiChuot);
            veHCNToMauGL(oMau.khung, oMau.mau);
            if (dangChon) {
                veVienHCNGL(oMau.khung, GD_CHU_SANG, 2.5f);
            } else if (dangDiChuot) {
                veVienHCNGL(oMau.khung, GD_NHAN_XANH, 2.0f);
            } else {
                veVienHCNGL(oMau.khung, GD_VIEN_NUT, 1.0f);
            }
        }
    }

    if (m_moBangKiemThu) {
        veBangKiemThu();
    }
}

void QuanLyGiaoDien::veBangKiemThu() const {
    veHCNToMauGL(m_khungBangKiemThu, MauSac(15, 23, 42));
    veVienHCNGL(m_khungBangKiemThu, MauSac(124, 58, 237), 2.0f);

    HinhChuNhat tieuDe(m_khungBangKiemThu.x, m_khungBangKiemThu.y + m_khungBangKiemThu.cao - 38, m_khungBangKiemThu.rong, 38);
    veHCNToMauGL(tieuDe, MauSac(30, 41, 59));
    veChu(static_cast<float>(m_khungBangKiemThu.x + 14),
          static_cast<float>(m_khungBangKiemThu.y + m_khungBangKiemThu.cao - 24),
          "Built-in Test Runner (Transform / Clip&IO / QA)",
          GD_CHU_SANG, GLUT_BITMAP_HELVETICA_12);

    for (size_t i = 0; i < m_dsNutBangKiemThu.size(); ++i) {
        const NutBam& nut = m_dsNutBangKiemThu[i];
        veNutBam(nut, false, nut.ma == m_maNutDiChuot);
    }

    HinhChuNhat thanBang(m_khungBangKiemThu.x + 12, m_khungBangKiemThu.y + 44,
                         m_khungBangKiemThu.rong - 24, m_khungBangKiemThu.cao - 128);
    veHCNToMauGL(thanBang, MauSac(9, 14, 26));
    veVienHCNGL(thanBang, GD_VIEN_THANH, 1.0f);

    int dongY = thanBang.y + thanBang.cao - 18;
    if (!m_coBaoCao) {
        veChu(static_cast<float>(thanBang.x + 12), static_cast<float>(dongY),
              "Click a test option above to run live verification:",
              GD_CHU_MO, GLUT_BITMAP_HELVETICA_12);
        veChu(static_cast<float>(thanBang.x + 12), static_cast<float>(dongY - 22),
              "- Transform : 9 tests (3x3 2D Matrices)",
              GD_CHU_SANG, GLUT_BITMAP_HELVETICA_10);
        veChu(static_cast<float>(thanBang.x + 12), static_cast<float>(dongY - 38),
              "- Clip & IO : 5 tests (Cohen-Sutherland, Undo/Redo, Save/Load)",
              GD_CHU_SANG, GLUT_BITMAP_HELVETICA_10);
        veChu(static_cast<float>(thanBang.x + 12), static_cast<float>(dongY - 54),
              "- QA All    : 6 tests (Bresenham, Midpoint, Flood/Boundary Fill)",
              GD_CHU_SANG, GLUT_BITMAP_HELVETICA_10);
        veChu(static_cast<float>(thanBang.x + 12), static_cast<float>(dongY - 70),
              "- Run All   : Run all 20 automated tests together",
              GD_CHU_SANG, GLUT_BITMAP_HELVETICA_10);
    } else {
        veChu(static_cast<float>(thanBang.x + 10), static_cast<float>(dongY),
              "Suite: " + m_baoCaoCuoi.tenBo,
              MauSac(196, 181, 253), GLUT_BITMAP_HELVETICA_12);
        dongY -= 20;

        for (size_t i = 0; i < m_baoCaoCuoi.danhSach.size(); ++i) {
            if (dongY < thanBang.y + 8) break;
            const KetQuaKiemThu& kq = m_baoCaoCuoi.danhSach[i];
            MauSac mauNhan = kq.dat ? GD_NHAN_LUC : GD_NHAN_DO;
            veChu(static_cast<float>(thanBang.x + 10), static_cast<float>(dongY),
                  kq.dat ? "[PASS]" : "[FAIL]", mauNhan, GLUT_BITMAP_HELVETICA_10);
            veChu(static_cast<float>(thanBang.x + 54), static_cast<float>(dongY),
                  kq.ten, GD_CHU_SANG, GLUT_BITMAP_HELVETICA_10);
            dongY -= 17;
        }
    }

    HinhChuNhat chanBang(m_khungBangKiemThu.x + 12, m_khungBangKiemThu.y + 10, m_khungBangKiemThu.rong - 24, 26);
    if (m_coBaoCao) {
        bool datHet = (m_baoCaoCuoi.soDat == m_baoCaoCuoi.tongSo);
        veHCNToMauGL(chanBang, datHet ? MauSac(6, 78, 59) : MauSac(127, 29, 29));
        veVienHCNGL(chanBang, datHet ? GD_NHAN_LUC : GD_NHAN_DO, 1.0f);
        char tongKet[96];
        std::snprintf(tongKet, sizeof(tongKet), "Result: %d / %d PASSED (%s)",
                      m_baoCaoCuoi.soDat, m_baoCaoCuoi.tongSo,
                      datHet ? "ALL TESTS PASSED" : "SOME FAILED");
        veChu(static_cast<float>(chanBang.x + 12), static_cast<float>(chanBang.y + 8),
              tongKet, GD_CHU_SANG, GLUT_BITMAP_HELVETICA_12);
    } else {
        veHCNToMauGL(chanBang, MauSac(30, 41, 59));
        veChu(static_cast<float>(chanBang.x + 12), static_cast<float>(chanBang.y + 8),
              "Status: Ready (0 tests run yet)", GD_CHU_MO, GLUT_BITMAP_HELVETICA_10);
    }
}

bool QuanLyGiaoDien::capNhatDiChuot(int bangVeX, int bangVeY) {
    MaNutBam nutMoi = NUT_KHONG;
    int oMauMoi = -1;

    for (size_t i = 0; i < m_dsNutTren.size(); ++i) {
        if (diemNamTrongHCN(bangVeX, bangVeY, m_dsNutTren[i].khung)) {
            nutMoi = m_dsNutTren[i].ma;
            break;
        }
    }
    if (nutMoi == NUT_KHONG) {
        for (size_t i = 0; i < m_dsNutDuoi.size(); ++i) {
            if (diemNamTrongHCN(bangVeX, bangVeY, m_dsNutDuoi[i].khung)) {
                nutMoi = m_dsNutDuoi[i].ma;
                break;
            }
        }
    }
    if (nutMoi == NUT_KHONG && m_moBangKiemThu) {
        for (size_t i = 0; i < m_dsNutBangKiemThu.size(); ++i) {
            if (diemNamTrongHCN(bangVeX, bangVeY, m_dsNutBangKiemThu[i].khung)) {
                nutMoi = m_dsNutBangKiemThu[i].ma;
                break;
            }
        }
    }
    if (nutMoi == NUT_KHONG) {
        for (size_t i = 0; i < m_dsOMau.size(); ++i) {
            if (diemNamTrongHCN(bangVeX, bangVeY, m_dsOMau[i].khung)) {
                oMauMoi = static_cast<int>(i);
                break;
            }
        }
    }

    bool coThayDoi = (nutMoi != m_maNutDiChuot) || (oMauMoi != m_chiSoOMauDiChuot);
    m_maNutDiChuot = nutMoi;
    m_chiSoOMauDiChuot = oMauMoi;
    return coThayDoi;
}

bool QuanLyGiaoDien::diemNamTrongGiaoDien(int bangVeX, int bangVeY, int caoCuaSo) const {
    if (m_moBangKiemThu && diemNamTrongHCN(bangVeX, bangVeY, m_khungBangKiemThu)) {
        return true;
    }
    return (bangVeY < CHIEU_CAO_THANH_DUOI) || (bangVeY >= caoCuaSo - CHIEU_CAO_THANH_TREN);
}

bool QuanLyGiaoDien::xuLyClick(int bangVeX, int bangVeY, TrangThaiUngDung& trangThai, MaNutBam& maNutDuocClick) {
    maNutDuocClick = NUT_KHONG;

    if (m_moBangKiemThu) {
        for (size_t i = 0; i < m_dsNutBangKiemThu.size(); ++i) {
            if (diemNamTrongHCN(bangVeX, bangVeY, m_dsNutBangKiemThu[i].khung)) {
                maNutDuocClick = m_dsNutBangKiemThu[i].ma;
                break;
            }
        }
        if (maNutDuocClick == NUT_KT_DONG) {
            m_moBangKiemThu = false;
            trangThai.thongBaoTrangThai = "Da dong bang kiem thu";
            return true;
        }
        if (maNutDuocClick != NUT_KHONG) {
            return true;
        }
        if (diemNamTrongHCN(bangVeX, bangVeY, m_khungBangKiemThu)) {
            return true;
        }
    }

    for (size_t i = 0; i < m_dsNutTren.size(); ++i) {
        if (diemNamTrongHCN(bangVeX, bangVeY, m_dsNutTren[i].khung)) {
            maNutDuocClick = m_dsNutTren[i].ma;
            break;
        }
    }
    if (maNutDuocClick == NUT_KHONG) {
        for (size_t i = 0; i < m_dsNutDuoi.size(); ++i) {
            if (diemNamTrongHCN(bangVeX, bangVeY, m_dsNutDuoi[i].khung)) {
                maNutDuocClick = m_dsNutDuoi[i].ma;
                break;
            }
        }
    }

    if (maNutDuocClick == NUT_KHONG) {
        for (size_t i = 0; i < m_dsOMau.size(); ++i) {
            if (diemNamTrongHCN(bangVeX, bangVeY, m_dsOMau[i].khung)) {
                trangThai.mauToHienTai = m_dsOMau[i].mau;
                trangThai.thongBaoTrangThai = "Mau to: " + m_dsOMau[i].ten;
                return true;
            }
        }
        return false;
    }

    switch (maNutDuocClick) {
        case NUT_HOAN_TAC:
        case NUT_LAM_LAI:
        case NUT_LUU:
        case NUT_TAI:
        case NUT_DAT_LAI:
            break;
        case NUT_KIEM_THU:
            m_moBangKiemThu = !m_moBangKiemThu;
            trangThai.thongBaoTrangThai = m_moBangKiemThu ? "Da mo bang kiem thu" : "Da dong bang kiem thu";
            break;
        case NUT_LUOI:
            trangThai.hienLuoi = !trangThai.hienLuoi;
            trangThai.thongBaoTrangThai = trangThai.hienLuoi ? "Bat luoi" : "Tat luoi";
            break;
        case NUT_XEN:
            trangThai.khungXen.dangBat = !trangThai.khungXen.dangBat;
            trangThai.thongBaoTrangThai = trangThai.khungXen.dangBat ? "Bat khung xen (keo 4 goc do)" : "Tat khung xen";
            break;
        case NUT_PHONG:
            trangThai.congCuHienTai = CC_PHONG;
            trangThai.thongBaoTrangThai = "Cong cu: Ve phong";
            break;
        case NUT_TUONG:
            trangThai.congCuHienTai = CC_TUONG;
            trangThai.thongBaoTrangThai = "Cong cu: Ve tuong";
            break;
        case NUT_CUA_DI:
            trangThai.congCuHienTai = CC_CUA_DI;
            trangThai.thongBaoTrangThai = "Cong cu: Dat cua di";
            break;
        case NUT_CUA_SO:
            trangThai.congCuHienTai = CC_CUA_SO;
            trangThai.thongBaoTrangThai = "Cong cu: Dat cua so";
            break;
        case NUT_TU:
            trangThai.congCuHienTai = CC_TU;
            trangThai.thongBaoTrangThai = "Cong cu: Dat noi that (Tab de doi loai)";
            break;
        case NUT_KICH_THUOC:
            trangThai.hienKichThuoc = !trangThai.hienKichThuoc;
            trangThai.thongBaoTrangThai = trangThai.hienKichThuoc ? "Hien kich thuoc" : "An kich thuoc";
            break;
        case NUT_TO_MAU:
            trangThai.congCuHienTai = CC_TO_MAU;
            trangThai.thongBaoTrangThai = "Cong cu: To mau phong";
            break;
        case NUT_CHON:
            trangThai.congCuHienTai = CC_CHON;
            trangThai.thongBaoTrangThai = "Cong cu: Chon doi tuong";
            break;
        default:
            break;
    }

    return true;
}

} // namespace mb2d
