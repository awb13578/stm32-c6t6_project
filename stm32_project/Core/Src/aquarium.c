#include "aquarium.h"
#include "main.h"
#include "st7735_mini.h"
#include <stddef.h>

#define TICK_MS        50U
#define MAX_FOOD       8U
#define MAX_BUBBLES    6U
#define FOOD_PER_LEVEL 5U           /* an 5 hat thi lon them 1 nac */
#define CHEW_MS        900U         /* thoi gian nhai sau moi hat */
#define SQUEEZE_MS     5000U        /* thoi gian bi ep */
#define DIGEST_MS      8000U        /* khong an them trong 8 s thi ve co cu */
#define SQUEEZE_W      156
#define SQUEEZE_H      70
#define SWELL_TICKS    5U           /* phinh luc tran be: 0,25 s */
#define SHRINK_TICKS   20U          /* thu nho: 1 s */
#define ANIM_TICKS     ((squeezed == FISH_SWELL) ? SWELL_TICKS : SHRINK_TICKS)

enum { FISH_NORMAL, FISH_SWELL, FISH_SQUEEZE, FISH_SHRINK };
#define FP             256          /* toa do 8.8: 256 = 1 pixel */

#define COLOR_PINK     0xFB56U
#define COLOR_PURPLE   0xC41FU
#define COLOR_AQUA     0x3F1AU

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
    int8_t sway;                    /* do nghieng phan ngon (cay, san ho) */
} Object;

enum
{
    OBJ_WEED_L, OBJ_WEED_R, OBJ_CORAL, OBJ_CRAB, OBJ_JELLY,
    OBJ_FISH,
    OBJ_FOOD,
    OBJ_BUBBLE = OBJ_FOOD + MAX_FOOD,
    OBJ_COUNT = OBJ_BUBBLE + MAX_BUBBLES
};

static const uint8_t fishSpriteBits[] = {
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x80U, 0x00U, 0x00U,
    0x00U, 0x01U, 0x01U, 0xC0U, 0x21U, 0x08U, 0x00U, 0x03U, 0x03U, 0x80U,
    0x73U, 0x9CU, 0x10U, 0x07U, 0x07U, 0x00U, 0x39U, 0xCEU, 0x38U, 0x06U,
    0x1CU, 0x1CU, 0x18U, 0xC6U, 0x1CU, 0x0CU, 0x38U, 0x3EU, 0x0CU, 0x63U,
    0x0EU, 0x1CU, 0x70U, 0x63U, 0x0CU, 0x63U, 0x07U, 0x38U, 0x20U, 0x63U,
    0x0CU, 0x63U, 0x03U, 0x90U, 0x70U, 0x63U, 0x0CU, 0x63U, 0x07U, 0x38U,
    0x38U, 0x3EU, 0x0CU, 0x63U, 0x0EU, 0x1CU, 0x1CU, 0x1CU, 0x18U, 0xC6U,
    0x1CU, 0x0CU, 0x07U, 0x00U, 0x39U, 0xCEU, 0x38U, 0x06U, 0x03U, 0x80U,
    0x73U, 0x9CU, 0x10U, 0x07U, 0x01U, 0xC0U, 0x21U, 0x08U, 0x00U, 0x03U,
    0x00U, 0x80U, 0x00U, 0x00U, 0x00U, 0x01U,
};
static const Sprite fishSprite = {48U, 16U, fishSpriteBits};
static const uint8_t fishChewSpriteBits[] = {
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x01U, 0x20U, 0x00U, 0x21U, 0x08U, 0x00U, 0x03U, 0x70U, 0x00U,
    0x73U, 0x9CU, 0x10U, 0x07U, 0x38U, 0x00U, 0x39U, 0xCEU, 0x38U, 0x06U,
    0x1CU, 0x1CU, 0x18U, 0xC6U, 0x1CU, 0x0CU, 0x07U, 0x3EU, 0x0CU, 0x63U,
    0x0EU, 0x1CU, 0x03U, 0xE3U, 0x0CU, 0x63U, 0x07U, 0x38U, 0x01U, 0xE3U,
    0x0CU, 0x63U, 0x03U, 0x90U, 0x03U, 0xE3U, 0x0CU, 0x63U, 0x07U, 0x38U,
    0x07U, 0x3EU, 0x0CU, 0x63U, 0x0EU, 0x1CU, 0x1CU, 0x1CU, 0x18U, 0xC6U,
    0x1CU, 0x0CU, 0x38U, 0x00U, 0x39U, 0xCEU, 0x38U, 0x06U, 0x70U, 0x00U,
    0x73U, 0x9CU, 0x10U, 0x07U, 0x20U, 0x00U, 0x21U, 0x08U, 0x00U, 0x03U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U,
};
static const Sprite fishChewSprite = {48U, 16U, fishChewSpriteBits};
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
static const uint8_t weedSpriteBits[] = {
    0x00U, 0x0CU, 0x00U, 0x00U, 0x00U, 0x0CU, 0x00U, 0x00U, 0x00U, 0x0CU,
    0x00U, 0x00U, 0x03U, 0x0CU, 0x00U, 0x00U, 0x03U, 0x0CU, 0x00U, 0x00U,
    0x03U, 0x0CU, 0x30U, 0x00U, 0x03U, 0x0CU, 0x30U, 0x00U, 0x03U, 0x0CU,
    0x30U, 0x00U, 0x01U, 0x8CU, 0x60U, 0x00U, 0x01U, 0x8CU, 0x60U, 0x00U,
    0x61U, 0x98U, 0x60U, 0x00U, 0x61U, 0x98U, 0x60U, 0x00U, 0x31U, 0x98U,
    0xC0U, 0x00U, 0x31U, 0x98U, 0xC0U, 0x00U, 0x31U, 0x98U, 0xC0U, 0x00U,
    0x19U, 0x98U, 0xC3U, 0x00U, 0x19U, 0x99U, 0x82U, 0x00U, 0x08U, 0xD9U,
    0x86U, 0x00U, 0x0CU, 0xD9U, 0x84U, 0x00U, 0x0CU, 0xD9U, 0x8CU, 0x00U,
    0x06U, 0xDBU, 0x08U, 0x00U, 0x06U, 0xDBU, 0x18U, 0x00U, 0x06U, 0xDBU,
    0x10U, 0x00U, 0x03U, 0x7BU, 0x30U, 0x00U, 0x03U, 0xFEU, 0x20U, 0x00U,
    0x01U, 0xFEU, 0x60U, 0x00U, 0x01U, 0xFEU, 0x40U, 0x00U, 0x00U, 0xFCU,
    0xC0U, 0x00U, 0x00U, 0x7DU, 0xC0U, 0x00U, 0x00U, 0x3FU, 0x80U, 0x00U,
    0x00U, 0x3EU, 0x00U, 0x00U, 0x00U, 0x1CU, 0x00U, 0x00U,
};
static const Sprite weedSprite = {26U, 32U, weedSpriteBits};
static const uint8_t coralSpriteBits[] = {
    0x00U, 0x00U, 0x00U, 0x00U, 0x60U, 0x00U, 0x00U, 0x60U, 0x00U, 0x10U,
    0x60U, 0x40U, 0x38U, 0x60U, 0xE0U, 0x1EU, 0x63U, 0xC0U, 0x07U, 0x67U,
    0x00U, 0x03U, 0xEEU, 0x00U, 0x01U, 0xFCU, 0x00U, 0x00U, 0x70U, 0x00U,
    0x00U, 0x30U, 0x00U, 0x10U, 0x30U, 0x40U, 0x38U, 0x30U, 0xE0U, 0x1EU,
    0x33U, 0xC0U, 0x07U, 0x37U, 0x00U, 0x03U, 0xBEU, 0x00U, 0x01U, 0xFCU,
    0x00U, 0x00U, 0x70U, 0x00U, 0x00U, 0x20U, 0x00U, 0x10U, 0x60U, 0x40U,
    0x38U, 0x60U, 0xE0U, 0x1EU, 0x63U, 0xC0U, 0x07U, 0x47U, 0x00U, 0x03U,
    0xCEU, 0x00U, 0x01U, 0xFCU, 0x00U, 0x00U, 0xF0U, 0x00U, 0x00U, 0xA0U,
    0x00U, 0x11U, 0x80U, 0x40U, 0x39U, 0x80U, 0xE0U, 0x1FU, 0x83U, 0xC0U,
    0x07U, 0x87U, 0x00U, 0x03U, 0xCEU, 0x00U, 0x01U, 0xFCU, 0x00U, 0x00U,
    0xF0U, 0x00U, 0x00U, 0xE0U, 0x00U, 0x00U, 0xC0U, 0x00U, 0x00U, 0xC0U,
    0x00U, 0x00U, 0x60U, 0x00U, 0x00U, 0x60U, 0x00U, 0x00U, 0x60U, 0x00U,
};
static const Sprite coralSprite = {22U, 40U, coralSpriteBits};
static const uint8_t crabASpriteBits[] = {
    0x40U, 0x00U, 0x00U, 0x08U, 0x22U, 0x00U, 0x01U, 0x10U, 0x2CU, 0x30U,
    0x30U, 0xD0U, 0x30U, 0x30U, 0x30U, 0x60U, 0x30U, 0x10U, 0x20U, 0x60U,
    0x30U, 0x10U, 0x20U, 0x60U, 0x3CU, 0x1FU, 0xE0U, 0x60U, 0x0EU, 0x7FU,
    0xF9U, 0xE0U, 0x07U, 0xF0U, 0x3FU, 0x80U, 0x01U, 0x80U, 0x0FU, 0x00U,
    0x01U, 0x80U, 0x06U, 0x00U, 0x01U, 0x80U, 0x07U, 0x00U, 0x0EU, 0xF0U,
    0x3CU, 0xE0U, 0x08U, 0xFFU, 0xF8U, 0x20U, 0x17U, 0x1FU, 0xE7U, 0x20U,
    0x14U, 0x70U, 0x1DU, 0x40U, 0x12U, 0x80U, 0x04U, 0xC0U, 0x12U, 0x80U,
    0x08U, 0xC0U, 0x23U, 0x00U, 0x08U, 0x40U, 0x21U, 0x00U, 0x00U, 0x40U,
};
static const Sprite crabASprite = {30U, 20U, crabASpriteBits};
static const uint8_t crabBSpriteBits[] = {
    0x40U, 0x00U, 0x00U, 0x08U, 0x22U, 0x00U, 0x01U, 0x10U, 0x2CU, 0x30U,
    0x30U, 0xD0U, 0x30U, 0x30U, 0x30U, 0x60U, 0x30U, 0x10U, 0x20U, 0x60U,
    0x30U, 0x10U, 0x20U, 0x60U, 0x3CU, 0x1FU, 0xE0U, 0x60U, 0x0EU, 0x7FU,
    0xF9U, 0xE0U, 0x07U, 0xF0U, 0x3FU, 0x80U, 0x01U, 0x80U, 0x0FU, 0x00U,
    0x01U, 0x80U, 0x06U, 0x00U, 0x03U, 0x80U, 0x06U, 0x00U, 0x1CU, 0xF0U,
    0x3DU, 0xC0U, 0x10U, 0x7FU, 0xFCU, 0x40U, 0x13U, 0x9FU, 0xE3U, 0xA0U,
    0x0AU, 0xE0U, 0x38U, 0xA0U, 0x0CU, 0x80U, 0x05U, 0x20U, 0x0CU, 0x40U,
    0x05U, 0x20U, 0x08U, 0x40U, 0x03U, 0x10U, 0x08U, 0x00U, 0x02U, 0x10U,
};
static const Sprite crabBSprite = {30U, 20U, crabBSpriteBits};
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

static Object scene[OBJ_COUNT];     /* trang thai moi   */
static Object shown[OBJ_COUNT];     /* dang tren man    */

static int32_t fishX, fishY, fishVx, fishVy;
static int16_t goalX, goalY;
static int32_t cruise;
static uint32_t goalUntil, lastTick, lastAction;
static uint32_t rng = 0x2F6E2B1U;
static uint32_t frame;
static int16_t jellyX, jellyGoal, crabX, crabGoal;
static int32_t foodY[MAX_FOOD], bubbleY[MAX_BUBBLES];
static volatile uint8_t pendingDrops;
static uint8_t dirty;

/* cac nac kich thuoc ca; qua nac cuoi thi to hon be va bi ep */
static const uint8_t fishW[] = {48U, 62U, 81U, 105U, 129U};
static const uint8_t fishH[] = {16U, 20U, 27U, 35U, 43U};
#define LEVELS ((uint8_t)sizeof(fishW))
static uint8_t level, eaten, squeezed;
static uint32_t squeezeStart;
static int16_t curW, curH;                          /* kich thuoc dang ve */
static int16_t fromX, fromY, fromW, fromH;          /* diem dau animation */
static uint8_t animTick;
static int16_t squeezeY;
static uint32_t lastBite;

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
    uint8_t i;

    for (i = 0U; (i < MAX_FOOD) && (count > 0U); ++i)
    {
        if (scene[OBJ_FOOD + i].sprite == NULL)
        {
            foodY[i] = (int32_t)Random(8U) * FP;
            Place((uint8_t)(OBJ_FOOD + i), (Random(2U) != 0U) ? &foodRingSprite : &foodDotSprite, (int16_t)(20U + Random(118U)),
                  (int16_t)(foodY[i] / FP), COLOR_YELLOW);
            --count;
        }
    }
}

static void AddBubble(int16_t x, int16_t y)
{
    uint8_t i;

    for (i = 0U; i < MAX_BUBBLES; ++i)
    {
        if (scene[OBJ_BUBBLE + i].sprite == NULL)
        {
            bubbleY[i] = (int32_t)y * FP;
            Place((uint8_t)(OBJ_BUBBLE + i), &bubbleSprite, x, y, COLOR_WHITE);
            return;
        }
    }
}

static int32_t Abs32(int32_t v) { return (v < 0) ? -v : v; }

static void NewGoal(uint32_t now)
{
    goalX = (int16_t)Random(TFT_WIDTH - fishW[level] + 1U);
    goalY = (int16_t)Random(86U - fishH[level]);
    cruise = (Random(5U) == 0U) ? 16 : (int32_t)(60U + Random(140U)); /* 1..10 px/s */
    goalUntil = now + 2000U + Random(5000U);
}

static void PlaceFish(void)
{
    Place(OBJ_FISH, &fishSprite, (int16_t)(fishX / FP), (int16_t)(fishY / FP), COLOR_CYAN);
    scene[OBJ_FISH].w = (uint8_t)curW;
    scene[OBJ_FISH].h = (uint8_t)curH;
}

static void ClampFish(void)
{
    int32_t maxX = (int32_t)((int16_t)TFT_WIDTH - curW) * FP;
    int32_t maxY = (int32_t)(100 - curH) * FP;

    if (fishX < 0) { fishX = 0; }
    if (fishX > maxX) { fishX = maxX; }
    if (fishY < 0) { fishY = 0; }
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

static void MoveFish(uint32_t now)
{
    Object *fish = &scene[OBJ_FISH];
    int16_t x = (int16_t)(fishX / FP);
    int8_t target = -1;
    int32_t best = 100000;
    int32_t dx, dy, scale, speed;
    uint8_t i;

    for (i = 0U; i < MAX_FOOD; ++i)
    {
        const Object *f = &scene[OBJ_FOOD + i];
        if ((f->sprite != NULL) && (f->y <= 90))
        {
            int32_t d = Abs32(f->x - (x + fishW[level] / 2)) + Abs32(f->y - (fishY / FP + fishH[level] / 2));
            if (d < best) { best = d; target = (int8_t)i; }
        }
    }

    if (target >= 0)
    {
        const Object *f = &scene[OBJ_FOOD + target];

        if (f->x < 48) { fish->flip = 0U; }
        else if (f->x > 111) { fish->flip = 1U; }
        else if (f->x > x + (2 * fishW[level]) / 3) { fish->flip = 1U; }
        else if (f->x < x + fishW[level] / 3) { fish->flip = 0U; }

        /* ca nho dua mieng toi moi, ca to chi can dua than toi */
        goalX = (int16_t)(f->x - ((fish->flip != 0U) ? 45 : 0));
        if (level != 0U) { goalX = (int16_t)(f->x - fishW[level] / 2); }
        goalY = (int16_t)(f->y + 1 - fishH[level] / 2);
        speed = 384;                                        /* 30 px/s */
        goalUntil = now;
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

    GrowStep();
    ClampFish();

    if (target < 0)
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
}

static void StartSqueeze(void)
{
    uint8_t i;

    for (i = 0U; i < MAX_FOOD; ++i) { scene[OBJ_FOOD + i].sprite = NULL; }
    StartAnim(FISH_SWELL);

    squeezeY = (int16_t)(fromY + fromH / 2 - SQUEEZE_H / 2);
    if (squeezeY < 4) { squeezeY = 4; }
    if (squeezeY > 50) { squeezeY = 50; }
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
    return (uint8_t)(animTick >= ANIM_TICKS);
}

/* Ca qua to: phinh ra tai cho -> bi ep, rung 5 s -> thu nho dan */
static void Squeeze(uint32_t now)
{
    Object *fish = &scene[OBJ_FISH];

    if (squeezed == FISH_SWELL)
    {
        if (AnimateTo(2, squeezeY, SQUEEZE_W, SQUEEZE_H) != 0U)
        {
            squeezed = FISH_SQUEEZE;
            squeezeStart = now;
        }
    }
    else if (squeezed == FISH_SQUEEZE)
    {
        fish->h = (uint8_t)(((frame & 2U) != 0U) ? SQUEEZE_H - 4 : SQUEEZE_H + 4);
        fish->x = (int16_t)Random(5U);
        fish->y = (int16_t)(squeezeY + (SQUEEZE_H - fish->h) / 2 + (int16_t)Random(3U) - 1);
        if ((now - squeezeStart) >= SQUEEZE_MS) { StartAnim(FISH_SHRINK); }
    }
    else if (AnimateTo(56, (int16_t)(squeezeY + 27), fishW[0], fishH[0]) != 0U)
    {
        squeezed = FISH_NORMAL;
        level = 0U;
        eaten = 0U;
        curW = fishW[0];
        curH = fishH[0];
        fishX = 56 * FP;
        fishY = (int32_t)(squeezeY + 27) * FP;
        fishVx = fishVy = 0;
        NewGoal(now);
    }
}

static void CheckEating(void)
{
    const Object *fish = &scene[OBJ_FISH];
    int16_t mouthX = (int16_t)(fish->x + ((fish->flip != 0U) ? fish->w - 2 : 1));
    int16_t mouthY = (int16_t)(fish->y + fish->h / 2);
    uint8_t i;

    for (i = 0U; i < MAX_FOOD; ++i)
    {
        Object *f = &scene[OBJ_FOOD + i];
        uint8_t hit;

        if (f->sprite == NULL) { continue; }
        if (level == 0U)
        {
            hit = (uint8_t)((Abs32(f->x + 1 - mouthX) <= 5) && (Abs32(f->y + 1 - mouthY) <= 5));
        }
        else                                /* ca to: cham vao than la nuot */
        {
            hit = (uint8_t)((f->x >= fish->x) && (f->x < fish->x + fish->w) &&
                            (f->y >= fish->y) && (f->y < fish->y + fish->h));
        }
        if (hit == 0U) { continue; }

        f->sprite = NULL;
        lastBite = HAL_GetTick();
        AddBubble((int16_t)(mouthX - 2), (int16_t)(mouthY - 6));
        if (++eaten >= FOOD_PER_LEVEL)
        {
            eaten = 0U;
            if (level + 1U >= LEVELS)
            {
                StartSqueeze();
                return;
            }
            ++level;                        /* GrowStep lon dan */
        }
    }
}

static const int8_t sine[16] =
    {0, 24, 45, 59, 64, 59, 45, 24, 0, -24, -45, -59, -64, -59, -45, -24};

/* Ghep 1 dong anh cua tat ca vat the roi moi gui: moi pixel chi ghi 1 lan */
static void DrawRect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    static uint8_t line[2U * TFT_WIDTH];
    int16_t x, y, col, row, px, lean;
    uint8_t i;

    if (x0 < 0) { x0 = 0; }
    if (y0 < 0) { y0 = 0; }
    if (x1 > (int16_t)TFT_WIDTH) { x1 = TFT_WIDTH; }
    if (y1 > (int16_t)TFT_HEIGHT) { y1 = TFT_HEIGHT; }
    if ((x0 >= x1) || (y0 >= y1)) { return; }

    ST7735_BeginWindow((uint16_t)x0, (uint16_t)y0, (uint16_t)(x1 - x0), (uint16_t)(y1 - y0));
    for (y = y0; y < y1; ++y)
    {
        for (x = 0; x < 2 * (x1 - x0); ++x) { line[x] = 0U; }

        for (i = 0U; i < OBJ_COUNT; ++i)
        {
            const Object *o = &scene[i];
            const Sprite *s = o->sprite;

            if (s == NULL) { continue; }
            row = (int16_t)(y - o->y);
            lean = (int16_t)(o->sway * (o->h - 1 - row) / o->h);
            /* chan sua (tu dong 18 tro xuong) lac ngang +-2 px */
            if ((s == &jellySprite) && (row >= 18))
            {
                lean = (int16_t)(lean + sine[(row / 2 + 16 - o->wave) & 15] * 2 / 64);
            }

            for (col = 0; col < o->w; ++col)
            {
                int16_t src = (int16_t)(col * s->w / o->w);
                if (o->flip != 0U) { src = (int16_t)(s->w - 1 - src); }

                int16_t r = row;
                if ((o->wave != 0U) && (s != &jellySprite))
                {
                    /* song chay tu dau ve duoi, duoi lac manh hon dau */
                    int32_t off = (int32_t)sine[(src / 3 + 32 - o->wave) & 15] *
                                  (o->h / 8) * (src + 16) / (64 * 63);
                    r = (int16_t)(r - off);
                }
                if ((r < 0) || (r >= o->h)) { continue; }
                r = (int16_t)(r * s->h / o->h);      /* dong tuong ung trong anh goc */

                px = (int16_t)(o->x + col + lean);
                if ((px >= x0) && (px < x1) &&
                    ((s->bits[r * ((s->w + 7) / 8) + src / 8] & (0x80U >> (src % 8))) != 0U))
                {
                    line[2 * (px - x0)] = (uint8_t)(o->color >> 8);
                    line[2 * (px - x0) + 1] = (uint8_t)o->color;
                }
            }
        }
        ST7735_WriteLine(line, (uint16_t)(2 * (x1 - x0)));
    }
    ST7735_EndWindow();
}

static void RedrawObject(const Object *o)
{
    if (o->sprite != NULL)
    {
        int16_t m = (o->wave != 0U) ? (int16_t)(o->h / 8) : 0;

        DrawRect((int16_t)(o->x - 3), (int16_t)(o->y - m),
                 (int16_t)(o->x + o->w + 3), (int16_t)(o->y + o->h + m));
    }
}

void Aquarium_Init(void)
{
    uint8_t i;

    for (i = 0U; i < OBJ_COUNT; ++i)
    {
        scene[i].sprite = NULL;
        scene[i].flip = 0U;
        scene[i].sway = 0;
        scene[i].wave = 0U;
        shown[i] = scene[i];
    }
    Place(OBJ_WEED_L, &weedSprite, 14, 94, COLOR_AQUA);
    Place(OBJ_WEED_R, &weedSprite, 112, 96, COLOR_AQUA);
    Place(OBJ_CORAL, &coralSprite, 134, 88, COLOR_PINK);
    jellyX = jellyGoal = 122;
    crabX = crabGoal = 60;
    Place(OBJ_CRAB, &crabASprite, crabX, 108, COLOR_PINK);

    level = eaten = squeezed = 0U;
    curW = fishW[0];
    curH = fishH[0];
    fishX = 60 * FP;
    fishY = 30 * FP;
    fishVx = fishVy = 0;
    pendingDrops = 0U;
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
        lastAction = now;
        AddFood(2U);
    }

    for (i = 0U; i < MAX_FOOD; ++i)
    {
        Object *f = &scene[OBJ_FOOD + i];
        if (f->sprite != NULL)
        {
            foodY[i] += 154;                                /* 12 px/s */
            f->y = (int16_t)(foodY[i] / FP);
            if (f->y > 108) { f->sprite = NULL; }
        }
    }

    for (i = 0U; i < MAX_BUBBLES; ++i)
    {
        Object *b = &scene[OBJ_BUBBLE + i];
        if (b->sprite != NULL)
        {
            bubbleY[i] -= 128;                              /* 10 px/s */
            b->y = (int16_t)(bubbleY[i] / FP);
            if (bubbleY[i] < 0) { b->sprite = NULL; }
            else if (Random(12U) == 0U) { b->x = (int16_t)(b->x + (int16_t)Random(3U) - 1); }
        }
    }
    if (Random(50U) == 0U)
    {
        AddBubble((int16_t)((Random(2U) != 0U) ? 26 : 122), 92);
    }

    /* rong bien va san ho dung dua cham */
    if ((frame % 16U) == 0U)
    {
        static const int8_t wave[4] = {0, 1, 0, -1};
        uint32_t step = frame / 16U;
        scene[OBJ_WEED_L].sway = (int8_t)(2 * wave[step % 4U]);
        scene[OBJ_WEED_R].sway = (int8_t)(2 * wave[(step + 1U) % 4U]);
        scene[OBJ_CORAL].sway = wave[(step + 2U) % 4U];
    }

    /* sua len xuong rat cham */
    jellyY = (int16_t)((frame / 8U) % 60U);
    if (jellyY >= 30) { jellyY = (int16_t)(60 - jellyY); }
    /* sua troi ngang: toi dich thi nghi mot luc roi chon dich moi */
    if ((jellyX == jellyGoal) && (Random(60U) == 0U))
    {
        jellyGoal = (int16_t)Random(TFT_WIDTH - 28U);
    }
    if (((frame % 4U) == 0U) && (jellyX != jellyGoal))      /* 5 px/s */
    {
        jellyX = (int16_t)(jellyX + ((jellyGoal > jellyX) ? 1 : -1));
    }
    Place(OBJ_JELLY, &jellySprite, jellyX, (int16_t)(12 + jellyY), COLOR_PURPLE);

    /* cua bo ngang o day, chan doi nhip khi dang di */
    if ((crabX == crabGoal) && (Random(40U) == 0U))
    {
        crabGoal = (int16_t)Random(TFT_WIDTH - 30U);
    }
    if (((frame % 3U) == 0U) && (crabX != crabGoal))        /* ~7 px/s */
    {
        crabX = (int16_t)(crabX + ((crabGoal > crabX) ? 1 : -1));
        Place(OBJ_CRAB, ((crabX / 3) % 2 != 0) ? &crabBSprite : &crabASprite,
              crabX, 108, COLOR_PINK);
    }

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

    if (dirty == 0U) { return; }
    dirty = 0U;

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
             (n->w == o->w) && (n->h == o->h) && (n->wave == o->wave))))
        {
            continue;
        }
        RedrawObject(o);             /* xoa cho cu (ghep nen) */
        RedrawObject(n);             /* ve cho moi */
        *o = *n;
    }
}
