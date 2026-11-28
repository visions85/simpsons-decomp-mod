/**
 *    Name:        bonus/japanese_bonus.c
 *    Description: MOD (visions85's branch mod): the bonus games as the Japanese set has them (JAPANESE BONUS GAMES)
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 *
 *    The Japanese program shows the bonus games' timer (bonus_draw_timer: four big digits) under the sign TIME
 *    (bonus_draw_sign: big text of its bank 10, 021D6D), where the World one's routines for them do nothing; it adds
 *    each point a results box counts to its player's score, and to the winner's the time left (in BCD: seconds and
 *    the frames' first digit); and it gives no life to the winners (its bonus_reward_winners' call reaches an RTS).
 *    The sign's letters are that set's own data, read from its assets (game_japanese_byte); the rest is its code's.
 *    The time bonus's box, which the Japanese program puts by its two seats' places, is not drawn.
 */
#include "game.h"
#include "game/assets.h"
#include "game/japanese.h"

/* A big digit (its four tiles: the character's code less '0', times four), in the attribute in D's high byte: the
   Japanese program's print_big_digit, whose lines the World one has only inside erase_text */
static void print_big_digit(uint16_t x, uint16_t d)
{
	uint8_t tile = 0;

	tile = ((d - 0x30u) << 1) << 1;
	io_write8(x - 0x2000u, ((d & ~0xFFu) | tile) >> 8);
	io_write8(x, tile);
	tile++;
	io_write8(x - 0x1FFFu, ((d & ~0xFFu) | tile) >> 8);
	mem_write8(x + 1u, tile);
	tile++;
	io_write8(x - 0x1FC0u, ((d & ~0xFFu) | tile) >> 8);
	mem_write8(x + 0x40u, tile);
	tile++;
	io_write8(x - 0x1FBFu, ((d & ~0xFFu) | tile) >> 8);
	mem_write8(x + 0x41u, tile);
}

/* The bonus games' sign, TIME, as print_big_text prints a text: its place, then its characters to '#' ('/' a new
   place), from the Japanese set's data */
void japanese_bonus_draw_sign(void)
{
	uint32_t at = 0, length = 0;
	uint16_t place = 0;
	uint8_t character = 0;
	const uint8_t attribute = 2u;    /* (colour 0, its attribute 2: print_big_text's) */

	if (!game_assets_japanese_place("bonus_draw_sign_table", &at, &length))
		return;
	for (;;)
	{
		place = (uint16_t)(((uint32_t)game_japanese_byte(at) << 8) | game_japanese_byte(at + 1u));
		at += 2u;
		for (;;)
		{
			character = game_japanese_byte(at++);
			if (character == 0x23u)
				return;
			if (character == 0x2Fu)
				break;
			character = ((character - 0x30u) << 1) << 1;
			mem_write8(place - 0x2000u, attribute);
			mem_write8(place, character);
			character++;
			mem_write8(place - 0x1FFFu, attribute);
			mem_write8(place + 1u, character);
			character++;
			mem_write8(place - 0x1FC0u, attribute);
			mem_write8(place + 0x40u, character);
			mem_write8(place - 0x1FBFu, attribute);
			mem_write8(place + 0x41u, character + 1u);
			place += 2u;
		}
	}
}

/* The timer: the seconds' two digits (no tens for 0), then the frames' (bonus_seconds, bonus_frames), in colour 2 */
void japanese_bonus_draw_timer(void)
{
	uint8_t b = 0, colour = 0, seconds = 0;
	uint16_t digit_and_colour = 0, x = 0;
	uint8_t value_kept = 0;
	uint8_t tens = 0;

	seconds = bonus_seconds;
	colour = 2u;
	x = 0x2161u;
	value_kept = seconds;
	tens = (((seconds >> 1) >> 1) >> 1) >> 1;
	b = tens;
	if (tens == 0u)
		b = 0u;
	else
		b += 0x30u;
	digit_and_colour = ((uint32_t)colour << 8) | b;
	print_big_digit(x, digit_and_colour);
	x += 2u;
	digit_and_colour = ((uint32_t)colour << 8) | (uint8_t)((value_kept & 0xFu) + 0x30u);
	print_big_digit(x, digit_and_colour);
	b = bonus_frames;
	value_kept = b;
	x += 3u;
	digit_and_colour = ((uint32_t)colour << 8) | (uint8_t)(((((b >> 1) >> 1) >> 1) >> 1) + 0x30u);
	print_big_digit(x, digit_and_colour);
	x += 2u;
	digit_and_colour = ((uint32_t)colour << 8) | (uint8_t)((value_kept & 0xFu) + 0x30u);
	print_big_digit(x, digit_and_colour);
}

/* BCD 'points' added to the score at 'score_place' (two bytes, its high digits first), as the Japanese program's
   bonus_add_score adds them */
static void add_bcd_points(uint16_t score_place, uint16_t points)
{
	uint32_t carry = 0, half_carry = 0;
	uint8_t a = 0, score_high = 0, points_low = (uint8_t)points, points_high = (uint8_t)(points >> 8);
	uint8_t low_sum = 0, low_digits = 0, high_sum = 0;
	uint16_t score_before = 0;

	score_before = mem_read16(score_place);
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
	mem_write16(score_place, (uint16_t)((konami_daa(high_sum, half_carry, carry) << 8) | low_digits));
}

/* A point a results box shows (box n, character n's: its score at 49D4 + 8 n), for a player in the game (look 3) */
void japanese_bonus_point(uint16_t box)
{
	if (OBJECT(box)->bonus_results.look == 3u)
		add_bcd_points((uint16_t)(0x49D4u + 8u * ((box - OBJECT_ADDRESS(14)) / 0xC0u)), 1u);
}

/* The counting over: to the winner's score (its place 1, a player: look 3), the time left, its seconds and its
   frames' first digit as BCD points */
void japanese_bonus_time_points(void)
{
	uint16_t box = OBJECT_ADDRESS(14);

	for (unsigned character = 0; character < 4u; character++, box += 0xC0u)
		if (OBJECT(box)->bonus_results.place == 1u && bonus_seconds != 0u && OBJECT(box)->bonus_results.look == 3u)
			add_bcd_points((uint16_t)(0x49D4u + 8u * character),
				(uint16_t)((uint8_t)(bonus_seconds << 4) | (uint8_t)(bonus_frames >> 4)));
}
