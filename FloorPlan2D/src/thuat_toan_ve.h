#ifndef FLOORPLAN2D_ALGO_DRAW_H
#define FLOORPLAN2D_ALGO_DRAW_H

#include "bang_ve.h"
#include "kieu_du_lieu.h"

namespace mb2d {

// ============================================================================
// Thuat toan Bresenham ve doan thang (du 8 goc phan tu)
// ============================================================================
void veDoanThangBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2, const MauSac& mau);

void veDoanThangNetDutBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2,
                                const MauSac& mau, int doDaiNet = 6, int doDaiKhoang = 4);

void veDoanThangDayBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2,
                             int doDay, const MauSac& mau);

void veHinhChuNhatBresenham(BangVe& bangVe, int x1, int y1, int x2, int y2,
                            int doDay, const MauSac& mau);

// ============================================================================
// Thuat toan Midpoint ve hinh tron, cung tron & elip
// ============================================================================
void veHinhTronMidpoint(BangVe& bangVe, int tamX, int tamY, int banKinh, const MauSac& mau);

void veCungTronMidpoint(BangVe& bangVe, int tamX, int tamY, int banKinh,
                        double gocBatDauDo, double gocKetThucDo,
                        const MauSac& mau, bool netDut = false);

void veElipMidpoint(BangVe& bangVe, int tamX, int tamY, int banKinhX, int banKinhY, const MauSac& mau);

} // namespace mb2d

#endif // FLOORPLAN2D_ALGO_DRAW_H
