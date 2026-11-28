/**
 *    Name:        enemies/japanese_far_knock.c
 *    Description: MOD (visions85's branch mod): the Japanese set's far knock, its fifth hit reaction (JAPANESE WEAPONS
 *                 IN THE AIR)
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    The Japanese program's weapon swings hit with kind 15 (0C15), which the World program's enemies take no
 *    reaction to. Its enemies take hits of kind 11 to 15 (enemy_take_hit), and kind 15 starts a fifth reaction
 *    (enemy_react_knocked_far): the action 0E when the hit comes from in front, 0D from behind, two actions its table
 *    has after the World program's 13 (its table at 07F647). Each is the knock forward's (action 2) or the knock
 *    back's (action 3) with another first step: thrown at 0400 (the knock's 0200), up at 0500 or 0700 by chance, with
 *    the knock's animation (8E, 8C) and sound 63; then the same steps (the fall, the lie, the getting up), and no stop
 *    at the screen's edges, which the World knocks have. (The Japanese decompilation names the routines of actions 2
 *    and 3 enemy_knocked_far_forward and _back, and these two enemy_knocked_forward and _back: its names are crossed.)
 */
#include "game.h"
#include "game/assets.h"
#include "game/japanese.h"
#include "simpsons/machine.h"

#include <stdio.h>
#include <stdlib.h>

/* (that program's enemy_react_knocked_far) the reaction to a hit of kind 15 */
void japanese_react_knocked_far(uint16_t object)
{
	OBJECT(object)->action = OBJECT(object)->hit_from_behind == 0u ? 0x0Eu : 0x0Du;
	OBJECT(object)->action_step = 0u;
	if (getenv("SIMPSONS_JAPANESE_LOG"))
		fprintf(stderr, "japanese: frame %llu, a far knock of %04X (type %02X), its action %02X\n",
			(unsigned long long)simpsons_board.frame, object, (uint8_t)OBJECT(object)->type, OBJECT(object)->action);
}

/* An enemy's step of the far knock, its actions 0D and 0E: false for any other action, or with the switch off */
bool japanese_far_knock(uint16_t object, uint8_t step)
{
	const uint8_t action = OBJECT(object)->action;

	if (!JAPANESE(WEAPONS_IN_AIR) || (action != 0x0Du && action != 0x0Eu))
		return false;
	if (step == 0u)
	{
		/* (enemy_knocked_far_forward_start and _back_start, then their launch) */
		OBJECT(object)->x_speed = action == 0x0Du ? 0x400 : -0x400;
		OBJECT(object)->z_speed = (int16_t)(((random_number & 2u) << 8) + 0x500u);
		OBJECT(object)->animation = action == 0x0Du ? 0x8Eu : 0x8Cu;
		vector_queue_sound(0x6300u);
		OBJECT(object)->y_speed = 0;
		if ((OBJECT(object)->attributes & 0x40u) != 0u)
			OBJECT(object)->x_speed = (int16_t)(0u - (uint16_t)OBJECT(object)->x_speed);
		OBJECT(object)->action_step = (uint8_t)(step + 1u);
		return true;
	}
	if (action == 0x0Du)
	{
		/* (the knock forward's steps: the fall, then its landing gives the enemy another action) */
		enemy_knocked_fall(object);
		return true;
	}
	switch (step)
	{
		/* (the knock back's steps) */
		case 1:
			enemy_knocked_back_fall(object);
			break;
		case 2:
			enemy_lie_then_get_up(object);
			break;
		case 3:
			enemy_get_up_start(object);
			break;
		default:
			enemy_back_to_thinking_after_animation(object);
			break;
	}
	return true;
}

/* (enemy_hurt_start) the hit animation of an action 0D or 0E: that program's table's (07F274), where the World one's
   ends before them */
uint8_t japanese_far_knock_hit_animation(uint8_t action)
{
	uint32_t place = 0;

	if (!game_assets_japanese_place("hit_animations", &place, NULL))
		place = 0x07F274u;
	return game_japanese_byte(place + action);
}
