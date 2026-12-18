#include "../src/bang_ve.h"
#include "../src/thuat_toan_ve.h"
#include "../src/thuat_toan_to_mau.h"
#include "../src/thuat_toan_xen.h"
#include "../src/thuat_toan_bien_doi.h"
#include "../src/quan_ly_tep_lich_su.h"

#include <cmath>
#include <cstdio>

using namespace mb2d;

int main() {
    bool datHet = true;
    std::printf("=== Bo Kiem Thu Tong Hop QA ===\n");

    BangVe bangVe(1200, 800);
    bangVe.xoaNen(BangMau::NEN_BANG_VE);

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
    datHet &= bresOk;
    std::printf("[%s] Bresenham 8 goc phan tu\n", bresOk ? "PASS" : "FAIL");

    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veHinhTronMidpoint(bangVe, 600, 400, 50, BangMau::NOI_THAT);
    bool tronOk = (bangVe.layDiemAnh(650, 400) == BangMau::NOI_THAT) &&
                  (bangVe.layDiemAnh(550, 400) == BangMau::NOI_THAT) &&
                  (bangVe.layDiemAnh(600, 450) == BangMau::NOI_THAT) &&
                  (bangVe.layDiemAnh(600, 350) == BangMau::NOI_THAT);
    datHet &= tronOk;
    std::printf("[%s] Midpoint Hinh tron doi xung 4 cuc\n", tronOk ? "PASS" : "FAIL");

    veElipMidpoint(bangVe, 800, 400, 60, 30, BangMau::CUA_DI_CAM);
    bool elipOk = (bangVe.layDiemAnh(860, 400) == BangMau::CUA_DI_CAM) &&
                  (bangVe.layDiemAnh(740, 400) == BangMau::CUA_DI_CAM) &&
                  (bangVe.layDiemAnh(800, 430) == BangMau::CUA_DI_CAM) &&
                  (bangVe.layDiemAnh(800, 370) == BangMau::CUA_DI_CAM);
    datHet &= elipOk;
    std::printf("[%s] Midpoint Elip doi xung 4 cuc\n", elipOk ? "PASS" : "FAIL");

    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veHinhChuNhatBresenham(bangVe, 200, 200, 500, 500, 5, BangMau::TUONG_MAC_DINH);
    KetQuaToMau kqLoang = toMauLoangHangDoi(bangVe, 350, 350, BangMau::PHONG_XANH_DUONG);
    bool loangOk = (!kqLoang.chamBienBangVe) &&
                   (kqLoang.soDiemAnhDaTo > 80000) &&
                   (bangVe.layDiemAnh(350, 350) == BangMau::PHONG_XANH_DUONG) &&
                   (bangVe.layDiemAnh(150, 150) == BangMau::NEN_BANG_VE);
    datHet &= loangOk;
    std::printf("[%s] To mau loang BFS phong lon (%d px)\n",
                loangOk ? "PASS" : "FAIL", kqLoang.soDiemAnhDaTo);

    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veDoanThangDayBresenham(bangVe, 200, 200, 500, 200, 5, BangMau::TUONG_MAC_DINH);
    KetQuaToMau kqBienHo = toMauLoangHangDoi(bangVe, 350, 350, BangMau::PHONG_VANG_KEM);
    bool bienHoOk = kqBienHo.chamBienBangVe;
    datHet &= bienHoOk;
    std::printf("[%s] Phat hien bien ho khi to mau\n", bienHoOk ? "PASS" : "FAIL");

    bangVe.xoaNen(BangMau::NEN_BANG_VE);
    veHinhChuNhatBresenham(bangVe, 600, 200, 760, 360, 5, BangMau::TUONG_MAC_DINH);
    KetQuaToMau kqBien = toMauBienNganXep(bangVe, 680, 280, BangMau::PHONG_XANH_LA, BangMau::TUONG_MAC_DINH);
    bool bienOk = (!kqBien.chamBienBangVe) && (kqBien.soDiemAnhDaTo > 20000) &&
                  (bangVe.layDiemAnh(680, 280) == BangMau::PHONG_XANH_LA);
    datHet &= bienOk;
    std::printf("[%s] To mau bien DFS (%d px)\n", bienOk ? "PASS" : "FAIL", kqBien.soDiemAnhDaTo);

    std::printf("===============================\n");
    std::printf("Ket qua QA: %s\n", datHet ? "TAT CA DAT" : "CO LOI");
    return datHet ? 0 : 1;
}
