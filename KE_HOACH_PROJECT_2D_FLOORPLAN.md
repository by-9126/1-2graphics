# Kế Hoạch Dự Án Giữa Kì: Ứng Dụng Thiết Kế Mặt Bằng Nhà Ở 2D

> **Môn học:** Đồ họa máy tính (C++ / OpenGL - GLUT)  
> **Quy mô nhóm:** 3 thành viên  
> **Thời gian dự kiến:** 7 ngày (có thể giãn thành 2 tuần nếu mỗi ngày tương ứng 1–2 buổi làm việc)  
> **Nền tảng kỹ thuật:** C++ & OpenGL/GLUT (kế thừa trực tiếp từ các bài Lab trong thư mục `Lab_DH`)

---

## 1. Tổng Quan Sản Phẩm & Phạm Vi Tính Năng

Ứng dụng cho phép người dùng thiết kế mặt bằng căn hộ/nhà ở 2D trực quan (tham khảo giao diện `Future_Apartment`):
- **Vẽ kiến trúc:** Vẽ phòng (`Room`), vẽ tường (`Wall`), đặt cửa ra vào (`Door` màu cam + cung mở cửa), cửa sổ (`Window` màu xanh dương), nội thất/tủ (`Closet`/bàn tròn) và hiển thị kích thước (`Dimension`).
- **Thao tác chỉnh sửa đối tượng:** Chọn tường/đối tượng (`Select`), di chuyển (tịnh tiến), xoay, phóng to/thu nhỏ (tỷ lệ), lật đối xứng, `Undo/Redo`, `Reset`.
- **Xử lý đồ họa cốt lõi:** Tô màu nền từng phòng/khu vực và xén hình theo vùng hiển thị (`Clipping Window`).

---

## 2. Bản Đồ Thuật Toán & Kế Thừa Từ Các Bài Lab

| Thuật toán | Ứng dụng trong đồ án | Kế thừa từ Lab | Trạng thái (Thêm / Bớt) |
| :--- | :--- | :--- | :--- |
| **Bresenham (Đoạn thẳng)** | Vẽ tường (có độ dày), khung phòng, cửa đi, cửa sổ, đường đo kích thước | `Lab02_VeDuongThang_3Cach.cpp` & `drawLine` tổng quát ở `Lab05` | **Bắt buộc** |
| **Midpoint (Đường tròn)** | Vẽ cung tròn 1/4 biểu diễn góc mở cửa, bàn tròn, chậu cây, cột tròn | `Lab03_Circle_Ellipse_Parabola_14_9.cpp` (`drawCircleMidpoint`) | **Bắt buộc** |
| **Flood Fill / Boundary Fill** | Tô màu nền từng phòng (xanh nhạt, vàng kem, gạch...) bằng **Queue/Stack khử đệ quy** | `Lab05_Coloring_BoundaryFill_5_10.cpp` (`boundaryFillQueue` / `Stack`) | **Bắt buộc** |
| **Cohen-Sutherland** | Xén các đoạn tường/đối tượng nằm ngoài khung vùng hiển thị (`Clipping Window` / `Viewport`) | `Lab04_Clipping_21_9.cpp` (`clipCohenSutherland`) | **Bắt buộc** |
| **Biến đổi 2D (Ma trận 3×3)** | Tịnh tiến (di chuyển), Quay quanh tâm, Tỷ lệ quanh tâm cho phòng/cửa/nội thất | `Lab07_BienDoi2D_Transformations.cpp` (`multiplyMatrix3x3`) | **Bắt buộc** |
| **Midpoint Ellipse** | Vẽ bồn rửa, bồn tắm, bàn ăn hình bầu dục | `Lab03_Circle_Ellipse_Parabola_14_9.cpp` (`drawEllipseMidpoint`) | **Gợi ý thêm** (Điểm cộng) |
| **Đối xứng 2D (Reflection)** | Lật nhanh hướng mở cửa hoặc đối xứng cụm nội thất | `Lab07_BienDoi2D_Transformations.cpp` (`transformReflectLine`) | **Gợi ý thêm** (Điểm cộng) |
| **Chế độ 3D / Camera** | Nút `3D`, `Camera` trên ảnh mẫu | *(Không thuộc phạm vi 2D)* | **Gợi ý bớt** (Đổi thành nút *Bật/Tắt Lưới* & *Bật/Tắt Xén hình*) |

---

## 3. Phân Công Vai Trò Nhóm 3 Người

| Thành viên | Vai trò chính | Module phụ trách |
| :--- | :--- | :--- |
| **Thành viên 1 (TV1)** | **Tech Lead & Core Rendering** | Kiến trúc dự án, cấu trúc dữ liệu (`Wall`, `Room`, `Door`, `Window`, `Furniture`), hệ tọa độ, `PixelBuffer`/Canvas, thuật toán **Bresenham**, **Midpoint** (tròn/ellipse), **Cohen-Sutherland** |
| **Thành viên 2 (TV2)** | **Interaction & 2D Transformations** | Bắt sự kiện chuột/bàn phím, `Snap-to-Grid`, chế độ `Draw wall` / `Select wall`, Hit-testing (chọn đối tượng), thuật toán **Biến đổi 2D** (Tịnh tiến, Quay, Tỷ lệ, Đối xứng), **Undo/Redo** |
| **Thành viên 3 (TV3)** | **Coloring, UI/UX & Features** | Thuật toán **Flood Fill / Boundary Fill** (khử đệ quy), giao diện Toolbar & Topbar (giống mockup), hiển thị nhãn phòng (`Room 1..N`) & kích thước (`Dimension`), **Save/Load** file, tài liệu & slide báo cáo |

---

## 4. Cấu Trúc Thư Mục Đề Xuất

```text
FloorPlan2D/
├── src/
│   ├── main.cpp              # Khởi tạo GLUT, vòng lặp display, mouse, keyboard
│   ├── types.h               # Struct Point2D, Color, Wall, Opening, Furniture, RoomLabel
│   ├── canvas.h / .cpp       # Pixel buffer (glDrawPixels), setPixel/getPixel, hệ lưới
│   ├── algo_draw.h / .cpp    # Bresenham Line (dày/mảnh), Midpoint Circle/Arc/Ellipse
│   ├── algo_clip.h / .cpp    # Cohen-Sutherland Clipping & Clipping Window
│   ├── algo_fill.h / .cpp    # Flood Fill & Boundary Fill (Stack/Queue khử đệ quy)
│   ├── algo_transform.h/.cpp # Ma trận 3x3: Tịnh tiến, Quay, Tỷ lệ, Đối xứng
│   ├── ui.h / .cpp           # Thanh công cụ Topbar, Bottom Toolbar, HUD, Dimension
│   └── io_manager.h / .cpp   # Lưu/Tải mặt bằng (.txt/.fp2d) & Undo/Redo stack
└── docs/
    └── BaoCao_GiuaKi.md      # Báo cáo & kịch bản demo
```

---

## 5. Lịch Trình Task Chi Tiết Theo Từng Ngày (7 Ngày)

### Ngày 1: Khởi Tạo, Thiết Kế Kiến Trúc & Data Model
**Mục tiêu cuối ngày:** Cả nhóm thống nhất cấu trúc code, biên dịch chạy được cửa sổ khung dự án chung trên Git.

- **Cả nhóm (2h đầu):**
  - [ ] Thống nhất danh sách tính năng chốt (bắt buộc vs điểm cộng).
  - [ ] Tạo repo GitHub, chia 3 nhánh: `feat/core-algo` (TV1), `feat/transform-interact` (TV2), `feat/ui-fill` (TV3) và nhánh `dev`.
  - [ ] Chốt hệ tọa độ thống nhất (khuyến nghị: pixel `[0..W] x [0..H]` với gốc dưới-trái để đồng bộ hoàn toàn giữa `glDrawPixels`, chuột GLUT và tọa độ vẽ).
- **Thành viên 1:**
  - [ ] Tạo khung dự án `FloorPlan2D/`, file `types.h` định nghĩa các struct: `Point2D`, `Pixel`, `Wall`, `Door`, `Window`, `Furniture`, `RoomSeed`, `AppState`.
  - [ ] Tạo `canvas.h/.cpp` chứa mảng `Pixel buffer[H][W]`, hàm `clearCanvas()`, `setPixel()`, `getPixel()`, và render ra màn hình bằng `glDrawPixels`.
- **Thành viên 2:**
  - [ ] Thiết lập hàm callback GLUT trong `main.cpp`: `mouse()`, `motion()`, `passiveMotion()`, `keyboard()`, `specialKeys()`.
  - [ ] Viết hàm chuyển đổi tọa độ chuột màn hình sang tọa độ Canvas (`screenToCanvas`) và hàm bắt điểm lưới (`snapToGrid`, ví dụ bước lưới 10px hoặc 20px).
- **Thành viên 3:**
  - [ ] Phác thảo bố cục giao diện (layout pixel) cho Topbar (`Undo`, `Redo`, `Grid`, `Clip`, `Reset`) và Bottom Toolbar (`Room`, `Wall`, `Door`, `Window`, `Closet`, `Dimension`, `Fill`, `Select`).
  - [ ] Viết hàm tiện ích vẽ nút bấm 2D (`drawButton`), vẽ chữ (`drawText`), và kiểm tra click trúng nút (`isPointInRect`).

---

### Ngày 2: Lõi Thuật Toán Vẽ Cơ Bản & Xén Hình
**Mục tiêu cuối ngày:** Vẽ được tường dày/mảnh, hình tròn/cung tròn và xén đoạn thẳng hoạt động độc lập trên Canvas.

- **Thành viên 1:**
  - [ ] Cài đặt `drawLineBresenham(x1, y1, x2, y2, color)` tổng quát cho cả 8 góc phần tư (kế thừa từ `Lab05`).
  - [ ] Mở rộng hàm `drawThickLineBresenham(..., thickness)` để vẽ tường đen đậm giống hình mẫu (vẽ nhiều đường song song hoặc tô ô vuông nhỏ theo từng pixel Bresenham).
  - [ ] Cài đặt `drawCircleMidpoint(xc, yc, r, color)` và `drawArcMidpoint(...)` (vẽ 1/4 đường tròn làm ký hiệu cánh cửa mở) từ `Lab03`.
- **Thành viên 2:**
  - [ ] Cài đặt `algo_transform.h/.cpp` với ma trận đồng nhất `3x3`: `translate()`, `scaleAround()`, `rotateAround()`, `reflectLine()` (kế thừa từ `Lab07`).
  - [ ] Viết bộ hàm biến đổi cho từng đối tượng (`transformWall`, `transformFurniture`, `transformRoom`).
  - [ ] Viết unit test nhỏ (in tọa độ trước/sau biến đổi) để kiểm chứng ma trận không bị sai lệch.
- **Thành viên 3:**
  - [ ] Dựng hoàn chỉnh giao diện Topbar & Bottom Toolbar tĩnh trên cửa sổ GLUT (phân vùng khu vực vẽ `Canvas` tách biệt với vùng `UI` để vẽ không bị đè lên nút).
  - [ ] Cài đặt trạng thái Active/Hover cho các nút (`Draw wall`, `Select wall`, `Room`, `Wall`, `Door`, `Window`, `Closet`, `Dimension`).

---

### Ngày 3: Công Cụ Vẽ Mặt Bằng (Room, Wall, Door, Window, Nội Thất)
**Mục tiêu cuối ngày:** Người dùng có thể dùng chuột vẽ hoàn chỉnh một mặt bằng căn hộ có phòng, tường, cửa đi, cửa sổ và đồ nội thất.

- **Thành viên 1:**
  - [ ] Tích hợp vẽ `Wall` (click 2 điểm + preview nét đứt khi đang kéo chuột).
  - [ ] Tích hợp vẽ `Room` nhanh (kéo chuột tạo hình chữ nhật 4 bức tường bằng Bresenham + tự động gán nhãn `Room 1`, `Room 2`...).
  - [ ] Thêm `drawEllipseMidpoint` (từ `Lab03`) để vẽ bàn bầu dục/bồn rửa (điểm cộng).
- **Thành viên 2:**
  - [ ] Cài đặt công cụ đặt `Door` (màu cam) và `Window` (màu xanh dương): khi click gần một bức tường, tự động bắt dính (snap) nằm đè lên đúng đoạn tường đó.
  - [ ] Khi vẽ `Door`, tự động vẽ thêm cung 1/4 hình tròn bằng **Midpoint** biểu diễn chiều mở cửa.
  - [ ] Cài đặt đặt `Closet` / Nội thất (tủ hình chữ nhật, bàn tròn dùng Midpoint).
- **Thành viên 3:**
  - [ ] Cài đặt hàm **Flood Fill** (theo màu nền `targetColor`) và **Boundary Fill** (theo màu biên `boundaryColor`) dùng **Queue/Stack khử đệ quy** (kế thừa `Lab05`) để đảm bảo không tràn stack khi tô phòng lớn.
  - [ ] Tạo bảng chọn màu (Palette 5–6 màu pastel cho các khu vực: phòng khách, phòng ngủ, bếp, WC, ban công).

---

### Ngày 4: Chọn Đối Tượng & Biến Đổi 2D Tương Tác
**Mục tiêu cuối ngày:** Chọn được tường/phòng/nội thất bằng chuột và thực hiện mượt mà Tịnh tiến, Quay, Phóng to/Thu nhỏ.

- **Thành viên 1:**
  - [ ] Cài đặt thuật toán **Cohen-Sutherland** trong `algo_clip.h/.cpp` (kế thừa `Lab04`) cho khung `Clipping Window`.
  - [ ] Kết nối đường ống vẽ (Render Pipeline): Mọi đoạn tường/đối tượng trước khi gọi `drawLineBresenham` đều đi qua bộ lọc `clipCohenSutherland` nếu chế độ xén hình đang bật.
- **Thành viên 2:**
  - [ ] Cài đặt chế độ `Select wall` / `Select object`: tính khoảng cách từ điểm click chuột đến đoạn thẳng (tường) hoặc tâm đối tượng (Hit-testing) để highlight đối tượng đang chọn (viền xanh/đỏ).
  - [ ] Cài đặt tương tác **Biến đổi 2D** trên đối tượng đang chọn:
    - Kéo thả chuột (hoặc phím mũi tên) → **Tịnh tiến**.
    - Phím `Q`/`E` hoặc `[`/`]` → **Quay** quanh tâm đối tượng (mỗi bước 15° hoặc 45°).
    - Phím `+`/`-` → **Phóng to / Thu nhỏ (Tỷ lệ)** quanh tâm đối tượng.
    - Phím `F` → **Đối xứng (Lật)** cánh cửa hoặc nội thất (điểm cộng).
- **Thành viên 3:**
  - [ ] Tích hợp công cụ **Tô màu phòng (Flood Fill)**: click chuột vào bên trong bất kỳ phòng khép kín nào để tô màu (lưu lại danh sách `RoomSeed(x, y, color)` để khi vẽ lại/redraw màu phòng vẫn được giữ nguyên!).
  - [ ] Xử lý trường hợp biên hở (nếu click ra ngoài vùng kín thì cảnh báo hoặc chỉ tô giới hạn trong vùng canvas, không tràn vào UI).

---

### Ngày 5: Xén Hình Vùng Hiển Thị, Dimension & Undo/Redo
**Mục tiêu cuối ngày:** Hoàn thiện tính năng xén hình tương tác, hiển thị kích thước phòng/tường và Undo/Redo.

- **Thành viên 1:**
  - [ ] Cho phép người dùng bật/tắt khung **Clipping Window** (nút `Clip` trên Topbar) và kéo chuột vẽ/thay đổi kích thước khung xén ngay trên mặt bằng.
  - [ ] Hiển thị trực quan: phần tường trong khung xén vẽ đậm bình thường, phần ngoài khung xén bị ẩn (hoặc vẽ nét đứt mờ để giảng viên dễ chấm thuật toán Cohen-Sutherland!).
- **Thành viên 2:**
  - [ ] Cài đặt **Undo / Redo** bằng 2 `std::vector` / `std::stack` lưu snapshot trạng thái `AppState` (sau mỗi thao tác vẽ, biến đổi, tô màu, xóa).
  - [ ] Cài đặt nút `Reset` (xóa toàn bộ về trạng thái trắng) và phím `Delete`/`Backspace` để xóa đối tượng đang chọn.
- **Thành viên 3:**
  - [ ] Cài đặt tính năng `Dimension`: tính độ dài từng đoạn tường theo tỉ lệ quy đổi (ví dụ `20px = 1.0m`) và hiển thị số đo (`4.5m`, `3.2m`...) ngay cạnh tường khi bật nút `Dimension`.
  - [ ] Tạo sẵn 1 mặt bằng mẫu (`loadSampleApartment()`, mô phỏng đúng căn hộ `Future_Apartment` trong ảnh đề bài) để khi mở app hoặc bấm phím `M` có ngay dữ liệu đẹp để demo các thuật toán.

---

### Ngày 6: Tích Hợp Toàn Bộ, Lưu/Mở File & Polish UI
**Mục tiêu cuối ngày:** Hợp nhất code từ 3 nhánh vào `main`, hoàn thiện toàn bộ tính năng và giao diện.

- **Cả nhóm (Sáng):**
  - [ ] Merge 3 nhánh vào `dev` → giải quyết xung đột (conflict) và chạy kiểm thử tích hợp toàn luồng.
- **Thành viên 1:**
  - [ ] Tối ưu tốc độ vẽ lại `redrawAll()`: thứ tự lớp chuẩn **Lưới nền → Tô màu phòng (Flood Fill) → Tường (Bresenham + Cohen-Sutherland) → Cửa/Cửa sổ/Nội thất (Midpoint) → Nhãn phòng & Dimension → UI Toolbar**.
  - [ ] Sửa lỗi kỹ thuật khi tô màu gặp cửa/cửa sổ (đảm bảo cửa đi/cửa sổ vẫn đóng kín biên để Flood Fill không bị tràn màu sang phòng kế bên).
- **Thành viên 2:**
  - [ ] Kiểm tra các trường hợp biên của biến đổi 2D (tỷ lệ quá nhỏ/âm, xoay tường có cửa gắn kèm, dịch chuyển ra ngoài biên Canvas).
  - [ ] Hoàn thiện phím tắt nhanh & thanh trạng thái hướng dẫn thao tác (Status Bar) ở góc màn hình.
- **Thành viên 3:**
  - [ ] Cài đặt `Save` / `Load` mặt bằng ra file text (`floorplan_save.txt`) để lưu danh sách tường, cửa, nội thất, hạt giống tô màu.
  - [ ] Tinh chỉnh màu sắc, font chữ, kích thước nút bấm cho gọn gàng, thẩm mỹ giống ảnh mẫu `Future_Apartment`.

---

### Ngày 7: Kiểm Thử (QA), Viết Báo Cáo & Chuẩn Bị Thuyết Trình
**Mục tiêu cuối ngày:** Chốt bản chạy ổn định (Release), không crash, hoàn thiện báo cáo và kịch bản demo.

- **Cả nhóm:**
  - [ ] Chạy checklist kiểm thử cuối cùng:
    - [ ] Vẽ tường mọi góc độ (ngang, dọc, chéo 45°, chéo bất kỳ) bằng Bresenham không bị đứt nét.
    - [ ] Vẽ hình tròn / cung cửa bằng Midpoint tròn đều, đúng tâm.
    - [ ] Chọn đối tượng → Tịnh tiến, Quay, Phóng to/Thu nhỏ hoạt động chính xác.
    - [ ] Tô màu phòng bằng Flood Fill khử đệ quy mượt, không crash/stack overflow.
    - [ ] Bật Clipping Window → Cohen-Sutherland xén đúng các tường cắt ngang biên và loại bỏ tường ngoài biên.
    - [ ] Undo, Redo, Reset, Save/Load hoạt động ổn định.
  - [ ] Chụp ảnh màn hình (Screenshot) từng thuật toán đang chạy để chèn vào báo cáo.
- **Thành viên 1:** Viết phần báo cáo giải thích thuật toán **Bresenham, Midpoint, Cohen-Sutherland** & kiến trúc hệ thống.
- **Thành viên 2:** Viết phần báo cáo **Biến đổi 2D (ma trận đồng nhất 3×3)**, cơ chế tương tác chuột & Undo/Redo.
- **Thành viên 3:** Viết phần báo cáo **Flood Fill / Boundary Fill**, thiết kế UI/UX, ghép báo cáo hoàn chỉnh & làm Slide thuyết trình + phân chia phần demo cho 3 người.

---

## 6. Lưu Ý Kỹ Thuật Quan Trọng Khi Code (Tránh Lỗi Thường Gặp)

1. **Vấn đề Flood Fill khi có nhiều lớp (Layer):**
   - Nên vẽ **tường + cửa + cửa sổ** lên `PixelBuffer` trước (để tạo khung khép kín), sau đó mới chạy **Flood Fill** tại các `RoomSeed`, cuối cùng vẽ lại nét tường đậm/nhãn chữ/Dimension đè lên trên để viền luôn sắc nét.
2. **Thứ tự xén hình (Cohen-Sutherland):**
   - Thực hiện biến đổi 2D trên tọa độ gốc trước, sau đó mới đưa qua `clipCohenSutherland` rồi mới rasterize bằng `Bresenham`.
3. **Tránh tràn Stack với Flood Fill:**
   - Tuyệt đối dùng **Queue (BFS)** hoặc **Stack (DFS)** như đã làm ở `Lab05_Coloring_BoundaryFill_5_10.cpp`, không dùng đệ quy vì phòng lớn (~300×300 px = 90.000 điểm) sẽ gây Stack Overflow.
4. **Quy ước Git ngắn gọn cho nhóm 3 người:**
   - Cuối mỗi ngày bắt buộc push code lên nhánh cá nhân và tạo Pull Request (hoặc báo nhóm) để tránh đến Ngày 6 mới ghép code bị xung đột lớn.
