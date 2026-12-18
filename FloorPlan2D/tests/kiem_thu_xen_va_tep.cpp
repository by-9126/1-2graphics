#include "../src/thuat_toan_xen.h"
#include "../src/quan_ly_tep_lich_su.h"

#include <cmath>
#include <cstdio>

using namespace mb2d;

static bool xapXi(double a, double b, double saiSo = 1e-5) {
    return std::fabs(a - b) <= saiSo;
}

int main() {
    bool datHet = true;
    std::printf("=== Kiem Thu Cohen-Sutherland + Lich Su + Luu/Tai ===\n");

    KhungXen khung;
    khung.dangBat = true;
    khung.xMin = 100; khung.yMin = 100; khung.xMax = 300; khung.yMax = 300;

    Diem2D c1, c2;
    bool thay1 = xenCohenSutherland(Diem2D(150, 150), Diem2D(250, 250), khung, c1, c2);
    datHet &= thay1 && xapXi(c1.x, 150) && xapXi(c2.x, 250);
    std::printf("[%s] Xen nam trong khung\n", thay1 ? "PASS" : "FAIL");

    bool thay2 = xenCohenSutherland(Diem2D(10, 10), Diem2D(50, 50), khung, c1, c2);
    datHet &= (!thay2);
    std::printf("[%s] Xen loai bo ngoai khung\n", !thay2 ? "PASS" : "FAIL");

    bool thay3 = xenCohenSutherland(Diem2D(0, 200), Diem2D(400, 200), khung, c1, c2);
    bool dat3 = thay3 && xapXi(c1.x, 100) && xapXi(c1.y, 200) && xapXi(c2.x, 300) && xapXi(c2.y, 200);
    datHet &= dat3;
    std::printf("[%s] Xen cat ngang -> (%.1f,%.1f)-(%.1f,%.1f)\n",
                dat3 ? "PASS" : "FAIL", c1.x, c1.y, c2.x, c2.y);

    TrangThaiUngDung trangThai;
    QuanLyLichSu lichSu(20);
    trangThai.dsTuong.push_back(Tuong(1, Diem2D(100, 100), Diem2D(200, 100), 6));
    lichSu.luuBanSao(trangThai);
    trangThai.dsTuong.push_back(Tuong(2, Diem2D(200, 100), Diem2D(200, 200), 6));

    bool hoanTacOk = lichSu.hoanTac(trangThai) && trangThai.dsTuong.size() == 1;
    bool lamLaiOk  = lichSu.lamLai(trangThai) && trangThai.dsTuong.size() == 2;
    datHet &= hoanTacOk && lamLaiOk;
    std::printf("[%s] QuanLyLichSu Hoan tac / Lam lai\n", (hoanTacOk && lamLaiOk) ? "PASS" : "FAIL");

    trangThai.dsNhanPhong.push_back(NhanPhong(10, "Living Room", Diem2D(150, 150)));
    trangThai.dsHatGiongPhong.push_back(HatGiongPhong(11, 150, 150, BangMau::PHONG_XANH_DUONG));
    const char* tepTam = "build/test_roundtrip.txt";
    bool daLuu = luuMatBang(tepTam, trangThai);

    TrangThaiUngDung daTai;
    bool taiOk = taiMatBang(tepTam, daTai);
    bool tepOk = daLuu && taiOk &&
                 daTai.dsTuong.size() == 2 &&
                 daTai.dsNhanPhong.size() == 1 &&
                 daTai.dsNhanPhong[0].noiDung == "Living Room" &&
                 daTai.dsHatGiongPhong.size() == 1 &&
                 daTai.dsHatGiongPhong[0].mauTo == BangMau::PHONG_XANH_DUONG;
    datHet &= tepOk;
    std::printf("[%s] Luu/Tai mat bang (bao toan nhan nhieu tu)\n", tepOk ? "PASS" : "FAIL");

    std::printf("Ket qua: %s\n", datHet ? "TAT CA DAT" : "CO LOI");
    return datHet ? 0 : 1;
}
