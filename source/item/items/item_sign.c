/*
	Copyright (c) 2026 ByteBit/xtreme8000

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

#include "../../network/server_local.h"
#include "../../network/client_interface.h"
#include "../../network/inventory_logic.h"
#include "../../block/blocks.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

bool OnSignPlace(struct server_local* s, struct item_data* it,
						struct block_info* where, struct block_info* on,
						enum side on_side) {
	(void)it;

	if(!s || !where || !on || !on->block || on_side == SIDE_BOTTOM)
		return false;

	if(!blocks[on->block->type]
	   || blocks[on->block->type]->can_see_through)
		return false;

	uint8_t type;
	uint8_t metadata;

	if(on_side == SIDE_TOP) {
		type = BLOCK_SIGN_STANDING;

		int rot = (int)floorf(s->player.rx * (16.0F / 360.0F) + 0.5F);
		metadata = (uint8_t)(((rot % 16) + 16) % 16);
	} else {
		type = BLOCK_SIGN;


		switch(on_side) {
			case SIDE_FRONT: metadata = 2; break;
			case SIDE_BACK:  metadata = 3; break;
			case SIDE_LEFT:  metadata = 4; break;
			case SIDE_RIGHT: metadata = 5; break;
			default: return false;
		}
	}

	struct block_data blk = {
		.type = type,
		.metadata = metadata,
		.sky_light = 0,
		.torch_light = 0,
	};

	struct block_info blk_info = *where;
	blk_info.block = &blk;

	if(entity_local_player_block_collide(
		   (vec3) {s->player.x, s->player.y, s->player.z}, &blk_info))
		return false;

	int slot = -1;
	for(int i = 0; i < MAX_SIGNS; i++) {
		if(s->sign_pos[i].y < 0) {
			slot = i;
			break;
		}
	}

	if(slot < 0) {
		puts("Too many signs");
		return false;
	}

	if(!server_world_set_block(s, where->x, where->y, where->z, blk))
		return false;

	s->sign_pos[slot] = (struct complex_block_pos) {
		.x = where->x,
		.y = where->y,
		.z = where->z,
	};
	memset(s->sign_texts[slot], ' ', SIGN_SIZE);

	return true;
}

struct item item_sign = {
	.name = "sign",
	.has_damage = false,
	.max_stack = 64,
	.fuel = 2,
	.renderItem = render_item_flat,
	.onItemPlace = OnSignPlace,
	.armor.is_armor = false,
	.tool.type = TOOL_TYPE_ANY,
	.render_data = {
		.item = {
			.texture_x = 10,
			.texture_y = 2,
		},
	},
};




