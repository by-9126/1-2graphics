#ifndef FLOORPLAN2D_IO_MANAGER_H
#define FLOORPLAN2D_IO_MANAGER_H

#include "kieu_du_lieu.h"
#include <string>
#include <vector>

namespace mb2d {

struct BanLuuTrangThai {
    std::vector<Tuong> dsTuong;
    std::vector<CuaDi> dsCuaDi;
    std::vector<CuaSo> dsCuaSo;
    std::vector<NoiThat> dsNoiThat;
    std::vector<HatGiongPhong> dsHatGiongPhong;
    std::vector<NhanPhong> dsNhanPhong;
    int maTiepTheo;
    int soPhongTiepTheo;
};

class QuanLyLichSu {
public:
    explicit QuanLyLichSu(size_t soBuocToiDa = 60);

    void luuBanSao(const TrangThaiUngDung& trangThai);

    bool coTheHoanTac() const { return !m_nganXepHoanTac.empty(); }
    bool coTheLamLai() const { return !m_nganXepLamLai.empty(); }

    bool hoanTac(TrangThaiUngDung& trangThai);
    bool lamLai(TrangThaiUngDung& trangThai);

    void xoaLichSu();

private:
    static BanLuuTrangThai chupTrangThai(const TrangThaiUngDung& trangThai);
    static void khoiPhucTrangThai(const BanLuuTrangThai& banLuu, TrangThaiUngDung& trangThai);

    size_t m_soBuocToiDa;
    std::vector<BanLuuTrangThai> m_nganXepHoanTac;
    std::vector<BanLuuTrangThai> m_nganXepLamLai;
};

// ============================================================================
// Luu / Tai mat bang dang file van ban (floorplan_save.txt)
// ============================================================================
bool luuMatBang(const std::string& duongDanTep, const TrangThaiUngDung& trangThai);
bool taiMatBang(const std::string& duongDanTep, TrangThaiUngDung& trangThai);

} // namespace mb2d

#endif // FLOORPLAN2D_IO_MANAGER_H
