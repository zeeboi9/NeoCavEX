

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asndlib.h>

#include "oggplayer.h"
#include "dig.h"
#include "dug.h"
#include "random.h"
#include "break.h"
#include "footsteps.h"
#include "../entity/entity.h"
#include "../block/blocks_data.h"
#include "../block/blocks.h"
#include "../game/game_state.h"



void sound_step(enum block_material block){
    int random_variant = rand() % 3;

    if (block == MATERIAL_WOOD){
        if (rand() % 2 == 0) {
            PlayOgg(dug_node_1_ogg, dug_node_1_ogg_len, 0, OGG_ONE_TIME);
        } else {
            PlayOgg(dug_node_2_ogg, dug_node_2_ogg_len, 0, OGG_ONE_TIME);
        }

    } else if (block == MATERIAL_STONE){
        if (rand() % 2 == 0) {
            PlayOgg(dug_node_1_ogg, dug_node_1_ogg_len, 0, OGG_ONE_TIME);
        } else {
            PlayOgg(dug_node_2_ogg, dug_node_2_ogg_len, 0, OGG_ONE_TIME);
        }
    } else if (block == MATERIAL_WOOL){
        if (random_variant == 0) PlayOgg(snow_footstep_1_ogg, snow_footstep_1_ogg_len, 0, OGG_ONE_TIME);
        else if (random_variant == 1) PlayOgg(snow_footstep_2_ogg, snow_footstep_2_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(snow_footstep_3_ogg, snow_footstep_3_ogg_len, 0, OGG_ONE_TIME);

    } else if (block == MATERIAL_ORGANIC){
        if (rand() % 2 == 0) PlayOgg(dirt_footstep_1_ogg, dirt_footstep_1_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(dirt_footstep_2_ogg, dirt_footstep_2_ogg_len, 0, OGG_ONE_TIME);

    } else if (block == MATERIAL_SAND){
        if (random_variant == 0) PlayOgg(sand_footstep_1_ogg, sand_footstep_1_ogg_len, 0, OGG_ONE_TIME);
        else if (random_variant == 1) PlayOgg(sand_footstep_2_ogg, sand_footstep_2_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(sand_footstep_3_ogg, sand_footstep_3_ogg_len, 0, OGG_ONE_TIME);

    } else if (block == MATERIAL_GLASS){
        PlayOgg(glass_footstep_ogg, glass_footstep_ogg_len, 0, OGG_ONE_TIME);
	}
}

void sound_mine(enum block_material block){
	int random_variant = rand() % 3;

	if (block == MATERIAL_WOOD){
        if (random_variant == 0) PlayOgg(wood_1_ogg, wood_1_ogg_len, 0, OGG_ONE_TIME);
        else if (random_variant == 1) PlayOgg(wood_2_ogg, wood_2_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(wood_3_ogg, wood_3_ogg_len, 0, OGG_ONE_TIME);
	}else if (block == MATERIAL_STONE){
		if (random_variant == 0) PlayOgg(dig_cracky_1_ogg, dig_cracky_1_ogg_len, 0, OGG_ONE_TIME);
        else if (random_variant == 1) PlayOgg(dig_cracky_2_ogg, dig_cracky_2_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(dig_cracky_3_ogg, dig_cracky_3_ogg_len, 0, OGG_ONE_TIME);

	}else if (block == MATERIAL_WOOL){
        if (random_variant == 0) PlayOgg(snow_footstep_1_ogg, snow_footstep_1_ogg_len, 0, OGG_ONE_TIME);
        else if (random_variant == 1) PlayOgg(snow_footstep_2_ogg, snow_footstep_2_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(snow_footstep_3_ogg, snow_footstep_3_ogg_len, 0, OGG_ONE_TIME);

	}else if (block == MATERIAL_ORGANIC){
        if (rand() % 2 == 0) PlayOgg(dirt_footstep_1_ogg, dirt_footstep_1_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(dirt_footstep_2_ogg, dirt_footstep_2_ogg_len, 0, OGG_ONE_TIME);

	}else if (block == MATERIAL_SAND){
		PlayOgg(dig_snappy_ogg, dig_snappy_ogg_len, 0, OGG_ONE_TIME);

	}else if (block == MATERIAL_GLASS){
		if (random_variant == 0) PlayOgg(break_glass_1_ogg, break_glass_1_ogg_len, 0, OGG_ONE_TIME);
        else if (random_variant == 1) PlayOgg(break_glass_2_ogg, break_glass_2_ogg_len, 0, OGG_ONE_TIME);
        else PlayOgg(break_glass_3_ogg, break_glass_3_ogg_len, 0, OGG_ONE_TIME);


	}
}

void sound_place(enum block_material block){

	if (block == MATERIAL_WOOD){
		if (rand() % 2 == 0) {
            PlayOgg(dug_node_1_ogg, dug_node_1_ogg_len, 0, OGG_ONE_TIME);
        } else {
            PlayOgg(dug_node_2_ogg, dug_node_2_ogg_len, 0, OGG_ONE_TIME);
        }
	}else if (block == MATERIAL_STONE){
		if (rand() % 2 == 0) {
			PlayOgg(dug_metal_1_ogg, dug_metal_1_ogg_len, 0, OGG_ONE_TIME);
		}else {
            PlayOgg(dug_metal_2_ogg, dug_metal_2_ogg_len, 0, OGG_ONE_TIME);
        }
	}else if (block == MATERIAL_WOOL){
        PlayOgg(snow_footstep_1_ogg, snow_footstep_1_ogg_len, 0, OGG_ONE_TIME);
	}else if (block == MATERIAL_ORGANIC){
        PlayOgg(dirt_footstep_1_ogg, dirt_footstep_1_ogg_len, 0, OGG_ONE_TIME);
	}else if (block == MATERIAL_SAND){
		if (rand() % 2 == 0) {
			PlayOgg(gravel_dug_1_ogg, gravel_dug_1_ogg_len, 0, OGG_ONE_TIME);
		}else {
            PlayOgg(gravel_dug_2_ogg, gravel_dug_2_ogg_len, 0, OGG_ONE_TIME);
        }
	}else if (block == MATERIAL_GLASS){
		PlayOgg(dig_oddly_breakable_by_hand_ogg, dig_oddly_breakable_by_hand_ogg_len, 0, OGG_ONE_TIME);
	}
}

void sound_water(bool t1){
	if (t1) {
        PlayOgg(water_footstep_1_ogg, water_footstep_1_ogg_len, 0, OGG_ONE_TIME);


	}

}

void sound_water_fall(bool t1){
	if (t1) {
		PlayOgg(water_ogg, water_ogg_len, 0, OGG_ONE_TIME);
	}
}

void sound_door(bool t1){
	if (t1) {
		PlayOgg(door_ogg, door_ogg_len, 0, OGG_ONE_TIME);
	}

}


void sound_ladder(bool t1){
	if (t1) {
		PlayOgg(ladder_ogg, ladder_ogg_len, 0, OGG_ONE_TIME);
	}

}

void sound_fall(bool t1){
	if (t1) {
		PlayOgg(hard_footstep_1_ogg, hard_footstep_1_ogg_len, 0, OGG_ONE_TIME);
	}

}

void sound_kaboom(bool t1){
	if (t1) {
		PlayOgg(tnt_ogg, tnt_ogg_len, 0, OGG_ONE_TIME);
	}

}

void sound_lava(bool t1){
	if (t1) {
		PlayOgg(lava_ogg, lava_ogg_len, 0, OGG_ONE_TIME);
	}
}

void sound_ouch(bool t1){
	if (t1) {
		PlayOgg(ouch_ogg, ouch_ogg_len, 0, OGG_ONE_TIME);
	}
}

void sound_screenshot(bool t1){
	if (t1) {
		PlayOgg(camera_ogg, camera_ogg_len, 0, OGG_ONE_TIME);
	}
}

void sound_button(bool t1){
	if (t1) {
		PlayOgg(button_ogg, button_ogg_len, 0, OGG_ONE_TIME);
	}
}






