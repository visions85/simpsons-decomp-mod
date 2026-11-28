/**
 *    Name:        scenes/japanese_vital_bonus.c
 *    Description: MOD (visions85's branch mod): the Japanese set's VITAL BONUS at a stage's end (JAPANESE LIFE BONUS)
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 *
 *    In six places of the stages' closing scripts the Japanese program has an operation more than the World one,
 *    26 (story_actor_mark: its actor's field 2C at 1), before the same next operation. For the actor of object 32,
 *    its story_actor_run then counts the life left: a VITAL BONUS panel of 7 by 5 tiles (the table at 03F000 of that
 *    set: its letters are in both sets' tiles) for each character there, then every fourth frame each one with life
 *    left loses two of it (its object's and its record's), its panel's count goes up by one (story_print_count, two
 *    digits before the panel's two zeros) and its score by a point (story_add_points), with sound 3B every eighth
 *    frame, until the four have none or are not there; a while after, the panels are cleared. The Japanese program
 *    lays four panels out 9 columns apart from 21CF where its 483C is set, two of its seats 23 apart where not: this
 *    program's four characters take the four.
 */
#include "game.h"
#include "game/assets.h"
#include "game/japanese.h"
#include "simpsons/machine.h"

#include <stdio.h>
#include <stdlib.h>

/* the World program's places where the Japanese one has its operation 26 more, before the same operation */
static const uint32_t k_mark_places[] = { 0x03E8E5u, 0x03F23Du, 0x03F396u, 0x03F80Du, 0x03F9EEu, 0x03FBDBu };

void japanese_story_mark(uint16_t object, uint16_t operation_at)
{
	const int32_t place = simpsons_program_offset(operation_at);

	for (size_t index = 0; index < sizeof(k_mark_places) / sizeof(k_mark_places[0]); index++)
		if (place == (int32_t)k_mark_places[index])
			OBJECT(object)->target_dx = (OBJECT(object)->target_dx & 0xFFu) | 0x100u;
}

/* the BCD count in A's place, two digits ending at the tile RAM's 'tiles' in colour B (no digit for a leading 0) */
static void story_print_count(uint16_t tiles, uint16_t count_and_colour)
{
	const uint8_t count = (uint8_t)(count_and_colour >> 8), tens = count >> 4;

	if (tens != 0u)
	{
		mem_write8(tiles - 1u, tens);
		mem_write8(tiles - 0x2001u, (uint8_t)count_and_colour);
	}
	mem_write8(tiles, count & 0xFu);
	mem_write8(tiles - 0x2000u, (uint8_t)count_and_colour);
}

/* BCD points added to the score of the record at 'record' (its field 04) */
static void story_add_points(uint16_t record, uint16_t points)
{
	uint32_t carry = 0, half_carry = 0;
	uint8_t a = 0, score_high = 0;
	const uint8_t points_low = (uint8_t)points, points_high = (uint8_t)(points >> 8);
	uint8_t low_sum = 0, low_digits = 0, high_sum = 0;
	uint16_t score_before = 0;

	score_before = mem_read16(record + 4u);
	score_high = (uint8_t)(score_before >> 8);
	a = (uint8_t)score_before;
	low_sum = a + points_low;
	half_carry = ((a ^ points_low ^ low_sum) >> 4) & 1u;
	carry = (uint8_t)(a + points_low) < a;
	low_digits = konami_daa(low_sum, half_carry, carry);
	carry = konami_daa_carry(low_sum, half_carry, carry);
	high_sum = score_high + points_high + carry;
	half_carry = ((score_high ^ points_high ^ high_sum) >> 4) & 1u;
	carry = konami_carry_add8(score_high, points_high, carry);
	mem_write16(record + 4u, (uint16_t)((konami_daa(high_sum, half_carry, carry) << 8) | low_digits));
}

void japanese_vital_bonus(uint16_t actor)
{
	const uint8_t stage = (uint8_t)(OBJECT(actor)->target_dx >> 8u);
	uint32_t table = 0, none_left = 0;
	uint16_t player = 0;

	if (stage == 0u)
		return;
	if (stage == 1u)
	{
		/* (each character there: its panel; its count, the player's field 2C, from 0) */
		if (!game_assets_japanese_place("story_actor_run_table", &table, NULL))
			table = 0x03F000u;
		player = story_first_player();
		for (unsigned character = 0; character < 4u; character++)
		{
			if (players_present & (1u << character))
			{
				uint16_t x = (uint16_t)(0x21CFu + 9u * character);
				uint32_t source = table;

				for (unsigned row = 0; row < 5u; row++)
				{
					for (unsigned column = 0; column < 7u; column++)
					{
						mem_write8(x + column, game_japanese_byte(source++));
						mem_write8(x + column - 0x2000u, 0xF2u);
					}
					x += 0x40u;
				}
			}
			mem_write8(player + 0x2Cu, 0u);
			story_next_player(&player, &none_left);
		}
		OBJECT(actor)->target_dx += 0x100u;
		return;
	}
	if (stage < 0x20u)
	{
		OBJECT(actor)->target_dx += 0x100u;    /* (a while before the count) */
		return;
	}
	if (stage == 0x20u)
	{
		uint8_t done = 0u;

		if ((frame_count & 3u) != 0u)
			return;
		player = story_first_player();
		for (unsigned character = 0; character < 4u; character++)
		{
			const bool present = (players_present & (1u << character)) != 0u;

			if (!present || OBJECT(player)->vitality == 0u)
				done++;
			if (present && OBJECT(player)->vitality != 0u)
			{
				const uint16_t record = (uint16_t)(player_variables_ADDRESS + 8u * character);
				uint8_t count = (uint8_t)(OBJECT(player)->target_dx >> 8u);
				uint32_t half_carry = 0, carry = 0;
				uint8_t life = OBJECT(player)->vitality;

				OBJECT(player)->vitality = life - 1u;
				if (life != 1u)
					OBJECT(player)->vitality = life - 2u;
				half_carry = ((uint8_t)(count ^ 1u ^ (count + 1u)) >> 4) & 1u;
				carry = (uint8_t)(count + 1u) < count;
				count = konami_daa((uint8_t)(count + 1u), half_carry, carry);
				OBJECT(player)->target_dx = (OBJECT(player)->target_dx & 0xFFu) | ((uint16_t)count << 8u);
				mem_write8((uint16_t)(0x2292u + 9u * character + 1u), 0u);    /* (its first zero: the high byte of 9 times
				                                                                   the seat, as the Japanese program writes it) */
				story_print_count((uint16_t)(0x2292u + 9u * character), (uint16_t)(((uint16_t)count << 8) | 0xF2u));
				life = io_read8(record + 2u);
				io_write8(record + 2u, life - 1u);
				if (life != 1u)
				{
					io_write8(record + 2u, life - 2u);
					story_add_points(record, 1u);
				}
			}
			story_next_player(&player, &none_left);
		}
		if ((frame_count & 7u) == 0u)
			vector_queue_sound(0x3B01u);
		if (done == 4u)
			OBJECT(actor)->target_dx += 0x100u;
		return;
	}
	if (stage != 0x80u)
	{
		OBJECT(actor)->target_dx += 0x100u;    /* (a while with the counts shown) */
		return;
	}
	OBJECT(actor)->target_dx &= 0xFFu;    /* (over: the panels cleared, 34 columns of their 5 rows) */
	for (unsigned row = 0; row < 5u; row++)
		for (unsigned column = 0; column < 0x22u; column++)
			mem_write8((uint16_t)(0x21CFu + row * 0x40u + column), 0x10u);
}

/* ---- Dreamland's count (stage 6): a step more before its closing scene, as the Japanese set has it ---- */

static bool g_stage_6_counted;    /* (its count over: the World program's closing scene from then on) */

void japanese_stage_6_count_reset(void)
{
	g_stage_6_counted = false;
}

bool japanese_stage_6_counted(void)
{
	return g_stage_6_counted;
}

/* (that set's stage_6_before_closing_scene) the events' actor (object 32) on that set's script 50, which marks the
   count (its operation 26) and waits it out, read through the mirror of its bank 1F; the next step once the script
   has cleared scene_running */
void japanese_stage_6_count(void)
{
	uint16_t actor = OBJECT_ADDRESS(32), ignored16 = 0, ignored16_2 = 0, u = 0;
	uint32_t carry = 0, scripts = 0;

	scene_running = 1u;
	window_bank = 0x1Fu | 0x40u;
	set_lines(window_bank);
	OBJECT(actor)->story_actor.script_number = 0x50u;
	if (OBJECT(actor)->flags == 0u || OBJECT(actor)->flags == 4u)
	{
		/* (story_actor_run's start of a script, the script that set's: its table's entry 50) */
		const uint16_t parent = OBJECT(actor)->parent;

		if (!game_assets_japanese_place("story_scripts", &scripts, NULL))
			scripts = 0x03F09Du;
		OBJECT(actor)->flags = 0x80u;
		OBJECT(actor)->zoom_x = 0u;
		OBJECT(actor)->zoom_y = 0u;
		OBJECT(actor)->x_speed = 0;
		OBJECT(actor)->y_speed = 0;
		OBJECT(actor)->z_speed = 0;
		for (uint16_t field = 0x28u; field < 0x58u; field++)
			mem_write8((uint16_t)(actor + field), 0u);
		OBJECT(actor)->story_actor.script_number = 0x50u;
		OBJECT(actor)->parent = parent;
		OBJECT(actor)->story_actor.child_actor_11 &= 0xFF00u;
		OBJECT(actor)->story_actor.wait = 1u;
		OBJECT(actor)->story_actor.script = (uint16_t)((game_japanese_byte(scripts + 0xA0u) << 8)
			| game_japanese_byte(scripts + 0xA1u));
		if (getenv("SIMPSONS_JAPANESE_LOG"))
			fprintf(stderr, "japanese: frame %llu, stage 6's count on that set's script 50 (%04X)\n",
				(unsigned long long)simpsons_board.frame, OBJECT(actor)->story_actor.script);
	}
	story_actor_run(&actor, &ignored16);
	update_players(&ignored16, &u, &ignored16_2, &carry);
	if (scene_running != 0u)
	{
		window_bank = 0x13u;
		set_lines(window_bank);
		stage_scroll(u);
		return;
	}
	g_stage_6_counted = true;
}
