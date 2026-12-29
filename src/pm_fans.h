/*
 * amigaos4-powermanagement — Power Mac G5: how fast each fan should run
 *
 * Pure C, also built for the host tests. Temperatures in tenths of a degree.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef PM_FANS_H
#define PM_FANS_H

#include <stdint.h>

#define PM_FAN_MAX        16
#define PM_T_NONE         (-9999)     /* no reading this time */
#define PM_T_MISSES       5           /* so many in a row: the sensor has failed */
#define PM_FAN_DOWN_STEP  50          /* rpm a step when slowing down, or a quarter of the way */

enum { PM_S_CORE0, PM_S_CORE1, PM_S_BRIDGE, PM_S_BAY, PM_S_SLOTS, PM_SENSORS };

typedef enum {
    PM_FANS_UNMANAGED = 0,
    PM_FANS_AUTO,
    PM_FANS_FULL_ASKED,               /* FANS=FULL */
    PM_FANS_FULL_SENSOR,              /* a sensor has failed */
    PM_FANS_FULL_HOT,                 /* critical temperature or the overheat signal */
    PM_FANS_FULL_ERROR                /* a fan did not take its speed */
} pm_fans_state_t;

typedef struct {
    uint8_t id, location;
    int min, max;                     /* rpm, as the SMU describes the fan */
    int target;                       /* rpm, 0 = not decided yet */
} pm_fan_t;

typedef struct {
    int last[PM_SENSORS];
    int misses[PM_SENSORS];
} pm_fans_sensors_t;

void pm_fans_init(pm_fans_sensors_t *s);
/* Decides every fan's target from this round's readings. */
pm_fans_state_t pm_fans_step(pm_fan_t *fan, int n, pm_fans_sensors_t *s, const int now[PM_SENSORS],
                             int overheat, int crit_c, int full);
const char *pm_fans_str(pm_fans_state_t st);

#endif /* PM_FANS_H */
