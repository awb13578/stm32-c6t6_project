/* file nay gui tung byte pixel: luon toi uu, ke ca khi build Debug (-O0) */
#pragma GCC optimize ("O2")

#include "st7735_mini.h"
#include "main.h"

#define ST7735_SPI_TIMEOUT  100U

#define ST7735_SWRESET      0x01U
#define ST7735_SLPOUT       0x11U
#define ST7735_NORON        0x13U
#define ST7735_INVOFF       0x20U
#define ST7735_DISPON       0x29U
#define ST7735_CASET        0x2AU
#define ST7735_RASET        0x2BU
#define ST7735_RAMWR        0x2CU
#define ST7735_MADCTL       0x36U
#define ST7735_COLMOD       0x3AU
#define ST7735_FRMCTR1      0xB1U
#define ST7735_FRMCTR2      0xB2U
#define ST7735_FRMCTR3      0xB3U
#define ST7735_INVCTR       0xB4U
#define ST7735_PWCTR1       0xC0U
#define ST7735_PWCTR2       0xC1U
#define ST7735_PWCTR3       0xC2U
#define ST7735_PWCTR4       0xC3U
#define ST7735_PWCTR5       0xC4U
#define ST7735_VMCTR1       0xC5U
#define ST7735_GMCTRP1      0xE0U
#define ST7735_GMCTRN1      0xE1U

static SPI_HandleTypeDef *st7735Spi;

/* Man chay che do 12 bit: 2 diem anh = 3 byte. Diem le cuoi dong duoc giu lai
 * de ghep voi diem dau cua dong sau trong cung cua so */
static uint8_t packBuf[(TFT_WIDTH * 3U) / 2U + 3U];
static uint16_t heldPixel;
static uint8_t hasHeld;

static void ST7735_WriteByte(uint8_t value)
{
    if ((st7735Spi == NULL) ||
        (HAL_SPI_Transmit(st7735Spi, &value, 1U,
                          ST7735_SPI_TIMEOUT) != HAL_OK))
    {
        Error_Handler();
    }
}

static void ST7735_WriteData(const uint8_t *data, uint16_t size)
{
    if ((st7735Spi == NULL) ||
        (HAL_SPI_Transmit(st7735Spi, (uint8_t *)data, size,
                          ST7735_SPI_TIMEOUT) != HAL_OK))
    {
        Error_Handler();
    }
}

/* Gui khoi pixel bang cach ghi thang thanh ghi: bo phan kiem tra va dem timeout
 * cua HAL o moi byte. Van cho gui xong roi moi tra ve */
static void ST7735_SendPixels(const uint8_t *data, uint16_t size)
{
    SPI_TypeDef *spi = st7735Spi->Instance;
    const uint8_t *end = data + size;

    if ((spi->CR1 & SPI_CR1_SPE) == 0U) { __HAL_SPI_ENABLE(st7735Spi); }
    while (data < end)
    {
        while ((spi->SR & SPI_SR_TXE) == 0U) { }
        spi->DR = *data++;
    }
    while ((spi->SR & SPI_SR_TXE) == 0U) { }
    while ((spi->SR & SPI_SR_BSY) != 0U) { }        /* byte cuoi ra het day */
    __HAL_SPI_CLEAR_OVRFLAG(st7735Spi);             /* khong doc MISO nen phai xoa */
}

static void ST7735_WriteCommand(uint8_t command)
{
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_RESET);
    ST7735_WriteByte(command);
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET);
}

static void ST7735_WriteDataBlock(const uint8_t *data, uint16_t size)
{
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_SET);
    ST7735_WriteData(data, size);
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET);
}

static void ST7735_SetAddressWindow(uint16_t x, uint16_t y,
                                    uint16_t width, uint16_t height)
{
    uint8_t address[4];
    uint16_t xEnd = (uint16_t)(x + width - 1U);
    uint16_t yEnd = (uint16_t)(y + height - 1U);

    address[0] = (uint8_t)(x >> 8);
    address[1] = (uint8_t)x;
    address[2] = (uint8_t)(xEnd >> 8);
    address[3] = (uint8_t)xEnd;
    ST7735_WriteCommand(ST7735_CASET);
    ST7735_WriteDataBlock(address, sizeof(address));

    address[0] = (uint8_t)(y >> 8);
    address[1] = (uint8_t)y;
    address[2] = (uint8_t)(yEnd >> 8);
    address[3] = (uint8_t)yEnd;
    ST7735_WriteCommand(ST7735_RASET);
    ST7735_WriteDataBlock(address, sizeof(address));
}

static void ST7735_BeginPixelWrite(void)
{
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_RESET);
    ST7735_WriteByte(ST7735_RAMWR);
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_SET);
}

static void ST7735_EndPixelWrite(void)
{
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET);
}

static void ST7735_WriteRegister(uint8_t command, const uint8_t *data,
                                 uint16_t size)
{
    ST7735_WriteCommand(command);
    if (size != 0U)
    {
        ST7735_WriteDataBlock(data, size);
    }
}

void ST7735_Init(SPI_HandleTypeDef *hspi)
{
    static const uint8_t frameRate1[] = {0x01U, 0x2CU, 0x2DU};
    static const uint8_t frameRate2[] = {0x01U, 0x2CU, 0x2DU};
    static const uint8_t frameRate3[] = {
        0x01U, 0x2CU, 0x2DU, 0x01U, 0x2CU, 0x2DU
    };
    static const uint8_t power1[] = {0xA2U, 0x02U, 0x84U};
    static const uint8_t power2[] = {0xC5U};
    static const uint8_t power3[] = {0x0AU, 0x00U};
    static const uint8_t power4[] = {0x8AU, 0x2AU};
    static const uint8_t power5[] = {0x8AU, 0xEEU};
    static const uint8_t vcom[] = {0x0EU};
    static const uint8_t pixelFormat[] = {0x03U};       /* 12 bit/diem */
    static const uint8_t memoryAccess[] = {0xA0U};
    static const uint8_t inversion[] = {0x07U};
    static const uint8_t positiveGamma[] = {
        0x02U, 0x1CU, 0x07U, 0x12U, 0x37U, 0x32U, 0x29U, 0x2DU,
        0x29U, 0x25U, 0x2BU, 0x39U, 0x00U, 0x01U, 0x03U, 0x10U
    };
    static const uint8_t negativeGamma[] = {
        0x03U, 0x1DU, 0x07U, 0x06U, 0x2EU, 0x2CU, 0x29U, 0x2DU,
        0x2EU, 0x2EU, 0x37U, 0x3FU, 0x00U, 0x00U, 0x02U, 0x10U
    };

    if (hspi == NULL)
    {
        Error_Handler();
        return;
    }
    st7735Spi = hspi;

    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(TFT_RES_GPIO_Port, TFT_RES_Pin, GPIO_PIN_SET);
    HAL_Delay(5U);
    HAL_GPIO_WritePin(TFT_RES_GPIO_Port, TFT_RES_Pin, GPIO_PIN_RESET);
    HAL_Delay(20U);
    HAL_GPIO_WritePin(TFT_RES_GPIO_Port, TFT_RES_Pin, GPIO_PIN_SET);
    HAL_Delay(120U);

    ST7735_WriteCommand(ST7735_SWRESET);
    HAL_Delay(150U);
    ST7735_WriteCommand(ST7735_SLPOUT);
    HAL_Delay(120U);

    ST7735_WriteRegister(ST7735_FRMCTR1, frameRate1, sizeof(frameRate1));
    ST7735_WriteRegister(ST7735_FRMCTR2, frameRate2, sizeof(frameRate2));
    ST7735_WriteRegister(ST7735_FRMCTR3, frameRate3, sizeof(frameRate3));
    ST7735_WriteRegister(ST7735_INVCTR, inversion, sizeof(inversion));
    ST7735_WriteRegister(ST7735_PWCTR1, power1, sizeof(power1));
    ST7735_WriteRegister(ST7735_PWCTR2, power2, sizeof(power2));
    ST7735_WriteRegister(ST7735_PWCTR3, power3, sizeof(power3));
    ST7735_WriteRegister(ST7735_PWCTR4, power4, sizeof(power4));
    ST7735_WriteRegister(ST7735_PWCTR5, power5, sizeof(power5));
    ST7735_WriteRegister(ST7735_VMCTR1, vcom, sizeof(vcom));
    ST7735_WriteCommand(ST7735_INVOFF);
    ST7735_WriteRegister(ST7735_MADCTL, memoryAccess,
                         sizeof(memoryAccess));
    ST7735_WriteRegister(ST7735_COLMOD, pixelFormat, sizeof(pixelFormat));
    ST7735_WriteRegister(ST7735_GMCTRP1, positiveGamma,
                         sizeof(positiveGamma));
    ST7735_WriteRegister(ST7735_GMCTRN1, negativeGamma,
                         sizeof(negativeGamma));
    ST7735_WriteCommand(ST7735_NORON);
    HAL_Delay(10U);
    ST7735_WriteCommand(ST7735_DISPON);
    HAL_Delay(120U);
}

/* Goi sau ST7735_Init. Man ngang: goc la 0xA0 (MY | MV) */
void ST7735_SetOrientation(uint8_t rotate180, uint8_t mirror)
{
    uint8_t memoryAccess = 0xA0U;

    if (rotate180 != 0U) { memoryAccess ^= 0xC0U; }     /* dao ca MY va MX */
    if (mirror != 0U) { memoryAccess ^= 0x80U; }        /* dao MY: trai <-> phai */

    ST7735_WriteRegister(ST7735_MADCTL, &memoryAccess, 1U);
}

void ST7735_FillScreen(uint16_t color)
{
    uint8_t row[2U * TFT_WIDTH];
    uint16_t x;
    uint16_t y;
    uint8_t highByte = (uint8_t)(color >> 8);
    uint8_t lowByte = (uint8_t)color;

    if (st7735Spi == NULL)
    {
        Error_Handler();
        return;
    }

    for (x = 0U; x < TFT_WIDTH; ++x)
    {
        row[2U * x] = highByte;
        row[(2U * x) + 1U] = lowByte;
    }

    ST7735_BeginWindow(0U, 0U, TFT_WIDTH, TFT_HEIGHT);
    for (y = 0U; y < TFT_HEIGHT; ++y)
    {
        ST7735_WriteLine(row, sizeof(row));
    }
    ST7735_EndWindow();
}

void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    uint8_t pixel[2];

    if ((x >= TFT_WIDTH) || (y >= TFT_HEIGHT))
    {
        return;
    }
    if (st7735Spi == NULL)
    {
        Error_Handler();
        return;
    }

    pixel[0] = (uint8_t)(color >> 8);
    pixel[1] = (uint8_t)color;
    ST7735_BeginWindow(x, y, 1U, 1U);
    ST7735_WriteLine(pixel, sizeof(pixel));
    ST7735_EndWindow();
}

void ST7735_BeginWindow(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    ST7735_SetAddressWindow(x, y, width, height);
    ST7735_BeginPixelWrite();
    hasHeld = 0U;
}

/* RGB565 (byte cao truoc) -> RGB444 */
static uint16_t ST7735_To444(const uint8_t *p)
{
    uint16_t c = (uint16_t)(((uint16_t)p[0] << 8) | p[1]);

    return (uint16_t)(((c >> 4) & 0x0F00U) | ((c >> 3) & 0x00F0U) | ((c >> 1) & 0x000FU));
}

static uint8_t *ST7735_Pack(uint8_t *out, uint16_t a, uint16_t b)
{
    *out++ = (uint8_t)(a >> 4);
    *out++ = (uint8_t)((a << 4) | (b >> 8));
    *out++ = (uint8_t)b;
    return out;
}

/* data: toi da 1 dong RGB565, size tinh theo byte */
void ST7735_WriteLine(const uint8_t *data, uint16_t size)
{
    const uint8_t *end = data + size;
    uint8_t *out = packBuf;

    if ((hasHeld != 0U) && (data < end))
    {
        out = ST7735_Pack(out, heldPixel, ST7735_To444(data));
        data += 2;
        hasHeld = 0U;
    }
    for (; (end - data) >= 4; data += 4)
    {
        out = ST7735_Pack(out, ST7735_To444(data), ST7735_To444(data + 2));
    }
    if (data < end)
    {
        heldPixel = ST7735_To444(data);
        hasHeld = 1U;
    }
    if (out != packBuf)
    {
        ST7735_SendPixels(packBuf, (uint16_t)(out - packBuf));
    }
}

void ST7735_EndWindow(void)
{
    if (hasHeld != 0U)                      /* con 1 diem le: 12 bit + 4 bit dem */
    {
        uint8_t tail[2];

        tail[0] = (uint8_t)(heldPixel >> 4);
        tail[1] = (uint8_t)(heldPixel << 4);
        ST7735_SendPixels(tail, sizeof(tail));
        hasHeld = 0U;
    }
    ST7735_EndPixelWrite();
}
