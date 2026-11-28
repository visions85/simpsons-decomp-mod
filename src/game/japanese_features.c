/**
 *    Name:        game/japanese_features.c
 *    Description: MOD (visions85's branch mod): the switches of the Japanese set's features (game/japanese.h)
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 */
#include "game/japanese.h"

#include "game/assets.h"
#include "game/support.h"
#include "simpsons/machine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32_t japanese_features;

/* the World pieces each feature reads as the Japanese set's of the same name (or at its place there, where given) */
static const struct
{
	uint32_t feature;
	const char *piece;
	uint32_t japanese_place;
} k_overrides[] = {
	/* LIFE OVER FULL: the fixed layer's palettes 1 to 3, pens 10 and 12: the gauge's second bar (yellow over a full
	   magenta one), its third (green over a full yellow one), and its empty part dark (#282848, not #2050B8) */
	{ JAPANESE_LIFE_OVER_FULL, "palette_sets_0_0_rest" },
	{ JAPANESE_LIFE_OVER_FULL, "palette_sets_0_0_rest_2" },
	/* (palette 3's pen 10, dark, the VITAL BONUS panels' background too: LIFE BONUS) */
	{ JAPANESE_LIFE_OVER_FULL | JAPANESE_LIFE_BONUS, "palette_sets_0_0_rest_3" },
	/* BOSSES: values the bosses' routines read through their places (not the registry's copies) */
	{ JAPANESE_BOSSES, "stage_7_boss_hit_boxes" },    /* (with its chances after them: japanese_bosses.c) */
	{ JAPANESE_BOSSES, "krusty_balloon_hit_boxes" },
	{ JAPANESE_BOSSES, "football_player_beaten_vitality" },
	{ JAPANESE_BOSSES, "stage_3_boss_beaten_vitality" },
	{ JAPANESE_BOSSES, "burns_robot_quick_attack_chances_forms_0_to_3" },    /* (80 C0 FF FF: World's 20 30 50 60) */
	{ JAPANESE_BOSSES, "burns_robot_boxes" },
	/* (the Dreamland boss's levels of vitality where it changes form: higher, so sooner; that set's piece there has
	   another name) */
	{ JAPANESE_BOSSES, "object_1a_levels", 0x035699u },
	/* ENEMIES: the goons' behaviour (a range of its two kinds the other way round, a chance 669A for 33CD) */
	{ JAPANESE_ENEMIES, "goon_behaviour" },
	/* FOOD VALUES: the foods' moves (the first move's hit FB, 8 of life, not FC's 4) */
	{ JAPANESE_FOOD_VALUES, "food_moves" },
};

/* the registry's tables (src/table.c) each feature takes the Japanese set's copy of: from that set's own registry's
   place, or (0) its piece of the same name */
static const struct
{
	uint32_t feature;
	const char *table;
	uint32_t japanese_place;
} k_tables[] = {
	/* BOSSES: the wrestler's chances (its quick attacks 60 70 A0 A0, its jump by the players' number), the Krusty
	   balloon's three hits before it flies off (5) and its throws, Smithers' shorter invulnerability and its runs,
	   stage 3's boss's follow-ups */
	{ JAPANESE_BOSSES, "wrestler_jump_chances_by_rank", 0x021ED1u },
	{ JAPANESE_BOSSES, "wrestler_quick_attack_chances_by_players", 0x021ED5u },
	{ JAPANESE_BOSSES, "wrestler_guard_chances_by_players", 0x021ED9u },
	{ JAPANESE_BOSSES, "krusty_balloon_hit_limits_by_players", 0u },
	{ JAPANESE_BOSSES, "krusty_balloon_throw_z_speeds", 0u },
	{ JAPANESE_BOSSES, "stage_8_boss_invulnerable_times_by_players", 0u },
	{ JAPANESE_BOSSES, "stage_8_boss_run_skip_attack_chances_by_players", 0u },
	{ JAPANESE_BOSSES, "stage_3_boss_follow_up_chances_by_players", 0u },
	/* (the wrestler faster with the rank, 20 to 36, where the World one walks at 20 at every rank; stage 3's boss's
	   slow attacks less often; the bosses' screen shakes by 2, not 3) */
	{ JAPANESE_BOSSES, "wrestler_speeds_by_rank", 0x021EDDu },
	{ JAPANESE_BOSSES, "stage_3_boss_slow_attack_chances_by_players", 0x03DF36u },
	{ JAPANESE_BOSSES, "screen_shake_steps", 0u },
	/* ENEMIES: the goons' waits before they strike, longer with three players or four, and kind A1's (the ninja's) */
	{ JAPANESE_ENEMIES, "goon_strike_waits_by_players", 0u },
	{ JAPANESE_ENEMIES, "shovel_goon_close_strike_waits_by_players", 0u },
	{ JAPANESE_ENEMIES, "shovel_goon_far_strike_waits_by_players", 0u },
	{ JAPANESE_ENEMIES, "fat_goon_strike_waits_by_players", 0u },
	{ JAPANESE_ENEMIES, "kind_a1_attack_delays_by_players", 0u },
	/* (the robot's actions and states after a hit, its action 39 more; the knights' entrances) */
	{ JAPANESE_ENEMIES, "robot_actions_after_hit", 0u },
	{ JAPANESE_ENEMIES, "robot_status_after_hit", 0u },
	{ JAPANESE_ENEMIES, "knight_entrances", 0u },
	/* ATOMIC BOMBS: the cemetery's obstacles that leave a bomb of Smithers' (F0) */
	{ JAPANESE_ATOMIC_BOMBS, "cemetery_obstacle_food", 0u },
	/* OBSTACLES: the obstacles' heights (the seventh 0) */
	{ JAPANESE_OBSTACLES, "obstacle_heights", 0u },
	/* PLAYERS' MOVES: the height a player throws at (Lisa's 16, not 20) */
	{ JAPANESE_PLAYER_MOVES, "player_throw_heights", 0u },
	/* FOOD VALUES: the foods' kinds of hit (F9 for foods 0, 4, 0A and 0B, FB for 5, FC for 6; FA for every one in the
	   World set) and the life each kind gives (F9 10, not 1C) */
	{ JAPANESE_FOOD_VALUES, "food_hit_kinds", 0u },
	{ JAPANESE_FOOD_VALUES, "pickup_vitality", 0u },
};

/* (the sound program's side, src/sound/japanese_effects.c) */
void japanese_sound_effects_set(int on, const uint8_t patches[75], const uint8_t priorities[4]);

void japanese_features_set(uint32_t features)
{
	uint8_t patches[75] = { 0 }, priorities[0x3C] = { 0 };

	if (!game_japanese_loaded())
		features = 0u;
	/* LIFE BONUS: the sound program's effects 39 to 3C, the count's 3B among them: their patches and priorities */
	/* (the patches by the names of that decompilation's tools: fm_patch_..., or other_... from before 0c1ab8a) */
	japanese_sound_effects_set((features & JAPANESE_LIFE_BONUS) != 0u
		&& (game_assets_japanese_sound_piece("fm_patch_0280A", patches, 25u)
			|| game_assets_japanese_sound_piece("other_0280A", patches, 25u))
		&& (game_assets_japanese_sound_piece("fm_patch_02899", patches + 25, 25u)
			|| game_assets_japanese_sound_piece("other_02899", patches + 25, 25u))
		&& (game_assets_japanese_sound_piece("fm_patch_0290B", patches + 50, 25u)
			|| game_assets_japanese_sound_piece("other_0290B", patches + 50, 25u))
		&& game_assets_japanese_sound_piece("effect_priorities", priorities, sizeof(priorities)),
		patches, priorities + 0x38);
	japanese_features = features;
	for (size_t index = 0; index < sizeof(k_overrides) / sizeof(k_overrides[0]); index++)
	{
		const int on = (features & k_overrides[index].feature) != 0u;
		const int done = game_assets_japanese_override_at(k_overrides[index].piece, k_overrides[index].japanese_place, on);

		if (on && getenv("SIMPSONS_JAPANESE_LOG"))
			fprintf(stderr, "japanese: piece %s %s\n", k_overrides[index].piece, done ? "the Japanese set's" : "NOT TAKEN");
	}
	for (size_t index = 0; index < sizeof(k_tables) / sizeof(k_tables[0]); index++)
	{
		const int on = (features & k_tables[index].feature) != 0u;
		const int done = game_table_japanese(k_tables[index].table, k_tables[index].japanese_place, on);

		if (on && getenv("SIMPSONS_JAPANESE_LOG"))
			fprintf(stderr, "japanese: table %s %s\n", k_tables[index].table, done ? "the Japanese set's" : "NOT TAKEN");
	}
}

const char *const japanese_feature_names[JAPANESE_FEATURE_COUNT] = {
	"scores", "refill", "life_bonus", "bonus_games", "over_full", "food_button", "air_weapons", "weapon_damage",
	"hats", "bosses", "boxes", "bombs", "strongbox", "obstacles", "fruit", "choice", "ending", "enemies", "food", "moves",
	"game_ends" };

uint32_t japanese_features_named(const char *list, const char **bad)
{
	uint32_t features = 0u;
	const char *at = list;

	if (bad)
		*bad = NULL;
	while (at && *at)
	{
		const char *comma = strchr(at, ',');
		const size_t length = comma ? (size_t)(comma - at) : strlen(at);
		int found = -1;

		if (length == 3u && !strncmp(at, "all", 3u))
			features = (1u << JAPANESE_FEATURE_COUNT) - 1u;
		else if (length > 0u)
		{
			for (int index = 0; index < JAPANESE_FEATURE_COUNT && found < 0; index++)
				if (strlen(japanese_feature_names[index]) == length && !strncmp(at, japanese_feature_names[index], length))
					found = index;
			if (found < 0)
			{
				if (bad)
					*bad = at;
				return 0u;
			}
			features |= 1u << found;
		}
		at = comma ? comma + 1 : NULL;
	}
	return features;
}

uint8_t game_japanese_byte(uint32_t place)
{
	const uint8_t *byte = game_assets_japanese_at(place);

	return byte ? *byte : 0u;
}

int game_japanese_loaded(void)
{
	return game_assets_japanese_loaded();
}

int japanese_twin_place(uint16_t address, uint32_t *place)
{
	const int32_t world = simpsons_program_offset(address);

	return world >= 0 && game_assets_japanese_twin((uint32_t)world, place);
}

uint8_t japanese_twin8(uint16_t address)
{
	const uint8_t *byte;
	uint32_t twin;

	if (japanese_twin_place(address, &twin) && (byte = game_assets_japanese_at(twin)) != NULL)
		return *byte;
	return DATA8(address);
}

uint16_t japanese_twin16(uint16_t address)
{
	return (uint16_t)(((uint32_t)japanese_twin8(address) << 8) | japanese_twin8((uint16_t)(address + 1u)));
}
