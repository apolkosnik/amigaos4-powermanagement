/*
 * amigaos4-powermanagement — Power Mac G5: fans and temperatures
 *
 * Read only. The core temperatures come from a chip on the CPU board, through
 * the SMU; the others from sensors on the U4 bridge's I2C cell, which is the
 * PowerBook's (pm_uni2c.c): DS1775 (LM75 type), DS1631 and MAX6690, by their
 * data sheets. smu.h and smu_hw.h are shared with the PMU tool.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "pm_g5.h"
#include "pm_uni2c.h"

#include <exec/exec.h>
#include <expansion/pci.h>
#include <interfaces/expansion.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdio.h>
#include "smu_hw.h"

static const char *place(int l)
{
    static const struct { uint8 at; const char *name; } p[] = {
        { 0x00, "system" }, { 0x01, "CPU" }, { 0x02, "hard disk" }, { 0x03, "optical drive" }, { 0x05, "CPU" },
        { 0x10, "backside" }, { 0x11, "system controller" }, { 0x20, "PCI" }, { 0x30, "CPU A intake" },
        { 0x31, "CPU B intake" }, { 0x34, "CPU A exhaust" }, { 0x35, "CPU B exhaust" }, { 0x38, "CPU A pump" },
        { 0x39, "CPU B pump" }, { 0x40, "drive bay" }, { 0x50, "expansion slots" } };

    for (uint32 i = 0; i < sizeof p / sizeof *p; i++)
        if (p[i].at == l)
            return p[i].name;
    return "?";
}

static void number(int v)
{
    if (v < 0)
        printf("     -");
    else
        printf(" %5d", v);
}

static int g_first;

static void degrees(const char *name, const uint8 *r)      /* two bytes, 1/256 C */
{
    int v = (int8)r[0] * 256 + r[1], a = v < 0 ? -v : v;

    printf("%s%-14s %s%d.%d C   (%02x%02x)\n", g_first ? "  Temps    : " : "             ", name,
           v < 0 ? "-" : "", a / 256, a % 256 * 10 / 256, r[0], r[1]);
    g_first = 0;
}

static void temperatures(uint8 *block)
{
    static const struct { uint8 bus, address, reg, bytes; const char *name; } chip[] = {
        { 1, 0x94, 0x00, 2, "drive bay" },          /* DS1775 */
        { 1, 0x96, 0xaa, 2, "board inlet" },        /* DS1631 */
        { 1, 0x98, 0x01, 1, "bridge chip" },        /* MAX6690, its remote diode */
        { 1, 0x98, 0x00, 1, "near bridge" },
        { 1, 0x9c, 0x01, 1, "chip 9c far" }, { 1, 0x9c, 0x00, 1, "chip 9c" } };
    static const struct { uint8 address, reg; const char *name; } core[] = {
        { 0xb0, 0x34, "CPU A core 0" }, { 0xb0, 0x35, "CPU A core 1" },
        { 0xb2, 0x34, "CPU B core 0" }, { 0xb2, 0x35, "CPU B core 1" } };
    int bits, e;

    g_first = 1;
    for (uint32 i = 0; i < sizeof core / sizeof *core; i++) {
        uint8 r[2];

        e = smu_i2c_read(block, 0x0b, core[i].address, core[i].reg, r, 2);
        if (!e)
            degrees(core[i].name, r);
        else if (e == SMU_TIMEOUT || e == SMU_BUSY)
            return;
    }
    pm_uni2c_init(33333);
    for (uint32 i = 0; i < sizeof chip / sizeof *chip; i++) {
        uint8 r[2] = { 0, 0 };

        if (pm_uni2c_read(chip[i].bus, chip[i].address, chip[i].reg, r, chip[i].bytes))
            degrees(chip[i].name, r);
    }
    if (!smu_switches(block, &bits))
        printf("%sswitches %02x%s\n", g_first ? "  Temps    : " : "             ", bits,
               bits & 0x20 ? "  (bit 5, overheat signal, is set)" : "");
}

void pm_g5_print_fans(void)
{
    static struct smu_fan f[16];
    uint8 *block = smu_open();
    int e = SMU_OK, n;

    if (!block) {
        printf("  Fans     : cannot reach the SMU\n");
        return;
    }
    n = smu_fans(block, f, 16, &e);
    if (!e)
        temperatures(block);
    smu_close(e);
    if (n)
        printf("  Fans     :  no   rpm   set   min   max  alone  place\n");
    for (int i = 0; i < n; i++) {
        printf("             %3d", f[i].id);
        number(f[i].now); number(f[i].set); number(f[i].min); number(f[i].max); number(f[i].unmanaged);
        if (f[i].location == 0xff)
            printf("\n");
        else
            printf("  %s (%02x)\n", place(f[i].location), f[i].location);
    }
    if (e || !n)
        printf("  Fans     : %s\n", e ? smu_error(e) : "none reported");
}
