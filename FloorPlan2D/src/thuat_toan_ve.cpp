#include "thuat_toan_ve.h"

#include <cmath>
#include <cstdlib>

namespace mb2d {

namespace {
    const double SO_PI = 3.14159265358979323846;

    void veDiemDay(BangVe& bangVe, int tamX, int tamY, int doDay, const MauSac& mau) {
        if (doDay <= 1) {
            bangVe.datDiemAnhCatVung(tamX, tamY, mau);
            return;
        }
        int nuaDuoi = -(doDay / 2);
        int nuaTren = nuaDuoi + doDay - 1;
        for (int dy = nuaDuoi; dy <= nuaTren; ++dy) {
            for (int dx = nuaDuoi; dx <= nuaTren; ++dx) {
                bangVe.datDiemAnhCatVung(tamX + dx, tamY + dy, mau);
            }
        }
    }

    double chuanHoaGoc360(double gocDo) {
        double goc = std::fmod(gocDo, 360.0);
        if (goc < 0.0) {
            goc += 360.0;
        }
        return goc;
    }

    bool diemThuocCung(int dx, int dy, double gocBatDauDo, double gocKetThucDo) {
        double khoangGoc = gocKetThucDo - gocBatDauDo;
        if (khoangGoc >= 360.0 || khoangGoc <= -360.0) {
            return true;
        }

        double batDau = gocBatDauDo;
        double ketThuc = gocKetThucDo;
        if (ketThuc < batDau) {
            double tam = batDau;
            batDau = ketThuc;
            ketThuc = tam;
        }

        double goc = std::atan2(static_cast<double>(dy), static_cast<double>(dx)) * 180.0 / SO_PI;
        double gocChuan = chuanHoaGoc360(goc);
        double batDauChuan = chuanHoaGoc360(batDau);
        double doMo = ketThuc - batDau;

        double lech = chuanHoaGoc360(gocChuan - batDauChuan);
        return lech <= doMo + 0.5 || lech >= 359.5;
    }

    void ve8DiemCungTron(BangVe& bangVe, int tamX, int tamY, int x, int y,
                         double gocBatDauDo, double gocKetThucDo, const MauSac& mau) {
        const int dsDiem[8][2] = {
            {  x,  y }, {  y,  x },
            { -y,  x }, { -x,  y },
            { -x, -y }, { -y, -x },
            {  y, -x }, {  x, -y }
        };
        for (int i = 0; i < 8; ++i) {
            int dx = dsDiem[i][0];
            int dy = dsDiem[i][1];
            if (diemThuocCung(dx, dy, gocBatDauDo, gocKetThucDo)) {
                bangVe.datDiemAnhCatVung(tamX + dx, tamY + dy, mau);
            }
        }
    }
}

void veDoanThangBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2, const MauSac& mau) {
    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int buocX = (x1 < x2) ? 1 : -1;
    int buocY = (y1 < y2) ? 1 : -1;
    int saiSo = dx - dy;

    int x = x1;
    int y = y1;
    while (true) {
        bangVe.datDiemAnhCatVung(x, y, mau);
        if (x == x2 && y == y2) {
            break;
        }
        int saiSo2 = 2 * saiSo;
        if (saiSo2 > -dy) {
            saiSo -= dy;
            x += buocX;
        }
        if (saiSo2 < dx) {
            saiSo += dx;
            y += buocY;
        }
    }
}

void veDoanThangNetDutBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2,
                                const MauSac& mau, int doDaiNet, int doDaiKhoang) {
    if (doDaiNet <= 0) doDaiNet = 4;
    if (doDaiKhoang < 0) doDaiKhoang = 0;
    int chuKy = doDaiNet + doDaiKhoang;

    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int buocX = (x1 < x2) ? 1 : -1;
    int buocY = (y1 < y2) ? 1 : -1;
    int saiSo = dx - dy;

    int x = x1;
    int y = y1;
    int buoc = 0;
    while (true) {
        if (chuKy == 0 || (buoc % chuKy) < doDaiNet) {
            bangVe.datDiemAnhCatVung(x, y, mau);
        }
        if (x == x2 && y == y2) {
            break;
        }
        int saiSo2 = 2 * saiSo;
        if (saiSo2 > -dy) {
            saiSo -= dy;
            x += buocX;
        }
        if (saiSo2 < dx) {
            saiSo += dx;
            y += buocY;
        }
        ++buoc;
    }
}

void veDoanThangDayBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2,
                             int doDay, const MauSac& mau) {
    if (doDay <= 1) {
        veDoanThangBresenham(bangVe, x1, y1, x2, y2, mau);
        return;
    }

    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    int buocX = (x1 < x2) ? 1 : -1;
    int buocY = (y1 < y2) ? 1 : -1;
    int saiSo = dx - dy;

    int x = x1;
    int y = y1;
    while (true) {
        veDiemDay(bangVe, x, y, doDay, mau);
        if (x == x2 && y == y2) {
            break;
        }
        int saiSo2 = 2 * saiSo;
        if (saiSo2 > -dy) {
            saiSo -= dy;
            x += buocX;
        }
        if (saiSo2 < dx) {
            saiSo += dx;
            y += buocY;
        }
    }
}

void veHinhChuNhatBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2,
                            int doDay, const MauSac& mau) {
    veDoanThangDayBresenham(bangVe, x1, y1, x2, y1, doDay, mau);
    veDoanThangDayBresenham(bangVe, x2, y1, x2, y2, doDay, mau);
    veDoanThangDayBresenham(bangVe, x2, y2, x1, y2, doDay, mau);
    veDoanThangDayBresenham(bangVe, x1, y2, x1, y1, doDay, mau);
}

void veHinhTronMidpoint(BangVe& bangVe, int tamX, int tamY, int banKinh, const MauSac& mau) {
    if (banKinh < 0) {
        return;
    }
    if (banKinh == 0) {
        bangVe.datDiemAnhCatVung(tamX, tamY, mau);
        return;
    }

    int x = 0;
    int y = banKinh;
    int p = 1 - banKinh;

    auto ve8Diem = [&](int px, int py) {
        bangVe.datDiemAnhCatVung(tamX + px, tamY + py, mau);
        bangVe.datDiemAnhCatVung(tamX - px, tamY + py, mau);
        bangVe.datDiemAnhCatVung(tamX + px, tamY - py, mau);
        bangVe.datDiemAnhCatVung(tamX - px, tamY - py, mau);
        bangVe.datDiemAnhCatVung(tamX + py, tamY + px, mau);
        bangVe.datDiemAnhCatVung(tamX - py, tamY + px, mau);
        bangVe.datDiemAnhCatVung(tamX + py, tamY - px, mau);
        bangVe.datDiemAnhCatVung(tamX - py, tamY - px, mau);
    };

    ve8Diem(x, y);
    while (x < y) {
        ++x;
        if (p < 0) {
            p += 2 * x + 1;
        } else {
            --y;
            p += 2 * (x - y) + 1;
        }
        ve8Diem(x, y);
    }
}

void veCungTronMidpoint(BangVe& bangVe, int tamX, int tamY, int banKinh,
                        double gocBatDauDo, double gocKetThucDo,
                        const MauSac& mau, bool netDut) {
    if (banKinh < 0) {
        return;
    }
    if (banKinh == 0) {
        bangVe.datDiemAnhCatVung(tamX, tamY, mau);
        return;
    }

    int x = 0;
    int y = banKinh;
    int p = 1 - banKinh;
    int buoc = 0;

    ve8DiemCungTron(bangVe, tamX, tamY, x, y, gocBatDauDo, gocKetThucDo, mau);
    while (x < y) {
        ++x;
        if (p < 0) {
            p += 2 * x + 1;
        } else {
            --y;
            p += 2 * (x - y) + 1;
        }
        ++buoc;
        if (!netDut || ((buoc % 6) < 4)) {
            ve8DiemCungTron(bangVe, tamX, tamY, x, y, gocBatDauDo, gocKetThucDo, mau);
        }
    }
}

void veElipMidpoint(BangVe& bangVe, int tamX, int tamY, int banKinhX, int banKinhY, const MauSac& mau) {
    if (banKinhX < 0 || banKinhY < 0) {
        return;
    }
    if (banKinhX == 0 && banKinhY == 0) {
        bangVe.datDiemAnhCatVung(tamX, tamY, mau);
        return;
    }

    auto ve4Diem = [&](int px, int py) {
        bangVe.datDiemAnhCatVung(tamX + px, tamY + py, mau);
        bangVe.datDiemAnhCatVung(tamX - px, tamY + py, mau);
        bangVe.datDiemAnhCatVung(tamX + px, tamY - py, mau);
        bangVe.datDiemAnhCatVung(tamX - px, tamY - py, mau);
    };

    double rx2 = static_cast<double>(banKinhX) * static_cast<double>(banKinhX);
    double ry2 = static_cast<double>(banKinhY) * static_cast<double>(banKinhY);
    double haiRx2 = 2.0 * rx2;
    double haiRy2 = 2.0 * ry2;

    int x = 0;
    int y = banKinhY;
    double px = 0.0;
    double py = haiRx2 * y;

    // Vung 1: |do doc| < 1
    double p1 = ry2 - (rx2 * banKinhY) + (0.25 * rx2);
    ve4Diem(x, y);
    while (px < py) {
        ++x;
        px += haiRy2;
        if (p1 < 0.0) {
            p1 += ry2 + px;
        } else {
            --y;
            py -= haiRx2;
            p1 += ry2 + px - py;
        }
        ve4Diem(x, y);
    }

    // Vung 2: |do doc| >= 1
    double p2 = ry2 * (x + 0.5) * (x + 0.5) +
                rx2 * (y - 1.0) * (y - 1.0) -
                rx2 * ry2;
    while (y > 0) {
        --y;
        py -= haiRx2;
        if (p2 > 0.0) {
            p2 += rx2 - py;
        } else {
            ++x;
            px += haiRy2;
            p2 += rx2 - py + px;
        }
        ve4Diem(x, y);
    }
}

} // namespace mb2d
