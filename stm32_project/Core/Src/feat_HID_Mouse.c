#include "main.h"
#include "feat_HID_Mouse.h"

#define JOYSTICK_CENTER       2048
#define JOYSTICK_DEADZONE     150
#define MOUSE_MAX_SPEED       10
#define RIGHT_CLICK_HOLD_MS   350

extern uint16_t ADC_Val[2];

uint8_t mouse_report[4] = {0};

static uint32_t btn_press_tick = 0;
static uint8_t btn_was_pressed = 0;
static uint8_t is_dragging = 0;
static uint8_t right_click_pulse = 0;

static long map(long x, long in_min, long in_max, long out_min, long out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void Get_Mouse_Action(void)
{
  // 1. Đọc tọa độ X, Y kèm bộ lọc vùng chết (Deadzone)
  int16_t dx = (int16_t)ADC_Val[0] - JOYSTICK_CENTER;
  int16_t dy = (int16_t)ADC_Val[1] - JOYSTICK_CENTER;

  int8_t move_x = (dx > -JOYSTICK_DEADZONE && dx < JOYSTICK_DEADZONE) ? 0
                  : (int8_t)map(ADC_Val[0], 0, 4095, -MOUSE_MAX_SPEED, MOUSE_MAX_SPEED);
  int8_t move_y = (dy > -JOYSTICK_DEADZONE && dy < JOYSTICK_DEADZONE) ? 0
                  : (int8_t)map(ADC_Val[1], 0, 4095, -MOUSE_MAX_SPEED, MOUSE_MAX_SPEED);

  mouse_report[1] = (uint8_t)move_x;
  mouse_report[2] = (uint8_t)move_y;
  mouse_report[3] = 0;

  // 2. Xử lý nút nhấn PA2: Ấn nhả nhanh = Trái | Giữ di chuyển = Kéo thả | Giữ yên nhả = 1 Click Phải
  uint8_t btn_now = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET) ? 1 : 0;

  if (right_click_pulse > 0)
  {
    // Kết thúc xung 1 lần click chuột phải -> nhả toàn bộ nút
    mouse_report[0] = 0x00;
    right_click_pulse = 0;
  }
  else if (btn_now)
  {
    if (!btn_was_pressed)
    {
      // Bắt đầu nhấn xuống
      btn_was_pressed = 1;
      btn_press_tick = HAL_GetTick();
      is_dragging = 0;
      mouse_report[0] = 0x01; // Giữ chuột trái (phục vụ kéo thả / click nhanh)
    }
    else
    {
      // Nếu vừa giữ nút vừa gạt cần -> Đánh dấu đang kéo thả (Drag)
      if (move_x != 0 || move_y != 0)
      {
        is_dragging = 1;
      }

      // Nếu giữ yên tại chỗ quá 350ms -> Tạm nhả chuột trái để chờ nhả tay sẽ click phải
      if (!is_dragging && (HAL_GetTick() - btn_press_tick >= RIGHT_CLICK_HOLD_MS))
      {
        mouse_report[0] = 0x00;
      }
    }
  }
  else
  {
    if (btn_was_pressed)
    {
      // Khoảnh khắc vừa nhả tay ra:
      uint32_t hold_time = HAL_GetTick() - btn_press_tick;
      if (!is_dragging && hold_time >= RIGHT_CLICK_HOLD_MS)
      {
        // Giữ đủ lâu rồi nhả -> Gửi 1 xung Click Chuột Phải (0x02)
        mouse_report[0] = 0x02;
        right_click_pulse = 1;
      }
      else
      {
        // Nhấn nhả nhanh hoặc vừa kéo thả xong -> Nhả chuột trái
        mouse_report[0] = 0x00;
      }
      btn_was_pressed = 0;
      is_dragging = 0;
    }
    else
    {
      mouse_report[0] = 0x00;
    }
  }
}
