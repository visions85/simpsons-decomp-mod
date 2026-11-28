/**
 *    Name:        japanese.h
 *    Description: MOD (visions85's branch mod): the Japanese set's features the World program can take, each a
 *                 switch
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 *
 *    The Japanese Simpsons (MAME's simpsons2pj, 2 Players Japan) has things the World program has not: other
 *    points, life past a full bar, boxes to break open in the stages, more of the family at the ending. Each one the
 *    World program can take is a bit of japanese_features, which the port sets (its runner's --japanese,
 *    tmnt-port's OPTIONS > MOD > JAPANESE FEATURES) before a game, never during one. With none set, the default,
 *    the World program is as it is, hash for hash. What a feature needs of the Japanese program's data is that set's
 *    own assets', read beside the World set's (game_assets_load_japanese, game_japanese_byte): none of its bytes is
 *    in this repository, as none of the World set's is.
 */
#ifndef GAME_JAPANESE_H
#define GAME_JAPANESE_H

#include <stdbool.h>
#include <stdint.h>

enum
{
	JAPANESE_SCORES = 1u << 0,          /* each enemy's and boss's own points, shown with two zeros */
	JAPANESE_LIFE_REFILL = 1u << 1,     /* a stage's title card sets every player's life to one full bar */
	JAPANESE_LIFE_BONUS = 1u << 2,      /* a stage's end counts each character's life left into its points */
	JAPANESE_BONUS_GAMES = 1u << 3,     /* the bonus games pay points by result and time, their timer shown, no life */
	JAPANESE_LIFE_OVER_FULL = 1u << 4,  /* food past a full life fills a second bar and a third */
	JAPANESE_FOOD_BY_BUTTON = 1u << 5,  /* food eaten with ATTACK over it, not by walking onto it */
	JAPANESE_WEAPONS_IN_AIR = 1u << 6,  /* the hammer and the mop swung in a jump */
	JAPANESE_WEAPON_DAMAGE = 1u << 7,   /* weapons' swings and the slingshot's shots harder */
	JAPANESE_HAT_THROWERS = 1u << 8,    /* a goon's thrown hat does not come back; it hits harder, sooner again */
	JAPANESE_BOSSES = 1u << 9,          /* the bosses' reactions and their attacks at once */
	JAPANESE_ITEM_BOXES = 1u << 10,     /* boxes and stacks in the stages, with food or a weapon inside */
	JAPANESE_ATOMIC_BOMBS = 1u << 11,   /* bombs lying in the stages, to throw: four atomic ones, three of Smithers' */
	JAPANESE_STRONGBOX = 1u << 12,      /* the strongbox, a boulder one player works at until it bursts with a food */
	JAPANESE_OBSTACLES = 1u << 13,      /* a dropped obstacle opens with a food; one player lifts a heavy one */
	JAPANESE_SMITHERS_FRUIT = 1u << 14, /* fruit thrown out as Smithers is beaten */
	JAPANESE_CHARACTER_CHOICE = 1u << 15,    /* (the port's: a player coming in picks a character; no bit here reads it) */
	JAPANESE_ENDING_CAST = 1u << 16,    /* seven more of them at the ending's reunion */
	JAPANESE_ENEMIES = 1u << 17,        /* the enemies' timings and reactions: goons strike later with more players... */
	JAPANESE_FOOD_VALUES = 1u << 18,    /* each food's own life (10, 0C, 08 or 04), not 0C for every one */
	JAPANESE_PLAYER_MOVES = 1u << 19,   /* team-ups offered sooner, a still team hits nothing, its landing, a death */
	JAPANESE_GAME_ENDS = 1u << 20,      /* after the ending the game is over (the name entry), not round again */
	JAPANESE_FEATURE_COUNT = 21
};

/* the features on, JAPANESE_* bits (0: the World program as it is) */
extern uint32_t japanese_features;

/* a registry table (src/table.c) the Japanese set's copy from now on (on), or the World one's again (off): from that
   set's place given, or (0) its piece of the same name's; 1, or 0 where that set has no data there
   (runtime/src/game_program.c) */
int game_table_japanese(const char *name, uint32_t japanese_place, int on);

/* the features from now on: japanese_features, and the World pieces read as the Japanese set's for them (its palettes
   of the gauges' second and third bars...: game_assets_japanese_override). The ports set them so, before a game */
void japanese_features_set(uint32_t features);

#define JAPANESE(feature) ((japanese_features & (uint32_t)JAPANESE_##feature) != 0u)

/* each feature's name, by its bit's number (scores, refill, ...: the runner's --japanese takes them, and "all") */
extern const char *const japanese_feature_names[JAPANESE_FEATURE_COUNT];

/* the bits of a list of names, separated by commas ("all": every one); 0 and *bad the first unknown name if one is */
uint32_t japanese_features_named(const char *list, const char **bad);

/* the Japanese program's data byte at its own place (its region's offset, as its layout.txt has it), from that set's
   assets (game_assets_load_japanese); 0 where it has none, or where they are not loaded */
uint8_t game_japanese_byte(uint32_t place);

/* whether the Japanese set's data is loaded (a feature needing it does nothing without) */
int game_japanese_loaded(void);

/* the Japanese set's byte (word, big-endian) of the same piece of data as the World program's at 'address', a CPU
   address through the bank the CPU has, as DATA8 reads it (game_assets_japanese_twin): the same table or record as
   that set has it; the World program's own where that set has no piece of the name */
uint8_t japanese_twin8(uint16_t address);
uint16_t japanese_twin16(uint16_t address);

/* ... and its place in that set's data (game_japanese_byte reads it, and the bytes after it: a table of that set's
   may be longer than the World one, its rest a piece of another name): 1, or 0 where it has none */
int japanese_twin_place(uint16_t address, uint32_t *place);

/* (the program's: the points step of a boss stage_boss_award_score gives in the Japanese set, as its callers give it
   there, bosses/stage_bosses.c) */
extern uint8_t japanese_boss_points;

/* (the program's: the Japanese set's list-1 types D5 to DC, objects/japanese_items.c) */
uint16_t japanese_items_update(uint16_t object, uint8_t object_type, uint8_t state, uint16_t list_1_handlers,
	uint32_t carry);
void japanese_spawns_start(void);
void japanese_spawns_due(void);

/* (the program's: the bosses' routines as the Japanese set has them, bosses/japanese_bosses.c) */
void japanese_stage_7_boss_approach(uint16_t object, uint16_t *p_object_2, uint32_t *p_action_started);
void japanese_stage_7_boss_charge_wind_up(uint16_t object);
void japanese_burns_robot_slow_down(uint16_t robot, uint8_t a);

/* (the program's: the VITAL BONUS at a stage's end, scenes/japanese_vital_bonus.c) */
void japanese_story_mark(uint16_t object, uint16_t operation_at);
void japanese_vital_bonus(uint16_t actor);
void japanese_stage_6_count_reset(void);
bool japanese_stage_6_counted(void);
void japanese_stage_6_count(void);

/* (the program's: the bonus games as the Japanese set has them, bonus/japanese_bonus.c) */
void japanese_bonus_draw_sign(void);
void japanese_bonus_draw_timer(void);
void japanese_bonus_point(uint16_t box);
void japanese_bonus_time_points(void);

/* World objects that take from that set's program (src/objects/japanese_items.c) */
void japanese_spawn_child(uint16_t object, uint8_t bank, uint16_t record, uint16_t *p_child, uint32_t *p_found);
void japanese_set_hit_box(uint16_t object, uint8_t bank, uint16_t record);
uint16_t japanese_carried_obstacle_open_steps(uint16_t object);
void japanese_smithers_fruit(uint16_t boss);
void japanese_obstacle_smash(uint16_t object);
void japanese_obstacle_smash_blast(uint16_t object);

/* the far knock (src/enemies/japanese_far_knock.c) */
void japanese_react_knocked_far(uint16_t object);
bool japanese_far_knock(uint16_t object, uint8_t step);
uint8_t japanese_far_knock_hit_animation(uint8_t action);

/* the ending's cast (src/scenes/japanese_ending.c) */
void japanese_ending_cast(void);
void japanese_ending_run_family(uint16_t *p_object, uint16_t *p_steps);

#endif
