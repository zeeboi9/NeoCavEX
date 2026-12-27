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

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "../block/blocks_data.h"
#include "../item/inventory.h"
#include "server_local.h"
#include "tile_entity_archive.h"

#define BETA_SIGN_LINE_LENGTH 15
#define CHEST_SLOT_COUNT 27

static const char* sign_text_names[SIGN_LINE_COUNT]
	= {"Text1", "Text2", "Text3", "Text4"};

static nbt_node* node_new(nbt_type type, const char* name) {
	nbt_node* node = calloc(1, sizeof(struct nbt_node));

	if(!node)
		return NULL;

	node->type = type;

	if(name) {
		size_t length = strlen(name) + 1;
		node->name = malloc(length);

		if(!node->name) {
			free(node);
			return NULL;
		}

		memcpy(node->name, name, length);
	}

	return node;
}

static struct nbt_list* list_new(nbt_type type) {
	struct nbt_list* list = calloc(1, sizeof(struct nbt_list));

	if(!list)
		return NULL;

	INIT_LIST_HEAD(&list->entry);
	list->data = calloc(1, sizeof(struct nbt_node));

	if(!list->data) {
		free(list);
		return NULL;
	}

	list->data->type = type;
	return list;
}

static bool list_append(struct nbt_list* list, nbt_node* node) {
	assert(list && node);

	struct nbt_list* entry = malloc(sizeof(struct nbt_list));

	if(!entry)
		return false;

	entry->data = node;
	list_add_tail(&entry->entry, &list->entry);
	return true;
}

static nbt_node* compound_new(const char* name) {
	nbt_node* node = node_new(TAG_COMPOUND, name);

	if(!node)
		return NULL;

	node->payload.tag_compound = list_new(TAG_COMPOUND);

	if(!node->payload.tag_compound) {
		free(node->name);
		free(node);
		return NULL;
	}

	return node;
}

static bool compound_add(nbt_node* compound, nbt_node* child) {
	if(!compound || compound->type != TAG_COMPOUND || !child)
		return false;

	return list_append(compound->payload.tag_compound, child);
}

static nbt_node* node_int(const char* name, int32_t value) {
	nbt_node* node = node_new(TAG_INT, name);

	if(node)
		node->payload.tag_int = value;

	return node;
}

static nbt_node* node_byte(const char* name, int8_t value) {
	nbt_node* node = node_new(TAG_BYTE, name);

	if(node)
		node->payload.tag_byte = value;

	return node;
}

static nbt_node* node_short(const char* name, int16_t value) {
	nbt_node* node = node_new(TAG_SHORT, name);

	if(node)
		node->payload.tag_short = value;

	return node;
}

static nbt_node* node_string(const char* name, const char* value) {
	nbt_node* node = node_new(TAG_STRING, name);

	if(!node)
		return NULL;

	size_t length = strlen(value) + 1;
	node->payload.tag_string = malloc(length);

	if(!node->payload.tag_string) {
		free(node->name);
		free(node);
		return NULL;
	}

	memcpy(node->payload.tag_string, value, length);
	return node;
}

static nbt_node* compound_get(nbt_node* compound, const char* name) {
	if(!compound || compound->type != TAG_COMPOUND)
		return NULL;

	struct list_head* current;
	list_for_each(current, &compound->payload.tag_compound->entry) {
		nbt_node* node
			= list_entry(current, struct nbt_list, entry)->data;

		if(node && node->name && strcmp(node->name, name) == 0)
			return node;
	}

	return NULL;
}

static bool compound_get_int(nbt_node* compound, const char* name,
							 int32_t* value) {
	nbt_node* node = compound_get(compound, name);

	if(!node)
		return false;

	switch(node->type) {
		case TAG_BYTE: *value = node->payload.tag_byte; break;
		case TAG_SHORT: *value = node->payload.tag_short; break;
		case TAG_INT: *value = node->payload.tag_int; break;
		default: return false;
	}

	return true;
}

static bool compound_get_short(nbt_node* compound, const char* name,
							   int16_t* value) {
	nbt_node* node = compound_get(compound, name);

	if(!node)
		return false;

	switch(node->type) {
		case TAG_BYTE: *value = node->payload.tag_byte; break;
		case TAG_SHORT: *value = node->payload.tag_short; break;
		default: return false;
	}

	return true;
}

static bool compound_get_byte(nbt_node* compound, const char* name,
							  int8_t* value) {
	nbt_node* node = compound_get(compound, name);

	if(!node || node->type != TAG_BYTE)
		return false;

	*value = node->payload.tag_byte;
	return true;
}

static size_t chunk_index(w_coord_t x, w_coord_t y, w_coord_t z) {
	return y + (W2C_COORD(z) + W2C_COORD(x) * CHUNK_SIZE) * WORLD_HEIGHT;
}

static bool is_sign_block(uint8_t block) {
	return block == BLOCK_SIGN || block == BLOCK_SIGN_STANDING;
}

static bool in_chunk(w_coord_t x, w_coord_t z, w_coord_t cx, w_coord_t cz) {
	return WCOORD_CHUNK_OFFSET(x) == cx && WCOORD_CHUNK_OFFSET(z) == cz;
}

static void clear_chest_cache(struct server_local* s, int index) {
	s->chest_pos[index] = (struct complex_block_pos) {-1, -1, -1};
	memset(s->chest_items[index], 0, sizeof(s->chest_items[index]));
}

static void clear_furnace_cache(struct server_local* s, int index) {
	s->furnace_pos[index] = (struct complex_block_pos) {-1, -1, -1};
	memset(s->furnace_items[index], 0, sizeof(s->furnace_items[index]));
	s->furnace_fuel[index] = 0;
}

static void clear_sign_cache(struct server_local* s, int index) {
	s->sign_pos[index] = (struct complex_block_pos) {-1, -1, -1};
	memset(s->sign_texts[index], ' ', sizeof(s->sign_texts[index]));
}

void tile_entity_reset(struct server_local* s) {
	assert(s);

	for(int k = 0; k < MAX_CHESTS; k++)
		clear_chest_cache(s, k);

	for(int k = 0; k < MAX_SIGNS; k++)
		clear_sign_cache(s, k);

	for(int k = 0; k < MAX_FURNACES; k++)
		clear_furnace_cache(s, k);

}

void tile_entity_release_chunk(struct server_local* s, w_coord_t cx,
							   w_coord_t cz) {
	assert(s);

	for(int k = 0; k < MAX_CHESTS; k++) {
		if(s->chest_pos[k].y >= 0
		   && in_chunk(s->chest_pos[k].x, s->chest_pos[k].z, cx, cz))
			clear_chest_cache(s, k);
	}

	for(int k = 0; k < MAX_SIGNS; k++) {
		if(s->sign_pos[k].y >= 0
		   && in_chunk(s->sign_pos[k].x, s->sign_pos[k].z, cx, cz))
			clear_sign_cache(s, k);
	}

	for(int k = 0; k < MAX_FURNACES; k++) {
		if(s->furnace_pos[k].y >= 0
		   && in_chunk(s->furnace_pos[k].x, s->furnace_pos[k].z, cx, cz))
			clear_furnace_cache(s, k);
	}
}

static uint8_t chunk_block_id(struct server_chunk* sc, w_coord_t cx,
							  w_coord_t cz, w_coord_t x, w_coord_t y,
							  w_coord_t z) {
	if(!sc || y < 0 || y >= WORLD_HEIGHT || !in_chunk(x, z, cx, cz))
		return BLOCK_AIR;

	return sc->ids[chunk_index(x, y, z)];
}

static int find_block_pos(struct complex_block_pos* pos, size_t count,
						  int x, int y, int z) {
	for(size_t k = 0; k < count; k++) {
		if(pos[k].y >= 0 && pos[k].x == x && pos[k].y == y
		   && pos[k].z == z)
			return k;
	}

	return -1;
}

static int alloc_block_pos(struct complex_block_pos* pos, size_t count) {
	for(size_t k = 0; k < count; k++) {
		if(pos[k].y < 0)
			return k;
	}

	return -1;
}

static const char* tile_entity_id(nbt_node* tile_entity) {
	nbt_node* id = compound_get(tile_entity, "id");

	if(!id || id->type != TAG_STRING || !id->payload.tag_string)
		return NULL;

	return id->payload.tag_string;
}

static void import_sign_text(struct server_local* s, int index,
							 nbt_node* tile_entity) {
	memset(s->sign_texts[index], ' ', SIGN_SIZE);

	for(size_t line = 0; line < SIGN_LINE_COUNT; line++) {
		nbt_node* text = compound_get(tile_entity, sign_text_names[line]);

		if(!text || text->type != TAG_STRING || !text->payload.tag_string)
			continue;

		size_t length = strlen(text->payload.tag_string);

		if(length > SIGN_LINE_LENGTH)
			length = SIGN_LINE_LENGTH;

		memcpy(&s->sign_texts[index][line * SIGN_LINE_LENGTH],
			   text->payload.tag_string, length);
	}
}

static void import_chest_items(struct server_local* s, int index,
							   nbt_node* tile_entity) {
	memset(s->chest_items[index], 0,
		   MAX_CHEST_SLOTS * sizeof(struct item_data));

	nbt_node* items = compound_get(tile_entity, "Items");

	if(!items || items->type != TAG_LIST)
		return;

	struct list_head* current;
	list_for_each(current, &items->payload.tag_list->entry) {
		nbt_node* item
			= list_entry(current, struct nbt_list, entry)->data;

		if(!item || item->type != TAG_COMPOUND)
			continue;

		int8_t slot;
		int16_t id;
		int8_t count;
		int16_t damage = 0;

		if(!compound_get_byte(item, "Slot", &slot)
		   || !compound_get_short(item, "id", &id)
		   || !compound_get_byte(item, "Count", &count))
			continue;

		compound_get_short(item, "Damage", &damage);

		if(slot < 0 || slot >= CHEST_SLOT_COUNT || id <= 0 || count <= 0)
			continue;

		struct item_data* data = &s->chest_items[index][slot];
		data->id = (uint16_t)id;
		data->count = count > 64 ? 64 : (uint8_t)count;
		data->durability
			= damage < 0 ? 0 : (damage > 255 ? 255 : (uint8_t)damage);
	}
}

static void import_furnace_items(struct server_local* s, int index,
							   nbt_node* tile_entity) {
	memset(s->furnace_items[index], 0, sizeof(s->furnace_items[index]));

	s->furnace_fuel[index] = 0;

	nbt_node* items = compound_get(tile_entity, "Items");

	if(!items || items->type != TAG_LIST)
		return;


	struct list_head* current;
	list_for_each(current, &items->payload.tag_list->entry) {
		nbt_node* item
			= list_entry(current, struct nbt_list, entry)->data;

		if(!item || item->type != TAG_COMPOUND)
			continue;

		int8_t slot;
		int16_t id;
		int8_t count;
		int16_t damage = 0;

		if(!compound_get_byte(item, "Slot", &slot)
		   || !compound_get_short(item, "id", &id)
		   || !compound_get_byte(item, "Count", &count))
			continue;

		compound_get_short(item, "Damage", &damage);

		if(slot < 0 || slot >= 3 || id <= 0 || count <= 0)
			continue;

		struct item_data* data = &s->furnace_items[index][slot];
		data->id = (uint16_t)id;
		data->count = count > 64 ? 64 : (uint8_t)count;
		data->durability
			= damage < 0 ? 0 : (damage > 255 ? 255 : (uint8_t)damage);
	}

}

void tile_entity_import_chunk(nbt_node* chunk, struct server_local* s,
							  struct server_chunk* sc, w_coord_t cx,
							  w_coord_t cz) {
	if(!chunk || !s || !sc)
		return;

	nbt_node* tile_entities
		= nbt_find_by_path(chunk, ".Level.TileEntities");

	if(!tile_entities || tile_entities->type != TAG_LIST)
		return;

	struct list_head* current;
	list_for_each(current, &tile_entities->payload.tag_list->entry) {
		nbt_node* tile_entity
			= list_entry(current, struct nbt_list, entry)->data;

		if(!tile_entity || tile_entity->type != TAG_COMPOUND)
			continue;

		const char* id = tile_entity_id(tile_entity);

		if(!id)
			continue;

		int32_t x, y, z;

		if(!compound_get_int(tile_entity, "x", &x)
		   || !compound_get_int(tile_entity, "y", &y)
		   || !compound_get_int(tile_entity, "z", &z))
			continue;

		if(y < 0 || y >= WORLD_HEIGHT || !in_chunk(x, z, cx, cz))
			continue;

		if(strcmp(id, "Chest") == 0) {
			if(chunk_block_id(sc, cx, cz, x, y, z) != BLOCK_CHEST)
				continue;

			int index = find_block_pos(s->chest_pos, MAX_CHESTS, x, y, z);

			if(index < 0)
				index = alloc_block_pos(s->chest_pos, MAX_CHESTS);

			if(index < 0)
				continue;

			import_chest_items(s, index, tile_entity);
			s->chest_pos[index] = (struct complex_block_pos) {x, y, z};
		} else if(strcmp(id, "Sign") == 0) {
			if(!is_sign_block(chunk_block_id(sc, cx, cz, x, y, z)))
				continue;
			int index = find_block_pos(s->sign_pos, MAX_SIGNS, x, y, z);

			if(index < 0)
				index = alloc_block_pos(s->sign_pos, MAX_SIGNS);

			if(index < 0)
				continue;

			import_sign_text(s, index, tile_entity);
			s->sign_pos[index] = (struct complex_block_pos) {x, y, z};
		}else if(strcmp(id, "Furnace") == 0) {
			if((chunk_block_id(sc, cx, cz, x, y, z) != BLOCK_FURNACE) && (chunk_block_id(sc, cx, cz, x, y, z) != BLOCK_FURNACE_LIT))
				continue;

			int index = find_block_pos(s->furnace_pos, MAX_FURNACES, x, y, z);

			if(index < 0)
				index = alloc_block_pos(s->furnace_pos, MAX_FURNACES);

			if(index < 0)
				continue;

			import_furnace_items(s, index, tile_entity);
			s->furnace_pos[index] = (struct complex_block_pos) {x, y, z};
		}

	}
}


nbt_node* chest_tile_entity_new(int x, int y, int z,
									   struct item_data* items) {
	nbt_node* tile_entity = compound_new(NULL);

	if(!tile_entity)
		return NULL;

	if(!compound_add(tile_entity, node_string("id", "Chest"))
	   || !compound_add(tile_entity, node_int("x", x))
	   || !compound_add(tile_entity, node_int("y", y))
	   || !compound_add(tile_entity, node_int("z", z)))
		goto error;

	nbt_node* item_list = node_new(TAG_LIST, "Items");

	if(!item_list)
		goto error;

	item_list->payload.tag_list = list_new(TAG_COMPOUND);

	if(!item_list->payload.tag_list) {
		free(item_list->name);
		free(item_list);
		goto error;
	}

	for(size_t k = 0; k < CHEST_SLOT_COUNT; k++) {
		if(items[k].id == 0 || items[k].count == 0)
			continue;

		nbt_node* item = compound_new(NULL);

		if(!item
		   || !compound_add(item, node_byte("Slot", (int8_t)k))
		   || !compound_add(item, node_short("id", (int16_t)items[k].id))
		   || !compound_add(item,
							node_byte("Count", (int8_t)items[k].count))
		   || !compound_add(item,
							node_short("Damage",
									   (int16_t)items[k].durability))) {
			nbt_free(item);
			nbt_free(item_list);
			goto error;
		}

		if(!list_append(item_list->payload.tag_list, item)) {
			nbt_free(item);
			nbt_free(item_list);
			goto error;
		}
	}

	if(!compound_add(tile_entity, item_list)) {
		nbt_free(item_list);
		goto error;
	}

	return tile_entity;

error:
	nbt_free(tile_entity);
	return NULL;
}


nbt_node* furnace_tile_entity_new(int x, int y, int z,
									   struct item_data* items) {
	nbt_node* tile_entity = compound_new(NULL);


	if(!tile_entity)
		return NULL;

	if(!compound_add(tile_entity, node_string("id", "Furnace"))
	   || !compound_add(tile_entity, node_int("x", x))
	   || !compound_add(tile_entity, node_int("y", y))
	   || !compound_add(tile_entity, node_int("z", z)))
		goto error;

	nbt_node* item_list = node_new(TAG_LIST, "Items");



	if(!item_list)
		goto error;

	item_list->payload.tag_list = list_new(TAG_COMPOUND);

	if(!item_list->payload.tag_list) {
		free(item_list->name);
		free(item_list);
		goto error;
	}

	for(size_t k = 0; k < 3; k++) {
		if(items[k].id == 0 || items[k].count == 0)
			continue;

		nbt_node* item = compound_new(NULL);

		if(!item
		   || !compound_add(item, node_byte("Slot", (int8_t)k))
		   || !compound_add(item, node_short("id", (int16_t)items[k].id))
		   || !compound_add(item,
							node_byte("Count", (int8_t)items[k].count))
		   || !compound_add(item,
							node_short("Damage",
									   (int16_t)items[k].durability))) {
			nbt_free(item);
			nbt_free(item_list);
			goto error;
		}

		if(!list_append(item_list->payload.tag_list, item)) {
			nbt_free(item);
			nbt_free(item_list);
			goto error;
		}

	}




	if(!compound_add(tile_entity, item_list)) {
		nbt_free(item_list);
		goto error;
	}

	if(!compound_add(tile_entity, node_short("BurnTime", 0))
		|| !compound_add(tile_entity, node_short("CookTime", 0)))
		goto error;

	return tile_entity;

error:
	nbt_free(tile_entity);
	return NULL;
}


nbt_node* sign_tile_entity_new(int x, int y, int z, const char* text) {
	nbt_node* tile_entity = compound_new(NULL);

	if(!tile_entity)
		return NULL;

	if(!compound_add(tile_entity, node_string("id", "Sign"))
	   || !compound_add(tile_entity, node_int("x", x))
	   || !compound_add(tile_entity, node_int("y", y))
	   || !compound_add(tile_entity, node_int("z", z)))
		goto error;

	for(size_t line = 0; line < SIGN_LINE_COUNT; line++) {
		char value[SIGN_LINE_LENGTH + 1];
		size_t length = 0;

		for(size_t k = 0; k < SIGN_LINE_LENGTH; k++) {
			char c = text[line * SIGN_LINE_LENGTH + k];

			if(c < ' ' || c > '~')
				c = ' ';

			value[length++] = c;
		}

		while(length > 0 && value[length - 1] == ' ')
			length--;

		if(length > BETA_SIGN_LINE_LENGTH)
			length = BETA_SIGN_LINE_LENGTH;

		value[length] = '\0';

		if(!compound_add(tile_entity, node_string(sign_text_names[line],
												  value)))
			goto error;
	}

	return tile_entity;

error:
	nbt_free(tile_entity);
	return NULL;
}



struct nbt_list* tile_entity_build_list(nbt_node* old_tile_entities,
										struct server_local* s,
										struct server_chunk* sc, w_coord_t cx,
										w_coord_t cz) {
	struct nbt_list* list = list_new(TAG_COMPOUND);

	if(!list)
		return NULL;

	if(old_tile_entities && old_tile_entities->type == TAG_LIST) {
		struct list_head* current;
		list_for_each(current,
					  &old_tile_entities->payload.tag_list->entry) {
			nbt_node* tile_entity
				= list_entry(current, struct nbt_list, entry)->data;

			if(!tile_entity || tile_entity->type != TAG_COMPOUND)
				continue;

			const char* id = tile_entity_id(tile_entity);
			bool drop = false;

			if(id && (strcmp(id, "Chest") == 0
					  || strcmp(id, "Sign") == 0
						|| strcmp(id, "Furnace") == 0)){
				int32_t x, y, z;

				if(compound_get_int(tile_entity, "x", &x)
				   && compound_get_int(tile_entity, "y", &y)
				   && compound_get_int(tile_entity, "z", &z)) {
					bool chest = strcmp(id, "Chest") == 0;
					bool furnace = strcmp(id, "Furnace") == 0;
					uint8_t block
						= chunk_block_id(sc, cx, cz, x, y, z);

					if(chest) {
						if(block != BLOCK_CHEST) {
							drop = true;
						} else if(s
								  && find_block_pos(s->chest_pos, MAX_CHESTS,
													x, y, z)
									  >= 0) {
							// an updated tile entity will be added below
							drop = true;
						}
					}else if(furnace) {
						if((block != BLOCK_FURNACE)&&(block != BLOCK_FURNACE_LIT)) {
							drop = true;
						} else if(s
								  && find_block_pos(s->furnace_pos, MAX_FURNACES,
													x, y, z)
									  >= 0) {
							// an updated tile entity will be added below
							drop = true;
						}
					} else {
						bool sign_block = block == BLOCK_SIGN
							|| block == BLOCK_SIGN_STANDING;

						if(!sign_block) {
							drop = true;
						} else if((block == BLOCK_SIGN
							|| block == BLOCK_SIGN_STANDING) && s
								  && find_block_pos(s->sign_pos, MAX_SIGNS, x,
													y, z)
									  >= 0) {
							// an updated tile entity will be added below
							drop = true;
						}
					}
				}
			}

			if(drop)
				continue;

			nbt_node* copy = nbt_clone(tile_entity);

			if(!copy || !list_append(list, copy)) {
				nbt_free(copy);
				nbt_free_list(list);
				return NULL;
			}
		}
	}

	if(s) {
		for(size_t k = 0; k < MAX_CHESTS; k++) {
			int x = s->chest_pos[k].x;
			int y = s->chest_pos[k].y;
			int z = s->chest_pos[k].z;

			if(y < 0 || !in_chunk(x, z, cx, cz)
			   || chunk_block_id(sc, cx, cz, x, y, z) != BLOCK_CHEST)
				continue;

			nbt_node* tile_entity = chest_tile_entity_new(
				x, y, z, s->chest_items[k]);

			if(!tile_entity || !list_append(list, tile_entity)) {
				nbt_free(tile_entity);
				nbt_free_list(list);
				return NULL;
			}
		}

		for(size_t k = 0; k < MAX_FURNACES; k++) {
			int x = s->furnace_pos[k].x;
			int y = s->furnace_pos[k].y;
			int z = s->furnace_pos[k].z;

			if(y < 0 || !in_chunk(x, z, cx, cz)
			   || (chunk_block_id(sc, cx, cz, x, y, z) != BLOCK_FURNACE)
				&&(chunk_block_id(sc, cx, cz, x, y, z) != BLOCK_FURNACE_LIT))
				continue;

			nbt_node* tile_entity = furnace_tile_entity_new(
				x, y, z, s->furnace_items[k]);

			if(!tile_entity || !list_append(list, tile_entity)) {
				nbt_free(tile_entity);
				nbt_free_list(list);
				return NULL;
			}
		}

		for(size_t k = 0; k < MAX_SIGNS; k++) {
			int x = s->sign_pos[k].x;
			int y = s->sign_pos[k].y;
			int z = s->sign_pos[k].z;

			if(y < 0 || !in_chunk(x, z, cx, cz)
			   || chunk_block_id(sc, cx, cz, x, y, z) != BLOCK_SIGN)
				continue;

			nbt_node* tile_entity
				= sign_tile_entity_new(x, y, z, s->sign_texts[k]);

			if(!tile_entity || !list_append(list, tile_entity)) {
				nbt_free(tile_entity);
				nbt_free_list(list);
				return NULL;
			}
		}
	}

	return list;
}
