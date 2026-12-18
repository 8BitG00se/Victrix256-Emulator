/*
 * victrix-panel.c - Victrix256: the control panel drawn in the border.
 *
 * (c) 2026 Mong00se. GPL v2 or later, as VICE.
 *
 * Drawn on the finished frame, in the lower border, in a 3x5 pixel font
 * (4x6 cell, 96 columns = 384 pixels, the same text layout as the core's
 * panel). The picture in the middle is never touched.
 */

#include "vice.h"
#include "victrix-log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "types.h"
#include "victrix-panel.h"
#include "video.h"
#include "videoarch.h"


uint8_t *victrix_tag_frame = NULL;
uint8_t *victrix_col_frame = NULL;
uint8_t *victrix_btag_frame = NULL;
uint8_t *victrix_bcol_frame = NULL;
size_t victrix_tag_size = 0;

void victrix_tag_ensure(size_t size)
{
    if (size != victrix_tag_size) {
        free(victrix_tag_frame);
        free(victrix_col_frame);
        free(victrix_btag_frame);
        free(victrix_bcol_frame);
        victrix_tag_frame = (size > 0) ? (uint8_t *)calloc(size, 1) : NULL;
        victrix_col_frame = (size > 0) ? (uint8_t *)calloc(size, 1) : NULL;
        victrix_btag_frame = (size > 0) ? (uint8_t *)calloc(size, 1) : NULL;
        victrix_bcol_frame = (size > 0) ? (uint8_t *)calloc(size, 1) : NULL;
        if (!victrix_tag_frame || !victrix_col_frame || !victrix_btag_frame || !victrix_bcol_frame) {
            free(victrix_tag_frame); free(victrix_col_frame); free(victrix_btag_frame); free(victrix_bcol_frame);
            victrix_tag_frame = victrix_col_frame = victrix_btag_frame = victrix_bcol_frame = NULL;
            victrix_tag_size = 0;
        } else {
            victrix_tag_size = size;
        }
    }
}

uint8_t victrix_remap[VX_NUM_LAYERS][16];
int victrix_remap_active = 0;
int victrix_compare = 0;

typedef struct { char c; uint16_t bits; } vxg_t;

static const vxg_t vxg[] = {
    {'A', 0x2BED},
    {'B', 0x6BAE},
    {'C', 0x3923},
    {'D', 0x6B6E},
    {'E', 0x79A7},
    {'F', 0x79A4},
    {'G', 0x396B},
    {'H', 0x5BED},
    {'I', 0x7497},
    {'J', 0x126A},
    {'K', 0x5BAD},
    {'L', 0x4927},
    {'M', 0x5FED},
    {'N', 0x6B6D},
    {'O', 0x2B6A},
    {'P', 0x6BA4},
    {'Q', 0x2B7B},
    {'R', 0x6BAD},
    {'S', 0x388E},
    {'T', 0x7492},
    {'U', 0x5B6F},
    {'V', 0x5B6A},
    {'W', 0x5BFD},
    {'X', 0x5AAD},
    {'Y', 0x5A92},
    {'Z', 0x72A7},
    {'0', 0x7B6F},
    {'1', 0x2C97},
    {'2', 0x62A7},
    {'3', 0x628E},
    {'4', 0x5BC9},
    {'5', 0x798E},
    {'6', 0x39EF},
    {'7', 0x7292},
    {'8', 0x7BEF},
    {'9', 0x7BCE},
    {'>', 0x4454},
    {'<', 0x1511},
    {'-', 0x01C0},
    {',', 0x0014},
    {'.', 0x0002},
    {'/', 0x12A4},
    {'^', 0x2A00}
};

static uint16_t vx_glyph(char c)
{
    unsigned int i;
    for (i = 0; i < sizeof(vxg) / sizeof(vxg[0]); i++) {
        if (vxg[i].c == c) {
            return vxg[i].bits;
        }
    }
    return 0;
}

/* the shortcut menu: key words in yellow, their meaning in a colour per group */
typedef struct { const char *key; const char *what; } vx_item_t;
typedef struct { uint8_t colour; const char *title; vx_item_t item[8]; } vx_menu_line_t;

#define VX_KEY 7   /* C64 yellow */

static const vx_menu_line_t vx_menu[4] = {
    { 13, "VICTRIX256", { { "F9", "OPENS AND CLOSES THIS PANEL" }, { "F5", "HOLD REWIND" }, { "O", "COMPARE" }, { "X", "RANDOM" }, { "ENTER", "ALL 16" } } },
    {  3, "LAYERS",     { { "TAB", "LAYER" }, { "SPACE", "HIDE" }, { "S", "SOLO" }, { "A", "ALL ON" }, { "ESC", "CLOSE" }, { "ARROWS", "EDIT" }, { "C", "LINK" }, { "T", "OBJ" } } },
    { 10, "PAINT",      { { "F", "FREEZE" }, { "R", "REWIND" }, { "CLICK PICTURE", "PICKS" }, { "CLICK SWATCH", "SETS" }, { "SHIFT CLICK", "WHOLE LAYER" } } },
    { 14, "ORIGINAL",   { { "DEL", "BACK" }, { "SHIFT DEL", "ALL" }, { "Z", "UNDO" }, { "Y", "REDO" }, { "W", "SAVE" }, { "L", "LOAD" }, { "1-6", "RGB" }, { "0", "RGB OFF" } } }
};
static const char *vx_names[VX_NUM_LAYERS] = { "BORDER", "BACKGROUND", "GRAPHICS", "SPRITE 0", "SPRITE 1",
    "SPRITE 2", "SPRITE 3", "SPRITE 4", "SPRITE 5", "SPRITE 6", "SPRITE 7" };

/* what the last frame looked like, where the swatch cells are, what is picked */
static uint8_t *vx_p, *vx_base;
static unsigned int vx_stride, vx_w, vx_h;
static int vx_sb;
static video_canvas_t *vx_canvas;
static int lay_ok, lay_top, lay_sides, lay_x0, lay_cw, lay_ocw, lay_st, lay_sl, lay_sidew, lay_cellw, lay_sy, lay_bot;
static int vx_pick_layer = -1, vx_pick_col = -1;
static void vx_remap_init(void);
static void vx_palette_rebuild(void);
static char vx_msg[40] = "";
static int vx_link = 1;           /* (c) 2026 Mong00se: C = a colour change carries on to the same colour in graphics and every sprite layer */


/* ---- the 256-colour palette ------------------------------------------------
 * 8 hue columns (grey, red, orange, yellow, green, cyan, blue, purple) of 30
 * shades each, dark to light = 240 extra colours in slots 16..255.            */
static const float vx_hues[8] = { -1.0f, 0.0f, 0.07f, 0.15f, 0.33f, 0.5f, 0.62f, 0.78f };
/* three slots colour the R, G, B sliders: they are ordinary mid-shade cells of the red, green and blue
   columns, left exactly as the swatch draws them so nothing stands out in the picker */
#define VX_SLOT_RED   (VICTRIX_EXTRA_BASE + 1 * 30 + 15)
#define VX_SLOT_GREEN (VICTRIX_EXTRA_BASE + 4 * 30 + 15)
#define VX_SLOT_BLUE  (VICTRIX_EXTRA_BASE + 6 * 30 + 15)

static float vx_hue2rgb(float p, float q, float t)
{
    if (t < 0.0f) t += 1.0f;
    if (t > 1.0f) t -= 1.0f;
    if (t < 1.0f / 6.0f) return p + (q - p) * 6.0f * t;
    if (t < 0.5f) return q;
    if (t < 2.0f / 3.0f) return p + (q - p) * (2.0f / 3.0f - t) * 6.0f;
    return p;
}

static uint8_t vx_ov[256][3];          /* the colours the player made with the RGB editor */
static uint8_t vx_ov_set[256];

static void vx_default_rgb(unsigned int idx, unsigned char *r, unsigned char *g, unsigned char *b);

void victrix_palette_rgb(unsigned int idx, unsigned char *r, unsigned char *g, unsigned char *b)
{
    if (idx >= VICTRIX_EXTRA_BASE && idx < 256 && vx_ov_set[idx]) {
        *r = vx_ov[idx][0]; *g = vx_ov[idx][1]; *b = vx_ov[idx][2];
        return;
    }
    vx_default_rgb(idx, r, g, b);
}

static void vx_default_rgb(unsigned int idx, unsigned char *r, unsigned char *g, unsigned char *b)
{
    unsigned int e, col, sh;
    float h, l, s, q, p, fr, fg, fb;

    static const unsigned char c64[16][3] = {   /* the 16 originals (Pepto), for packs and for the random colours */
        {0x00,0x00,0x00},{0xFF,0xFF,0xFF},{0x68,0x37,0x2B},{0x70,0xA4,0xB2},{0x6F,0x3D,0x86},{0x58,0x8D,0x43},
        {0x35,0x28,0x79},{0xB8,0xC7,0x6F},{0x6F,0x4F,0x25},{0x43,0x39,0x00},{0x9A,0x67,0x59},{0x44,0x44,0x44},
        {0x6C,0x6C,0x6C},{0x9A,0xD2,0x84},{0x6C,0x5E,0xB5},{0x95,0x95,0x95} };

    *r = *g = *b = 0;
    if (idx < VICTRIX_EXTRA_BASE) {
        *r = c64[idx][0]; *g = c64[idx][1]; *b = c64[idx][2];
        return;
    }
    if (idx > 255) {
        return;
    }
    e = idx - VICTRIX_EXTRA_BASE;
    col = e / 30;
    sh = e % 30;
    h = vx_hues[col];
    l = 0.07f + 0.84f * (float)sh / 29.0f;
    if (h < 0.0f) {
        fr = fg = fb = l;
    } else {
        s = 0.85f;
        q = (l < 0.5f) ? l * (1.0f + s) : l + s - l * s;
        p = 2.0f * l - q;
        fr = vx_hue2rgb(p, q, h + 1.0f / 3.0f);
        fg = vx_hue2rgb(p, q, h);
        fb = vx_hue2rgb(p, q, h - 1.0f / 3.0f);
    }
    *r = (unsigned char)(fr * 255.0f + 0.5f);
    *g = (unsigned char)(fg * 255.0f + 0.5f);
    *b = (unsigned char)(fb * 255.0f + 0.5f);
}

static void vx_box(uint8_t *p, unsigned int stride, int x, int y, int w, int h, uint8_t c)
{
    int yy;
    for (yy = y; yy < y + h; yy++) {
        memset(p + (unsigned int)yy * stride + x, c, (size_t)w);
    }
}

static void vx_text(uint8_t *p, unsigned int stride, int x, int y, const char *s, uint8_t c)
{
    unsigned int col, row, xx;
    for (col = 0; s[col]; col++) {
        uint16_t g = vx_glyph(s[col]);
        for (row = 0; row < 5; row++) {
            for (xx = 0; xx < 3; xx++) {
                if (g & (1u << (14 - (row * 3 + xx)))) {
                    p[(unsigned int)(y + (int)row) * stride + (unsigned int)x + col * 4 + xx] = c;
                }
            }
        }
    }
}

/* p = first visible pixel of line 0, stride in bytes, w x h = visible picture,
   screen_bottom = first line under the 200-line screen */

/* ---- RGB sliders on the state line: R, G, B of the picked colour; click a bar to set that channel ---- */
#define VX_SLW 36
#define VX_C16_X 232           /* the 16-colour strip: x offset on the layer line */
static int vx_slider_on = 0, vx_slx[3], vx_sly = 0, vx_slot = -1;

static int vx_edit_slot(void)
{
    int col;

    vx_remap_init();
    col = (vx_pick_layer == victrix_layer_sel && vx_pick_col >= 0) ? vx_pick_col : 0;
    return victrix_remap[victrix_layer_sel][col];
}

void victrix_panel_draw(uint8_t *p, unsigned int stride, unsigned int w, unsigned int h, int screen_bottom)
{
    unsigned int line, k, g, r;
    int st, sl, sidew, cw, ocw, x0, cellw, sx, sy;
    unsigned int top = (screen_bottom > 0 && (unsigned int)screen_bottom < h) ? (unsigned int)screen_bottom : h - 37;  /* first line under the 200-line screen */
    unsigned int pitch;
    int left = (int)((w > 384) ? (w - 384) / 2 : 0) + 2;   /* 2 pixel margin: some windows start the picture a pixel into the buffer */
    int swatch_top, swatch_sides;
    static int env_done = 0;

    if (!env_done) {              /* headless tests: VICTRIX_PANEL=1 opens it */
        env_done = 1;
        if (getenv("VICTRIX_PANEL") != NULL) {
            victrix_panel_open = 1;
        }
        if (getenv("VICTRIX_HIDE") != NULL) {          /* headless tests: layers to hide (bit mask), layer selected */
            victrix_hide_mask = (unsigned int)strtoul(getenv("VICTRIX_HIDE"), NULL, 0);
        }
        if (getenv("VICTRIX_SEL") != NULL) {
            victrix_layer_sel = atoi(getenv("VICTRIX_SEL")) % VX_NUM_LAYERS;
        }
    }
    if (!victrix_panel_open || h < 100 || w < 384 || h - top < 28) {
        return;
    }
    {   /* headless tests: VICTRIX_CLICKS="x,y,shift;x,y,shift" are clicked on frame VICTRIX_CLICKFRAME (8) */
        static int frames = 0;
        const char *cl = getenv("VICTRIX_CLICKS");
        if (cl != NULL && ++frames == (getenv("VICTRIX_CLICKFRAME") ? atoi(getenv("VICTRIX_CLICKFRAME")) : 8)) {
            int cx, cy, cs, n;
            while (sscanf(cl, "%d,%d,%d%n", &cx, &cy, &cs, &n) == 3) {
                victrix_panel_click(cx, cy, cs);
                cl += n;
                if (*cl == ';') { cl++; }
            }
        }
    }
    {   /* headless tests: VICTRIX_KEYS="10,12" are pressed (panel key codes) on frame VICTRIX_KEYFRAME (20) */
        static int kframes = 0;
        const char *kl = getenv("VICTRIX_KEYS");
        if (kl != NULL && ++kframes == (getenv("VICTRIX_KEYFRAME") ? atoi(getenv("VICTRIX_KEYFRAME")) : 20)) {
            int kc, kn;
            while (sscanf(kl, "%d%n", &kc, &kn) == 1) {
                victrix_panel_key(kc);
                kl += kn;
                if (*kl == ',') { kl++; }
            }
        }
    }
    pitch = (h - top >= 37) ? 7 : 6;   /* 5 text lines: 7 pixel pitch in a 37-line border, 6 if tighter */

    /* lower border: black band + shortcut text */
    vx_box(p, stride, 0, (int)top, (int)w, (int)(h - top), 0);
    for (line = 0; line < 4; line++) {
        const vx_menu_line_t *m = &vx_menu[line];
        int tx = left, ty = (int)(top + 2 + line * pitch);
        unsigned int it;
        vx_text(p, stride, tx, ty, m->title, m->colour);
        tx += (int)(strlen(m->title) + 2) * 4;
        for (it = 0; it < 8 && m->item[it].key != NULL; it++) {
            vx_text(p, stride, tx, ty, m->item[it].key, VX_KEY);
            tx += (int)(strlen(m->item[it].key) + 1) * 4;
            vx_text(p, stride, tx, ty, m->item[it].what, m->colour);
            tx += (int)(strlen(m->item[it].what) + 3) * 4;
        }
    }

    {   /* the state line: what is frozen, what is picked, what it is now */
        char buf[90];
        int tx = left, ty = (int)(top + 2 + 4 * pitch);
        int pl = vx_pick_layer, pc = vx_pick_col;

        vx_text(p, stride, tx, ty, victrix_is_frozen() ? "FROZEN" : "RUNNING", victrix_is_frozen() ? 2 : 5);
        tx += 8 * 4;
        if (vx_msg[0]) {
            vx_text(p, stride, tx, ty, vx_msg, 7);
        } else if (pl >= 0 && pc >= 0) {
            snprintf(buf, sizeof(buf), "PICKED %s COLOUR %d NOW", vx_names[pl], pc);
            vx_text(p, stride, tx, ty, buf, 1);
            tx += (int)(strlen(buf) + 1) * 4;
            vx_box(p, stride, tx, ty, 8, 5, victrix_remap[pl][pc]);
        } else {
            vx_text(p, stride, tx, ty, "CLICK THE PICTURE TO PICK A COLOUR", 15);
        }
        {   /* the three sliders, right-hand end of the line */
            int slot = vx_edit_slot(), ch;
            static const uint8_t chcol[3] = { VX_SLOT_RED, VX_SLOT_GREEN, VX_SLOT_BLUE };
            static const char chlet[3] = { 'R', 'G', 'B' };

            vx_slider_on = 0;
            if (slot >= VICTRIX_EXTRA_BASE && w >= 384) {
                unsigned char rgb[3];
                int bx = left + 380 - (3 * (4 + VX_SLW + 2 + 12) + 2 * 4);

                victrix_palette_rgb((unsigned int)slot, &rgb[0], &rgb[1], &rgb[2]);
                vx_slider_on = 1; vx_sly = ty; vx_slot = slot;
                for (ch = 0; ch < 3; ch++) {
                    char lb[2] = { chlet[ch], 0 }, num[8];
                    int fill = ((VX_SLW - 2) * rgb[ch]) / 255;

                    vx_text(p, stride, bx, ty, lb, chcol[ch]);
                    vx_slx[ch] = bx + 4;
                    vx_box(p, stride, bx + 4, ty, VX_SLW, 5, 11);
                    vx_box(p, stride, bx + 5, ty + 1, VX_SLW - 2, 3, 0);
                    vx_box(p, stride, bx + 5, ty + 1, fill, 3, chcol[ch]);
                    snprintf(num, sizeof(num), "%d", rgb[ch]);
                    vx_text(p, stride, bx + 4 + VX_SLW + 2, ty, num, chcol[ch]);
                    bx += 4 + VX_SLW + 2 + 12 + 4;
                }
            }
        }
    }

    /* swatch: 16 original colours and 64 coarse colours above the picture,
       the 240 extra colours down both sides */
    st = (int)top - 200;                    /* first line of the 200-line screen */
    sl = ((int)w - 320) / 2;                /* first column of the screen */
    sidew = sl;
    swatch_top = (st >= 31);
    swatch_sides = (sidew >= 28 && st >= 0 && (int)top <= (int)h);
    lay_ok = 1; lay_top = swatch_top; lay_sides = swatch_sides; lay_st = st; lay_sl = sl; lay_sidew = sidew; lay_bot = (int)top;
    if (swatch_top) {
        cw = (w >= 392) ? 6 : 5;            /* 64 cells across: 384 or 320 pixels */
        ocw = cw * 4;                       /* 16 cells across, same total width */
        x0 = ((int)w - cw * 64) / 2;
        lay_x0 = x0; lay_cw = cw; lay_ocw = ocw;
        vx_box(p, stride, 0, 0, (int)w, st, 0);
        vx_box(p, stride, x0 - 1, 1, ocw * 16 + 2, 12, 11);   /* thin grey frame so the black cell shows */
        for (k = 0; k < 16; k++) {
            vx_box(p, stride, x0 + (int)k * ocw, 2, ocw, 10, (uint8_t)k);
        }
        for (g = 0; g < 8; g++) {
            for (k = 0; k < 8; k++) {
                unsigned int shade = 1 + (k * 27) / 7;
                vx_box(p, stride, x0 + (int)(g * 8 + k) * cw, 14, cw, 10,
                       (uint8_t)(VICTRIX_EXTRA_BASE + g * 30 + shade));
            }
        }
        {   /* the layer the keys act on, and a strip showing which layers are on */
            const char **names = vx_names;
            char buf[40];
            int sel = victrix_layer_sel, hid = (int)((victrix_hide_mask >> sel) & 1u), lx;
            unsigned int ly;

            snprintf(buf, sizeof(buf), "LAYER %s", victrix_obj_slot_active(sel) ? "OBJECT" : names[sel]);
            vx_text(p, stride, x0, 27, buf, 1);
            vx_text(p, stride, x0 + (int)(strlen(buf) + 1) * 4, 27, hid ? "HIDDEN" : "SHOWN", hid ? 10 : 13);
            vx_text(p, stride, x0 + 100, 27, "LINK", vx_link ? 13 : 2);
            for (ly = 0; ly < VX_NUM_LAYERS; ly++) {
                lx = x0 + 130 + (int)ly * 9;
                if ((int)ly == sel) {
                    vx_box(p, stride, lx - 1, 26, 9, 7, 1);
                    vx_box(p, stride, lx, 27, 7, 5, 0);
                }
                vx_box(p, stride, lx, 27, 7, 5, ((victrix_hide_mask >> ly) & 1u) ? 2 : 5);
            }
            {   /* (c) 2026 Mong00se: the 16 colours of the selected layer, what each one is painted as now; click one to pick it */
                unsigned int cc;
                int cx0 = x0 + VX_C16_X;

                for (cc = 0; cc < 16; cc++) {
                    if (vx_pick_layer == sel && vx_pick_col == (int)cc) {
                        vx_box(p, stride, cx0 + (int)cc * 7 - 1, 26, 8, 7, 1);
                        vx_box(p, stride, cx0 + (int)cc * 7, 27, 6, 5, 0);
                    }
                    if ((victrix_chide[sel] >> cc) & 1u) {
                        vx_box(p, stride, cx0 + (int)cc * 7, 27, 6, 5, 0);
                        vx_box(p, stride, cx0 + (int)cc * 7, 29, 6, 1, victrix_remap[sel][cc]);
                    } else {
                        vx_box(p, stride, cx0 + (int)cc * 7, 27, 6, 5, victrix_remap[sel][cc]);
                    }
                }
            }
        }
    }
    if (swatch_sides) {
        cellw = (sidew - 4) / 4;
        if (cellw > 8) {
            cellw = 8;
        }
        sy = st + 10;
        lay_cellw = cellw; lay_sy = sy;
        for (r = 0; r < 2; r++) {           /* r = 0 left side, r = 1 right side */
            sx = (r == 0) ? (sidew - 4 * cellw) / 2 : (int)w - sidew + (sidew - 4 * cellw) / 2;
            vx_box(p, stride, (r == 0) ? 0 : (int)w - sidew, st, sidew, 200, 0);
            for (g = 0; g < 4; g++) {
                for (k = 0; k < 30; k++) {
                    vx_box(p, stride, sx + (int)g * cellw, sy + (int)k * 6, cellw, 6,
                           (uint8_t)(VICTRIX_EXTRA_BASE + (r * 4 + g) * 30 + k));
                }
            }
        }
    }
}


/* ---- picking and painting -------------------------------------------------- */

void victrix_panel_view(uint8_t *p, uint8_t *drawbuf, unsigned int stride, unsigned int w, unsigned int h,
                        int screen_bottom, void *canvas)
{
    victrix_rewind_frame();
    victrix_cheat_frame();
    vx_p = p; vx_base = drawbuf; vx_stride = stride; vx_w = w; vx_h = h; vx_sb = screen_bottom;
    vx_canvas = (video_canvas_t *)canvas;
    victrix_freeze_poll();   /* the freeze happens here, at the end of a whole frame */
}

static int vx_slot_at(int x, int y)
{
    int r, sx, g, k;

    if (!lay_ok) {
        return -1;
    }
    if (lay_top) {
        if (y >= 2 && y < 12 && x >= lay_x0 && x < lay_x0 + 16 * lay_ocw) {
            return (x - lay_x0) / lay_ocw;
        }
        if (y >= 14 && y < 24 && x >= lay_x0 && x < lay_x0 + 64 * lay_cw) {
            int cell = (x - lay_x0) / lay_cw;
            return VICTRIX_EXTRA_BASE + (cell / 8) * 30 + 1 + ((cell % 8) * 27) / 7;
        }
    }
    if (lay_sides) {
        for (r = 0; r < 2; r++) {
            sx = (r == 0) ? (lay_sidew - 4 * lay_cellw) / 2 : (int)vx_w - lay_sidew + (lay_sidew - 4 * lay_cellw) / 2;
            if (x >= sx && x < sx + 4 * lay_cellw && y >= lay_sy && y < lay_sy + 180) {
                g = (x - sx) / lay_cellw;
                k = (y - lay_sy) / 6;
                return VICTRIX_EXTRA_BASE + (r * 4 + g) * 30 + k;
            }
        }
    }
    return -1;
}

static void vx_set_active(void)
{
    int l, c;

    victrix_remap_active = 0;
    for (l = 0; l < VX_NUM_LAYERS; l++) {
        for (c = 0; c < 16; c++) {
            if (victrix_remap[l][c] != c) {
                victrix_remap_active = 1;
            }
        }
    }
}

static void vx_remap_init(void)
{
    static int done = 0;
    int l, c;

    if (!done) {
        done = 1;
        for (l = 0; l < VX_NUM_LAYERS; l++) {
            for (c = 0; c < 16; c++) {
                victrix_remap[l][c] = (uint8_t)c;
            }
        }
    }
}

void victrix_panel_msg(const char *msg)
{
    snprintf(vx_msg, sizeof(vx_msg), "%s", msg ? msg : "");
}

void victrix_remap_touched(const char *msg)
{
    if (msg && msg[0]) {
        victrix_log("%s", msg);
    }
    vx_remap_init();
    snprintf(vx_msg, sizeof(vx_msg), "%s", msg ? msg : "");
    vx_pick_layer = vx_pick_col = -1;
    vx_set_active();
    victrix_panel_changed();
}

/* random colours: each layer gets one random hue column of the 256 palette, the shade follows how bright the original colour was */
void victrix_randomise(int everything)
{
    int l, c, hue, shade;
    unsigned char r, g, b;
    int lum[16];

    vx_remap_init();
    victrix_undo_push();
    for (c = 0; c < 16; c++) {
        victrix_palette_rgb((unsigned int)c, &r, &g, &b);
        lum[c] = (int)((299 * r + 587 * g + 114 * b) / 1000);
    }
    for (l = 0; l < VX_NUM_LAYERS; l++) {
        if (!everything && l != victrix_layer_sel) {
            continue;
        }
        hue = rand() % 8;
        for (c = 0; c < 16; c++) {
            shade = lum[c] * 29 / 255;
            victrix_remap[l][c] = (uint8_t)(VICTRIX_EXTRA_BASE + hue * 30 + shade);
        }
    }
    vx_pick_layer = vx_pick_col = -1;
    snprintf(vx_msg, sizeof(vx_msg), everything ? "RANDOM COLOURS EVERYWHERE" : "RANDOM COLOURS FOR %s", vx_names[victrix_layer_sel]);
    vx_set_active();
    victrix_panel_changed();
}

void victrix_panel_reset_colours(int everything)
{
    int l, c;

    vx_remap_init();
    victrix_undo_push();
    for (l = 0; l < VX_NUM_LAYERS; l++) {
        if (everything || l == victrix_layer_sel) {
            for (c = 0; c < 16; c++) {
                if (everything || vx_pick_layer != l || vx_pick_col < 0 || c == vx_pick_col) {
                    victrix_remap[l][c] = (uint8_t)c;
                }
            }
        }
    }
    vx_msg[0] = 0;
    vx_set_active();
    victrix_panel_changed();
}

/* a frozen picture is drawn again from the planes with the new colours */
void victrix_panel_changed(void)
{
    unsigned int x, y;
    size_t base;

    if (!victrix_is_frozen() || vx_p == NULL || vx_base == NULL || victrix_tag_frame == NULL) {
        return;
    }
    base = (size_t)(vx_p - vx_base);
    for (y = 0; y < vx_h; y++) {
        for (x = 0; x < vx_w; x++) {
            size_t i = base + (size_t)y * vx_stride + x;
            if (i < victrix_tag_size) {
                vx_p[(size_t)y * vx_stride + x] = victrix_final_colour(victrix_tag_frame[i], victrix_col_frame[i],
                                                                         victrix_btag_frame[i], victrix_bcol_frame[i]);
            }
        }
    }
    victrix_panel_draw(vx_p, vx_stride, vx_w, vx_h, vx_sb);
    if (vx_canvas != NULL) {
        video_canvas_refresh_all(vx_canvas);
    }
}



/* ---- (c) 2026 Mong00se: OBJECTS - moving characters get their own layer ---------------------------------
 * The 40x25 text cells are hashed while each line is drawn (graphics/background pixels only; what a sprite
 * covers is taken from the layer under it). At the end of a frame a cell counts as "moving" when it keeps
 * changing and is not what it settled to when it stopped changing (its base). Moving cells that touch are
 * one object; an object keeps its layer from frame to frame by overlapping where it was, and uses a sprite
 * layer no real sprite has used for a while (counted from sprite 7 down). Page changes reset everything. */
#define VXO_C 40
#define VXO_R 25
#define VXO_N (VXO_C * VXO_R)
static uint32_t vxo_cur[VXO_N], vxo_prev[VXO_N], vxo_base[VXO_N];
static uint8_t vxo_act[VXO_N], vxo_stab[VXO_N], vxo_map[VXO_N], vxo_pmap[VXO_N];
static int vxo_on = 1;
static unsigned int vxo_seen = 0;               /* sprite layers (tag bits) seen this frame */
static int vxo_age[VX_NUM_LAYERS];              /* frames since a real sprite used that layer */
static unsigned int vxo_used = 0;               /* layers an object has right now (bits) */

int victrix_obj_slot_active(int layer)
{
    return vxo_on && layer >= VX_TAG_SPR0 && layer < VX_NUM_LAYERS && ((vxo_used >> layer) & 1u);
}

void victrix_obj_toggle(void)
{
    vxo_on = !vxo_on;
    if (!vxo_on) {
        memset(vxo_map, 0, sizeof(vxo_map)); memset(vxo_pmap, 0, sizeof(vxo_pmap)); vxo_used = 0;
    }
    victrix_panel_msg(vxo_on ? "OBJECTS ON: MOVING THINGS GET OWN LAYER" : "OBJECTS OFF");
    victrix_panel_changed();
}

/* called for every drawn line piece: cy = line inside the 200-line screen, chars xs..xe of the line,
   left = border chars left of the screen, dest = the pixels in the draw buffer, tf = tag frame, t/c/bt/bc = the planes */
void victrix_obj_line(int cy, unsigned int xs, unsigned int xe, int left, uint8_t *dest, uint8_t *tf,
                      const uint8_t *t, const uint8_t *c, const uint8_t *bt, const uint8_t *bc)
{
    unsigned int i, n = (xe - xs + 1) * 8;

    for (i = 0; i < n; i++) {
        uint8_t tag = t[i], col = c[i];

        if (tag >= VX_TAG_SPR0) {
            vxo_seen |= 1u << tag;
            tag = bt[i]; col = bc[i];
        }
        if (cy >= 0 && cy < 200) {
            int cx = (int)((xs * 8 + i) / 8) - left;

            if (cx >= 0 && cx < VXO_C) {
                int cell = (cy / 8) * VXO_C + cx;

                vxo_cur[cell] = (vxo_cur[cell] ^ (uint32_t)((tag << 4) | (col & 15))) * 16777619u;
                if (vxo_on && vxo_map[cell] && t[i] == VX_TAG_GFX) {      /* a graphics pixel of a moving object */
                    uint8_t nt = vxo_map[cell];

                    tf[i] = nt;
                    dest[i] = victrix_final_colour(nt, c[i], bt[i], bc[i]);
                }
            }
        }
    }
}

void victrix_obj_frame(void)
{
    int cell, k, nchg = 0, ncomp = 0;
    static uint8_t flag[VXO_N], vis[VXO_N];
    static int stack[VXO_N];
    uint8_t taken[VX_NUM_LAYERS];

    for (k = 0; k < VX_NUM_LAYERS; k++) {
        vxo_age[k] = ((vxo_seen >> k) & 1u) ? 0 : (vxo_age[k] < 100000 ? vxo_age[k] + 1 : vxo_age[k]);
    }
    vxo_seen = 0;
    memset(flag, 0, sizeof(flag)); memset(vis, 0, sizeof(vis)); memset(taken, 0, sizeof(taken));
    for (cell = 0; cell < VXO_N; cell++) {
        nchg += (vxo_cur[cell] != vxo_prev[cell]);
    }
    if (nchg > 300) {                            /* a whole page changed: learn the new backdrop from scratch */
        for (cell = 0; cell < VXO_N; cell++) {
            vxo_base[cell] = vxo_cur[cell]; vxo_act[cell] = 0; vxo_stab[cell] = 0;
        }
        memset(vxo_map, 0, sizeof(vxo_map)); memset(vxo_pmap, 0, sizeof(vxo_pmap)); vxo_used = 0;
        goto done;
    }
    for (cell = 0; cell < VXO_N; cell++) {
        if (vxo_cur[cell] != vxo_prev[cell]) {
            vxo_act[cell] = (uint8_t)(vxo_act[cell] + 4 > 24 ? 24 : vxo_act[cell] + 4);
            vxo_stab[cell] = 0;
        } else {
            if (vxo_act[cell]) { vxo_act[cell]--; }
            if (vxo_stab[cell] < 255) { vxo_stab[cell]++; }
            if (vxo_stab[cell] >= 60) { vxo_base[cell] = vxo_cur[cell]; }
        }
        flag[cell] = (uint8_t)(vxo_on && vxo_act[cell] >= 2 && vxo_cur[cell] != vxo_base[cell]);
    }
    memset(vxo_map, 0, sizeof(vxo_map));
    vxo_used = 0;
    for (cell = 0; cell < VXO_N && vxo_on; cell++) {
        int sp = 0, members[VXO_N], nm = 0, votes[VX_NUM_LAYERS], best = 0, bestv = 0, slot = 0;

        if (!flag[cell] || vis[cell]) { continue; }
        memset(votes, 0, sizeof(votes));
        stack[sp++] = cell; vis[cell] = 1;
        while (sp > 0) {
            int cc = stack[--sp], cx = cc % VXO_C, cy = cc / VXO_C, dx, dy;

            members[nm++] = cc;
            for (dy = -1; dy <= 1; dy++) {
                for (dx = -1; dx <= 1; dx++) {
                    int nx = cx + dx, ny = cy + dy, nc;

                    if (nx < 0 || nx >= VXO_C || ny < 0 || ny >= VXO_R) { continue; }
                    nc = ny * VXO_C + nx;
                    if (vxo_pmap[nc]) { votes[vxo_pmap[nc]]++; }
                    if (flag[nc] && !vis[nc]) { vis[nc] = 1; stack[sp++] = nc; }
                }
            }
        }
        if (nm < 2) { continue; }                /* a lone changed cell is flicker, not an object */
        for (k = VX_TAG_SPR0; k < VX_NUM_LAYERS; k++) {
            if (votes[k] > bestv && !taken[k]) { bestv = votes[k]; best = k; }
        }
        if (best) {
            slot = best;
        } else {
            for (k = VX_NUM_LAYERS - 1; k >= VX_TAG_SPR0; k--) {
                if (!taken[k] && vxo_age[k] > 120) { slot = k; break; }
            }
        }
        if (!slot) { continue; }
        taken[slot] = 1; ncomp++; vxo_used |= 1u << slot;
        while (nm > 0) { vxo_map[members[--nm]] = (uint8_t)slot; }
    }
done:
    memcpy(vxo_pmap, vxo_map, sizeof(vxo_map));
    memcpy(vxo_prev, vxo_cur, sizeof(vxo_cur));
    memset(vxo_cur, 0, sizeof(vxo_cur));
    (void)ncomp;
}


/* ---- (c) 2026 Mong00se: hide single colours inside a layer ---- */
uint16_t victrix_chide[VX_NUM_LAYERS];
int victrix_chide_any = 0;

static void vx_chide_recount(void)
{
    int l;

    victrix_chide_any = 0;
    for (l = 0; l < VX_NUM_LAYERS; l++) {
        if (victrix_chide[l]) { victrix_chide_any = 1; }
    }
}

void victrix_chide_clear(void)
{
    memset(victrix_chide, 0, sizeof(victrix_chide));
    victrix_chide_any = 0;
}

int victrix_colour_hide_toggle(void)
{
    char m[48];

    if (vx_pick_layer != victrix_layer_sel || vx_pick_col < 0) {
        return 0;                                  /* no colour picked: Space hides the whole layer as before */
    }
    victrix_chide[victrix_layer_sel] ^= (uint16_t)(1u << vx_pick_col);
    vx_chide_recount();
    snprintf(m, sizeof(m), "COLOUR %d %s", vx_pick_col, ((victrix_chide[victrix_layer_sel] >> vx_pick_col) & 1u) ? "HIDDEN" : "SHOWN");
    victrix_panel_msg(m);
    victrix_panel_changed();
    return 1;
}

int victrix_colour_solo(void)
{
    uint16_t want;

    if (vx_pick_layer != victrix_layer_sel || vx_pick_col < 0) {
        return 0;
    }
    want = (uint16_t)(0xFFFFu & ~(1u << vx_pick_col));
    if (victrix_chide[victrix_layer_sel] == want && victrix_hide_mask == (((1u << VX_NUM_LAYERS) - 1u) & ~(1u << victrix_layer_sel))) {
        victrix_chide_clear(); victrix_hide_mask = 0;
        victrix_panel_msg("ALL BACK");
    } else {
        victrix_chide_clear();
        victrix_chide[victrix_layer_sel] = want;
        victrix_hide_mask = ((1u << VX_NUM_LAYERS) - 1u) & ~(1u << victrix_layer_sel);
        vx_chide_recount();
        victrix_panel_msg("ONLY THIS COLOUR SHOWN");
    }
    victrix_panel_changed();
    return 1;
}


/* (c) 2026 Mong00se: the rewind bar - full = now, empty = 30 seconds ago; drawn in the lower border while F5 is held */
void victrix_rewind_overlay(uint8_t *p, unsigned int stride, unsigned int w, unsigned int h, int screen_bottom)
{
    int back, span, bw = 300, x0, y0, fill, secs;
    char buf[40];

    if (!victrix_rewind_state(&back, &span) || w < 320 || screen_bottom < 0 || (unsigned int)screen_bottom + 16 > h) {
        return;
    }
    x0 = ((int)w - bw) / 2;
    y0 = screen_bottom + 8;
    vx_box(p, stride, x0 - 2, y0 - 2, bw + 4, 12, 0);
    vx_box(p, stride, x0 - 1, y0 - 1, bw + 2, 10, 11);
    vx_box(p, stride, x0, y0, bw, 8, 0);
    fill = span > 0 ? (bw * (span - back)) / span : bw;
    vx_box(p, stride, x0, y0, fill, 8, back > 0 ? 7 : 5);
    secs = back / 2;
    snprintf(buf, sizeof(buf), back > 0 ? "REWIND -%d S  LET GO TO PLAY FROM HERE" : "NOW  HOLD F5 TO GO BACK", secs);
    vx_text(p, stride, x0, y0 + 11, buf, 1);
}

/* one colour of one layer gets a slot; with the link on, graphics and all sprites follow (border and background never do) */
static void vx_assign(int layer, int col, int slot)
{
    int l;

    victrix_remap[layer][col] = (uint8_t)slot;
    if (vx_link && (layer == VX_TAG_GFX || layer >= VX_TAG_SPR0)) {
        victrix_remap[VX_TAG_GFX][col] = (uint8_t)slot;
        for (l = VX_TAG_SPR0; l < VX_NUM_LAYERS; l++) {
            victrix_remap[l][col] = (uint8_t)slot;
        }
    }
}


/* Enter: the picked colour's slot goes to ALL 16 colours of the selected layer (the keyboard version of shift+click) */
void victrix_kb_whole(void)
{
    int layer = victrix_layer_sel, col, c, slot;

    vx_remap_init();
    col = (vx_pick_layer == layer && vx_pick_col >= 0) ? vx_pick_col : 0;
    slot = victrix_remap[layer][col];
    victrix_undo_push();
    for (c = 0; c < 16; c++) {
        victrix_remap[layer][c] = (uint8_t)slot;
    }
    vx_set_active();
    victrix_panel_msg("WHOLE LAYER GETS THIS COLOUR");
    victrix_panel_changed();
}

void victrix_link_toggle(void)
{
    vx_link = !vx_link;
    victrix_panel_msg(vx_link ? "CARRY ON: COLOURS FOLLOW IN ALL LAYERS" : "CARRY ON OFF: THIS LAYER ONLY");
    victrix_panel_changed();
}

/* keyboard only: left/right = colour 0..15 of the layer, up/down = shade, shift+left/right = hue column */
void victrix_kb_move(int dcol, int dshade, int dhue)
{
    int layer = victrix_layer_sel, col, slot, hue, shade;

    vx_remap_init();
    if (vx_pick_layer != layer || vx_pick_col < 0) {
        vx_pick_layer = layer;
        vx_pick_col = 0;
    }
    vx_msg[0] = 0;
    if (dcol) {
        vx_pick_col = (vx_pick_col + dcol) & 15;
        victrix_panel_changed();
        return;
    }
    col = vx_pick_col;
    slot = victrix_remap[layer][col];
    if (slot < VICTRIX_EXTRA_BASE) {
        hue = 0; shade = 15;                         /* still an original colour: start from the middle of the grey column */
    } else {
        hue = (slot - VICTRIX_EXTRA_BASE) / 30; shade = (slot - VICTRIX_EXTRA_BASE) % 30;
    }
    shade += dshade; shade = shade < 0 ? 0 : (shade > 29 ? 29 : shade);
    hue = (hue + dhue + 8) & 7;
    victrix_undo_push();
    vx_assign(layer, col, VICTRIX_EXTRA_BASE + hue * 30 + shade);
    vx_set_active();
    victrix_panel_changed();
}

void victrix_panel_click(int x, int y, int shift)
{
    int slot, layer, c;

    vx_remap_init();
    if (!victrix_panel_open || !lay_ok) {
        return;
    }
    if (vx_slider_on && y >= vx_sly - 1 && y <= vx_sly + 6) {          /* a slider bar: set that channel */
        int ch;

        for (ch = 0; ch < 3; ch++) {
            if (x >= vx_slx[ch] && x < vx_slx[ch] + VX_SLW) {
                unsigned char rgb[3];
                int v = ((x - vx_slx[ch] - 1) * 255) / (VX_SLW - 3);

                v = v < 0 ? 0 : (v > 255 ? 255 : v);
                victrix_palette_rgb((unsigned int)vx_slot, &rgb[0], &rgb[1], &rgb[2]);
                rgb[ch] = (unsigned char)v;
                victrix_custom_set((unsigned int)vx_slot, rgb[0], rgb[1], rgb[2]);
                if (!vx_ov_set[vx_slot]) {
                    vx_ov[vx_slot][0] = rgb[0]; vx_ov[vx_slot][1] = rgb[1]; vx_ov[vx_slot][2] = rgb[2];
                    vx_ov_set[vx_slot] = 1;
                }
                vx_palette_rebuild();
                victrix_panel_changed();
                return;
            }
        }
    }
    if (lay_top && y >= 26 && y < 33 && x >= lay_x0 + VX_C16_X && x < lay_x0 + VX_C16_X + 112) {   /* 16-colour strip: pick that colour */
        vx_msg[0] = 0;
        vx_pick_layer = victrix_layer_sel;
        vx_pick_col = (x - lay_x0 - VX_C16_X) / 7;
        victrix_panel_changed();
        return;
    }
    vx_msg[0] = 0;
    slot = vx_slot_at(x, y);
    if (slot >= 0) {                               /* a swatch cell: set the colour */
        layer = victrix_layer_sel;
        victrix_undo_push();
        if (!shift && vx_pick_layer == layer && vx_pick_col >= 0) {
            vx_assign(layer, vx_pick_col, slot);
        } else {
            for (c = 0; c < 16; c++) {
                victrix_remap[layer][c] = (uint8_t)slot;
            }
        }
        vx_set_active();
        victrix_panel_changed();
        return;
    }
    if (x >= lay_sl && x < lay_sl + 320 && y >= lay_st && y < lay_bot && victrix_tag_frame != NULL
        && vx_p != NULL && vx_base != NULL) {      /* the picture: pick what is under the pointer */
        size_t i = (size_t)(vx_p - vx_base) + (size_t)y * vx_stride + (size_t)x;
        unsigned int tag, col, hm = VICTRIX_ACTIVE_HIDE_MASK();

        if (i >= victrix_tag_size) {
            return;
        }
        tag = victrix_tag_frame[i];
        col = victrix_col_frame[i];
        if (hm & (1u << tag)) {
            tag = victrix_btag_frame[i];
            col = victrix_bcol_frame[i];
        }
        if (tag < VX_NUM_LAYERS) {
            victrix_layer_sel = (int)tag;
            vx_pick_layer = (int)tag;
            vx_pick_col = (int)(col & 15);
        }
        victrix_panel_changed();
    }
}


/* ---- RGB editor: exact colours for the extra slots 16..255 ---- */

static void vx_palette_rebuild(void)
{
    if (vx_canvas != NULL) {
        video_color_update_palette(vx_canvas);
        if (victrix_is_frozen()) {
            victrix_panel_changed();            /* frozen: repaint the held picture first, so a live frame never shows (c) 2026 Mong00se */
        } else {
            video_canvas_refresh_all(vx_canvas);
        }
    }
}

void victrix_custom_set(unsigned int idx, unsigned char r, unsigned char g, unsigned char b)
{
    unsigned char dr, dg, db;

    if (idx < VICTRIX_EXTRA_BASE || idx > 255) {
        return;
    }
    vx_ov_set[idx] = 0;
    vx_default_rgb(idx, &dr, &dg, &db);
    if (dr == r && dg == g && db == b) {
        return;                                 /* same as the built in colour: nothing to keep */
    }
    vx_ov[idx][0] = r; vx_ov[idx][1] = g; vx_ov[idx][2] = b;
    vx_ov_set[idx] = 1;
}

void victrix_custom_clear(void)
{
    int i, any = 0;

    for (i = 0; i < 256; i++) {
        any |= vx_ov_set[i];
        vx_ov_set[i] = 0;
    }
    if (any) {
        vx_palette_rebuild();
    }
}

/* the slot being edited: the colour picked in the picture, or the first colour of the layer */
void victrix_edit_colour(int dr, int dg, int db, int reset)
{
    int slot, col;
    unsigned char r, g, b;
    char m[64];

    vx_remap_init();
    col = (vx_pick_layer == victrix_layer_sel && vx_pick_col >= 0) ? vx_pick_col : 0;
    slot = victrix_remap[victrix_layer_sel][col];
    if (slot < VICTRIX_EXTRA_BASE) {
        victrix_panel_msg("CLICK A SWATCH COLOUR FIRST, THEN EDIT IT");
        return;
    }
    if (reset) {
        vx_ov_set[slot] = 0;
        victrix_panel_msg("COLOUR RESET");
    } else {
        int nr, ng, nb;
        victrix_palette_rgb((unsigned int)slot, &r, &g, &b);
        nr = r + dr; ng = g + dg; nb = b + db;
        nr = nr < 0 ? 0 : (nr > 255 ? 255 : nr);
        ng = ng < 0 ? 0 : (ng > 255 ? 255 : ng);
        nb = nb < 0 ? 0 : (nb > 255 ? 255 : nb);
        victrix_custom_set((unsigned int)slot, (unsigned char)nr, (unsigned char)ng, (unsigned char)nb);
        if (!vx_ov_set[slot]) {                 /* back on the built in value: store it anyway while editing */
            vx_ov[slot][0] = (uint8_t)nr; vx_ov[slot][1] = (uint8_t)ng; vx_ov[slot][2] = (uint8_t)nb;
            vx_ov_set[slot] = 1;
        }
        snprintf(m, sizeof(m), "RGB %d %d %d", nr, ng, nb);
        victrix_panel_msg(m);
    }
    vx_palette_rebuild();
    victrix_panel_changed();
}

void victrix_panel_rebuild_palette(void)
{
    vx_palette_rebuild();
}
