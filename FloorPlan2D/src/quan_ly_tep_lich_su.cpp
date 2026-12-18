#include "quan_ly_tep_lich_su.h"

#include <fstream>
#include <sstream>

namespace mb2d {

QuanLyLichSu::QuanLyLichSu(size_t soBuocToiDa)
    : m_soBuocToiDa(soBuocToiDa) {}

BanLuuTrangThai QuanLyLichSu::chupTrangThai(const TrangThaiUngDung& trangThai) {
    BanLuuTrangThai banLuu;
    banLuu.dsTuong         = trangThai.dsTuong;
    banLuu.dsCuaDi         = trangThai.dsCuaDi;
    banLuu.dsCuaSo         = trangThai.dsCuaSo;
    banLuu.dsNoiThat       = trangThai.dsNoiThat;
    banLuu.dsHatGiongPhong = trangThai.dsHatGiongPhong;
    banLuu.dsNhanPhong     = trangThai.dsNhanPhong;
    banLuu.maTiepTheo      = trangThai.maTiepTheo;
    banLuu.soPhongTiepTheo = trangThai.soPhongTiepTheo;
    return banLuu;
}

void QuanLyLichSu::khoiPhucTrangThai(const BanLuuTrangThai& banLuu, TrangThaiUngDung& trangThai) {
    trangThai.dsTuong         = banLuu.dsTuong;
    trangThai.dsCuaDi         = banLuu.dsCuaDi;
    trangThai.dsCuaSo         = banLuu.dsCuaSo;
    trangThai.dsNoiThat       = banLuu.dsNoiThat;
    trangThai.dsHatGiongPhong = banLuu.dsHatGiongPhong;
    trangThai.dsNhanPhong     = banLuu.dsNhanPhong;
    trangThai.maTiepTheo      = banLuu.maTiepTheo;
    trangThai.soPhongTiepTheo = banLuu.soPhongTiepTheo;

    for (size_t i = 0; i < trangThai.dsTuong.size(); ++i)   trangThai.dsTuong[i].dangChon = false;
    for (size_t i = 0; i < trangThai.dsCuaDi.size(); ++i)   trangThai.dsCuaDi[i].dangChon = false;
    for (size_t i = 0; i < trangThai.dsCuaSo.size(); ++i)   trangThai.dsCuaSo[i].dangChon = false;
    for (size_t i = 0; i < trangThai.dsNoiThat.size(); ++i) trangThai.dsNoiThat[i].dangChon = false;
    trangThai.loaiDangChon = CHON_KHONG;
    trangThai.maDangChon   = -1;
}

void QuanLyLichSu::luuBanSao(const TrangThaiUngDung& trangThai) {
    m_nganXepHoanTac.push_back(chupTrangThai(trangThai));
    if (m_nganXepHoanTac.size() > m_soBuocToiDa) {
        m_nganXepHoanTac.erase(m_nganXepHoanTac.begin());
    }
    m_nganXepLamLai.clear();
}

bool QuanLyLichSu::hoanTac(TrangThaiUngDung& trangThai) {
    if (m_nganXepHoanTac.empty()) {
        return false;
    }
    m_nganXepLamLai.push_back(chupTrangThai(trangThai));
    BanLuuTrangThai truocDo = m_nganXepHoanTac.back();
    m_nganXepHoanTac.pop_back();
    khoiPhucTrangThai(truocDo, trangThai);
    return true;
}

bool QuanLyLichSu::lamLai(TrangThaiUngDung& trangThai) {
    if (m_nganXepLamLai.empty()) {
        return false;
    }
    m_nganXepHoanTac.push_back(chupTrangThai(trangThai));
    BanLuuTrangThai tiepTheo = m_nganXepLamLai.back();
    m_nganXepLamLai.pop_back();
    khoiPhucTrangThai(tiepTheo, trangThai);
    return true;
}

void QuanLyLichSu::xoaLichSu() {
    m_nganXepHoanTac.clear();
    m_nganXepLamLai.clear();
}

// ============================================================================
// Luu / Tai mat bang (.txt)
// ============================================================================
bool luuMatBang(const std::string& duongDanTep, const TrangThaiUngDung& trangThai) {
    std::ofstream tepGhi(duongDanTep.c_str());
    if (!tepGhi.is_open()) {
        return false;
    }

    tepGhi << "# FloorPlan2D Save File v1\n";
    tepGhi << "META " << trangThai.maTiepTheo << " " << trangThai.soPhongTiepTheo << "\n";

    for (size_t i = 0; i < trangThai.dsTuong.size(); ++i) {
        const Tuong& t = trangThai.dsTuong[i];
        tepGhi << "WALL " << t.ma << " "
               << t.d1.x << " " << t.d1.y << " "
               << t.d2.x << " " << t.d2.y << " "
               << t.doDay << " "
               << static_cast<int>(t.mau.r) << " "
               << static_cast<int>(t.mau.g) << " "
               << static_cast<int>(t.mau.b) << "\n";
    }

    for (size_t i = 0; i < trangThai.dsCuaDi.size(); ++i) {
        const CuaDi& c = trangThai.dsCuaDi[i];
        tepGhi << "DOOR " << c.ma << " " << c.maTuong << " "
               << c.banLe.x << " " << c.banLe.y << " "
               << c.diemCuoi.x << " " << c.diemCuoi.y << " "
               << c.banKinh << " " << c.gocBatDau << " " << c.gocKetThuc << " "
               << c.huongMo << " "
               << static_cast<int>(c.mau.r) << " "
               << static_cast<int>(c.mau.g) << " "
               << static_cast<int>(c.mau.b) << "\n";
    }

    for (size_t i = 0; i < trangThai.dsCuaSo.size(); ++i) {
        const CuaSo& cs = trangThai.dsCuaSo[i];
        tepGhi << "WINDOW " << cs.ma << " " << cs.maTuong << " "
               << cs.d1.x << " " << cs.d1.y << " "
               << cs.d2.x << " " << cs.d2.y << " "
               << cs.doDay << " "
               << static_cast<int>(cs.mau.r) << " "
               << static_cast<int>(cs.mau.g) << " "
               << static_cast<int>(cs.mau.b) << "\n";
    }

    for (size_t i = 0; i < trangThai.dsNoiThat.size(); ++i) {
        const NoiThat& nt = trangThai.dsNoiThat[i];
        tepGhi << "FURNITURE " << nt.ma << " " << static_cast<int>(nt.loai) << " "
               << nt.tam.x << " " << nt.tam.y << " "
               << nt.rong << " " << nt.cao << " " << nt.banKinh << " " << nt.gocDo << " "
               << static_cast<int>(nt.mau.r) << " "
               << static_cast<int>(nt.mau.g) << " "
               << static_cast<int>(nt.mau.b) << "\n";
    }

    for (size_t i = 0; i < trangThai.dsHatGiongPhong.size(); ++i) {
        const HatGiongPhong& hg = trangThai.dsHatGiongPhong[i];
        tepGhi << "SEED " << hg.ma << " " << hg.x << " " << hg.y << " "
               << static_cast<int>(hg.mauTo.r) << " "
               << static_cast<int>(hg.mauTo.g) << " "
               << static_cast<int>(hg.mauTo.b) << "\n";
    }

    for (size_t i = 0; i < trangThai.dsNhanPhong.size(); ++i) {
        const NhanPhong& np = trangThai.dsNhanPhong[i];
        tepGhi << "LABEL " << np.ma << " " << np.viTri.x << " " << np.viTri.y << " " << np.noiDung << "\n";
    }

    tepGhi.flush();
    return tepGhi.good();
}

bool taiMatBang(const std::string& duongDanTep, TrangThaiUngDung& trangThai) {
    std::ifstream tepDoc(duongDanTep.c_str());
    if (!tepDoc.is_open()) {
        return false;
    }

    std::vector<Tuong> dsTuong;
    std::vector<CuaDi> dsCuaDi;
    std::vector<CuaSo> dsCuaSo;
    std::vector<NoiThat> dsNoiThat;
    std::vector<HatGiongPhong> dsHatGiong;
    std::vector<NhanPhong> dsNhan;
    int maTiep = 1;
    int soPhongTiep = 1;

    std::string dong;
    while (std::getline(tepDoc, dong)) {
        if (dong.empty() || dong[0] == '#') {
            continue;
        }
        std::istringstream luong(dong);
        std::string the;
        luong >> the;

        if (the == "META") {
            luong >> maTiep >> soPhongTiep;
        } else if (the == "WALL") {
            Tuong t;
            int r = 30, g = 41, b = 59;
            if (luong >> t.ma >> t.d1.x >> t.d1.y >> t.d2.x >> t.d2.y >> t.doDay >> r >> g >> b) {
                t.mau = MauSac(static_cast<unsigned char>(r),
                               static_cast<unsigned char>(g),
                               static_cast<unsigned char>(b));
                dsTuong.push_back(t);
            }
        } else if (the == "DOOR") {
            CuaDi c;
            int r = 234, g = 88, b = 12;
            if (luong >> c.ma >> c.maTuong >> c.banLe.x >> c.banLe.y
                      >> c.diemCuoi.x >> c.diemCuoi.y >> c.banKinh
                      >> c.gocBatDau >> c.gocKetThuc >> c.huongMo >> r >> g >> b) {
                c.mau = MauSac(static_cast<unsigned char>(r),
                               static_cast<unsigned char>(g),
                               static_cast<unsigned char>(b));
                dsCuaDi.push_back(c);
            }
        } else if (the == "WINDOW") {
            CuaSo cs;
            int r = 37, g = 99, b = 235;
            if (luong >> cs.ma >> cs.maTuong >> cs.d1.x >> cs.d1.y >> cs.d2.x >> cs.d2.y >> cs.doDay >> r >> g >> b) {
                cs.mau = MauSac(static_cast<unsigned char>(r),
                                static_cast<unsigned char>(g),
                                static_cast<unsigned char>(b));
                dsCuaSo.push_back(cs);
            }
        } else if (the == "FURNITURE") {
            NoiThat nt;
            int loaiSo = 0;
            int r = 100, g = 116, b = 139;
            if (luong >> nt.ma >> loaiSo >> nt.tam.x >> nt.tam.y
                      >> nt.rong >> nt.cao >> nt.banKinh >> nt.gocDo >> r >> g >> b) {
                nt.loai = static_cast<LoaiNoiThat>(loaiSo);
                nt.mau = MauSac(static_cast<unsigned char>(r),
                                static_cast<unsigned char>(g),
                                static_cast<unsigned char>(b));
                dsNoiThat.push_back(nt);
            }
        } else if (the == "SEED") {
            HatGiongPhong hg;
            int r = 254, g = 243, b = 199;
            if (luong >> hg.ma >> hg.x >> hg.y >> r >> g >> b) {
                hg.mauTo = MauSac(static_cast<unsigned char>(r),
                                  static_cast<unsigned char>(g),
                                  static_cast<unsigned char>(b));
                dsHatGiong.push_back(hg);
            }
        } else if (the == "LABEL") {
            NhanPhong np;
            if (luong >> np.ma >> np.viTri.x >> np.viTri.y) {
                std::string chu;
                std::getline(luong, chu);
                if (!chu.empty() && chu[0] == ' ') {
                    chu.erase(0, 1);
                }
                np.noiDung = chu;
                dsNhan.push_back(np);
            }
        }
    }

    trangThai.dsTuong         = dsTuong;
    trangThai.dsCuaDi         = dsCuaDi;
    trangThai.dsCuaSo         = dsCuaSo;
    trangThai.dsNoiThat       = dsNoiThat;
    trangThai.dsHatGiongPhong = dsHatGiong;
    trangThai.dsNhanPhong     = dsNhan;
    trangThai.maTiepTheo      = maTiep;
    trangThai.soPhongTiepTheo = soPhongTiep;
    trangThai.loaiDangChon    = CHON_KHONG;
    trangThai.maDangChon      = -1;
    return true;
}

} // namespace mb2d
