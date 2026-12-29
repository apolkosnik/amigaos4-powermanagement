/*
 * amigaos4-powermanagement — Power Mac G5: the fans, asked from the SMU
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef PM_G5_H
#define PM_G5_H

#include "pm_fans.h"

/* Prints a table: speed, set speed, limits, and the speed a fan runs at when
 * nobody manages it. Changes nothing. */
void pm_g5_print_fans(void);

/* The daemon: begin (returns the number of fans), step every few seconds, end.
 * The SMU runs the fans at full speed by itself when nobody talks to it for
 * a while, so a daemon that dies does not leave them slow. */
int  pm_g5_fans_begin(void);
void pm_g5_fans_step(int crit_c, int full);
void pm_g5_fans_end(void);
pm_fans_state_t pm_g5_fans_state(void);

#endif /* PM_G5_H */
