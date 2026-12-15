#include "main.h"
#include "feat_HID_Mouse.h"

#define JOYSTICK_CENTER       2048
#define JOYSTICK_DEADZONE     150
#define MOUSE_MAX_SPEED       10
#define RIGHT_CLICK_HOLD_MS   350
#define QUADRATIC_SCALE_Q15   32768
#define SUBPIXEL_SCALE        1000

extern uint16_t ADC_Val[2];

uint8_t mouse_report[4] = {0};

static uint32_t btn_press_tick = 0;
static uint8_t btn_was_pressed = 0;
static uint8_t is_dragging = 0;
static uint8_t right_click_pulse = 0;
static int32_t mouse_x_accumulator_milli_px = 0;
static int32_t mouse_y_accumulator_milli_px = 0;

static int8_t get_axis_movement(uint16_t adc_value, int32_t *accumulator_milli_px)
{
  int32_t delta = (int32_t)adc_value - JOYSTICK_CENTER;
  if (delta > -JOYSTICK_DEADZONE && delta < JOYSTICK_DEADZONE)
  {
    *accumulator_milli_px = 0;
    return 0;
  }

  int32_t max_delta = (delta < 0 ? JOYSTICK_CENTER : 4095 - JOYSTICK_CENTER)
                      - JOYSTICK_DEADZONE;
  int32_t magnitude = (delta < 0 ? -delta : delta) - JOYSTICK_DEADZONE;
  int32_t normalized_q15 = magnitude * QUADRATIC_SCALE_Q15 / max_delta;
  int32_t curve_q15 = normalized_q15 * normalized_q15 / QUADRATIC_SCALE_Q15;
  int32_t movement_milli_px = curve_q15 * MOUSE_MAX_SPEED * SUBPIXEL_SCALE
                              / QUADRATIC_SCALE_Q15;

  if (delta < 0)
  {
    movement_milli_px = -movement_milli_px;
  }

  *accumulator_milli_px += movement_milli_px;
  int32_t movement_px = *accumulator_milli_px / SUBPIXEL_SCALE;
  *accumulator_milli_px -= movement_px * SUBPIXEL_SCALE;

  return (int8_t)movement_px;
}

void Get_Mouse_Action(void)
{
  // 1. Đọc tọa độ X, Y kèm bộ lọc vùng chết (Deadzone)
  int8_t move_x = get_axis_movement(ADC_Val[0], &mouse_x_accumulator_milli_px);
  int8_t move_y = get_axis_movement(ADC_Val[1], &mouse_y_accumulator_milli_px);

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
