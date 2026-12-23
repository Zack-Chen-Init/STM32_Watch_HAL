#include <stdint.h>
#include <string.h>
#include "Ocean.h"
#include "OLED.h"
#include "MPU6050.h"
#include "Key.h"
#include "Delay.h"

/* Positions in 1/64 pixel units. Each drop draws a 2x2 square. */
#define UNIT 64
#define GAP (3 * UNIT)
#define COUNT (40 * 12)
#define LEFT (4 * UNIT)
#define RIGHT (122 * UNIT)
#define TOP (3 * UNIT)
#define BOTTOM (59 * UNIT)
#define STRIDE 34

typedef struct {
    int16_t x, y, oldX, oldY;
    int16_t next;
} Drop;

static Drop water[COUNT];
/* 4x4 pixel cells with an empty guard ring. */
static int16_t head[18 * STRIDE];

static int limit(int n, int low, int high)
{
    return n < low ? low : (n > high ? high : n);
}

static void reset_water(void)
{
    int i;
    for (i = 0; i < COUNT; ++i) {
        Drop *p = &water[i];
        p->x = LEFT + (i % 40) * GAP + ((i / 40) & 1) * UNIT;
        p->y = BOTTOM - (i / 40) * GAP;
        /* Start with a small surge. */
        p->oldX = p->x - (i / 40) * 10;
        p->oldY = p->y;
    }
}

static void walls(Drop *p)
{
    p->x = limit(p->x, LEFT, RIGHT);
    p->y = limit(p->y, TOP, BOTTOM);
}

/* Project overlapping pairs apart. Approximate half the penetration
   using squared distance, avoiding sqrt and floating point. */
static void separate(void)
{
    int i, row, col, j;
    memset(head, 0xff, sizeof head);
    for (i = 0; i < COUNT; ++i) {
        Drop *a = &water[i];
        int cell = (1 + (a->y >> 8)) * STRIDE + 1 + (a->x >> 8);
        for (row = cell - STRIDE; row <= cell + STRIDE; row += STRIDE) {
            for (col = row - 1; col <= row + 1; ++col) {
                for (j = head[col]; j >= 0; j = water[j].next) {
                    Drop *b = &water[j];
                    int dx = a->x - b->x, dy = a->y - b->y;
                    int d2 = dx * dx + dy * dy;
                    int push;
                    if (d2 >= GAP * GAP) continue;
                    if (d2 == 0) dx = UNIT;
                    push = (GAP * GAP - d2) * 256 / (GAP * GAP + d2);
                    dx = dx * push / 256;
                    dy = dy * push / 256;
                    a->x += dx;
                    a->y += dy;
                    b->x -= dx;
                    b->y -= dy;
                    walls(b);
                }
            }
        }
        walls(a);
        a->next = head[cell];
        head[cell] = i;
    }
}

static void step_water(int gravityX, int gravityY)
{
    int i;
    for (i = 0; i < COUNT; ++i) {
        Drop *p = &water[i];
        int vx = (p->x - p->oldX) * 61 / 64 + gravityX;
        int vy = (p->y - p->oldY) * 61 / 64 + gravityY;
        p->oldX = p->x;
        p->oldY = p->y;
        p->x += limit(vx, -GAP, GAP);
        p->y += limit(vy, -GAP, GAP);
        walls(p);
    }
    separate();
    separate();
    separate();
}

static void draw_water(void)
{
    int i;
    OLED_Clear();
    OLED_DrawRectangle(2, 1, 124, 62, OLED_UNFILLED);
    for (i = 0; i < COUNT; ++i) {
        int x = (water[i].x + UNIT / 2) / UNIT;
        int y = (water[i].y + UNIT / 2) / UNIT;
        OLED_DrawPoint(x, y);
        OLED_DrawPoint(x + 1, y);
        OLED_DrawPoint(x, y + 1);
        OLED_DrawPoint(x + 1, y + 1);
    }
    OLED_Update();
}

void Game_Ocean(void)
{
    int16_t ax, ay, az, gx, gy, gz;
    int x = 0, y = 0;
    reset_water();
    for (;;) {
        uint8_t key = Key_GetNum();
        if (key == 3) break;
        if (key == 1) reset_water();
        MPU6050_GetData(&ax, &ay, &az, &gx, &gy, &gz);
        /* Same axes as Ball, 2048 LSB/g. Bias toward the bottom
           so water settles when the display lies face up. */
        x += (-ay - x) / 3;
        y += (-ax - y) / 3;
        step_water(limit(x / 160, -16, 16), limit(y / 160 + 4, -16, 16));
        draw_water();
        Delay_ms(8);
    }
    OLED_Clear();
    OLED_Update();
}
