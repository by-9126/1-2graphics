#ifndef FLOORPLAN2D_ALGO_CLIP_H
#define FLOORPLAN2D_ALGO_CLIP_H

#include "kieu_du_lieu.h"

namespace mb2d {

// Ma vung 4-bit Cohen-Sutherland
const int MA_TRONG = 0; // 0000
const int MA_TRAI  = 1; // 0001
const int MA_PHAI  = 2; // 0010
const int MA_DUOI  = 4; // 0100
const int MA_TREN  = 8; // 1000

int tinhMaVung(double x, double y, const KhungXen& khung);

bool xenCohenSutherland(double x1, double y1, double x2, double y2,
                        const KhungXen& khung,
                        double& xq1, double& yq1, double& xq2, double& yq2);

bool xenCohenSutherland(const Diem2D& d1, const Diem2D& d2,
                        const KhungXen& khung,
                        Diem2D& d1SauXen, Diem2D& d2SauXen);

bool diemNamTrongKhungXen(double x, double y, const KhungXen& khung);

} // namespace mb2d

#endif // FLOORPLAN2D_ALGO_CLIP_H
