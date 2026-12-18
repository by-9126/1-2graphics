#include "../src/thuat_toan_bien_doi.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace mb2d;

static bool xapXiBang(double a, double b, double saiSo = 1e-6) {
    return std::fabs(a - b) <= saiSo;
}

static bool kiemTraDiem(const char* ten, const Diem2D& nhanDuoc, double ex, double ey) {
    bool dat = xapXiBang(nhanDuoc.x, ex) && xapXiBang(nhanDuoc.y, ey);
    std::printf("[%s] %-32s -> nhan (%.2f, %.2f), ky vong (%.2f, %.2f)\n",
                dat ? "PASS" : "FAIL", ten, nhanDuoc.x, nhanDuoc.y, ex, ey);
    return dat;
}

int main() {
    bool datHet = true;

    std::printf("=== Kiem Thu Ma Tran Bien Doi 2D 3x3 ===\n");

    Diem2D d1(100.0, 200.0);
    Diem2D t1 = tinhTienDiem(d1, 50.0, -40.0);
    datHet &= kiemTraDiem("Tinh tien (+50, -40)", t1, 150.0, 160.0);

    Diem2D d2(150.0, 100.0);
    Diem2D tam(100.0, 100.0);
    Diem2D q90 = quayDiemQuanhTam(d2, 90.0, tam);
    datHet &= kiemTraDiem("Quay 90 do quanh (100,100)", q90, 100.0, 150.0);

    Diem2D q180 = quayDiemQuanhTam(d2, 180.0, tam);
    datHet &= kiemTraDiem("Quay 180 do quanh (100,100)", q180, 50.0, 100.0);

    Diem2D d4(120.0, 140.0);
    Diem2D tl = tyLeDiemQuanhTam(d4, 2.0, 0.5, tam);
    datHet &= kiemTraDiem("Ty le (2, 0.5) quanh (100,100)", tl, 140.0, 120.0);

    Diem2D d5(100.0, 250.0);
    Diem2D dx1 = doiXungDiemQuaDuongThang(d5, Diem2D(0.0, 0.0), Diem2D(100.0, 100.0));
    datHet &= kiemTraDiem("Doi xung qua y = x", dx1, 250.0, 100.0);

    Diem2D d6(120.0, 260.0);
    Diem2D dx2 = doiXungDiemQuaDuongThang(d6, Diem2D(0.0, 200.0), Diem2D(300.0, 200.0));
    datHet &= kiemTraDiem("Doi xung qua y = 200", dx2, 120.0, 140.0);

    Tuong tuong(1, Diem2D(100.0, 100.0), Diem2D(200.0, 100.0));
    Diem2D tamTuong = layTamTuong(tuong);
    bienDoiTuong(tuong, taoMaTranQuayQuanhTam(90.0, tamTuong));
    datHet &= kiemTraDiem("Tuong.d1 sau quay 90 do", tuong.d1, 150.0, 50.0);
    datHet &= kiemTraDiem("Tuong.d2 sau quay 90 do", tuong.d2, 150.0, 150.0);

    MaTran3x3 maTran = nhanMaTran3x3(taoMaTranTyLe(2.0, 2.0), taoMaTranTinhTien(10.0, 20.0));
    Diem2D toHop = apDungMaTran(maTran, Diem2D(5.0, 5.0));
    datHet &= kiemTraDiem("To hop S(2,2)*T(10,20)", toHop, 30.0, 50.0);

    std::printf("========================================\n");
    std::printf("Ket qua: %s\n", datHet ? "TAT CA DAT" : "CO LOI");
    return datHet ? 0 : 1;
}
