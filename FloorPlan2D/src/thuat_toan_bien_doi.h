#ifndef FLOORPLAN2D_ALGO_TRANSFORM_H
#define FLOORPLAN2D_ALGO_TRANSFORM_H

#include "kieu_du_lieu.h"
#include <vector>

namespace mb2d {

// Ma tran bien doi dong nhat 3x3 (quy uoc vector cot: p' = M * p)
struct MaTran3x3 {
    double m[3][3];

    MaTran3x3();
};

// ============================================================================
// Cac phep toan ma tran 3x3 cot loi
// ============================================================================
MaTran3x3 taoMaTranDonVi();
MaTran3x3 nhanMaTran3x3(const MaTran3x3& a, const MaTran3x3& b);
Diem2D    apDungMaTran(const MaTran3x3& maTran, const Diem2D& diem);

MaTran3x3 taoMaTranTinhTien(double tx, double ty);
MaTran3x3 taoMaTranQuay(double gocDo);
MaTran3x3 taoMaTranTyLe(double sx, double sy);

MaTran3x3 taoMaTranQuayQuanhTam(double gocDo, const Diem2D& tam);
MaTran3x3 taoMaTranTyLeQuanhTam(double sx, double sy, const Diem2D& tam);
MaTran3x3 taoMaTranDoiXungTrucX();
MaTran3x3 taoMaTranDoiXungTrucY();
MaTran3x3 taoMaTranDoiXungDuongThang(const Diem2D& diem1, const Diem2D& diem2);

// ============================================================================
// Ham tien ich bien doi truc tiep cho Diem2D
// ============================================================================
Diem2D tinhTienDiem(const Diem2D& diem, double tx, double ty);
Diem2D quayDiemQuanhTam(const Diem2D& diem, double gocDo, const Diem2D& tam);
Diem2D tyLeDiemQuanhTam(const Diem2D& diem, double sx, double sy, const Diem2D& tam);
Diem2D doiXungDiemQuaDuongThang(const Diem2D& diem, const Diem2D& diem1, const Diem2D& diem2);

// ============================================================================
// Ham bien doi cho cac doi tuong mat bang 2D
// ============================================================================
Diem2D layTamTuong(const Tuong& tuong);
void bienDoiTuong(Tuong& tuong, const MaTran3x3& maTran);

void bienDoiCuaDi(CuaDi& cuaDi, const MaTran3x3& maTran, bool latHuongMo = false);

void bienDoiCuaSo(CuaSo& cuaSo, const MaTran3x3& maTran);

void bienDoiNoiThat(NoiThat& noiThat, const MaTran3x3& maTran,
                    double gocQuayThemDo = 0.0, double tyLeX = 1.0, double tyLeY = 1.0);

void bienDoiPhong(std::vector<Tuong>& dsTuong, const std::vector<size_t>& dsChiSoTuong,
                  const MaTran3x3& maTran);

} // namespace mb2d

#endif // FLOORPLAN2D_ALGO_TRANSFORM_H
