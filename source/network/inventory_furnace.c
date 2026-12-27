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

#include "../item/recipe.h"
#include "../item/window_container.h"
#include "inventory_logic.h"
#include "server_local.h"

static struct item_data smelt_result(struct item_data input) {
	switch(input.id) {
		case ITEM_CLAY_BALL:
			return (struct item_data) {
				.id = ITEM_BRICK, .durability = 0, .count = 1};
		case BLOCK_CACTUS:
			return (struct item_data) {
				.id = ITEM_DYE, .durability = 2, .count = 1};
		case BLOCK_LOG:
			return (struct item_data) {
				.id = ITEM_COAL, .durability = 1, .count = 1};
		case BLOCK_COBBLESTONE:
			return (struct item_data) {
				.id = BLOCK_STONE, .durability = 0, .count = 1};
		case BLOCK_DIAMOND_ORE:
			return (struct item_data) {
				.id = ITEM_DIAMOND, .durability = 0, .count = 1};
		case BLOCK_SAND:
			return (struct item_data) {
				.id = BLOCK_GLASS, .durability = 0, .count = 1};
		case ITEM_FISH:
			return (struct item_data) {
				.id = ITEM_FISH_COOKED, .durability = 0, .count = 1};
		case BLOCK_GOLD_ORE:
			return (struct item_data) {
				.id = ITEM_GOLD, .durability = 0, .count = 1};
		case BLOCK_IRON_ORE:
			return (struct item_data) {
				.id = ITEM_IRON, .durability = 0, .count = 1};
		case ITEM_PORKCHOP:
			return (struct item_data) {
				.id = ITEM_PORKCHOP_COOKED, .durability = 0, .count = 1};
		default:
			return (struct item_data) {0};
	}
}

static bool inv_pre_action(struct inventory* inv, size_t slot, bool right,
						   set_inv_slot_t changes) {



	if(slot != FURNACE_SLOT_OUTPUT)
		return true;

	if(right)
		return false;

	struct item_data output;
	if(!inventory_get_slot(inv, FURNACE_SLOT_OUTPUT, &output))
		return false;

	struct item_data picked;
	if(!inventory_get_picked_item(inv, &picked)) {
		set_inv_slot_push(changes, FURNACE_SLOT_OUTPUT);
		set_inv_slot_push(changes, SPECIAL_SLOT_PICKED_ITEM);
		return true;
	}

	struct item* type = item_get(&output);

	if(type && picked.id == output.id
	   && picked.durability == output.durability
	   && picked.count + output.count <= type->max_stack) {
		picked.count += output.count;
		inventory_set_picked_item(inv, picked);
		inventory_clear_slot(inv, FURNACE_SLOT_OUTPUT);
		set_inv_slot_push(changes, FURNACE_SLOT_OUTPUT);
		set_inv_slot_push(changes, SPECIAL_SLOT_PICKED_ITEM);
	}

	return false;
}

static void inv_post_action(struct inventory* inv, size_t slot, bool right,
                            bool accepted, set_inv_slot_t changes) {
	struct server_local* s = inv->user;

	if(!accepted
	   || (slot != FURNACE_SLOT_INPUT && slot != FURNACE_SLOT_FUEL))
		return;

	uint8_t fuel = server_local_furnace_get_fuel(
		s, inv->x, inv->y, inv->z);
	bool smelted = false;

	for(;;) {
		struct item_data input;
		if(!inventory_get_slot(inv, FURNACE_SLOT_INPUT, &input))
			break;

		struct item_data result = smelt_result(input);
		if(result.id == 0 || result.count == 0)
			break;

		struct item_data output;
		bool has_output
			= inventory_get_slot(inv, FURNACE_SLOT_OUTPUT, &output);

		if(has_output) {
			struct item* output_type = item_get(&output);
			if(output.id != result.id
			   || output.durability != result.durability
			   || !output_type
			   || output.count + result.count > output_type->max_stack)
				break;
		}

		if(fuel == 0) {
			struct item_data fuel_item;
			if(!inventory_get_slot(inv, FURNACE_SLOT_FUEL, &fuel_item))
				break;

			struct item* fuel_type = item_get(&fuel_item);
			if(!fuel_type || fuel_type->fuel == 0)
				break;

			fuel = fuel_type->fuel > 15 ? 15 : fuel_type->fuel;

			if(fuel_item.count > 1) {
				fuel_item.count--;
				inventory_set_slot(inv, FURNACE_SLOT_FUEL, fuel_item);
			} else {
				inventory_clear_slot(inv, FURNACE_SLOT_FUEL);
			}
			set_inv_slot_push(changes, FURNACE_SLOT_FUEL);
		}

		fuel--;

		if(has_output) {
			output.count += result.count;
			inventory_set_slot(inv, FURNACE_SLOT_OUTPUT, output);
		} else {
			inventory_set_slot(inv, FURNACE_SLOT_OUTPUT, result);
		}
		set_inv_slot_push(changes, FURNACE_SLOT_OUTPUT);

		if(input.count > 1) {
			input.count--;
			inventory_set_slot(inv, FURNACE_SLOT_INPUT, input);
		} else {
			inventory_clear_slot(inv, FURNACE_SLOT_INPUT);
		}
		set_inv_slot_push(changes, FURNACE_SLOT_INPUT);

		smelted = true;
	}

	if(smelted) {
		server_local_furnace_set_fuel(s, inv->x, inv->y, inv->z, fuel);

		struct block_data blk;
		if(server_world_get_block(&s->world, inv->x, inv->y, inv->z, &blk)
		   && (blk.type == BLOCK_FURNACE || blk.type == BLOCK_FURNACE_LIT)) {
			uint8_t new_type
				= fuel > 0 ? BLOCK_FURNACE_LIT : BLOCK_FURNACE;

			if(blk.type != new_type) {
				blk.type = new_type;
				server_world_set_block(s, inv->x, inv->y, inv->z, blk);
			}
		}
	}
}

static void inv_on_close(struct inventory* inv) {
    struct server_local* s = inv->user;

    set_inv_slot_t changes;
    set_inv_slot_init(changes);

    int i = server_local_furnace_ensure(s, inv->x, inv->y, inv->z);
    if(i >= 0) {
        for(size_t k = 0; k <= (size_t)FURNACE_SLOT_OUTPUT; k++) {
            s->furnace_items[i][k] = inv->items[k];
            inventory_clear_slot(inv, k);
            set_inv_slot_push(changes, k);
        }

        server_world_mark_chunk_modified(&s->world, inv->x, inv->z);
    }

    struct item_data picked_item;
    if(inventory_get_picked_item(inv, &picked_item)) {
        inventory_clear_picked_item(inv);
        set_inv_slot_push(changes, SPECIAL_SLOT_PICKED_ITEM);
        server_local_spawn_item(
            (vec3) {s->player.x, s->player.y, s->player.z},
            &picked_item, true, s);
    }

    server_local_send_inv_changes(changes, inv, WINDOWC_FURNACE);
    set_inv_slot_clear(changes);

    inventory_destroy(inv);
}

static bool inv_on_collect(struct inventory* inv, struct item_data* item) {
	uint8_t priorities[INVENTORY_SIZE_HOTBAR + INVENTORY_SIZE_MAIN];

	for(size_t k = 0; k < INVENTORY_SIZE_HOTBAR; k++)
		priorities[k] = k + FURNACE_SLOT_HOTBAR;

	for(size_t k = 0; k < INVENTORY_SIZE_MAIN; k++)
		priorities[k + INVENTORY_SIZE_HOTBAR] = k + FURNACE_SLOT_MAIN;

	set_inv_slot_t changes;
	set_inv_slot_init(changes);

	bool success
		= inventory_collect(inv, item, priorities,
							sizeof(priorities) / sizeof(*priorities), changes);
	server_local_send_inv_changes(changes, inv, WINDOWC_FURNACE);
	set_inv_slot_clear(changes);

	return success;
}

static void inv_on_create(struct inventory* inv) {
	struct server_local* s = inv->user;

	set_inv_slot_t changes;
	set_inv_slot_init(changes);

	int cache = server_local_furnace_ensure(s, inv->x, inv->y, inv->z);

	if(cache >= 0) {
		for(size_t k = 0; k <= (size_t)FURNACE_SLOT_OUTPUT; k++) {
			inv->items[k] = s->furnace_items[cache][k];
			set_inv_slot_push(changes, k);
		}
	}

	for(size_t k = 0; k < INVENTORY_SIZE_HOTBAR; k++) {
		inv->items[k + FURNACE_SLOT_HOTBAR]
			= s->player.inventory.items[k + INVENTORY_SLOT_HOTBAR];
		set_inv_slot_push(changes, k + FURNACE_SLOT_HOTBAR);
	}

	for(size_t k = 0; k < INVENTORY_SIZE_MAIN; k++) {
		inv->items[k + FURNACE_SLOT_MAIN]
			= s->player.inventory.items[k + INVENTORY_SLOT_MAIN];
		set_inv_slot_push(changes, k + FURNACE_SLOT_MAIN);
	}

	server_local_send_inv_changes(changes, inv, WINDOWC_FURNACE);
	set_inv_slot_clear(changes);
}

static bool inv_on_destroy(struct inventory* inv) {
	struct server_local* s = inv->user;

	set_inv_slot_t changes;
	set_inv_slot_init(changes);

	for(size_t k = 0; k < INVENTORY_SIZE_HOTBAR; k++) {
		s->player.inventory.items[k + INVENTORY_SLOT_HOTBAR]
			= inv->items[k + FURNACE_SLOT_HOTBAR];
		set_inv_slot_push(changes, k + INVENTORY_SLOT_HOTBAR);
	}

	for(size_t k = 0; k < INVENTORY_SIZE_MAIN; k++) {
		s->player.inventory.items[k + INVENTORY_SLOT_MAIN]
			= inv->items[k + FURNACE_SLOT_MAIN];
		set_inv_slot_push(changes, k + INVENTORY_SLOT_MAIN);
	}

	server_local_send_inv_changes(changes, &s->player.inventory,
								  WINDOWC_INVENTORY);
	set_inv_slot_clear(changes);
	return true;
}

struct inventory_logic inventory_logic_furnace = {
	.pre_action = inv_pre_action,
	.post_action = inv_post_action,
	.on_collect = inv_on_collect,
	.on_create = inv_on_create,
	.on_destroy = inv_on_destroy,
	.on_close = inv_on_close,
};
