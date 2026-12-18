/*
 * victrix-rewind.c - Victrix256: rewind.
 *
 * (c) 2026 Mong00se. GPL v2 or later, as VICE.
 *
 * Every half second of emulated time a snapshot of the machine is written into a ring of
 * 40 files (the last 20 seconds). F10 (or R with the panel open) goes back about a second
 * each press; holding it runs backwards. The game and the disk images are never touched:
 * a snapshot holds the machine state only (no ROMs, no disks).
 */

#include "vice.h"
#include "victrix-log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "archdep.h"
#include "archdep_mkdir.h"
#include "archdep_user_config_path.h"
#include "interrupt.h"
#include "machine.h"
#include "maincpu.h"
#include "types.h"
#include "victrix-panel.h"

#define RW_SLOTS 60                 /* 60 x half a second = the last 30 seconds */
#define RW_EVERY_CYCLES 492624u     /* half a second of PAL */

static int rw_scrub = 0, rw_frames = 0;           /* (c) 2026 Mong00se: F5 held = flow backwards */
static unsigned long rw_pos = 0;
static unsigned long rw_n = 0;      /* snapshots taken so far; the newest is rw_n - 1 */
static CLOCK rw_last = 0;
static int rw_pending = 0, rw_step_req = 0;
static int rw_off = 0, rw_init_done = 0;
static char rw_dir[1024];

static void rw_init(void)
{
    const char *d = getenv("VICTRIX_RWDIR");

    rw_init_done = 1;
    if (getenv("VICTRIX_NOREWIND") != NULL) {
        rw_off = 1;
        return;
    }
    if (d != NULL) {
        snprintf(rw_dir, sizeof(rw_dir), "%s", d);
    } else {
        snprintf(rw_dir, sizeof(rw_dir), "%s%cvictrix256%crewind", archdep_user_config_path(), ARCHDEP_DIR_SEP_CHR, ARCHDEP_DIR_SEP_CHR);
    }
    archdep_mkdir_recursive(rw_dir, 0755);
}

static void rw_path(char *buf, size_t size, unsigned long idx)
{
    snprintf(buf, size, "%s%crw%02lu.vsf", rw_dir, ARCHDEP_DIR_SEP_CHR, idx % RW_SLOTS);
}

static void rw_save_trap(uint16_t addr, void *data)
{
    char path[1100];

    (void)addr; (void)data;
    rw_pending = 0;
    rw_path(path, sizeof(path), rw_n);
    if (machine_write_snapshot(path, 0, 0, 0) == 0) {
        rw_n++;
    }
    rw_last = maincpu_clk;
}

static void rw_step_trap(uint16_t addr, void *data)
{
    char path[1100];
    unsigned long target;

    (void)addr; (void)data;
    rw_step_req = 0;
    if (rw_n == 0) {
        return;
    }
    target = (rw_n >= 3) ? rw_n - 3 : 0;      /* snapshots are half a second apart: 1 to 1.5 seconds back */
    if (rw_n - target > RW_SLOTS) {
        return;
    }
    rw_path(path, sizeof(path), target);
    if (machine_read_snapshot(path, 0) == 0) {
        rw_n = target + 1;            /* the one we are sitting on is the newest again */
        victrix_panel_msg("REWOUND");
    }
    rw_last = maincpu_clk;
}

/* once a frame */

static void rw_scrub_trap(uint16_t addr, void *data)
{
    char path[1100];

    (void)addr; (void)data;
    rw_step_req = 0;
    rw_path(path, sizeof(path), rw_pos);
    if (machine_read_snapshot(path, 0) == 0) {
        rw_last = maincpu_clk;
    }
}

static unsigned long rw_oldest(void)
{
    return (rw_n > RW_SLOTS - 2) ? rw_n - (RW_SLOTS - 2) : 0;
}

/* F5 pressed (1) or let go (0): while held, every few frames the game is put back one snapshot (half a second)
   further, so the last 30 seconds play backwards; on letting go the game carries on from that moment */
void victrix_rewind_hold(int down)
{
    if (!rw_init_done) {
        rw_init();
    }
    if (rw_off) {
        return;
    }
    if (down) {
        if (rw_scrub || rw_n == 0) {
            return;
        }
        rw_scrub = 1; rw_frames = 0; rw_pos = rw_n - 1;
        victrix_log("rewind scrub start");
    } else if (rw_scrub) {
        rw_scrub = 0;
        rw_n = rw_pos + 1;                 /* the moment we stopped at is the newest again */
        rw_last = maincpu_clk;
        victrix_log("rewind scrub end");
    }
}

/* for the bar: returns 1 while scrubbing; back = half seconds back from now, span = half seconds of history */
int victrix_rewind_state(int *back, int *span)
{
    if (!rw_scrub) {
        return 0;
    }
    *back = (int)(rw_n - 1 - rw_pos);
    *span = (int)(rw_n - 1 - rw_oldest());
    return 1;
}

void victrix_rewind_frame(void)
{
    if (!rw_init_done) {
        rw_init();
    }
    if (rw_scrub) {
        if (!rw_step_req && ++rw_frames >= 4) {          /* four frames per step: about 6x speed backwards */
            rw_frames = 0;
            if (rw_pos > rw_oldest()) {
                rw_pos--;
                rw_step_req = 1;
                interrupt_maincpu_trigger_trap(rw_scrub_trap, NULL);
            }
        }
        return;
    }
    if (rw_off || rw_pending || rw_step_req || victrix_is_frozen()) {
        return;
    }
    if (maincpu_clk - rw_last >= RW_EVERY_CYCLES && maincpu_clk > 200000) {
        rw_pending = 1;
        interrupt_maincpu_trigger_trap(rw_save_trap, NULL);
    }
}

/* the key: go back about a second */
void victrix_rewind_step(void)
{
    if (!rw_init_done) {
        rw_init();
    }
    if (rw_off || rw_step_req) {
        return;
    }
    victrix_log("rewind step");
    rw_step_req = 1;
    interrupt_maincpu_trigger_trap(rw_step_trap, NULL);
}
