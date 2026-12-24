#ifndef ST7735_MINI_H
#define ST7735_MINI_H

#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TFT_WIDTH   160U
#define TFT_HEIGHT  128U

#define COLOR_BLACK   0x0000U
#define COLOR_WHITE   0xFFFFU
#define COLOR_CYAN    0x07FFU
#define COLOR_GREEN   0x07E0U
#define COLOR_YELLOW  0xFFE0U

void ST7735_Init(SPI_HandleTypeDef *hspi);
void ST7735_SetOrientation(uint8_t rotate180, uint8_t mirror);
void ST7735_FillScreen(uint16_t color);
void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7735_BeginWindow(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
void ST7735_WriteLine(const uint8_t *data, uint16_t size);
void ST7735_EndWindow(void);

#ifdef __cplusplus
}
#endif

#endif
