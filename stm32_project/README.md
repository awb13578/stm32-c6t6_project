# STM32 USB HID Mouse (1 Nút Nhấn Thông Minh)

Biến kit **STM32F103 (Blue Pill)** + **Joystick PS2** thành chuột máy tính không cần driver, điều khiển cả chuột trái và chuột phải chỉ bằng 1 nút nhấn duy nhất trên Joystick.

---

## 1. Sơ đồ nối dây (Chỉ dùng 5 dây)

| Chân trên Joystick | Chân trên STM32 Blue Pill | Ghi chú bắt buộc |
| :--- | :--- | :--- |
| **`VCC`** (hoặc `+5V`) | **`3.3V`** | **Cấp nguồn 3.3V** (không cấp 5V để tránh hỏng chân ADC `PA0/PA1`) |
| **`GND`** | **`GND`** | Mass chung |
| **`VRX`** (Trục X) | **`PA1`** | Đọc ADC1 kênh 0 |
| **`VRY`** (Trục Y) | **`PA3`** | Đọc ADC1 kênh 1 |
| **`SW`** (Nút nhấn) | **`PA2`** | `GPIO_Input` (Pull-up) – Dùng chung cho cả chuột trái và chuột phải |

*(Kết nối dữ liệu: Cắm cáp Micro-USB truyền dữ liệu từ cổng trên thân Blue Pill trực tiếp vào máy tính).*

---

## 2. Cách sử dụng

* **Di chuyển con trỏ:** Gạt cần Joystick theo 4 hướng (đã lọc vùng chết để chuột đứng yên khi thả tay).
* **Click chuột trái (Left Click):** Ấn nút `SW` trên Joystick rồi **nhả ra nhanh** (dưới `350 ms`).
* **Kéo thả / Bôi đen (Drag & Drop):** Ấn giữ nút `SW` đồng thời **gạt cần Joystick di chuyển** (hệ thống tự hiểu bạn đang giữ chuột trái để kéo thả).
* **Click chuột phải (Right Click):** Ấn **giữ yên** nút `SW` tại chỗ quá **`350 ms`** rồi **nhả tay ra** $\rightarrow$ tự động thực hiện 1 lần click chuột phải.
