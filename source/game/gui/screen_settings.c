/*
	Copyright (c) 2023 ByteBit/xtreme8000

	This file is part of CavEX.

	CavEX is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	CavEX is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with CavEX.  If not, see <http://www.gnu.org/licenses/>.


#include "../../graphics/gui_util.h"
#include "../../network/level_archive.h"
#include "../../network/server_interface.h"
#include "../../platform/gfx.h"
#include "../../sound/sounds.h"
#include "../../platform/input.h"
#include "../../stack.h"
#include "../../util.h"
#include "../game_state.h"
#include "screen.h"

#include <assert.h>
#include <wiiuse/wpad.h>
#include <m-lib/m-string.h>
#include <string.h>


static size_t gui_selection;

static int start_x;
static int start_y;
static int btn_w;
static int btn_h;
static int btn_gap;
static const int btn_n = 8;

static char *labels[8] = { "Mine:", "Place:",  "Jump:", "Sneak:", "Inventory:", "Scroll-left:", "Scroll-right:", "ScreenShot:"};

static const enum input_button row_actions[8] = {
    IB_ACTION1, IB_ACTION2,
    IB_JUMP, IB_SNEAK, IB_INVENTORY,
    IB_SCROLL_LEFT, IB_SCROLL_RIGHT, IB_SCREENSHOT,
};

static void screen_settings_reset(struct screen* s, int width, int height) {
	input_pointer_enable(true);
    gui_selection = 0;

    btn_w   = 250;
    btn_h   = 32;
    btn_gap = 3;

    int total_h = btn_n * btn_h + (btn_n - 1) * btn_gap;
    start_x = (width  - btn_w) / 5;
    start_y = (height - total_h) / 4;
}

static void screen_settings_update(struct screen* s, float dt) {

    if ((input_pressed(IB_GUI_UP) || input_pressed(IB_JS_GUI_UP))
        && gui_selection > 0)
        gui_selection--;


    if ((input_pressed(IB_GUI_DOWN) || input_pressed(IB_JS_GUI_DOWN))
        && gui_selection < btn_n - 1)
        gui_selection++;


    if (input_pressed(IB_GUI_CLICK)) {
        sound_button(true);


		if (gui_selection == 0) {
			sound_button(true);
			screen_set(&screen_select_world);
		}else if (gui_selection == 1) {
			sound_button(true);
		screen_set(&screen_settings);
		}else if (gui_selection == 2) {
			sound_button(true);
			screen_set(&screen_screenshots);
		}


    }

    if (input_pressed(IB_HOME)) {
		sound_button(true);
		screen_set(&screen_main);
	}
}
static void screen_settings_render2D(struct screen* s, int width, int height) {
	gutil_bg();

	expansion_t e;
	WPAD_Expansion(WPAD_CHAN_0, &e);

	if(e.type == WPAD_EXP_NUNCHUK) {
		gutil_text((width - gutil_font_width("Wiimote", 16))-20,
			   height / 2 - 40, "Wiimote", 16, true);

	}else if(e.type == WPAD_EXP_CLASSIC) {
		gutil_text((width - gutil_font_width("Wii Classic Controller", 16))-20,
			   height / 2 - 40, "Wii Classic Controller", 16, true);

	}else if(e.type == EXP_NONE) {
		gutil_text((width - gutil_font_width("GameCube", 16))-20,
			   height / 2 - 40, "GameCube", 16, true);

	}

	gfx_texture(false);
	for (int i = 0; i < btn_n; i++) {
		int bx = start_x;
		int by = start_y + i * (btn_h + btn_gap);

		int is_sel = (i == (int)gui_selection);

		int fr = is_sel ? 150 : 139;
		int fg = is_sel ? 195 : 139;
		int fb = is_sel ? 255 : 139;
		int hr = is_sel ? 210 : 180;
		int hg = is_sel ? 235 : 180;
		int hb = is_sel ? 255 : 180;
		int sr = is_sel ? 70  : 80;
		int sg = is_sel ? 110 : 80;
		int sb = is_sel ? 180 : 80;

		gutil_texquad_col(bx-1, by-1, 0,0,0,0, btn_w+2, btn_h+2, 0, 0, 0, 255);
		gutil_texquad_col(bx, by, 0,0,0,0, btn_w, btn_h, fr, fg, fb, 255);
		gutil_texquad_col(bx, by, 0,0,0,0, btn_w, 1, hr, hg, hb, 255);
		gutil_texquad_col(bx, by, 0,0,0,0, 1, btn_h, hr, hg, hb, 255);
		gutil_texquad_col(bx, by + btn_h - 1, 0,0,0,0, btn_w, 1, sr, sg, sb, 255);
		gutil_texquad_col(bx + btn_w - 1, by, 0,0,0,0, 1, btn_h, sr, sg, sb, 255);
	}
	gfx_texture(true);

	for (int i = 0; i < btn_n; i++) {
		int bx = start_x;
		int by = start_y + i * (btn_h + btn_gap);
		int is_sel = (i == (int)gui_selection);


		char label_buf[32];
		snprintf(label_buf, sizeof(label_buf),
			     is_sel ? "\247e%s" : "\247f%s", labels[i]);
		gutil_text(bx + 10, by + (btn_h - 16) / 2 + 1, label_buf, 16, true);


		int icon_right_margin = 12;
		int icon_slot_width  = 32;
		int icon_x = bx + btn_w - icon_right_margin - icon_slot_width;

		gutil_button_icon(icon_x, by + (btn_h - 24) / 2, row_actions[i], "");
	}

    int icon_offset = 32;
    icon_offset += gutil_control_icon(icon_offset, IB_GUI_UP, "Change selection");
    icon_offset += gutil_control_icon(icon_offset, IB_GUI_CLICK, "Select");
    icon_offset += gutil_control_icon(icon_offset, IB_HOME, "Return");
}

struct screen screen_settings = {
    .reset        = screen_settings_reset,
    .update       = screen_settings_update,
    .render2D     = screen_settings_render2D,
    .render3D     = NULL,
    .render_world = false,
};

*/
#include "../../graphics/gui_util.h"
#include "../../network/level_archive.h"
#include "../../network/server_interface.h"
#include "../../platform/gfx.h"
#include "../../sound/sounds.h"
#include "../../platform/input.h"
#include "../../stack.h"
#include "../../util.h"
#include "../../ini/ini.h"
#include "../game_state.h"
#include "screen.h"

#include <assert.h>
#ifdef PLATFORM_WII
#include <wiiuse/wpad.h>
#endif
#include <m-lib/m-string.h>
#include <string.h>


static size_t gui_selection;
static int    rebind_row = -1;

static int start_x;
static int start_y;
static int btn_w;
static int btn_h;
static int btn_gap;
static const int btn_n = 8;

extern ini_t *configfile;
const char *file = "sd:/apps/cavex/settings/controls.ini";

static char *labels[8] = { "Mine:", "Place:",  "Jump:", "Sneak:", "Inventory:", "Scroll-left:", "Scroll-right:", "ScreenShot:"};
static char *locus[8] = { "action1-wiimote", "action2-wiimote",  "jump-wiimote", "sneak-wiimote", "inventory-wiimote", "scroll-left-wiimote", "scroll-right-wiimote", "screenshot-wiimote"};
static char *locus_classic[8] = { "action1-classic", "action2-classic",  "jump-classic", "sneak-classic", "inventory-classic", "scroll-left-classic", "scroll-right-classic", "screenshot-classic"};
static char *locus_gc[8] = { "action1-gc", "action2-gc",  "jump-gc", "sneak-gc", "inventory-gc", "scroll-left-gc", "scroll-right-gc", "screenshot-gc"};

static const enum input_button row_actions[8] = {
    IB_ACTION1, IB_ACTION2,
    IB_JUMP, IB_SNEAK, IB_INVENTORY,
    IB_SCROLL_LEFT, IB_SCROLL_RIGHT, IB_SCREENSHOT,
};

static void screen_settings_reset(struct screen* s, int width, int height) {
	input_pointer_enable(true);
    gui_selection = 0;
	rebind_row = -1;

    btn_w   = 250;
    btn_h   = 32;
    btn_gap = 3;

    int total_h = btn_n * btn_h + (btn_n - 1) * btn_gap;
    start_x = (width  - btn_w) / 5;
    start_y = (height - total_h) / 4;
}

static void screen_settings_update(struct screen* s, float dt) {
#ifdef PLATFORM_WII
	expansion_t e;
	WPAD_Expansion(WPAD_CHAN_0, &e);
#endif

	if (rebind_row >= 0) {
        /* cancel */
        if (input_pressed(IB_HOME)) {
            sound_button(true);
            rebind_row = -1;
            return;
        }

#ifdef PLATFORM_WII
        u16 gc = PAD_ButtonsDown(0);
        u32 wii = WPAD_ButtonsDown(WPAD_CHAN_0);
        if (wii || gc) {
			if (e.type == WPAD_EXP_NUNCHUK) {
				if (wii & WPAD_BUTTON_UP)             ini_write(file, "wiimote", locus[rebind_row], 0);
				else if (wii & WPAD_BUTTON_DOWN)      ini_write(file, "wiimote", locus[rebind_row], 1);
				else if (wii & WPAD_BUTTON_LEFT)      ini_write(file, "wiimote", locus[rebind_row], 2);
				else if (wii & WPAD_BUTTON_RIGHT)     ini_write(file, "wiimote", locus[rebind_row], 3);
				else if (wii & WPAD_BUTTON_A)         ini_write(file, "wiimote", locus[rebind_row], 4);
				else if (wii & WPAD_BUTTON_B)         ini_write(file, "wiimote", locus[rebind_row], 5);
				else if (wii & WPAD_BUTTON_1)         ini_write(file, "wiimote", locus[rebind_row], 6);
				else if (wii & WPAD_BUTTON_2)         ini_write(file, "wiimote", locus[rebind_row], 7);
				else if (wii & WPAD_BUTTON_PLUS)      ini_write(file, "wiimote", locus[rebind_row], 8);
				else if (wii & WPAD_BUTTON_MINUS)     ini_write(file, "wiimote", locus[rebind_row], 9);
				else if (wii & WPAD_NUNCHUK_BUTTON_Z) ini_write(file, "wiimote", locus[rebind_row], 11);
				else if (wii & WPAD_NUNCHUK_BUTTON_C) ini_write(file, "wiimote", locus[rebind_row], 12);
			} else if (e.type == WPAD_EXP_CLASSIC) {
				if (wii & WPAD_CLASSIC_BUTTON_UP)          ini_write(file, "classic", locus_classic[rebind_row], 100);
				else if (wii & WPAD_CLASSIC_BUTTON_DOWN)   ini_write(file, "classic", locus_classic[rebind_row], 101);
				else if (wii & WPAD_CLASSIC_BUTTON_LEFT)   ini_write(file, "classic", locus_classic[rebind_row], 102);
				else if (wii & WPAD_CLASSIC_BUTTON_RIGHT)  ini_write(file, "classic", locus_classic[rebind_row], 103);
				else if (wii & WPAD_CLASSIC_BUTTON_A)      ini_write(file, "classic", locus_classic[rebind_row], 104);
				else if (wii & WPAD_CLASSIC_BUTTON_B)      ini_write(file, "classic", locus_classic[rebind_row], 105);
				else if (wii & WPAD_CLASSIC_BUTTON_X)      ini_write(file, "classic", locus_classic[rebind_row], 106);
				else if (wii & WPAD_CLASSIC_BUTTON_Y)      ini_write(file, "classic", locus_classic[rebind_row], 107);
				else if (wii & WPAD_CLASSIC_BUTTON_ZL)     ini_write(file, "classic", locus_classic[rebind_row], 108);
				else if (wii & WPAD_CLASSIC_BUTTON_ZR)     ini_write(file, "classic", locus_classic[rebind_row], 109);
				else if (wii & WPAD_CLASSIC_BUTTON_FULL_L) ini_write(file, "classic", locus_classic[rebind_row], 110);
				else if (wii & WPAD_CLASSIC_BUTTON_FULL_R) ini_write(file, "classic", locus_classic[rebind_row], 111);
				else if (wii & WPAD_CLASSIC_BUTTON_PLUS)   ini_write(file, "classic", locus_classic[rebind_row], 112);
				else if (wii & WPAD_CLASSIC_BUTTON_MINUS)  ini_write(file, "classic", locus_classic[rebind_row], 113);
			}else if(e.type == EXP_NONE) {
				if (gc & PAD_BUTTON_LEFT)       ini_write(file, "gamecube", locus_gc[rebind_row], 200);
				else if (gc & PAD_BUTTON_RIGHT) ini_write(file, "gamecube", locus_gc[rebind_row], 201);
				else if (gc & PAD_BUTTON_DOWN)  ini_write(file, "gamecube", locus_gc[rebind_row], 202);
				else if (gc & PAD_BUTTON_UP)    ini_write(file, "gamecube", locus_gc[rebind_row], 203);
				else if (gc & PAD_TRIGGER_Z)    ini_write(file, "gamecube", locus_gc[rebind_row], 204);
				else if (gc & PAD_TRIGGER_R)    ini_write(file, "gamecube", locus_gc[rebind_row], 205);
				else if (gc & PAD_TRIGGER_L)    ini_write(file, "gamecube", locus_gc[rebind_row], 206);
				else if (gc & PAD_BUTTON_A)     ini_write(file, "gamecube", locus_gc[rebind_row], 207);
				else if (gc & PAD_BUTTON_B)     ini_write(file, "gamecube", locus_gc[rebind_row], 208);
				else if (gc & PAD_BUTTON_X)     ini_write(file, "gamecube", locus_gc[rebind_row], 209);
				else if (gc & PAD_BUTTON_Y)     ini_write(file, "gamecube", locus_gc[rebind_row], 210);
	        }
			ini_t *new_cfg = ini_load(file);
			if (new_cfg) {
				ini_t *old = configfile;
				configfile = new_cfg;
				ini_free(old);
			}
            rebind_row = -1;
        }
#else
        rebind_row = -1;
#endif
        return;
    }

    if ((input_pressed(IB_GUI_UP) || input_pressed(IB_JS_GUI_UP))
        && gui_selection > 0)
        gui_selection--;


    if ((input_pressed(IB_GUI_DOWN) || input_pressed(IB_JS_GUI_DOWN))
        && gui_selection < btn_n - 1)
        gui_selection++;


    if (input_pressed(IB_GUI_CLICK)) {
        sound_button(true);
		rebind_row = gui_selection;
    }

    if (input_pressed(IB_HOME)) {
		screen_set(&screen_main);
	}
}
static void screen_settings_render2D(struct screen* s, int width, int height) {
	gutil_bg();

#ifdef PLATFORM_WII
	expansion_t e;
	WPAD_Expansion(WPAD_CHAN_0, &e);

	if(e.type == WPAD_EXP_NUNCHUK) {
		gutil_text((width - gutil_font_width("Wiimote", 16))-40,
			   height / 2 - 40, "Wiimote", 16, true);

	}else if(e.type == WPAD_EXP_CLASSIC) {
		gutil_text((width - gutil_font_width("Wii Classic Controller", 16))-20,
			   height / 2 - 40, "Wii Classic Controller", 16, true);

	}else if(e.type == EXP_NONE) {
		gutil_text((width - gutil_font_width("GameCube", 16))-40,
			   height / 2 - 40, "GameCube", 16, true);

	}
#endif

	gfx_texture(false);
	for (int i = 0; i < btn_n; i++) {
		int bx = start_x;
		int by = start_y + i * (btn_h + btn_gap);

		int is_sel = (i == (int)gui_selection);

		int fr = is_sel ? 150 : 139;
		int fg = is_sel ? 195 : 139;
		int fb = is_sel ? 255 : 139;
		int hr = is_sel ? 210 : 180;
		int hg = is_sel ? 235 : 180;
		int hb = is_sel ? 255 : 180;
		int sr = is_sel ? 70  : 80;
		int sg = is_sel ? 110 : 80;
		int sb = is_sel ? 180 : 80;

		gutil_texquad_col(bx-1, by-1, 0,0,0,0, btn_w+2, btn_h+2, 0, 0, 0, 255);
		gutil_texquad_col(bx, by, 0,0,0,0, btn_w, btn_h, fr, fg, fb, 255);
		gutil_texquad_col(bx, by, 0,0,0,0, btn_w, 1, hr, hg, hb, 255);
		gutil_texquad_col(bx, by, 0,0,0,0, 1, btn_h, hr, hg, hb, 255);
		gutil_texquad_col(bx, by + btn_h - 1, 0,0,0,0, btn_w, 1, sr, sg, sb, 255);
		gutil_texquad_col(bx + btn_w - 1, by, 0,0,0,0, 1, btn_h, sr, sg, sb, 255);
	}
	gfx_texture(true);

	for (int i = 0; i < btn_n; i++) {
		int bx = start_x;
		int by = start_y + i * (btn_h + btn_gap);
		int is_sel = (i == (int)gui_selection);

		if (rebind_row == i) {
			gutil_text(bx + 10, by, "\2479[\247e...\2479]", 16, true);
			continue;   /* skip normal label and icon */
		}


		char label_buf[32];
		snprintf(label_buf, sizeof(label_buf),
			     is_sel ? "\247e%s" : "\247f%s", labels[i]);
		gutil_text(bx + 10, by + (btn_h - 16) / 2 + 1, label_buf, 16, true);


		int icon_right_margin = 12;
		int icon_slot_width  = 32;
		int icon_x = bx + btn_w - icon_right_margin - icon_slot_width;

		gutil_button_icon(icon_x, by + (btn_h - 32) / 2, row_actions[i], "");
	}

    int icon_offset = 32;
    icon_offset += gutil_control_icon(icon_offset, IB_GUI_UP, "Change selection");
    icon_offset += gutil_control_icon(icon_offset, IB_GUI_CLICK, "Select");
    icon_offset += gutil_control_icon(icon_offset, IB_HOME, "Return");
}

struct screen screen_settings = {
    .reset        = screen_settings_reset,
    .update       = screen_settings_update,
    .render2D     = screen_settings_render2D,
    .render3D     = NULL,
    .render_world = false,
};
