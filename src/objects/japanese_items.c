/**
 *    Name:        objects/japanese_items.c
 *    Description: MOD (visions85's branch mod): the Japanese set's things to break open, its bomb and its food
 *                 thrown out, list 1's types D5 to DC (JAPANESE ITEM BOXES, ATOMIC BOMBS, STRONGBOX, SMITHERS FRUIT)
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 *
 *    The routines the Japanese program has for them and the World program has not (its decompilation's, simpsonsj-decomp
 *    at 7e6e905: items' boxes D9 and their pickups D8, stacks D5 and their food packages D6, the strongbox D7, the bomb
 *    DA, the food thrower DB and the food it throws DC), their calls fitted to the World program's routines. They run
 *    in that set's banks, mirrored (bank + 40: simpsons_set_lines keeps it, the board reads that set's data there,
 *    runtime/src/assets.c), so the data they name is that set's at its own addresses: its setups, tables, animations,
 *    their sprites (the sprite ROM both sets share); none of it is in this repository. The four tables its registry
 *    copies are read from that set's places (game_japanese_byte).
 */
#include "game.h"
#include "game/japanese.h"
#include "simpsons/machine.h"

#include <stdio.h>
#include <stdlib.h>

/* (that set's addresses of what these routines name: its banks', read through the mirror) */
#define bomb_blast_table_ADDRESS 0x7A80u    /* 02DA80 (the Japanese set's) */
#define bomb_explode_table_ADDRESS 0x7A78u    /* 02DA78 (the Japanese set's) */
#define bomb_start_table_ADDRESS 0x7DB7u    /* 02DDB7 (the Japanese set's) */
#define bomb_steps_table_ADDRESS 0x7DBDu    /* 02DDBD (the Japanese set's) */
#define charging_scenery_charge_table_ADDRESS 0x7DA9u    /* 02DDA9 (the Japanese set's) */
#define dropped_pickup_land_table_ADDRESS 0x7F8Du    /* 035F8D (the Japanese set's) */
#define dropped_pickup_start_table_ADDRESS 0x7F78u    /* 035F78: bank 1A (the Japanese set's) */
#define dropped_pickup_start_table_2_ADDRESS 0x7FA8u    /* 035FA8 (the Japanese set's) */
#undef food_jump_out_setup_ADDRESS
#define food_jump_out_setup_ADDRESS 0x7A54u    /* 02FA54 (the Japanese set's) */
#define food_jump_out_start_table_ADDRESS 0x7A44u    /* 02FA44: bank 17 (the Japanese set's) */
#undef food_moves_ADDRESS
#define food_moves_ADDRESS 0x7A62u    /* 02FA62 (the Japanese set's) */
#define food_package_hit_steps_table_ADDRESS 0x7FF2u    /* 035FF2 (the Japanese set's) */
#define food_package_open_table_ADDRESS 0x7FFCu    /* 035FFC: bank 1A (the Japanese set's) */
#define food_package_start_table_ADDRESS 0x7FF6u    /* 035FF6 (the Japanese set's) */
#define food_thrower_throw_table_ADDRESS 0x79EAu    /* 02F9EA (the Japanese set's) */
#define item_box_break_table_ADDRESS 0x7FA0u    /* 035FA0 (the Japanese set's) */
#define item_box_hit_steps_table_ADDRESS 0x7FAEu    /* 035FAE (the Japanese set's) */
#define item_box_start_table_ADDRESS 0x7F91u    /* 035F91: bank 1A (the Japanese set's) */
#define item_box_vanish_table_ADDRESS 0x7FB6u    /* 035FB6 (the Japanese set's) */
#define item_stack_break_in_two_more_table_ADDRESS 0x7FCAu    /* 035FCA (the Japanese set's) */
#define item_stack_break_in_two_more_table_2_ADDRESS 0x7FD2u    /* 035FD2 (the Japanese set's) */
#define item_stack_break_in_two_table_ADDRESS 0x7FBAu    /* 035FBA (the Japanese set's) */
#define item_stack_break_in_two_table_2_ADDRESS 0x7FC2u    /* 035FC2 (the Japanese set's) */
#define item_stack_break_table_ADDRESS 0x7FE2u    /* 035FE2 (the Japanese set's) */
#define item_stack_throw_pickup_table_ADDRESS 0x7FDAu    /* 035FDA (the Japanese set's) */
#define item_stack_throw_pickup_table_2_ADDRESS 0x7FECu    /* 035FEC (the Japanese set's) */
#define item_taken_table_ADDRESS 0x7A24u    /* 02FA24 (the Japanese set's) */
#define strongbox_burst_table_ADDRESS 0x7FC9u    /* 031FC9 (the Japanese set's) */
#define strongbox_burst_table_2_ADDRESS 0x7FEFu    /* 031FEF (the Japanese set's) */
#define strongbox_shake_steps_table_ADDRESS 0x7FE9u    /* 031FE9 (the Japanese set's) */
#define strongbox_start_table_ADDRESS 0x7FE3u    /* 031FE3 (the Japanese set's) */
#define unused_kind_b7_speed_up_table_ADDRESS 0x79E6u    /* 02F9E6 (the Japanese set's) */
#undef unused_obstacle_setup_ADDRESS
#define unused_obstacle_setup_ADDRESS 0x79FEu    /* 02F9FE (the Japanese set's) */
#define woman_in_green_carrier_done_table_ADDRESS 0x7FD5u    /* 031FD5 (the Japanese set's) */

/* (scratch bytes of the work RAM its routines name: the World program's names for them are others) */
#define unk_48F4 RAM8(0x48F4u)
#define unk_48F5 RAM8(0x48F5u)

/* (a word of that set's data at its place, big-endian) */
static uint16_t japanese_word(uint32_t place)
{
	return (uint16_t)(((uint32_t)game_japanese_byte(place) << 8) | game_japanese_byte(place + 1u));
}

static void bomb_blast(uint16_t object);
static void bomb_blast_end(uint16_t object);
static void bomb_bounce(uint16_t object);
static uint16_t bomb_explode(uint16_t object, uint16_t palette_job);
static void bomb_fly(uint16_t object);
static void bomb_lie(void);
static void bomb_pick_up(uint16_t object);
static uint16_t bomb_start(uint16_t object);
static uint16_t bomb_steps(uint16_t object);
static void bomb_throw(uint16_t object);
static uint16_t bomb_toss(uint16_t object);
static void dropped_pickup_land(uint16_t object);
static uint16_t dropped_pickup_start(uint16_t object);
static void food_package_done(void);
static void food_package_hit_sound(uint16_t object);
static uint16_t food_package_hit_steps(uint16_t object);
static uint16_t food_package_open(uint16_t object, uint16_t u);
static uint16_t food_package_start(uint16_t object);
static uint16_t item_box_break(uint16_t object);
static uint16_t item_box_hit_steps(uint16_t object);
static uint16_t item_box_start(uint16_t object);
static void item_box_vanish(uint16_t object);
static void item_box_wait(uint16_t object);
static uint16_t item_stack_break(uint16_t object);
static uint16_t item_stack_break_in_two(uint16_t object);
static uint16_t item_stack_break_in_two_more(uint16_t object);
static uint16_t item_stack_start(uint16_t object);
static uint16_t item_stack_throw_pickup(uint16_t object);
static void item_stack_wait(void);
static void food_scatter_bounce(uint16_t object);
static void food_scatter_expire(uint16_t object);
static void food_scatter_puff(uint16_t object);
static uint16_t food_scatter_start(uint16_t object);
static uint16_t strongbox_burst(uint16_t object);
static void strongbox_end(uint16_t object);
static void strongbox_fall(uint16_t object);
static uint16_t strongbox_hit(uint16_t object, uint16_t u);
static void strongbox_raise_floor(uint16_t object, uint16_t raise_steps, uint16_t *p_floor_place, uint32_t *p_left_caller);
static void strongbox_remove(uint16_t object);
static uint16_t strongbox_restore_floor(uint16_t object);
static void strongbox_shake_back(uint16_t object);
static uint16_t strongbox_shake_steps(uint16_t object);
static void strongbox_shake_up(uint16_t object);
static void strongbox_stand(void);
static uint16_t strongbox_start(uint16_t object, uint16_t setup);
static uint16_t food_thrower_start(uint16_t object);
static uint16_t food_thrower_throw(uint16_t object, uint16_t object_2);

/* (from the Japanese decompilation's objects/bank_entries.c) */
uint16_t dropped_pickup_update(uint16_t object, uint8_t state)
{
	uint8_t b = 0;
	uint16_t u = 0;

	b = (uint8_t)state;
	u = 0x7F30u;
	switch ((int8_t)(uint8_t)((uint32_t)b << 1))
	{
	case 0:
		return dropped_pickup_start(object);
	case 2:
		dropped_pickup_land(object);
		return u;
	}
	unreachable();
}

/* (from the Japanese decompilation's objects/bank_entries.c) */
uint16_t food_package_update(uint16_t object, uint8_t state)
{
	uint32_t carry = 0;
	uint8_t b = 0;
	uint16_t u = 0;

	b = (uint8_t)state;
	u = item_stack_throw_pickup_table_2_ADDRESS;
	switch ((int8_t)(uint8_t)((uint32_t)b << 1))
	{
	case 0:
		u = food_package_start(object);
		break;
	case 2:
		u = food_package_open(object, u);
		break;
	case 4:
		food_package_done();
		break;
	case 6:
		food_package_hit_sound(object);
		break;
	case 8:
		dropped_pickup_land(object);
		break;
	case -10:
		u = item_stack_break_in_two(object);
		break;
	case -8:
		u = item_stack_break_in_two_more(object);
		break;
	case -6:
		u = item_stack_throw_pickup(object);
		break;
	case -4:
	case -2:
		u = food_package_hit_steps(object);
		break;
	}
	u = object_take_special_hit(object, u);
	remove_off_screen(object, carry);
	return u;
}

/* (from the Japanese decompilation's objects/bank_entries.c) */
uint16_t item_box_update(uint16_t object, uint8_t state)
{
	uint32_t carry = 0;
	uint8_t b = 0;
	uint16_t u = 0;

	b = (uint8_t)state;
	u = dropped_pickup_land_table_ADDRESS;
	switch ((int8_t)(uint8_t)((uint32_t)b << 1))
	{
	case 0:
		u = item_box_start(object);
		break;
	case 2:
		item_box_wait(object);
		break;
	case -4:
	case -2:
		u = item_box_hit_steps(object);
		break;
	}
	u = object_take_special_hit(object, u);
	remove_off_screen(object, carry);
	return u;
}

/* (from the Japanese decompilation's objects/bank_entries.c) */
uint16_t item_stack_update(uint16_t object, uint8_t state)
{
	uint32_t carry = 0;
	uint8_t b = 0;
	uint16_t u = 0;

	b = (uint8_t)state;
	u = item_box_vanish_table_ADDRESS;
	switch ((int8_t)(uint8_t)((uint32_t)b << 1))
	{
	case 0:
		u = item_stack_start(object);
		break;
	case 2:
		item_stack_wait();
		break;
	case -8:
		u = item_box_break(object);
		break;
	case -6:
		item_box_vanish(object);
		break;
	case -4:
	case -2:
		u = item_stack_break(object);
		break;
	}
	u = object_take_special_hit(object, u);
	remove_off_screen(object, carry);
	return u;
}

/* (from the Japanese decompilation's objects/bird_item.c) */
uint16_t food_scatter_update(uint16_t object, uint8_t state)
{
	uint8_t b = 0;
	uint16_t u = 0;

	b = (uint8_t)state;
	u = item_taken_table_ADDRESS;
	switch ((int8_t)(uint8_t)((uint32_t)b << 1))
	{
	case 0:
		return food_scatter_start(object);
	case 2:
		food_scatter_bounce(object);
		return u;
	case 4:
	case 20:
	case 98:
		food_eaten(object);
		return u;
	case 6:
	case 22:
	case 100:
		food_eaten_shrink(object);
		return u;
	case 8:
	case 24:
	case 102:
		food_eaten_vanish(object);
		return u;
	case 10:
	case 26:
		food_scatter_expire(object);
		return u;
	case 12:
	case 28:
		food_scatter_puff(object);
		return u;
	case 14:
	case 30:
		food_jump_out_vanish(object);
		return u;
	case 16:
		return food_jump_out_start(object);
	case 18:
		food_jump_out_bounce(object);
		return u;
	}
	unreachable();
}

/* (from the Japanese decompilation's objects/bird_item.c) */
uint16_t food_thrower_update(uint16_t object, uint8_t state)
{
	uint8_t b = 0;
	uint16_t object_2 = 0;

	b = (uint8_t)state;
	object_2 = unused_kind_b7_speed_up_table_ADDRESS;
	switch ((int8_t)(uint8_t)((uint32_t)b << 1))
	{
	case 0:
		return food_thrower_start(object);
	case 2:
		return food_thrower_throw(object, object_2);
	}
	unreachable();
}

/* (from the Japanese decompilation's objects/bomb.c) */
static void bomb_blast(uint16_t object)
{
	uint8_t action_step = 0;

	leftover_y = bomb_blast_table_ADDRESS;
	vector_set_hit_box(object);
	OBJECT(object)->flags = 0x80u;
	check_hits_with_enemies(object);
	action_step = OBJECT(object)->action_step;
	OBJECT(object)->action_step = action_step + 1u;
	bomb_blast_end(object);
}

/* (from the Japanese decompilation's objects/bomb.c) */
static void bomb_blast_end(uint16_t object)
{
	uint8_t animation_flags = 0;

	animation_flags = OBJECT(object)->animation_flags;
	if (animation_flags & 1u)
		OBJECT(object)->flags = 0u;
}

/* (from the Japanese decompilation's objects/bomb.c) */
static void bomb_bounce(uint16_t object)
{
	uint32_t negative = 0;
	uint8_t a = 0;
	uint16_t d = 0;
	uint8_t timer = 0, t1 = 0, action_step = 0;
	uint16_t x_speed = 0;

	{
		uint16_t gravity_d = 0;
		uint32_t gravity_landed = 0;

		vector_apply_gravity(object, &gravity_d, &gravity_landed);
	}
	timer = OBJECT(object)->timer;
	OBJECT(object)->timer = timer - 1u;
	if (timer != 1u)
	{
		vector_floor_ahead(object, &d, &negative);
		a = (uint8_t)(d >> 8);
		t1 = (uint8_t)OBJECT(object)->z;
		if (t1 < (uint8_t)((((a & 0xFu) << 1) << 1) << 1))
		{
			x_speed = OBJECT(object)->x_speed;
			OBJECT(object)->x_speed = 0u - x_speed;
		}
		return;
	}
	OBJECT(object)->x_speed = 0;
	OBJECT(object)->y_speed = 0;
	OBJECT(object)->z_speed = 0;
	action_step = OBJECT(object)->action_step;
	OBJECT(object)->action_step = action_step + 1u;
}

/* (from the Japanese decompilation's objects/bomb.c) */
static uint16_t bomb_explode(uint16_t object, uint16_t palette_job)
{
	uint32_t zero = 0, negative = 0, overflow = 0, carry = 0;
	uint16_t command = 0, request = 0;
	uint8_t attributes = 0, action_step = 0;

	screen_shake_on = 1u;
	screen_shake_kind = 0u;
	palette_request_kind = 6u;
	request = 0xE20u;
	palette_job = vector_palette_request(palette_job, request);
	command = 0x4C00u;
	vector_queue_sound(command);
	OBJECT(object)->kind = 0x9Eu;
	OBJECT(object)->animation = 0x88u;
	attributes = OBJECT(object)->attributes;
	OBJECT(object)->attributes = (attributes & 0x70u) | 0x83u;
	leftover_y = bomb_explode_table_ADDRESS;
	vector_set_hit_box(object);
	OBJECT(object)->flags = 0xC0u;
	action_step = OBJECT(object)->action_step;
	OBJECT(object)->action_step = action_step + 1u;
	return palette_job;
}

/* (from the Japanese decompilation's objects/bomb.c) */
static void bomb_fly(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, landed = 0;
	uint16_t command = 0;

	{
		uint16_t gravity_d = 0;

		vector_apply_gravity(object, &gravity_d, &landed);
	}
	if (landed == 0u)
		return;
	command = 0x5200u;
	vector_queue_sound(command);
	OBJECT(object)->state = 0xFEu;
	OBJECT(object)->action = 0u;
}

/* (from the Japanese decompilation's objects/bomb.c) */
static void bomb_lie(void)
{
}

/* (from the Japanese decompilation's objects/bomb.c) */
static void bomb_pick_up(uint16_t object)
{
	uint8_t state = 0;

	OBJECT(object)->flags = 0x80u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state - 1u;
}

/* (from the Japanese decompilation's objects/bomb.c) */
static uint16_t bomb_start(uint16_t object)
{
	uint16_t u = 0;
	uint8_t attributes = 0, state = 0;

	u = bomb_start_table_ADDRESS;
	vector_object_setup(object, u);
	attributes = OBJECT(object)->attributes;
	OBJECT(object)->attributes = (attributes & 0x30u) | 0x87u;
	OBJECT(object)->timer = 0x20u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	return u;
}

/* (from the Japanese decompilation's objects/bomb.c) */
static uint16_t bomb_steps(uint16_t object)
{
	uint16_t u = 0;
	uint8_t action_step = 0;

	u = bomb_steps_table_ADDRESS;
	action_step = OBJECT(object)->action_step;
	switch ((int8_t)(uint8_t)((uint32_t)action_step << 1))
	{
	case 0:
		bomb_bounce(object);
		return u;
	case 2:
		return bomb_explode(object, u);
	case 4:
		bomb_blast(object);
		return u;
	case 6:
		bomb_blast_end(object);
		return u;
	case 8:
		return obstacle_smashed_steps(object);
	case 10:
		return obstacle_knocked_steps(object);
	case 12:
		{
		uint32_t left_caller = 0;

		obstacle_start(object, &u, &left_caller);
		return u;
	}
	case 14:
		{
		uint32_t left_caller = 0;

		obstacle_settle(object, &u, &left_caller);
		return u;
	}
	case 16:
		obstacle_lie();
		return u;
	case 18:
		return obstacle_pick_up(object);
	case 20:
		obstacle_throw(object);
		return u;
	case 22:
		obstacle_fly(object);
		return u;
	case 24:
		return obstacle_rebound(object);
	case 26:
		obstacle_rebound_rise(object);
		return u;
	case 28:
		obstacle_rebound_fall(object);
		return u;
	}
	unreachable();
}

/* (from the Japanese decompilation's objects/bomb.c) */
static void bomb_throw(uint16_t object)
{
	uint32_t negative = 0;
	uint8_t a = 0;
	uint16_t d = 0;
	uint8_t t1 = 0, state = 0;
	uint16_t x_speed = 0;

	d = 0u;
	vector_floor_at_offset(object, &d, &negative);
	a = (uint8_t)(d >> 8);
	t1 = (uint8_t)OBJECT(object)->z;
	if (t1 <= (uint8_t)((((a & 0xFu) << 1) << 1) << 1))
	{
		OBJECT(object)->x_speed = 0;
		OBJECT(object)->state = 0xFEu;
		return;
	}
	OBJECT(object)->carried = 0u;
	x_speed = OBJECT(object)->x_speed;
	OBJECT(object)->x_speed = (int16_t)x_speed >> 1;
	OBJECT(object)->animation = 0xB9u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
}

/* (from the Japanese decompilation's objects/bomb.c) */
static uint16_t bomb_toss(uint16_t object)
{
	uint16_t object_2 = 0;
	uint8_t attributes = 0, state = 0;
	uint16_t parent = 0, x_speed = 0;

	OBJECT(object)->carried = 0u;
	OBJECT(object)->z_speed = 0x600;
	OBJECT(object)->animation = 0xB9u;
	OBJECT(object)->x_speed = 0x80;
	parent = OBJECT(object)->parent;
	object_2 = parent;
	attributes = OBJECT(object_2)->attributes;
	if ((attributes & 0x40u) == 0u)
	{
		x_speed = OBJECT(object)->x_speed;
		OBJECT(object)->x_speed = 0u - x_speed;
	}
	state = OBJECT(object)->state;
	OBJECT(object)->state = state - 1u;
	return object_2;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static void dropped_pickup_land(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, landed = 0;
	uint16_t command = 0;
	uint8_t per_kind_3E = 0;

	{
		uint16_t gravity_d = 0;

		vector_apply_gravity(object, &gravity_d, &landed);
	}
	if (landed == 0u)
		return;
	OBJECT(object)->x_speed = 0;
	command = 0x2000u;
	vector_queue_sound(command);
	per_kind_3E = OBJECT(object)->per_kind_3E;
	OBJECT(object)->type = per_kind_3E;
	OBJECT(object)->state = 0u;
	OBJECT(object)->action = 0u;
	OBJECT(object)->action_step = 0u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t dropped_pickup_start(uint16_t object)
{
	uint32_t negative = 0;
	uint8_t floor_height = 0;
	uint16_t floor_cell = 0, next_parameters = 0, record = 0, setup = 0;
	uint8_t parameter = 0, next_type = 0, attributes = 0, record_attributes = 0, parameter_2 = 0, parameter_3 = 0, state = 0;
	uint16_t kind_and_animation = 0;

	setup = dropped_pickup_start_table_2_ADDRESS;
	vector_object_setup(object, setup);
	OBJECT(object)->flags = 0x88u;
	parameter = OBJECT(object)->parameter;
	record = 0x7F34u + (int8_t)(((uint32_t)parameter << 1) << 1);
	kind_and_animation = DATA16(record);
	OBJECT(object)->kind = (uint8_t)(kind_and_animation >> 8u);
	OBJECT(object)->animation = (uint8_t)kind_and_animation;
	next_type = mem_read8(record + 2u);
	OBJECT(object)->per_kind_3E = next_type;
	attributes = OBJECT(object)->attributes;
	record_attributes = mem_read8(record + 3u);
	OBJECT(object)->attributes = (attributes & 0x30u) | record_attributes;
	OBJECT(object)->z_speed = 0x600;
	parameter_2 = OBJECT(object)->parameter;
	if (parameter_2 != 0xEu)
	{
		floor_cell = 0u;
		vector_floor_at_offset(object, &floor_cell, &negative);
		floor_height = (uint8_t)(floor_cell >> 8);
		OBJECT(object)->floor_z = (OBJECT(object)->floor_z & 0xFF00u) | ((((floor_height & 0xFu) << 1) << 1) << 1 & 0xFFu);
	}
	else
	{
		OBJECT(object)->floor_z = 0u;
		OBJECT(object)->attributes = 0x10u;
		OBJECT(object)->x_speed = 0x400;
	}
	next_parameters = dropped_pickup_start_table_ADDRESS;
	parameter_3 = OBJECT(object)->parameter;
	OBJECT(object)->parameter = game_japanese_byte(0x035F78u + (uint32_t)((int8_t)parameter_3));
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	return next_parameters;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static void food_package_done(void)
{
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static void food_package_hit_sound(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, carry = 0;
	uint16_t command = 0;
	uint8_t action_step = 0;

	command = 0x1C00u;
	vector_queue_sound(command);
	action_step = OBJECT(object)->action_step;
	OBJECT(object)->action_step = action_step + 1u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t food_package_hit_steps(uint16_t object)
{
	uint16_t u = 0;
	uint8_t action_step = 0;

	for (;;)
	{
		u = food_package_hit_steps_table_ADDRESS;
		action_step = OBJECT(object)->action_step;
		switch ((int8_t)(uint8_t)((uint32_t)action_step << 1))
		{
		case 0:
			food_package_hit_sound(object);
			return u;
		case 2:
			break;
		case -16:
			return item_stack_break_in_two(object);
		case -14:
			return item_stack_break_in_two_more(object);
		case -12:
			return item_stack_throw_pickup(object);
		case -10:
		case -8:
			continue;
		case -6:
			return food_package_start(object);
		case -4:
			return food_package_open(object, u);
		case -2:
			food_package_done();
			return u;
		}
		break;
	}
	dropped_pickup_land(object);
	return u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t food_package_open(uint16_t object, uint16_t u)
{
	uint32_t negative = 0;
	uint8_t a = 0, animation = 0;
	uint16_t d = 0, u_2 = 0;
	uint8_t animation_flags = 0, parameter = 0, state = 0;

	animation_flags = OBJECT(object)->animation_flags;
	if ((animation_flags & 1u) == 0u)
	{
		food_package_done();
		return u;
	}
	OBJECT(object)->flags = 0xC0u;
	OBJECT(object)->kind = 9u;
	u_2 = food_package_open_table_ADDRESS;
	parameter = OBJECT(object)->parameter;
	animation = game_japanese_byte(0x035FFCu + (uint32_t)((int8_t)parameter));
	OBJECT(object)->animation = animation;
	OBJECT(object)->parameter = animation & 0x7Fu;
	OBJECT(object)->per_kind_3E = 0x27u;
	d = 0u;
	vector_floor_at_offset(object, &d, &negative);
	a = (uint8_t)(d >> 8);
	OBJECT(object)->floor_z = (OBJECT(object)->floor_z & 0xFF00u) | ((((a & 0xFu) << 1) << 1) << 1 & 0xFFu);
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	food_package_done();
	return u_2;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t food_package_start(uint16_t object)
{
	uint16_t u = 0;
	uint8_t state = 0;

	u = food_package_start_table_ADDRESS;
	vector_object_setup(object, u);
	OBJECT(object)->flags = 0x80u;
	OBJECT(object)->attributes = 0x10u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	return u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_box_break(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, slot_found = 0;
	uint16_t command = 0, ignored16 = 0, ignored16_2 = 0, object_2 = 0;
	uint8_t carried = 0, parameter = 0, action_step = 0;

	OBJECT(object)->flags = 0x80u;
	carried = OBJECT(object)->carried;
	if (carried != 0u)
	{
		OBJECT(object)->kind = 4u;
		OBJECT(object)->animation = 0x80u;
	}
	else
	{
		OBJECT(object)->kind = 0x12u;
		OBJECT(object)->animation = 0x98u;
	}
	command = 0x1C00u;
	vector_queue_sound(command);
	leftover_y = item_box_break_table_ADDRESS;
	vector_spawn_child(object, &ignored16, &object_2, &ignored16_2, &slot_found);
	if (slot_found)
	{
		parameter = OBJECT(object)->parameter;
		OBJECT(object_2)->parameter = parameter;
	}
	action_step = OBJECT(object)->action_step;
	OBJECT(object)->action_step = action_step + 1u;
	return object_2;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_box_hit_steps(uint16_t object)
{
	uint16_t u = 0;
	uint8_t action_step = 0;

	u = item_box_hit_steps_table_ADDRESS;
	action_step = OBJECT(object)->action_step;
	switch ((int8_t)(uint8_t)((uint32_t)action_step << 1))
	{
	case 0:
		return item_box_break(object);
	case 2:
		item_box_vanish(object);
		return u;
	case 4:
	case 6:
		return item_stack_break(object);
	case 8:
		return item_stack_start(object);
	case 10:
		item_stack_wait();
		return u;
	}
	unreachable();
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_box_start(uint16_t object)
{
	uint8_t carried = 0;
	uint16_t setup = 0, u = 0;
	uint8_t parameter = 0, state = 0;

	setup = dropped_pickup_start_table_2_ADDRESS;
	vector_object_setup(object, setup);
	OBJECT(object)->attributes = 0x10u;
	u = item_box_start_table_ADDRESS;
	parameter = OBJECT(object)->parameter;
	carried = game_japanese_byte(0x035F91u + (uint32_t)((int8_t)parameter));
	OBJECT(object)->carried = carried;
	if (carried != 0u)
		OBJECT(object)->flags = 0x40u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	item_box_wait(object);
	return u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static void item_box_vanish(uint16_t object)
{
	uint8_t animation_flags = 0;

	animation_flags = OBJECT(object)->animation_flags;
	if (animation_flags & 1u)
		OBJECT(object)->flags = 0u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static void item_box_wait(uint16_t object)
{
	uint8_t parameter = 0;

	parameter = OBJECT(object)->parameter;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_stack_break(uint16_t object)
{
	uint16_t u = 0;
	uint8_t parameter = 0;

	u = item_stack_break_table_ADDRESS;
	parameter = OBJECT(object)->parameter;
	switch ((int8_t)(uint8_t)((uint32_t)parameter << 1))
	{
	case 0:
		return item_stack_break_in_two(object);
	case 2:
		return item_stack_break_in_two_more(object);
	case 4:
		return item_stack_throw_pickup(object);
	case 6:
	case 8:
		return food_package_hit_steps(object);
	case 10:
		return food_package_start(object);
	case 12:
		return food_package_open(object, u);
	case 14:
		food_package_done();
		return u;
	case 16:
		food_package_hit_sound(object);
		return u;
	case 18:
		dropped_pickup_land(object);
		return u;
	}
	unreachable();
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_stack_break_in_two(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, carry = 0;
	uint16_t command = 0, ignored16 = 0, ignored16_2 = 0, ignored16_3 = 0, u = 0;

	leftover_y = item_stack_break_in_two_table_ADDRESS;
	vector_spawn_child(object, &ignored16, &ignored16_2, &ignored16_3, &carry);
	leftover_y = item_stack_break_in_two_table_2_ADDRESS;
	vector_spawn_child(object, &ignored16, &u, &ignored16_3, &carry);
	command = 0x1C00u;
	vector_queue_sound(command);
	OBJECT(object)->flags = 0u;
	return u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_stack_break_in_two_more(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, carry = 0;
	uint16_t command = 0, ignored16 = 0, ignored16_2 = 0, ignored16_3 = 0, u = 0;

	leftover_y = item_stack_break_in_two_more_table_ADDRESS;
	vector_spawn_child(object, &ignored16, &ignored16_2, &ignored16_3, &carry);
	leftover_y = item_stack_break_in_two_more_table_2_ADDRESS;
	vector_spawn_child(object, &ignored16, &u, &ignored16_3, &carry);
	command = 0x1C00u;
	vector_queue_sound(command);
	OBJECT(object)->flags = 0u;
	return u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_stack_start(uint16_t object)
{
	uint16_t u = 0;
	uint8_t state = 0;

	u = dropped_pickup_start_table_2_ADDRESS;
	vector_object_setup(object, u);
	OBJECT(object)->flags = 0x40u;
	OBJECT(object)->attributes = 0x10u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	item_stack_wait();
	return u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static uint16_t item_stack_throw_pickup(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, carry = 0;
	uint16_t command = 0, ignored16 = 0, ignored16_2 = 0, u = 0;

	leftover_y = item_stack_throw_pickup_table_ADDRESS;
	vector_spawn_child(object, &ignored16, &u, &ignored16_2, &carry);
	command = 0x1C00u;
	vector_queue_sound(command);
	OBJECT(object)->flags = 0u;
	return u;
}

/* (from the Japanese decompilation's objects/item_boxes.c) */
static void item_stack_wait(void)
{
}

/* (from the Japanese decompilation's objects/items.c) */
static void food_scatter_bounce(uint16_t object)
{
	uint32_t negative = 0, landed = 0;
	uint8_t a = 0;
	uint16_t d = 0;
	uint8_t per_kind_3C = 0, per_kind_3C_2 = 0, per_kind = 0;
	uint16_t z_speed = 0, per_kind_3E = 0, t1 = 0;

	z_speed = OBJECT(object)->z_speed;
	per_kind_3E = (((uint32_t)OBJECT(object)->per_kind_3E << 8u) | OBJECT(object)->per_kind_3F);
	t1 = z_speed - per_kind_3E;
	OBJECT(object)->z_speed = t1;
	landed = vector_check_landing(object);
	if (landed)
	{
		OBJECT(object)->flags = 0xC0u;
		per_kind_3C = OBJECT(object)->per_kind_3C;
		OBJECT(object)->per_kind_3C = per_kind_3C - 1u;
		if (per_kind_3C == 1u)
		{
			OBJECT(object)->x_speed = 0;
			OBJECT(object)->y_speed = 0;
			OBJECT(object)->timer = 0x80u;
			OBJECT(object)->state = 5u;
			return;
		}
		per_kind_3C_2 = OBJECT(object)->per_kind_3C;
		OBJECT(object)->z_speed = (OBJECT(object)->z_speed & 0xFFu) | (((uint32_t)per_kind_3C_2 << 1 & 0xFFu) << 8u);
	}
	per_kind = OBJECT(object)->per_kind_44;
	if (per_kind == 0u)
		return;
	vector_floor_ahead(object, &d, &negative);
	a = (uint8_t)(d >> 8);
	if ((int8_t)a < 0)
	{
		OBJECT(object)->x_speed = 0;
		OBJECT(object)->y_speed = 0;
		OBJECT(object)->per_kind_44 = 0u;
	}
}

/* (that set's food_jump_out_expire: when its time runs out it is no longer to be eaten, its look kept; the puff is
   the next step's, food_scatter_puff) */
static void food_scatter_expire(uint16_t object)
{
	const uint8_t timer = OBJECT(object)->timer;

	OBJECT(object)->timer = (uint8_t)(timer - 1u);
	if (timer == 1u)
	{
		OBJECT(object)->flags = 0x80u;
		OBJECT(object)->state++;
	}
}

/* (from the Japanese decompilation's objects/items.c) */
static void food_scatter_puff(uint16_t object)
{
	uint8_t state = 0;

	OBJECT(object)->kind = 4u;
	OBJECT(object)->animation = 0x80u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	food_jump_out_vanish(object);
}

/* (from the Japanese decompilation's objects/items.c) */
static uint16_t food_scatter_start(uint16_t object)
{
	uint8_t half_random = 0;
	uint16_t animation = 0, setup = 0;
	uint8_t parameter = 0, random = 0, attributes = 0, state = 0;
	uint16_t look_and_attack = 0, next_type_and_field = 0, record_x_speed = 0, record_z_speed = 0, x_speed = 0, random_y_speed = 0;

	setup = food_jump_out_setup_ADDRESS;
	vector_object_setup(object, setup);
	OBJECT(object)->flags = 0x80u;
	OBJECT(object)->per_kind_44 = 0x80u;
	parameter = OBJECT(object)->parameter;
	animation = (((uint32_t)FOOD_MOVE(food_moves_ADDRESS + (uint8_t)(((parameter & 1u) + 2u) << 1) - 0x8u)->animation << 8u) | FOOD_MOVE(food_moves_ADDRESS + (uint8_t)(((parameter & 1u) + 2u) << 1) - 0x8u)->hit_kind);
	look_and_attack = mem_read16(animation);
	OBJECT(object)->animation = (look_and_attack >> 8) | 0x80u;
	OBJECT(object)->attack = look_and_attack;
	next_type_and_field = io_read16(animation + 2u);
	OBJECT(object)->per_kind_3E = (uint8_t)(next_type_and_field >> 8u);
	OBJECT(object)->per_kind_3F = (uint8_t)next_type_and_field;
	record_x_speed = io_read16(animation + 4u);
	OBJECT(object)->x_speed = record_x_speed;
	random = random_number;
	half_random = random >> 1;
	if ((random & 1u) == 0u)
		OBJECT(object)->x_speed = (OBJECT(object)->x_speed & 0xFF00u) | (half_random & 0xFFu);
	record_z_speed = io_read16(animation + 6u);
	OBJECT(object)->z_speed = record_z_speed;
	OBJECT(object)->zoom_x = 0x40u;
	OBJECT(object)->zoom_y = 0x40u;
	attributes = OBJECT(object)->attributes;
	OBJECT(object)->attributes = (attributes & 0xCFu) | 0x10u;
	if ((random_number >> 1) & 1u)
	{
		x_speed = OBJECT(object)->x_speed;
		OBJECT(object)->x_speed = 0u - x_speed;
	}
	random_y_speed = japanese_word(0x02FA44u + 2u * (uint32_t)(random_number & 7u));
	OBJECT(object)->y_speed = random_y_speed;
	OBJECT(object)->per_kind_3C = 3u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	leftover_y = food_jump_out_start_table_ADDRESS;
	return animation;
}

/* (from the Japanese decompilation's objects/police_car.c) */
uint16_t bomb_update(uint16_t object, uint16_t list_1_handlers, uint32_t carry)
{
	uint8_t state = 0, state_2 = 0;

	state = OBJECT(object)->state;
	if ((int8_t)state < 0)
	{
		list_1_handlers = charging_scenery_charge_table_ADDRESS;
		state_2 = OBJECT(object)->state;
		switch ((int8_t)(uint8_t)((uint32_t)state_2 << 1))
		{
		case 0:
			list_1_handlers = bomb_start(object);
			break;
		case 2:
		case 4:
			bomb_lie();
			break;
		case 6:
			bomb_pick_up(object);
			break;
		case 8:
			bomb_throw(object);
			break;
		case 10:
			bomb_fly(object);
			break;
		case 12:
			list_1_handlers = bomb_toss(object);
			break;
		case -4:
		case -2:
			list_1_handlers = bomb_steps(object);
			break;
		}
		list_1_handlers = throwable_follow_floor(object, list_1_handlers);
		return list_1_handlers;
	}
	carry = remove_off_screen(object, carry);
	if (carry == 0u)
		return list_1_handlers;
	list_1_handlers = charging_scenery_charge_table_ADDRESS;
	state_2 = OBJECT(object)->state;
	switch ((int8_t)(uint8_t)((uint32_t)state_2 << 1))
	{
	case 0:
		list_1_handlers = bomb_start(object);
		break;
	case 2:
	case 4:
		bomb_lie();
		break;
	case 6:
		bomb_pick_up(object);
		break;
	case 8:
		bomb_throw(object);
		break;
	case 10:
		bomb_fly(object);
		break;
	case 12:
		list_1_handlers = bomb_toss(object);
		break;
	case -4:
	case -2:
		list_1_handlers = bomb_steps(object);
		break;
	}
	list_1_handlers = throwable_follow_floor(object, list_1_handlers);
	return list_1_handlers;
}

/* (from the Japanese decompilation's objects/posing_figure.c) */
uint16_t strongbox_update(uint16_t object, uint8_t state)
{
	uint32_t carry = 0;
	uint8_t b = 0;
	uint16_t u = 0;

	b = (uint8_t)state;
	u = woman_in_green_carrier_done_table_ADDRESS;
	switch ((int8_t)(uint8_t)((uint32_t)b << 1))
	{
	case 0:
		u = strongbox_start(object, u);
		break;
	case 2:
	case 20:
		strongbox_stand();
		break;
	case 4:
		u = strongbox_shake_steps(object);
		break;
	case 6:
		u = strongbox_hit(object, u);
		break;
	case 8:
		u = strongbox_burst(object);
		break;
	case 10:
		strongbox_fall(object);
		break;
	case 12:
		strongbox_end(object);
		break;
	case -4:
	case -2:
		strongbox_remove(object);
		break;
	}
	remove_off_screen(object, carry);
	return u;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static uint16_t strongbox_burst(uint16_t object)
{
	uint32_t carry = 0;
	uint16_t ignored16 = 0, ignored16_2 = 0, u = 0;
	uint8_t state = 0;

	OBJECT(object)->carried = 0u;
	OBJECT(object)->y_speed = -0x100;
	OBJECT(object)->z_speed = 0x600;
	OBJECT(object)->flags = 0x80u;
	leftover_y = strongbox_burst_table_ADDRESS;
	vector_set_hit_box(object);
	leftover_y = strongbox_burst_table_2_ADDRESS;
	vector_spawn_child(object, &ignored16, &u, &ignored16_2, &carry);
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	return u;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static void strongbox_end(uint16_t object)
{
	uint8_t animation_flags = 0;

	animation_flags = OBJECT(object)->animation_flags;
	if (animation_flags & 1u)
		OBJECT(object)->flags = 0u;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static void strongbox_fall(uint16_t object)
{
	uint32_t zero = 0, negative = 0, overflow = 0, landed = 0;
	uint16_t command = 0;
	uint8_t state = 0;

	{
		uint16_t gravity_d = 0;

		vector_apply_gravity(object, &gravity_d, &landed);
	}
	if (landed == 0u)
	{
		check_hits_with_enemies(object);
		return;
	}
	OBJECT(object)->y_speed = 0;
	command = 0x6C00u;
	vector_queue_sound(command);
	OBJECT(object)->animation = 0x80u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	check_hits_with_enemies(object);
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static uint16_t strongbox_hit(uint16_t object, uint16_t u)
{
	uint16_t u_2 = 0;
	uint8_t carried = 0, state = 0;

	carried = OBJECT(object)->carried;
	if (carried == 0u)
	{
		OBJECT(object)->animation = 0xB7u;
		OBJECT(object)->state = 5u;
		strongbox_fall(object);
		return u;
	}
	state = OBJECT(object)->state;
	OBJECT(object)->state = state - 1u;
	OBJECT(object)->action = 0u;
	OBJECT(object)->attack = 0u;
	u_2 = strongbox_restore_floor(object);
	return u_2;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static void strongbox_raise_floor(uint16_t object, uint16_t raise_steps, uint16_t *p_floor_place, uint32_t *p_left_caller)
{
	uint8_t column = 0, control = 0, old_cell = 0, per_kind = 0, raised_cell = 0;
	uint16_t floor_cell = 0, floor_place = 0;
	uint32_t left_caller = 0;
	uint8_t cell_or_column = 0, floor_row_high = 0;
	uint8_t per_kind_34 = 0, hit_from_behind = 0, cell_below = 0, hit_from_behind_2 = 0, columns_to_check = 0, hit_from_behind_3 = 0, raise_height = 0, columns_to_raise = 0, blocked = 0;
	uint16_t target = 0, target_2 = 0;

	io_write8(floor_raise_height, raise_steps >> 8);
	floor_cell_under(object, &floor_place, &floor_cell);
	old_cell = (uint8_t)(floor_cell >> 8);
	cell_or_column = old_cell;
	control = board_control | 2u;
	board_control = control;
	io_write8(board_control_register, control);
	OBJECT(object)->hit_from_behind = cell_or_column;
	floor_row_high = floor_place >> 8;
	cell_or_column = (uint8_t)floor_place;
	per_kind = cell_or_column;
	OBJECT(object)->per_kind_34 = per_kind;
	OBJECT(object)->target = ((uint32_t)floor_row_high << 8) | (per_kind & 0xC0u);
	unk_48F4 = 5u;
	per_kind_34 = OBJECT(object)->per_kind_34;
	column = per_kind_34 - 2u;
	unk_48F5 = column;
	for (;;)
	{
		target = OBJECT(object)->target;
		column &= 0x3Fu;
		floor_place = target + column;
		hit_from_behind = OBJECT(object)->hit_from_behind;
		if (mem_read8(floor_place) != hit_from_behind)
		{
			OBJECT(object)->state = 0xFEu;
			control = board_control & ~3u;
			board_control = control;
			io_write8(board_control_register, control);
			left_caller = 1u;
			break;
		}
		cell_below = mem_read8(floor_place + 0x40u);
		hit_from_behind_2 = OBJECT(object)->hit_from_behind;
		if (cell_below != hit_from_behind_2)
		{
			OBJECT(object)->state = 0xFEu;
			control = board_control & ~3u;
			board_control = control;
			io_write8(board_control_register, control);
			left_caller = 1u;
			break;
		}
		column++;
		columns_to_check = unk_48F4;
		unk_48F4 = columns_to_check - 1u;
		if (columns_to_check != 1u)
			continue;
		unk_48F4 = 5u;
		column = unk_48F5;
		hit_from_behind_3 = OBJECT(object)->hit_from_behind;
		raise_height = io_read8(floor_raise_height);
		raised_cell = (hit_from_behind_3 & 0xFu) + raise_height;
		if (raised_cell >= 0x10u)
		{
			OBJECT(object)->state = 0xFEu;
			control = board_control & ~3u;
			board_control = control;
			io_write8(board_control_register, control);
			left_caller = 1u;
			break;
		}
		do
		{
			target_2 = OBJECT(object)->target;
			column &= 0x3Fu;
			floor_place = target_2 + column;
			mem_write8(floor_place, raised_cell);
			column++;
			columns_to_raise = unk_48F4;
			unk_48F4 = columns_to_raise - 1u;
		} while (columns_to_raise != 1u);
		control = board_control & ~3u;
		board_control = control;
		io_write8(board_control_register, control);
		blocked = OBJECT(object)->blocked;
		OBJECT(object)->blocked = blocked + 1u;
		left_caller = 0u;
		break;
	}
	*p_floor_place = floor_place;
	*p_left_caller = left_caller;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static void strongbox_remove(uint16_t object)
{
	OBJECT(object)->flags = 0u;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static uint16_t strongbox_restore_floor(uint16_t object)
{
	uint8_t column = 0, control = 0, old_cell = 0;
	uint16_t floor_place = 0;
	uint8_t per_kind = 0, hit_from_behind = 0, columns_to_restore = 0;
	uint16_t target = 0;

	control = board_control | 2u;
	board_control = control;
	io_write8(board_control_register, control);
	per_kind = OBJECT(object)->per_kind_34;
	column = per_kind - 2u;
	unk_48F4 = 5u;
	hit_from_behind = OBJECT(object)->hit_from_behind;
	old_cell = hit_from_behind;
	do
	{
		target = OBJECT(object)->target;
		column &= 0x3Fu;
		floor_place = target + column;
		mem_write8(floor_place, old_cell);
		column++;
		columns_to_restore = unk_48F4;
		unk_48F4 = columns_to_restore - 1u;
	} while (columns_to_restore != 1u);
	OBJECT(object)->blocked = 0u;
	control = board_control & ~3u;
	board_control = control;
	io_write8(board_control_register, control);
	return floor_place;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static void strongbox_shake_back(uint16_t object)
{
	uint8_t action = 0;
	uint16_t floor_z = 0;

	floor_z = OBJECT(object)->floor_z;
	OBJECT(object)->z = floor_z;
	OBJECT(object)->animation_flags = 0x80u;
	action = OBJECT(object)->action;
	OBJECT(object)->action = action - 1u;
	strongbox_stand();
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static uint16_t strongbox_shake_steps(uint16_t object)
{
	uint16_t u = 0;
	uint8_t action = 0;

	u = strongbox_shake_steps_table_ADDRESS;
	action = OBJECT(object)->action;
	switch ((int8_t)(uint8_t)((uint32_t)action << 1))
	{
	case -18:
	case 0:
		strongbox_stand();
		return u;
	case 2:
		strongbox_shake_back(object);
		return u;
	case 4:
		strongbox_shake_up(object);
		return u;
	}
	unreachable();
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static void strongbox_shake_up(uint16_t object)
{
	uint8_t action = 0;
	uint16_t z = 0;

	z = OBJECT(object)->z;
	OBJECT(object)->z = 2u + z;
	OBJECT(object)->animation_flags = 0x80u;
	action = OBJECT(object)->action;
	OBJECT(object)->action = action - 1u;
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static void strongbox_stand(void)
{
}

/* (from the Japanese decompilation's objects/strongbox.c) */
static uint16_t strongbox_start(uint16_t object, uint16_t setup)
{
	uint8_t x_low = 0;
	uint16_t raise_steps = 0;
	uint32_t left_caller = 0;
	uint8_t action = 0, state = 0;
	uint16_t y_before = 0, lowered_y = 0, x_now = 0;

	action = OBJECT(object)->action;
	if (action == 0u)
	{
		setup = strongbox_start_table_ADDRESS;
		vector_object_setup(object, setup);
		OBJECT(object)->shadow_player = 0x40u;
		OBJECT(object)->action = 0x40u;
		OBJECT(object)->carried = 0x40u;
		y_before = OBJECT(object)->y;
		lowered_y = y_before - 2u;
		OBJECT(object)->y = lowered_y;
	}
	x_now = OBJECT(object)->x;
	x_low = (uint8_t)x_now;
	if ((uint16_t)(((uint32_t)(x_now >> 8) << 8) | (x_low & 0xFFu)) >= 0x160u)
		return setup;
	raise_steps = (x_low & 0xFFu) | 0x400u;
	strongbox_raise_floor(object, raise_steps, &setup, &left_caller);
	if (left_caller != 0u)
		return setup;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	return setup;
}

/* (from the Japanese decompilation's objects/unused_objects.c) */
static uint16_t food_thrower_start(uint16_t object)
{
	uint16_t u = 0;
	uint8_t state = 0;

	u = unused_obstacle_setup_ADDRESS;
	vector_object_setup(object, u);
	OBJECT(object)->flags = 0x80u;
	state = OBJECT(object)->state;
	OBJECT(object)->state = state + 1u;
	return u;
}

/* (from the Japanese decompilation's objects/unused_objects.c) */
static uint16_t food_thrower_throw(uint16_t object, uint16_t object_2)
{
	uint32_t zero = 0, negative = 0, overflow = 0, slot_found = 0;
	uint16_t command = 0, ignored16 = 0, ignored16_2 = 0;

	if ((frame_count & 0xFu) != 0u)
		return object_2;
	leftover_y = food_thrower_throw_table_ADDRESS;
	vector_spawn_child(object, &ignored16, &object_2, &ignored16_2, &slot_found);
	if (slot_found)
	{
		OBJECT(object_2)->parameter = random_number & 1u;
		command = 0x1C00u;
		vector_queue_sound(command);
	}
	return object_2;
}


/* A list-1 object of the Japanese types D5 to DC, a frame of it: in that set's bank for its type (its
   object_list_1_banks, 07F495), mirrored, as that program's run_list_1_objects runs it */
uint16_t japanese_items_update(uint16_t object, uint8_t object_type, uint8_t state, uint16_t list_1_handlers,
	uint32_t carry)
{
	window_bank = (uint8_t)(game_japanese_byte((uint32_t)(0x07F495 + (int8_t)object_type)) | 0x40u);
	set_lines(window_bank);
	switch (object_type)
	{
		case 0xD5:
			return item_stack_update(object, state);
		case 0xD6:
			return food_package_update(object, state);
		case 0xD7:
			return strongbox_update(object, state);
		case 0xD8:
			return dropped_pickup_update(object, state);
		case 0xD9:
			return item_box_update(object, state);
		case 0xDA:
			return bomb_update(object, list_1_handlers, carry);
		case 0xDB:
			return food_thrower_update(object, state);
		case 0xDC:
			return food_scatter_update(object, state);
		default:
			return list_1_handlers;
	}
}

/* ---- what World objects take from that set's program (JAPANESE OBSTACLES, ATOMIC BOMBS, SMITHERS' FRUIT) ---- */

/* A child put in from a record of that set's program, at its window address in its bank (that bank's mirror for the
   call, then this object's bank again) */
void japanese_spawn_child(uint16_t object, uint8_t bank, uint16_t record, uint16_t *p_child, uint32_t *p_found)
{
	const uint8_t own_bank = window_bank;
	uint16_t ignored16 = 0, ignored16_2 = 0, child = 0;
	uint32_t found = 0;

	window_bank = (uint8_t)(bank | 0x40u);
	set_lines(window_bank);
	leftover_y = record;
	vector_spawn_child(object, &ignored16, &child, &ignored16_2, &found);
	window_bank = own_bank;
	set_lines(window_bank);
	if (p_child)
		*p_child = child;
	if (p_found)
		*p_found = found;
}

/* The object's hit box from a record of that set's program, as japanese_spawn_child reads one */
void japanese_set_hit_box(uint16_t object, uint8_t bank, uint16_t record)
{
	const uint8_t own_bank = window_bank;

	window_bank = (uint8_t)(bank | 0x40u);
	set_lines(window_bank);
	leftover_y = record;
	vector_set_hit_box(object);
	window_bank = own_bank;
	set_lines(window_bank);
}

/* (from the Japanese decompilation's objects/obstacles.c: carried_obstacle_open) Broken open: stopped, its breaking
   animation, and the child of the table at 02DC9B put in (a food, type 27, its field 30 02) */
static uint16_t carried_obstacle_open(uint16_t object)
{
	uint16_t u = 0;
	uint8_t action = 0;

	OBJECT(object)->x_speed = 0;
	OBJECT(object)->z_speed = 0;
	OBJECT(object)->animation = 0x80u;
	japanese_spawn_child(object, 0x16u, 0x7C9Bu, &u, NULL);    /* (carried_obstacle_open_table, 02DC9B) */
	if (getenv("SIMPSONS_JAPANESE_LOG"))
		fprintf(stderr, "japanese: frame %llu, a dropped obstacle %04X opens, its food %04X\n",
			(unsigned long long)simpsons_board.frame, object, u);
	action = OBJECT(object)->action;
	OBJECT(object)->action = action + 1u;
	return u;
}

/* (from the Japanese decompilation's objects/obstacles.c: carried_obstacle_open_steps) The state FD of a tossed
   obstacle whose holder was knocked down, by field 28: it falls and breaks (sound 65), opens and leaves a food, and
   goes when its animation ends */
uint16_t japanese_carried_obstacle_open_steps(uint16_t object)
{
	switch (OBJECT(object)->action)
	{
		case 0:
			obstacle_fall_and_break(object);
			return 0x7C95u;
		case 1:
			return carried_obstacle_open(object);
		default:
			obstacle_break_end(object);
			return 0x7C95u;
	}
}

/* (JAPANESE ATOMIC BOMBS: obstacle_smash of that set) a smashed heavy thing, a thrown bomb of Smithers' that hits
   something: the atomic bomb's explosion (kind 9E, animation 87) with sound 6C, its blast later */
void japanese_obstacle_smash(uint16_t object)
{
	vector_queue_sound(0x6C00u);
	OBJECT(object)->flags = 0x80u;
	OBJECT(object)->x_speed = 0;
	OBJECT(object)->kind = 0x9Eu;
	OBJECT(object)->animation = 0x87u;
	OBJECT(object)->action++;
}

/* (obstacle_smash_blast of that set) at the animation's mark, its blast (that set's obstacle_smash_box, 02DAD0:
   strength 08 over 20 by 10 by 20; its hit of kind 15, the far knock this port has not, taken as 13) hurting the
   enemies it touches; it goes when the animation ends */
void japanese_obstacle_smash_blast(uint16_t object)
{
	if ((OBJECT(object)->animation_flags & 2u) != 0u)
	{
		japanese_set_hit_box(object, 0x16u, 0x7AD0u);
		if (OBJECT(object)->attack == 0x15u)
			OBJECT(object)->attack = 0x13u;
		OBJECT(object)->action++;
		check_hits_with_enemies(object);
	}
	obstacle_smash_end(object);
}

/* (JAPANESE SMITHERS' FRUIT: stage_8_boss_defeat_blast of that set) each frame of Smithers' defeat blast, a food
   scatter (type DC) thrown out, by chance of either kind (the tables at 03BAD4 and 03BADC, in bank 1D) */
void japanese_smithers_fruit(uint16_t boss)
{
	japanese_spawn_child(boss, 0x1Du, (int8_t)random_number < 0 ? 0x7ADCu : 0x7AD4u, NULL, NULL);
}

/* ---- their spawns: that set's list for the scene, its rows of these types alone ---- */

static uint32_t g_japanese_spawn;    /* (that set's place of its next row for the scene; 0: none) */

/* that set's place of a CPU address, bank 1B's window or the fixed program */
static uint32_t japanese_place(uint16_t address)
{
	return address >= 0x8000u ? 0x78000u + (address - 0x8000u) : 0x1Bu * 0x2000u + (address - 0x6000u);
}

/* whether a row of that type is wanted: the switch it belongs to */
static int japanese_spawn_wanted(uint8_t type)
{
	switch (type)
	{
		case 0xD5:    /* (stacks) */
		case 0xD9:    /* (item boxes) */
			return JAPANESE(ITEM_BOXES);
		case 0xD7:
			return JAPANESE(STRONGBOX);
		case 0xDA:
		case 0xE1:    /* (Smithers' bombs, lying until thrown: their field 30 A6) */
			return JAPANESE(ATOMIC_BOMBS);
		default:
			return 0;
	}
}

/* (start_stage_objects: the scene's list, as that set's spawn_list_places (07EF78) gives it) */
void japanese_spawns_start(void)
{
	g_japanese_spawn = 0u;
	if (!(japanese_features & (JAPANESE_ITEM_BOXES | JAPANESE_STRONGBOX | JAPANESE_ATOMIC_BOMBS)))
		return;
	g_japanese_spawn = japanese_place(japanese_word(japanese_place(japanese_word(0x07EF78u + 2u * (uint32_t)scene))));
	if (getenv("SIMPSONS_JAPANESE_LOG"))
		fprintf(stderr, "japanese: scene %u's spawns at %06X, its first %04X type %02X\n", (unsigned)scene,
			(unsigned)g_japanese_spawn, japanese_word(g_japanese_spawn), game_japanese_byte(g_japanese_spawn + 7u));
}

/* (spawn_stage_objects, after the World list's: that set's rows the camera has reached, each of a wanted type put
   in as the World program puts in a row of its own) */
void japanese_spawns_due(void)
{
	while (g_japanese_spawn)
	{
		const uint32_t row = g_japanese_spawn;
		const uint16_t x = japanese_word(row);
		const uint8_t type = game_japanese_byte(row + 7u), level = game_japanese_byte(row + 6u);
		const uint8_t parameter = game_japanese_byte(row + 5u), flags = game_japanese_byte(row + 4u);
		const uint8_t depth = game_japanese_byte(row + 3u);
		const int8_t height = (int8_t)game_japanese_byte(row + 2u);
		uint16_t spawned = 0;
		uint32_t found = 0;

		if ((x >> 8) == 0xFFu)
		{
			g_japanese_spawn = 0u;    /* (its end) */
			return;
		}
		if (in_cemetery == 0u ? (uint16_t)(camera_x + 0x150u) < x : cemetery_scroll < x)
			return;
		g_japanese_spawn += 8u;
		if (!japanese_spawn_wanted(type) || difficulty < level)
			continue;
		take_free_object_for_spawn(flags, &spawned, &found);
		if (getenv("SIMPSONS_JAPANESE_LOG"))
			fprintf(stderr, "japanese: frame %llu, a spawn of type %02X at %04X %s %04X\n",
				(unsigned long long)simpsons_board.frame, type, x, found ? "into" : "NO ROOM", spawned);
		if (!found)
			continue;
		OBJECT(spawned)->type = type;
		AT16(OBJECT(spawned)->state, -1) = 0u;
		OBJECT(spawned)->parameter = parameter;
		OBJECT(spawned)->x = (uint16_t)(x - camera_x + 0x40u);
		if ((int8_t)flags < 0)
			OBJECT(spawned)->x -= 0x160u;
		OBJECT(spawned)->x_fraction = 0u;
		OBJECT(spawned)->y = (uint16_t)(0u - ((uint32_t)(int16_t)height << 3) + camera_y + 0x190u);
		OBJECT(spawned)->y_fraction = 0u;
		OBJECT(spawned)->z = depth;
		OBJECT(spawned)->z_fraction = 0u;
		OBJECT(spawned)->floor_z = depth;
		OBJECT(spawned)->carried = 0u;
		OBJECT(spawned)->blocked = 0u;
	}
}
