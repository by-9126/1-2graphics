#include "thuat_toan_xen.h"

#include <cmath>

namespace mb2d {

int tinhMaVung(double x, double y, const KhungXen& khung) {
    int ma = MA_TRONG;
    if (x < static_cast<double>(khung.xMin)) {
        ma |= MA_TRAI;
    } else if (x > static_cast<double>(khung.xMax)) {
        ma |= MA_PHAI;
    }
    if (y < static_cast<double>(khung.yMin)) {
        ma |= MA_DUOI;
    } else if (y > static_cast<double>(khung.yMax)) {
        ma |= MA_TREN;
    }
    return ma;
}

bool xenCohenSutherland(double x1, double y1, double x2, double y2,
                        const KhungXen& khung,
                        double& xq1, double& yq1, double& xq2, double& yq2) {
    double xMin = static_cast<double>(khung.xMin);
    double xMax = static_cast<double>(khung.xMax);
    double yMin = static_cast<double>(khung.yMin);
    double yMax = static_cast<double>(khung.yMax);

    int ma1 = tinhMaVung(x1, y1, khung);
    int ma2 = tinhMaVung(x2, y2, khung);
    bool chapNhan = false;

    while (true) {
        if ((ma1 | ma2) == 0) {
            chapNhan = true;
            break;
        } else if ((ma1 & ma2) != 0) {
            break;
        } else {
            int maNgoai = (ma1 != 0) ? ma1 : ma2;
            double x = 0.0;
            double y = 0.0;
            double dx = x2 - x1;
            double dy = y2 - y1;

            if (maNgoai & MA_TREN) {
                x = (std::fabs(dy) > 1e-9) ? (x1 + dx * (yMax - y1) / dy) : x1;
                y = yMax;
            } else if (maNgoai & MA_DUOI) {
                x = (std::fabs(dy) > 1e-9) ? (x1 + dx * (yMin - y1) / dy) : x1;
                y = yMin;
            } else if (maNgoai & MA_PHAI) {
                y = (std::fabs(dx) > 1e-9) ? (y1 + dy * (xMax - x1) / dx) : y1;
                x = xMax;
            } else if (maNgoai & MA_TRAI) {
                y = (std::fabs(dx) > 1e-9) ? (y1 + dy * (xMin - x1) / dx) : y1;
                x = xMin;
            }

            if (maNgoai == ma1) {
                x1 = x;
                y1 = y;
                ma1 = tinhMaVung(x1, y1, khung);
            } else {
                x2 = x;
                y2 = y;
                ma2 = tinhMaVung(x2, y2, khung);
            }
        }
    }

    if (chapNhan) {
        xq1 = x1;
        yq1 = y1;
        xq2 = x2;
        yq2 = y2;
    }
    return chapNhan;
}

bool xenCohenSutherland(const Diem2D& d1, const Diem2D& d2,
                        const KhungXen& khung,
                        Diem2D& d1SauXen, Diem2D& d2SauXen) {
    return xenCohenSutherland(d1.x, d1.y, d2.x, d2.y, khung,
                              d1SauXen.x, d1SauXen.y, d2SauXen.x, d2SauXen.y);
}

bool diemNamTrongKhungXen(double x, double y, const KhungXen& khung) {
    return tinhMaVung(x, y, khung) == MA_TRONG;
}

} // namespace mb2d
