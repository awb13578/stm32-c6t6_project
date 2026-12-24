/* file nay ve tung pixel: luon toi uu, ke ca khi build Debug (-O0) */
#pragma GCC optimize ("O2")

#include "aquarium.h"
#include "main.h"
#include "st7735_mini.h"
#include <stddef.h>
#include <string.h>

#define TICK_MS        50U
#define MAX_FOOD       20U          /* day be thi moi moi thay hat cu nhat */
#define MAX_BUBBLES    6U
#define BUBBLE_CHANCE  40U          /* moi nhip co 1/40 sinh 1 bong */
#define BUBBLE_RISE    256          /* toc do noi: 256 = 1 px/nhip = 20 px/s */
#define MINI_FISH      2U
#define EATERS         (MINI_FISH + 1U)   /* 2 ca nho + ca chinh */
#define MINI_DOT_MS    5000U        /* ca nho: toi da 1 hat '.' moi 5 s */
#define CRAVE_MS       10000U       /* khoang 10 s thi them bong bong */
#define MAX_TEXTS      3U
#define TEXT_TICKS     20U          /* chu hien trong 1 s */
#define TEXT_CHANCE    20U          /* % co chu khi an */
#define MAX_BURSTS     3U           /* phao hoa khi bong bong no */
#define BURST_TICKS    6U           /* no trong 0,3 s */
/* ca chinh: dau "<o" trang, than theo COLOR_FISH, duoi va vay vang */
#define COLOR_FISH_HEAD COLOR_WHITE
#define COLOR_FISH_TAIL COLOR_YELLOW
#define FISH_HEAD_END   17           /* cot anh: het phan dau */
#define FISH_TAIL_START 42           /* cot anh: bat dau chu "<" o duoi */
#define FISH_FIN_ROWS   4            /* so dong vay o tren va duoi */
#define COLOR_MINI_A   0xFC66U      /* cam */
#define COLOR_MINI_B   0x8714U      /* xanh bac ha */
#define FOOD_PER_LEVEL 5U           /* an 5 hat thi lon them 1 nac */
#define SUCK_STEP      3            /* hat bi hut: px moi nhip 50 ms */
#define BITE_DIST      2            /* cach mieng chung nay px la nuot */
#define CHEW_MS        900U         /* thoi gian nhai sau moi hat */
#define SQUEEZE_MS     5000U        /* thoi gian bi ep */
#define DIGEST_MS      8000U        /* khong an them trong 8 s thi ve co cu */
/* khoi hologram 30 mm chi che x = VIEW_L..VIEW_R-1 (man rong 35 mm).
 * Dat khoi lech thi chinh 2 so nay */
#define VIEW_L         11           /* vung boi va cung la vung hien thi */
#define VIEW_R         149
#define VIEW_W         (VIEW_R - VIEW_L)
#define SAND_TOP       100          /* dong cao nhat co the co cat */
#define SQUEEZE_W      (VIEW_W - 4)
#define SQUEEZE_H      70
#define SWELL_TICKS    5U           /* phinh luc tran be: 0,25 s */
#define SHRINK_TICKS   20U          /* thu nho: 1 s */
#define ANIM_TICKS     ((squeezed != FISH_SWELL) ? SHRINK_TICKS : \
                        ((fromAngle != 0U) ? POP_TICKS : SWELL_TICKS))
#define TILT_MAX       15U          /* goc cui dau tinh theo nac 3 do: 15 = 45 do */
#define POP_TICKS      10U          /* dang cui ma lon len: phong + xoay ngang 0,5 s */
#define BITE_HOLD_MS   200U         /* cui an xong giu nguyen dang 0,2 s */
#define TURN_DELAY_MS  150U         /* ngang nguoi roi 0,15 s moi duoc quay dau */
/* doan duong bo duoi day (cua, sen) */
#define WALK_L         VIEW_L
#define WALK_R         VIEW_R
#define ROCK_X         109
#define ROCK_Y         82
#define CRAB_MIN       WALK_L
#define CRAB_MAX       ((int16_t)(WALK_R - 38))   /* cuoi dai: tren doc phai */
#define CRAB_OFF_ROCK  (ROCK_X - 34)                        /* qua day la da xuong het da */
enum { ROUTE_SAND, ROUTE_TOP, ROUTE_MID };   /* cat / vien quanh dinh da / giua da */
#define MID_DROP       16                         /* loi giua thap hon vien da */
#define SCARE_DX       30                         /* cua cach sen chung nay px (ngang) */
#define SCARE_DY       20                         /* va chung nay px (doc) la "den gan" */
#define SCARE_PERCENT  50U                        /* ti le sen rut vao vo */
#define SCARE_TICKS    40U                        /* tron it nhat 2 s */
#define CRAB_TICKS     3U                         /* cua: 1 px moi 150 ms */
#define SNAIL_TICKS    12U                        /* sen: 1 px moi 600 ms */
#define CLIMB_PERCENT  85U                        /* toc do leo da so voi di thuong */
#define FALL_LAND      8U                         /* nhip roi */
#define FALL_UP        (FALL_LAND + 60U)          /* nam ngua 3 s */
#define FALL_END       (FALL_UP + 4U)             /* bat day */
#define CRAB_FALL_CX   (ROCK_X + 5)                       /* xuong suon trai toi day thi truot chan */
#define ROT_W          24
#define ROT_H          18
#define ROT_PIVOT      12                         /* giua day sen trong khung xoay */
#define SQUEEZE_Y_MAX  34           /* bi ep van nam tren mat cat */

enum { FISH_NORMAL, FISH_SWELL, FISH_SQUEEZE, FISH_SHRINK };
#define FP             256          /* toa do 8.8: 256 = 1 pixel */

/* Chon bang mau: 1 = bien xanh, 2 = hoang hon, 3 = dem sau,
 * 4 = lang kinh (khoi thuy tinh dat tren man hinh) */
#ifndef THEME
#define THEME          4
#endif

#if THEME == 1   /* bien xanh */
#define WATER_TOP      0x106CA0UL   /* RGB888 */
#define WATER_BOT      0x041C40UL   /* RGB888 */
#define COLOR_SAND_LIGHT 0xFEF4U
#define COLOR_SAND     0xDD8DU
#define COLOR_SAND_DOT 0xAC09U
#define COLOR_ROCK     0x8474U
#define COLOR_ROCK_LINE 0x52CEU
#define COLOR_FERN     0x368FU
#define COLOR_GRASS    0xA6E9U
#define COLOR_SHELL    0xEC2AU
#define COLOR_SNAIL    0xFF17U
#define COLOR_FISH     0xFD25U
#define COLOR_CRAB     0xFB0BU
#define COLOR_JELLY    0xE55FU
#define COLOR_BUBBLE   0xCF7FU
#elif THEME == 2   /* hoang hon */
#define WATER_TOP      0x603880UL   /* RGB888 */
#define WATER_BOT      0x181038UL   /* RGB888 */
#define COLOR_SAND_LIGHT 0xFE54U
#define COLOR_SAND     0xE4AFU
#define COLOR_SAND_DOT 0xAB2CU
#define COLOR_ROCK     0x7B53U
#define COLOR_ROCK_LINE 0x4A0DU
#define COLOR_FERN     0x4655U
#define COLOR_GRASS    0xA712U
#define COLOR_SHELL    0xFE4BU
#define COLOR_SNAIL    0xFF59U
#define COLOR_FISH     0xFCC9U
#define COLOR_CRAB     0xFACFU
#define COLOR_JELLY    0xFD9CU
#define COLOR_BUBBLE   0xEEDFU
#elif THEME == 3   /* dem sau */
#define WATER_TOP      0x001020UL   /* RGB888 */
#define WATER_BOT      0x00040CUL   /* RGB888 */
#define COLOR_SAND_LIGHT 0x9470U
#define COLOR_SAND     0x6B0BU
#define COLOR_SAND_DOT 0x4A08U
#define COLOR_ROCK     0x4ACEU
#define COLOR_ROCK_LINE 0x29C9U
#define COLOR_FERN     0x2591U
#define COLOR_GRASS    0x660EU
#define COLOR_SHELL    0xBBB4U
#define COLOR_SNAIL    0xDE99U
#define COLOR_FISH     0x575FU
#define COLOR_CRAB     0xFBCDU
#define COLOR_JELLY    0xBC5FU
#define COLOR_BUBBLE   0x965DU
#elif THEME == 4   /* lang kinh: nen den tuyen, mau ruc */
#define WATER_TOP      0x000000UL
#define WATER_BOT      0x000000UL
#define COLOR_SAND_LIGHT 0xFE48U
#define COLOR_SAND     0xB3C4U
#define COLOR_SAND_DOT 0xFF0EU
#define COLOR_ROCK     0x6C15U
#define COLOR_ROCK_LINE 0xC6DFU
#define COLOR_FERN     0x07EEU
#define COLOR_GRASS    0xBFE0U
#define COLOR_SHELL    0xFC04U
#define COLOR_SNAIL    0xFF99U
#define COLOR_FISH     0x07FFU
#define COLOR_CRAB     0xFA08U
#define COLOR_JELLY    0xFB1FU
#define COLOR_BUBBLE   0xFFFFU
#else
#error "THEME phai la 1, 2, 3 hoac 4"
#endif

typedef struct { uint8_t w, h; const uint8_t *bits; } Sprite;

/* Mot vat the tren man hinh; sprite == NULL nghia la dang an */
typedef struct
{
    const Sprite *sprite;
    int16_t x, y;
    uint16_t color;
    uint8_t w, h;                   /* kich thuoc ve (co the phong to) */
    uint8_t flip;
    uint8_t wave;                   /* pha uon luon cua than, 0 = khong uon */
    int8_t sway;                    /* do nghieng phan ngon (cay, co) */
    uint8_t angle;                  /* ca chinh: nac cui dau, 0 = nam ngang */
    uint8_t vflip;                  /* cua: nam ngua */
} Object;

enum
{
    /* thu tu ve: vat sau de len vat truoc */
    OBJ_ROCK, OBJ_ROCK_LINE, OBJ_GRASS_M, OBJ_GRASS_R, OBJ_FERN,
    OBJ_SNAIL_BODY, OBJ_SNAIL, OBJ_CRAB, OBJ_JELLY,
    OBJ_MINI,                       /* 2 ca nho, boi phia sau ca chinh */
    OBJ_FISH = OBJ_MINI + MINI_FISH,
    OBJ_FOOD,
    OBJ_BUBBLE = OBJ_FOOD + MAX_FOOD,
    OBJ_TEXT = OBJ_BUBBLE + MAX_BUBBLES,
    OBJ_COUNT = OBJ_TEXT + MAX_TEXTS
};

static const uint8_t fishSpriteBits[] = {
    0x00U, 0x00U, 0x01U, 0xC0U, 0x00U, 0x00U, 0x00U, 0x00U, 0x07U, 0x70U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x1CU, 0x1CU, 0x00U, 0x00U, 0x00U, 0x00U,
    0x30U, 0x07U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x80U, 0x00U, 0x00U, 0x00U, 0x01U, 0x01U, 0xC0U, 0x21U, 0x08U,
    0x00U, 0x03U, 0x03U, 0x80U, 0x73U, 0x9CU, 0x10U, 0x07U, 0x07U, 0x00U,
    0x39U, 0xCEU, 0x38U, 0x06U, 0x1CU, 0x1CU, 0x18U, 0xC6U, 0x1CU, 0x0CU,
    0x38U, 0x3EU, 0x0CU, 0x63U, 0x0EU, 0x1CU, 0x70U, 0x63U, 0x0CU, 0x63U,
    0x07U, 0x38U, 0x20U, 0x63U, 0x0CU, 0x63U, 0x03U, 0x90U, 0x70U, 0x63U,
    0x0CU, 0x63U, 0x07U, 0x38U, 0x38U, 0x3EU, 0x0CU, 0x63U, 0x0EU, 0x1CU,
    0x1CU, 0x1CU, 0x18U, 0xC6U, 0x1CU, 0x0CU, 0x07U, 0x00U, 0x39U, 0xCEU,
    0x38U, 0x06U, 0x03U, 0x80U, 0x73U, 0x9CU, 0x10U, 0x07U, 0x01U, 0xC0U,
    0x21U, 0x08U, 0x00U, 0x03U, 0x00U, 0x80U, 0x00U, 0x00U, 0x00U, 0x01U,
    0x00U, 0x00U, 0x0CU, 0x03U, 0x00U, 0x00U, 0x00U, 0x00U, 0x07U, 0x0EU,
    0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0xF8U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x60U, 0x00U, 0x00U,
};
static const Sprite fishSprite = {48U, 24U, fishSpriteBits};
static const uint8_t fishChewSpriteBits[] = {
    0x00U, 0x00U, 0x01U, 0xC0U, 0x00U, 0x00U, 0x00U, 0x00U, 0x07U, 0x70U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x1CU, 0x1CU, 0x00U, 0x00U, 0x00U, 0x00U,
    0x30U, 0x07U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0x20U, 0x00U, 0x21U, 0x08U,
    0x00U, 0x03U, 0x70U, 0x00U, 0x73U, 0x9CU, 0x10U, 0x07U, 0x38U, 0x00U,
    0x39U, 0xCEU, 0x38U, 0x06U, 0x1CU, 0x1CU, 0x18U, 0xC6U, 0x1CU, 0x0CU,
    0x07U, 0x3EU, 0x0CU, 0x63U, 0x0EU, 0x1CU, 0x03U, 0xE3U, 0x0CU, 0x63U,
    0x07U, 0x38U, 0x01U, 0xE3U, 0x0CU, 0x63U, 0x03U, 0x90U, 0x03U, 0xE3U,
    0x0CU, 0x63U, 0x07U, 0x38U, 0x07U, 0x3EU, 0x0CU, 0x63U, 0x0EU, 0x1CU,
    0x1CU, 0x1CU, 0x18U, 0xC6U, 0x1CU, 0x0CU, 0x38U, 0x00U, 0x39U, 0xCEU,
    0x38U, 0x06U, 0x70U, 0x00U, 0x73U, 0x9CU, 0x10U, 0x07U, 0x20U, 0x00U,
    0x21U, 0x08U, 0x00U, 0x03U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U,
    0x00U, 0x00U, 0x0CU, 0x03U, 0x00U, 0x00U, 0x00U, 0x00U, 0x07U, 0x0EU,
    0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0xF8U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x60U, 0x00U, 0x00U,
};
static const Sprite fishChewSprite = {48U, 24U, fishChewSpriteBits};
static const uint8_t jellySpriteBits[] = {
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x1FU, 0x80U, 0x00U, 0x00U, 0xFFU,
    0xF0U, 0x00U, 0x01U, 0xE0U, 0x78U, 0x00U, 0x03U, 0x80U, 0x1CU, 0x00U,
    0x06U, 0x00U, 0x06U, 0x00U, 0x0CU, 0x00U, 0x03U, 0x00U, 0x1CU, 0x00U,
    0x03U, 0x80U, 0x18U, 0x00U, 0x01U, 0x80U, 0x18U, 0x40U, 0x21U, 0x80U,
    0x30U, 0xA0U, 0x50U, 0xC0U, 0x31U, 0x16U, 0x88U, 0xC0U, 0x30U, 0x09U,
    0x00U, 0xE0U, 0x30U, 0x09U, 0x00U, 0x60U, 0x30U, 0x09U, 0x00U, 0x60U,
    0x18U, 0x06U, 0x00U, 0xC0U, 0x18U, 0x00U, 0x00U, 0xC0U, 0x18U, 0x00U,
    0x07U, 0xC0U, 0x1EU, 0xC3U, 0x0CU, 0x00U, 0x02U, 0xC3U, 0x0CU, 0x00U,
    0x01U, 0x86U, 0x18U, 0x00U, 0x01U, 0x86U, 0x18U, 0x00U, 0x03U, 0x0CU,
    0x30U, 0x00U, 0x03U, 0x0CU, 0x30U, 0x00U, 0x03U, 0x0CU, 0x30U, 0x00U,
    0x01U, 0x86U, 0x18U, 0x00U, 0x01U, 0x86U, 0x18U, 0x00U, 0x00U, 0xC3U,
    0x0CU, 0x00U, 0x01U, 0xC7U, 0x1CU, 0x00U, 0x01U, 0x86U, 0x18U, 0x00U,
    0x03U, 0x8EU, 0x38U, 0x00U, 0x03U, 0x0CU, 0x30U, 0x00U, 0x07U, 0x1CU,
    0x70U, 0x00U, 0x02U, 0x08U, 0x20U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
};
static const Sprite jellySprite = {28U, 35U, jellySpriteBits};
/* Trang tri: lay tu ban ve bo cuc be ca */
static const uint8_t fernSpriteBits[] = {
    0x03U, 0x00U, 0x43U, 0x00U, 0x43U, 0x00U, 0x63U, 0x00U, 0x23U, 0x00U,
    0x33U, 0x00U, 0x12U, 0x18U, 0x1AU, 0x70U, 0x0FU, 0xC0U, 0x07U, 0x80U,
    0x02U, 0x00U, 0x86U, 0x00U, 0x86U, 0x00U, 0xC6U, 0x00U, 0x44U, 0x00U,
    0x24U, 0x30U, 0x24U, 0x70U, 0x17U, 0xC0U, 0x1EU, 0x00U, 0x0CU, 0x00U,
    0x0CU, 0x00U, 0x0CU, 0x00U, 0x0CU, 0x00U, 0x8CU, 0x00U, 0xCCU, 0x00U,
    0x6CU, 0x40U, 0x3FU, 0xE0U, 0x1FU, 0x00U, 0x0CU, 0x00U, 0x0CU, 0x00U,
    0x4CU, 0x00U, 0x6DU, 0x80U, 0x3FU, 0x80U, 0x1CU, 0x00U, 0x0CU, 0x00U,
    0x04U, 0x00U, 0x04U, 0x00U, 0x04U, 0x00U,
};
static const Sprite fernSprite = {13U, 38U, fernSpriteBits};
static const uint8_t grassMSpriteBits[] = {
    0x30U, 0x80U, 0x00U, 0x30U, 0x80U, 0x00U, 0x30U, 0xC0U, 0x00U, 0x30U,
    0xC2U, 0x00U, 0x30U, 0xC3U, 0x00U, 0x30U, 0xC3U, 0x00U, 0x30U, 0xC3U,
    0x00U, 0x10U, 0xC3U, 0x00U, 0x10U, 0xC1U, 0x00U, 0x10U, 0xC1U, 0x00U,
    0x10U, 0xC2U, 0x00U, 0x10U, 0xC2U, 0x00U, 0x18U, 0xC6U, 0x00U, 0x08U,
    0xC4U, 0x00U, 0x0CU, 0xC4U, 0x00U, 0x04U, 0xCCU, 0x00U, 0x86U, 0xC8U,
    0x80U, 0xC3U, 0x58U, 0x80U, 0x61U, 0x51U, 0x00U, 0x39U, 0xF3U, 0x00U,
    0x0CU, 0xB2U, 0x00U, 0x07U, 0xE4U, 0x00U, 0x00U, 0xF8U, 0x00U, 0x00U,
    0x10U, 0x00U,
};
static const Sprite grassMSprite = {17U, 24U, grassMSpriteBits};
static const uint8_t grassRSpriteBits[] = {
    0x0CU, 0x00U, 0x0CU, 0x00U, 0x0CU, 0x00U, 0x04U, 0x00U, 0x04U, 0x00U,
    0x04U, 0x00U, 0x04U, 0x00U, 0x04U, 0x00U, 0x06U, 0x00U, 0x06U, 0x20U,
    0x06U, 0x20U, 0x82U, 0x20U, 0x82U, 0x20U, 0x82U, 0x20U, 0xC2U, 0x20U,
    0xC3U, 0x20U, 0x43U, 0x20U, 0x41U, 0x20U, 0x61U, 0x21U, 0x21U, 0x21U,
    0x11U, 0xA1U, 0x18U, 0xA2U, 0x0CU, 0xA6U, 0x04U, 0xA4U, 0x06U, 0xE8U,
    0x03U, 0x78U, 0x01U, 0xF0U, 0x00U, 0xE0U, 0x00U, 0x60U, 0x00U, 0x60U,
};
static const Sprite grassRSprite = {16U, 30U, grassRSpriteBits};
static const uint8_t rockSpriteBits[] = {
    0x00U, 0x3CU, 0x00U, 0x00U, 0x00U, 0xFEU, 0x00U, 0x00U, 0x01U, 0xFFU,
    0x00U, 0x00U, 0x03U, 0xFFU, 0x80U, 0x00U, 0x03U, 0xFFU, 0x80U, 0x00U,
    0x03U, 0xFFU, 0xC0U, 0x00U, 0x03U, 0xFFU, 0xC0U, 0x00U, 0x07U, 0xFFU,
    0xE0U, 0x00U, 0x07U, 0xFFU, 0xF0U, 0x00U, 0x07U, 0xFFU, 0xF0U, 0x00U,
    0x07U, 0xFFU, 0xF8U, 0x00U, 0x07U, 0xFFU, 0xF8U, 0x00U, 0x07U, 0xFFU,
    0xF8U, 0x00U, 0x07U, 0xFFU, 0xFCU, 0x00U, 0x0FU, 0xFFU, 0xFCU, 0x00U,
    0x0FU, 0xFFU, 0xFEU, 0x00U, 0x0FU, 0xFFU, 0xFFU, 0x00U, 0x0FU, 0xFFU,
    0xFFU, 0x00U, 0x1FU, 0xFFU, 0xFFU, 0x80U, 0x3FU, 0xFFU, 0xFFU, 0x80U,
    0x3FU, 0xFFU, 0xFFU, 0x80U, 0x7FU, 0xFFU, 0xFFU, 0xC0U, 0x7FU, 0xFFU,
    0xFFU, 0xC0U, 0xFFU, 0xFFU, 0xFFU, 0xE0U, 0xFFU, 0xFFU, 0xFFU, 0xE0U,
    0xFFU, 0xFFU, 0xFFU, 0xF0U, 0xFFU, 0xFFU, 0xFFU, 0xF0U, 0xFFU, 0xFFU,
    0xFFU, 0xF8U, 0xFFU, 0xFFU, 0xFFU, 0xF8U, 0xFFU, 0xFFU, 0xFFU, 0xF8U,
    0xFFU, 0xFFU, 0xFFU, 0xF8U, 0xFFU, 0xFFU, 0xFFU, 0xF0U, 0x7FU, 0xFFU,
    0xFFU, 0xC0U, 0x1FU, 0xFFU, 0xFFU, 0x00U, 0x03U, 0xFFU, 0xFEU, 0x00U,
    0x00U, 0xFFU, 0xFCU, 0x00U, 0x00U, 0x0FU, 0xF8U, 0x00U, 0x00U, 0x01U,
    0xF0U, 0x00U,
};
static const Sprite rockSprite = {29U, 38U, rockSpriteBits};
/* van da: cac net ve goc, ve de len khoi da dac */
static const uint8_t rockLineSpriteBits[] = {
    0x00U, 0x3CU, 0x00U, 0x00U, 0x00U, 0xE6U, 0x00U, 0x00U, 0x01U, 0x81U,
    0x00U, 0x00U, 0x03U, 0x01U, 0x80U, 0x00U, 0x02U, 0x01U, 0x80U, 0x00U,
    0x02U, 0x00U, 0xC0U, 0x00U, 0x02U, 0x00U, 0x40U, 0x00U, 0x06U, 0x18U,
    0x60U, 0x00U, 0x06U, 0x1CU, 0x30U, 0x00U, 0x06U, 0x06U, 0x10U, 0x00U,
    0x06U, 0x02U, 0x18U, 0x00U, 0x04U, 0x02U, 0x08U, 0x00U, 0x04U, 0x01U,
    0x08U, 0x00U, 0x04U, 0x01U, 0x84U, 0x00U, 0x0EU, 0x00U, 0x84U, 0x00U,
    0x0FU, 0x00U, 0xC6U, 0x00U, 0x09U, 0x80U, 0x43U, 0x00U, 0x09U, 0x80U,
    0x41U, 0x00U, 0x18U, 0xC0U, 0x21U, 0x80U, 0x30U, 0xE0U, 0x30U, 0x80U,
    0x20U, 0x70U, 0x18U, 0x80U, 0x60U, 0x48U, 0x08U, 0x40U, 0x40U, 0x26U,
    0x0CU, 0x40U, 0xC0U, 0x31U, 0x84U, 0x60U, 0x90U, 0x10U, 0xE6U, 0x20U,
    0x98U, 0x10U, 0x72U, 0x30U, 0x8CU, 0x10U, 0x1BU, 0x10U, 0x86U, 0x18U,
    0x06U, 0x18U, 0x83U, 0x0CU, 0x00U, 0x08U, 0x81U, 0x84U, 0x00U, 0x18U,
    0xC0U, 0x84U, 0x00U, 0x08U, 0x40U, 0x44U, 0x00U, 0x00U, 0x40U, 0x26U,
    0x00U, 0x00U, 0x00U, 0x32U, 0x00U, 0x00U, 0x00U, 0x1AU, 0x00U, 0x00U,
    0x00U, 0x0FU, 0x00U, 0x00U, 0x00U, 0x07U, 0x00U, 0x00U, 0x00U, 0x01U,
    0x00U, 0x00U,
};
static const Sprite rockLineSprite = {29U, 38U, rockLineSpriteBits};
/* oc: vo va than rieng de to 2 mau; than co 3 dang (hai nhip rau, rut vao) */
static const uint8_t shellSpriteBits[] = {
    0x3EU, 0x00U, 0x7FU, 0x00U, 0xE3U, 0x80U, 0xDDU, 0x80U, 0xD5U, 0x80U,
    0xD3U, 0x80U, 0xEFU, 0x80U, 0x7FU, 0x00U,
};
static const Sprite shellSprite = {9U, 8U, shellSpriteBits};
static const uint8_t snailASpriteBits[] = {
    0x00U, 0x24U, 0x00U, 0x24U, 0x00U, 0x24U, 0x00U, 0x18U, 0x00U, 0x18U,
    0x00U, 0x18U, 0x00U, 0x18U, 0x00U, 0x38U, 0x7FU, 0xF8U, 0xFFU, 0xF0U,
};
static const Sprite snailASprite = {14U, 10U, snailASpriteBits};
static const uint8_t snailBSpriteBits[] = {
    0x00U, 0x00U, 0x00U, 0x44U, 0x00U, 0x24U, 0x00U, 0x18U, 0x00U, 0x18U,
    0x00U, 0x18U, 0x00U, 0x18U, 0x00U, 0x38U, 0x7FU, 0xF8U, 0xFFU, 0xF0U,
};
static const Sprite snailBSprite = {14U, 10U, snailBSpriteBits};
static const uint8_t snailHidSpriteBits[] = {
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x3FU, 0xC0U, 0x7FU, 0x80U,
};
static const Sprite snailHidSprite = {14U, 10U, snailHidSpriteBits};

/* Duong mat cat: cac diem gap khuc (x, y) tren man hinh */
static const uint8_t groundX[] =
    {0U, 1U, 2U, 3U, 10U, 11U, 13U, 23U, 24U, 30U, 31U, 51U, 53U, 54U, 55U, 56U,
     57U, 58U, 59U, 60U, 61U, 62U, 63U, 64U, 65U, 66U, 67U, 76U, 77U, 78U, 79U, 80U,
     81U, 82U, 83U, 88U, 89U, 105U, 106U, 107U, 108U, 109U, 110U, 111U, 112U, 113U, 114U, 115U,
     116U, 117U, 118U, 119U, 120U, 121U, 122U, 123U, 124U, 125U, 126U, 127U, 128U, 129U, 130U, 131U,
     132U, 133U, 134U, 135U, 136U, 137U, 138U, 139U, 140U, 141U, 142U, 143U, 144U, 145U, 146U, 147U,
     148U, 149U, 150U, 152U, 153U, 159U};
static const uint8_t groundY[] =
    {106U, 106U, 107U, 107U, 114U, 114U, 116U, 116U, 117U, 117U, 118U, 118U, 116U, 116U, 115U, 115U,
     114U, 114U, 113U, 113U, 112U, 112U, 111U, 111U, 110U, 110U, 109U, 109U, 110U, 110U, 111U, 111U,
     112U, 112U, 113U, 113U, 114U, 114U, 114U, 114U, 114U, 114U, 115U, 115U, 116U, 116U, 116U, 117U,
     117U, 118U, 118U, 118U, 118U, 119U, 119U, 119U, 120U, 120U, 120U, 120U, 120U, 119U, 118U, 117U,
     116U, 115U, 115U, 114U, 114U, 113U, 111U, 109U, 109U, 108U, 108U, 107U, 107U, 106U, 106U, 105U,
     105U, 104U, 104U, 104U, 103U, 103U};
/* cua ve san o 4 goc nghieng (0, 10, 20, 30 do), moi goc 2 nhip chan.
 * Doc nguoc chieu thi lat anh. ax, ay = diem giua hai hang chan trong anh */
static const uint8_t crab0ASpriteBits[] = {
    0x0CU, 0x18U, 0x00U, 0x60U, 0xC0U, 0x0CU, 0x38U, 0x00U, 0x30U, 0xC0U,
    0x0CU, 0x73U, 0x03U, 0x18U, 0xC0U, 0x06U, 0x63U, 0x03U, 0x19U, 0xC0U,
    0xC6U, 0x63U, 0x03U, 0x1DU, 0x8CU, 0x66U, 0xC3U, 0x03U, 0x0DU, 0x9CU,
    0x36U, 0xE0U, 0x00U, 0x0DU, 0xB8U, 0x1EU, 0x70U, 0x00U, 0x39U, 0xF0U,
    0x0EU, 0x78U, 0x78U, 0x7DU, 0xE0U, 0x07U, 0xCDU, 0xEFU, 0xEFU, 0xC0U,
    0x00U, 0x1FU, 0x87U, 0xE0U, 0x00U, 0x00U, 0x19U, 0x86U, 0x70U, 0x00U,
    0x00U, 0x31U, 0x86U, 0x30U, 0x00U, 0x00U, 0x31U, 0x86U, 0x38U, 0x00U,
    0x00U, 0x60U, 0x00U, 0x18U, 0x00U,
};
static const Sprite crab0ASprite = {38U, 15U, crab0ASpriteBits};
static const uint8_t crab0BSpriteBits[] = {
    0x0CU, 0x18U, 0x00U, 0x60U, 0xC0U, 0x0CU, 0x38U, 0x00U, 0x30U, 0xC0U,
    0x0CU, 0x73U, 0x03U, 0x18U, 0xC0U, 0x06U, 0x63U, 0x03U, 0x19U, 0xC0U,
    0xC6U, 0x63U, 0x03U, 0x1DU, 0x8CU, 0x66U, 0xC3U, 0x03U, 0x0DU, 0x9CU,
    0x36U, 0xE0U, 0x00U, 0x0DU, 0xB8U, 0x1EU, 0x70U, 0x00U, 0x39U, 0xF0U,
    0x0EU, 0x78U, 0x78U, 0x7DU, 0xE0U, 0x07U, 0xCDU, 0xEFU, 0xEFU, 0xC0U,
    0x00U, 0x1FU, 0x87U, 0xE0U, 0x00U, 0x00U, 0x19U, 0x87U, 0x60U, 0x00U,
    0x00U, 0x1BU, 0x03U, 0x70U, 0x00U, 0x00U, 0x33U, 0x03U, 0x30U, 0x00U,
    0x00U, 0x30U, 0x00U, 0x30U, 0x00U,
};
static const Sprite crab0BSprite = {38U, 15U, crab0BSpriteBits};
static const uint8_t crab10ASpriteBits[] = {
    0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x06U, 0x1CU, 0x00U, 0x00U, 0x00U,
    0x06U, 0x38U, 0x00U, 0x00U, 0x00U, 0xC6U, 0x62U, 0x00U, 0x20U, 0x00U,
    0x66U, 0x63U, 0x00U, 0x30U, 0x00U, 0x76U, 0xE3U, 0x03U, 0x38U, 0xC0U,
    0x36U, 0xC3U, 0x03U, 0x18U, 0xC0U, 0x1EU, 0xE1U, 0x03U, 0x19U, 0xC0U,
    0x1CU, 0x30U, 0x03U, 0x19U, 0x80U, 0x0FU, 0xF0U, 0x00U, 0x19U, 0x8CU,
    0x00U, 0x1BU, 0xF0U, 0x7BU, 0x38U, 0x00U, 0x3FU, 0xBCU, 0xE3U, 0x70U,
    0x00U, 0x63U, 0x0FU, 0xFBU, 0xC0U, 0x00U, 0xE3U, 0x0FU, 0xCFU, 0x80U,
    0x01U, 0xC7U, 0x1CU, 0xC0U, 0x00U, 0x00U, 0x82U, 0x18U, 0xC0U, 0x00U,
    0x00U, 0x00U, 0x08U, 0x60U, 0x00U, 0x00U, 0x00U, 0x00U, 0x60U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x20U, 0x00U,
};
static const Sprite crab10ASprite = {38U, 19U, crab10ASpriteBits};
static const uint8_t crab10BSpriteBits[] = {
    0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x06U, 0x1CU, 0x00U, 0x00U, 0x00U,
    0x06U, 0x38U, 0x00U, 0x00U, 0x00U, 0xC6U, 0x62U, 0x00U, 0x20U, 0x00U,
    0x66U, 0x63U, 0x00U, 0x30U, 0x00U, 0x76U, 0xE3U, 0x03U, 0x38U, 0xC0U,
    0x36U, 0xC3U, 0x03U, 0x18U, 0xC0U, 0x1EU, 0xE1U, 0x03U, 0x19U, 0xC0U,
    0x1CU, 0x30U, 0x03U, 0x19U, 0x80U, 0x0FU, 0xF0U, 0x00U, 0x19U, 0x8CU,
    0x00U, 0x1BU, 0xF0U, 0x7BU, 0x38U, 0x00U, 0x3FU, 0xBCU, 0xE3U, 0x70U,
    0x00U, 0x77U, 0x0FU, 0xFBU, 0xC0U, 0x00U, 0x66U, 0x0FU, 0xCFU, 0x80U,
    0x00U, 0x6EU, 0x0CU, 0xC0U, 0x00U, 0x00U, 0xC0U, 0x0CU, 0xC0U, 0x00U,
    0x00U, 0x00U, 0x0CU, 0xC0U, 0x00U, 0x00U, 0x00U, 0x00U, 0xC0U, 0x00U,
};
static const Sprite crab10BSprite = {38U, 18U, crab10BSpriteBits};
static const uint8_t crab20ASpriteBits[] = {
    0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x06U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x86U, 0x08U, 0x00U, 0x00U, 0x00U, 0xCEU, 0x3CU, 0x00U, 0x00U, 0x00U,
    0xCCU, 0xF0U, 0x00U, 0x00U, 0x00U, 0x6CU, 0xC2U, 0x00U, 0x00U, 0x00U,
    0x6DU, 0xC7U, 0x00U, 0x00U, 0x00U, 0x3DU, 0x86U, 0x00U, 0x60U, 0x00U,
    0x19U, 0x86U, 0x06U, 0x60U, 0x00U, 0x1FU, 0xC0U, 0x06U, 0x30U, 0x00U,
    0x03U, 0xE0U, 0x0EU, 0x31U, 0x80U, 0x00U, 0x60U, 0x0CU, 0x33U, 0x80U,
    0x00U, 0xFFU, 0x00U, 0x33U, 0x00U, 0x01U, 0x9FU, 0xC0U, 0x36U, 0x00U,
    0x07U, 0x0CU, 0x61U, 0xEEU, 0x00U, 0x06U, 0x18U, 0x3FU, 0x8CU, 0xF0U,
    0x00U, 0x18U, 0x7EU, 0xEFU, 0xC0U, 0x00U, 0x00U, 0x66U, 0x3FU, 0x00U,
    0x00U, 0x00U, 0x66U, 0x1CU, 0x00U, 0x00U, 0x00U, 0x03U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x03U, 0x00U, 0x00U, 0x00U, 0x00U, 0x03U, 0x00U, 0x00U,
};
static const Sprite crab20ASprite = {36U, 22U, crab20ASpriteBits};
static const uint8_t crab20BSpriteBits[] = {
    0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x06U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x86U, 0x08U, 0x00U, 0x00U, 0x00U, 0xCEU, 0x3CU, 0x00U, 0x00U, 0x00U,
    0xCCU, 0xF0U, 0x00U, 0x00U, 0x00U, 0x6CU, 0xC2U, 0x00U, 0x00U, 0x00U,
    0x6DU, 0xC7U, 0x00U, 0x00U, 0x00U, 0x3DU, 0x86U, 0x00U, 0x60U, 0x00U,
    0x19U, 0x86U, 0x06U, 0x60U, 0x00U, 0x1FU, 0xC0U, 0x06U, 0x30U, 0x00U,
    0x03U, 0xE0U, 0x0EU, 0x31U, 0x80U, 0x00U, 0x60U, 0x0CU, 0x33U, 0x80U,
    0x00U, 0xFFU, 0x00U, 0x33U, 0x00U, 0x01U, 0xDFU, 0xC0U, 0x36U, 0x00U,
    0x03U, 0x98U, 0x61U, 0xEEU, 0x00U, 0x03U, 0x38U, 0x3FU, 0x8CU, 0xF0U,
    0x00U, 0x30U, 0x3EU, 0xEFU, 0xC0U, 0x00U, 0x00U, 0x36U, 0x3FU, 0x00U,
    0x00U, 0x00U, 0x76U, 0x1CU, 0x00U, 0x00U, 0x00U, 0x26U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x06U, 0x00U, 0x00U,
};
static const Sprite crab20BSprite = {36U, 22U, crab20BSpriteBits};
static const uint8_t crab30ASpriteBits[] = {
    0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x86U, 0x00U, 0x00U, 0x00U, 0x00U,
    0xC6U, 0x00U, 0x00U, 0x00U, 0x00U, 0xCCU, 0x18U, 0x00U, 0x00U, 0x00U,
    0x6CU, 0xF8U, 0x00U, 0x00U, 0x00U, 0x7DU, 0xC0U, 0x00U, 0x00U, 0x00U,
    0x79U, 0xC4U, 0x00U, 0x00U, 0x00U, 0x7BU, 0x06U, 0x00U, 0x00U, 0x00U,
    0x31U, 0x0CU, 0x00U, 0x00U, 0x00U, 0x1FU, 0x8CU, 0x00U, 0x00U, 0x00U,
    0x03U, 0x88U, 0x08U, 0x80U, 0x00U, 0x00U, 0xC0U, 0x0CU, 0xC0U, 0x00U,
    0x03U, 0xC0U, 0x18U, 0xC0U, 0x00U, 0x0FU, 0xFCU, 0x18U, 0xC0U, 0x00U,
    0x1EU, 0x3EU, 0x10U, 0xC7U, 0x00U, 0x08U, 0x71U, 0x00U, 0xCEU, 0x00U,
    0x00U, 0x61U, 0x81U, 0xDCU, 0x00U, 0x00U, 0xE1U, 0xDFU, 0x9CU, 0x00U,
    0x00U, 0x03U, 0xFCU, 0x38U, 0x00U, 0x00U, 0x03U, 0x32U, 0x73U, 0x00U,
    0x00U, 0x03U, 0x11U, 0xFFU, 0x80U, 0x00U, 0x00U, 0x30U, 0xFCU, 0x00U,
    0x00U, 0x00U, 0x30U, 0x40U, 0x00U, 0x00U, 0x00U, 0x30U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x10U, 0x00U, 0x00U,
};
static const Sprite crab30ASprite = {33U, 25U, crab30ASpriteBits};
static const uint8_t crab30BSpriteBits[] = {
    0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x86U, 0x00U, 0x00U, 0x00U, 0x00U,
    0xC6U, 0x00U, 0x00U, 0x00U, 0x00U, 0xCCU, 0x18U, 0x00U, 0x00U, 0x00U,
    0x6CU, 0xF8U, 0x00U, 0x00U, 0x00U, 0x7DU, 0xC0U, 0x00U, 0x00U, 0x00U,
    0x79U, 0xC4U, 0x00U, 0x00U, 0x00U, 0x7BU, 0x06U, 0x00U, 0x00U, 0x00U,
    0x31U, 0x0CU, 0x00U, 0x00U, 0x00U, 0x1FU, 0x8CU, 0x00U, 0x00U, 0x00U,
    0x03U, 0x88U, 0x08U, 0x80U, 0x00U, 0x00U, 0xC0U, 0x0CU, 0xC0U, 0x00U,
    0x03U, 0xC0U, 0x18U, 0xC0U, 0x00U, 0x07U, 0xFCU, 0x18U, 0xC0U, 0x00U,
    0x0EU, 0x7EU, 0x10U, 0xC7U, 0x00U, 0x0CU, 0xE1U, 0x00U, 0xCEU, 0x00U,
    0x00U, 0xC1U, 0x81U, 0xDCU, 0x00U, 0x00U, 0x81U, 0xDFU, 0x9CU, 0x00U,
    0x00U, 0x01U, 0xFCU, 0x38U, 0x00U, 0x00U, 0x01U, 0xB2U, 0x73U, 0x00U,
    0x00U, 0x01U, 0xB1U, 0xFFU, 0x80U, 0x00U, 0x01U, 0x30U, 0xFCU, 0x00U,
    0x00U, 0x00U, 0x30U, 0x40U, 0x00U, 0x00U, 0x00U, 0x70U, 0x00U, 0x00U,
};
static const Sprite crab30BSprite = {33U, 24U, crab30BSpriteBits};
/* ax, ay = diem giua hai hang chan; (lx,ly), (rx,ry) = dau 2 chan ngoai cung */
typedef struct { const Sprite *sprite; uint8_t ax, ay, lx, ly, rx, ry; } CrabPose;
static const CrabPose crabPose[4][2] = {
    {{&crab0ASprite, 18, 15, 9, 14, 27, 14}, {&crab0BSprite, 18, 15, 10, 14, 27, 14}},
    {{&crab10ASprite, 16, 17, 8, 15, 26, 18}, {&crab10BSprite, 16, 17, 8, 15, 25, 17}},
    {{&crab20ASprite, 14, 19, 5, 15, 22, 21}, {&crab20BSprite, 14, 19, 6, 15, 22, 21}},
    {{&crab30ASprite, 10, 20, 4, 15, 19, 24}, {&crab30BSprite, 10, 20, 4, 15, 18, 23}},
};
/* hai ca nho: vien day 2 px, ben trong trong suot, moi con 2 nhip duoi */
static const uint8_t miniA0SpriteBits[] = {
    0x1FU, 0xF1U, 0xC0U, 0x1FU, 0xF1U, 0xC0U, 0x1EU, 0x31U, 0xC0U, 0xFEU,
    0x3EU, 0x00U, 0xF8U, 0x3EU, 0x00U, 0xF8U, 0x3EU, 0x00U, 0x18U, 0x31U,
    0xC0U, 0x1FU, 0xF1U, 0xC0U, 0x1FU, 0xF1U, 0xC0U,
};
static const Sprite miniA0Sprite = {18U, 9U, miniA0SpriteBits};
static const uint8_t miniA1SpriteBits[] = {
    0x1FU, 0xF0U, 0x00U, 0x1FU, 0xF1U, 0xC0U, 0x1EU, 0x31U, 0xC0U, 0xFEU,
    0x3FU, 0xC0U, 0xF8U, 0x3EU, 0x00U, 0xF8U, 0x3FU, 0xC0U, 0x18U, 0x31U,
    0xC0U, 0x1FU, 0xF1U, 0xC0U, 0x1FU, 0xF0U, 0x00U,
};
static const Sprite miniA1Sprite = {18U, 9U, miniA1SpriteBits};
static const uint8_t miniB0SpriteBits[] = {
    0x1FU, 0x8EU, 0x1FU, 0x8EU, 0x19U, 0x8EU, 0xF9U, 0xF0U, 0xF9U, 0xF0U,
    0xF9U, 0xF0U, 0x19U, 0x8EU, 0x1FU, 0x8EU, 0x1FU, 0x8EU,
};
static const Sprite miniB0Sprite = {15U, 9U, miniB0SpriteBits};
static const uint8_t miniB1SpriteBits[] = {
    0x1FU, 0x80U, 0x1FU, 0x8EU, 0x19U, 0x8EU, 0xF9U, 0xFEU, 0xF9U, 0xF0U,
    0xF9U, 0xFEU, 0x19U, 0x8EU, 0x1FU, 0x8EU, 0x1FU, 0x80U,
};
static const Sprite miniB1Sprite = {15U, 9U, miniB1SpriteBits};
static const uint8_t bubbleSpriteBits[] = {
    0x70U, 0x88U, 0x88U, 0x88U, 0x70U,
};
static const Sprite bubbleSprite = {5U, 5U, bubbleSpriteBits};
static const uint8_t foodRingSpriteBits[] = {
    0x60U, 0x90U, 0x90U, 0x60U,
};
static const Sprite foodRingSprite = {4U, 4U, foodRingSpriteBits};
static const uint8_t foodDotSpriteBits[] = {
    0xC0U, 0xC0U,
};
static const Sprite foodDotSprite = {2U, 2U, foodDotSpriteBits};

/* chu hien len khi an, phong 3x5 */
static const uint8_t crunchBits[] = {
    0xA0U, 0x00U, 0x00U, 0x80U, 0x4EU, 0xEAU, 0xCEU, 0x80U, 0xA8U, 0x8AU, 0xA8U, 0xE0U, 0x08U, 0x8AU, 0xA8U, 0xA0U, 0x0EU, 0x8EU, 0xAEU, 0xA0U,
};
static const Sprite crunchSprite = {27U, 5U, crunchBits};   /* "*crunch" */
static const uint8_t yumBits[] = {
    0x00U, 0x00U, 0xAAU, 0xE0U, 0xEAU, 0xE0U, 0x2AU, 0xA0U, 0xEEU, 0xA0U,
};
static const Sprite yumSprite = {11U, 5U, yumBits};   /* "yum" */
static const uint8_t popBits[] = {
    0xA0U, 0x00U, 0x4EU, 0xEEU, 0xAAU, 0xAAU, 0x0EU, 0xAEU, 0x08U, 0xE8U,
};
static const Sprite popSprite = {15U, 5U, popBits};   /* "*pop" */

typedef struct
{
    int32_t x, y, vx, vy;           /* toa do 8.8 */
    int32_t speed;
    int16_t goalX, goalY;
    uint16_t ticks;                 /* con lai truoc khi doi huong */
    uint8_t busy;                   /* dang duoi moi / bong bong */
} MiniFish;

/* age < BURST_TICKS: dang no; = BURST_TICKS: khung cuoi chi de xoa;
 * > BURST_TICKS: o trong */
typedef struct { int16_t x, y; uint8_t age; } Burst;

static Burst burst[MAX_BURSTS];
static MiniFish mini[MINI_FISH];
static Object scene[OBJ_COUNT];     /* trang thai moi   */
static Object shown[OBJ_COUNT];     /* dang tren man    */

static int32_t fishX, fishY, fishVx, fishVy;
static int16_t goalX, goalY;
static int8_t target = -1;           /* hat moi dang duoi, -1 = khong co */
static int32_t cruise;
static uint32_t goalUntil, lastTick, lastAction;
static uint32_t rng = 0x2F6E2B1U;
static uint32_t frame;
static int16_t jellyX, jellyGoal, crabX, crabGoal;
static uint8_t crabOnRock;              /* dang trang qua tang da */
static int16_t crabY, snailY;             /* do cao dang ve, doi tu tu */
static uint8_t snailOnRock, snailNearRock; /* sen: dang chon loi nao */
static uint8_t crabFall;                  /* 0 = binh thuong, > 0 = dang nga */
static uint16_t crabPace, snailPace;      /* cong don de ra nhip buoc le */
static int16_t fallY;
static int16_t snailX;
static uint8_t crabNear, snailScared, scareTicks;
static int8_t snailDir;
static int32_t foodY[MAX_FOOD], bubbleY[MAX_BUBBLES];
static int32_t bubbleX[MAX_BUBBLES];
static int32_t bubbleVx[MAX_BUBBLES], bubbleVy[MAX_BUBBLES];  /* bi ca keo theo */
static uint8_t bubbleEdible[MAX_BUBBLES];   /* 0 = bong do an moi, ca khong an */
static uint32_t foodAge[MAX_FOOD], foodSerial;  /* so cang nho, hat cang cu */
static volatile uint8_t pendingDrops;
static uint8_t dirty;

/* cac nac kich thuoc ca; qua nac cuoi thi to hon be va bi ep */
static const uint8_t fishW[] = {48U, 62U, 81U, 105U, 129U};
static const uint8_t fishH[] = {24U, 30U, 40U, 52U, 64U};   /* gom ca vay */
#define LEVELS ((uint8_t)sizeof(fishW))
/* chan an: nghi sau moi hat, ca cang lon nghi cang lau (ms) */
static const uint16_t eatDelay[LEVELS] = {500U, 800U, 1000U, 1200U, 1500U};
/* tam an quanh mieng (px): ca to voi xa hon, du toi moi duoi day */
static const uint8_t eatReach[LEVELS] = {5U, 8U, 13U, 19U, 25U};
static uint8_t level, eaten, squeezed;
static uint32_t squeezeStart;
static int16_t curW, curH;                          /* kich thuoc dang ve */
static int16_t fromX, fromY, fromW, fromH;          /* diem dau animation */
static uint8_t animTick;
static int16_t squeezeY;
static uint32_t lastBite;
static uint32_t craveAt[EATERS];    /* thoi diem bat dau them bong bong */
static uint32_t dotAt[MINI_FISH];   /* thoi diem duoc an hat '.' tiep theo */
static uint8_t textAge[MAX_TEXTS];
static uint8_t tilt;                /* nac cui dau hien tai cua ca chinh */
static uint32_t turnAt;             /* truoc luc nay chua duoc quay dau */
static uint8_t popTick, popAngle;   /* animation phong to + xoay ngang */
static uint8_t fromAngle;           /* goc luc bat dau animation bi ep */

/* sin/cos (x256) cua cac goc 0..45 do, buoc 3 do */
static const int16_t sinQ[TILT_MAX + 1U] =
    {0, 13, 27, 40, 53, 66, 79, 92, 104, 116, 128, 139, 150, 161, 171, 181};
static const int16_t cosQ[TILT_MAX + 1U] =
    {256, 256, 255, 253, 250, 247, 243, 239, 234, 228, 222, 215, 207, 199, 190, 181};

static const int8_t sine[16] =
    {0, 24, 45, 59, 64, 59, 45, 24, 0, -24, -45, -59, -64, -59, -45, -24};

static uint8_t groundTab[TFT_WIDTH];    /* do cao mat cat tung cot, tinh 1 lan */
static int8_t fishBottom[48];           /* diem thap nhat tung cot anh ca */

static void BuildTables(void)
{
    int16_t x, src, row;
    uint8_t i = 1U;

    for (x = 0; x < (int16_t)TFT_WIDTH; ++x)
    {
        while (x > (int16_t)groundX[i]) { ++i; }
        groundTab[x] = (uint8_t)(groundY[i - 1U] + (groundY[i] - groundY[i - 1U]) *
                                 (x - groundX[i - 1U]) / (groundX[i] - groundX[i - 1U]));
    }
    for (src = 0; src < (int16_t)fishSprite.w; ++src)
    {
        for (row = (int16_t)(fishSprite.h - 1); row >= 0; --row)
        {
            if ((fishSprite.bits[row * ((fishSprite.w + 7) / 8) + src / 8] &
                 (0x80U >> (src % 8))) != 0U) { break; }
        }
        fishBottom[src] = (int8_t)row;
    }
}

/* Do cao mat cat tai cot x */
static int16_t Ground(int16_t x)
{
    if (x < 0) { x = 0; }
    if (x > (int16_t)TFT_WIDTH - 1) { x = (int16_t)TFT_WIDTH - 1; }
    return (int16_t)groundTab[x];
}

static uint32_t Random(uint32_t n)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng % n;
}

static void Place(uint8_t id, const Sprite *s, int16_t x, int16_t y, uint16_t color)
{
    scene[id].sprite = s;
    scene[id].x = x;
    scene[id].y = y;
    scene[id].color = color;
    scene[id].w = s->w;
    scene[id].h = s->h;
}

static void AddFood(uint8_t count)
{
    uint8_t i, slot;

    while (count > 0U)
    {
        /* o trong; be du MAX_FOOD hat thi lay o cua hat cu nhat */
        slot = 0U;
        for (i = 0U; i < MAX_FOOD; ++i)
        {
            if (scene[OBJ_FOOD + i].sprite == NULL) { slot = i; break; }
            if (foodAge[i] < foodAge[slot]) { slot = i; }
        }
        if (target == (int8_t)slot) { target = -1; }
        foodAge[slot] = ++foodSerial;
        foodY[slot] = (int32_t)Random(8U) * FP;
        Place((uint8_t)(OBJ_FOOD + slot), (Random(2U) != 0U) ? &foodRingSprite : &foodDotSprite,
              (int16_t)(20U + Random(118U)), (int16_t)(foodY[slot] / FP), COLOR_YELLOW);
        --count;
    }
}

static void AddBubble(int16_t x, int16_t y, uint8_t edible)
{
    uint8_t i;

    for (i = 0U; i < MAX_BUBBLES; ++i)
    {
        if (scene[OBJ_BUBBLE + i].sprite == NULL)
        {
            bubbleY[i] = (int32_t)y * FP;
            bubbleX[i] = (int32_t)x * FP;
            bubbleVx[i] = bubbleVy[i] = 0;
            bubbleEdible[i] = edible;
            Place((uint8_t)(OBJ_BUBBLE + i), &bubbleSprite, x, y, COLOR_BUBBLE);
            return;
        }
    }
}

/* Bong bong no tai (x, y); het o trong thi thay qua cu nhat */
static void StartBurst(int16_t x, int16_t y)
{
    uint8_t i, pick = 0U;

    for (i = 1U; i < MAX_BURSTS; ++i)
    {
        if (burst[i].age > burst[pick].age) { pick = i; }
    }
    burst[pick].x = x;
    burst[pick].y = y;
    burst[pick].age = 0U;
}

static void MoveBursts(void)
{
    uint8_t i;

    for (i = 0U; i < MAX_BURSTS; ++i)
    {
        if (burst[i].age <= BURST_TICKS) { ++burst[i].age; }
    }
}

static int32_t Abs32(int32_t v) { return (v < 0) ? -v : v; }

/* Hien chu mau trang o (x, y), co the khong hien */
static void Say(const Sprite *s, int16_t x, int16_t y)
{
    uint8_t i;

    if (Random(100U) >= TEXT_CHANCE) { return; }
    if (x < VIEW_L) { x = VIEW_L; }
    if (x > (int16_t)(VIEW_R - s->w)) { x = (int16_t)(VIEW_R - s->w); }
    if (y < 0) { y = 0; }
    /* dang co chu o gan do thi thoi, tranh hai chu de len nhau */
    for (i = 0U; i < MAX_TEXTS; ++i)
    {
        const Object *t = &scene[OBJ_TEXT + i];

        if ((t->sprite != NULL) && (x < t->x + t->w + 2) && (t->x < x + s->w + 2) &&
            (y < t->y + 7) && (t->y < y + 7))
        {
            return;
        }
    }
    for (i = 0U; i < MAX_TEXTS; ++i)
    {
        if (scene[OBJ_TEXT + i].sprite == NULL)
        {
            textAge[i] = 0U;
            Place((uint8_t)(OBJ_TEXT + i), s, x, y, COLOR_WHITE);
            return;
        }
    }
}

/* Chu troi len, mo dan roi bien mat */
static void MoveTexts(void)
{
    static const uint16_t fade[5] = {0xFFFFU, 0xFFFFU, 0xC618U, 0x8410U, 0x4208U};
    uint8_t i;

    for (i = 0U; i < MAX_TEXTS; ++i)
    {
        Object *t = &scene[OBJ_TEXT + i];

        if (t->sprite == NULL) { continue; }
        if (++textAge[i] >= TEXT_TICKS) { t->sprite = NULL; continue; }
        if (t->y > 0) { --t->y; }
        t->color = fade[textAge[i] / 4U];
    }
}

/* Bong bong gan (x, y) nhat va thap hon minY; -1 = khong co */
static int8_t NearestBubble(int16_t x, int16_t y, int16_t minY)
{
    int8_t found = -1;
    int32_t best = 100000;
    uint8_t i;

    for (i = 0U; i < MAX_BUBBLES; ++i)
    {
        const Object *b = &scene[OBJ_BUBBLE + i];

        if ((b->sprite != NULL) && (bubbleEdible[i] != 0U) && (b->y >= minY))
        {
            int32_t d = Abs32(b->x - x) + Abs32(b->y - y);
            if (d < best) { best = d; found = (int8_t)i; }
        }
    }
    return found;
}

/* Ca thu 'who' dang them va mieng o trong hop (x0,y0)-(x1,y1) thi nuot 1 bong */
static void EatBubble(uint8_t who, int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    uint32_t now = HAL_GetTick();
    uint8_t i;

    if ((int32_t)(now - craveAt[who]) < 0) { return; }
    for (i = 0U; i < MAX_BUBBLES; ++i)
    {
        Object *b = &scene[OBJ_BUBBLE + i];

        if ((b->sprite != NULL) && (bubbleEdible[i] != 0U) && (b->x + 2 >= x0) && (b->x + 2 <= x1) &&
            (b->y + 2 >= y0) && (b->y + 2 <= y1))
        {
            b->sprite = NULL;
            StartBurst((int16_t)(b->x + 2), (int16_t)(b->y + 2));
            craveAt[who] = now + CRAVE_MS - 1000U + Random(2000U);
            Say(&popSprite, (int16_t)(b->x - 5), (int16_t)(b->y - 6));
            return;
        }
    }
}

static void NewGoal(uint32_t now)
{
    goalX = (int16_t)(VIEW_L + (int16_t)Random((uint32_t)(VIEW_W - fishW[level] + 1)));
    goalY = (int16_t)Random(86U - fishH[level]);
    cruise = (Random(5U) == 0U) ? 16 : (int32_t)(60U + Random(140U)); /* 1..10 px/s */
    goalUntil = now + 2000U + Random(5000U);
}

/* Nua be rong / nua chieu cao cua khung ca sau khi xoay */
static int16_t HalfW(int16_t w, int16_t h, uint8_t a)
{
    return (a == 0U) ? (int16_t)(w / 2) : (int16_t)((w * cosQ[a] + h * sinQ[a]) / 512 + 1);
}

static int16_t HalfH(int16_t w, int16_t h, uint8_t a)
{
    return (a == 0U) ? (int16_t)(h / 2) : (int16_t)((w * sinQ[a] + h * cosQ[a]) / 512 + 1);
}

/* Do cao lon nhat cua TAM ca (tai cx) ma khong diem nao cua ca lun vao cat */
static int16_t FloorCy(int16_t cx, int16_t w, int16_t h, uint8_t a, uint8_t flip)
{
    int16_t best = (int16_t)TFT_HEIGHT;
    int16_t sn = (flip != 0U) ? sinQ[a] : (int16_t)-sinQ[a];
    int16_t src, row;

    for (src = 1; src < (int16_t)fishSprite.w; src = (int16_t)(src + 2))
    {
        row = fishBottom[src];                  /* diem thap nhat cua cot anh */
        if (row < 0) { continue; }

        int32_t u = src * w / fishSprite.w - w / 2;
        int32_t v = (row + 1) * h / fishSprite.h - 1 - h / 2;
        if (flip != 0U) { u = -u; }

        int16_t x = (int16_t)((u * cosQ[a] - v * sn) / 256);
        int16_t y = (int16_t)((u * sn + v * cosQ[a]) / 256);
        int16_t wave = (int16_t)((h / 12) * (src + 16) / 63);       /* chua cho than uon */
        int16_t limit = (int16_t)(Ground((int16_t)(cx + x)) - 1 - y - wave);

        if (limit < best) { best = limit; }
    }
    return best;
}

/* Toa do mieng, co tinh goc cui */
static void Mouth(const Object *o, int16_t *mx, int16_t *my)
{
    int16_t u = (int16_t)(((o->flip != 0U) ? o->w - 2 : 1) - o->w / 2);
    int16_t sn = (o->flip != 0U) ? sinQ[o->angle] : (int16_t)-sinQ[o->angle];

    *mx = (int16_t)(o->x + o->w / 2 + u * cosQ[o->angle] / 256);
    *my = (int16_t)(o->y + o->h / 2 + u * sn / 256);
}

/* Cho dat tam ca de mieng toi (fx, fy) voi goc cui a */
static void AimAt(int16_t fx, int16_t fy, uint8_t a, uint8_t flip, int16_t *cx, int16_t *cy)
{
    int16_t r = (int16_t)(curW / 2 - 1);
    int16_t half = HalfW(curW, curH, a);
    int16_t x = (int16_t)(fx - ((flip != 0U) ? r : -r) * cosQ[a] / 256);
    int16_t y = (int16_t)(fy - r * sinQ[a] / 256);
    int16_t floor;

    if (x < VIEW_L + half) { x = (int16_t)(VIEW_L + half); }
    if (x > VIEW_R - half) { x = (int16_t)(VIEW_R - half); }
    floor = FloorCy(x, curW, curH, a, flip);
    *cx = x;
    *cy = (y > floor) ? floor : y;
}

/* Goc cui nho nhat de mieng cham toi moi; 0 = moi o tren cao, khong can xoay */
static uint8_t NeededAngle(int16_t fx, int16_t fy, uint8_t flip)
{
    uint8_t a;
    int16_t cx, cy;

    for (a = 0U; a < TILT_MAX; ++a)
    {
        AimAt(fx, fy, a, flip, &cx, &cy);
        if (fy - (cy + (curW / 2 - 1) * sinQ[a] / 256) <= 2) { break; }
    }
    return a;
}

static void PlaceFish(void)
{
    Object *o = &scene[OBJ_FISH];
    int16_t w = curW;
    int16_t h = curH;
    int16_t cx = (int16_t)(fishX / FP + curW / 2);
    int16_t cy = (int16_t)(fishY / FP + curH / 2);

    if (popTick != 0U)
    {
        /* phong to nhat o giua animation (+1/6), dong thoi xoay dan ve ngang */
        uint8_t t = (uint8_t)(POP_TICKS - popTick);
        int16_t swell = sine[(t * 8U) / POP_TICKS];

        w = (int16_t)(curW + curW * swell / 384);
        h = (int16_t)(curH + curH * swell / 384);
        --popTick;
        tilt = (uint8_t)(popAngle * popTick / POP_TICKS);
    }
    Place(OBJ_FISH, &fishSprite, (int16_t)(cx - w / 2), (int16_t)(cy - h / 2), COLOR_FISH);
    o->w = (uint8_t)w;
    o->h = (uint8_t)h;
    o->angle = tilt;
}

static void ClampFish(void)
{
    uint8_t flip = scene[OBJ_FISH].flip;
    int16_t halfW = HalfW(curW, curH, tilt);
    int16_t halfH = HalfH(curW, curH, tilt);
    int32_t minX = (int32_t)(VIEW_L + halfW - curW / 2) * FP;
    int32_t maxX = (int32_t)(VIEW_R - halfW - curW / 2) * FP;
    int32_t minY = (int32_t)(halfH - curH / 2) * FP;
    int32_t maxY;

    if (fishX < minX) { fishX = minX; }
    if (fishX > maxX) { fishX = maxX; }
    /* day duoi la mat cat (tinh theo dang ca), khong phai mep man */
    maxY = (int32_t)(FloorCy((int16_t)(fishX / FP + curW / 2), curW, curH, tilt, flip)
                     - curH / 2) * FP;
    if (fishY < minY) { fishY = minY; }
    if (fishY > maxY) { fishY = maxY; }
}
static void GrowStep(void)
{
    int16_t dw = (int16_t)(fishW[level] - curW);
    int16_t dh = (int16_t)(fishH[level] - curH);

    if (dw > 2) { dw = 2; }
    if (dh > 1) { dh = 1; }
    if (dw < -2) { dw = -2; }               /* thu nho cung tung chut */
    if (dh < -1) { dh = -1; }
    curW = (int16_t)(curW + dw);
    curH = (int16_t)(curH + dh);
    fishX -= (int32_t)dw * FP / 2;
    fishY -= (int32_t)dh * FP / 2;
}

/* Mieng con thieu bao nhieu px moi toi hat khi than da sat mep man */
static int16_t GapLeft(const Object *f)          /* mat quay trai */
{
    int16_t gap = (int16_t)(f->x + 1 - (VIEW_R - curW + 1));
    return (gap > 0) ? gap : 0;
}

static int16_t GapRight(const Object *f)         /* mat quay phai */
{
    int16_t gap = (int16_t)(VIEW_L + curW - 2 - (f->x + 1));
    return (gap > 0) ? gap : 0;
}

/* Hat nam trong tam an khong (hat o giua be co the qua xa ca to) */
static uint8_t Reachable(const Object *f)
{
    int16_t reach = (int16_t)eatReach[level];
    int16_t cy = (int16_t)(f->y + 1);

    if ((GapLeft(f) > reach) && (GapRight(f) > reach)) { return 0U; }
    return (uint8_t)((cy >= curH / 2 - reach) &&
                     (cy <= (int16_t)TFT_HEIGHT - curH + curH / 2 + reach));
}

static void MoveFish(uint32_t now)
{
    Object *fish = &scene[OBJ_FISH];
    int16_t x = (int16_t)(fishX / FP);
    int32_t best = 100000;
    int32_t dx, dy, scale, speed;
    uint8_t i;
    uint8_t full = (uint8_t)((now - lastBite) < eatDelay[level]);   /* dang chan an */

    if (tilt != 0U) { turnAt = now + TURN_DELAY_MS; }

    /* vua cui an xong: dung yen mot chut roi moi ngang len */
    if ((tilt != 0U) && (popTick == 0U) && ((now - lastBite) < BITE_HOLD_MS))
    {
        fishVx = fishVy = 0;
        GrowStep();
        ClampFish();
        PlaceFish();
        return;
    }
    uint8_t canTurn = (uint8_t)((tilt == 0U) && ((int32_t)(now - turnAt) >= 0));

    /* giu muc tieu cu toi khi hat do bi an hoac roi qua thap, neu khong
     * hai hat cach deu se thay nhau "gan nhat" lam ca quay qua quay lai */
    if ((target >= 0) &&
        ((full != 0U) || (scene[OBJ_FOOD + target].sprite == NULL) ||
         (Reachable(&scene[OBJ_FOOD + target]) == 0U)))
    {
        target = -1;
    }
    if ((target < 0) && (full == 0U))
    {
        for (i = 0U; i < MAX_FOOD; ++i)
        {
            const Object *f = &scene[OBJ_FOOD + i];
            if ((f->sprite != NULL) && (Reachable(f) != 0U))
            {
                int32_t d = Abs32(f->x - (x + fishW[level] / 2)) +
                            Abs32(f->y - (fishY / FP + fishH[level] / 2));
                if (d < best) { best = d; target = (int8_t)i; }
            }
        }
    }

    /* muc tieu: hat moi truoc, khong co moi thi toi bong bong dang them */
    const Object *f = (target >= 0) ? &scene[OBJ_FOOD + target] : NULL;
    if ((f == NULL) && ((int32_t)(now - craveAt[MINI_FISH]) >= 0))
    {
        int8_t b = NearestBubble((int16_t)(x + fishW[level] / 2),
                                 (int16_t)(fishY / FP + fishH[level] / 2), 10);
        if (b >= 0) { f = &scene[OBJ_BUBBLE + b]; }
    }

    uint8_t wantTilt = 0U;

    if (f != NULL)
    {
        uint8_t want = fish->flip;
        int16_t fx = (int16_t)(f->x + 1);
        int16_t fy = (int16_t)(f->y + 1);
        int16_t cx, cy, nowX, floor0;
        uint8_t need;

        /* quay ve phia mieng toi gan hat hon; hai phia nhu nhau thi theo vi tri ca */
        if (GapLeft(f) < GapRight(f)) { want = 0U; }
        else if (GapRight(f) < GapLeft(f)) { want = 1U; }
        else if (f->x > x + (2 * curW) / 3) { want = 1U; }
        else if (f->x < x + curW / 3) { want = 0U; }

        /* dang cui thi ngang len, cho mot chut roi moi quay dau */
        if (canTurn != 0U) { fish->flip = want; }

        need = NeededAngle(fx, fy, fish->flip);
        AimAt(fx, fy, need, fish->flip, &cx, &cy);
        nowX = (int16_t)(x + curW / 2);
        floor0 = FloorCy(nowX, curW, curH, 0U, fish->flip);

        if ((need != 0U) && (want == fish->flip))
        {
            /* xuong cham cat truoc, toi gan hat roi moi cui dau */
            if ((tilt != 0U) ||
                ((fishY / FP + curH / 2 >= floor0 - 4) && (Abs32(cx - nowX) < 16)))
            {
                wantTilt = need;
            }
            else
            {
                cy = FloorCy(cx, curW, curH, 0U, fish->flip);
            }
        }

        goalX = (int16_t)(cx - curW / 2);
        goalY = (int16_t)(cy - curH / 2);
        speed = 384;                                        /* 30 px/s */
        goalUntil = now;
        if (want != fish->flip)     /* chua duoc quay: dung cho, khong lui */
        {
            goalX = x;
            goalY = (int16_t)(fishY / FP);
            fishVx = fishVy = 0;
        }
    }
    else if (full != 0U)
    {
        /* no: troi tai cho cho het thoi gian nghi */
        goalX = x;
        goalY = (int16_t)(fishY / FP);
        goalUntil = now;
        speed = cruise;
    }
    else
    {
        if (((int32_t)(now - goalUntil) >= 0) ||
            ((Abs32(goalX - x) < 3) && (Abs32(goalY - fishY / FP) < 3)))
        {
            NewGoal(now);
        }
        speed = cruise;
    }

    dx = goalX * FP - fishX;
    dy = goalY * FP - fishY;
    scale = (Abs32(dx) > Abs32(dy)) ? Abs32(dx) : Abs32(dy);
    if (scale < 8 * FP) { scale = 8 * FP; }                  /* giam toc khi toi noi */

    /* van toc doi tu tu nen ca khong giat */
    fishVx += ((int32_t)((int64_t)dx * speed / scale) - fishVx) / 6;
    fishVy += ((int32_t)((int64_t)dy * speed / scale) - fishVy) / 6;
    fishX += fishVx;
    fishY += fishVy;

    /* cui / ngang len tu tu, moi nhip 3 do */
    if (popTick == 0U)
    {
        if (tilt < wantTilt) { ++tilt; }
        else if (tilt > wantTilt) { --tilt; }
    }

    GrowStep();
    ClampFish();

    if ((f == NULL) && (canTurn != 0U))
    {
        if (fishVx > 24) { fish->flip = 1U; }
        else if (fishVx < -24) { fish->flip = 0U; }
    }

    PlaceFish();
}

static void StartAnim(uint8_t phase)
{
    squeezed = phase;
    animTick = 0U;
    fromX = scene[OBJ_FISH].x;
    fromY = scene[OBJ_FISH].y;
    fromW = scene[OBJ_FISH].w;
    fromH = scene[OBJ_FISH].h;
    fromAngle = scene[OBJ_FISH].angle;
    tilt = 0U;
    popTick = 0U;
}

static void StartSqueeze(void)
{
    target = -1;
    StartAnim(FISH_SWELL);

    squeezeY = (int16_t)(fromY + fromH / 2 - SQUEEZE_H / 2);
    if (squeezeY < 4) { squeezeY = 4; }
    if (squeezeY > SQUEEZE_Y_MAX) { squeezeY = SQUEEZE_Y_MAX; }
}

/* Noi suy tu diem dau toi dich, nhanh dan roi cham dan (smoothstep) */
static int16_t Ease(int16_t from, int16_t to)
{
    int32_t p = (int32_t)animTick * 256 / (int32_t)ANIM_TICKS;
    int32_t e = p * p * (768 - 2 * p) / 65536;

    return (int16_t)(from + (to - from) * e / 256);
}

static uint8_t AnimateTo(int16_t x, int16_t y, int16_t w, int16_t h)
{
    Object *fish = &scene[OBJ_FISH];

    ++animTick;
    fish->x = Ease(fromX, x);
    fish->y = Ease(fromY, y);
    fish->w = (uint8_t)Ease(fromW, w);
    fish->h = (uint8_t)Ease(fromH, h);
    fish->angle = (uint8_t)Ease(fromAngle, 0);
    return (uint8_t)(animTick >= ANIM_TICKS);
}

static void MiniGoal(MiniFish *m)
{
    m->goalX = (int16_t)(VIEW_L + (int16_t)Random(VIEW_W - 18U));
    m->goalY = (int16_t)Random(76U);                /* phia tren cay va da */
    m->speed = (int32_t)(175U + Random(200U));      /* 14..30 px/s */
    m->ticks = (uint16_t)(40U + Random(100U));      /* 2..7 s */
}

/* Hat '.' gan (x, y) nhat; -1 = khong co */
static int8_t NearestDot(int16_t x, int16_t y)
{
    int8_t found = -1;
    int32_t best = 100000;
    uint8_t i;

    for (i = 0U; i < MAX_FOOD; ++i)
    {
        const Object *f = &scene[OBJ_FOOD + i];

        if (f->sprite == &foodDotSprite)
        {
            int32_t d = Abs32(f->x - x) + Abs32(f->y - y);
            if (d < best) { best = d; found = (int8_t)i; }
        }
    }
    return found;
}

/* Hai ca nho boi ngau nhien; chi an hat '.' va bong bong */
static void MoveMiniFish(void)
{
    static const Sprite *const look[MINI_FISH][2] =
        {{&miniA0Sprite, &miniA1Sprite}, {&miniB0Sprite, &miniB1Sprite}};
    static const uint16_t color[MINI_FISH] = {COLOR_MINI_A, COLOR_MINI_B};
    uint8_t i;

    for (i = 0U; i < MINI_FISH; ++i)
    {
        MiniFish *m = &mini[i];
        Object *o = &scene[OBJ_MINI + i];
        uint32_t now = HAL_GetTick();
        int16_t cx = (int16_t)(m->x / FP + look[i][0]->w / 2);
        int16_t cy = (int16_t)(m->y / FP + 4);
        const Object *prey = NULL;
        int8_t k;

        if ((int32_t)(now - dotAt[i]) >= 0)
        {
            k = NearestDot(cx, cy);
            if (k >= 0) { prey = &scene[OBJ_FOOD + k]; }
        }
        if ((prey == NULL) && ((int32_t)(now - craveAt[i]) >= 0))
        {
            k = NearestBubble(cx, cy, 0);
            if (k >= 0) { prey = &scene[OBJ_BUBBLE + k]; }
        }
        m->busy = (uint8_t)(prey != NULL);
        if (prey != NULL)
        {
            if (prey->x > cx + 4) { o->flip = 1U; }
            else if (prey->x < cx - 4) { o->flip = 0U; }
            m->goalX = (int16_t)(prey->x - ((o->flip != 0U) ? look[i][0]->w - 1 : 0));
            m->goalY = (int16_t)(prey->y - 3);
            m->speed = 384;                         /* 30 px/s */
            m->ticks = 2U;
        }

        int32_t dx = m->goalX * FP - m->x;
        int32_t dy = m->goalY * FP - m->y;
        int32_t scale = (Abs32(dx) > Abs32(dy)) ? Abs32(dx) : Abs32(dy);

        if ((prey == NULL) && ((m->ticks == 0U) || (scale < 3 * FP)))
        {
            MiniGoal(m);
            continue;
        }
        if (m->ticks > 0U) { --m->ticks; }
        if (scale < 8 * FP) { scale = 8 * FP; }     /* giam toc khi toi noi */

        m->vx += ((int32_t)((int64_t)dx * m->speed / scale) - m->vx) / 6;
        m->vy += ((int32_t)((int64_t)dy * m->speed / scale) - m->vy) / 6;
        m->x += m->vx;
        m->y += m->vy;
        if (m->x < (int32_t)VIEW_L * FP) { m->x = (int32_t)VIEW_L * FP; }
        if (m->x > (int32_t)(VIEW_R - 18) * FP) { m->x = (int32_t)(VIEW_R - 18) * FP; }
        {
            /* day ca nho dung o mat cat */
            int16_t mx = (int16_t)(m->x / FP);
            int16_t top = Ground((int16_t)(mx + 2));
            int16_t mid = Ground((int16_t)(mx + look[i][0]->w / 2));
            int16_t end = Ground((int16_t)(mx + look[i][0]->w - 3));

            if (mid < top) { top = mid; }
            if (end < top) { top = end; }
            if (m->y > (int32_t)(top + 1 - look[i][0]->h) * FP)
            {
                m->y = (int32_t)(top + 1 - look[i][0]->h) * FP;
            }
        }

        /* nguong tranh quay dau lien tuc khi gan nhu boi thang dung */
        if (prey == NULL)
        {
            if (m->vx > 24) { o->flip = 1U; }
            else if (m->vx < -24) { o->flip = 0U; }
        }

        Place((uint8_t)(OBJ_MINI + i), look[i][((frame / 4U) + i) % 2U],
              (int16_t)(m->x / FP), (int16_t)(m->y / FP), color[i]);

        /* mieng cham moi / bong bong thi an */
        {
            int16_t mx = (int16_t)(o->x + ((o->flip != 0U) ? o->w - 1 : 0));
            int16_t my = (int16_t)(o->y + 4);

            if ((int32_t)(now - dotAt[i]) >= 0)
            {
                for (k = 0; k < (int8_t)MAX_FOOD; ++k)
                {
                    Object *d = &scene[OBJ_FOOD + k];

                    if ((d->sprite == &foodDotSprite) && (Abs32(d->x - mx) <= 4) &&
                        (Abs32(d->y - my) <= 9))       /* hat nam tren cat, duoi mieng */
                    {
                        d->sprite = NULL;
                        dotAt[i] = now + MINI_DOT_MS;
                        Say((Random(2U) != 0U) ? &crunchSprite : &yumSprite,
                            (int16_t)(mx - 8), (int16_t)(my - 11));
                        break;
                    }
                }
            }
            EatBubble(i, (int16_t)(mx - 4), (int16_t)(my - 4), (int16_t)(mx + 4), (int16_t)(my + 4));
        }
    }
}

/* Ca qua to: phinh ra tai cho -> bi ep, rung 5 s -> thu nho dan */
static void Squeeze(uint32_t now)
{
    Object *fish = &scene[OBJ_FISH];

    if (squeezed == FISH_SWELL)
    {
        if (AnimateTo(VIEW_L + 2, squeezeY, SQUEEZE_W, SQUEEZE_H) != 0U)
        {
            squeezed = FISH_SQUEEZE;
            squeezeStart = now;
        }
    }
    else if (squeezed == FISH_SQUEEZE)
    {
        fish->h = (uint8_t)(((frame & 2U) != 0U) ? SQUEEZE_H - 4 : SQUEEZE_H + 4);
        fish->x = (int16_t)(VIEW_L + (int16_t)Random(5U));
        fish->y = (int16_t)(squeezeY + (SQUEEZE_H - fish->h) / 2 + (int16_t)Random(3U) - 1);
        if ((now - squeezeStart) >= SQUEEZE_MS) { StartAnim(FISH_SHRINK); }
    }
    else if (AnimateTo(56, (int16_t)(squeezeY + 23), fishW[0], fishH[0]) != 0U)
    {
        squeezed = FISH_NORMAL;
        level = 0U;
        eaten = 0U;
        curW = fishW[0];
        curH = fishH[0];
        fishX = 56 * FP;
        fishY = (int32_t)(squeezeY + 23) * FP;
        fishVx = fishVy = 0;
        NewGoal(now);
    }
}

/* Tien them toi da SUCK_STEP px ve phia mieng */
static int16_t SuckStep(int16_t d)
{
    if (d > SUCK_STEP) { return SUCK_STEP; }
    if (d < -SUCK_STEP) { return -SUCK_STEP; }
    return d;
}

/* Hat gan mieng nhat trong tam bi hut bay vao; cham mieng moi nuot */
static void CheckEating(void)
{
    const Object *fish = &scene[OBJ_FISH];
    int16_t mouthX, mouthY;
    int32_t best = 100000;
    int8_t pick = -1;
    Object *f;
    uint8_t i;

    if ((HAL_GetTick() - lastBite) < eatDelay[level]) { return; }   /* dang chan an */
    Mouth(fish, &mouthX, &mouthY);

    for (i = 0U; i < MAX_FOOD; ++i)
    {
        const Object *c = &scene[OBJ_FOOD + i];
        int32_t dx, dy;

        if (c->sprite == NULL) { continue; }
        dx = Abs32(c->x + 1 - mouthX);
        dy = Abs32(c->y + 1 - mouthY);
        /* dang cui thi voi them duoc 4 px (go cat co the do than, mieng hut mot chut) */
        int32_t reach = (int32_t)eatReach[level] + ((fish->angle != 0U) ? 4 : 0);
        if ((dx > reach) || (dy > reach)) { continue; }
        if (dx + dy < best) { best = dx + dy; pick = (int8_t)i; }
    }
    if (pick < 0) { return; }

    f = &scene[OBJ_FOOD + pick];
    f->x = (int16_t)(f->x + SuckStep((int16_t)(mouthX - f->x - 1)));
    f->y = (int16_t)(f->y + SuckStep((int16_t)(mouthY - f->y - 1)));
    foodY[pick] = (int32_t)f->y * FP;       /* tuot khoi tam thi roi tiep tu day */
    if ((Abs32(f->x + 1 - mouthX) > BITE_DIST) || (Abs32(f->y + 1 - mouthY) > BITE_DIST)) { return; }

    f->sprite = NULL;
    if (target == pick) { target = -1; }
    lastBite = HAL_GetTick();
    Say((Random(2U) != 0U) ? &crunchSprite : &yumSprite,
        (int16_t)(mouthX - 8), (int16_t)(mouthY - 14));
    AddBubble((int16_t)(mouthX - 2), (int16_t)(mouthY - 6), 0U);
    if (++eaten >= FOOD_PER_LEVEL)
    {
        eaten = 0U;
        if (level + 1U >= LEVELS)
        {
            StartSqueeze();
            return;
        }
        ++level;                            /* GrowStep lon dan */
        if (tilt != 0U)                     /* dang cui: phong len va xoay ngang */
        {
            popAngle = tilt;
            popTick = POP_TICKS;
        }
    }
}

/* Ca chinh nuot bong bong khi dang them */
static void FishEatBubble(void)
{
    const Object *fish = &scene[OBJ_FISH];
    int16_t mouthX, mouthY;

    Mouth(fish, &mouthX, &mouthY);
    if (level == 0U)
    {
        EatBubble(MINI_FISH, (int16_t)(mouthX - 5), (int16_t)(mouthY - 5),
                  (int16_t)(mouthX + 5), (int16_t)(mouthY + 5));
    }
    else
    {
        EatBubble(MINI_FISH, fish->x, fish->y,
                  (int16_t)(fish->x + fish->w), (int16_t)(fish->y + fish->h));
    }
}

/* Mat de bo tai cot x: cat, hoac lung da neu onRock */
static int16_t Surface(int16_t x, uint8_t route)
{
    int16_t ground = Ground(x);
    int16_t col = (int16_t)(x - ROCK_X);
    int16_t row;

    if ((route == ROUTE_SAND) || (col < 0) || (col >= (int16_t)rockSprite.w)) { return ground; }
    for (row = 0; row < (int16_t)rockSprite.h; ++row)
    {
        if ((rockSprite.bits[row * ((rockSprite.w + 7) / 8) + col / 8] & (0x80U >> (col % 8))) != 0U)
        {
            int16_t y = (int16_t)(ROCK_Y + row + ((route == ROUTE_MID) ? MID_DROP : 0));

            return (y < ground) ? y : ground;
        }
    }
    return ground;
}

/* Chon loi qua da (cua va sen): 50% di cat, 25% dinh da, 25% giua da */
static uint8_t RandomRoute(void)
{
    if (Random(2U) == 0U) { return ROUTE_SAND; }
    return (uint8_t)((Random(2U) != 0U) ? ROUTE_TOP : ROUTE_MID);
}

/* Leo len thi nhich tung chut cho do giat; xuong thi bam mat ngay, khong lo lung */
static int16_t Glide(int16_t from, int16_t to, int16_t step)
{
    if (to < from - step) { return (int16_t)(from - step); }
    return to;
}

/* y de ca 2 chan deu cham (khong chan nao lo lung); *gap = do chenh 2 chan */
static int16_t CrabFit(const CrabPose *p, int16_t cx, uint8_t flip, int16_t *gap)
{
    int16_t w = p->sprite->w;
    int16_t x = (int16_t)(cx - ((flip != 0U) ? w - 1 - p->ax : p->ax));
    int16_t l = (int16_t)(Surface((int16_t)(x + ((flip != 0U) ? w - 1 - p->lx : p->lx)), crabOnRock) - p->ly);
    int16_t r = (int16_t)(Surface((int16_t)(x + ((flip != 0U) ? w - 1 - p->rx : p->rx)), crabOnRock) - p->ry);

    *gap = (int16_t)((l > r) ? l - r : r - l);
    return (int16_t)(((l > r) ? l : r) + 1);        /* bam vao mat 1 pixel */
}

/* Dat cua: thu moi goc nghieng, lay dang ca 2 chan sat mat bo nhat.
 * Cang va mai khong tinh, nen khong bi doi ca con len khi cham suon doc */
static void PlaceCrab(uint8_t step)
{
    int16_t cx = (int16_t)(crabX + 19);
    int16_t best = 1000, gapA, gapB, y;
    uint8_t angle = 0U, flip = 0U, a, f;
    const CrabPose *pose;

    for (a = 0U; a < 4U; ++a)
    {
        for (f = 0U; f < 2U; ++f)
        {
            /* xet ca 2 nhip chan de goc khong nhay qua lai khi buoc */
            (void)CrabFit(&crabPose[a][0], cx, f, &gapA);
            (void)CrabFit(&crabPose[a][1], cx, f, &gapB);
            if (gapB > gapA) { gapA = gapB; }
            if (gapA < best) { best = gapA; angle = a; flip = f; }
        }
    }
    y = 0;
    if (crabOnRock == ROUTE_TOP)        /* than bam theo vien, nghieng theo suon */
    {
        int16_t d = (int16_t)(Surface((int16_t)(cx + 6), ROUTE_TOP) -
                              Surface((int16_t)(cx - 6), ROUTE_TOP));

        flip = (uint8_t)(d < 0);
        d = (int16_t)((Abs32(d) + 1) / 3);
        angle = (uint8_t)((d > 3) ? 3 : d);
    }
    pose = &crabPose[angle][step];
    if (crabOnRock == ROUTE_TOP)
    {
        y = (int16_t)((Surface((int16_t)(cx - 4), ROUTE_TOP) + 2 * Surface(cx, ROUTE_TOP) +
                       Surface((int16_t)(cx + 4), ROUTE_TOP)) / 4 + 3 - pose->ay);
    }
    else
    {
        y = CrabFit(pose, cx, flip, &gapA);
    }
    /* truot theo diem giua 2 chan (ay), vi moi dang anh cao mot khac */
    crabY = (crabOnRock != 0U) ? Glide(crabY, (int16_t)(y + pose->ay), 3) : (int16_t)(y + pose->ay);
    y = (int16_t)(crabY - pose->ay);
    Place(OBJ_CRAB, pose->sprite,
          (int16_t)(cx - ((flip != 0U) ? pose->sprite->w - 1 - pose->ax : pose->ax)),
          y, COLOR_CRAB);
    scene[OBJ_CRAB].flip = flip;
}

/* Cua chon diem den moi. Da chi leo duoc tu doc ben phai: dang o do ma di
 * sang trai thi trang qua da va di han xuong ben kia, khong dung tren da */
static void NewCrabGoal(void)
{
    if (crabX >= CRAB_MAX)
    {
        /* 50% di tren cat; 50% leo da, trong do 50% dinh va 50% giua */
        if (Random(2U) == 0U) { crabOnRock = ROUTE_SAND; }
        else { crabOnRock = RandomRoute(); }
        crabGoal = (int16_t)(CRAB_MIN + (int16_t)Random(CRAB_OFF_ROCK - CRAB_MIN));
    }
    else if (Random(2U) == 0U)
    {
        crabGoal = CRAB_MAX;                /* thinh thoang len doc de leo da */
    }
    else
    {
        crabGoal = (int16_t)(CRAB_MIN + (int16_t)Random((uint32_t)(CRAB_MAX - CRAB_MIN + 1)));
    }
}

/* Vi tri y de anh (khong meo) ha xuong toi khi diem thap nhat cham cat */
static int16_t RestY(const Sprite *s, int16_t x, uint8_t flip)
{
    int16_t best = (int16_t)TFT_HEIGHT;
    int16_t col, row;

    for (col = 0; col < s->w; ++col)
    {
        int16_t src = (flip != 0U) ? (int16_t)(s->w - 1 - col) : col;

        for (row = (int16_t)(s->h - 1); row >= 0; --row)
        {
            if ((s->bits[row * ((s->w + 7) / 8) + src / 8] & (0x80U >> (src % 8))) != 0U)
            {
                int16_t y = (int16_t)(Ground((int16_t)(x + col)) - row);
                if (y < best) { best = y; }
                break;
            }
        }
    }
    return (int16_t)(best + 1);
}

/* y de con cua nam ngua (anh lat doc) cham cat */
static int16_t BackY(const Sprite *s, int16_t x)
{
    int16_t best = (int16_t)TFT_HEIGHT;
    int16_t col, row;

    for (col = 0; col < s->w; ++col)
    {
        for (row = 0; row < s->h; ++row)
        {
            if ((s->bits[row * ((s->w + 7) / 8) + col / 8] & (0x80U >> (col % 8))) != 0U)
            {
                int16_t y = (int16_t)(Ground((int16_t)(x + col)) - (s->h - 1 - row) + 1);

                if (y < best) { best = y; }
                break;
            }
        }
    }
    return best;
}

/* Truot chan: lon xuong cat, nam ngua ngoe nguay 3 s roi bat day di tiep */
static void FallCrab(void)
{
    const Sprite *s = crabPose[0][(crabFall / 2U) % 2U].sprite;
    Object *o = &scene[OBJ_CRAB];
    int16_t x, y, rest;

    ++crabFall;
    if ((crabFall <= FALL_LAND) && (crabX > CRAB_MIN + 1)) { crabX = (int16_t)(crabX - 2); }   /* vang ra khoi da */
    x = (int16_t)(crabX + 1);
    rest = BackY(s, x);
    if (crabFall <= FALL_LAND)
    {
        fallY = (int16_t)(fallY + crabFall);                /* roi nhanh dan */
        if (fallY > rest) { fallY = rest; }
        y = fallY;
    }
    else if (crabFall <= FALL_UP)
    {
        y = rest;
        x = (int16_t)(x + (((crabFall / 3U) % 2U) != 0U ? 1 : -1));     /* lac lu */
    }
    else
    {
        /* lat lai, nay len mot cai */
        y = (int16_t)(RestY(s, x, 0U) - 2 * (int16_t)(FALL_END - crabFall));
    }
    Place(OBJ_CRAB, s, x, y, COLOR_CRAB);
    o->flip = 0U;
    o->vflip = (uint8_t)((crabFall >= 3U) && (crabFall <= FALL_UP));
    if (crabFall >= FALL_END)
    {
        crabFall = 0U;
        crabY = (int16_t)(y + crabPose[0][0].ay);
        PlaceCrab(0U);
    }
}

/* Den luot buoc chua: di thuong cu 'ticks' nhip 1 buoc, leo da thi thua hon */
static uint8_t StepDue(uint16_t *pace, uint16_t ticks, uint8_t climbing)
{
    *pace = (uint16_t)(*pace + ((climbing != 0U) ? CLIMB_PERCENT : 100U));
    if (*pace < ticks * 100U) { return 0U; }
    *pace = (uint16_t)(*pace - ticks * 100U);
    return 1U;
}

static void MoveCrab(void)
{
    if (crabFall != 0U) { FallCrab(); return; }

    if ((crabX == crabGoal) && (Random(40U) == 0U)) { NewCrabGoal(); }
    if ((crabX == crabGoal) || (StepDue(&crabPace, CRAB_TICKS, crabOnRock) == 0U)) { return; }

    crabX = (int16_t)(crabX + ((crabGoal > crabX) ? 1 : -1));
    if ((crabOnRock != 0U) && (crabX + 19 <= CRAB_FALL_CX) && (crabGoal < crabX))
    {
        crabOnRock = 0U;                    /* chi xay ra o suon trai */
        crabFall = 1U;
        fallY = scene[OBJ_CRAB].y;
        return;
    }
    PlaceCrab((uint8_t)((crabX / 3) % 2 != 0));
}

/* Anh sen sau khi xoay: 2 bo dem thay phien nhau, doi bo thi con tro anh doi
 * nen Render biet ma ve lai. [bo][0] = than, [bo][1] = vo */
static uint8_t rotBits[2][2][ROT_H * (ROT_W / 8)];
static const Sprite rotSprite[2][2] = {
    {{ROT_W, ROT_H, rotBits[0][0]}, {ROT_W, ROT_H, rotBits[0][1]}},
    {{ROT_W, ROT_H, rotBits[1][0]}, {ROT_W, ROT_H, rotBits[1][1]}},
};
static uint8_t rotBank;
static int8_t snailTurn;                    /* nac xoay co dau, moi nac 3 do */
static uint32_t rotKey;

/* Xoay anh src (lech ox cot so voi mep trai sen) quanh giua day sen */
static void Rotate(uint8_t *dst, const Sprite *src, int16_t ox, uint8_t flip, int8_t turn)
{
    int32_t c = cosQ[(turn < 0) ? -turn : turn];
    int32_t sn = (turn < 0) ? -sinQ[-turn] : sinQ[turn];
    int16_t x, y;

    memset(dst, 0, ROT_H * (ROT_W / 8));
    for (y = 0; y < ROT_H; ++y)
    {
        for (x = 0; x < ROT_W; ++x)
        {
            int32_t dx = x - ROT_PIVOT, dy = y - ROT_PIVOT;
            int32_t u = (dx * c + dy * sn + 128 + 64 * 256) / 256 - 64;
            int32_t v = (dy * c - dx * sn + 128 + 64 * 256) / 256 - 64;
            int32_t col = u + 7 - ox;           /* toa do trong anh goc */
            int32_t row = v + 9;

            if ((col < 0) || (col >= src->w) || (row < 0) || (row >= src->h)) { continue; }
            if (flip != 0U) { col = src->w - 1 - col; }
            if ((src->bits[row * ((src->w + 7) / 8) + col / 8] & (0x80U >> (col % 8))) != 0U)
            {
                dst[y * (ROT_W / 8) + x / 8] |= (uint8_t)(0x80U >> (x % 8));
            }
        }
    }
}

/* Dat oc len mat bo, nghieng than theo do doc; vo nam phia sau than */
static void PlaceSnail(const Sprite *body)
{
    int16_t left = (int16_t)(snailX + 2), right = (int16_t)(snailX + 11);
    uint8_t flip = (uint8_t)(snailDir < 0);
    uint8_t near = (uint8_t)((Surface(left, ROUTE_TOP) != Ground(left)) ||
                             (Surface(right, ROUTE_TOP) != Ground(right)));

    /* vua roi tang da (cac loi cao bang nhau nen doi khong bi nhay):
     * boc tham loi cho lan toi */
    if ((near == 0U) && (snailNearRock != 0U)) { snailOnRock = RandomRoute(); }
    snailNearRock = near;

    int16_t a = Surface(left, snailOnRock);
    int16_t b = Surface(right, snailOnRock);
    int16_t d = (int16_t)(b - a);
    int8_t want = 0;

    while ((want < (int8_t)TILT_MAX) && (Abs32(d) * cosQ[want] > 9 * sinQ[want])) { ++want; }
    if (d < 0) { want = (int8_t)-want; }
    if (snailTurn < want) { ++snailTurn; }              /* xoay tu tu */
    else if (snailTurn > want) { --snailTurn; }

    snailY = Glide(snailY, Surface((int16_t)(snailX + 7), snailOnRock), 2);

    uint32_t key = (uint32_t)(uintptr_t)body * 128U + (uint32_t)(snailTurn + 32) * 2U + flip;
    if (key != rotKey)
    {
        rotKey = key;
        rotBank ^= 1U;
        Rotate(rotBits[rotBank][0], body, 0, flip, snailTurn);
        Rotate(rotBits[rotBank][1], &shellSprite, (flip != 0U) ? 4 : 1, flip, snailTurn);
    }

    int16_t x = (int16_t)(snailX + 7 - ROT_PIVOT);
    int16_t y = (int16_t)(snailY + 1 - ROT_PIVOT);
    Place(OBJ_SNAIL_BODY, &rotSprite[rotBank][0], x, y, COLOR_SNAIL);
    Place(OBJ_SNAIL, &rotSprite[rotBank][1], x, y, COLOR_SHELL);
}

/* Cua vua den gan thi boc tham 1 lan; sen trung thi nam trong vo toi khi cua di xa */
static void CheckSnailScare(void)
{
    const Object *c = &scene[OBJ_CRAB];
    int32_t dx = Abs32((crabX + 19) - (snailX + 7));
    int32_t dy = Abs32((c->y + c->h / 2) - (snailY - 5));
    int32_t slack = (crabNear != 0U) ? 4 : 0;       /* tranh nhap nhay o ria vung */
    uint8_t near = (uint8_t)((dx <= SCARE_DX + slack) && (dy <= SCARE_DY + slack));

    if ((near != 0U) && (crabNear == 0U) && (Random(100U) < SCARE_PERCENT))
    {
        snailScared = 1U;
        scareTicks = SCARE_TICKS;
    }
    crabNear = near;
    if (scareTicks > 0U) { --scareTicks; }
    else if (near == 0U) { snailScared = 0U; }
}

/* Chu ky 20 s: rut vao vo 3 s, sau do tho dau bo qua bo lai, rau ngo nguay */
static void MoveSnail(void)
{
    uint32_t cycle = frame % 400U;

    CheckSnailScare();
    if ((cycle >= 340U) || (snailScared != 0U))
    {
        PlaceSnail(&snailHidSprite);
        return;
    }
    if (StepDue(&snailPace, SNAIL_TICKS, (uint8_t)((snailNearRock != 0U) &&
                (snailOnRock != ROUTE_SAND))) != 0U)
    {
        if (snailX >= WALK_R - (int16_t)snailASprite.w) { snailDir = -1; }
        if (snailX <= WALK_L) { snailDir = 1; }
        snailX = (int16_t)(snailX + snailDir);
    }
    PlaceSnail((((frame / 8U) % 2U) != 0U) ? &snailBSprite : &snailASprite);
}


/* Mau cua 1 diem tren ca chinh, theo toa do trong anh goc */
static uint16_t FishColor(int16_t col, int16_t row, uint16_t body)
{
    if ((row < FISH_FIN_ROWS) || (row >= (int16_t)fishSprite.h - FISH_FIN_ROWS) ||
        (col >= FISH_TAIL_START))
    {
        return COLOR_FISH_TAIL;
    }
    return (col < FISH_HEAD_END) ? COLOR_FISH_HEAD : body;
}

static void SetPixel(uint8_t *line, int16_t i, uint16_t color)
{
    line[2 * i] = (uint8_t)(color >> 8);
    line[2 * i + 1] = (uint8_t)color;
}

/* Mau nuoc theo dong: tron dan tu mau mat xuong mau day */
static uint16_t Water(int16_t y)
{
    uint32_t rgb = 0U;
    uint8_t shift;

    for (shift = 0U; shift <= 16U; shift = (uint8_t)(shift + 8U))
    {
        int32_t top = (int32_t)((WATER_TOP >> shift) & 0xFFU);
        int32_t bot = (int32_t)((WATER_BOT >> shift) & 0xFFU);

        rgb |= (uint32_t)(top + (bot - top) * y / ((int32_t)TFT_HEIGHT - 1)) << shift;
    }
    return (uint16_t)(((rgb >> 8) & 0xF800U) | ((rgb >> 5) & 0x07E0U) | ((rgb >> 3) & 0x001FU));
}

/* Lop nen cua 1 dong: nuoc o tren; cat co vien sang va hat lam tam */
static void DrawBackground(uint8_t *line, int16_t x0, int16_t x1, int16_t y)
{
    int16_t x;
#if (WATER_TOP == 0UL) && (WATER_BOT == 0UL)
    /* nuoc den tuyen: xoa ca dong mot lan, chi dong co cat moi tinh tung diem */
    memset(line, 0, 2U * (size_t)(x1 - x0));
    if (y < SAND_TOP) { return; }
#endif
    uint16_t water = Water(y);
    /* hat cat: (x*7 + y*13 + x*y) % 19, cong don theo cot thay vi chia */
    uint16_t dot = (uint16_t)((x0 * 7 + y * 13 + x0 * y) % 19);
    uint16_t step = (uint16_t)((7 + y) % 19);

    for (x = x0; x < x1; ++x)
    {
        uint16_t color = water;

        if (y >= SAND_TOP)                  /* phia tren khong co cat */
        {
            int16_t depth = (int16_t)(y - Ground(x));

            if (depth >= 0)
            {
                /* doan doc: keo vien xuong toi cot ben canh cho lien mach */
                if ((depth < 2) || (y <= Ground((int16_t)(x - 1))) || (y <= Ground((int16_t)(x + 1))))
                { color = COLOR_SAND_LIGHT; }
                else if (dot == 0U) { color = COLOR_SAND_DOT; }
                else { color = COLOR_SAND; }
            }
        }
        SetPixel(line, (int16_t)(x - x0), color);
        dot = (uint16_t)(dot + step);
        if (dot >= 19U) { dot = (uint16_t)(dot - 19U); }
    }
}

/* Phan du theo chieu doc khi vat uon song */
static int16_t Margin(const Object *o)
{
    return (o->wave != 0U) ? (int16_t)(o->h / 8) : 0;
}

/* Cot anh goc va do lech song cua tung cot ca: tinh san 1 lan moi khung,
 * khong phai chia/nhan lai cho tung pixel khi ca phong to */
static uint8_t fishSrc[TFT_WIDTH + 8U];
static int8_t fishOff[TFT_WIDTH + 8U];

/* Khung bao tren man hinh cua 1 vat (gom phan du khi uon, nghieng, xoay) */
static void Bounds(const Object *o, int16_t *x0, int16_t *y0, int16_t *x1, int16_t *y1)
{
    int16_t m = Margin(o);

    if (o->angle == 0U)
    {
        *x0 = (int16_t)(o->x - 3);
        *y0 = (int16_t)(o->y - m);
        *x1 = (int16_t)(o->x + o->w + 3);
        *y1 = (int16_t)(o->y + o->h + m);
    }
    else
    {
        int16_t hw = (int16_t)(HalfW(o->w, o->h, o->angle) + m + 1);
        int16_t hh = (int16_t)(HalfH(o->w, o->h, o->angle) + m + 1);

        *x0 = (int16_t)(o->x + o->w / 2 - hw);
        *y0 = (int16_t)(o->y + o->h / 2 - hh);
        *x1 = (int16_t)(o->x + o->w / 2 + hw + 1);
        *y1 = (int16_t)(o->y + o->h / 2 + hh + 1);
    }
}

/* Chia lam tron xuong (b > 0) */
static int32_t FloorDiv(int32_t a, int32_t b)
{
    return (a >= 0) ? (a / b) : -((-a + b - 1) / b);
}

/* Thu hep [*first, *last) sao cho lo <= base + k*step < hi */
static void Narrow(int32_t base, int32_t step, int32_t lo, int32_t hi,
                   int32_t *first, int32_t *last)
{
    int32_t a, b;

    if (step == 0)
    {
        if ((base < lo) || (base >= hi)) { *last = *first; }
        return;
    }
    if (step < 0)                   /* lat dau de buoc luon duong */
    {
        int32_t t = lo;
        base = -base;
        step = -step;
        lo = 1 - hi;
        hi = 1 - t;
    }
    a = FloorDiv(lo - base + step - 1, step);
    b = FloorDiv(hi - 1 - base, step) + 1;
    if (a > *first) { *first = a; }
    if (b < *last) { *last = b; }
}

/* Doan [*xa, *xb) tren dong y co the co diem cua ca dang cui; 0 = khong co */
static uint8_t TiltSpan(const Object *o, int16_t y, int16_t *xa, int16_t *xb)
{
    int16_t cx = (int16_t)(o->x + o->w / 2);
    int16_t dy = (int16_t)(y - (o->y + o->h / 2));
    int32_t c = cosQ[o->angle];
    int32_t sn = (o->flip != 0U) ? sinQ[o->angle] : -sinQ[o->angle];
    int16_t m = (int16_t)(o->h / 12 + 1);                   /* than con uon song */
    int32_t first = -1000, last = 1000;

    Narrow(dy * sn + 128, c, -(o->w / 2) * 256, (o->w - o->w / 2) * 256, &first, &last);
    Narrow(dy * c + 128, -sn, -(o->h / 2 + m) * 256, (o->h - o->h / 2 + m) * 256,
           &first, &last);
    if (first >= last) { return 0U; }
    *xa = (int16_t)(cx + first);
    *xb = (int16_t)(cx + last);
    return 1U;
}

/* 1 dong cua ca dang cui: voi moi diem tren man, xoay nguoc ve khung ca */
static void DrawTiltedRow(uint8_t *line, const Object *o, int16_t x0, int16_t x1, int16_t y)
{
    const Sprite *s = o->sprite;
    int16_t cx = (int16_t)(o->x + o->w / 2);
    int16_t dy = (int16_t)(y - (o->y + o->h / 2));
    int32_t c = cosQ[o->angle];
    int32_t sn = (o->flip != 0U) ? sinQ[o->angle] : -sinQ[o->angle];
    int32_t scaleY = (((int32_t)s->h << 16) + o->h - 1) / o->h;    /* thay cho chia */
    int32_t u, v;
    int16_t x, xa, xb;

    if (TiltSpan(o, y, &xa, &xb) == 0U) { return; }
    if (xa < x0) { xa = x0; }
    if (xb > x1) { xb = x1; }
    u = (xa - cx) * c + dy * sn + 128;              /* toa do 8.8, cong dan theo cot */
    v = -(xa - cx) * sn + dy * c + 128;

    /* giu moi gia tri dung trong vong lap o bien cuc bo: ghi qua con tro byte
     * khien trinh bien dich phai doc lai o->..., s->... sau tung diem anh */
    const uint8_t *bits = s->bits;
    int32_t stride = (s->w + 7) / 8;
    int32_t h = o->h;
    uint32_t widthQ = (uint32_t)o->w << 8;
    uint16_t body = o->color;
    uint8_t *p = &line[2 * (xa - x0)];

    u += (int32_t)(o->w / 2) << 8;                  /* goc ve mep trai khung ca */
    v += (int32_t)(o->h / 2) << 8;

    for (x = xa; x < xb; ++x, u += c, v -= sn, p += 2)
    {
        if ((uint32_t)u >= widthQ) { continue; }    /* gom ca truong hop am */

        int32_t col = u >> 8;
        int32_t r = (v >> 8) - fishOff[col];
        if ((uint32_t)r >= (uint32_t)h) { continue; }

        r = (r * scaleY) >> 16;
        int32_t src = fishSrc[col];
        if ((bits[r * stride + (src >> 3)] & (0x80U >> (src & 7))) != 0U)
        {
            uint16_t color = FishColor((int16_t)src, (int16_t)r, body);
            p[0] = (uint8_t)(color >> 8);
            p[1] = (uint8_t)color;
        }
    }
}

static void PrepareFish(void)
{
    const Object *o = &scene[OBJ_FISH];
    int16_t col;

    if (o->sprite == NULL) { return; }
    for (col = 0; col < o->w; ++col)
    {
        int16_t src = (int16_t)(col * o->sprite->w / o->w);
        if (o->flip != 0U) { src = (int16_t)(o->sprite->w - 1 - src); }
        fishSrc[col] = (uint8_t)src;
        fishOff[col] = (o->wave == 0U) ? 0 :
            (int8_t)((int32_t)sine[(src / 3 + 32 - o->wave) & 15] *
                     (o->h / 12) * (src + 16) / (64 * 63));
    }
}

/* O vuong size x size mau trang, chi ve phan nam trong dong y, cot [x0, x1) */
static void DrawSpark(uint8_t *line, int16_t x0, int16_t x1, int16_t y,
                      int16_t px, int16_t py, int16_t size)
{
    int16_t x;

    if ((y < py) || (y >= py + size)) { return; }
    for (x = px; x < px + size; ++x)
    {
        if ((x >= x0) && (x < x1)) { SetPixel(line, (int16_t)(x - x0), COLOR_WHITE); }
    }
}

/* Phao hoa lap lanh: loe sang, 8 tia bung ra, nhap nhay roi roi xuong */
static void DrawBursts(uint8_t *line, int16_t x0, int16_t x1, int16_t y)
{
    static const int8_t dirX[8] = {64, 45, 0, -45, -64, -45, 0, 45};
    static const int8_t dirY[8] = {0, 45, 64, 45, 0, -45, -64, -45};
    uint8_t n, k;

    for (n = 0U; n < MAX_BURSTS; ++n)
    {
        const Burst *b = &burst[n];
        int16_t a = b->age;
        int16_t left = (int16_t)(BURST_TICKS - a);
        int16_t r, fall;

        if (left <= 0) { continue; }
        /* ban kinh bung nhanh roi cham dan, toi da 6 px */
        r = (int16_t)((12 - 10 * left * left / (int16_t)(BURST_TICKS * BURST_TICKS)) / 2);
        fall = (int16_t)(a * a / 16);               /* roi toi da 1 px */

        if (a < 2)                                  /* loe sang luc moi no */
        {
            DrawSpark(line, x0, x1, y, (int16_t)(b->x - 1 - a), (int16_t)(b->y - 1 - a),
                      (int16_t)(2 + a));
        }
        for (k = 0U; k < 8U; ++k)
        {
            if ((a > 2) && (((a + k) & 1) != 0)) { continue; }      /* nhap nhay */
            DrawSpark(line, x0, x1, y, (int16_t)(b->x + dirX[k] * r / 64),
                      (int16_t)(b->y + dirY[k] * r / 64 + fall),
                      1);
        }
    }
}

/* 1 dong cua ca chinh nam ngang. Khi phong to, nhieu cot man hinh cung lay 1 cot
 * anh (cung do lech song) nen chi tinh 1 lan roi to ca doan */
static void DrawFishRow(uint8_t *line, const Object *o, int16_t x0, int16_t x1, int16_t row)
{
    const Sprite *s = o->sprite;
    int32_t scaleY = (((int32_t)s->h << 16) + o->h - 1) / o->h;    /* thay cho chia */
    int16_t col = (int16_t)(x0 - o->x);
    int16_t last = (int16_t)(x1 - o->x);
    int16_t end;

    if (col < 0) { col = 0; }
    if (last > o->w) { last = o->w; }

    for (; col < last; col = end)
    {
        uint8_t src = fishSrc[col];
        int16_t r = (int16_t)(row - fishOff[col]);

        end = (int16_t)(col + 1);
        while ((end < last) && (fishSrc[end] == src)) { ++end; }

        if ((r < 0) || (r >= o->h)) { continue; }
        r = (int16_t)((r * scaleY) >> 16);
        if ((s->bits[r * ((s->w + 7) / 8) + src / 8] & (0x80U >> (src % 8))) == 0U) { continue; }

        uint16_t color = FishColor(src, r, o->color);
        uint8_t *p = &line[2 * (o->x + col - x0)];
        uint8_t *stop = &line[2 * (o->x + end - x0)];
        uint8_t hi = (uint8_t)(color >> 8);
        uint8_t lo = (uint8_t)color;

        while (p < stop) { *p++ = hi; *p++ = lo; }
    }
}

/* Ghep 1 dong anh cua tat ca vat the roi moi gui: moi pixel chi ghi 1 lan */
static void DrawRect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    static uint8_t line[2U * TFT_WIDTH];
    int16_t y, col, row, px, lean;
    uint8_t i;

    /* chi ve trong VIEW_L..VIEW_R; ngoai khoang nay giu nguyen mau den
     * (main.c da to den ca man truoc Aquarium_Init) */
    if (x0 < VIEW_L) { x0 = VIEW_L; }
    if (y0 < 0) { y0 = 0; }
    if (x1 > VIEW_R) { x1 = VIEW_R; }
    if (y1 > (int16_t)TFT_HEIGHT) { y1 = TFT_HEIGHT; }
    if ((x0 >= x1) || (y0 >= y1)) { return; }

    ST7735_BeginWindow((uint16_t)x0, (uint16_t)y0, (uint16_t)(x1 - x0), (uint16_t)(y1 - y0));
    for (y = y0; y < y1; ++y)
    {
        DrawBackground(line, x0, x1, y);

        for (i = 0U; i < OBJ_COUNT; ++i)
        {
            const Object *o = &scene[i];
            const Sprite *s = o->sprite;

            if (s == NULL) { continue; }
            if (o->angle != 0U)
            {
                DrawTiltedRow(line, o, x0, x1, y);
                continue;
            }
            row = (int16_t)(y - o->y);
            if ((row < -Margin(o)) || (row >= o->h + Margin(o))) { continue; }
            if (i == OBJ_FISH)
            {
                DrawFishRow(line, o, x0, x1, row);
                continue;
            }
            lean = (int16_t)(o->sway * (o->h - 1 - row) / o->h);
            /* chan sua (tu dong 18 tro xuong) lac ngang +-2 px */
            if ((s == &jellySprite) && (row >= 18))
            {
                lean = (int16_t)(lean + sine[(row / 2 + 16 - o->wave) & 15] * 2 / 64);
            }

            /* duong xi: gon song nhe chay tu goc len ngon */
            if (s == &fernSprite)
            {
                lean = (int16_t)(sine[(row / 4 + 16 - o->wave) & 15] * (o->h - row) * 2 / (o->h * 48));
            }

            /* chi duyet cac cot nam trong vung dang ve */
            int16_t first = (int16_t)(x0 - o->x - lean);
            int16_t last = (int16_t)(x1 - o->x - lean);
            if (first < 0) { first = 0; }
            if (last > o->w) { last = o->w; }

            for (col = first; col < last; ++col)
            {
                int16_t src, r = row;

                {                               /* vat khac ca chinh */
                    src = (o->flip != 0U) ? (int16_t)(s->w - 1 - col) : col;
                    if ((o->wave != 0U) && (s != &jellySprite) && (s != &fernSprite))
                    {
                        int32_t off = (int32_t)sine[(src / 3 + 32 - o->wave) & 15] *
                                      (o->h / 12) * (src + 16) / (64 * 63);
                        r = (int16_t)(r - off);
                    }
                }
                if ((r < 0) || (r >= o->h)) { continue; }
                if (o->h != s->h) { r = (int16_t)(r * s->h / o->h); }
                if (o->vflip != 0U) { r = (int16_t)(s->h - 1 - r); }

                px = (int16_t)(o->x + col + lean);
                if (((s->bits[r * ((s->w + 7) / 8) + src / 8] & (0x80U >> (src % 8))) != 0U))
                {
                    uint16_t color = o->color;

                    /* mat trang cua ca nho: o 2x2 o dong 2-3 (con A cot 5-6, con B cot 3-4) */
                    if ((i >= OBJ_MINI) && (i < OBJ_MINI + MINI_FISH) && ((r == 2) || (r == 3)))
                    {
                        int16_t eye = (i == OBJ_MINI) ? 5 : 3;
                        if ((src == eye) || (src == eye + 1)) { color = COLOR_WHITE; }
                    }
                    SetPixel(line, (int16_t)(px - x0), color);
                }
            }
        }
        DrawBursts(line, x0, x1, y);
        ST7735_WriteLine(line, (uint16_t)(2 * (x1 - x0)));
    }
    ST7735_EndWindow();
}

typedef struct { int16_t x0, y0, x1, y1; } Rect;

static Rect rects[2 * OBJ_COUNT + MAX_BURSTS];
static uint8_t rectCount;

static int32_t Area(const Rect *r)
{
    return (int32_t)(r->x1 - r->x0) * (r->y1 - r->y0);
}

/* Them vung can ve; gop voi vung cu neu gop lai khong ton hon ve rieng */
static void AddRect(const Object *o)
{
    Rect n;
    uint8_t i = 0U;

    if (o->sprite == NULL) { return; }
    Bounds(o, &n.x0, &n.y0, &n.x1, &n.y1);
    if (n.x0 < 0) { n.x0 = 0; }
    if (n.y0 < 0) { n.y0 = 0; }
    if (n.x1 > (int16_t)TFT_WIDTH) { n.x1 = TFT_WIDTH; }
    if (n.y1 > (int16_t)TFT_HEIGHT) { n.y1 = TFT_HEIGHT; }
    if ((n.x0 >= n.x1) || (n.y0 >= n.y1)) { return; }

    while (i < rectCount)
    {
        Rect u = rects[i];

        if (n.x0 < u.x0) { u.x0 = n.x0; }
        if (n.y0 < u.y0) { u.y0 = n.y0; }
        if (n.x1 > u.x1) { u.x1 = n.x1; }
        if (n.y1 > u.y1) { u.y1 = n.y1; }
        if (Area(&u) <= Area(&n) + Area(&rects[i]))
        {
            n = u;                          /* gop roi xet lai tu dau */
            rects[i] = rects[--rectCount];
            i = 0U;
        }
        else
        {
            ++i;
        }
    }
    rects[rectCount++] = n;
}

/* Vung phu het tia cua 1 qua phao hoa, ke ca luc roi xuong */
static void AddBurstRect(const Burst *b)
{
    Object box = {0};

    box.sprite = &bubbleSprite;             /* chi can khac NULL */
    box.x = (int16_t)(b->x - 9);
    box.y = (int16_t)(b->y - 9);
    box.w = 20U;
    box.h = 28U;
    AddRect(&box);
}

#define BAND_ROWS  8

/* Noi rong [*x0, *x1) de phu ca (cu hoac moi) tren dong y */
static void CoverRow(const Object *o, int16_t y, int16_t *x0, int16_t *x1)
{
    int16_t a, b, c, d;

    if (o->sprite == NULL) { return; }
    Bounds(o, &a, &b, &c, &d);
    if ((y < b) || (y >= d)) { return; }
    if ((o->angle != 0U) && (TiltSpan(o, y, &a, &c) == 0U)) { return; }
    if (a < *x0) { *x0 = a; }
    if (c > *x1) { *x1 = c; }
}

/* Ca dang cui nam cheo nen khung chu nhat bao quanh phan lon la trong:
 * gui tung dai hep theo dung than ca, do ton SPI va CPU hon */
static void DrawTiltedFish(const Object *old, const Object *now)
{
    int16_t top, y;

    for (top = 0; top < (int16_t)TFT_HEIGHT; top = (int16_t)(top + BAND_ROWS))
    {
        int16_t x0 = TFT_WIDTH, x1 = 0;

        for (y = top; y < top + BAND_ROWS; ++y)
        {
            CoverRow(old, y, &x0, &x1);
            CoverRow(now, y, &x0, &x1);
        }
        DrawRect(x0, top, x1, (int16_t)(top + BAND_ROWS));     /* rong <= 0 thi bo qua */
    }
}

/* Ca boi ngang qua thi bong bong bi cuon theo huong boi */
static void DragBubble(uint8_t i, const Object *fish, int32_t vx, int32_t vy)
{
    const Object *b = &scene[OBJ_BUBBLE + i];

    if ((fish->sprite != NULL) &&
        (b->x + 4 >= fish->x) && (b->x < fish->x + fish->w) &&
        (b->y + 4 >= fish->y) && (b->y < fish->y + fish->h))
    {
        bubbleVx[i] = vx;
        bubbleVy[i] = vy;
    }
}

static void MoveBubbles(uint32_t now)
{
    /* ca chinh chi cuon bong khi dang boi choi, khong an */
    uint8_t idle = (uint8_t)((squeezed == 0U) && (target < 0) && (tilt == 0U) &&
                             ((now - lastBite) >= CHEW_MS));
    uint8_t i, k;

    for (i = 0U; i < MAX_BUBBLES; ++i)
    {
        Object *b = &scene[OBJ_BUBBLE + i];
        int16_t floor;

        if (b->sprite == NULL) { continue; }
        if (idle != 0U) { DragBubble(i, &scene[OBJ_FISH], fishVx, fishVy); }
        for (k = 0U; k < MINI_FISH; ++k)
        {
            if (mini[k].busy == 0U) { DragBubble(i, &scene[OBJ_MINI + k], mini[k].vx, mini[k].vy); }
        }

        bubbleX[i] += bubbleVx[i];
        bubbleY[i] += bubbleVy[i] - BUBBLE_RISE;
        bubbleVx[i] = bubbleVx[i] * 15 / 16;        /* roi ca thi cham dan */
        bubbleVy[i] = bubbleVy[i] * 15 / 16;
        if (Random(12U) == 0U) { bubbleX[i] += ((int32_t)Random(3U) - 1) * FP; }

        if (bubbleX[i] < (int32_t)VIEW_L * FP) { bubbleX[i] = (int32_t)VIEW_L * FP; }
        if (bubbleX[i] > (int32_t)(VIEW_R - 5) * FP) { bubbleX[i] = (int32_t)(VIEW_R - 5) * FP; }
        b->x = (int16_t)(bubbleX[i] / FP);
        floor = (int16_t)(Ground(b->x) - 5);        /* khong bi day xuong cat */
        if (bubbleY[i] > (int32_t)floor * FP) { bubbleY[i] = (int32_t)floor * FP; }
        b->y = (int16_t)(bubbleY[i] / FP);
        if (bubbleY[i] < 0) { b->sprite = NULL; }
    }
}

void Aquarium_Init(void)
{
    uint8_t i;

    BuildTables();
    for (i = 0U; i < OBJ_COUNT; ++i)
    {
        scene[i].sprite = NULL;
        scene[i].flip = 0U;
        scene[i].sway = 0;
        scene[i].wave = 0U;
        scene[i].angle = 0U;
        scene[i].vflip = 0U;
        shown[i] = scene[i];
    }
    for (i = 0U; i < MAX_BURSTS; ++i) { burst[i].age = BURST_TICKS + 1U; }
    Place(OBJ_ROCK, &rockSprite, ROCK_X, ROCK_Y, COLOR_ROCK);
    Place(OBJ_ROCK_LINE, &rockLineSprite, ROCK_X, ROCK_Y, COLOR_ROCK_LINE);
    Place(OBJ_GRASS_M, &grassMSprite, 40, 95, COLOR_GRASS);
    Place(OBJ_GRASS_R, &grassRSprite, 132, 79, COLOR_GRASS);
    Place(OBJ_FERN, &fernSprite, 25, 80, COLOR_FERN);
    snailX = 13;
    snailDir = 1;
    snailY = Ground(20);
    snailOnRock = RandomRoute();
    snailTurn = 0;
    rotKey = 0U;
    snailNearRock = 0U;
    crabNear = snailScared = scareTicks = 0U;
    PlaceSnail(&snailASprite);
    jellyX = jellyGoal = 116;
    crabX = crabGoal = 60;
    crabOnRock = 0U;
    crabFall = 0U;
    crabPace = snailPace = 0U;
    PlaceCrab(0U);

    for (i = 0U; i < MINI_FISH; ++i)
    {
        mini[i].x = (int32_t)(20U + i * 100U) * FP;
        mini[i].y = (int32_t)(15U + i * 45U) * FP;
        mini[i].vx = mini[i].vy = 0;
        mini[i].busy = 0U;
        MiniGoal(&mini[i]);
    }

    for (i = 0U; i < EATERS; ++i) { craveAt[i] = HAL_GetTick() + CRAVE_MS + i * 700U; }
    for (i = 0U; i < MINI_FISH; ++i) { dotAt[i] = HAL_GetTick(); }
    level = eaten = squeezed = 0U;
    curW = fishW[0];
    curH = fishH[0];
    fishX = 60 * FP;
    fishY = 30 * FP;
    fishVx = fishVy = 0;
    tilt = popTick = popAngle = fromAngle = 0U;
    turnAt = HAL_GetTick();
    pendingDrops = 0U;
    target = -1;
    lastTick = lastAction = HAL_GetTick();
    lastBite = lastTick - DIGEST_MS;
    NewGoal(lastTick);
    dirty = 1U;
}

/* Goi trong ngat: chi tang bien dem */
void Aquarium_DropFood(void)
{
    if (pendingDrops < 3U) { ++pendingDrops; }
}

void Aquarium_Update(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t i, drops;
    int16_t jellyY;

    if ((now - lastTick) < TICK_MS) { return; }
    lastTick = now;
    ++frame;

    __disable_irq();
    drops = pendingDrops;
    pendingDrops = 0U;
    __enable_irq();

    if (squeezed != 0U)
    {
        lastAction = now;           /* dang bi ep thi khong tha moi */
    }
    else if (drops != 0U)
    {
        rng ^= now;                  /* thoi diem go lam chuyen dong kho doan */
        if (rng == 0U) { rng = 1U; }
        lastAction = now;
        AddFood((uint8_t)(2U + Random(3U)));
    }
    else if ((now - lastAction) >= 30000U)
    {
        uint8_t left = 0U;

        lastAction = now;
        for (i = 0U; i < MAX_FOOD; ++i)
        {
            if (scene[OBJ_FOOD + i].sprite != NULL) { ++left; }
        }
        if (left < 4U) { AddFood(2U); }     /* day con nhieu moi thi thoi */
    }

    for (i = 0U; i < MAX_FOOD; ++i)
    {
        Object *f = &scene[OBJ_FOOD + i];
        if (f->sprite != NULL)
        {
            int16_t rest = (int16_t)(Ground(f->x) - f->h + 1);

            if (f->y < rest)                                /* con dang roi */
            {
                foodY[i] += 154;                            /* 12 px/s */
                f->y = (int16_t)(foodY[i] / FP);
                if (f->y > rest) { f->y = rest; }
            }
        }
    }

    MoveBubbles(now);
    if (Random(BUBBLE_CHANCE) == 0U)
    {
        /* chi noi len tu ngon duong xi va hai bui co */
        static const uint8_t spotX[3] = {29U, 47U, 141U};
        static const uint8_t spotY[3] = {77U, 92U, 78U};
        uint32_t k = Random(3U);

        AddBubble((int16_t)spotX[k], (int16_t)spotY[k], 1U);
    }

    /* hai bui co dung dua cham, lech nhip nhau */
    if ((frame % 16U) == 0U)
    {
        static const int8_t wave[4] = {0, 1, 0, -1};
        uint32_t step = frame / 16U;
        scene[OBJ_GRASS_M].sway = (int8_t)(2 * wave[step % 4U]);
        scene[OBJ_GRASS_R].sway = (int8_t)(2 * wave[(step + 2U) % 4U]);
    }
    /* duong xi doi pha moi 200 ms, mot chu ky 3,2 s */
    scene[OBJ_FERN].wave = (uint8_t)(1U + (frame / 4U) % 16U);

    MoveTexts();
    MoveBursts();
    MoveSnail();
    MoveMiniFish();

    /* sua len xuong rat cham */
    jellyY = (int16_t)((frame / 8U) % 60U);
    if (jellyY >= 30) { jellyY = (int16_t)(60 - jellyY); }
    /* sua troi ngang: toi dich thi nghi mot luc roi chon dich moi */
    if ((jellyX == jellyGoal) && (Random(60U) == 0U))
    {
        jellyGoal = (int16_t)(VIEW_L + (int16_t)Random(VIEW_W - 28U));
    }
    if (((frame % 4U) == 0U) && (jellyX != jellyGoal))      /* 5 px/s */
    {
        jellyX = (int16_t)(jellyX + ((jellyGoal > jellyX) ? 1 : -1));
    }
    Place(OBJ_JELLY, &jellySprite, jellyX, (int16_t)(12 + jellyY), COLOR_JELLY);

    MoveCrab();                 /* cua bo tren cat va da, thinh thoang nga */

    if (squeezed != 0U)
    {
        Squeeze(now);
    }
    else
    {
        /* chua tran be ma ngung an thi tieu hoa, GrowStep se thu nho dan */
        if ((now - lastBite) >= DIGEST_MS)
        {
            level = 0U;
            eaten = 0U;
        }
        MoveFish(now);
        CheckEating();
        FishEatBubble();
    }

    /* dang nhai thi mieng doi qua lai moi 200 ms; than uon moi 100 ms */
    scene[OBJ_FISH].sprite = (((now - lastBite) < CHEW_MS) && ((frame & 4U) != 0U))
                             ? &fishChewSprite : &fishSprite;
    scene[OBJ_JELLY].wave = (uint8_t)(1U + (frame / 4U) % 16U);   /* doi moi 200 ms */
    scene[OBJ_FISH].wave = (uint8_t)(1U + (frame / 2U) % 16U);

    dirty = 1U;
}

void Aquarium_Render(void)
{
    static uint8_t first = 1U;
    uint8_t i;
    uint8_t tiltedDraw = 0U;
    Object oldFish;

    if (dirty == 0U) { return; }
    dirty = 0U;

    PrepareFish();
    rectCount = 0U;

    if (first != 0U)
    {
        first = 0U;
        DrawRect(0, 0, TFT_WIDTH, TFT_HEIGHT);
    }

    for (i = 0U; i < OBJ_COUNT; ++i)
    {
        const Object *n = &scene[i];
        Object *o = &shown[i];

        /* dung yen thi khong ve lai */
        if ((n->sprite == o->sprite) && ((n->sprite == NULL) ||
            ((n->x == o->x) && (n->y == o->y) && (n->flip == o->flip) && (n->sway == o->sway) &&
             (n->w == o->w) && (n->h == o->h) && (n->wave == o->wave) && (n->color == o->color) && (n->angle == o->angle) && (n->vflip == o->vflip))))
        {
            continue;
        }
        if ((i == OBJ_FISH) && ((n->angle != 0U) || (o->angle != 0U)))
        {
            oldFish = *o;            /* ve rieng theo dai, xem DrawTiltedFish */
            tiltedDraw = 1U;
        }
        else
        {
            AddRect(o);              /* cho cu (ghep nen de xoa) */
            AddRect(n);              /* cho moi */
        }
        *o = *n;
    }

    for (i = 0U; i < MAX_BURSTS; ++i)
    {
        if (burst[i].age <= BURST_TICKS) { AddBurstRect(&burst[i]); }
    }

    for (i = 0U; i < rectCount; ++i)
    {
        DrawRect(rects[i].x0, rects[i].y0, rects[i].x1, rects[i].y1);
    }
    if (tiltedDraw != 0U) { DrawTiltedFish(&oldFish, &scene[OBJ_FISH]); }
}
