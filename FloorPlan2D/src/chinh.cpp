#include "kieu_du_lieu.h"
#include "bang_ve.h"
#include "giao_dien.h"
#include "thuat_toan_ve.h"
#include "thuat_toan_bien_doi.h"
#include "thuat_toan_to_mau.h"
#include "thuat_toan_xen.h"
#include "quan_ly_tep_lich_su.h"
#include "trinh_kiem_thu.h"

#include <GL/glut.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Ham tuong thich khi lien ket libfreeglut_static.a voi TDM-GCC 4.9.2 (Dev-C++)
#if defined(__MINGW32__) && defined(FREEGLUT_STATIC) && (__GNUC__ < 6)
extern "C" {
    static FILE* __cdecl mb2d_ham_iob(unsigned chiSo) {
        return &__iob_func()[chiSo];
    }
    FILE* (__cdecl *__imp___acrt_iob_func)(unsigned) = mb2d_ham_iob;
}
#endif

using namespace mb2d;

namespace {
    const double SO_PI = 3.14159265358979323846;
    const double PIXEL_MOI_MET = 20.0; // 20px = 1.0m

    double khoangCachDiem(const Diem2D& a, const Diem2D& b) {
        double dx = b.x - a.x;
        double dy = b.y - a.y;
        return std::sqrt(dx * dx + dy * dy);
    }

    double diemGanNhatTrenDoan(const Diem2D& p, const Diem2D& a, const Diem2D& b,
                               Diem2D& diemGanNhat, double& heSoT) {
        double dx = b.x - a.x;
        double dy = b.y - a.y;
        double binhPhuongDai = dx * dx + dy * dy;
        if (binhPhuongDai < 1e-9) {
            diemGanNhat = a;
            heSoT = 0.0;
            return khoangCachDiem(p, a);
        }
        double t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / binhPhuongDai;
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;
        heSoT = t;
        diemGanNhat = Diem2D(a.x + t * dx, a.y + t * dy);
        return khoangCachDiem(p, diemGanNhat);
    }

    int sangPixel(double giaTri) {
        return static_cast<int>(std::floor(giaTri + 0.5));
    }
}

// ============================================================================
// Bien toan cuc
// ============================================================================
static int g_rongCuaSo = CHIEU_RONG_CUA_SO;
static int g_caoCuaSo  = CHIEU_CAO_CUA_SO;

static TrangThaiUngDung g_trangThai;
static BangVe           g_bangVe(CHIEU_RONG_CUA_SO, CHIEU_CAO_CUA_SO);
static QuanLyGiaoDien   g_giaoDien;
static QuanLyLichSu     g_lichSu(60);

// Trang thai ve / keo tuong tac
static bool   g_dangChoDiemCuoiTuong = false;
static Diem2D g_diemDauTuong;
static bool   g_dangKeoDoiTuong      = false;
static Diem2D g_viTriKeoTruoc;
static bool   g_hienNetDutNgoaiXen   = true;

// Tay cam 4 goc khung xen: -1=khong, 0=duoi-trai, 1=duoi-phai, 2=tren-phai, 3=tren-trai
static int    g_gocKhungXenDangKeo   = -1;

static const char* TEP_LUU_MAC_DINH  = "floorplan_save.txt";

// ============================================================================
// Chuyen doi toa do & Bat diem luoi
// ============================================================================
Diem2D manHinhSangBangVe(int chuotX, int chuotY) {
    return Diem2D(static_cast<double>(chuotX),
                  static_cast<double>(g_caoCuaSo - 1 - chuotY));
}

Diem2D batDiemLuoi(const Diem2D& diem, int buocLuoi) {
    if (buocLuoi <= 1) {
        return diem;
    }
    HinhChuNhat vung = g_bangVe.layVungVe();
    double tuongDoiX = diem.x - static_cast<double>(vung.x);
    double tuongDoiY = diem.y - static_cast<double>(vung.y);

    double batX = std::floor(tuongDoiX / buocLuoi + 0.5) * buocLuoi + static_cast<double>(vung.x);
    double batY = std::floor(tuongDoiY / buocLuoi + 0.5) * buocLuoi + static_cast<double>(vung.y);

    return Diem2D(batX, batY);
}

static Diem2D apDungBatLuoiNeuBat(const Diem2D& diem) {
    return g_trangThai.batDinhLuoi ? batDiemLuoi(diem, g_trangThai.buocLuoi) : diem;
}

// ============================================================================
// Chon doi tuong (Hit-Testing) & Xoa
// ============================================================================
static void boChonTatCa() {
    for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i)   g_trangThai.dsTuong[i].dangChon = false;
    for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i)   g_trangThai.dsCuaDi[i].dangChon = false;
    for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i)   g_trangThai.dsCuaSo[i].dangChon = false;
    for (size_t i = 0; i < g_trangThai.dsNoiThat.size(); ++i) g_trangThai.dsNoiThat[i].dangChon = false;
    g_trangThai.loaiDangChon = CHON_KHONG;
    g_trangThai.maDangChon   = -1;
}

static bool chonDoiTuongTai(const Diem2D& diemClick) {
    boChonTatCa();

    // 1. Kiem tra Cua di
    double khoangCachTotNhat = 16.0;
    int chiSoTotNhat = -1;
    for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
        const CuaDi& cua = g_trangThai.dsCuaDi[i];
        Diem2D hinhChieu;
        double t = 0.0;
        double kcKhung = diemGanNhatTrenDoan(diemClick, cua.banLe, cua.diemCuoi, hinhChieu, t);

        double rad = cua.gocKetThuc * SO_PI / 180.0;
        Diem2D dauCanh(cua.banLe.x + cua.banKinh * std::cos(rad),
                       cua.banLe.y + cua.banKinh * std::sin(rad));
        double kcCanh = diemGanNhatTrenDoan(diemClick, cua.banLe, dauCanh, hinhChieu, t);
        double kc = std::min(kcKhung, kcCanh);

        if (kc <= khoangCachTotNhat) {
            khoangCachTotNhat = kc;
            chiSoTotNhat = static_cast<int>(i);
        }
    }
    if (chiSoTotNhat >= 0) {
        g_trangThai.dsCuaDi[chiSoTotNhat].dangChon = true;
        g_trangThai.loaiDangChon = CHON_CUA_DI;
        g_trangThai.maDangChon   = g_trangThai.dsCuaDi[chiSoTotNhat].ma;
        g_trangThai.thongBaoTrangThai = "Da chon Cua di (Keo/Mui ten, Q/E, +/-, F, Del)";
        return true;
    }

    // 2. Kiem tra Cua so
    khoangCachTotNhat = 15.0;
    chiSoTotNhat = -1;
    for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
        Diem2D hinhChieu;
        double t = 0.0;
        double kc = diemGanNhatTrenDoan(diemClick, g_trangThai.dsCuaSo[i].d1, g_trangThai.dsCuaSo[i].d2, hinhChieu, t);
        if (kc <= khoangCachTotNhat) {
            khoangCachTotNhat = kc;
            chiSoTotNhat = static_cast<int>(i);
        }
    }
    if (chiSoTotNhat >= 0) {
        g_trangThai.dsCuaSo[chiSoTotNhat].dangChon = true;
        g_trangThai.loaiDangChon = CHON_CUA_SO;
        g_trangThai.maDangChon   = g_trangThai.dsCuaSo[chiSoTotNhat].ma;
        g_trangThai.thongBaoTrangThai = "Da chon Cua so (Keo/Mui ten, Q/E, +/-, F, Del)";
        return true;
    }

    // 3. Kiem tra Noi that
    for (int i = static_cast<int>(g_trangThai.dsNoiThat.size()) - 1; i >= 0; --i) {
        const NoiThat& nt = g_trangThai.dsNoiThat[i];
        bool trung = false;
        if (nt.loai == NT_BAN_TRON) {
            trung = (khoangCachDiem(diemClick, nt.tam) <= nt.banKinh + 8.0);
        } else if (nt.loai == NT_BAN_BAU_DUC || nt.loai == NT_BON_RUA) {
            double rx = std::max(8.0, nt.rong * 0.5 + 6.0);
            double ry = std::max(8.0, nt.cao * 0.5 + 6.0);
            double dx = (diemClick.x - nt.tam.x) / rx;
            double dy = (diemClick.y - nt.tam.y) / ry;
            trung = (dx * dx + dy * dy <= 1.0);
        } else {
            Diem2D cucBo = quayDiemQuanhTam(diemClick, -nt.gocDo, nt.tam);
            double nuaRong = nt.rong * 0.5 + 8.0;
            double nuaCao  = nt.cao * 0.5 + 8.0;
            trung = (std::fabs(cucBo.x - nt.tam.x) <= nuaRong && std::fabs(cucBo.y - nt.tam.y) <= nuaCao);
        }

        if (trung) {
            g_trangThai.dsNoiThat[i].dangChon = true;
            g_trangThai.loaiDangChon = CHON_NOI_THAT;
            g_trangThai.maDangChon   = g_trangThai.dsNoiThat[i].ma;
            g_trangThai.thongBaoTrangThai = "Da chon Noi that (Keo/Mui ten, Q/E, +/-, F, Del)";
            return true;
        }
    }

    // 4. Kiem tra Tuong
    khoangCachTotNhat = 14.0;
    chiSoTotNhat = -1;
    for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
        Diem2D hinhChieu;
        double t = 0.0;
        double kc = diemGanNhatTrenDoan(diemClick, g_trangThai.dsTuong[i].d1, g_trangThai.dsTuong[i].d2, hinhChieu, t);
        if (kc <= khoangCachTotNhat) {
            khoangCachTotNhat = kc;
            chiSoTotNhat = static_cast<int>(i);
        }
    }
    if (chiSoTotNhat >= 0) {
        g_trangThai.dsTuong[chiSoTotNhat].dangChon = true;
        g_trangThai.loaiDangChon = CHON_TUONG;
        g_trangThai.maDangChon   = g_trangThai.dsTuong[chiSoTotNhat].ma;
        g_trangThai.thongBaoTrangThai = "Da chon Tuong (Keo/Mui ten, Q/E, +/-, F, Del)";
        return true;
    }

    g_trangThai.thongBaoTrangThai = "Khong co doi tuong tai vi tri click";
    return false;
}

static void xoaDoiTuongDangChon() {
    if (g_trangThai.loaiDangChon == CHON_KHONG) {
        g_trangThai.thongBaoTrangThai = "Hay chon mot doi tuong truoc khi xoa";
        return;
    }

    g_lichSu.luuBanSao(g_trangThai);

    if (g_trangThai.loaiDangChon == CHON_TUONG) {
        for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
            if (g_trangThai.dsTuong[i].ma == g_trangThai.maDangChon) {
                g_trangThai.dsTuong.erase(g_trangThai.dsTuong.begin() + i);
                g_trangThai.thongBaoTrangThai = "Da xoa Tuong";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_DI) {
        for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
            if (g_trangThai.dsCuaDi[i].ma == g_trangThai.maDangChon) {
                g_trangThai.dsCuaDi.erase(g_trangThai.dsCuaDi.begin() + i);
                g_trangThai.thongBaoTrangThai = "Da xoa Cua di";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_SO) {
        for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
            if (g_trangThai.dsCuaSo[i].ma == g_trangThai.maDangChon) {
                g_trangThai.dsCuaSo.erase(g_trangThai.dsCuaSo.begin() + i);
                g_trangThai.thongBaoTrangThai = "Da xoa Cua so";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_NOI_THAT) {
        for (size_t i = 0; i < g_trangThai.dsNoiThat.size(); ++i) {
            if (g_trangThai.dsNoiThat[i].ma == g_trangThai.maDangChon) {
                g_trangThai.dsNoiThat.erase(g_trangThai.dsNoiThat.begin() + i);
                g_trangThai.thongBaoTrangThai = "Da xoa Noi that";
                break;
            }
        }
    }

    boChonTatCa();
}

// ============================================================================
// Bien doi 2D tuong tac tren doi tuong dang chon
// ============================================================================
static void apDungMaTranChoCuaGanTuong(int maTuong, const MaTran3x3& maTran, bool latCua = false) {
    if (maTuong <= 0) return;
    for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
        if (g_trangThai.dsCuaDi[i].maTuong == maTuong) {
            bienDoiCuaDi(g_trangThai.dsCuaDi[i], maTran, latCua);
        }
    }
    for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
        if (g_trangThai.dsCuaSo[i].maTuong == maTuong) {
            bienDoiCuaSo(g_trangThai.dsCuaSo[i], maTran);
        }
    }
}

static bool namTrongGioiHanBangVe(const Diem2D& diem) {
    HinhChuNhat vung = g_bangVe.layVungVe();
    return diem.x >= vung.x + 4 && diem.x <= vung.x + vung.rong - 4 &&
           diem.y >= vung.y + 26 && diem.y <= vung.y + vung.cao - 4;
}

static void tinhTienDangChon(double tx, double ty, bool luuLichSu) {
    if (g_trangThai.loaiDangChon == CHON_KHONG) return;
    MaTran3x3 maTran = taoMaTranTinhTien(tx, ty);

    if (g_trangThai.loaiDangChon == CHON_TUONG) {
        for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
            if (g_trangThai.dsTuong[i].ma == g_trangThai.maDangChon) {
                Diem2D moi1 = apDungMaTran(maTran, g_trangThai.dsTuong[i].d1);
                Diem2D moi2 = apDungMaTran(maTran, g_trangThai.dsTuong[i].d2);
                if (!namTrongGioiHanBangVe(moi1) && !namTrongGioiHanBangVe(moi2)) return;
                if (luuLichSu) g_lichSu.luuBanSao(g_trangThai);
                bienDoiTuong(g_trangThai.dsTuong[i], maTran);
                apDungMaTranChoCuaGanTuong(g_trangThai.dsTuong[i].ma, maTran, false);
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_DI) {
        for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
            if (g_trangThai.dsCuaDi[i].ma == g_trangThai.maDangChon) {
                Diem2D banLeMoi = apDungMaTran(maTran, g_trangThai.dsCuaDi[i].banLe);
                if (!namTrongGioiHanBangVe(banLeMoi)) return;
                if (luuLichSu) g_lichSu.luuBanSao(g_trangThai);
                bienDoiCuaDi(g_trangThai.dsCuaDi[i], maTran, false);
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_SO) {
        for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
            if (g_trangThai.dsCuaSo[i].ma == g_trangThai.maDangChon) {
                Diem2D moi1 = apDungMaTran(maTran, g_trangThai.dsCuaSo[i].d1);
                Diem2D moi2 = apDungMaTran(maTran, g_trangThai.dsCuaSo[i].d2);
                if (!namTrongGioiHanBangVe(moi1) && !namTrongGioiHanBangVe(moi2)) return;
                if (luuLichSu) g_lichSu.luuBanSao(g_trangThai);
                bienDoiCuaSo(g_trangThai.dsCuaSo[i], maTran);
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_NOI_THAT) {
        for (size_t i = 0; i < g_trangThai.dsNoiThat.size(); ++i) {
            if (g_trangThai.dsNoiThat[i].ma == g_trangThai.maDangChon) {
                Diem2D tamMoi = apDungMaTran(maTran, g_trangThai.dsNoiThat[i].tam);
                if (!namTrongGioiHanBangVe(tamMoi)) return;
                if (luuLichSu) g_lichSu.luuBanSao(g_trangThai);
                bienDoiNoiThat(g_trangThai.dsNoiThat[i], maTran, 0.0, 1.0, 1.0);
                break;
            }
        }
    }
}

static void quayDangChon(double gocDo) {
    if (g_trangThai.loaiDangChon == CHON_KHONG) return;
    g_lichSu.luuBanSao(g_trangThai);

    if (g_trangThai.loaiDangChon == CHON_TUONG) {
        for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
            if (g_trangThai.dsTuong[i].ma == g_trangThai.maDangChon) {
                Diem2D tam = layTamTuong(g_trangThai.dsTuong[i]);
                MaTran3x3 maTran = taoMaTranQuayQuanhTam(gocDo, tam);
                bienDoiTuong(g_trangThai.dsTuong[i], maTran);
                apDungMaTranChoCuaGanTuong(g_trangThai.dsTuong[i].ma, maTran, false);
                g_trangThai.thongBaoTrangThai = "Da quay Tuong (+ cua gan kem) quanh tam";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_DI) {
        for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
            if (g_trangThai.dsCuaDi[i].ma == g_trangThai.maDangChon) {
                Diem2D tam = g_trangThai.dsCuaDi[i].banLe;
                bienDoiCuaDi(g_trangThai.dsCuaDi[i], taoMaTranQuayQuanhTam(gocDo, tam), false);
                g_trangThai.thongBaoTrangThai = "Da quay Cua di quanh ban le";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_SO) {
        for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
            if (g_trangThai.dsCuaSo[i].ma == g_trangThai.maDangChon) {
                Diem2D tam((g_trangThai.dsCuaSo[i].d1.x + g_trangThai.dsCuaSo[i].d2.x) * 0.5,
                           (g_trangThai.dsCuaSo[i].d1.y + g_trangThai.dsCuaSo[i].d2.y) * 0.5);
                bienDoiCuaSo(g_trangThai.dsCuaSo[i], taoMaTranQuayQuanhTam(gocDo, tam));
                g_trangThai.thongBaoTrangThai = "Da quay Cua so quanh tam";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_NOI_THAT) {
        for (size_t i = 0; i < g_trangThai.dsNoiThat.size(); ++i) {
            if (g_trangThai.dsNoiThat[i].ma == g_trangThai.maDangChon) {
                bienDoiNoiThat(g_trangThai.dsNoiThat[i], taoMaTranDonVi(), gocDo, 1.0, 1.0);
                g_trangThai.thongBaoTrangThai = "Da quay Noi that quanh tam";
                break;
            }
        }
    }
}

static void tyLeDangChon(double heSo) {
    if (g_trangThai.loaiDangChon == CHON_KHONG || heSo <= 0.0) return;

    if (g_trangThai.loaiDangChon == CHON_TUONG) {
        for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
            if (g_trangThai.dsTuong[i].ma == g_trangThai.maDangChon) {
                double doDai = khoangCachDiem(g_trangThai.dsTuong[i].d1, g_trangThai.dsTuong[i].d2);
                if ((heSo < 1.0 && doDai < 20.0) || (heSo > 1.0 && doDai > 1000.0)) return;
                g_lichSu.luuBanSao(g_trangThai);
                Diem2D tam = layTamTuong(g_trangThai.dsTuong[i]);
                MaTran3x3 maTran = taoMaTranTyLeQuanhTam(heSo, heSo, tam);
                bienDoiTuong(g_trangThai.dsTuong[i], maTran);
                apDungMaTranChoCuaGanTuong(g_trangThai.dsTuong[i].ma, maTran, false);
                g_trangThai.thongBaoTrangThai = (heSo > 1.0) ? "Phong to Tuong" : "Thu nho Tuong";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_DI) {
        for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
            if (g_trangThai.dsCuaDi[i].ma == g_trangThai.maDangChon) {
                double bk = g_trangThai.dsCuaDi[i].banKinh;
                if ((heSo < 1.0 && bk < 20.0) || (heSo > 1.0 && bk > 160.0)) return;
                g_lichSu.luuBanSao(g_trangThai);
                Diem2D tam = g_trangThai.dsCuaDi[i].banLe;
                bienDoiCuaDi(g_trangThai.dsCuaDi[i], taoMaTranTyLeQuanhTam(heSo, heSo, tam), false);
                g_trangThai.thongBaoTrangThai = (heSo > 1.0) ? "Phong to Cua di" : "Thu nho Cua di";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_SO) {
        for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
            if (g_trangThai.dsCuaSo[i].ma == g_trangThai.maDangChon) {
                double doDai = khoangCachDiem(g_trangThai.dsCuaSo[i].d1, g_trangThai.dsCuaSo[i].d2);
                if ((heSo < 1.0 && doDai < 20.0) || (heSo > 1.0 && doDai > 400.0)) return;
                g_lichSu.luuBanSao(g_trangThai);
                Diem2D tam((g_trangThai.dsCuaSo[i].d1.x + g_trangThai.dsCuaSo[i].d2.x) * 0.5,
                           (g_trangThai.dsCuaSo[i].d1.y + g_trangThai.dsCuaSo[i].d2.y) * 0.5);
                bienDoiCuaSo(g_trangThai.dsCuaSo[i], taoMaTranTyLeQuanhTam(heSo, heSo, tam));
                g_trangThai.thongBaoTrangThai = (heSo > 1.0) ? "Phong to Cua so" : "Thu nho Cua so";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_NOI_THAT) {
        for (size_t i = 0; i < g_trangThai.dsNoiThat.size(); ++i) {
            if (g_trangThai.dsNoiThat[i].ma == g_trangThai.maDangChon) {
                NoiThat& nt = g_trangThai.dsNoiThat[i];
                if (heSo < 1.0 && (nt.rong < 20.0 || nt.cao < 16.0 || nt.banKinh < 12.0)) return;
                if (heSo > 1.0 && (nt.rong > 300.0 || nt.cao > 250.0 || nt.banKinh > 140.0)) return;
                g_lichSu.luuBanSao(g_trangThai);
                bienDoiNoiThat(nt, taoMaTranDonVi(), 0.0, heSo, heSo);
                g_trangThai.thongBaoTrangThai = (heSo > 1.0) ? "Phong to Noi that" : "Thu nho Noi that";
                break;
            }
        }
    }
}

static void doiXungDangChon() {
    if (g_trangThai.loaiDangChon == CHON_KHONG) return;
    g_lichSu.luuBanSao(g_trangThai);

    if (g_trangThai.loaiDangChon == CHON_CUA_DI) {
        for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
            if (g_trangThai.dsCuaDi[i].ma == g_trangThai.maDangChon) {
                bienDoiCuaDi(g_trangThai.dsCuaDi[i], taoMaTranDonVi(), true);
                g_trangThai.thongBaoTrangThai = "Da lat chieu mo Cua di (Doi xung 2D)";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_TUONG) {
        for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
            if (g_trangThai.dsTuong[i].ma == g_trangThai.maDangChon) {
                Diem2D tam = layTamTuong(g_trangThai.dsTuong[i]);
                MaTran3x3 maTran = taoMaTranDoiXungDuongThang(tam, Diem2D(tam.x, tam.y + 100.0));
                bienDoiTuong(g_trangThai.dsTuong[i], maTran);
                apDungMaTranChoCuaGanTuong(g_trangThai.dsTuong[i].ma, maTran, true);
                g_trangThai.thongBaoTrangThai = "Da doi xung Tuong qua truc doc";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_CUA_SO) {
        for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
            if (g_trangThai.dsCuaSo[i].ma == g_trangThai.maDangChon) {
                Diem2D tam((g_trangThai.dsCuaSo[i].d1.x + g_trangThai.dsCuaSo[i].d2.x) * 0.5,
                           (g_trangThai.dsCuaSo[i].d1.y + g_trangThai.dsCuaSo[i].d2.y) * 0.5);
                MaTran3x3 maTran = taoMaTranDoiXungDuongThang(tam, Diem2D(tam.x, tam.y + 100.0));
                bienDoiCuaSo(g_trangThai.dsCuaSo[i], maTran);
                g_trangThai.thongBaoTrangThai = "Da doi xung Cua so qua truc doc";
                break;
            }
        }
    } else if (g_trangThai.loaiDangChon == CHON_NOI_THAT) {
        for (size_t i = 0; i < g_trangThai.dsNoiThat.size(); ++i) {
            if (g_trangThai.dsNoiThat[i].ma == g_trangThai.maDangChon) {
                g_trangThai.dsNoiThat[i].gocDo = -g_trangThai.dsNoiThat[i].gocDo;
                g_trangThai.thongBaoTrangThai = "Da doi xung huong Noi that";
                break;
            }
        }
    }
}

// ============================================================================
// Kiem tra tay cam 4 goc khung xen hinh
// ============================================================================
static int kiemTraGocKhungXen(const Diem2D& diem) {
    if (!g_trangThai.khungXen.dangBat) return -1;
    const Diem2D dsGoc[4] = {
        Diem2D(g_trangThai.khungXen.xMin, g_trangThai.khungXen.yMin),
        Diem2D(g_trangThai.khungXen.xMax, g_trangThai.khungXen.yMin),
        Diem2D(g_trangThai.khungXen.xMax, g_trangThai.khungXen.yMax),
        Diem2D(g_trangThai.khungXen.xMin, g_trangThai.khungXen.yMax)
    };
    for (int i = 0; i < 4; ++i) {
        if (khoangCachDiem(diem, dsGoc[i]) <= 14.0) {
            return i;
        }
    }
    return -1;
}

static void capNhatGocKhungXen(int chiSoGoc, const Diem2D& diem) {
    HinhChuNhat vung = g_bangVe.layVungVe();
    int px = std::max(vung.x + 10, std::min(vung.x + vung.rong - 10, sangPixel(diem.x)));
    int py = std::max(vung.y + 10, std::min(vung.y + vung.cao - 10, sangPixel(diem.y)));
    const int kichThuocToiThieu = 40;

    if (chiSoGoc == 0) {
        g_trangThai.khungXen.xMin = std::min(px, g_trangThai.khungXen.xMax - kichThuocToiThieu);
        g_trangThai.khungXen.yMin = std::min(py, g_trangThai.khungXen.yMax - kichThuocToiThieu);
    } else if (chiSoGoc == 1) {
        g_trangThai.khungXen.xMax = std::max(px, g_trangThai.khungXen.xMin + kichThuocToiThieu);
        g_trangThai.khungXen.yMin = std::min(py, g_trangThai.khungXen.yMax - kichThuocToiThieu);
    } else if (chiSoGoc == 2) {
        g_trangThai.khungXen.xMax = std::max(px, g_trangThai.khungXen.xMin + kichThuocToiThieu);
        g_trangThai.khungXen.yMax = std::max(py, g_trangThai.khungXen.yMin + kichThuocToiThieu);
    } else if (chiSoGoc == 3) {
        g_trangThai.khungXen.xMin = std::min(px, g_trangThai.khungXen.xMax - kichThuocToiThieu);
        g_trangThai.khungXen.yMax = std::max(py, g_trangThai.khungXen.yMin + kichThuocToiThieu);
    }
}

// ============================================================================
// Bat dinh Cua di / Cua so len tuong gan nhat & Dat noi that
// ============================================================================
struct KetQuaTimTuong {
    int chiSoTuong;
    Diem2D diemChieu;
    double khoangCach;

    KetQuaTimTuong() : chiSoTuong(-1), diemChieu(), khoangCach(1e9) {}
};

static KetQuaTimTuong timTuongGanNhat(const Diem2D& diem, double khoangCachToiDa) {
    KetQuaTimTuong totNhat;
    for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
        Diem2D chieu;
        double t = 0.0;
        double kc = diemGanNhatTrenDoan(diem, g_trangThai.dsTuong[i].d1, g_trangThai.dsTuong[i].d2, chieu, t);
        if (kc <= khoangCachToiDa && kc < totNhat.khoangCach) {
            totNhat.chiSoTuong = static_cast<int>(i);
            totNhat.diemChieu  = chieu;
            totNhat.khoangCach = kc;
        }
    }
    return totNhat;
}

static void datCuaDiTai(const Diem2D& diemClick) {
    g_lichSu.luuBanSao(g_trangThai);

    const double chieuDaiMacDinh = 48.0;
    KetQuaTimTuong kq = timTuongGanNhat(diemClick, 30.0);

    CuaDi cua;
    cua.ma = g_trangThai.maTiepTheo++;
    cua.mau = BangMau::CUA_DI_CAM;
    cua.huongMo = 1;

    if (kq.chiSoTuong >= 0) {
        const Tuong& t = g_trangThai.dsTuong[kq.chiSoTuong];
        double daiTuong = khoangCachDiem(t.d1, t.d2);
        if (daiTuong < 12.0) return;

        double ux = (t.d2.x - t.d1.x) / daiTuong;
        double uy = (t.d2.y - t.d1.y) / daiTuong;
        double dai = std::min(chieuDaiMacDinh, daiTuong * 0.7);

        double viTriChieu = (kq.diemChieu.x - t.d1.x) * ux + (kq.diemChieu.y - t.d1.y) * uy;
        double nua = dai * 0.5;
        if (viTriChieu < nua) viTriChieu = nua;
        if (viTriChieu > daiTuong - nua) viTriChieu = daiTuong - nua;

        cua.maTuong  = t.ma;
        cua.banLe    = Diem2D(t.d1.x + (viTriChieu - nua) * ux, t.d1.y + (viTriChieu - nua) * uy);
        cua.diemCuoi = Diem2D(t.d1.x + (viTriChieu + nua) * ux, t.d1.y + (viTriChieu + nua) * uy);
        cua.banKinh  = dai;

        double gocGoc = std::atan2(uy, ux) * 180.0 / SO_PI;
        cua.gocBatDau  = gocGoc;
        cua.gocKetThuc = gocGoc + 90.0;
        g_trangThai.thongBaoTrangThai = "Da dat Cua di bat dinh len tuong";
    } else {
        Diem2D p = apDungBatLuoiNeuBat(diemClick);
        cua.maTuong    = -1;
        cua.banLe      = p;
        cua.diemCuoi   = Diem2D(p.x + chieuDaiMacDinh, p.y);
        cua.banKinh    = chieuDaiMacDinh;
        cua.gocBatDau  = 0.0;
        cua.gocKetThuc = 90.0;
        g_trangThai.thongBaoTrangThai = "Da dat Cua di doc lap";
    }

    g_trangThai.dsCuaDi.push_back(cua);
}

static void datCuaSoTai(const Diem2D& diemClick) {
    g_lichSu.luuBanSao(g_trangThai);

    const double chieuDaiMacDinh = 64.0;
    KetQuaTimTuong kq = timTuongGanNhat(diemClick, 30.0);

    CuaSo cuaSo;
    cuaSo.ma    = g_trangThai.maTiepTheo++;
    cuaSo.doDay = 6;
    cuaSo.mau   = BangMau::CUA_SO_XANH;

    if (kq.chiSoTuong >= 0) {
        const Tuong& t = g_trangThai.dsTuong[kq.chiSoTuong];
        double daiTuong = khoangCachDiem(t.d1, t.d2);
        if (daiTuong < 12.0) return;

        double ux = (t.d2.x - t.d1.x) / daiTuong;
        double uy = (t.d2.y - t.d1.y) / daiTuong;
        double dai = std::min(chieuDaiMacDinh, daiTuong * 0.75);

        double viTriChieu = (kq.diemChieu.x - t.d1.x) * ux + (kq.diemChieu.y - t.d1.y) * uy;
        double nua = dai * 0.5;
        if (viTriChieu < nua) viTriChieu = nua;
        if (viTriChieu > daiTuong - nua) viTriChieu = daiTuong - nua;

        cuaSo.maTuong = t.ma;
        cuaSo.d1 = Diem2D(t.d1.x + (viTriChieu - nua) * ux, t.d1.y + (viTriChieu - nua) * uy);
        cuaSo.d2 = Diem2D(t.d1.x + (viTriChieu + nua) * ux, t.d1.y + (viTriChieu + nua) * uy);
        g_trangThai.thongBaoTrangThai = "Da dat Cua so bat dinh len tuong";
    } else {
        Diem2D p = apDungBatLuoiNeuBat(diemClick);
        cuaSo.maTuong = -1;
        cuaSo.d1 = Diem2D(p.x - chieuDaiMacDinh * 0.5, p.y);
        cuaSo.d2 = Diem2D(p.x + chieuDaiMacDinh * 0.5, p.y);
        g_trangThai.thongBaoTrangThai = "Da dat Cua so doc lap";
    }

    g_trangThai.dsCuaSo.push_back(cuaSo);
}

static void datNoiThatTai(const Diem2D& diemBatLuoi) {
    g_lichSu.luuBanSao(g_trangThai);

    NoiThat nt;
    nt.ma   = g_trangThai.maTiepTheo++;
    nt.loai = g_trangThai.loaiNoiThatHienTai;
    nt.tam  = diemBatLuoi;
    nt.mau  = BangMau::NOI_THAT;

    if (nt.loai == NT_TU) {
        nt.rong = 80.0;
        nt.cao  = 36.0;
        g_trangThai.thongBaoTrangThai = "Da dat Tu (Tab de doi loai noi that)";
    } else if (nt.loai == NT_BAN_TRON) {
        nt.banKinh = 34.0;
        g_trangThai.thongBaoTrangThai = "Da dat Ban tron (Midpoint Circle)";
    } else {
        nt.rong = 96.0;
        nt.cao  = 56.0;
        g_trangThai.thongBaoTrangThai = "Da dat Ban bau duc (Midpoint Ellipse)";
    }

    g_trangThai.dsNoiThat.push_back(nt);
}

// ============================================================================
// Nap can ho mau Future_Apartment (Phim M)
// ============================================================================
static void taiCanHoMau(bool luuLichSu = false) {
    if (luuLichSu) {
        g_lichSu.luuBanSao(g_trangThai);
    }

    g_trangThai.dsTuong.clear();
    g_trangThai.dsCuaDi.clear();
    g_trangThai.dsCuaSo.clear();
    g_trangThai.dsNoiThat.clear();
    g_trangThai.dsHatGiongPhong.clear();
    g_trangThai.dsNhanPhong.clear();
    boChonTatCa();
    g_trangThai.maTiepTheo      = 1;
    g_trangThai.soPhongTiepTheo = 1;

    g_trangThai.khungXen.xMin = 340;
    g_trangThai.khungXen.yMin = 224;
    g_trangThai.khungXen.xMax = 820;
    g_trangThai.khungXen.yMax = 584;

    int maTuongDuoi = g_trangThai.maTiepTheo++;
    int maTuongPhai = g_trangThai.maTiepTheo++;
    int maTuongTren = g_trangThai.maTiepTheo++;
    int maTuongTrai = g_trangThai.maTiepTheo++;
    g_trangThai.dsTuong.push_back(Tuong(maTuongDuoi, Diem2D(220, 164), Diem2D(940, 164), 6));
    g_trangThai.dsTuong.push_back(Tuong(maTuongPhai, Diem2D(940, 164), Diem2D(940, 644), 6));
    g_trangThai.dsTuong.push_back(Tuong(maTuongTren, Diem2D(940, 644), Diem2D(220, 644), 6));
    g_trangThai.dsTuong.push_back(Tuong(maTuongTrai, Diem2D(220, 644), Diem2D(220, 164), 6));

    int maTuongGiuaNgang = g_trangThai.maTiepTheo++;
    int maTuongNguWC     = g_trangThai.maTiepTheo++;
    int maTuongWCBep     = g_trangThai.maTiepTheo++;
    int maTuongKhachHoc  = g_trangThai.maTiepTheo++;
    g_trangThai.dsTuong.push_back(Tuong(maTuongGiuaNgang, Diem2D(220, 404), Diem2D(940, 404), 5));
    g_trangThai.dsTuong.push_back(Tuong(maTuongNguWC,     Diem2D(500, 404), Diem2D(500, 644), 5));
    g_trangThai.dsTuong.push_back(Tuong(maTuongWCBep,     Diem2D(660, 404), Diem2D(660, 644), 5));
    g_trangThai.dsTuong.push_back(Tuong(maTuongKhachHoc,  Diem2D(620, 164), Diem2D(620, 404), 5));

    g_trangThai.dsNhanPhong.push_back(NhanPhong(g_trangThai.maTiepTheo++, "Living Room", Diem2D(420, 210)));
    g_trangThai.dsNhanPhong.push_back(NhanPhong(g_trangThai.maTiepTheo++, "Bedroom 1",   Diem2D(360, 470)));
    g_trangThai.dsNhanPhong.push_back(NhanPhong(g_trangThai.maTiepTheo++, "WC",          Diem2D(580, 470)));
    g_trangThai.dsNhanPhong.push_back(NhanPhong(g_trangThai.maTiepTheo++, "Kitchen",     Diem2D(800, 450)));
    g_trangThai.dsNhanPhong.push_back(NhanPhong(g_trangThai.maTiepTheo++, "Study",       Diem2D(760, 210)));
    g_trangThai.soPhongTiepTheo = 6;

    auto themCuaDi = [&](int maTuongChu, Diem2D banLe, Diem2D diemCuoi, int huongMo) {
        CuaDi c;
        c.ma       = g_trangThai.maTiepTheo++;
        c.maTuong  = maTuongChu;
        c.banLe    = banLe;
        c.diemCuoi = diemCuoi;
        c.banKinh  = khoangCachDiem(banLe, diemCuoi);
        c.huongMo  = huongMo;
        double goc = std::atan2(diemCuoi.y - banLe.y, diemCuoi.x - banLe.x) * 180.0 / SO_PI;
        c.gocBatDau  = goc;
        c.gocKetThuc = goc + (huongMo >= 0 ? 90.0 : -90.0);
        c.mau        = BangMau::CUA_DI_CAM;
        g_trangThai.dsCuaDi.push_back(c);
    };

    themCuaDi(maTuongDuoi,      Diem2D(280, 164), Diem2D(340, 164),  1);
    themCuaDi(maTuongGiuaNgang, Diem2D(400, 404), Diem2D(456, 404),  1);
    themCuaDi(maTuongGiuaNgang, Diem2D(540, 404), Diem2D(592, 404),  1);
    themCuaDi(maTuongGiuaNgang, Diem2D(700, 404), Diem2D(756, 404),  1);
    themCuaDi(maTuongKhachHoc,  Diem2D(620, 254), Diem2D(620, 310), -1);

    auto themCuaSo = [&](int maTuongChu, Diem2D d1, Diem2D d2) {
        CuaSo cs;
        cs.ma      = g_trangThai.maTiepTheo++;
        cs.maTuong = maTuongChu;
        cs.d1      = d1;
        cs.d2      = d2;
        cs.doDay   = 6;
        cs.mau     = BangMau::CUA_SO_XANH;
        g_trangThai.dsCuaSo.push_back(cs);
    };

    themCuaSo(maTuongDuoi, Diem2D(420, 164), Diem2D(560, 164));
    themCuaSo(maTuongTren, Diem2D(280, 644), Diem2D(420, 644));
    themCuaSo(maTuongTren, Diem2D(740, 644), Diem2D(880, 644));
    themCuaSo(maTuongPhai, Diem2D(940, 224), Diem2D(940, 344));

    NoiThat gheSofa;
    gheSofa.ma = g_trangThai.maTiepTheo++;
    gheSofa.loai = NT_TU;
    gheSofa.tam = Diem2D(280, 304);
    gheSofa.rong = 48.0;
    gheSofa.cao = 110.0;
    g_trangThai.dsNoiThat.push_back(gheSofa);

    NoiThat banTra;
    banTra.ma = g_trangThai.maTiepTheo++;
    banTra.loai = NT_BAN_TRON;
    banTra.tam = Diem2D(420, 304);
    banTra.banKinh = 36.0;
    g_trangThai.dsNoiThat.push_back(banTra);

    NoiThat tuQuanAo;
    tuQuanAo.ma = g_trangThai.maTiepTheo++;
    tuQuanAo.loai = NT_TU;
    tuQuanAo.tam = Diem2D(340, 584);
    tuQuanAo.rong = 130.0;
    tuQuanAo.cao = 40.0;
    g_trangThai.dsNoiThat.push_back(tuQuanAo);

    NoiThat bonRua;
    bonRua.ma = g_trangThai.maTiepTheo++;
    bonRua.loai = NT_BON_RUA;
    bonRua.tam = Diem2D(580, 564);
    bonRua.rong = 66.0;
    bonRua.cao = 42.0;
    g_trangThai.dsNoiThat.push_back(bonRua);

    NoiThat banAn;
    banAn.ma = g_trangThai.maTiepTheo++;
    banAn.loai = NT_BAN_BAU_DUC;
    banAn.tam = Diem2D(800, 534);
    banAn.rong = 116.0;
    banAn.cao = 64.0;
    g_trangThai.dsNoiThat.push_back(banAn);

    NoiThat banHoc;
    banHoc.ma = g_trangThai.maTiepTheo++;
    banHoc.loai = NT_TU;
    banHoc.tam = Diem2D(840, 294);
    banHoc.rong = 50.0;
    banHoc.cao = 104.0;
    g_trangThai.dsNoiThat.push_back(banHoc);

    g_trangThai.dsHatGiongPhong.push_back(HatGiongPhong(g_trangThai.maTiepTheo++, 260, 200, BangMau::PHONG_XANH_DUONG));
    g_trangThai.dsHatGiongPhong.push_back(HatGiongPhong(g_trangThai.maTiepTheo++, 260, 440, BangMau::PHONG_VANG_KEM));
    g_trangThai.dsHatGiongPhong.push_back(HatGiongPhong(g_trangThai.maTiepTheo++, 530, 440, BangMau::PHONG_HONG));
    g_trangThai.dsHatGiongPhong.push_back(HatGiongPhong(g_trangThai.maTiepTheo++, 700, 440, BangMau::PHONG_XANH_LA));
    g_trangThai.dsHatGiongPhong.push_back(HatGiongPhong(g_trangThai.maTiepTheo++, 660, 200, BangMau::PHONG_TIM));

    g_trangThai.thongBaoTrangThai = "Da nap Future_Apartment! (M: Mau, D: Kich thuoc, C/K: Xen, Z/Y: Hoan tac)";
}

// ============================================================================
// Ve doan thang co loc xen Cohen-Sutherland
// ============================================================================
static void veDoanThangCoXen(const Diem2D& d1, const Diem2D& d2,
                             int doDay, const MauSac& mau) {
    if (!g_trangThai.khungXen.dangBat) {
        veDoanThangDayBresenham(g_bangVe,
                                sangPixel(d1.x), sangPixel(d1.y),
                                sangPixel(d2.x), sangPixel(d2.y),
                                doDay, mau);
        return;
    }

    if (g_hienNetDutNgoaiXen) {
        veDoanThangNetDutBresenham(g_bangVe,
                                   sangPixel(d1.x), sangPixel(d1.y),
                                   sangPixel(d2.x), sangPixel(d2.y),
                                   BangMau::LUOI_CHINH, 4, 6);
    }

    Diem2D x1, x2;
    if (xenCohenSutherland(d1, d2, g_trangThai.khungXen, x1, x2)) {
        veDoanThangDayBresenham(g_bangVe,
                                sangPixel(x1.x), sangPixel(x1.y),
                                sangPixel(x2.x), sangPixel(x2.y),
                                doDay, mau);
    }
}

// ============================================================================
// Duong ong ve cac doi tuong
// ============================================================================
static void veKhungBienDeToMau() {
    for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
        const Tuong& t = g_trangThai.dsTuong[i];
        veDoanThangDayBresenham(g_bangVe,
                                sangPixel(t.d1.x), sangPixel(t.d1.y),
                                sangPixel(t.d2.x), sangPixel(t.d2.y),
                                t.doDay, t.mau);
    }
    for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
        const CuaSo& cs = g_trangThai.dsCuaSo[i];
        veDoanThangDayBresenham(g_bangVe,
                                sangPixel(cs.d1.x), sangPixel(cs.d1.y),
                                sangPixel(cs.d2.x), sangPixel(cs.d2.y),
                                cs.doDay, cs.mau);
    }
    for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
        const CuaDi& c = g_trangThai.dsCuaDi[i];
        veDoanThangDayBresenham(g_bangVe,
                                sangPixel(c.banLe.x), sangPixel(c.banLe.y),
                                sangPixel(c.diemCuoi.x), sangPixel(c.diemCuoi.y),
                                6, c.mau);
    }
}

static void veTatCaDoiTuong() {
    for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
        const Tuong& t = g_trangThai.dsTuong[i];
        MauSac mau = t.dangChon ? BangMau::CHON_NOI_BAT : t.mau;
        veDoanThangCoXen(t.d1, t.d2, t.doDay, mau);
        if (t.dangChon) {
            Diem2D tam = layTamTuong(t);
            g_bangVe.veDauThap(sangPixel(tam.x), sangPixel(tam.y), 5, BangMau::VIEN_XEN);
        }
    }

    for (size_t i = 0; i < g_trangThai.dsCuaSo.size(); ++i) {
        const CuaSo& cs = g_trangThai.dsCuaSo[i];
        MauSac mau = cs.dangChon ? BangMau::CHON_NOI_BAT : cs.mau;
        veDoanThangCoXen(cs.d1, cs.d2, cs.doDay, mau);
    }

    for (size_t i = 0; i < g_trangThai.dsCuaDi.size(); ++i) {
        const CuaDi& c = g_trangThai.dsCuaDi[i];
        MauSac mau = c.dangChon ? BangMau::CHON_NOI_BAT : c.mau;

        veDoanThangCoXen(c.banLe, c.diemCuoi, 4, mau);

        double rad = c.gocKetThuc * SO_PI / 180.0;
        Diem2D dauCanh(c.banLe.x + c.banKinh * std::cos(rad),
                       c.banLe.y + c.banKinh * std::sin(rad));
        veDoanThangCoXen(c.banLe, dauCanh, 3, mau);

        if (!g_trangThai.khungXen.dangBat || diemNamTrongKhungXen(c.banLe.x, c.banLe.y, g_trangThai.khungXen)) {
            veCungTronMidpoint(g_bangVe, sangPixel(c.banLe.x), sangPixel(c.banLe.y),
                               sangPixel(c.banKinh), c.gocBatDau, c.gocKetThuc, mau, false);
        }
    }

    for (size_t i = 0; i < g_trangThai.dsNoiThat.size(); ++i) {
        const NoiThat& nt = g_trangThai.dsNoiThat[i];
        MauSac mau = nt.dangChon ? BangMau::CHON_NOI_BAT : nt.mau;
        int cx = sangPixel(nt.tam.x);
        int cy = sangPixel(nt.tam.y);

        if (nt.loai == NT_BAN_TRON) {
            if (!g_trangThai.khungXen.dangBat || diemNamTrongKhungXen(nt.tam.x, nt.tam.y, g_trangThai.khungXen)) {
                int r = sangPixel(nt.banKinh);
                veHinhTronMidpoint(g_bangVe, cx, cy, r, mau);
                if (r > 6) {
                    veHinhTronMidpoint(g_bangVe, cx, cy, r - 4, mau);
                }
            }
        } else if (nt.loai == NT_BAN_BAU_DUC || nt.loai == NT_BON_RUA) {
            if (!g_trangThai.khungXen.dangBat || diemNamTrongKhungXen(nt.tam.x, nt.tam.y, g_trangThai.khungXen)) {
                int rx = sangPixel(nt.rong * 0.5);
                int ry = sangPixel(nt.cao * 0.5);
                veElipMidpoint(g_bangVe, cx, cy, rx, ry, mau);
                if (rx > 6 && ry > 6) {
                    veElipMidpoint(g_bangVe, cx, cy, rx - 5, ry - 5, mau);
                }
            }
        } else {
            double nuaRong = nt.rong * 0.5;
            double nuaCao  = nt.cao * 0.5;
            MaTran3x3 maTranQuay = taoMaTranQuayQuanhTam(nt.gocDo, nt.tam);
            Diem2D g0 = apDungMaTran(maTranQuay, Diem2D(nt.tam.x - nuaRong, nt.tam.y - nuaCao));
            Diem2D g1 = apDungMaTran(maTranQuay, Diem2D(nt.tam.x + nuaRong, nt.tam.y - nuaCao));
            Diem2D g2 = apDungMaTran(maTranQuay, Diem2D(nt.tam.x + nuaRong, nt.tam.y + nuaCao));
            Diem2D g3 = apDungMaTran(maTranQuay, Diem2D(nt.tam.x - nuaRong, nt.tam.y + nuaCao));

            veDoanThangCoXen(g0, g1, 2, mau);
            veDoanThangCoXen(g1, g2, 2, mau);
            veDoanThangCoXen(g2, g3, 2, mau);
            veDoanThangCoXen(g3, g0, 2, mau);
            veDoanThangCoXen(g0, g2, 1, mau);
            veDoanThangCoXen(g1, g3, 1, mau);
        }

        if (nt.dangChon) {
            g_bangVe.veDauThap(cx, cy, 5, BangMau::VIEN_XEN);
        }
    }
}

static void veXemTruoc() {
    if (!g_trangThai.chuotTrongBangVe) return;

    int hienTaiX = sangPixel(g_trangThai.viTriChuotBatLuoi.x);
    int hienTaiY = sangPixel(g_trangThai.viTriChuotBatLuoi.y);

    if (g_trangThai.congCuHienTai == CC_TUONG) {
        if (g_trangThai.dangKeo) {
            veDoanThangNetDutBresenham(g_bangVe,
                                       sangPixel(g_trangThai.diemBatDauKeo.x), sangPixel(g_trangThai.diemBatDauKeo.y),
                                       hienTaiX, hienTaiY, BangMau::CUA_SO_XANH, 8, 5);
        } else if (g_dangChoDiemCuoiTuong) {
            veDoanThangNetDutBresenham(g_bangVe,
                                       sangPixel(g_diemDauTuong.x), sangPixel(g_diemDauTuong.y),
                                       hienTaiX, hienTaiY, BangMau::CUA_SO_XANH, 8, 5);
        }
    } else if ((g_trangThai.congCuHienTai == CC_PHONG || g_trangThai.congCuHienTai == CC_VE_KHUNG_XEN) && g_trangThai.dangKeo) {
        int x1 = sangPixel(g_trangThai.diemBatDauKeo.x);
        int y1 = sangPixel(g_trangThai.diemBatDauKeo.y);
        MauSac mau = (g_trangThai.congCuHienTai == CC_VE_KHUNG_XEN) ? BangMau::VIEN_XEN : BangMau::CUA_SO_XANH;
        veDoanThangNetDutBresenham(g_bangVe, x1, y1, hienTaiX, y1, mau, 8, 5);
        veDoanThangNetDutBresenham(g_bangVe, hienTaiX, y1, hienTaiX, hienTaiY, mau, 8, 5);
        veDoanThangNetDutBresenham(g_bangVe, hienTaiX, hienTaiY, x1, hienTaiY, mau, 8, 5);
        veDoanThangNetDutBresenham(g_bangVe, x1, hienTaiY, x1, y1, mau, 8, 5);
    }
}

static void hienThiKichThuoc() {
    if (!g_trangThai.hienKichThuoc) return;

    const MauSac nenNhan(255, 255, 255);
    const MauSac vienNhan(148, 163, 184);

    for (size_t i = 0; i < g_trangThai.dsTuong.size(); ++i) {
        const Tuong& t = g_trangThai.dsTuong[i];
        Diem2D d1 = t.d1;
        Diem2D d2 = t.d2;

        if (g_trangThai.khungXen.dangBat) {
            if (!xenCohenSutherland(t.d1, t.d2, g_trangThai.khungXen, d1, d2)) {
                continue;
            }
        }

        double daiPx = khoangCachDiem(d1, d2);
        if (daiPx < 15.0) continue;

        double daiMet = daiPx / PIXEL_MOI_MET;
        char chuSoDo[24];
        std::snprintf(chuSoDo, sizeof(chuSoDo), "%.1fm", daiMet);

        double giuaX = (d1.x + d2.x) * 0.5;
        double giuaY = (d1.y + d2.y) * 0.5;
        double ux = (d2.x - d1.x) / daiPx;
        double uy = (d2.y - d1.y) / daiPx;

        double phapX = -uy;
        double phapY =  ux;
        int tx = sangPixel(giuaX + phapX * 16.0) - 14;
        int ty = sangPixel(giuaY + phapY * 16.0) - 5;

        HinhChuNhat khungNhan(tx - 3, ty - 3, 38, 16);
        veHCNToMauGL(khungNhan, nenNhan);
        veVienHCNGL(khungNhan, vienNhan, 1.0f);
        veChu(static_cast<float>(tx), static_cast<float>(ty + 1),
              chuSoDo, BangMau::CUA_SO_XANH, GLUT_BITMAP_HELVETICA_10);
    }
}

// ============================================================================
// Cac ham callback GLUT
// ============================================================================
static void xuLyHienThi() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Lop 1: Xoa bo dem diem anh
    g_bangVe.xoaNen(BangMau::NEN_BANG_VE);

    // Lop 2 & 3: Ve khung bien kin & To mau loang khong de quy
    veKhungBienDeToMau();
    for (size_t i = 0; i < g_trangThai.dsHatGiongPhong.size(); ++i) {
        const HatGiongPhong& hat = g_trangThai.dsHatGiongPhong[i];
        toMauLoangHangDoi(g_bangVe, hat.x, hat.y, hat.mauTo);
    }

    if (g_trangThai.khungXen.dangBat) {
        HinhChuNhat vungXen(
            g_trangThai.khungXen.xMin,
            g_trangThai.khungXen.yMin,
            g_trangThai.khungXen.xMax - g_trangThai.khungXen.xMin,
            g_trangThai.khungXen.yMax - g_trangThai.khungXen.yMin
        );
        g_bangVe.cheNgoaiHinhChuNhat(vungXen, BangMau::NEN_BANG_VE);
    }

    // Lop 4: Ve luoi tren phan nen chua to
    if (g_trangThai.hienLuoi) {
        g_bangVe.veLuoi(g_trangThai.buocLuoi, BangMau::LUOI_PHU, BangMau::LUOI_CHINH, true, BangMau::NEN_BANG_VE);
    }

    // Lop 5: Ve lai tuong, cua, noi that (co xen Cohen-Sutherland neu bat)
    veTatCaDoiTuong();

    // Lop 6: Xem truoc & dau thap bat luoi
    veXemTruoc();
    if (g_trangThai.chuotTrongBangVe) {
        g_bangVe.veDauThap(sangPixel(g_trangThai.viTriChuotBatLuoi.x),
                           sangPixel(g_trangThai.viTriChuotBatLuoi.y),
                           6, BangMau::CHON_NOI_BAT);
    }

    g_bangVe.hienThi();

    // Lop 7: Nhan phong & Kich thuoc
    for (size_t i = 0; i < g_trangThai.dsNhanPhong.size(); ++i) {
        const NhanPhong& nhan = g_trangThai.dsNhanPhong[i];
        if (!g_trangThai.khungXen.dangBat || diemNamTrongKhungXen(nhan.viTri.x, nhan.viTri.y, g_trangThai.khungXen)) {
            veChu(static_cast<float>(nhan.viTri.x - 28.0),
                  static_cast<float>(nhan.viTri.y - 4.0),
                  nhan.noiDung, BangMau::DEN, GLUT_BITMAP_HELVETICA_12);
        }
    }
    hienThiKichThuoc();

    if (g_trangThai.khungXen.dangBat) {
        HinhChuNhat vungXen(
            g_trangThai.khungXen.xMin,
            g_trangThai.khungXen.yMin,
            g_trangThai.khungXen.xMax - g_trangThai.khungXen.xMin,
            g_trangThai.khungXen.yMax - g_trangThai.khungXen.yMin
        );
        veVienHCNGL(vungXen, BangMau::VIEN_XEN, 2.0f);

        const int coGoc = 10;
        const int gx[4] = { g_trangThai.khungXen.xMin, g_trangThai.khungXen.xMax, g_trangThai.khungXen.xMax, g_trangThai.khungXen.xMin };
        const int gy[4] = { g_trangThai.khungXen.yMin, g_trangThai.khungXen.yMin, g_trangThai.khungXen.yMax, g_trangThai.khungXen.yMax };
        for (int i = 0; i < 4; ++i) {
            veHCNToMauGL(HinhChuNhat(gx[i] - coGoc / 2, gy[i] - coGoc / 2, coGoc, coGoc), BangMau::VIEN_XEN);
        }

        veChu(static_cast<float>(vungXen.x + 8),
              static_cast<float>(vungXen.y + vungXen.cao - 16),
              "Clipping Window (Drag corners | K: Redraw | H: Ghost)",
              BangMau::VIEN_XEN,
              GLUT_BITMAP_HELVETICA_12);
    }

    // Lop 8: Giao dien thanh cong cu & bang kiem thu
    g_giaoDien.hienThi(g_trangThai, g_rongCuaSo, g_caoCuaSo);

    glutSwapBuffers();
}

static void xuLyDoiKichThuoc(int rong, int cao) {
    if (rong < 1) rong = 1;
    if (cao < 1) cao = 1;

    g_rongCuaSo = rong;
    g_caoCuaSo  = cao;

    glViewport(0, 0, rong, cao);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<double>(rong), 0.0, static_cast<double>(cao));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    g_bangVe.doiKichThuoc(rong, cao);
    g_giaoDien.boTri(rong, cao);
    glutPostRedisplay();
}

static void xuLyClickToMau(int cx, int cy) {
    g_bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veKhungBienDeToMau();
    for (size_t i = 0; i < g_trangThai.dsHatGiongPhong.size(); ++i) {
        toMauLoangHangDoi(g_bangVe, g_trangThai.dsHatGiongPhong[i].x, g_trangThai.dsHatGiongPhong[i].y, g_trangThai.dsHatGiongPhong[i].mauTo);
    }

    KetQuaToMau kq = toMauLoangHangDoi(g_bangVe, cx, cy, g_trangThai.mauToHienTai);
    if (kq.soDiemAnhDaTo == 0) {
        g_trangThai.thongBaoTrangThai = "Bo qua to mau (click trung tuong hoac cung mau)";
        return;
    }
    if (kq.chamBienBangVe) {
        g_trangThai.thongBaoTrangThai = "Canh bao: Bien ho! Hay dong kin tuong truoc khi to mau.";
        return;
    }

    g_lichSu.luuBanSao(g_trangThai);
    g_trangThai.dsHatGiongPhong.push_back(HatGiongPhong(g_trangThai.maTiepTheo++, cx, cy, g_trangThai.mauToHienTai));
    char boDem[96];
    std::snprintf(boDem, sizeof(boDem), "Da to mau phong (%d diem anh) bang Flood Fill BFS", kq.soDiemAnhDaTo);
    g_trangThai.thongBaoTrangThai = boDem;
}

static void thucHienHoanTac() {
    if (g_lichSu.hoanTac(g_trangThai)) {
        g_trangThai.thongBaoTrangThai = "Da hoan tac (Undo)";
    } else {
        g_trangThai.thongBaoTrangThai = "Khong co buoc de hoan tac";
    }
}

static void thucHienLamLai() {
    if (g_lichSu.lamLai(g_trangThai)) {
        g_trangThai.thongBaoTrangThai = "Da lam lai (Redo)";
    } else {
        g_trangThai.thongBaoTrangThai = "Khong co buoc de lam lai";
    }
}

static void thucHienLuu() {
    if (luuMatBang(TEP_LUU_MAC_DINH, g_trangThai)) {
        g_trangThai.thongBaoTrangThai = std::string("Da luu mat bang vao ") + TEP_LUU_MAC_DINH;
    } else {
        g_trangThai.thongBaoTrangThai = std::string("Luu that bai: ") + TEP_LUU_MAC_DINH;
    }
}

static void thucHienTai() {
    TrangThaiUngDung tam = g_trangThai;
    if (taiMatBang(TEP_LUU_MAC_DINH, tam)) {
        g_lichSu.luuBanSao(g_trangThai);
        g_trangThai.dsTuong         = tam.dsTuong;
        g_trangThai.dsCuaDi         = tam.dsCuaDi;
        g_trangThai.dsCuaSo         = tam.dsCuaSo;
        g_trangThai.dsNoiThat       = tam.dsNoiThat;
        g_trangThai.dsHatGiongPhong = tam.dsHatGiongPhong;
        g_trangThai.dsNhanPhong     = tam.dsNhanPhong;
        g_trangThai.maTiepTheo      = tam.maTiepTheo;
        g_trangThai.soPhongTiepTheo = tam.soPhongTiepTheo;
        boChonTatCa();
        g_trangThai.thongBaoTrangThai = std::string("Da tai mat bang tu ") + TEP_LUU_MAC_DINH;
    } else {
        g_trangThai.thongBaoTrangThai = std::string("Khong tim thay tep: ") + TEP_LUU_MAC_DINH;
    }
}

static void thucHienDatLai() {
    g_lichSu.luuBanSao(g_trangThai);
    g_trangThai.dsTuong.clear();
    g_trangThai.dsCuaDi.clear();
    g_trangThai.dsCuaSo.clear();
    g_trangThai.dsNoiThat.clear();
    g_trangThai.dsHatGiongPhong.clear();
    g_trangThai.dsNhanPhong.clear();
    boChonTatCa();
    g_trangThai.soPhongTiepTheo = 1;
    g_trangThai.thongBaoTrangThai = "Da xoa trang bang ve (Bam Z / Undo de khoi phuc)";
}

static void xuLyChuot(int nutChuot, int trangThaiNut, int x, int y) {
    Diem2D diemBangVe = manHinhSangBangVe(x, y);
    int cx = sangPixel(diemBangVe.x);
    int cy = sangPixel(diemBangVe.y);

    g_trangThai.viTriChuotBangVe  = diemBangVe;
    g_trangThai.viTriChuotBatLuoi = apDungBatLuoiNeuBat(diemBangVe);
    g_trangThai.chuotTrongBangVe  = g_bangVe.namTrongVungVe(cx, cy) && !g_giaoDien.diemNamTrongGiaoDien(cx, cy, g_caoCuaSo);

    if (nutChuot == GLUT_RIGHT_BUTTON && trangThaiNut == GLUT_DOWN) {
        if (g_dangChoDiemCuoiTuong) {
            g_dangChoDiemCuoiTuong = false;
            g_trangThai.thongBaoTrangThai = "Da huy ve tuong";
        } else if (g_trangThai.congCuHienTai == CC_TU) {
            if (g_trangThai.loaiNoiThatHienTai == NT_TU) {
                g_trangThai.loaiNoiThatHienTai = NT_BAN_TRON;
                g_trangThai.thongBaoTrangThai = "Noi that: Ban tron (Midpoint Circle)";
            } else if (g_trangThai.loaiNoiThatHienTai == NT_BAN_TRON) {
                g_trangThai.loaiNoiThatHienTai = NT_BAN_BAU_DUC;
                g_trangThai.thongBaoTrangThai = "Noi that: Ban bau duc (Midpoint Ellipse)";
            } else {
                g_trangThai.loaiNoiThatHienTai = NT_TU;
                g_trangThai.thongBaoTrangThai = "Noi that: Tu chu nhat (Bresenham)";
            }
        } else if (g_trangThai.congCuHienTai == CC_CHON) {
            boChonTatCa();
            g_trangThai.thongBaoTrangThai = "Da bo chon";
        }
        glutPostRedisplay();
        return;
    }

    if (nutChuot == GLUT_LEFT_BUTTON) {
        if (trangThaiNut == GLUT_DOWN) {
            MaNutBam nutDuocClick = NUT_KHONG;
            if (g_giaoDien.xuLyClick(cx, cy, g_trangThai, nutDuocClick)) {
                g_dangChoDiemCuoiTuong = false;
                g_trangThai.dangKeo    = false;
                g_dangKeoDoiTuong      = false;
                g_gocKhungXenDangKeo   = -1;

                if (nutDuocClick == NUT_HOAN_TAC) {
                    thucHienHoanTac();
                } else if (nutDuocClick == NUT_LAM_LAI) {
                    thucHienLamLai();
                } else if (nutDuocClick == NUT_LUU) {
                    thucHienLuu();
                } else if (nutDuocClick == NUT_TAI) {
                    thucHienTai();
                } else if (nutDuocClick == NUT_DAT_LAI) {
                    thucHienDatLai();
                } else if (nutDuocClick == NUT_KT_BIEN_DOI) {
                    BaoCaoKiemThu bc = chayKiemThuBienDoi();
                    g_giaoDien.datBaoCaoKiemThu(bc);
                    char boDem[96];
                    std::snprintf(boDem, sizeof(boDem), "test_transform: %d/%d DAT", bc.soDat, bc.tongSo);
                    g_trangThai.thongBaoTrangThai = boDem;
                } else if (nutDuocClick == NUT_KT_XEN_TEP) {
                    BaoCaoKiemThu bc = chayKiemThuXenVaTep();
                    g_giaoDien.datBaoCaoKiemThu(bc);
                    char boDem[96];
                    std::snprintf(boDem, sizeof(boDem), "test_clip_io: %d/%d DAT", bc.soDat, bc.tongSo);
                    g_trangThai.thongBaoTrangThai = boDem;
                } else if (nutDuocClick == NUT_KT_TONG_HOP) {
                    BaoCaoKiemThu bc = chayKiemThuTongHopQA();
                    g_giaoDien.datBaoCaoKiemThu(bc);
                    char boDem[96];
                    std::snprintf(boDem, sizeof(boDem), "test_qa_all: %d/%d DAT", bc.soDat, bc.tongSo);
                    g_trangThai.thongBaoTrangThai = boDem;
                } else if (nutDuocClick == NUT_KT_TAT_CA) {
                    BaoCaoKiemThu bc = chayTatCaBoKiemThu();
                    g_giaoDien.datBaoCaoKiemThu(bc);
                    char boDem[96];
                    std::snprintf(boDem, sizeof(boDem), "Tat ca kiem thu: %d/%d DAT", bc.soDat, bc.tongSo);
                    g_trangThai.thongBaoTrangThai = boDem;
                }

                if (g_trangThai.congCuHienTai != CC_CHON) {
                    boChonTatCa();
                }
                glutPostRedisplay();
                return;
            }

            if (!g_trangThai.chuotTrongBangVe) return;

            int gocXen = kiemTraGocKhungXen(diemBangVe);
            if (gocXen >= 0) {
                g_gocKhungXenDangKeo = gocXen;
                g_trangThai.thongBaoTrangThai = "Dang thay doi kich thuoc khung xen...";
                glutPostRedisplay();
                return;
            }

            switch (g_trangThai.congCuHienTai) {
                case CC_VE_KHUNG_XEN:
                    g_trangThai.dangKeo = true;
                    g_trangThai.diemBatDauKeo = g_trangThai.viTriChuotBatLuoi;
                    break;

                case CC_CHON:
                    if (chonDoiTuongTai(diemBangVe)) {
                        g_lichSu.luuBanSao(g_trangThai);
                        g_dangKeoDoiTuong = true;
                        g_viTriKeoTruoc = g_trangThai.viTriChuotBatLuoi;
                    }
                    break;

                case CC_TUONG:
                    if (g_dangChoDiemCuoiTuong) {
                        if (khoangCachDiem(g_diemDauTuong, g_trangThai.viTriChuotBatLuoi) >= 4.0) {
                            g_lichSu.luuBanSao(g_trangThai);
                            g_trangThai.dsTuong.push_back(Tuong(g_trangThai.maTiepTheo++,
                                                                g_diemDauTuong,
                                                                g_trangThai.viTriChuotBatLuoi, 6));
                            g_trangThai.thongBaoTrangThai = "Da them Tuong (Bresenham)";
                        }
                        g_dangChoDiemCuoiTuong = false;
                    } else {
                        g_trangThai.dangKeo = true;
                        g_trangThai.diemBatDauKeo = g_trangThai.viTriChuotBatLuoi;
                    }
                    break;

                case CC_PHONG:
                    g_trangThai.dangKeo = true;
                    g_trangThai.diemBatDauKeo = g_trangThai.viTriChuotBatLuoi;
                    break;

                case CC_CUA_DI:
                    datCuaDiTai(diemBangVe);
                    break;

                case CC_CUA_SO:
                    datCuaSoTai(diemBangVe);
                    break;

                case CC_TU:
                    datNoiThatTai(g_trangThai.viTriChuotBatLuoi);
                    break;

                case CC_TO_MAU:
                    xuLyClickToMau(cx, cy);
                    break;

                default:
                    break;
            }
        } else if (trangThaiNut == GLUT_UP) {
            if (g_gocKhungXenDangKeo >= 0) {
                g_gocKhungXenDangKeo = -1;
                g_trangThai.thongBaoTrangThai = "Da cap nhat khung xen";
            }
            if (g_dangKeoDoiTuong) {
                g_dangKeoDoiTuong = false;
            }
            if (g_trangThai.dangKeo && g_trangThai.chuotTrongBangVe) {
                Diem2D diemCuoi = g_trangThai.viTriChuotBatLuoi;
                if (g_trangThai.congCuHienTai == CC_VE_KHUNG_XEN) {
                    int x1 = sangPixel(std::min(g_trangThai.diemBatDauKeo.x, diemCuoi.x));
                    int y1 = sangPixel(std::min(g_trangThai.diemBatDauKeo.y, diemCuoi.y));
                    int x2 = sangPixel(std::max(g_trangThai.diemBatDauKeo.x, diemCuoi.x));
                    int y2 = sangPixel(std::max(g_trangThai.diemBatDauKeo.y, diemCuoi.y));
                    if ((x2 - x1) >= 40 && (y2 - y1) >= 40) {
                        g_trangThai.khungXen.dangBat = true;
                        g_trangThai.khungXen.xMin = x1;
                        g_trangThai.khungXen.yMin = y1;
                        g_trangThai.khungXen.xMax = x2;
                        g_trangThai.khungXen.yMax = y2;
                        g_trangThai.thongBaoTrangThai = "Da ve khung xen moi (Cohen-Sutherland)";
                    }
                } else if (g_trangThai.congCuHienTai == CC_TUONG) {
                    if (khoangCachDiem(g_trangThai.diemBatDauKeo, diemCuoi) >= 6.0) {
                        g_lichSu.luuBanSao(g_trangThai);
                        g_trangThai.dsTuong.push_back(Tuong(g_trangThai.maTiepTheo++,
                                                            g_trangThai.diemBatDauKeo, diemCuoi, 6));
                        g_trangThai.thongBaoTrangThai = "Da them Tuong (Bresenham)";
                    } else {
                        g_dangChoDiemCuoiTuong = true;
                        g_diemDauTuong = g_trangThai.diemBatDauKeo;
                        g_trangThai.thongBaoTrangThai = "Click diem thu 2 de ket thuc Tuong (Chuot phai de huy)";
                    }
                } else if (g_trangThai.congCuHienTai == CC_PHONG) {
                    double rong = std::fabs(diemCuoi.x - g_trangThai.diemBatDauKeo.x);
                    double cao  = std::fabs(diemCuoi.y - g_trangThai.diemBatDauKeo.y);
                    if (rong >= 20.0 && cao >= 20.0) {
                        g_lichSu.luuBanSao(g_trangThai);
                        double x1 = std::min(g_trangThai.diemBatDauKeo.x, diemCuoi.x);
                        double y1 = std::min(g_trangThai.diemBatDauKeo.y, diemCuoi.y);
                        double x2 = std::max(g_trangThai.diemBatDauKeo.x, diemCuoi.x);
                        double y2 = std::max(g_trangThai.diemBatDauKeo.y, diemCuoi.y);

                        g_trangThai.dsTuong.push_back(Tuong(g_trangThai.maTiepTheo++, Diem2D(x1, y1), Diem2D(x2, y1), 6));
                        g_trangThai.dsTuong.push_back(Tuong(g_trangThai.maTiepTheo++, Diem2D(x2, y1), Diem2D(x2, y2), 6));
                        g_trangThai.dsTuong.push_back(Tuong(g_trangThai.maTiepTheo++, Diem2D(x2, y2), Diem2D(x1, y2), 6));
                        g_trangThai.dsTuong.push_back(Tuong(g_trangThai.maTiepTheo++, Diem2D(x1, y2), Diem2D(x1, y1), 6));

                        char boDemNhan[32];
                        std::snprintf(boDemNhan, sizeof(boDemNhan), "Room %d", g_trangThai.soPhongTiepTheo++);
                        g_trangThai.dsNhanPhong.push_back(NhanPhong(g_trangThai.maTiepTheo++,
                                                                    boDemNhan,
                                                                    Diem2D((x1 + x2) * 0.5, (y1 + y2) * 0.5)));
                        g_trangThai.thongBaoTrangThai = std::string("Da tao ") + boDemNhan;
                    }
                }
            }
            g_trangThai.dangKeo = false;
        }
    }

    glutPostRedisplay();
}

static void xuLyKeoChuot(int x, int y) {
    Diem2D diemBangVe = manHinhSangBangVe(x, y);
    int cx = sangPixel(diemBangVe.x);
    int cy = sangPixel(diemBangVe.y);

    g_trangThai.viTriChuotBangVe  = diemBangVe;
    g_trangThai.viTriChuotBatLuoi = apDungBatLuoiNeuBat(diemBangVe);
    g_trangThai.chuotTrongBangVe  = g_bangVe.namTrongVungVe(cx, cy) && !g_giaoDien.diemNamTrongGiaoDien(cx, cy, g_caoCuaSo);

    if (g_gocKhungXenDangKeo >= 0) {
        capNhatGocKhungXen(g_gocKhungXenDangKeo, g_trangThai.viTriChuotBatLuoi);
        glutPostRedisplay();
        return;
    }

    if (g_dangKeoDoiTuong && g_trangThai.chuotTrongBangVe) {
        double dx = g_trangThai.viTriChuotBatLuoi.x - g_viTriKeoTruoc.x;
        double dy = g_trangThai.viTriChuotBatLuoi.y - g_viTriKeoTruoc.y;
        if (std::fabs(dx) > 1e-6 || std::fabs(dy) > 1e-6) {
            tinhTienDangChon(dx, dy, false);
            g_viTriKeoTruoc = g_trangThai.viTriChuotBatLuoi;
        }
    }

    glutPostRedisplay();
}

static void xuLyDiChuot(int x, int y) {
    Diem2D diemBangVe = manHinhSangBangVe(x, y);
    int cx = sangPixel(diemBangVe.x);
    int cy = sangPixel(diemBangVe.y);

    g_trangThai.viTriChuotBangVe  = diemBangVe;
    g_trangThai.viTriChuotBatLuoi = apDungBatLuoiNeuBat(diemBangVe);
    g_trangThai.chuotTrongBangVe  = g_bangVe.namTrongVungVe(cx, cy) && !g_giaoDien.diemNamTrongGiaoDien(cx, cy, g_caoCuaSo);

    g_giaoDien.capNhatDiChuot(cx, cy);
    glutPostRedisplay();
}

static void xuLyBanPhim(unsigned char phim, int x, int y) {
    (void)x;
    (void)y;

    switch (phim) {
        case 27: // ESC
            if (g_dangChoDiemCuoiTuong || g_trangThai.dangKeo || g_trangThai.loaiDangChon != CHON_KHONG) {
                g_dangChoDiemCuoiTuong = false;
                g_trangThai.dangKeo    = false;
                g_dangKeoDoiTuong      = false;
                boChonTatCa();
                g_trangThai.thongBaoTrangThai = "Da huy thao tac / bo chon";
            } else {
                std::exit(0);
            }
            break;

        case 8:
        case 127:
            xoaDoiTuongDangChon();
            break;

        case 26:
        case 'z':
        case 'Z':
            thucHienHoanTac();
            break;

        case 25:
        case 'y':
        case 'Y':
            thucHienLamLai();
            break;

        case 19:
        case 'p':
        case 'P':
            thucHienLuu();
            break;

        case 15:
        case 'l':
        case 'L':
            thucHienTai();
            break;

        case 9: // Tab
            if (g_trangThai.loaiNoiThatHienTai == NT_TU) {
                g_trangThai.loaiNoiThatHienTai = NT_BAN_TRON;
                g_trangThai.thongBaoTrangThai = "Noi that: Ban tron (Midpoint Circle)";
            } else if (g_trangThai.loaiNoiThatHienTai == NT_BAN_TRON) {
                g_trangThai.loaiNoiThatHienTai = NT_BAN_BAU_DUC;
                g_trangThai.thongBaoTrangThai = "Noi that: Ban bau duc (Midpoint Ellipse)";
            } else {
                g_trangThai.loaiNoiThatHienTai = NT_TU;
                g_trangThai.thongBaoTrangThai = "Noi that: Tu chu nhat (Bresenham)";
            }
            break;

        case 'q':
        case 'Q':
        case '[':
            quayDangChon(15.0);
            break;
        case 'e':
        case 'E':
        case ']':
            quayDangChon(-15.0);
            break;
        case '+':
        case '=':
            tyLeDangChon(1.1);
            break;
        case '-':
        case '_':
            tyLeDangChon(1.0 / 1.1);
            break;
        case 'f':
        case 'F':
            doiXungDangChon();
            break;

        case 'g':
        case 'G':
            g_trangThai.hienLuoi = !g_trangThai.hienLuoi;
            g_trangThai.thongBaoTrangThai = g_trangThai.hienLuoi ? "Bat luoi" : "Tat luoi";
            break;
        case 's':
        case 'S':
            g_trangThai.batDinhLuoi = !g_trangThai.batDinhLuoi;
            g_trangThai.thongBaoTrangThai = g_trangThai.batDinhLuoi ? "Bat bat diem luoi" : "Tat bat diem luoi";
            break;
        case 'c':
        case 'C':
            g_trangThai.khungXen.dangBat = !g_trangThai.khungXen.dangBat;
            g_trangThai.thongBaoTrangThai = g_trangThai.khungXen.dangBat ? "Bat khung xen (keo 4 goc do)" : "Tat khung xen";
            break;
        case 'k':
        case 'K':
            g_trangThai.khungXen.dangBat = true;
            g_trangThai.congCuHienTai = CC_VE_KHUNG_XEN;
            boChonTatCa();
            g_trangThai.thongBaoTrangThai = "Keo chuot tren bang ve de tao khung xen moi";
            break;
        case 'h':
        case 'H':
            g_hienNetDutNgoaiXen = !g_hienNetDutNgoaiXen;
            g_trangThai.thongBaoTrangThai = g_hienNetDutNgoaiXen ? "Hien net dut ngoai khung xen" : "An hoan toan ngoai khung xen";
            break;
        case 'd':
        case 'D':
            g_trangThai.hienKichThuoc = !g_trangThai.hienKichThuoc;
            g_trangThai.thongBaoTrangThai = g_trangThai.hienKichThuoc ? "Hien kich thuoc (20px = 1.0m)" : "An kich thuoc";
            break;
        case 'm':
        case 'M':
            taiCanHoMau(true);
            break;
        case 't':
        case 'T':
            g_giaoDien.datMoBangKiemThu(!g_giaoDien.dangMoBangKiemThu());
            g_trangThai.thongBaoTrangThai = g_giaoDien.dangMoBangKiemThu() ? "Da mo bang kiem thu" : "Da dong bang kiem thu";
            break;

        case '1': g_trangThai.congCuHienTai = CC_PHONG;  g_dangChoDiemCuoiTuong = false; boChonTatCa(); g_trangThai.thongBaoTrangThai = "Cong cu: Ve phong"; break;
        case '2': g_trangThai.congCuHienTai = CC_TUONG;  g_dangChoDiemCuoiTuong = false; boChonTatCa(); g_trangThai.thongBaoTrangThai = "Cong cu: Ve tuong"; break;
        case '3': g_trangThai.congCuHienTai = CC_CUA_DI; g_dangChoDiemCuoiTuong = false; boChonTatCa(); g_trangThai.thongBaoTrangThai = "Cong cu: Dat cua di"; break;
        case '4': g_trangThai.congCuHienTai = CC_CUA_SO; g_dangChoDiemCuoiTuong = false; boChonTatCa(); g_trangThai.thongBaoTrangThai = "Cong cu: Dat cua so"; break;
        case '5': g_trangThai.congCuHienTai = CC_TU;     g_dangChoDiemCuoiTuong = false; boChonTatCa(); g_trangThai.thongBaoTrangThai = "Cong cu: Dat noi that (Tab de doi)"; break;
        case '6': g_trangThai.congCuHienTai = CC_TO_MAU; g_dangChoDiemCuoiTuong = false; boChonTatCa(); g_trangThai.thongBaoTrangThai = "Cong cu: To mau phong"; break;
        case '7': g_trangThai.congCuHienTai = CC_CHON;   g_dangChoDiemCuoiTuong = false; boChonTatCa(); g_trangThai.thongBaoTrangThai = "Cong cu: Chon doi tuong"; break;
        default:
            break;
    }

    glutPostRedisplay();
}

static void xuLyPhimDacBiet(int phim, int x, int y) {
    (void)x;
    (void)y;

    double buoc = g_trangThai.batDinhLuoi ? static_cast<double>(g_trangThai.buocLuoi) : 10.0;
    if (g_trangThai.loaiDangChon == CHON_KHONG) {
        g_trangThai.thongBaoTrangThai = "Hay chon doi tuong truoc (phim 7) de tinh tien";
        glutPostRedisplay();
        return;
    }

    switch (phim) {
        case GLUT_KEY_UP:    tinhTienDangChon(0.0,  buoc, true); g_trangThai.thongBaoTrangThai = "Tinh tien LEN";   break;
        case GLUT_KEY_DOWN:  tinhTienDangChon(0.0, -buoc, true); g_trangThai.thongBaoTrangThai = "Tinh tien XUONG"; break;
        case GLUT_KEY_LEFT:  tinhTienDangChon(-buoc, 0.0, true); g_trangThai.thongBaoTrangThai = "Tinh tien TRAI";  break;
        case GLUT_KEY_RIGHT: tinhTienDangChon( buoc, 0.0, true); g_trangThai.thongBaoTrangThai = "Tinh tien PHAI";  break;
        default:
            break;
    }

    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(CHIEU_RONG_CUA_SO, CHIEU_CAO_CUA_SO);
    glutInitWindowPosition(80, 40);
    glutCreateWindow("FloorPlan 2D - Future_Apartment");

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    g_bangVe.khoiTao(CHIEU_RONG_CUA_SO, CHIEU_CAO_CUA_SO);
    g_giaoDien.boTri(CHIEU_RONG_CUA_SO, CHIEU_CAO_CUA_SO);
    taiCanHoMau(false);

    glutDisplayFunc(xuLyHienThi);
    glutReshapeFunc(xuLyDoiKichThuoc);
    glutMouseFunc(xuLyChuot);
    glutMotionFunc(xuLyKeoChuot);
    glutPassiveMotionFunc(xuLyDiChuot);
    glutKeyboardFunc(xuLyBanPhim);
    glutSpecialFunc(xuLyPhimDacBiet);

    glutMainLoop();
    return 0;
}
