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

#include "../network/server_local.h"
#include "../sound/sounds.h"
#include "blocks.h"

static enum block_material getMaterial1(struct block_info* this) {
	return MATERIAL_WOOD;
}

static enum block_material getMaterial2(struct block_info* this) {
	return MATERIAL_STONE;
}

static size_t getBoundingBox(struct block_info* this, bool entity,
							 struct AABB* x) {
	if(x) {
		uint8_t state = ((this->block->metadata & 0x03)
						 + ((this->block->metadata & 0x04) ? 1 : 0))
			% 4;
		switch(state) {
			case 0:
				aabb_setsize(x, 0.1875F, 1.0F, 1.0F);
				aabb_translate(x, -0.40625F, 0, 0);
				break;
			case 1:
				aabb_setsize(x, 1.0F, 1.0F, 0.1875F);
				aabb_translate(x, 0, 0, -0.40625F);
				break;
			case 2:
				aabb_setsize(x, 0.1875F, 1.0F, 1.0F);
				aabb_translate(x, 0.40625F, 0, 0);
				break;
			case 3:
				aabb_setsize(x, 1.0F, 1.0F, 0.1875F);
				aabb_translate(x, 0, 0, 0.40625F);
				break;
		}
	}

	return 1;
}

static struct face_occlusion*
getSideMask(struct block_info* this, enum side side, struct block_info* it) {
	// could be improved
	return face_occlusion_empty();
}

static uint8_t getTextureIndex1(struct block_info* this, enum side side) {
	return (this->block->metadata & 0x08) ?
		tex_atlas_lookup(TEXAT_DOOR_WOOD_TOP) :
		tex_atlas_lookup(TEXAT_DOOR_WOOD_BOTTOM);
}

static uint8_t getTextureIndex2(struct block_info* this, enum side side) {
	return (this->block->metadata & 0x08) ?
		tex_atlas_lookup(TEXAT_DOOR_IRON_TOP) :
		tex_atlas_lookup(TEXAT_DOOR_IRON_BOTTOM);
}

static size_t getDroppedItem(struct block_info* this, struct item_data* it,
							 struct random_gen* g, struct server_local* s) {
	if(it) {
		it->id = (this->block->type == BLOCK_WOODEN_DOOR) ? ITEM_DOOR_WOOD :
															ITEM_DOOR_IRON;
		it->durability = 0;
		it->count = 1;
	}

	// drop item only for top block
	return (this->block->metadata & 0x08) ? 1 : 0;
}

static bool is_powered(struct server_local* s, w_coord_t x, w_coord_t y,
					   w_coord_t z) {
	static const int dx[6] = {1, -1, 0, 0, 0, 0};
	static const int dy[6] = {0, 0, 0, 0, 1, -1};
	static const int dz[6] = {0, 0, 1, -1, 0, 0};

	for(int i = 0; i < 6; i++) {
		struct block_data nb;
		if(!server_world_get_block(&s->world, x + dx[i], y + dy[i],
								   z + dz[i], &nb))
			continue;

		uint8_t m = nb.metadata & 0x0F;

		if((nb.type == BLOCK_REDSTONE_WIRE && m > 0)
		   || nb.type == BLOCK_REDSTONE_TORCH_LIT
		   || ((nb.type == BLOCK_STONE_PRESSURE_PLATE
				|| nb.type == BLOCK_WOOD_PRESSURE_PLATE)
			   && (m & 0x01)))
			return true;
	}

	return false;
}

static bool toggle_guard;

static void onNeighbourBlockChange(struct server_local* s,
								   struct block_info* info) {
	if(toggle_guard)
		return;

	struct block_data cur = *info->block;

	// only the bottom half drives the door
	if(cur.metadata & 0x08)
		return;

	bool powered = is_powered(s, info->x, info->y, info->z)
		|| is_powered(s, info->x, info->y + 1, info->z);

	uint8_t new_meta = (cur.metadata & 0x03) | (powered ? 0x04 : 0x00);

	if((cur.metadata & 0x07) == new_meta)
		return;

	cur.metadata = new_meta;
	server_world_set_block(s, info->x, info->y, info->z, cur);

	struct block_data top;
	if(server_world_get_block(&s->world, info->x, info->y + 1, info->z,
							  &top)
	   && top.type == cur.type) {
		top.metadata = (top.metadata & ~0x04) | (new_meta & 0x04);
		server_world_set_block(s, info->x, info->y + 1, info->z, top);
	}
}

static void onRightClick(struct server_local* s, struct item_data* it,
						 struct block_info* where, struct block_info* on,
						 enum side on_side) {
	w_coord_t bottom_y = (on->block->metadata & 0x08) ? on->y - 1 : on->y;

	// redstone holds the door open; don't fight it by hand
	if(is_powered(s, on->x, bottom_y, on->z)
	   || is_powered(s, on->x, bottom_y + 1, on->z))
		return;

	w_coord_t other_y = (on->block->metadata & 0x08) ? on->y - 1 : on->y + 1;
	struct block_data other;

	if(!server_world_get_block(&s->world, on->x, other_y, on->z, &other)
	   || on->block->type != other.type)
		return;

	// flip open/closed state
	on->block->metadata ^= 0x04;
	other.metadata ^= 0x04;

	toggle_guard = true;
	server_world_set_block(s, on->x, on->y, on->z, *on->block);
	server_world_set_block(s, on->x, other_y, on->z, other);
	toggle_guard = false;
	sound_door(true);
}

struct block block_wooden_door = {
	.name = "Wooden Door",
	.getSideMask = getSideMask,
	.getBoundingBox = getBoundingBox,
	.getMaterial = getMaterial1,
	.getTextureIndex = getTextureIndex1,
	.getDroppedItem = getDroppedItem,
	.onRandomTick = NULL,
	.onWorldTick = NULL,
	.onNeighbourBlockChange = onNeighbourBlockChange,
	.onRightClick = onRightClick,
	.transparent = false,
	.renderBlock = render_block_door,
	.renderBlockAlways = NULL,
	.luminance = 0,
	.double_sided = false,
	.can_see_through = true,
	.opacity = 1,
	.ignore_lighting = false,
	.flammable = false,
	.place_ignore = false,
	.digging.hardness = 4500,
	.digging.tool = TOOL_TYPE_ANY,
	.digging.min = TOOL_TIER_ANY,
	.digging.best = TOOL_TIER_ANY,
	.block_item = {
		.has_damage = false,
		.max_stack = 1,
		.renderItem = render_item_flat,
		.onItemPlace = block_place_default,
		.fuel = 0,
		.armor.is_armor = false,
		.tool.type = TOOL_TYPE_ANY,
	},
};

struct block block_iron_door = {
	.name = "Iron Door",
	.getSideMask = getSideMask,
	.getBoundingBox = getBoundingBox,
	.getMaterial = getMaterial2,
	.getTextureIndex = getTextureIndex2,
	.getDroppedItem = getDroppedItem,
	.onRandomTick = NULL,
	.onWorldTick = NULL,
	.onNeighbourBlockChange = onNeighbourBlockChange,
	.onRightClick = NULL,
	.transparent = false,
	.renderBlock = render_block_door,
	.renderBlockAlways = NULL,
	.luminance = 0,
	.double_sided = false,
	.can_see_through = true,
	.opacity = 1,
	.ignore_lighting = false,
	.flammable = false,
	.place_ignore = false,
	.digging.hardness = 7500,
	.digging.tool = TOOL_TYPE_PICKAXE,
	.digging.min = TOOL_TIER_WOOD,
	.digging.best = TOOL_TIER_WOOD,
	.block_item = {
		.has_damage = false,
		.max_stack = 1,
		.renderItem = render_item_flat,
		.onItemPlace = block_place_default,
		.fuel = 0,
		.armor.is_armor = false,
		.tool.type = TOOL_TYPE_ANY,
	},
};
