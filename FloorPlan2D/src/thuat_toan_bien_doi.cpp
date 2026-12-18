#include "thuat_toan_bien_doi.h"

#include <cmath>

namespace mb2d {

namespace {
    const double SO_PI = 3.14159265358979323846;

    double doSangRadian(double gocDo) {
        return gocDo * SO_PI / 180.0;
    }

    double radianSangDo(double gocRad) {
        return gocRad * 180.0 / SO_PI;
    }

    double khoangCachHaiDiem(const Diem2D& a, const Diem2D& b) {
        double dx = b.x - a.x;
        double dy = b.y - a.y;
        return std::sqrt(dx * dx + dy * dy);
    }
}

MaTran3x3::MaTran3x3() {
    for (int hang = 0; hang < 3; ++hang) {
        for (int cot = 0; cot < 3; ++cot) {
            m[hang][cot] = (hang == cot) ? 1.0 : 0.0;
        }
    }
}

MaTran3x3 taoMaTranDonVi() {
    return MaTran3x3();
}

MaTran3x3 nhanMaTran3x3(const MaTran3x3& a, const MaTran3x3& b) {
    MaTran3x3 ketQua;
    for (int hang = 0; hang < 3; ++hang) {
        for (int cot = 0; cot < 3; ++cot) {
            ketQua.m[hang][cot] = a.m[hang][0] * b.m[0][cot] +
                                  a.m[hang][1] * b.m[1][cot] +
                                  a.m[hang][2] * b.m[2][cot];
        }
    }
    return ketQua;
}

Diem2D apDungMaTran(const MaTran3x3& maTran, const Diem2D& diem) {
    double xMoi = maTran.m[0][0] * diem.x + maTran.m[0][1] * diem.y + maTran.m[0][2];
    double yMoi = maTran.m[1][0] * diem.x + maTran.m[1][1] * diem.y + maTran.m[1][2];
    double wMoi = maTran.m[2][0] * diem.x + maTran.m[2][1] * diem.y + maTran.m[2][2];
    if (std::fabs(wMoi) > 1e-9 && std::fabs(wMoi - 1.0) > 1e-9) {
        xMoi /= wMoi;
        yMoi /= wMoi;
    }
    return Diem2D(xMoi, yMoi);
}

MaTran3x3 taoMaTranTinhTien(double tx, double ty) {
    MaTran3x3 maTran;
    maTran.m[0][2] = tx;
    maTran.m[1][2] = ty;
    return maTran;
}

MaTran3x3 taoMaTranQuay(double gocDo) {
    double rad = doSangRadian(gocDo);
    double giaTriCos = std::cos(rad);
    double giaTriSin = std::sin(rad);

    MaTran3x3 maTran;
    maTran.m[0][0] =  giaTriCos; maTran.m[0][1] = -giaTriSin;
    maTran.m[1][0] =  giaTriSin; maTran.m[1][1] =  giaTriCos;
    return maTran;
}

MaTran3x3 taoMaTranTyLe(double sx, double sy) {
    MaTran3x3 maTran;
    maTran.m[0][0] = sx;
    maTran.m[1][1] = sy;
    return maTran;
}

MaTran3x3 taoMaTranQuayQuanhTam(double gocDo, const Diem2D& tam) {
    MaTran3x3 t1 = taoMaTranTinhTien(-tam.x, -tam.y);
    MaTran3x3 r  = taoMaTranQuay(gocDo);
    MaTran3x3 t2 = taoMaTranTinhTien(tam.x, tam.y);
    return nhanMaTran3x3(t2, nhanMaTran3x3(r, t1));
}

MaTran3x3 taoMaTranTyLeQuanhTam(double sx, double sy, const Diem2D& tam) {
    MaTran3x3 t1 = taoMaTranTinhTien(-tam.x, -tam.y);
    MaTran3x3 s  = taoMaTranTyLe(sx, sy);
    MaTran3x3 t2 = taoMaTranTinhTien(tam.x, tam.y);
    return nhanMaTran3x3(t2, nhanMaTran3x3(s, t1));
}

MaTran3x3 taoMaTranDoiXungTrucX() {
    MaTran3x3 maTran;
    maTran.m[1][1] = -1.0;
    return maTran;
}

MaTran3x3 taoMaTranDoiXungTrucY() {
    MaTran3x3 maTran;
    maTran.m[0][0] = -1.0;
    return maTran;
}

MaTran3x3 taoMaTranDoiXungDuongThang(const Diem2D& diem1, const Diem2D& diem2) {
    double dx = diem2.x - diem1.x;
    double dy = diem2.y - diem1.y;
    if (std::fabs(dx) < 1e-9 && std::fabs(dy) < 1e-9) {
        return taoMaTranDonVi();
    }

    double gocDo = radianSangDo(std::atan2(dy, dx));
    MaTran3x3 t1    = taoMaTranTinhTien(-diem1.x, -diem1.y);
    MaTran3x3 rAm   = taoMaTranQuay(-gocDo);
    MaTran3x3 dxX   = taoMaTranDoiXungTrucX();
    MaTran3x3 rDuong = taoMaTranQuay(gocDo);
    MaTran3x3 t2    = taoMaTranTinhTien(diem1.x, diem1.y);

    MaTran3x3 ketQua = nhanMaTran3x3(rAm, t1);
    ketQua = nhanMaTran3x3(dxX, ketQua);
    ketQua = nhanMaTran3x3(rDuong, ketQua);
    ketQua = nhanMaTran3x3(t2, ketQua);
    return ketQua;
}

Diem2D tinhTienDiem(const Diem2D& diem, double tx, double ty) {
    return apDungMaTran(taoMaTranTinhTien(tx, ty), diem);
}

Diem2D quayDiemQuanhTam(const Diem2D& diem, double gocDo, const Diem2D& tam) {
    return apDungMaTran(taoMaTranQuayQuanhTam(gocDo, tam), diem);
}

Diem2D tyLeDiemQuanhTam(const Diem2D& diem, double sx, double sy, const Diem2D& tam) {
    return apDungMaTran(taoMaTranTyLeQuanhTam(sx, sy, tam), diem);
}

Diem2D doiXungDiemQuaDuongThang(const Diem2D& diem, const Diem2D& diem1, const Diem2D& diem2) {
    return apDungMaTran(taoMaTranDoiXungDuongThang(diem1, diem2), diem);
}

Diem2D layTamTuong(const Tuong& tuong) {
    return Diem2D((tuong.d1.x + tuong.d2.x) * 0.5,
                  (tuong.d1.y + tuong.d2.y) * 0.5);
}

void bienDoiTuong(Tuong& tuong, const MaTran3x3& maTran) {
    tuong.d1 = apDungMaTran(maTran, tuong.d1);
    tuong.d2 = apDungMaTran(maTran, tuong.d2);
}

void bienDoiCuaDi(CuaDi& cuaDi, const MaTran3x3& maTran, bool latHuongMo) {
    cuaDi.banLe    = apDungMaTran(maTran, cuaDi.banLe);
    cuaDi.diemCuoi = apDungMaTran(maTran, cuaDi.diemCuoi);
    cuaDi.banKinh  = khoangCachHaiDiem(cuaDi.banLe, cuaDi.diemCuoi);

    if (latHuongMo) {
        cuaDi.huongMo = -cuaDi.huongMo;
    }

    double gocGoc = radianSangDo(std::atan2(cuaDi.diemCuoi.y - cuaDi.banLe.y,
                                            cuaDi.diemCuoi.x - cuaDi.banLe.x));
    cuaDi.gocBatDau  = gocGoc;
    cuaDi.gocKetThuc = gocGoc + (cuaDi.huongMo >= 0 ? 90.0 : -90.0);
}

void bienDoiCuaSo(CuaSo& cuaSo, const MaTran3x3& maTran) {
    cuaSo.d1 = apDungMaTran(maTran, cuaSo.d1);
    cuaSo.d2 = apDungMaTran(maTran, cuaSo.d2);
}

void bienDoiNoiThat(NoiThat& noiThat, const MaTran3x3& maTran,
                    double gocQuayThemDo, double tyLeX, double tyLeY) {
    noiThat.tam = apDungMaTran(maTran, noiThat.tam);
    noiThat.gocDo += gocQuayThemDo;
    if (tyLeX > 0.0) {
        noiThat.rong *= tyLeX;
    }
    if (tyLeY > 0.0) {
        noiThat.cao *= tyLeY;
    }
    if (tyLeX > 0.0 && tyLeY > 0.0) {
        noiThat.banKinh *= (tyLeX + tyLeY) * 0.5;
    }
}

void bienDoiPhong(std::vector<Tuong>& dsTuong, const std::vector<size_t>& dsChiSoTuong,
                  const MaTran3x3& maTran) {
    for (size_t i = 0; i < dsChiSoTuong.size(); ++i) {
        size_t chiSo = dsChiSoTuong[i];
        if (chiSo < dsTuong.size()) {
            bienDoiTuong(dsTuong[chiSo], maTran);
        }
    }
}

} // namespace mb2d
