/**
 *    Name:        scenes/japanese_ending.c
 *    Description: MOD (visions85's branch mod): the Japanese set's ending cast at the family's reunion (JAPANESE ENDING
 *                 CAST)
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 *
 *    At the end of its stage_8_end_reunion the Japanese program sets up seven objects more, from object 8 (4D40), each
 *    from a record of 9 bytes of its table at 025790 (read here from that set's assets): its kind and animation, the
 *    animation it stops on, its place from the reunion's spot (x, y), a wait and a run (fields 2A and 2B), and its
 *    state 5. Its stage_8_end_run_family runs every object shown from object 8 on (24 of them), where the World one
 *    runs the 7 of the family from object 22; its state 5 is the late run (stage_8_end_late_run_steps): each of the
 *    seven waits, runs in at 0140 a while and stops on its animation.
 */
#include "game.h"
#include "game/assets.h"
#include "game/japanese.h"
#include "simpsons/machine.h"

#include <stdio.h>
#include <stdlib.h>

#define CAST_COUNT  7u
#define CAST_RECORD 9u

/* that set's place of its table (025790) */
static uint32_t cast_table(void)
{
	uint32_t place = 0;

	if (!game_assets_japanese_place("stage_8_end_reunion_table", &place, NULL))
		place = 0x025790u;
	return place;
}

void japanese_ending_cast(void)
{
	const uint32_t table = cast_table();
	uint16_t object = OBJECT_ADDRESS(8);

	for (uint32_t index = 0; index < CAST_COUNT; index++, object += 0x60u)
	{
		const uint32_t record = table + CAST_RECORD * index;
		const uint16_t dx = (uint16_t)((game_japanese_byte(record + 3u) << 8) | game_japanese_byte(record + 4u));
		const uint16_t dy = (uint16_t)((game_japanese_byte(record + 5u) << 8) | game_japanese_byte(record + 6u));

		OBJECT(object)->flags = 0x80u;
		OBJECT(object)->kind = game_japanese_byte(record);
		OBJECT(object)->animation = (uint8_t)(game_japanese_byte(record + 1u) | 0x80u);
		OBJECT(object)->target_dx = (uint16_t)((OBJECT(object)->target_dx & 0xFFu) | (game_japanese_byte(record + 2u) << 8));
		OBJECT(object)->x = (uint16_t)(io_read16(reunion_spot_x) + dx);
		OBJECT(object)->y = (uint16_t)(io_read16(reunion_spot_y) + dy);
		OBJECT(object)->behaviour = (uint16_t)((game_japanese_byte(record + 7u) << 8) | game_japanese_byte(record + 8u));
		OBJECT(object)->state = 5u;
	}
	reunion_player = 0u;    /* (its count, as that program leaves it) */
	if (getenv("SIMPSONS_JAPANESE_LOG"))
		fprintf(stderr, "japanese: frame %llu, the ending's cast from object 8 (its table at %06X)\n",
			(unsigned long long)simpsons_board.frame, (unsigned)table);
}

/* (from the Japanese decompilation's scenes/stage_8_scenes.c: stage_8_end_late_run_wait) its wait out: off at 0140 */
static void late_run_wait(uint16_t object)
{
	const uint8_t actor_wait = OBJECT(object)->stage_8_end.actor_wait;

	OBJECT(object)->stage_8_end.actor_wait = (uint8_t)(actor_wait - 1u);
	if (actor_wait == 1u)
	{
		OBJECT(object)->x_speed = 0x140;
		OBJECT(object)->action++;
	}
}

/* (stage_8_end_late_run_stop) its run out: stopped, on its animation */
static void late_run_stop(uint16_t object)
{
	const uint8_t run = (uint8_t)(OBJECT(object)->stage_8_end.stop_offset >> 8u);

	OBJECT(object)->stage_8_end.stop_offset = (uint16_t)((OBJECT(object)->stage_8_end.stop_offset & 0xFFu)
		| ((uint16_t)(uint8_t)(run - 1u) << 8u));
	if (run == 1u)
	{
		OBJECT(object)->animation = (uint8_t)((uint8_t)OBJECT(object)->stage_8_end.stop_offset | 0x80u);
		OBJECT(object)->x_speed = 0;
		OBJECT(object)->action++;
	}
}

/* (stage_8_end_late_run_steps) the late run by field 28: wait, run, stop (then nothing) */
static void late_run_steps(uint16_t object)
{
	switch (OBJECT(object)->action)
	{
		case 0:
			late_run_wait(object);
			break;
		case 1:
			late_run_stop(object);
			break;
		default:
			break;
	}
}

/* (that program's stage_8_end_run_family, its actors' part) every object shown from object 8, 24 of them, by its state:
   the World program's actors, the late run, and what that set's table of states has after them */
void japanese_ending_run_family(uint16_t *p_object, uint16_t *p_steps)
{
	uint16_t object = OBJECT_ADDRESS(8), steps = *p_steps;

	for (unsigned left = 0x18u; left != 0u; left--, object += 0x60u)
	{
		if ((int8_t)OBJECT(object)->flags >= 0)
			continue;
		steps = stage_8_end_run_family_states_ADDRESS;
		switch (OBJECT(object)->state)
		{
			case 0:
				stage_8_end_actor_rest();
				break;
			case 1:
				stage_8_end_walker(&object, &steps);
				break;
			case 2:
				stage_8_end_maggie_taker(&object, &steps);
				break;
			case 3:
				stage_8_end_extra(&object, &steps);
				break;
			case 4:
				stage_8_end_slow_extra(&object, &steps);
				break;
			case 5:
				late_run_steps(object);
				break;
			case 6:
			case 10:
			case 14:
				stage_8_end_actor_start(object);
				break;
			case 7:
				stage_8_end_walker_go(object);
				break;
			case 8:
				stage_8_end_walker_arrive(object);
				break;
			case 9:
			case 13:
			case 17:
				stage_8_end_actor_done();
				break;
			case 11:
				stage_8_end_extra_go(object);
				break;
			case 12:
			case 16:
				stage_8_end_extra_arrive(object);
				break;
			case 15:
				stage_8_end_slow_extra_go(object);
				break;
			case 18:
				stage_8_end_taker_wait(object);
				break;
			case 19:
				stage_8_end_take_maggie(object);
				break;
			case 20:
				stage_8_end_holding_maggie(object);
				break;
			case 21:
				stage_8_end_taker_done();
				break;
			case 22:
				late_run_wait(object);
				break;
			case 23:
				late_run_stop(object);
				break;
			default:
				break;
		}
	}
	*p_object = object;
	*p_steps = steps;
}
