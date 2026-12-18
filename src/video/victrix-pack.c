/*
 * victrix-pack.c - Victrix256: undo/redo of colour changes and the colour packs.
 *
 * (c) 2026 Mong00se. GPL v2 or later, as VICE.
 *
 * A pack is the colours for one game, in the file format of docs/VICTRIX256-PACK-FORMAT.md
 * ("VICTRIX1", 7,168 bytes) so the core and the emulator read each other's packs.
 * The emulator paints by layer, so it uses three kinds of group in the file:
 *   graphics = group $00 (class 0, band 0), border = $E0, sprite n = $F0+n.
 * The class/band tables are written as zero. A pack with classes made by the core is read
 * for those three groups only. A game never changes: a pack only holds colours.
 */

#include "vice.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "archdep.h"
#include "archdep_mkdir.h"
#include "archdep_user_config_path.h"
#include "types.h"
#include "victrix-log.h"
#include "victrix-panel.h"

#define UNDO_N 64
#define PACK_SIZE 0x1C00

typedef uint8_t vx_table_t[VX_NUM_LAYERS][16];
static vx_table_t ustack[UNDO_N], rstack[UNDO_N];
static int un = 0, rn = 0;
static char vx_game[33] = "";

static void table_identity(vx_table_t t)
{
    int l, c;
    for (l = 0; l < VX_NUM_LAYERS; l++) {
        for (c = 0; c < 16; c++) {
            t[l][c] = (uint8_t)c;
        }
    }
}

static void stack_push(vx_table_t *st, int *n, const vx_table_t t)
{
    if (*n == UNDO_N) {
        memmove(st[0], st[1], sizeof(vx_table_t) * (UNDO_N - 1));
        (*n)--;
    }
    memcpy(st[*n], t, sizeof(vx_table_t));
    (*n)++;
}

void victrix_undo_push(void)
{
    stack_push(ustack, &un, victrix_remap);
    rn = 0;
}

void victrix_undo(void)
{
    if (un == 0) {
        victrix_remap_touched("NOTHING TO UNDO");
        return;
    }
    stack_push(rstack, &rn, victrix_remap);
    memcpy(victrix_remap, ustack[--un], sizeof(vx_table_t));
    victrix_remap_touched("UNDONE");
}

void victrix_redo(void)
{
    if (rn == 0) {
        victrix_remap_touched("NOTHING TO REDO");
        return;
    }
    stack_push(ustack, &un, victrix_remap);
    memcpy(victrix_remap, rstack[--rn], sizeof(vx_table_t));
    victrix_remap_touched("REDONE");
}

/* ---- where packs live: <config>/victrix256/packs/<game>.vxp  (VICTRIX_PACKDIR overrides, for tests) */
static int pack_path(char *buf, size_t size, int make_dir)
{
    const char *dir = getenv("VICTRIX_PACKDIR");
    char tmp[1024];

    if (vx_game[0] == 0) {
        return -1;
    }
    if (dir == NULL) {
        snprintf(tmp, sizeof(tmp), "%s%cvictrix256%cpacks", archdep_user_config_path(), ARCHDEP_DIR_SEP_CHR, ARCHDEP_DIR_SEP_CHR);
        dir = tmp;
    }
    if (make_dir) {
        archdep_mkdir_recursive(dir, 0755);
    }
    snprintf(buf, size, "%s%c%s.vxp", dir, ARCHDEP_DIR_SEP_CHR, vx_game);
    return 0;
}

void victrix_pack_save(void)
{
    uint8_t f[PACK_SIZE];
    char path[1100], bak[1110], msg[48];
    FILE *fp;
    int g, c, i;
    unsigned char r, gg, b;

    if (pack_path(path, sizeof(path), 1) < 0) {
        victrix_remap_touched("LOAD A GAME FIRST");
        return;
    }
    memset(f, 0, sizeof(f));
    memcpy(f, "VICTRIX1", 8);
    f[8] = 1;
    memset(f + 0x10, ' ', 64);
    memcpy(f + 0x10, vx_game, strlen(vx_game));     /* pack name = the game's name */
    memcpy(f + 0x30, vx_game, strlen(vx_game));
    for (g = 0; g < 256; g++) {                      /* groups not used by the emulator: colours as they come */
        for (c = 0; c < 16; c++) {
            f[0x800 + g * 16 + c] = (uint8_t)c;
        }
    }
    for (c = 0; c < 16; c++) {
        f[0x800 + 0x00 * 16 + c] = victrix_remap[VX_TAG_GFX][c];
        for (i = 0; i < 16; i++) {                   /* every band of the border */
            f[0x800 + (0xE0 + i) * 16 + c] = victrix_remap[VX_TAG_BORDER][c];
        }
        for (i = 0; i < 8; i++) {
            f[0x800 + (0xF0 + i) * 16 + c] = victrix_remap[VX_TAG_SPR0 + i][c];
        }
    }
    for (i = 0; i < 256; i++) {
        victrix_palette_rgb((unsigned int)i, &r, &gg, &b);
        f[0x1800 + i * 4] = r;
        f[0x1800 + i * 4 + 1] = gg;
        f[0x1800 + i * 4 + 2] = b;
    }
    snprintf(bak, sizeof(bak), "%s.bak", path);      /* never lose the last one */
    remove(bak);
    rename(path, bak);
    fp = fopen(path, "wb");
    if (fp == NULL || fwrite(f, 1, sizeof(f), fp) != sizeof(f)) {
        if (fp) { fclose(fp); }
        victrix_remap_touched("COULD NOT SAVE THE PACK");
        return;
    }
    fclose(fp);
    snprintf(msg, sizeof(msg), "SAVED PACK FOR %s", vx_game);
    victrix_remap_touched(msg);
}

void victrix_pack_load(int quiet)
{
    uint8_t f[PACK_SIZE + 1];
    char path[1100], msg[48];
    FILE *fp;
    size_t n;
    int c, i;
    vx_table_t t;

    if (pack_path(path, sizeof(path), 0) < 0) {
        if (!quiet) { victrix_remap_touched("LOAD A GAME FIRST"); }
        return;
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        if (!quiet) { victrix_remap_touched("NO PACK FOR THIS GAME YET"); }
        return;
    }
    n = fread(f, 1, sizeof(f), fp);
    fclose(fp);
    if (n != PACK_SIZE || memcmp(f, "VICTRIX1", 8) != 0 || f[8] != 1) {
        victrix_remap_touched("THAT IS NOT A VICTRIX PACK");
        return;
    }
    table_identity(t);
    for (c = 0; c < 16; c++) {
        t[VX_TAG_GFX][c] = f[0x800 + 0x00 * 16 + c];
        t[VX_TAG_BORDER][c] = f[0x800 + 0xE0 * 16 + c];
        for (i = 0; i < 8; i++) {
            t[VX_TAG_SPR0 + i][c] = f[0x800 + (0xF0 + i) * 16 + c];
        }
    }
    victrix_undo_push();
    memcpy(victrix_remap, t, sizeof(t));
    for (i = 16; i < 256; i++) {                     /* the colours the player made */
        victrix_custom_set((unsigned int)i, f[0x1800 + i * 4], f[0x1800 + i * 4 + 1], f[0x1800 + i * 4 + 2]);
    }
    victrix_panel_rebuild_palette();
    snprintf(msg, sizeof(msg), "LOADED PACK FOR %s", vx_game);
    victrix_remap_touched(msg);
}

/* a new game: its name is the file name without folder and extension, capitals and plain characters only */
void victrix_game_set(const char *file_name)
{
    const char *s, *e;
    size_t i, n = 0;

    if (file_name == NULL) {
        return;
    }
    s = file_name;
    for (e = file_name; *e; e++) {
        if (*e == '/' || *e == '\\') {
            s = e + 1;
        }
    }
    for (e = s; *e && *e != '.'; e++) {
        ;
    }
    for (i = 0; s + i < e && n < 32; i++) {
        unsigned char ch = (unsigned char)s[i];
        vx_game[n++] = isalnum(ch) ? (char)toupper(ch) : '-';
    }
    vx_game[n] = 0;
    un = rn = 0;
    victrix_compare = 0;
    victrix_custom_clear();
    victrix_log("game loaded: %s", vx_game);
    {
        vx_table_t t;
        table_identity(t);
        memcpy(victrix_remap, t, sizeof(t));         /* a game always loads raw */
    }
    victrix_remap_touched("");
    victrix_pack_load(1);                            /* ... unless it has a pack */
}

/* ---- screenshot: <config>/victrix256/shots/<game>-NNN.png, the picture as it is (colour edits included) */
#include "screenshot.h"
#include "victrix-log.h"
#include "machine-video.h"

void victrix_shot(void)
{
    char dir[1024], path[1200];
    int n;
    FILE *fp;

    if (vx_game[0] == 0) {
        victrix_remap_touched("LOAD A GAME FIRST");
        return;
    }
    snprintf(dir, sizeof(dir), "%s%cvictrix256%cshots", archdep_user_config_path(), ARCHDEP_DIR_SEP_CHR, ARCHDEP_DIR_SEP_CHR);
    archdep_mkdir_recursive(dir, 0755);
    for (n = 1; n < 1000; n++) {
        snprintf(path, sizeof(path), "%s%c%s-%03d.png", dir, ARCHDEP_DIR_SEP_CHR, vx_game, n);
        fp = fopen(path, "rb");
        if (fp == NULL) {
            break;
        }
        fclose(fp);
    }
    if (screenshot_save("PNG", path, machine_video_canvas_get(0)) == 0) {
        char msg[48];
        snprintf(msg, sizeof(msg), "SAVED SHOT %03d", n);
        victrix_remap_touched(msg);
    } else {
        victrix_remap_touched("SHOT FAILED");
    }
}

/* ===== palette export / import: <config>/victrix256/palettes/<game>.gpl (GIMP palette, 256 colours) ===== */
#include "resources.h"

static void vx_dir(const char *sub, char *buf, size_t size)
{
    snprintf(buf, size, "%s%cvictrix256%c%s", archdep_user_config_path(), ARCHDEP_DIR_SEP_CHR, ARCHDEP_DIR_SEP_CHR, sub);
    archdep_mkdir_recursive(buf, 0755);
}

void victrix_palette_export(void)
{
    char dir[1024], path[1200];
    FILE *fp;
    unsigned int i;
    unsigned char r, g, b;

    if (vx_game[0] == 0) {
        victrix_remap_touched("LOAD A GAME FIRST");
        return;
    }
    vx_dir("palettes", dir, sizeof(dir));
    snprintf(path, sizeof(path), "%s%c%s.gpl", dir, ARCHDEP_DIR_SEP_CHR, vx_game);
    fp = fopen(path, "w");
    if (fp == NULL) {
        victrix_remap_touched("EXPORT FAILED");
        return;
    }
    fprintf(fp, "GIMP Palette\nName: %s (Victrix256, 256 colours)\nColumns: 16\n# (c) 2026 Mong00se - slots 0-15 are the C64 colours\n", vx_game);
    for (i = 0; i < 256; i++) {
        victrix_palette_rgb(i, &r, &g, &b);
        fprintf(fp, "%3d %3d %3d  slot %u\n", r, g, b, i);
    }
    fclose(fp);
    victrix_remap_touched("PALETTE SAVED (PALETTES FOLDER)");
}

/* reads palettes/<game>.gpl back: 256 lines = slots 0-255 (the C64 16 are ignored), fewer = fills from slot 16 */
void victrix_palette_import(void)
{
    char dir[1024], path[1200], line[256];
    FILE *fp;
    int r, g, b, n = 0;
    int vals[256][3];

    if (vx_game[0] == 0) {
        victrix_remap_touched("LOAD A GAME FIRST");
        return;
    }
    vx_dir("palettes", dir, sizeof(dir));
    snprintf(path, sizeof(path), "%s%c%s.gpl", dir, ARCHDEP_DIR_SEP_CHR, vx_game);
    fp = fopen(path, "r");
    if (fp == NULL) {
        victrix_remap_touched("NO PALETTE FILE FOR THIS GAME");
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL && n < 256) {
        if (sscanf(line, "%d %d %d", &r, &g, &b) == 3) {
            vals[n][0] = r & 255; vals[n][1] = g & 255; vals[n][2] = b & 255;
            n++;
        }
    }
    fclose(fp);
    if (n == 0) {
        victrix_remap_touched("PALETTE FILE EMPTY");
        return;
    }
    {
        int first = (n >= 256) ? 16 : 0, slot = VICTRIX_EXTRA_BASE, i;
        for (i = first; i < n && slot < 256; i++, slot++) {
            victrix_custom_set((unsigned int)slot, (unsigned char)vals[i][0], (unsigned char)vals[i][1], (unsigned char)vals[i][2]);
        }
    }
    victrix_panel_rebuild_palette();
    victrix_remap_touched("PALETTE LOADED");
}

/* ===== CRT presets: V cycles; set the VICE screen resources (filter, scanlines, blur, colour) ===== */
typedef struct { const char *name; int filter, shade, blur, phase, sat, con, bri, gam, tint; } vx_crt_t;
static const vx_crt_t vx_crt[] = {
    { "CRT OFF - CLEAN PIXELS",     0, 750, 500, 1500, 1000, 1000, 1000, 2200, 1000 },
    { "CRT - SOFT PAL TV",          1, 750, 500, 1500, 1000, 1000, 1000, 2200, 1000 },
    { "CRT - SHARP MONITOR",        1, 600, 250, 1500, 1050, 1050, 1000, 2200, 1000 },
    { "CRT - ARCADE BRIGHT",        1, 900, 300, 1500, 1150, 1100, 1000, 2100, 1000 },
    { "CRT - OLD TV BLURRY",        1, 850, 850, 1200,  900,  950, 1050, 2400, 1000 }
};
static int vx_crt_idx = 0;

void victrix_crt_next(void)
{
    const vx_crt_t *c;
    char msg[48];

    vx_crt_idx = (vx_crt_idx + 1) % (int)(sizeof(vx_crt) / sizeof(vx_crt[0]));
    c = &vx_crt[vx_crt_idx];
    resources_set_int("VICIIFilter", c->filter);
    resources_set_int("VICIIPALScanLineShade", c->shade);
    resources_set_int("VICIIPALBlur", c->blur);
    resources_set_int("VICIIPALOddLinePhase", c->phase);
    resources_set_int("VICIIColorSaturation", c->sat);
    resources_set_int("VICIIColorContrast", c->con);
    resources_set_int("VICIIColorBrightness", c->bri);
    resources_set_int("VICIIColorGamma", c->gam);
    resources_set_int("VICIIColorTint", c->tint);
    snprintf(msg, sizeof(msg), "%s", c->name);
    victrix_remap_touched(msg);
}

/* ===== cheats: <config>/victrix256/cheats/<game>.txt, one per line:  ADDR VALUE NAME  (hex, e.g.  0A22 09 LIVES)
 * K switches them all on and off; while on, every cheat is poked into RAM once a frame.
 * Finder: [ takes a snapshot of RAM, then play and press ] (value went DOWN) , ; (stayed the SAME) or ' (went UP);
 * when 24 or fewer addresses are left they are written to <game>-found.txt, named FOUND, ready to copy into the cheats file. */
#include "mem.h"
#define VX_MAXCHEAT 64
static struct { unsigned int addr; uint8_t val; } vx_ch[VX_MAXCHEAT];
static int vx_nch = 0, vx_ch_on = 0;
static uint8_t vx_snap[65536];
static uint8_t vx_cand[65536];
static int vx_snap_ok = 0;

static void vx_cheat_load(void)
{
    char dir[1024], path[1200], line[200];
    FILE *fp;
    unsigned int a, v;

    vx_nch = 0;
    if (vx_game[0] == 0) {
        return;
    }
    vx_dir("cheats", dir, sizeof(dir));
    snprintf(path, sizeof(path), "%s%c%s.txt", dir, ARCHDEP_DIR_SEP_CHR, vx_game);
    fp = fopen(path, "r");
    if (fp == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL && vx_nch < VX_MAXCHEAT) {
        if (sscanf(line, "%x %x", &a, &v) == 2 && a < 65536 && v < 256) {
            vx_ch[vx_nch].addr = a;
            vx_ch[vx_nch].val = (uint8_t)v;
            vx_nch++;
        }
    }
    fclose(fp);
}

void victrix_cheat_toggle(void)
{
    char msg[48];

    if (!vx_ch_on) {
        vx_cheat_load();
        if (vx_nch == 0) {
            victrix_remap_touched("NO CHEATS FILE - USE THE FINDER [ ] ; '");
            return;
        }
    }
    vx_ch_on ^= 1;
    snprintf(msg, sizeof(msg), vx_ch_on ? "CHEATS ON (%d)" : "CHEATS OFF", vx_nch);
    victrix_remap_touched(msg);
}

void victrix_cheat_frame(void)    /* once a frame, from the panel's frame hook */
{
    int i;

    if (!vx_ch_on) {
        return;
    }
    for (i = 0; i < vx_nch; i++) {
        mem_ram[vx_ch[i].addr] = vx_ch[i].val;
    }
}

void victrix_cheat_find(int mode)  /* 0 snapshot, 1 went down, 2 same, 3 went up */
{
    int i, left = 0;
    char msg[48];

    if (mode == 0) {
        memcpy(vx_snap, mem_ram, 65536);
        memset(vx_cand, 1, 65536);
        vx_snap_ok = 1;
        victrix_remap_touched("FINDER: SNAPSHOT TAKEN - PLAY, THEN ] , ; OR '");
        return;
    }
    if (!vx_snap_ok) {
        victrix_remap_touched("FINDER: PRESS [ FIRST");
        return;
    }
    for (i = 0; i < 65536; i++) {
        if (vx_cand[i]) {
            int ok = (mode == 1) ? (mem_ram[i] < vx_snap[i]) : (mode == 2) ? (mem_ram[i] == vx_snap[i]) : (mem_ram[i] > vx_snap[i]);
            vx_cand[i] = (uint8_t)ok;
            left += ok;
        }
    }
    memcpy(vx_snap, mem_ram, 65536);
    if (left <= 24 && left > 0 && vx_game[0] != 0) {
        char dir[1024], path[1200];
        FILE *fp;
        vx_dir("cheats", dir, sizeof(dir));
        snprintf(path, sizeof(path), "%s%c%s-found.txt", dir, ARCHDEP_DIR_SEP_CHR, vx_game);
        fp = fopen(path, "w");
        if (fp != NULL) {
            for (i = 0; i < 65536; i++) {
                if (vx_cand[i]) {
                    fprintf(fp, "%04X %02X FOUND\n", i, mem_ram[i]);
                }
            }
            fclose(fp);
        }
        snprintf(msg, sizeof(msg), "FINDER: %d LEFT - WRITTEN TO -found.txt", left);
    } else {
        snprintf(msg, sizeof(msg), "FINDER: %d ADDRESSES LEFT", left);
    }
    victrix_remap_touched(msg);
}
