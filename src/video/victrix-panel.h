/* victrix-panel.h - (c) 2026 Mong00se. GPL v2 or later. */
#ifndef VICE_VICTRIX_PANEL_H
#define VICE_VICTRIX_PANEL_H
#include "types.h"
extern int victrix_panel_open;
void victrix_panel_toggle(void);
/* 256-colour palette: slots 0-15 are the C64 colours, 16-255 are Victrix256 extras (8 hue columns x 30 shades) */
#define VICTRIX_EXTRA_BASE 16
void victrix_custom_set(unsigned int idx, unsigned char r, unsigned char g, unsigned char b);
void victrix_custom_clear(void);
void victrix_panel_rebuild_palette(void);
void victrix_edit_colour(int dr, int dg, int db, int reset);
void victrix_link_toggle(void);
void victrix_kb_whole(void);
void victrix_rewind_hold(int down);
int victrix_rewind_state(int *back, int *span);
void victrix_rewind_overlay(uint8_t *p, unsigned int stride, unsigned int w, unsigned int h, int screen_bottom);
void victrix_obj_toggle(void);
int victrix_obj_slot_active(int layer);
void victrix_obj_frame(void);
void victrix_obj_line(int cy, unsigned int xs, unsigned int xe, int left, uint8_t *dest, uint8_t *tf,
                      const uint8_t *t, const uint8_t *c, const uint8_t *bt, const uint8_t *bc);
void victrix_kb_move(int dcol, int dshade, int dhue);
void victrix_palette_rgb(unsigned int idx, unsigned char *r, unsigned char *g, unsigned char *b);
void victrix_panel_draw(uint8_t *p, unsigned int stride, unsigned int w, unsigned int h, int screen_bottom);

/* per-pixel layer tags: what produced each pixel of the picture */
#define VX_TAG_BORDER 0
#define VX_TAG_BG     1
#define VX_TAG_GFX    2
#define VX_TAG_SPR0   3   /* sprites 0..7 = 3..10 */
#define VX_NUM_LAYERS 11
extern unsigned int victrix_hide_mask;  /* bit n set = layer (tag) n hidden */
extern int victrix_layer_sel;           /* layer the keys act on, 0..10 */
/* keys: 1 next, 2 previous, 3 hide/show, 4 solo, 5 all on, 6 close, 7 freeze, 8 put back, 9 put all back. Returns 1 if used. */
int victrix_panel_key(int code);
/* the mask that is applied to the picture: only while the panel is open */
#define VICTRIX_ACTIVE_HIDE_MASK() (victrix_panel_open ? victrix_hide_mask : 0u)
extern uint8_t *victrix_tag_frame;      /* planes, same layout as the draw buffer: top layer, its colour, */
extern uint8_t *victrix_col_frame;      /* the layer under the sprites and its colour */
extern uint8_t *victrix_btag_frame;
extern uint8_t *victrix_bcol_frame;
extern size_t victrix_tag_size;
void victrix_tag_ensure(size_t size);

/* repaint table: (layer, original colour 0-15) -> palette slot 0-255 */
extern uint8_t victrix_remap[VX_NUM_LAYERS][16];
extern int victrix_remap_active;
extern int victrix_compare;            /* O: show the original colours while held on / until pressed again */
extern uint16_t victrix_chide[VX_NUM_LAYERS];   /* bit c set = C64 colour c of that layer hidden */
extern int victrix_chide_any;
int victrix_colour_hide_toggle(void);   /* Space with a colour picked: hide/show just that colour */
int victrix_colour_solo(void);          /* S with a colour picked */
void victrix_chide_clear(void);
static inline uint8_t victrix_final_colour(uint8_t tag, uint8_t col, uint8_t btag, uint8_t bcol)
{
    unsigned int hm = VICTRIX_ACTIVE_HIDE_MASK();
    int ch = victrix_panel_open && victrix_chide_any;   /* (c) 2026 Mong00se: single colours hidden inside a layer */

    int act = victrix_remap_active && !victrix_compare;

    if (!hm && !act && !ch) {
        return col;
    }
    if ((hm & (1u << tag)) || (ch && ((victrix_chide[tag] >> (col & 15)) & 1u))) {   /* hidden: what is under it shows, if that is hidden too it is black */
        tag = btag;
        col = bcol;
        if ((hm & (1u << tag)) || (ch && ((victrix_chide[tag] >> (col & 15)) & 1u))) {
            return 0;
        }
    }
    return act ? victrix_remap[tag][col & 15] : col;
}

/* the frame the panel was last drawn on, for clicks and for redrawing a frozen frame */
void victrix_panel_view(uint8_t *p, uint8_t *drawbuf, unsigned int stride, unsigned int w, unsigned int h,
                        int screen_bottom, void *canvas);
void victrix_panel_click(int x, int y, int shift);   /* left click at picture position x, y */
void victrix_panel_changed(void);                     /* something changed: redraw a frozen frame */
void victrix_panel_reset_colours(int everything);
int victrix_is_frozen(void);
void victrix_freeze_toggle(void);
void victrix_freeze_poll(void);

/* undo / redo of the colour changes, and the packs (a pack = the colours for one game, see docs/VICTRIX256-PACK-FORMAT.md) */
void victrix_undo_push(void);          /* call BEFORE the remap table is changed */
void victrix_undo(void);
void victrix_redo(void);
void victrix_palette_export(void);     /* E: <config>/victrix256/palettes/<game>.gpl */
void victrix_palette_import(void);     /* I */
void victrix_crt_next(void);           /* V: next CRT preset */
void victrix_cheat_toggle(void);       /* K */
void victrix_cheat_frame(void);
void victrix_cheat_find(int mode);     /* [ snapshot, ] down, ; same, ' up */
void victrix_shot(void);               /* <config>/victrix256/shots/<game>-NNN.png */
void victrix_pack_save(void);          /* <config>/victrix256/packs/<game>.vxp */
void victrix_pack_load(int quiet);
void victrix_game_set(const char *file_name);   /* a new game was started: raw colours, then its pack if there is one */
void victrix_remap_touched(const char *msg);    /* the table changed from outside the panel: redraw, show msg */
void victrix_rewind_frame(void);                /* once a frame: snapshot every half second */
void victrix_rewind_step(void);                 /* back about a second */
void victrix_panel_msg(const char *msg);        /* a line in the panel's status line */
void victrix_randomise(int everything);  /* X: random colours for the picked layer, shift X: everywhere */
#endif
