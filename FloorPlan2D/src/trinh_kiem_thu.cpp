#include "trinh_kiem_thu.h"

#include "kieu_du_lieu.h"
#include "bang_ve.h"
#include "thuat_toan_ve.h"
#include "thuat_toan_to_mau.h"
#include "thuat_toan_xen.h"
#include "thuat_toan_bien_doi.h"
#include "quan_ly_tep_lich_su.h"

#include <cmath>
#include <cstdio>

namespace mb2d {

namespace {
    bool xapXiBang(double a, double b, double saiSo = 1e-5) {
        return std::fabs(a - b) <= saiSo;
    }

    bool khopDiem(const Diem2D& diem, double ex, double ey) {
        return xapXiBang(diem.x, ex) && xapXiBang(diem.y, ey);
    }
}

BaoCaoKiemThu chayKiemThuBienDoi() {
    BaoCaoKiemThu baoCao;
    baoCao.tenBo = "test_transform (Ma tran 2D 3x3)";

    Diem2D tam(100.0, 100.0);

    Diem2D t1 = tinhTienDiem(Diem2D(100.0, 200.0), 50.0, -40.0);
    baoCao.them("Tinh tien (+50,-40) -> (150,160)", khopDiem(t1, 150.0, 160.0));

    Diem2D q90 = quayDiemQuanhTam(Diem2D(150.0, 100.0), 90.0, tam);
    baoCao.them("Quay +90 do quanh (100,100)", khopDiem(q90, 100.0, 150.0));

    Diem2D q180 = quayDiemQuanhTam(Diem2D(150.0, 100.0), 180.0, tam);
    baoCao.them("Quay +180 do quanh (100,100)", khopDiem(q180, 50.0, 100.0));

    Diem2D tl1 = tyLeDiemQuanhTam(Diem2D(120.0, 140.0), 2.0, 0.5, tam);
    baoCao.them("Ty le (2.0, 0.5) quanh (100,100)", khopDiem(tl1, 140.0, 120.0));

    Diem2D dx1 = doiXungDiemQuaDuongThang(Diem2D(100.0, 250.0), Diem2D(0.0, 0.0), Diem2D(100.0, 100.0));
    baoCao.them("Doi xung qua y = x -> (250,100)", khopDiem(dx1, 250.0, 100.0));

    Diem2D dx2 = doiXungDiemQuaDuongThang(Diem2D(120.0, 260.0), Diem2D(0.0, 200.0), Diem2D(300.0, 200.0));
    baoCao.them("Doi xung qua y = 200 -> (120,140)", khopDiem(dx2, 120.0, 140.0));

    Tuong tuong(1, Diem2D(100.0, 100.0), Diem2D(200.0, 100.0));
    bienDoiTuong(tuong, taoMaTranQuayQuanhTam(90.0, layTamTuong(tuong)));
    baoCao.them("Tuong.d1 sau quay 90 do -> (150,50)", khopDiem(tuong.d1, 150.0, 50.0));
    baoCao.them("Tuong.d2 sau quay 90 do -> (150,150)", khopDiem(tuong.d2, 150.0, 150.0));

    MaTran3x3 maTran = nhanMaTran3x3(taoMaTranTyLe(2.0, 2.0), taoMaTranTinhTien(10.0, 20.0));
    Diem2D toHop = apDungMaTran(maTran, Diem2D(5.0, 5.0));
    baoCao.them("To hop S(2,2)*T(10,20) -> (30,50)", khopDiem(toHop, 30.0, 50.0));

    return baoCao;
}

BaoCaoKiemThu chayKiemThuXenVaTep() {
    BaoCaoKiemThu baoCao;
    baoCao.tenBo = "test_clip_io (Cohen-Sutherland + Tep)";

    KhungXen khung;
    khung.dangBat = true;
    khung.xMin = 100; khung.yMin = 100; khung.xMax = 300; khung.yMax = 300;

    Diem2D c1, c2;
    bool thay1 = xenCohenSutherland(Diem2D(150, 150), Diem2D(250, 250), khung, c1, c2);
    baoCao.them("Cohen-Sutherland: nam trong khung", thay1 && xapXiBang(c1.x, 150) && xapXiBang(c2.x, 250));

    bool thay2 = xenCohenSutherland(Diem2D(10, 10), Diem2D(50, 50), khung, c1, c2);
    baoCao.them("Cohen-Sutherland: loai bo ngoai khung", !thay2);

    bool thay3 = xenCohenSutherland(Diem2D(0, 200), Diem2D(400, 200), khung, c1, c2);
    baoCao.them("Cohen-Sutherland: cat (100,200)-(300,200)",
                thay3 && xapXiBang(c1.x, 100) && xapXiBang(c1.y, 200) && xapXiBang(c2.x, 300) && xapXiBang(c2.y, 200));

    TrangThaiUngDung trangThai;
    QuanLyLichSu lichSu(20);
    trangThai.dsTuong.push_back(Tuong(1, Diem2D(100, 100), Diem2D(200, 100), 6));
    lichSu.luuBanSao(trangThai);
    trangThai.dsTuong.push_back(Tuong(2, Diem2D(200, 100), Diem2D(200, 200), 6));
    bool hoanTacOk = lichSu.hoanTac(trangThai) && trangThai.dsTuong.size() == 1;
    bool lamLaiOk  = lichSu.lamLai(trangThai) && trangThai.dsTuong.size() == 2;
    baoCao.them("QuanLyLichSu Hoan tac / Lam lai", hoanTacOk && lamLaiOk);

    trangThai.dsNhanPhong.push_back(NhanPhong(10, "Living Room", Diem2D(150, 150)));
    trangThai.dsHatGiongPhong.push_back(HatGiongPhong(11, 150, 150, BangMau::PHONG_XANH_DUONG));
    const char* tepTam = "floorplan_test_tmp.txt";
    bool daLuu = luuMatBang(tepTam, trangThai);
    TrangThaiUngDung daTai;
    bool taiOk = taiMatBang(tepTam, daTai);
    std::remove(tepTam);
    bool tepOk = daLuu && taiOk &&
                 daTai.dsTuong.size() == 2 &&
                 daTai.dsNhanPhong.size() == 1 &&
                 daTai.dsNhanPhong[0].noiDung == "Living Room" &&
                 daTai.dsHatGiongPhong.size() == 1 &&
                 daTai.dsHatGiongPhong[0].mauTo == BangMau::PHONG_XANH_DUONG;
    baoCao.them("Luu/Tai mat bang (nhan nhieu tu)", tepOk);

    return baoCao;
}

BaoCaoKiemThu chayKiemThuTongHopQA() {
    BaoCaoKiemThu baoCao;
    baoCao.tenBo = "test_qa_all (Ve + To mau Loang/Bien)";

    BangVe bangVe(1200, 800);
    bangVe.xoaNen(BangMau::NEN_BANG_VE);

    // 1. Bresenham 8 goc phan tu
    const int tamX = 400, tamY = 400;
    const int dsDich[8][2] = {
        { 500, 440 }, { 440, 500 }, { 360, 500 }, { 300, 440 },
        { 300, 360 }, { 360, 300 }, { 440, 300 }, { 500, 360 }
    };
    bool bresOk = true;
    for (int i = 0; i < 8; ++i) {
        veDoanThangBresenham(bangVe, tamX, tamY, dsDich[i][0], dsDich[i][1], BangMau::TUONG_MAC_DINH);
        if (bangVe.layDiemAnh(dsDich[i][0], dsDich[i][1]) != BangMau::TUONG_MAC_DINH) {
            bresOk = false;
        }
    }
    baoCao.them("Bresenham du 8 goc phan tu", bresOk);

    // 2. Midpoint hinh tron
    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veHinhTronMidpoint(bangVe, 600, 400, 50, BangMau::NOI_THAT);
    bool tronOk = (bangVe.layDiemAnh(650, 400) == BangMau::NOI_THAT) &&
                  (bangVe.layDiemAnh(550, 400) == BangMau::NOI_THAT) &&
                  (bangVe.layDiemAnh(600, 450) == BangMau::NOI_THAT) &&
                  (bangVe.layDiemAnh(600, 350) == BangMau::NOI_THAT);
    baoCao.them("Midpoint Hinh tron doi xung 4 cuc", tronOk);

    // 3. Midpoint elip
    veElipMidpoint(bangVe, 800, 400, 60, 30, BangMau::CUA_DI_CAM);
    bool elipOk = (bangVe.layDiemAnh(860, 400) == BangMau::CUA_DI_CAM) &&
                  (bangVe.layDiemAnh(740, 400) == BangMau::CUA_DI_CAM) &&
                  (bangVe.layDiemAnh(800, 430) == BangMau::CUA_DI_CAM) &&
                  (bangVe.layDiemAnh(800, 370) == BangMau::CUA_DI_CAM);
    baoCao.them("Midpoint Elip doi xung 4 cuc", elipOk);

    // 4. To mau loang BFS phong lon (300x300)
    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veHinhChuNhatBresenham(bangVe, 200, 200, 500, 500, 5, BangMau::TUONG_MAC_DINH);
    KetQuaToMau kqLoang = toMauLoangHangDoi(bangVe, 350, 350, BangMau::PHONG_XANH_DUONG);
    bool loangOk = (!kqLoang.chamBienBangVe) &&
                   (kqLoang.soDiemAnhDaTo > 80000) &&
                   (bangVe.layDiemAnh(350, 350) == BangMau::PHONG_XANH_DUONG) &&
                   (bangVe.layDiemAnh(150, 150) == BangMau::NEN_BANG_VE);
    char boDemLoang[96];
    std::snprintf(boDemLoang, sizeof(boDemLoang), "To mau loang BFS 300x300 (%d px)", kqLoang.soDiemAnhDaTo);
    baoCao.them(boDemLoang, loangOk);

    // 5. Phat hien bien ho
    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veDoanThangDayBresenham(bangVe, 200, 200, 500, 200, 5, BangMau::TUONG_MAC_DINH);
    KetQuaToMau kqBienHo = toMauLoangHangDoi(bangVe, 350, 350, BangMau::PHONG_VANG_KEM);
    baoCao.them("To mau loang phat hien bien ho", kqBienHo.chamBienBangVe);

    // 6. To mau bien DFS ngan xep
    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veHinhChuNhatBresenham(bangVe, 600, 200, 760, 360, 5, BangMau::TUONG_MAC_DINH);
    KetQuaToMau kqBien = toMauBienNganXep(bangVe, 680, 280, BangMau::PHONG_XANH_LA, BangMau::TUONG_MAC_DINH);
    bool bienOk = (!kqBien.chamBienBangVe) && (kqBien.soDiemAnhDaTo > 20000) &&
                  (bangVe.layDiemAnh(680, 280) == BangMau::PHONG_XANH_LA);
    char boDemBien[96];
    std::snprintf(boDemBien, sizeof(boDemBien), "To mau bien DFS (%d px)", kqBien.soDiemAnhDaTo);
    baoCao.them(boDemBien, bienOk);

    return baoCao;
}

BaoCaoKiemThu chayTatCaBoKiemThu() {
    BaoCaoKiemThu tongHop;
    tongHop.tenBo = "Tat ca bo kiem thu (Bien doi + Xen/Tep + QA)";

    BaoCaoKiemThu b1 = chayKiemThuBienDoi();
    BaoCaoKiemThu b2 = chayKiemThuXenVaTep();
    BaoCaoKiemThu b3 = chayKiemThuTongHopQA();

    for (size_t i = 0; i < b1.danhSach.size(); ++i) tongHop.them(b1.danhSach[i].ten, b1.danhSach[i].dat);
    for (size_t i = 0; i < b2.danhSach.size(); ++i) tongHop.them(b2.danhSach[i].ten, b2.danhSach[i].dat);
    for (size_t i = 0; i < b3.danhSach.size(); ++i) tongHop.them(b3.danhSach[i].ten, b3.danhSach[i].dat);

    return tongHop;
}

} // namespace mb2d
