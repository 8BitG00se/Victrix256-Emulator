/* victrix-log.c - the feedback log: what happened in this session, kept in memory and
 * written to a small text file when asked (Shift+F9). People can read it and then upload it.
 * No file paths, user names or game contents are ever recorded - only the game's short name.
 * (c) 2026 Mong00se. GPL v2 or later. */
#include "vice.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "archdep.h"
#include "archdep_get_runtime_info.h"
#include "archdep_user_config_path.h"
#include "archdep_mkdir.h"
#include "victrix-log.h"
#include "video/victrix-panel.h"

#define VXL_LINES 400
#define VXL_LEN   120

static char vxl_buf[VXL_LINES][VXL_LEN];
static time_t vxl_time[VXL_LINES];
static unsigned int vxl_count = 0;      /* total lines ever logged */
static time_t vxl_start = 0;

void victrix_log(const char *fmt, ...)
{
    va_list ap;
    unsigned int slot = vxl_count % VXL_LINES;

    if (vxl_start == 0) {
        vxl_start = time(NULL);
    }
    va_start(ap, fmt);
    vsnprintf(vxl_buf[slot], VXL_LEN, fmt, ap);
    va_end(ap);
    vxl_time[slot] = time(NULL);
    vxl_count++;
}

/* writes <config>/victrix256/logs/victrix256-log-YYYYMMDD-HHMMSS.txt, returns 0 on success */
int victrix_log_save(void)
{
    char dir[1024], path[1200];
    archdep_runtime_info_t info;
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    unsigned int i, first;
    FILE *fp;

    snprintf(dir, sizeof(dir), "%s%cvictrix256%clogs", archdep_user_config_path(), ARCHDEP_DIR_SEP_CHR, ARCHDEP_DIR_SEP_CHR);
    archdep_mkdir_recursive(dir, 0755);
    snprintf(path, sizeof(path), "%s%cvictrix256-log-%04d%02d%02d-%02d%02d%02d.txt", dir, ARCHDEP_DIR_SEP_CHR,
             tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
    fp = fopen(path, "w");
    if (fp == NULL) {
        return -1;
    }
    fprintf(fp, "(c) 2026 Mong00se - Victrix256 emulator feedback log\n");
    fprintf(fp, "This file lists what happened in this session. It holds no file paths, user names or game data.\n");
    fprintf(fp, "Please read it, then upload it with your feedback.\n\n");
    fprintf(fp, "emulator: Victrix256 (VICE fork), VICE %s\n", VERSION);
    if (archdep_get_runtime_info(&info)) {
        fprintf(fp, "system: %s %s (%s)\n", info.os_name, info.os_release, info.machine);
    }
    fprintf(fp, "panel open: %s, layer hidden mask: 0x%03x, selected layer: %d\n",
            victrix_panel_open ? "yes" : "no", victrix_hide_mask & 0x7ff, victrix_layer_sel);
    fprintf(fp, "session length: %ld s\n\n", (long)(vxl_start ? now - vxl_start : 0));
    fprintf(fp, "events (newest last, last %d kept):\n", VXL_LINES);
    first = vxl_count > VXL_LINES ? vxl_count - VXL_LINES : 0;
    for (i = first; i < vxl_count; i++) {
        fprintf(fp, "%6lds  %s\n", (long)(vxl_time[i % VXL_LINES] - vxl_start), vxl_buf[i % VXL_LINES]);
    }
    fclose(fp);
    victrix_log("log saved");
    return 0;
}
