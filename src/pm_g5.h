/*
 * amigaos4-powermanagement — Power Mac G5: the fans, asked from the SMU
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef PM_G5_H
#define PM_G5_H

/* Prints a table: speed, set speed, limits, and the speed a fan runs at when
 * nobody manages it. Changes nothing. */
void pm_g5_print_fans(void);

#endif /* PM_G5_H */
