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
*/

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
#include <m-lib/m-string.h>
#include <string.h>


static size_t gui_selection;

static int start_x;
static int start_y;
static int btn_w;
static int btn_h;
static int btn_gap;
static const int btn_n = 3;

static char *labels[3] = { "Play", "Settings", "Screenshots" };

static void screen_main_reset(struct screen* s, int width, int height) {
	input_pointer_enable(true);
    gui_selection = 0;

    btn_w   = 250;
    btn_h   = 35;
    btn_gap = 4;

    int total_h = btn_n * btn_h + (btn_n - 1) * btn_gap;
    start_x = (width  - btn_w) / 2;
    start_y = (height - total_h) / 2;
}

static void screen_main_update(struct screen* s, float dt) {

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

    if (input_pressed(IB_HOME))
        gstate.quit = true;
}
static void screen_main_render2D(struct screen* s, int width, int height) {
	gutil_bg();

	gutil_text((width - gutil_font_width("NeoCavEX", 16)) / 2.7,
			   height / 2 - 170, "\2478NeoCavEX", 40, true);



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

		int tw = gutil_font_width(labels[i], 16);
		gutil_text(bx + (btn_w - tw) / 2, by + (btn_h - 16) / 2 + 1,
			       label_buf, 16, true);
	}

    int icon_offset = 32;
    icon_offset += gutil_control_icon(icon_offset, IB_GUI_UP, "Change selection");
    icon_offset += gutil_control_icon(icon_offset, IB_GUI_CLICK, "Select");
    icon_offset += gutil_control_icon(icon_offset, IB_HOME, "Quit");
}

struct screen screen_main = {
    .reset        = screen_main_reset,
    .update       = screen_main_update,
    .render2D     = screen_main_render2D,
    .render3D     = NULL,
    .render_world = false,
};
