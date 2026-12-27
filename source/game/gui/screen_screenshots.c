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
#include "../../platform/texture.h"
#include "../../network/server_interface.h"
#include "../../platform/gfx.h"
#include "../../sound/sounds.h"
#include "../../platform/input.h"
#include "../../stack.h"
#include "../../util.h"
#include "../game_state.h"
#include "screen.h"

#include <assert.h>
#include <dirent.h>
#include <m-lib/m-string.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static struct stack* pictures = NULL;


static struct tex_gfx current_preview;
static size_t current_preview_idx = (size_t)-1;
static bool current_preview_valid = false;

static size_t gui_selection;
static int scroll_offset;

static int top_visible;
static int bottom_visible;
static int height_visible;
static int entry_height = 72;
static int side_padding = 4;

struct screenshot_option {
    string_t name;
    string_t path;
    int64_t last_access;
    int64_t byte_size;

};

static void screen_screenshots_reset(struct screen* s, int width, int height) {
    input_pointer_enable(true);

    if(gstate.local_player){
        gstate.local_player->data.local_player.capture_input = false;
	}

	if (current_preview_valid) {
        tex_gfx_free(&current_preview);
        current_preview_valid = false;
    }
    current_preview_idx = (size_t)-1;

    if (pictures) {
        while (!stack_empty(pictures)) {
            struct screenshot_option opt;
            stack_pop(pictures, &opt);
            string_clear(opt.name);
            string_clear(opt.path);
        }
        stack_destroy(pictures);
        free(pictures);
        pictures = NULL;
    }

    pictures = malloc(sizeof(struct stack));
    stack_create(pictures, 8, sizeof(struct screenshot_option));

    const char* pics
        = config_read_string(&gstate.config_user, "paths.pictures", "screenshots");

    DIR* d = opendir(pics);

    if(d) {
        struct dirent* dir;
        while((dir = readdir(d))) {
            if(dir->d_name[0] == '.') continue;

            size_t len = strlen(dir->d_name);
            if(len < 5 || strcasecmp(dir->d_name + len - 4, ".png") != 0)
                continue;

            struct screenshot_option opt;
            string_init_printf(opt.path, "%s/%s", pics, dir->d_name);
            string_init_set_str(opt.name, dir->d_name);

            struct stat st;
            if(stat(string_get_cstr(opt.path), &st) == 0) {
                opt.byte_size = st.st_size;
                opt.last_access = st.st_mtime;
            } else {
                opt.byte_size = 0;
                opt.last_access = 0;
            }


/*
            memset(&opt.preview, 0, sizeof(opt.preview));
            pic_load_file(&opt.preview,
                          string_get_cstr(opt.name),
                          TEX_FMT_RGB16, true);
            opt.has_preview = (opt.preview.width > 0);
*/

            stack_push(pictures, &opt);
        }
        closedir(d);
    }

    gui_selection = 0;
    scroll_offset = side_padding;
    top_visible = height * 0.133F;
    bottom_visible = height - 64;
    height_visible = bottom_visible - height * 0.133F;
}

static void screen_screenshots_update(struct screen* s, float dt) {
    if (stack_size(pictures) == 0) {
        if(input_pressed(IB_HOME))
			screen_set(&screen_main);
        return;
    }

    if((input_pressed(IB_GUI_UP) && gui_selection > 0)
       || (input_pressed(IB_JS_GUI_UP) && gui_selection > 0))
        gui_selection--;

    if((input_pressed(IB_GUI_DOWN) && gui_selection < stack_size(pictures) - 1)
       || (input_pressed(IB_JS_GUI_DOWN) && gui_selection < stack_size(pictures) - 1))
        gui_selection++;

    if(scroll_offset + (int)gui_selection * entry_height < 4)
        scroll_offset = side_padding - (int)gui_selection * entry_height;

    if(scroll_offset + (int)(gui_selection + 1) * entry_height
       >= height_visible - side_padding){
        scroll_offset = height_visible - side_padding
            - (int)(gui_selection + 1) * entry_height;
	}

	if (stack_size(pictures) > 0 && current_preview_idx != gui_selection) {
        if (current_preview_valid) {
            tex_gfx_free(&current_preview);
            current_preview_valid = false;
        }

        struct screenshot_option opt;
        stack_at(pictures, &opt, gui_selection);

        memset(&current_preview, 0, sizeof(current_preview));
        pic_load_file(&current_preview,
                      string_get_cstr(opt.name),
                      TEX_FMT_RGBA16, false);
        current_preview_valid = (current_preview.width > 0);
        current_preview_idx = gui_selection;
	}


    if (input_pressed(IB_HOME)){
		if (pictures) {
			while (!stack_empty(pictures)) {
				struct screenshot_option opt;
				stack_pop(pictures, &opt);
				string_clear(opt.name);
				string_clear(opt.path);
			}
			stack_destroy(pictures);
			free(pictures);
			pictures = NULL;
		}
		if (current_preview_valid) {
			tex_gfx_free(&current_preview);
			current_preview_valid = false;
		}
		screen_set(&screen_main);
	}
}

static void screen_screenshots_render2D(struct screen* s, int width, int height) {
    gutil_bg();

    gutil_text((width - gutil_font_width("Select Screenshot", 16)) / 2,
               top_visible - 16 * 1.5F, "Select Screenshot", 16, true);


    gfx_texture(false);
    gutil_texquad_col(0, top_visible, 0,0,0,0, width, height_visible, 0,0,0,128);
    gfx_texture(true);

    gfx_scissor(true, 0, top_visible, width, height_visible);

    int list_w    = 240;
    int gap       = 16;
    int preview_w = 320;
    int preview_h = 240;

    int total_w   = list_w + gap + preview_w;
    int content_x = (width - total_w) / 2;
    int list_x    = content_x;
    int preview_x = content_x + list_w + gap;
    int preview_y = top_visible + (height_visible - preview_h) / 2;

    int offset = scroll_offset;
    for(size_t idx = 0; idx < stack_size(pictures); idx++) {
        struct screenshot_option opt;
        stack_at(pictures, &opt, idx);

        int row_x = list_x;
        int row_y = top_visible + offset;
        int row_w = list_w;
        int row_h = entry_height;

        if(gui_selection == idx) {
            gfx_texture(false);
            gutil_texquad_col(row_x,     row_y,     0,0,0,0, row_w,     row_h,     128,128,128,255);
            gutil_texquad_col(row_x + 2, row_y + 2, 0,0,0,0, row_w - 3, row_h - 4, 0,0,0,255);
            gfx_texture(true);
        }

        gutil_text(row_x + 6, row_y + 6,
                   (char*)string_get_cstr(opt.name), 16, true);

        char tmp_time[32];
        strftime(tmp_time, sizeof(tmp_time), "%D %I:%M %p",
                 gmtime(&opt.last_access));
        gutil_text(row_x + 6, row_y + 28, tmp_time, 16, true);

        offset += entry_height;
    }


    if (stack_size(pictures) > 0) {
        struct screenshot_option opt;
        stack_at(pictures, &opt, gui_selection);


        gfx_texture(false);
        gutil_texquad_col(preview_x - 2, preview_y - 2, 0,0,0,0,
                          preview_w + 4, preview_h + 4, 128,128,128,255);
        gutil_texquad_col(preview_x, preview_y, 0,0,0,0,
                          preview_w, preview_h, 0,0,0,255);
        gfx_texture(true);

 /*       if (opt.has_preview) {
            gfx_bind_texture(&opt.preview);
            gfx_draw_quads(
                4,
                (int16_t[]) {
                    preview_x,             preview_y,             0,
                    preview_x + preview_w, preview_y,             0,
                    preview_x + preview_w, preview_y + preview_h, 0,
                    preview_x,             preview_y + preview_h, 0,
                },
                (uint8_t[]) {
                    255,255,255,255,  255,255,255,255,
                    255,255,255,255,  255,255,255,255,
                },

				(uint16_t[]) { 0,0,  256,0,  256,256,  0,256 }
            );*/
		/* replace the "if (opt.has_preview)" block with: */
		if (current_preview_valid) {
			gfx_bind_texture(&current_preview);
			gfx_draw_quads(
				4,
				(int16_t[]) {
					preview_x,             preview_y,             0,
					preview_x + preview_w, preview_y,             0,
					preview_x + preview_w, preview_y + preview_h, 0,
					preview_x,             preview_y + preview_h, 0,
				},
			(uint8_t[]) {
				255,255,255,255,  255,255,255,255,
				255,255,255,255,  255,255,255,255,
			},
			(uint16_t[]) { 0,0,  256,0,  256,256,  0,256 }

			);
		}
    }

    gfx_scissor(false, 0, 0, 0, 0);

    int icon_offset = 32;
    icon_offset += gutil_control_icon(icon_offset, IB_GUI_UP, "Change selection");
    icon_offset += gutil_control_icon(icon_offset, IB_HOME, "Quit");
}

struct screen screen_screenshots = {
    .reset = screen_screenshots_reset,
    .update = screen_screenshots_update,
    .render2D = screen_screenshots_render2D,
    .render3D = NULL,
    .render_world = false,
};

