# Báo Cáo Giữa Kì: Ứng Dụng Thiết Kế Mặt Bằng Nhà Ở 2D (`FloorPlan 2D`)

> **Môn học:** Đồ họa máy tính (C++11 / OpenGL - FreeGLUT)  
> **Quy mô nhóm:** 3 thành viên  
> **Phiên bản:** Release `v1.0`  

---

## 1. Tổng Quan Đề Tài & Phân Công Nhóm

### 1.1 Mục tiêu sản phẩm
Xây dựng ứng dụng thiết kế mặt bằng căn hộ/nhà ở 2D trực quan (tham khảo giao diện `Future_Apartment`), cài đặt trực tiếp các thuật toán đồ họa máy tính cốt lõi trên bộ đệm điểm ảnh (`PixelBuffer`) kết hợp OpenGL/FreeGLUT:
- **Vẽ kiến trúc:** Vẽ phòng (`Room`), tường (`Wall`), cửa đi (`Door` màu cam + cung mở 1/4 đường tròn), cửa sổ (`Window` màu xanh dương), nội thất (`Closet`, bàn tròn, bàn bầu dục/bồn rửa) và hiển thị kích thước (`Dimension`, tỉ lệ `20px = 1.0m`).
- **Tô màu khu vực:** Tô màu nền từng phòng với bảng 6 màu pastel bằng thuật toán **Flood Fill (BFS Queue)** / **Boundary Fill (DFS Stack)** khử đệ quy.
- **Chỉnh sửa & Biến đổi 2D:** Chọn đối tượng (`Select wall`), Tịnh tiến (kéo chuột/mũi tên), Quay quanh tâm (`Q`/`E`), Phóng to/Thu nhỏ (`+`/`-`), Lật đối xứng (`F`), Xóa (`Delete`), `Undo/Redo`, `Save/Load`, `Reset`.
- **Xén hình vùng hiển thị:** Khung `Clipping Window` tương tác (kéo 4 góc đỏ hoặc vẽ khung mới bằng phím `K`) áp dụng thuật toán **Cohen-Sutherland**.

### 1.2 Phân công 3 thành viên

| Thành viên | Vai trò | Module phụ trách |
| :--- | :--- | :--- |
| **Thành viên 1 (TV1)** | Tech Lead & Core Rendering | `types.h`, `canvas.h/.cpp`, `algo_draw.h/.cpp` (Bresenham, Midpoint Circle/Arc/Ellipse), `algo_clip.h/.cpp` (Cohen-Sutherland), Render Pipeline |
| **Thành viên 2 (TV2)** | Interaction & 2D Transforms | `main.cpp` (GLUT callbacks, `screenToCanvas`, `snapToGrid`, Hit-testing, Snap Door/Window lên tường), `algo_transform.h/.cpp` (Ma trận $3\times 3$), `HistoryManager` (Undo/Redo) |
| **Thành viên 3 (TV3)** | Coloring, UI/UX & Features | `algo_fill.h/.cpp` (Flood Fill BFS / Boundary Fill DFS), `ui.h/.cpp` (Topbar, Bottom Toolbar, Palette 6 màu, Status Bar), `Dimension`, `loadSampleApartment()`, `Save/Load` (`io_manager.cpp`), Báo cáo & Slide |

---

## 2. Kiến Trúc Hệ Thống & Đường Ống Vẽ (Render Pipeline)

### 2.1 Hệ tọa độ thống nhất
- Cửa sổ mặc định: `1200 × 800` px.
- Gốc tọa độ `(0, 0)` đặt tại góc **dưới-trái (`bottom-left`)**, đồng bộ 100% giữa:
  - Mảng bộ đệm `PixelBuffer` của `glDrawPixels(W, H, GL_RGB, GL_UNSIGNED_BYTE, buffer)`.
  - Tọa độ chuột GLUT qua hàm `screenToCanvas(mx, my) = (mx, windowHeight - 1 - my)`.
  - Hệ chiếu trực giao `gluOrtho2D(0, W, 0, H)`.
- Phân vùng giao diện tách biệt hoàn toàn với vùng vẽ:
  - **Topbar:** `y ∈ [748, 800]` (cao `52px`) — Tiêu đề, `Undo`, `Redo`, `Grid`, `Clip`, `Save`, `Load`, `Reset` và HUD tọa độ.
  - **Canvas vẽ:** `y ∈ [64, 748]` (cao `684px`) — mọi pixel raster đều đi qua `setPixelClipped()` để không bao giờ vẽ đè lên UI.
  - **Status Bar:** `y ∈ [64, 86]` (cao `22px`) — thông báo thao tác và gợi ý phím tắt theo công cụ.
  - **Bottom Toolbar:** `y ∈ [0, 64]` (cao `64px`) — 8 nút công cụ + Palette 6 màu pastel.

### 2.2 Thứ tự 8 lớp trong `display()`
1. Xóa `PixelBuffer` về nền sạch (`CANVAS_BG`).
2. Vẽ khung biên cấu trúc khép kín (tường + cửa sổ + ngưỡng cửa độ dày `6px` để bịt kín khe hở).
3. Chạy **Flood Fill (BFS)** tại từng `RoomSeed` đã lưu. Nếu `Clipping Window` đang bật, cắt mặt nạ vùng tô ngoài khung xén (`maskOutsideRect`).
4. Vẽ lưới tọa độ (`Grid`) chỉ trên các pixel nền chưa tô để màu phòng luôn phẳng và sắc nét.
5. Vẽ lại nét tường, cửa sổ, cửa đi (+ cung 1/4 Midpoint) và nội thất qua bộ lọc **Cohen-Sutherland** (nếu `Clip` bật).
6. Vẽ preview nét đứt khi đang kéo chuột và dấu thập xanh `snapToGrid`, sau đó xuất `PixelBuffer` bằng `glDrawPixels`.
7. Vẽ nhãn phòng (`Living Room`, `Bedroom 1`...), nhãn kích thước `Dimension` (`14.0m`, `12.0m`...) và khung `Clipping Window` + 4 tay cầm góc đỏ.
8. Vẽ Topbar, Status Bar, Bottom Toolbar và Palette màu.

---

## 3. Giải Thích Chi Tiết Các Thuật Toán Đồ Họa

### 3.1 Thuật toán Bresenham vẽ đoạn thẳng & tường dày (TV1 — `algo_draw.cpp`)
- **Nguyên lý:** Sử dụng sai số nguyên `err = dx - dy` với bước nhảy hướng `sx = (x1 < x2) ? 1 : -1`, `sy = (y1 < y2) ? 1 : -1` nên xử lý thống nhất cả **8 góc phần tư** mà không cần phép nhân/chia số thực.
- **Mở rộng tường dày (`drawThickLineBresenham`):** Tại mỗi pixel `(x, y)` sinh bởi Bresenham, tô một ô vuông `thickness × thickness` quanh tâm để tạo nét tường đen đậm đồng đều ở mọi góc nghiêng.
- **Mở rộng nét đứt (`drawDashedLineBresenham`):** Đếm bước `step % (dashLen + gapLen) < dashLen` để vẽ preview khi kéo chuột và vẽ phần tường bị xén ngoài `Clipping Window`.

### 3.2 Thuật toán Midpoint vẽ Đường tròn, Cung cửa & Ellipse (TV1 — `algo_draw.cpp`)
- **Đường tròn (`drawCircleMidpoint`):** Khởi tạo $(x, y) = (0, R)$, tham số quyết định $p_0 = 1 - R$. Tại mỗi bước tăng $x$:
  - Nếu $p < 0$: $p \leftarrow p + 2x + 1$.
  - Ngược lại: giảm $y$ và $p \leftarrow p + 2(x - y) + 1$.
  - Áp dụng đối xứng **8 phần tư** để vẽ bàn tròn và cột tròn.
- **Cung 1/4 đường tròn (`drawArcMidpoint`):** Dùng chung vòng lặp Midpoint nhưng lọc từng điểm đối xứng theo góc cực $\theta = \text{atan2}(dy, dx)$ nằm trong `[startAngle, endAngle]` để biểu diễn chính xác chiều mở cánh cửa ở mọi góc tường.
- **Ellipse (`drawEllipseMidpoint`, điểm cộng):** Chia cung phần tư thứ nhất thành 2 vùng theo độ dốc tiếp tuyến $|m| < 1$ (Vùng 1, quyết định $p_1$) và $|m| \ge 1$ (Vùng 2, quyết định $p_2$), đối xứng 4 phần tư để vẽ bàn ăn bầu dục và bồn rửa.

### 3.3 Thuật toán Xén hình Cohen-Sutherland (TV1 — `algo_clip.cpp`)
- Gán mã vùng 4-bit `OutCode` (`TOP=8, BOTTOM=4, RIGHT=2, LEFT=1`) cho hai đầu mút $P_1, P_2$:
  - `(code1 | code2) == 0`: **Chấp nhận ngay** (đoạn nằm hoàn toàn trong khung).
  - `(code1 & code2) != 0`: **Loại bỏ ngay** (đoạn nằm hoàn toàn ngoài cùng một phía).
  - Trường hợp còn lại: tính giao điểm với cạnh biên tương ứng (ví dụ biên trên $y = y_{\max} \Rightarrow x = x_1 + (x_2 - x_1)\frac{y_{\max} - y_1}{y_2 - y_1}$) và lặp lại cho đến khi hội tụ.
- Trong ứng dụng, mọi đoạn thẳng của tường, cửa sổ, cánh cửa và tủ xoay đều đi qua `drawSegmentClipped()`. Phần ngoài khung có thể bật/tắt hiển thị nét đứt mờ bằng phím `H`.

### 3.4 Biến đổi 2D bằng Ma trận đồng nhất 3×3 (TV2 — `algo_transform.cpp`)
Sử dụng biểu diễn tọa độ đồng nhất $p = [x, y, 1]^T$ và nhân ma trận $p' = M \cdot p$:
- **Tịnh tiến:** $T(t_x, t_y)$ dịch chuyển đối tượng theo vector $(t_x, t_y)$.
- **Quay quanh tâm $C(c_x, c_y)$ góc $\theta$:**
  $$M = T(c_x, c_y) \cdot R(\theta) \cdot T(-c_x, -c_y)$$
- **Tỷ lệ quanh tâm $C(c_x, c_y)$ với hệ số $(s_x, s_y)$:**
  $$M = T(c_x, c_y) \cdot S(s_x, s_y) \cdot T(-c_x, -c_y)$$
- **Đối xứng qua đường thẳng bất kỳ đi qua $A, B$ (góc nghiêng $\alpha$):**
  $$M = T(A) \cdot R(\alpha) \cdot \text{Ref}_X \cdot R(-\alpha) \cdot T(-A)$$
- **Tính năng đồng bộ:** Khi tịnh tiến/quay/tỷ lệ/lật một bức `Wall`, hệ thống áp dụng cùng ma trận `M` cho tất cả `Door` và `WindowOpening` gắn kèm (`wallId == wall.id`), kèm kiểm tra biên Canvas để tránh đối tượng trôi khỏi màn hình.

### 3.5 Thuật toán Tô màu Flood Fill & Boundary Fill khử đệ quy (TV3 — `algo_fill.cpp`)
- **Vì sao khử đệ quy:** Một phòng kích thước `300 × 300 px` chứa khoảng `90.000` điểm ảnh; cài đặt đệ quy sẽ gây **Stack Overflow** ngay lập tức.
- **Flood Fill (`floodFillQueue`):** Dùng hàng đợi BFS `std::queue<std::pair<int,int>>`, loang 4 hướng thay toàn bộ pixel cùng màu `targetColor` bằng `fillColor`.
- **Boundary Fill (`boundaryFillStack`):** Dùng ngăn xếp DFS `std::stack<std::pair<int,int>>`, loang 4 hướng cho đến khi gặp `boundaryColor` hoặc `fillColor`.
- **Xử lý biên hở & chống tràn UI:** Thuật toán luôn giới hạn trong `canvas.getCanvasRegion()`. Nếu quá trình loang chạm tới cạnh vùng Canvas (`hitCanvasEdge == true`), ứng dụng cảnh báo *"Warning: Open boundary!"* và không lưu hạt giống tô màu.

---

## 4. Bảng Phím Tắt & Hướng Dẫn Sử Dụng

| Nhóm | Phím / Thao tác | Chức năng |
| :--- | :--- | :--- |
| **Công cụ vẽ** | `1` – `7` | Chuyển nhanh `Room`, `Draw wall`, `Door`, `Window`, `Closet`, `Fill`, `Select wall` |
| **Nội thất** | `Tab` / Chuột phải (khi ở `Closet`) | Đổi loại: `Closet` → `Round Table` (Midpoint Circle) → `Oval Table` (Midpoint Ellipse) |
| **Biến đổi 2D** | Kéo chuột / `↑ ↓ ← →` | Tịnh tiến đối tượng đang chọn |
| | `Q` / `[` và `E` / `]` | Quay đối tượng đang chọn `+15°` / `-15°` quanh tâm |
| | `+` / `=` và `-` / `_` | Phóng to / Thu nhỏ đối tượng quanh tâm |
| | `F` | Lật đối xứng chiều mở cửa / đối tượng |
| | `Delete` / `Backspace` | Xóa đối tượng đang chọn |
| **Hiển thị & Xén** | `G` / `S` / `D` | Bật/Tắt Lưới (`Grid`), Bắt điểm lưới (`Snap`), Kích thước (`Dimension`) |
| | `C` / `K` / `H` | Bật/Tắt `Clipping Window` / Kéo vẽ khung xén mới / Ẩn-hiện nét đứt ngoài khung |
| **Tệp & Lịch sử** | `Z` (`Ctrl+Z`) / `Y` (`Ctrl+Y`) | `Undo` / `Redo` (lưu tối đa 60 trạng thái) |
| | `P` (`Ctrl+S`) / `L` (`Ctrl+O`) | `Save` / `Load` file `floorplan_save.txt` |
| | `M` / `ESC` | Nạp lại mặt bằng mẫu `Future_Apartment` / Hủy thao tác hoặc thoát |

---

## 5. Kết Quả Kiểm Thử Tự Động (QA Checklist)

Tất cả các module thuật toán cốt lõi đã được kiểm thử độc lập bằng 3 bộ test tự động trên bản Release (`-std=c++11 -O2 -Wall -Wextra`, **0 lỗi, 0 cảnh báo**):

1. `tests/test_transform.cpp` — **9/9 PASS**: Tịnh tiến, Quay 90°/180° quanh tâm, Tỷ lệ quanh tâm, Đối xứng qua `y = x` và `y = 200`, Quay tường quanh trung điểm, Nhân ma trận tổ hợp.
2. `tests/test_clip_io.cpp` — **5/5 PASS**: Cohen-Sutherland (nằm trong, loại bỏ ngoài, cắt ngang biên), `HistoryManager` Undo/Redo, `Save/Load` file text bảo toàn nhãn nhiều từ.
3. `tests/test_qa_all.cpp` — **6/6 PASS**: Bresenham đủ 8 góc phần tư, đối xứng 4 cực Midpoint Circle & Midpoint Ellipse, **Flood Fill BFS trên phòng lớn `300×300` (> 80.000 pixel, không tràn stack, không rò biên)**, phát hiện biên hở (`hitCanvasEdge`), Boundary Fill DFS Stack.

---

## 6. Kịch Bản Demo & Thuyết Trình (Nhóm 3 Người — ~7 Phút)

### Phần 1 — Thành viên 1 (~2.5 phút): Kiến trúc, Bresenham, Midpoint & Cohen-Sutherland
1. Mở `FloorPlan2D.exe` — giới thiệu mặt bằng mẫu `Future_Apartment` (5 phòng, hệ tọa độ gốc dưới-trái, `PixelBuffer`).
2. Bấm `Draw wall` (`2`) vẽ nhanh tường ngang, dọc và tường chéo 45° → giải thích **Bresenham 8 góc phần tư** và tường dày.
3. Chỉ vào cung mở cửa & bàn tròn/bàn bầu dục → giải thích **Midpoint Circle, Arc & Ellipse**.
4. Bấm nút `Clip` (`C`), kéo 4 tay cầm góc đỏ thay đổi kích thước khung xén và bấm `K` vẽ khung xén mới, bấm `H` bật/tắt nét đứt mờ → chứng minh **Cohen-Sutherland** hoạt động theo thời gian thực.

*(Chỗ chèn ảnh chụp màn hình: Screenshot 1 — Mặt bằng `Future_Apartment`; Screenshot 2 — Chế độ `Clip` Cohen-Sutherland)*

### Phần 2 — Thành viên 2 (~2 phút): Tương tác, Biến đổi 2D (3×3) & Undo/Redo
1. Bấm `Door` (`3`) và `Window` (`4`) click gần một bức tường → cho thấy tính năng **tự động bắt dính (snap)** và tự căn góc theo tường.
2. Chuyển sang `Select wall` (`7`), click chọn tủ/bàn hoặc tường có cửa:
   - Kéo chuột / bấm mũi tên (**Tịnh tiến**).
   - Bấm `Q`/`E` (**Quay quanh tâm** — tường quay kéo theo cửa/cửa sổ gắn kèm).
   - Bấm `+`/`-` (**Tỷ lệ quanh tâm**).
   - Chọn cửa đi và bấm `F` (**Đối xứng 2D** lật chiều mở cánh cửa).
3. Bấm `Delete` xóa thử đối tượng, sau đó bấm `Undo` (`Z`) và `Redo` (`Y`) để chứng minh ngăn xếp lịch sử hoạt động mượt mà.

*(Chỗ chèn ảnh chụp màn hình: Screenshot 3 — Chọn đối tượng & Biến đổi 2D)*

### Phần 3 — Thành viên 3 (~2.5 phút): Flood Fill khử đệ quy, Dimension & Save/Load
1. Bấm `Room` (`1`) kéo vẽ thêm một phòng mới (`Room 6`) → chọn màu trên **Palette 6 màu pastel** → chuyển sang `Fill` (`6`) click vào trong phòng để tô màu bằng **Flood Fill BFS**; thử click ra ngoài vùng hở để minh họa cơ chế cảnh báo biên hở chống tràn UI.
2. Bấm `Dimension` (`D`) hiển thị số đo mét (`20px = 1.0m`) dọc theo tất cả các bức tường.
3. Bấm `Save` (`P`), sau đó bấm `Reset` xóa trắng màn hình, rồi bấm `Load` (`L`) khôi phục nguyên vẹn toàn bộ mặt bằng từ `floorplan_save.txt`.

*(Chỗ chèn ảnh chụp màn hình: Screenshot 4 — Tô màu Flood Fill + Dimension + Save/Load)*
