# FloorPlan 2D — Ứng Dụng Thiết Kế Mặt Bằng Nhà Ở 2D

Đồ án giữa kì môn **Đồ họa máy tính** viết bằng **C++11 + OpenGL / FreeGLUT**, cài đặt trực tiếp toàn bộ thuật toán đồ họa trên bộ đệm điểm ảnh (`PixelBuffer`):
- **Bresenham** (đoạn thẳng 8 góc phần tư, nét dày, nét đứt)
- **Midpoint** (đường tròn, cung 1/4 mở cửa, ellipse)
- **Cohen-Sutherland** (xén hình tương tác với 4 tay cầm góc đỏ)
- **Biến đổi 2D** bằng ma trận đồng nhất `3×3` (Tịnh tiến, Quay quanh tâm, Tỷ lệ quanh tâm, Đối xứng 2D)
- **Flood Fill (BFS Queue)** & **Boundary Fill (DFS Stack)** khử đệ quy

## Cách biên dịch & chạy (Windows / Dev-C++ MinGW64)

```bat
cd FloorPlan2D
build.bat
build\FloorPlan2D.exe
```

Hoặc bằng `make`:
```bash
make
```

## Cấu trúc thư mục
- `src/`: Mã nguồn C++ (`main.cpp`, `types.h`, `canvas.*`, `algo_draw.*`, `algo_clip.*`, `algo_fill.*`, `algo_transform.*`, `ui.*`, `io_manager.*`)
- `tests/`: 3 bộ kiểm thử tự động (`test_transform.cpp`, `test_clip_io.cpp`, `test_qa_all.cpp` — 20/20 test PASS)
- `docs/BaoCao_GiuaKi.md`: Báo cáo giữa kì đầy đủ + kịch bản demo thuyết trình cho 3 thành viên
