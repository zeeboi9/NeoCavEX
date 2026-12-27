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

#ifndef TILE_ENTITY_ARCHIVE_H
#define TILE_ENTITY_ARCHIVE_H

#include "../cNBT/nbt.h"
#include "../world.h"

struct server_chunk;
struct server_local;

// Clears all cached chest/sign state. Call when loading a world before any
// chunks are loaded.
void tile_entity_reset(struct server_local* s);

// Releases cached chest/sign entries belonging to the given chunk after the
// chunk has been saved and unloaded.
void tile_entity_release_chunk(struct server_local* s, w_coord_t cx,
							   w_coord_t cz);

// Imports Beta 1.7.3 sign and chest tile entities from a parsed chunk NBT tree
// into the server's sign/chest storage.
void tile_entity_import_chunk(nbt_node* chunk, struct server_local* s,
							  struct server_chunk* sc, w_coord_t cx,
							  w_coord_t cz);

// Builds the TileEntities list for the chunk. Entries from old_tile_entities
// which are not handled by CavEX (or which do not correspond to a sign/chest
// block anymore) are preserved/dropped as appropriate.
struct nbt_list* tile_entity_build_list(nbt_node* old_tile_entities,
										struct server_local* s,
										struct server_chunk* sc, w_coord_t cx,
										w_coord_t cz);

nbt_node* chest_tile_entity_new(int x, int y, int z,
									   struct item_data* items);

nbt_node* sign_tile_entity_new(int x, int y, int z, const char* text);


#endif
