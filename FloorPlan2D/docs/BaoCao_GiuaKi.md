# Báo Cáo Giữa Kì: Ứng Dụng Thiết Kế Mặt Bằng Nhà Ở 2D

> Tài liệu sẽ được cập nhật xuyên suốt quá trình phát triển và hoàn thiện vào Ngày 7.

## 1. Thông Tin Dự Án
- **Ngôn ngữ & Thư viện:** C++11, OpenGL / FreeGLUT
- **Hệ tọa độ thống nhất:** Pixel `[0..W] x [0..H]`, gốc `(0, 0)` ở góc **dưới-trái** (`bottom-left`) đồng bộ giữa `glDrawPixels`, chuột GLUT (`screenToCanvas`) và tọa độ vẽ.
- **Kích thước cửa sổ mặc định:** `1200 x 800`
  - Topbar: `52 px` (`y = 748..800`)
  - Bottom Toolbar: `64 px` (`y = 0..64`)
  - Canvas vẽ: `1200 x 684` (`y = 64..748`)
