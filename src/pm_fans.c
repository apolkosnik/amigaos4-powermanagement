/*
 * amigaos4-powermanagement — Power Mac G5: how fast each fan should run
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pm_fans.h"

/* Quiet speed up to low, then in a straight line to the fan's maximum at high.
 * The quiet speeds are those the SMU itself sets on a PowerMac11,2, except the
 * CPU fans': it runs them at 1455 and 1500, which kept the cores of an idle,
 * napping machine at 37 C. They get slower and start to speed up earlier
 * instead; from 55 C on they turn about as fast as with 1455 and 52 C. */
static const struct {
    uint8_t location;
    int quiet, low, high;             /* rpm, tenths of a degree */
} curve[] = {
    { 0x30, 1000, 480, 720 }, { 0x31, 1000, 480, 720 },     /* CPU intakes */
    { 0x34, 1030, 480, 720 }, { 0x35, 1030, 480, 720 },     /* CPU exhausts */
    { 0x10, 1100, 500, 700 },                               /* backside: bridge */
    { 0x40, 1000, 320, 450 },                               /* drive bay */
    { 0x50, 1560, 400, 550 },                               /* expansion slots */
};

void pm_fans_init(pm_fans_sensors_t *s)
{
    for (int i = 0; i < PM_SENSORS; i++) {
        s->last[i] = PM_T_NONE;
        s->misses[i] = 0;
    }
}

static int higher(int a, int b) { return a > b ? a : b; }

static int wanted(const pm_fan_t *f, const int *t)
{
    int temp, quiet;

    switch (f->location & 0xf0) {
    case 0x30: temp = higher(t[PM_S_CORE0], t[PM_S_CORE1]); break;
    case 0x10: temp = t[PM_S_BRIDGE]; break;
    case 0x40: temp = t[PM_S_BAY];    break;
    case 0x50: temp = t[PM_S_SLOTS];  break;
    default:   return f->max;
    }
    for (unsigned i = 0; i < sizeof curve / sizeof *curve; i++) {
        if (curve[i].location != f->location)
            continue;
        quiet = curve[i].quiet;
        if (quiet < f->min)
            quiet = f->min;
        if (quiet > f->max || temp >= curve[i].high)
            return f->max;
        if (temp <= curve[i].low)
            return quiet;
        return quiet + (f->max - quiet) * (temp - curve[i].low) / (curve[i].high - curve[i].low);
    }
    return f->max;                    /* a fan we do not know: do not slow it down */
}

pm_fans_state_t pm_fans_step(pm_fan_t *fan, int n, pm_fans_sensors_t *s, const int now[PM_SENSORS],
                             int overheat, int crit_c, int full)
{
    pm_fans_state_t st = full ? PM_FANS_FULL_ASKED : PM_FANS_AUTO;
    int i;

    for (i = 0; i < PM_SENSORS; i++) {
        if (now[i] >= 50 && now[i] <= 1100) {               /* 5 to 110 C: believable */
            s->last[i] = now[i];
            s->misses[i] = 0;
        } else if (s->misses[i] < PM_T_MISSES) {
            s->misses[i]++;
        }
        if (s->last[i] == PM_T_NONE || s->misses[i] >= PM_T_MISSES)
            st = PM_FANS_FULL_SENSOR;
    }
    if (overheat || s->last[PM_S_CORE0] >= crit_c * 10 || s->last[PM_S_CORE1] >= crit_c * 10)
        st = PM_FANS_FULL_HOT;

    for (i = 0; i < n; i++) {
        int want = st == PM_FANS_AUTO ? wanted(&fan[i], s->last) : fan[i].max;

        if (fan[i].target > want) {                         /* from full to quiet in about a minute */
            int down = higher((fan[i].target - want) / 4, PM_FAN_DOWN_STEP);

            if (want < fan[i].target - down)
                want = fan[i].target - down;
        }
        fan[i].target = want;
    }
    return st;
}

const char *pm_fans_str(pm_fans_state_t st)
{
    switch (st) {
    case PM_FANS_AUTO:        return "automatic";
    case PM_FANS_FULL_ASKED:  return "full speed (FANS=FULL)";
    case PM_FANS_FULL_SENSOR: return "full speed: a sensor does not answer";
    case PM_FANS_FULL_HOT:    return "full speed: too hot";
    case PM_FANS_FULL_ERROR:  return "full speed: the SMU or a fan did not take a command";
    default:                  return "not managed";
    }
}
