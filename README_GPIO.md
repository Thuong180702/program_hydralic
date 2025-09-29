# README: GPIO sử dụng trong dự án (STM32F4)

Mục tiêu: liệt kê **những chân GPIO đang được dùng** trong firmware hiện tại, kèm chức năng chính. Không bao gồm các ngoại vi không cấu hình trong `MX_GPIO_Init()`.

## 1) OUTPUT (điều khiển)
- **PG4** → Valve1 (điện từ 1)
- **PG5** → Valve2 (điện từ 2)
- **PG6** → Valve3 (điện từ 3)
- **PG11** → Bơm (Pump) Enable
- **PD6** → Output dự phòng (đã cấu hình xuất, chưa dùng trong logic)
- **PG7** → Output dự phòng (đã cấu hình xuất, chưa dùng trong logic)
- **PG10** → Output dự phòng (đã cấu hình xuất, chưa dùng trong logic)
- **PA4** → CS SPI1 cho **MCP4922** (DAC)
- **PB9** → CS SPI2 cho **MCP3202** (ADC)

> Ghi chú: Các chân output mặc định kéo mức 0 khi khởi động theo `MX_GPIO_Init()`.

## 2) INPUT (nút, cảm biến chế độ)
- **PA6** → Nút RESET hệ (đọc trong `StartTask_Pump`)
- **PC3** → Nút RESET motor (active low)
- **PC2** → Chọn đối tượng xy lanh: bánh xe / pallet (`modeLift`)
- **PF10** → Chọn **Auto / Manual**
- **PF7** → Nút **LIFT** (nâng)
- **PF9** → Nút **LOWER** (hạ)
- **PF6** → Nút **FORWARD** (tiến)
- **PF8** → Nút **REVERSE** (lùi)

> Các input đã cấu hình nhưng **chưa dùng trong logic** hiện tại: **PF11, PF12, PF13, PF14, PF15, PG0, PG1**.

## 3) ANALOG / KHÁC
- **PA3** → Analog (chưa gán chức năng trong code chính)
- SPI1: dùng với MCP4922 (PA4 là CS)
- SPI2: dùng với MCP3202 (PB9 là CS)
- CAN1, CAN2: được khởi tạo trong code, nhưng mapping chân CAN là do file MSP (không liệt kê trong README này).

---
### Gợi ý nhãn nhanh trên PCB
- **G4** = PG4 = Valve1
- **G5** = PG5 = Valve2
- **G6** = PG6 = Valve3
- **G11** = PG11 = Pump

> README này phản ánh cấu hình ở `MX_GPIO_Init()` và cách truy cập trong các hàm `hydraulicSetState()`, `manualMode()`, `HandleManualMode()`, `StartTask_*`. Nếu thay đổi chân trong CubeMX, cần cập nhật lại tài liệu.
