# The Simpsons arcade, with the Japanese version's features

A fork of [cheviman's simpsons-decomp](https://github.com/cheviman/simpsons-decomp), the C decompilation of
Konami's 1991 arcade game *The Simpsons*. The Japanese release of the game (*2 Players Japan*) plays differently
from the World one in many small ways. This fork brings those differences into the World game as **21 switches**
you can turn on one by one.

With every switch off, the game is exactly cheviman's: all 25 of his test runs match his frame for frame, in
picture, sound and state.

**No game data is included.** You need your own copies of the arcade ROM sets.

## The switches

| Name | What it does |
|---|---|
| `scores` | Every enemy and boss gives its own points, as in the Japanese version |
| `refill` | Each stage's title card tops everyone's life up to one full bar |
| `life_bonus` | VITAL BONUS: the life you have left is counted into your score at the end of a stage |
| `bonus_games` | The bonus games pay points for the result and the time left, with a timer on screen |
| `over_full` | Food past full life fills a second bar, then a third |
| `food_button` | Food is eaten by pressing Attack over it, not by walking onto it |
| `air_weapons` | The hammer and the mop can be swung in a jump, and knock enemies far |
| `weapon_damage` | Weapons hit harder |
| `hats` | The goons' thrown hats don't come back, and hit harder |
| `bosses` | The bosses react and attack as they do in the Japanese version |
| `boxes` | Boxes and stacks to break in the stages, with food or a weapon inside |
| `bombs` | Bombs lying about in the stages, to pick up and throw |
| `strongbox` | A strongbox in Springfield Butte to break open for food |
| `obstacles` | Dropped obstacles break open with food, and one player can lift a heavy one |
| `fruit` | Fruit flies out when Smithers is beaten |
| `choice` | Choosing your character when you join (for ports that offer it; this game alone doesn't) |
| `ending` | Seven more characters join the family at the ending |
| `enemies` | Enemies' timing and reactions as in the Japanese version |
| `food` | Each food restores its own amount of life |
| `moves` | The Japanese team-up and player move timings |
| `game_ends` | After the ending the game is over, instead of starting again |

## Trying them

1. Build the game as cheviman's guide explains ([README.upstream.md](README.upstream.md), *Getting started*):
   clone with `--recursive`, put MAME's `simpsons` set in `rom/`, extract the assets, build with CMake.
2. The switches read the Japanese version's own tables, so they need its data too. Extract it with the Japanese
   decompilation, [visions85/simpsonsj-decomp](https://github.com/visions85/simpsonsj-decomp), from MAME's
   `simpsons2pj` set.
3. Run the game with the switches you want, by name, separated by commas (`all` for every one). This plays the
   first stage with every switch on and saves its 3000th frame as a picture in `build/frames`:

   ```bash
   mkdir -p build/frames
   ```

   ```bash
   build/bin/simpsons_game_headless --japanese all --japanese-assets ../simpsonsj-decomp/assets --script tests/controls/stage1.txt --video-dump 3000 --video-dir build/frames
   ```

For now the switches are taken by the headless runner, as above, and by ports that build the game into their
own program (which turn them on with `japanese_features_set` before a game). The windowed `simpsons` plays the
World game as it always has.

## Credits and licence

The decompilation is Sebastian Toyos's ([cheviman](https://github.com/cheviman)); the Japanese features are this
fork's. Both are under the BSD 3-Clause License (`LICENSE`), and cheviman's notes on his sources apply here too
(README.upstream.md, *Legal*). *The Simpsons* is a trademark of its owner, and the arcade game is Konami's. This
project is not affiliated with or endorsed by either.
