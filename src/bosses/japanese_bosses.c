/**
 *    Name:        bosses/japanese_bosses.c
 *    Description: MOD (visions85's branch mod): the bosses' routines as the Japanese set has them (JAPANESE BOSSES)
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 *
 *    Where the Japanese program's boss routine is not the World one's but for a few lines, the routines that call
 *    them choose (game/japanese.h's JAPANESE(BOSSES)); where it differs more, its routine is here, from that set's
 *    decompilation's C (simpsonsj-decomp, its 7e6e905), as the World program's names have it. The data it reads
 *    beyond the World program's (stage 7's boss's chances after its hit boxes, where the World set has filler) is that
 *    set's own, read through game_assets_japanese_override's pieces (game/japanese_features.c).
 */
#include "game.h"
#include "game/japanese.h"
#include "simpsons/machine.h"
#include <stdlib.h>
#include <stdio.h>

/* Stage 7's boss, approaching its target: its walk counted every frame; far off, after the charge's wait, the
   charge's wind-up first (action step 40, stage_7_boss_charge's first step), its speed set as it charges; close, an
   attack at once by the chances by the players' number at its hit boxes' 20 (80 90 A0 A0), with by chance at 24 its
   guard up (bit 2 of its flags: 3 and 4 players), else it backs off (action step 20) */
void japanese_stage_7_boss_approach(uint16_t object, uint16_t *p_object_2, uint32_t *p_action_started)
{
	uint32_t action_started = *p_action_started;
	uint8_t charge_direction = 0, height_dx = 0;
	uint16_t animation_number = 0, direction = 0, target = 0, wait = 0;
	uint8_t attributes = 0, attributes_2 = 0, state = 0;
	uint16_t walk_target = 0, target_2 = 0, own_x = 0, target_x = 0, boss_x = 0, target_place_x = 0, x_difference = 0, signed_x_difference = 0, x_distance = 0, walk_time = 0, boss_y = 0, target_y = 0, y_difference = 0, signed_y_difference = 0, y_distance = 0, attack_target = 0;

	walk_target = OBJECT(object)->stage_7_boss.walk_time;
	OBJECT(object)->stage_7_boss.walk_time = walk_target + 1u;
	target_2 = OBJECT(object)->stage_7_boss.target;
	wait = target_2;
	own_x = OBJECT(object)->x;
	target_x = mem_read16(wait + 0xCu);
	if ((int16_t)own_x < (int16_t)target_x)
	{
		attributes = OBJECT(object)->attributes;
		if ((attributes & 0x40u) != 0u)
		{
			action_started = 0u;
			*p_object_2 = wait;
			*p_action_started = action_started;
			return;
		}
	}
	else
	{
		attributes_2 = OBJECT(object)->attributes;
		if ((attributes_2 & 0x40u) == 0u)
		{
			action_started = 0u;
			*p_object_2 = wait;
			*p_action_started = action_started;
			return;
		}
	}
	boss_x = OBJECT(object)->x;
	target_place_x = mem_read16(wait + 0xCu);
	x_difference = boss_x - target_place_x;
	signed_x_difference = x_difference;
	x_distance = signed_x_difference >> 15 ? 0u - signed_x_difference : signed_x_difference;
	if ((int16_t)x_distance > 0x40)
	{
		wait = stage_7_boss_charge_waits_by_players_ADDRESS + (int8_t)((player_count - 1u) << 1);
		walk_time = OBJECT(object)->stage_7_boss.walk_time;
		if ((int16_t)walk_time < (int16_t)CHARGE_WAIT(wait))
		{
			action_started = 0u;
			*p_object_2 = wait;
			*p_action_started = action_started;
			return;
		}
		OBJECT(object)->action_step = 0x40u;
		OBJECT(object)->x_speed = 0;
		OBJECT(object)->y_speed = 0;
		OBJECT(object)->stage_7_boss.walk_time = 0u;
		OBJECT(object)->state = 3u;
		OBJECT(object)->action = 0u;
		animation_number = 0x300u;
		stage_7_boss_set_animation(object, animation_number);
		direction = 0x200u;
		stage_7_boss_set_hit_box(object, &wait, &direction);
		find_nearest_player(object, &wait, &direction, &action_started);
		direction = vector_direction_to_offset(object, wait, direction);
		charge_direction = (uint8_t)(direction >> 8);
		OBJECT(object)->stage_7_boss.charge_direction = charge_direction;
		OBJECT(object)->stage_7_boss.charge_time = 0xA0u;
		action_started = 1u;
		*p_object_2 = wait;
		*p_action_started = action_started;
		return;
	}
	boss_y = OBJECT(object)->y;
	target_y = mem_read16(wait + 0x11u);
	y_difference = boss_y - target_y;
	signed_y_difference = y_difference;
	y_distance = signed_y_difference >> 15 ? 0u - signed_y_difference : signed_y_difference;
	if ((int16_t)y_distance > 8)
	{
		action_started = 0u;
		*p_object_2 = wait;
		*p_action_started = action_started;
		return;
	}
	attack_target = OBJECT(object)->stage_7_boss.target;
	target = attack_target;
	state = OBJECT(target)->state;
	if ((int8_t)state < 0)
	{
		action_started = stage_7_boss_go_idle(object);
		*p_object_2 = target;
		*p_action_started = action_started;
		return;
	}
	OBJECT(object)->action_step = 0u;
	OBJECT(object)->x_speed = 0;
	OBJECT(object)->y_speed = 0;
	OBJECT(object)->state = 2u;
	OBJECT(object)->action = 0u;
	animation_number = 0x100u;
	stage_7_boss_set_animation(object, animation_number);
	stage_7_boss_face_target(object);
	wait = stage_7_boss_quick_attack_chances_by_players_ADDRESS;
	if (random_number < (uint8_t)(HIT_BOX(stage_7_boss_hit_boxes_ADDRESS + (int8_t)(player_count - 1u) + 0x20u)->damage_attack >> 8u))
	{
		wait = stage_7_boss_hit_boxes_ADDRESS + 0x24u;
		height_dx = (uint8_t)(HIT_BOX(stage_7_boss_hit_boxes_ADDRESS + (int8_t)(player_count - 1u) + 0x20u)->height_dx >> 8u);
		RAM8(0x48F0u) = random_number + (uint8_t)frame_count;    /* (its scratch byte, direct page F0) */
		if (RAM8(0x48F0u) < height_dx)
			OBJECT(object)->flags |= 4u;
		action_started = 1u;
		*p_object_2 = wait;
		*p_action_started = action_started;
		return;
	}
	OBJECT(object)->action_step = 0x20u;
	action_started = 1u;
	*p_object_2 = wait;
	*p_action_started = action_started;
}


/* Stage 7's boss, its charge's first step here (stage_7_boss_charge_actions has three there): sound 76 every 64
   frames and its look for the frames in its action step, before it charges */
void japanese_stage_7_boss_charge_wind_up(uint16_t object)
{
	uint16_t box_number = 0, command = 0, ignored16 = 0, target_or_box_end = 0;
	uint8_t animation_flags = 0, action_step = 0, action = 0;

	box_number = 0u;
	stage_7_boss_set_hit_box(object, &target_or_box_end, &box_number);
	if ((frame_count & 0x3Fu) == 0u)
	{
		command = 0x7600u;
		vector_queue_sound(command);
	}
	animation_flags = OBJECT(object)->animation_flags;
	if ((animation_flags & 2u) != 0u)
	{
		box_number = 0x200u;
		stage_7_boss_set_hit_box(object, &ignored16, &box_number);
	}
	action_step = OBJECT(object)->action_step;
	OBJECT(object)->action_step = action_step - 1u;
	if (action_step == 1u)
	{
		action = OBJECT(object)->action;
		OBJECT(object)->action = action + 1u;
	}
}

/* (JAPANESE BOSSES: that set's burns_robot_slow_down) a speed shifted right, its sign kept, by the low four bits of a
   count, as its ASRWA does it (opcode BD) */
static uint16_t shifted_right(uint16_t speed, uint8_t count)
{
	for (unsigned left = count & 0x0Fu; left != 0u; left--)
		speed = (uint16_t)((speed >> 1) | (speed & 0x8000u));
	return speed;
}

/* Each of the Burns robot's speeds shifted right twice by the count its caller leaves in A, where the World program
   quarters them: twice its step at the step 0 of its lunge, of its held part's attack and of its bombs (so it keeps
   its speed), 2 as it aims a lob (a 16th), its sound's 6E as it starts breaking (14: 0, or -1 for a speed below 0) */
void japanese_burns_robot_slow_down(uint16_t robot, uint8_t a)
{
	const uint16_t x_speed = (uint16_t)OBJECT(robot)->x_speed, y_speed = (uint16_t)OBJECT(robot)->y_speed;

	OBJECT(robot)->x_speed = (int16_t)shifted_right(shifted_right(x_speed, a), a);
	OBJECT(robot)->y_speed = (int16_t)shifted_right(shifted_right(y_speed, a), a);
	if (getenv("SIMPSONS_JAPANESE_LOG"))
		fprintf(stderr, "japanese: frame %llu, the Burns robot slowed by %X: speeds %04X %04X to %04X %04X\n",
			(unsigned long long)simpsons_board.frame, a & 0x0Fu, x_speed, y_speed, (uint16_t)OBJECT(robot)->x_speed,
			(uint16_t)OBJECT(robot)->y_speed);
}
