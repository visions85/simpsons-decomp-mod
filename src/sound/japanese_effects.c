/**
 *    Name:        sound/japanese_effects.c
 *    Description: MOD (visions85's branch mod): the Japanese set's four FM effects of its own, commands 39 to 3C
 *                 (JAPANESE LIFE BONUS, whose count at a stage's end plays 3B)
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    The Japanese sound program has four effects where the World one has none that a command reaches (its commands 39
 *    to 3B do nothing, 3C to 3F go to a group of effects no command reaches): 39 a warble that rises four times, each
 *    quieter; 3A the same after a wait; 3B and 3C four rising notes that fade, which its game plays at a stage's end
 *    (the life left counted). Their routines are that decompilation's (its src/sound/fm_effects.c, cycles and all),
 *    their three patches and their priorities (60) are that set's data, from its assets (sound_data: other_0280A,
 *    other_02899, other_0290B, effect_priorities). Here they take handlers and patches at places the World program has
 *    nothing at (FE00 on, FF00 on), so that with the switch off nothing reaches them.
 */
#include "sound.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PATCH_39    0xFF00u    /* (that set's fm_effect_39_patch, 280A) */
#define PATCH_3B    0xFF20u    /* (fm_effect_3b_patch, 2899) */
#define PATCH_3C    0xFF40u    /* (fm_effect_3c_patch, 290B) */
#define PATCH_SIZE  25u

enum
{
	HANDLER_39 = 0xFE00u, HANDLER_39_WARBLE, HANDLER_3A, HANDLER_3A_WAIT, HANDLER_3B, HANDLER_3B_STEP, HANDLER_3C,
	HANDLER_3C_STEP
};

uint8_t japanese_sound_effects;    /* (on: the game library's japanese_features_set, from LIFE BONUS) */
static uint8_t g_patches[3][PATCH_SIZE];
static uint8_t g_priorities[4];

void japanese_sound_effects_set(int on, const uint8_t patches[3 * PATCH_SIZE], const uint8_t priorities[4])
{
	japanese_sound_effects = (uint8_t)(on != 0);
	if (on)
	{
		memcpy(g_patches, patches, sizeof(g_patches));
		memcpy(g_priorities, priorities, sizeof(g_priorities));
	}
}

/* FM_PATCH's place: one of the three patches, or the sound ROM's */
const void *japanese_fm_patch(uint16_t address)
{
	if (address >= PATCH_39 && address < PATCH_39 + 3u * 0x20u && (address & 0x1Fu) == 0u)
		return g_patches[(address - PATCH_39) >> 5];
	return sound_rom_at(address);
}

/* start_sound: whether the command is one of the four, its priority and its first handler */
int japanese_sound_effect_start(uint8_t sound, uint8_t *p_priority, uint16_t *p_handler)
{
	static const uint16_t k_handlers[4] = { HANDLER_39, HANDLER_3A, HANDLER_3B, HANDLER_3C };

	if (!japanese_sound_effects || sound < 0x39u || sound > 0x3Cu)
		return 0;
	*p_priority = g_priorities[sound - 0x39u];
	*p_handler = k_handlers[sound - 0x39u];
	if (getenv("SIMPSONS_JAPANESE_LOG"))
		fprintf(stderr, "japanese: sound effect %02X, priority %02X\n", sound, *p_priority);
	return 1;
}

/* ---- the effects (that decompilation's fm_effects.c: fm_effect_39 to fm_effect_3c_step) ---- */

static void effect_39_retrigger(uint16_t channel)
{
	z80_block(65);
	CHANNEL(channel)->pitch = 0x700u;
	set_pitch(0x700u, channel);
	z80_block(17);
	key_on(channel);
	z80_block(39);
	CHANNEL(channel)->timer = 0x80u;
	set_channel_handler(HANDLER_39_WARBLE, channel);
}

static void effect_39_load(uint16_t channel)
{
	z80_block(27);
	load_patch(PATCH_39, channel);
	z80_block(19);
	CHANNEL(channel)->count = 4u;
	effect_39_retrigger(channel);
}

/* the pitch 12 higher each pass, played 400 higher while bit 4 of the passes left is set; after the 128 passes 18
   quieter and the next note, and the channel stopped after the fourth */
static void effect_39_warble(uint16_t channel)
{
	uint16_t pitch = 0;
	uint8_t timer = 0, count = 0, volume = 0;

	z80_block(127);
	pitch = (uint16_t)(CHANNEL(channel)->pitch + 0x12u);
	CHANNEL(channel)->pitch = pitch;
	if ((CHANNEL(channel)->timer >> 4) & 1u)
	{
		z80_block(21);
		pitch = (uint16_t)(pitch + 0x400u);
	}
	z80_block(17);
	set_pitch(pitch, channel);
	z80_block(28);
	timer = CHANNEL(channel)->timer;
	CHANNEL(channel)->timer = (uint8_t)(timer - 1u);
	if (timer != 1u)
	{
		z80_cycles(6);
		return;
	}
	z80_block(62);
	volume = (uint8_t)(CHANNEL(channel)->fm_effect_38.attenuation + 0x18u);
	CHANNEL(channel)->fm_effect_38.attenuation = volume;
	set_volume(channel, volume);
	z80_block(33);
	count = CHANNEL(channel)->count;
	CHANNEL(channel)->count = (uint8_t)(count - 1u);
	if (count != 1u)
	{
		effect_39_retrigger(channel);
		return;
	}
	z80_block(10);
	stop_channel(channel);
}

/* 3B and 3C: from their pitch, four steps of 32 passes 180 higher; then 10 quieter and the notes again, stopped once
   the attenuation reaches 80 */
static void effect_3b_retrigger(uint16_t channel, uint16_t pitch, uint16_t step_handler)
{
	z80_block(65);
	CHANNEL(channel)->pitch = pitch;
	set_pitch(pitch, channel);
	z80_block(17);
	key_on(channel);
	z80_block(58);
	CHANNEL(channel)->count = 4u;
	CHANNEL(channel)->timer = 0x20u;
	set_channel_handler(step_handler, channel);
}

static void effect_3b_step(uint16_t channel, uint16_t first_pitch, uint16_t step_handler)
{
	uint16_t pitch = 0;
	uint8_t timer = 0, count = 0, attenuation = 0;

	z80_block(28);
	timer = CHANNEL(channel)->timer;
	CHANNEL(channel)->timer = (uint8_t)(timer - 1u);
	if (timer != 1u)
	{
		z80_cycles(6);
		return;
	}
	z80_block(133);
	CHANNEL(channel)->timer = 0x20u;
	pitch = (uint16_t)(CHANNEL(channel)->pitch + 0x180u);
	CHANNEL(channel)->pitch = pitch;
	set_pitch(pitch, channel);
	z80_block(28);
	count = CHANNEL(channel)->count;
	CHANNEL(channel)->count = (uint8_t)(count - 1u);
	if (count != 1u)
	{
		z80_cycles(6);
		return;
	}
	z80_block(62);
	attenuation = (uint8_t)(CHANNEL(channel)->fm_effect_38.attenuation + 0x10u);
	CHANNEL(channel)->fm_effect_38.attenuation = attenuation;
	if (attenuation >= 0x80u)
	{
		stop_channel(channel);
		return;
	}
	z80_block(17);
	set_volume(channel, attenuation);
	z80_block(10);
	effect_3b_retrigger(channel, first_pitch, step_handler);
}

/* run_channel: a handler of the four's; false for any other */
int japanese_sound_effect_run(uint16_t handler, uint16_t channel)
{
	uint8_t count = 0;

	if (handler < HANDLER_39 || handler > HANDLER_3C_STEP)
		return 0;
	switch (handler)
	{
		case HANDLER_39:
			z80_block(19);
			CHANNEL(channel)->fm_effect_38.attenuation = 0x18u;
			effect_39_load(channel);
			break;
		case HANDLER_39_WARBLE:
			effect_39_warble(channel);
			break;
		case HANDLER_3A:
			z80_block(43);
			CHANNEL(channel)->fm_effect_38.attenuation = 0x20u;
			set_volume(channel, 0x20u);
			z80_block(39);
			CHANNEL(channel)->count = 0x70u;
			set_channel_handler(HANDLER_3A_WAIT, channel);
			break;
		case HANDLER_3A_WAIT:
			z80_block(28);
			count = CHANNEL(channel)->count;
			CHANNEL(channel)->count = (uint8_t)(count - 1u);
			if (count != 1u)
			{
				z80_cycles(6);
				break;
			}
			z80_block(10);
			effect_39_load(channel);
			break;
		case HANDLER_3B:
		case HANDLER_3C:
			z80_block(27);
			load_patch(handler == HANDLER_3B ? PATCH_3B : PATCH_3C, channel);
			z80_block(19);
			CHANNEL(channel)->fm_effect_38.attenuation = 0u;
			effect_3b_retrigger(channel, handler == HANDLER_3B ? 0xE00u : 0xEC0u,
				handler == HANDLER_3B ? HANDLER_3B_STEP : HANDLER_3C_STEP);
			break;
		case HANDLER_3B_STEP:
			effect_3b_step(channel, 0xE00u, HANDLER_3B_STEP);
			break;
		default:
			effect_3b_step(channel, 0xEC0u, HANDLER_3C_STEP);
			break;
	}
	return 1;
}
