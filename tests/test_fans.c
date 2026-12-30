/* Host tests for the G5 fan decisions. SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "../src/pm_fans.h"

static pm_fan_t f[7]; static pm_fans_sensors_t s;
static void reset(void)
{
    static const pm_fan_t g5[7] = { { 0, 0x40, 1000, 4000, 0 }, { 1, 0x10, 1100, 3000, 0 }, { 2, 0x30, 485, 3200, 0 },
        { 3, 0x31, 485, 3200, 0 }, { 4, 0x34, 500, 3200, 0 }, { 5, 0x35, 500, 3200, 0 }, { 8, 0x50, 1560, 4500, 0 } };
    for (int i = 0; i < 7; i++) f[i] = g5[i];
    pm_fans_init(&s);
}
static int all_full(void) { for (int i = 0; i < 7; i++) if (f[i].target != f[i].max) return 0; return 1; }

int main(void)
{
    const int idle[5] = { 375, 372, 460, 255, 290 }, hot[5] = { 620, 500, 600, 385, 475 }, none[5] = { PM_T_NONE, PM_T_NONE, PM_T_NONE, PM_T_NONE, PM_T_NONE };
    int t[5], i;

    /* the measured idle machine: quiet speeds */
    reset(); assert(pm_fans_step(f, 7, &s, idle, 0, 75, 0) == PM_FANS_AUTO);
    assert(f[0].target == 1000 && f[1].target == 1100 && f[2].target == 1000 && f[4].target == 1030 && f[6].target == 1560);
    /* half way up: at once; the hotter core counts */
    assert(pm_fans_step(f, 7, &s, hot, 0, 75, 0) == PM_FANS_AUTO);
    assert(f[0].target == 2500 && f[1].target == 2050 && f[2].target == 1000 + 2200 * 140 / 240 && f[6].target == 3030);
    /* down again only step by step */
    pm_fans_step(f, 7, &s, idle, 0, 75, 0); assert(f[0].target == 2500 - 375);
    for (i = 0; i < 15; i++) pm_fans_step(f, 7, &s, idle, 0, 75, 0);
    assert(f[0].target == 1000 && f[2].target == 1000);
    /* warm: never much slower than with the SMU's own 1455 up to 52 C, full at the same 72 C */
    for (i = 520; i <= 720; i += 5) {
        t[0] = t[1] = i; t[2] = 460; t[3] = 255; t[4] = 290;
        reset(); pm_fans_step(f, 7, &s, t, 0, 75, 0);
        assert(f[2].target >= 1455 + 1745 * (i - 520) / 200 - 95);
    }
    assert(f[2].target == 3200 && f[4].target == 3200);
    reset(); pm_fans_step(f, 7, &s, idle, 0, 75, 0);
    /* from full speed to quiet within 15 steps (a minute), never faster than a quarter of the way */
    reset(); pm_fans_step(f, 7, &s, idle, 0, 75, 1); assert(all_full());
    pm_fans_step(f, 7, &s, idle, 0, 75, 0); assert(f[0].target == 3250);
    for (i = 0; i < 14; i++) pm_fans_step(f, 7, &s, idle, 0, 75, 0);
    assert(f[0].target == 1000 && f[1].target == 1100 && f[2].target == 1000 && f[6].target == 1560);
    /* no reading at the start, one failing sensor, nonsense values */
    reset(); assert(pm_fans_step(f, 7, &s, none, 0, 75, 0) == PM_FANS_FULL_SENSOR && all_full());
    for (int k = 0; k < 5; k++) {
        reset(); pm_fans_step(f, 7, &s, idle, 0, 75, 0);
        for (i = 0; i < 5; i++) t[i] = idle[i];
        t[k] = k & 1 ? 0 : 2550;
        for (i = 0; i < PM_T_MISSES - 1; i++) assert(pm_fans_step(f, 7, &s, t, 0, 75, 0) == PM_FANS_AUTO);
        assert(pm_fans_step(f, 7, &s, t, 0, 75, 0) == PM_FANS_FULL_SENSOR && all_full());
        assert(pm_fans_step(f, 7, &s, idle, 0, 75, 0) == PM_FANS_AUTO);
    }
    /* too hot, the overheat signal, FANS=FULL, an unknown fan */
    reset(); for (i = 0; i < 5; i++) t[i] = idle[i];
    t[1] = 751; assert(pm_fans_step(f, 7, &s, t, 0, 75, 0) == PM_FANS_FULL_HOT && all_full());
    reset(); assert(pm_fans_step(f, 7, &s, idle, 1, 75, 0) == PM_FANS_FULL_HOT && all_full());
    reset(); assert(pm_fans_step(f, 7, &s, idle, 0, 75, 1) == PM_FANS_FULL_ASKED && all_full());
    reset(); f[3].location = 0x38; f[1].location = 0x77; pm_fans_step(f, 7, &s, idle, 0, 75, 0);
    assert(f[3].target == 3200 && f[1].target == 3000);
    /* never outside the fan's limits, never slower when hotter */
    for (int c = 50; c <= 1100; c += 3) {
        static int before[7];
        reset(); for (i = 0; i < 5; i++) t[i] = c;
        pm_fans_step(f, 7, &s, t, 0, 200, 0);
        for (i = 0; i < 7; i++) { assert(f[i].target >= f[i].min && f[i].target <= f[i].max && (c == 50 || f[i].target >= before[i])); before[i] = f[i].target; }
    }
    assert(all_full());
    printf("All G5 fan tests passed!\n");
    return 0;
}
