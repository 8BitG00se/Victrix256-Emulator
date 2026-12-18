/* victrix-ui.c - panel open/close state; part of every emulator binary so the
 * keyboard handler links in all of them (c) 2026 Mong00se. GPL v2 or later. */
#include "vice.h"
#include "video/victrix-panel.h"
#include "ui.h"
#include "victrix-log.h"

int victrix_panel_open = 0;

void victrix_panel_toggle(void)
{
    victrix_panel_open ^= 1;
    victrix_log("panel %s", victrix_panel_open ? "opened" : "closed");
    if (!victrix_panel_open && victrix_is_frozen()) {
        victrix_freeze_toggle();   /* closing the panel gives the game back */
    }
}

unsigned int victrix_hide_mask = 0;
int victrix_layer_sel = 0;

int victrix_panel_key(int code)
{
    unsigned int all = (1u << VX_NUM_LAYERS) - 1u;

    if (!victrix_panel_open) {
        return 0;
    }
    switch (code) {
        case 1:
            victrix_layer_sel = (victrix_layer_sel + 1) % VX_NUM_LAYERS;
            victrix_panel_changed();
            return 1;
        case 2:
            victrix_layer_sel = (victrix_layer_sel + VX_NUM_LAYERS - 1) % VX_NUM_LAYERS;
            victrix_panel_changed();
            return 1;
        case 3:
            if (victrix_colour_hide_toggle()) {
                return 1;
            }
            victrix_hide_mask ^= 1u << victrix_layer_sel;
            victrix_panel_changed();
            return 1;
        case 4:   /* solo: hide all but this one; again = all on */
            if (victrix_colour_solo()) {
                return 1;
            }
            if (victrix_hide_mask == (all & ~(1u << victrix_layer_sel))) {
                victrix_hide_mask = 0;
            } else {
                victrix_hide_mask = all & ~(1u << victrix_layer_sel);
            }
            victrix_panel_changed();
            return 1;
        case 5:
            victrix_chide_clear();
            victrix_hide_mask = 0;
            victrix_panel_changed();
            return 1;
        case 6:
            victrix_panel_open = 0;
            if (victrix_is_frozen()) {
                victrix_freeze_toggle();   /* closing the panel gives the game back */
            }
            victrix_panel_changed();
            return 1;
        case 7:
            victrix_freeze_toggle();
            return 1;
        case 8:
            victrix_panel_reset_colours(0);
            return 1;
        case 9:
            victrix_panel_reset_colours(1);
            return 1;
        case 10:
            victrix_pack_save();
            return 1;
        case 11:
            victrix_pack_load(0);
            return 1;
        case 12:
            victrix_undo();
            return 1;
        case 13:
            victrix_redo();
            return 1;
        case 14:
            victrix_rewind_step();
            return 1;
        case 17:
            victrix_compare ^= 1;
            victrix_remap_touched(victrix_compare ? "ORIGINAL COLOURS - PRESS O FOR YOURS" : "YOUR COLOURS");
            return 1;
        case 18: victrix_edit_colour(-8, 0, 0, 0); return 1;
        case 19: victrix_edit_colour(8, 0, 0, 0); return 1;
        case 20: victrix_edit_colour(0, -8, 0, 0); return 1;
        case 21: victrix_edit_colour(0, 8, 0, 0); return 1;
        case 22: victrix_edit_colour(0, 0, -8, 0); return 1;
        case 23: victrix_edit_colour(0, 0, 8, 0); return 1;
        case 24: victrix_edit_colour(0, 0, 0, 1); return 1;
        case 26: victrix_cheat_toggle(); return 1;
        case 27: victrix_cheat_find(0); return 1;
        case 28: victrix_cheat_find(1); return 1;
        case 29: victrix_cheat_find(2); return 1;
        case 30: victrix_cheat_find(3); return 1;
        case 31: victrix_palette_export(); return 1;
        case 32: victrix_palette_import(); return 1;
        case 33: victrix_crt_next(); return 1;
        case 34: victrix_kb_move(-1, 0, 0); return 1;
        case 35: victrix_kb_move(1, 0, 0); return 1;
        case 36: victrix_kb_move(0, 1, 0); return 1;
        case 37: victrix_kb_move(0, -1, 0); return 1;
        case 38: victrix_kb_move(0, 0, -1); return 1;
        case 39: victrix_kb_move(0, 0, 1); return 1;
        case 40: victrix_link_toggle(); return 1;
        case 41: victrix_kb_whole(); return 1;
        case 42: victrix_obj_toggle(); return 1;
        case 25:
            victrix_shot();
            return 1;
        case 15:
            victrix_randomise(0);
            return 1;
        case 16:
            victrix_randomise(1);
            return 1;
        default:
            return 0;
    }
}

/* freeze: asked for by the key, done at the end of the next whole frame so the picture is complete */
static int victrix_frozen = 0;
static int victrix_freeze_req = 0;

int victrix_is_frozen(void)
{
    if (victrix_frozen && !ui_pause_active()) {
        victrix_frozen = 0;
    }
    return victrix_frozen;
}

void victrix_freeze_toggle(void)
{
    victrix_log(victrix_is_frozen() ? "unfreeze" : "freeze asked");
    if (victrix_is_frozen()) {
        victrix_frozen = 0;
        ui_pause_disable();
    } else {
        victrix_freeze_req = 1;
    }
}

void victrix_freeze_poll(void)
{
    if (victrix_freeze_req) {
        victrix_freeze_req = 0;
        victrix_frozen = 1;
        ui_pause_enable();
    }
}
