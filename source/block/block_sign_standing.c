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

#include "../network/client_interface.h"
#include "../network/inventory_logic.h"
#include "../network/server_local.h"
#include "blocks.h"

static enum block_material getMaterial(struct block_info* this) {
	return MATERIAL_WOOD;
}

static size_t getBoundingBox(struct block_info* this, bool entity,
							 struct AABB* x) {
	if(x)
		aabb_setsize(x, 0.5F, 1.0F, 0.5F);
	return entity ? 0 : 1;
}

static struct face_occlusion*
getSideMask(struct block_info* this, enum side side, struct block_info* it) {
    (void)this;
    (void)side;
    (void)it;
    return face_occlusion_empty();
}

static uint8_t getTextureIndex(struct block_info* this, enum side side) {
	return tex_atlas_lookup(TEXAT_PLANKS);
}



static void onRightClick(struct server_local* s, struct item_data* it,
						 struct block_info* where, struct block_info* on,
						 enum side on_side) {
	if(s->player.active_inventory == &s->player.inventory) {
		clin_rpc_send(&(struct client_rpc) {
			.type = CRPC_OPEN_WINDOW,
			.payload.window_open.window = WINDOWC_SIGN,
			.payload.window_open.type = WINDOW_TYPE_SIGN,
			.payload.window_open.slot_count = SIGN_SIZE,
		});

		struct inventory* inv = malloc(sizeof(struct inventory));
		inventory_create(inv, &inventory_logic_sign, s,
			SIGN_SIZE, on->x, on->y, on->z);
		s->player.active_inventory = inv;
	}
}

static size_t getDroppedItem(struct block_info* this, struct item_data* it,
							 struct random_gen* g, struct server_local* s) {
	if(it) {
		it->id = ITEM_SIGN;
		it->durability = 0;
		it->count = 1;
	} else { //only free sign on first run of getDroppedItem
		for(int i=0; i<MAX_SIGNS; i++) {
			if(s->sign_pos[i].x == this->x && s->sign_pos[i].y == this->y && s->sign_pos[i].z == this->z) {
				s->sign_pos[i].y = -1;
				break;
			}
		}
	}

	return 1;
}

static void onNeighbourBlockChange(struct server_local* s,
                                   struct block_info* info) {
    int below_y = info->y - 1;
    struct block_data below;

    if(below_y >= 0
       && server_world_get_block(&s->world, info->x, below_y, info->z,
                                 &below)
       && blocks[below.type] && !blocks[below.type]->can_see_through)
        return;

    struct block_data old = *info->block;

    server_world_set_block(s, info->x, info->y, info->z,
                           (struct block_data) {
                               .type = BLOCK_AIR,
                               .metadata = 0,
                           });

    server_local_spawn_block_drops(s, &(struct block_info) {
        .block = &old,
        .neighbours = NULL,
        .x = info->x,
        .y = info->y,
        .z = info->z,
    });
}

struct block block_sign_standing = {
	.name = "Sign",
	.getSideMask = getSideMask,
	.getBoundingBox = getBoundingBox,
	.getMaterial = getMaterial,
	.getTextureIndex = getTextureIndex,
	.getDroppedItem = getDroppedItem,
	.onRandomTick = NULL,
	.onWorldTick = NULL,
	.onNeighbourBlockChange = onNeighbourBlockChange,
	.onRightClick = onRightClick,
	.transparent = false,
	.renderBlock = render_block_sign_standing,
	.renderBlockAlways = NULL,
	.luminance = 0,
	.double_sided = false,
	.can_see_through = true,
	.opacity = 1,
	.ignore_lighting = false,
	.flammable = false,
	.place_ignore = false,
	.digging.hardness = 900, // TODO: might not be correct
	.digging.tool = TOOL_TYPE_ANY,
	.digging.min = TOOL_TIER_ANY,
	.digging.best = TOOL_TIER_ANY,
	.block_item = {
		.has_damage = false,
		.max_stack = 64,
		.renderItem = render_item_block,
		.onItemPlace = OnSignPlace,
		.fuel = 1,
		.render_data.block.has_default = false,
		.armor.is_armor = false,
		.tool.type = TOOL_TYPE_ANY,
	},
};
