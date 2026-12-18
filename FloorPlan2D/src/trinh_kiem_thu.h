#ifndef FLOORPLAN2D_TEST_RUNNER_H
#define FLOORPLAN2D_TEST_RUNNER_H

#include <string>
#include <vector>

namespace mb2d {

struct KetQuaKiemThu {
    std::string ten;
    bool dat;

    KetQuaKiemThu() : ten(""), dat(false) {}
    KetQuaKiemThu(const std::string& t, bool d) : ten(t), dat(d) {}
};

struct BaoCaoKiemThu {
    std::string tenBo;
    std::vector<KetQuaKiemThu> danhSach;
    int soDat;
    int tongSo;

    BaoCaoKiemThu() : tenBo(""), soDat(0), tongSo(0) {}

    void them(const std::string& ten, bool dat) {
        danhSach.push_back(KetQuaKiemThu(ten, dat));
        ++tongSo;
        if (dat) {
            ++soDat;
        }
    }
};

BaoCaoKiemThu chayKiemThuBienDoi();
BaoCaoKiemThu chayKiemThuXenVaTep();
BaoCaoKiemThu chayKiemThuTongHopQA();
BaoCaoKiemThu chayTatCaBoKiemThu();

} // namespace mb2d

#endif // FLOORPLAN2D_TEST_RUNNER_H
