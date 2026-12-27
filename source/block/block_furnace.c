/*
	Copyright (c) 2022 ByteBit/xtreme8000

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

#include <math.h>

#include "../network/client_interface.h"
#include "../network/inventory_logic.h"
#include "../network/server_local.h"
#include "../network/server_world.h"
#include "blocks.h"

static enum block_material getMaterial(struct block_info* this) {
	return MATERIAL_STONE;
}

static size_t getBoundingBox(struct block_info* this, bool entity,
							 struct AABB* x) {
	if(x)
		aabb_setsize(x, 1.0F, 1.0F, 1.0F);
	return 1;
}

static struct face_occlusion*
getSideMask(struct block_info* this, enum side side, struct block_info* it) {
	return face_occlusion_full();
}

static enum side front_side(uint8_t metadata) {
	switch(metadata) {
		case 3: return SIDE_BACK;
		case 4: return SIDE_LEFT;
		case 5: return SIDE_RIGHT;
		case 2:
		default: return SIDE_FRONT;
	}
}

static uint8_t getTextureIndex(struct block_info* this, enum side side,
							   bool lit) {
	enum side front = front_side(this->block->metadata);

	if(side == front)
		return tex_atlas_lookup(lit ? TEXAT_FURNACE_FRONT_LIT :
									 TEXAT_FURNACE_FRONT);

	if(side == SIDE_TOP || side == SIDE_BOTTOM)
		return tex_atlas_lookup(TEXAT_FURNACE_TOP);

	return tex_atlas_lookup(TEXAT_FURNACE_SIDE);
}

static uint8_t getTextureIndex1(struct block_info* this, enum side side) {
	return getTextureIndex(this, side, false);
}

static uint8_t getTextureIndex2(struct block_info* this, enum side side) {
	return getTextureIndex(this, side, true);
}

static bool onItemPlace(struct server_local* s, struct item_data* it,
						struct block_info* where, struct block_info* on,
						enum side on_side) {

	uint8_t metadata = 2;
	double dx = s->player.x - (where->x + 0.5);
	double dz = s->player.z - (where->z + 0.5);

	if(fabs(dx) > fabs(dz))
		metadata = dx >= 0 ? 5 : 4;
	else
		metadata = dz >= 0 ? 3 : 2;

	struct block_data blk = (struct block_data) {
		.type = BLOCK_FURNACE,
		.metadata = metadata,
		.sky_light = 0,
		.torch_light = 0,
	};

	struct block_info blk_info = *where;
	blk_info.block = &blk;

	if(entity_local_player_block_collide(
		   (vec3) {s->player.x, s->player.y, s->player.z}, &blk_info))
		return false;

	server_local_furnace_remove(s, where->x, where->y, where->z);

	if(server_local_furnace_ensure(s, where->x, where->y, where->z) < 0)
	    return false;

	if(!server_world_set_block(s, where->x, where->y, where->z, blk)) {
		server_local_furnace_remove(s, where->x, where->y, where->z);
		return false;
	}

	return true;
}

static size_t getDroppedItem(struct block_info* this, struct item_data* it,
							 struct random_gen* g, struct server_local* s) {
	if(it) {
		it->id = BLOCK_FURNACE;
		it->durability = 0;
		it->count = 1;
	} else {
		for(int i = 0; i < MAX_FURNACES; i++) {
			if(s->furnace_pos[i].x == this->x
			   && s->furnace_pos[i].y == this->y
			   && s->furnace_pos[i].z == this->z) {
				for(int j = 0; j < 3; j++) {
					if(s->furnace_items[i][j].id) {
						server_local_spawn_item(
							(vec3) {this->x + 0.5F, this->y + 0.5F,
									this->z + 0.5F},
							&s->furnace_items[i][j], false, s);
					}
				}
				break;
			}
		}
		server_local_furnace_remove(s, this->x, this->y, this->z);	}

	return 1;
}

static void onRightClick(struct server_local* s, struct item_data* it,
						 struct block_info* where, struct block_info* on,
						 enum side on_side) {
	if(!on || !on->block)
		return;

	if(s->player.active_inventory == &s->player.inventory) {
		clin_rpc_send(&(struct client_rpc) {
			.type = CRPC_OPEN_WINDOW,
			.payload.window_open.window = WINDOWC_FURNACE,
			.payload.window_open.type = WINDOW_TYPE_FURNACE,
			.payload.window_open.slot_count = FURNACE_SIZE,
		});

		struct inventory* inv = malloc(sizeof(struct inventory));
		inventory_create(inv, &inventory_logic_furnace, s, FURNACE_SIZE,
						 on->x, on->y, on->z);
		s->player.active_inventory = inv;
	}
}

struct block block_furnaceoff = {
	.name = "Furnace",
	.getSideMask = getSideMask,
	.getBoundingBox = getBoundingBox,
	.getMaterial = getMaterial,
	.getTextureIndex = getTextureIndex1,
	.getDroppedItem = getDroppedItem,
	.onRandomTick = NULL,
	.onRightClick = onRightClick,
	.transparent = false,
	.renderBlock = render_block_full,
	.renderBlockAlways = NULL,
	.luminance = 0,
	.double_sided = false,
	.can_see_through = false,
	.ignore_lighting = false,
	.flammable = false,
	.place_ignore = false,
	.digging.hardness = 5250,
	.digging.tool = TOOL_TYPE_PICKAXE,
	.digging.min = TOOL_TIER_WOOD,
	.digging.best = TOOL_TIER_WOOD,
	.block_item = {
		.has_damage = false,
		.max_stack = 64,
		.renderItem = render_item_block,
		.onItemPlace = onItemPlace,
		.fuel = 0,
		.render_data.block.has_default = true,
		.render_data.block.default_metadata = 2,
		.render_data.block.default_rotation = 0,
		.armor.is_armor = false,
		.tool.type = TOOL_TYPE_ANY,
	},
};

struct block block_furnaceon = {
	.name = "Furnace",
	.getSideMask = getSideMask,
	.getBoundingBox = getBoundingBox,
	.getMaterial = getMaterial,
	.getTextureIndex = getTextureIndex2,
	.getDroppedItem = getDroppedItem,
	.onRandomTick = NULL,
	.onRightClick = onRightClick,
	.transparent = false,
	.renderBlock = render_block_full,
	.renderBlockAlways = NULL,
	.luminance = 13,
	.double_sided = false,
	.can_see_through = false,
	.ignore_lighting = false,
	.flammable = false,
	.place_ignore = false,
	.digging.hardness = 5250,
	.digging.tool = TOOL_TYPE_PICKAXE,
	.digging.min = TOOL_TIER_WOOD,
	.digging.best = TOOL_TIER_WOOD,
	.block_item = {
		.has_damage = false,
		.max_stack = 64,
		.renderItem = render_item_block,
		.onItemPlace = onItemPlace,
		.fuel = 0,
		.render_data.block.has_default = true,
		.render_data.block.default_metadata = 2,
		.render_data.block.default_rotation = 0,
		.armor.is_armor = false,
		.tool.type = TOOL_TYPE_ANY,
	},
};
