#ifndef FLOORPLAN2D_TYPES_H
#define FLOORPLAN2D_TYPES_H

#include <string>
#include <vector>

namespace mb2d {

// ============================================================================
// Hang so cua so & bo cuc (He toa do thong nhat: goc duoi-trai)
// ============================================================================
const int CHIEU_RONG_CUA_SO       = 1200;
const int CHIEU_CAO_CUA_SO        = 800;
const int CHIEU_CAO_THANH_TREN    = 52;
const int CHIEU_CAO_THANH_DUOI    = 64;
const int KICH_THUOC_LUOI_MAC_DINH = 20; // 20px = 1.0m

// ============================================================================
// Kieu hinh hoc & Mau sac co ban
// ============================================================================
struct Diem2D {
    double x;
    double y;

    Diem2D() : x(0.0), y(0.0) {}
    Diem2D(double giaTriX, double giaTriY) : x(giaTriX), y(giaTriY) {}
};

struct DiemAnh {
    unsigned char r;
    unsigned char g;
    unsigned char b;

    DiemAnh() : r(255), g(255), b(255) {}
    DiemAnh(unsigned char doVal, unsigned char lucVal, unsigned char lamVal)
        : r(doVal), g(lucVal), b(lamVal) {}

    bool operator==(const DiemAnh& khac) const {
        return r == khac.r && g == khac.g && b == khac.b;
    }

    bool operator!=(const DiemAnh& khac) const {
        return !(*this == khac);
    }
};

typedef DiemAnh MauSac;

namespace BangMau {
    const MauSac TRANG            (255, 255, 255);
    const MauSac NEN_BANG_VE      (248, 250, 252);
    const MauSac LUOI_PHU         (228, 234, 240);
    const MauSac LUOI_CHINH       (203, 213, 225);
    const MauSac DEN              ( 30,  41,  59);
    const MauSac TUONG_MAC_DINH   ( 30,  41,  59);
    const MauSac CUA_DI_CAM       (234,  88,  12);
    const MauSac CUA_SO_XANH      ( 37,  99, 235);
    const MauSac NOI_THAT         (100, 116, 139);
    const MauSac CHON_NOI_BAT     ( 16, 185, 129);
    const MauSac VIEN_XEN         (220,  38,  38);

    // Bang 6 mau pastel to nen phong
    const MauSac PHONG_XANH_DUONG (219, 234, 254);
    const MauSac PHONG_VANG_KEM   (254, 243, 199);
    const MauSac PHONG_XANH_LA    (209, 250, 229);
    const MauSac PHONG_HONG       (252, 231, 243);
    const MauSac PHONG_TIM        (237, 233, 254);
    const MauSac PHONG_XAM        (226, 232, 240);
}

struct HinhChuNhat {
    int x;    // goc duoi-trai x
    int y;    // goc duoi-trai y
    int rong;
    int cao;

    HinhChuNhat() : x(0), y(0), rong(0), cao(0) {}
    HinhChuNhat(int giaTriX, int giaTriY, int giaTriRong, int giaTriCao)
        : x(giaTriX), y(giaTriY), rong(giaTriRong), cao(giaTriCao) {}
};

// ============================================================================
// Cac doi tuong mat bang kien truc 2D
// ============================================================================
struct Tuong {
    int ma;
    Diem2D d1;
    Diem2D d2;
    int doDay;
    MauSac mau;
    bool dangChon;

    Tuong()
        : ma(0), d1(), d2(), doDay(5), mau(BangMau::TUONG_MAC_DINH), dangChon(false) {}

    Tuong(int giaTriMa, Diem2D a, Diem2D b, int giaTriDoDay = 5, MauSac giaTriMau = BangMau::TUONG_MAC_DINH)
        : ma(giaTriMa), d1(a), d2(b), doDay(giaTriDoDay), mau(giaTriMau), dangChon(false) {}
};

struct CuaDi {
    int ma;
    int maTuong;        // -1 neu dat doc lap
    Diem2D banLe;       // diem xoay ban le
    Diem2D diemCuoi;    // diem dong cua tren tuong
    double banKinh;     // chieu rong canh cua
    double gocBatDau;   // don vi do
    double gocKetThuc;  // don vi do
    int huongMo;        // +1 hoac -1 (lat doi xung)
    MauSac mau;
    bool dangChon;

    CuaDi()
        : ma(0), maTuong(-1), banLe(), diemCuoi(), banKinh(40.0),
          gocBatDau(0.0), gocKetThuc(90.0), huongMo(1),
          mau(BangMau::CUA_DI_CAM), dangChon(false) {}
};

struct CuaSo {
    int ma;
    int maTuong;        // -1 neu dat doc lap
    Diem2D d1;
    Diem2D d2;
    int doDay;
    MauSac mau;
    bool dangChon;

    CuaSo()
        : ma(0), maTuong(-1), d1(), d2(), doDay(5),
          mau(BangMau::CUA_SO_XANH), dangChon(false) {}
};

enum LoaiNoiThat {
    NT_TU = 0,
    NT_BAN_TRON,
    NT_BAN_BAU_DUC,
    NT_BON_RUA
};

struct NoiThat {
    int ma;
    LoaiNoiThat loai;
    Diem2D tam;
    double rong;
    double cao;
    double banKinh;
    double gocDo;
    MauSac mau;
    bool dangChon;

    NoiThat()
        : ma(0), loai(NT_TU), tam(), rong(60.0), cao(30.0),
          banKinh(25.0), gocDo(0.0), mau(BangMau::NOI_THAT), dangChon(false) {}
};

struct HatGiongPhong {
    int ma;
    int x;
    int y;
    MauSac mauTo;
    std::string nhan;
    Diem2D viTriNhan;

    HatGiongPhong()
        : ma(0), x(0), y(0), mauTo(BangMau::PHONG_VANG_KEM), nhan(""), viTriNhan() {}

    HatGiongPhong(int giaTriMa, int px, int py, MauSac c, const std::string& ten = "")
        : ma(giaTriMa), x(px), y(py), mauTo(c), nhan(ten), viTriNhan(px, py) {}
};

struct NhanPhong {
    int ma;
    std::string noiDung;
    Diem2D viTri;

    NhanPhong() : ma(0), noiDung(""), viTri() {}
    NhanPhong(int giaTriMa, const std::string& chu, Diem2D p)
        : ma(giaTriMa), noiDung(chu), viTri(p) {}
};

// ============================================================================
// Khung xen hinh & Che do cong cu
// ============================================================================
struct KhungXen {
    bool dangBat;
    int xMin;
    int yMin;
    int xMax;
    int yMax;

    KhungXen()
        : dangBat(false),
          xMin(150),
          yMin(CHIEU_CAO_THANH_DUOI + 80),
          xMax(CHIEU_RONG_CUA_SO - 150),
          yMax(CHIEU_CAO_CUA_SO - CHIEU_CAO_THANH_TREN - 80) {}
};

enum CheDoCongCu {
    CC_CHON = 0,
    CC_PHONG,
    CC_TUONG,
    CC_CUA_DI,
    CC_CUA_SO,
    CC_TU,
    CC_TO_MAU,
    CC_VE_KHUNG_XEN
};

enum LoaiDoiTuongChon {
    CHON_KHONG = 0,
    CHON_TUONG,
    CHON_CUA_DI,
    CHON_CUA_SO,
    CHON_NOI_THAT
};

// ============================================================================
// Trang thai toan cuc cua ung dung
// ============================================================================
struct TrangThaiUngDung {
    std::vector<Tuong> dsTuong;
    std::vector<CuaDi> dsCuaDi;
    std::vector<CuaSo> dsCuaSo;
    std::vector<NoiThat> dsNoiThat;
    std::vector<HatGiongPhong> dsHatGiongPhong;
    std::vector<NhanPhong> dsNhanPhong;

    CheDoCongCu congCuHienTai;
    LoaiNoiThat loaiNoiThatHienTai;
    MauSac mauToHienTai;

    bool hienLuoi;
    bool hienKichThuoc;
    bool batDinhLuoi;
    int buocLuoi;

    KhungXen khungXen;

    LoaiDoiTuongChon loaiDangChon;
    int maDangChon;
    int maTiepTheo;
    int soPhongTiepTheo;

    // Trang thai tuong tac truc tiep
    Diem2D viTriChuotBangVe;
    Diem2D viTriChuotBatLuoi;
    bool chuotTrongBangVe;
    bool dangKeo;
    Diem2D diemBatDauKeo;
    std::string thongBaoTrangThai;

    TrangThaiUngDung()
        : congCuHienTai(CC_TUONG),
          loaiNoiThatHienTai(NT_TU),
          mauToHienTai(BangMau::PHONG_VANG_KEM),
          hienLuoi(true),
          hienKichThuoc(false),
          batDinhLuoi(true),
          buocLuoi(KICH_THUOC_LUOI_MAC_DINH),
          khungXen(),
          loaiDangChon(CHON_KHONG),
          maDangChon(-1),
          maTiepTheo(1),
          soPhongTiepTheo(1),
          viTriChuotBangVe(0, 0),
          viTriChuotBatLuoi(0, 0),
          chuotTrongBangVe(false),
          dangKeo(false),
          diemBatDauKeo(0, 0),
          thongBaoTrangThai("San sang") {}
};

} // namespace mb2d

#endif // FLOORPLAN2D_TYPES_H
