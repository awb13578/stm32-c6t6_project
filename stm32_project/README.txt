# Bể cá ảo mini (Virtual Aquarium) trên STM32F103C6T6

Bể cá hoạt hình trên màn TFT 1.8" 160x128, viết bằng C thuần với STM32 HAL. Gõ nhẹ vào cảm biến rung để thả mồi.

## Tính năng

- Cá bơi ngẫu nhiên, thân uốn lượn như sóng, đuổi theo mồi và nhai khi ăn (miệng đổi `>` / `<`).
- Mồi rơi ngẫu nhiên dạng `°` hoặc `.`.
- Cá ăn nhiều thì lớn dần: mỗi nấc cần 5 hạt.
- Không ăn thêm trong 5 giây thì cá thu nhỏ về cỡ ban đầu.
- Ăn đủ 25 hạt liên tục thì cá tràn bể: phình ra, bị ép và rung 5 giây, rồi thu nhỏ.
- Sứa trôi chậm, chân đung đưa. Cua bò ở đáy. Có rong, san hô và bong bóng.
- Sau 30 giây không gõ, hệ thống tự thả 2 hạt mồi.

## Phần cứng

| Linh kiện | Ghi chú |
|---|---|
| STM32F103C6T6 (Blue Pill) | 32 KB Flash, 10 KB RAM, thạch anh HSE |
| TFT 1.8" SPI V1.1 (ST7735) | 128x160, dùng ở chế độ ngang |
| Cảm biến rung SW-420 | Ngõ ra DO |
| Mạch nạp ST-Link | SWD |

## Nối dây

| Chân TFT / cảm biến | STM32 |
|---|---|
| SCK | PA5 (SPI1_SCK) |
| SDA | PA7 (SPI1_MOSI) |
| RESET | PA2 |
| A0 (DC) | PA3 |
| CS | PA4 |
| VCC, LED | 3.3V |
| GND | GND |
| SW-420 DO | PA1 (EXTI1) |

SW-420 cũng cần nối VCC (3.3V) và GND.

## Cấu hình CubeMX

- SYS: Serial Wire. RCC: HSE Crystal/Ceramic Resonator.
- HCLK 72 MHz, APB1 36 MHz, APB2 72 MHz.
- SPI1: Transmit Only Master, 8 bit, NSS phần mềm, prescaler 8 (9 Mbit/s).
- PA1: EXTI, Rising edge, Pull-down, bật NVIC EXTI line1.

## Cấu trúc mã nguồn

| File | Vai trò |
|---|---|
| `Core/Src/main.c` | Khởi tạo, vòng lặp chính, ngắt cảm biến và chống dội |
| `Core/Src/st7735_mini.c` | Driver ST7735 qua SPI |
| `Core/Src/aquarium.c` | Sprite, chuyển động, logic ăn/lớn và vẽ màn hình |

API của bể cá: `Aquarium_Init()`, `Aquarium_Update()`, `Aquarium_Render()`, `Aquarium_DropFood()`.

## Cách hoạt động

- **Không chặn:** `Aquarium_Update()` chạy mỗi 50 ms theo `HAL_GetTick()`. `HAL_Delay()` chỉ dùng khi khởi tạo màn hình.
- **Ngắt:** `Aquarium_DropFood()` chỉ tăng bộ đếm, việc tạo mồi làm ở vòng lặp chính.
- **Không framebuffer:** một khung đầy đủ tốn 40 KB, vượt quá RAM. Chương trình chỉ vẽ lại vùng thay đổi, ghép từng dòng (tối đa 320 byte) rồi gửi ra màn nên không nhấp nháy.
- **Sprite:** ảnh 1 bit/pixel lưu trong Flash, được phóng to, lật và uốn sóng khi vẽ.

## Build và nạp

1. Mở project `stm32_project` bằng STM32CubeIDE.
2. Nên chọn tối ưu `-O2` để animation mượt khi cá to.
3. Build, rồi nạp qua ST-Link.

## Tùy chỉnh (đầu file `aquarium.c`)

| Macro | Ý nghĩa | Giá trị gốc |
|---|---|---|
| `FOOD_PER_LEVEL` | Số hạt để lên một nấc | 5 |
| `CHEW_MS` | Thời gian nhai sau mỗi hạt | 900 ms |
| `DIGEST_MS` | Không ăn bao lâu thì thu nhỏ | 5000 ms |
| `SQUEEZE_MS` | Thời gian bị ép | 5000 ms |
| `ANIM_TICKS` | Thời gian phình ra / thu nhỏ khi tràn bể (1 tick = 50 ms) | 20 (1 s) |

## Xử lý sự cố

| Hiện tượng | Kiểm tra |
|---|---|
| Màn trắng | Dây RES, DC, CS, SCK, SDA; thạch anh HSE |
| Hình lộn ngược | Đổi `memoryAccess` trong `st7735_mini.c` từ `0xA0` thành `0x60` |
| Sai màu đỏ/xanh dương | Đổi bit BGR: `0xA0` thành `0xA8` |
| Gõ không thả mồi | Cấu hình PA1, biến trở trên SW-420 |
