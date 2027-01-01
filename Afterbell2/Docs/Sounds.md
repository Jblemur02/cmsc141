# Sounds

Every sound of the game is one asset in the sound book, named by its id in `Source/AfterbellRules/Private/Sound.cpp`.

| Where it comes from | What |
|---|---|
| `Tools/Sound/recipes.py` | Feet, hooves, blades, blows, elements, tools, doors, pages, bells: layers cut out of real recordings, filtered, given weight and a room. Breath, whistles and the calls of animals: a modelled throat, mouth and lips |
| `Tools/Sound/loops.py` | The air of each land and all music. The tunes are the game's own, written down by `tool_sounds --notes`; recorded instruments play them |
| `Source/AfterbellRules/Private/Sound.cpp` | The list of sounds, the tunes, and a synthesized stand-in for each |

The files the game imports are in `Content/Afterbell/Import/Sounds`. The `sounds` step of `Scripts/Bake.ps1` prefers them over the synthesized ones.

## Building them again

1. Build `tool_sounds` (see `Tools/Offline`) and run `tool_sounds <notes folder> --notes`.
2. Get the sound font *MuseScore General* (`MuseScore_General_Full.sf3`, MIT license). It is not part of this repository.
3. With Python, numpy, scipy, soundfile and FluidSynth 2: `python Tools/Sound/build.py --notes <notes folder> --font <sound font>`. Add name beginnings to build only some, for example `step_ hoof_`.

The same recipe always gives the same file.

## Feet

A step is one whole step of somebody who really walked or ran there, with its own heel, toe and floor, and as little as possible done to it. Each of the 16 floors has twelve takes. The game never plays one of the last four again, and changes pitch and loudness a little each time. What lies under the boot decides the floor: wet paving in the capital, tiles on a slope, planks, grass, leaves, snow, a puddle.

`feet_<number>` in `Tools/Sound/Source` holds up to twelve steps of one recording, each at the start of its own 0.7 seconds. They were chosen by ear-model: YAMNet hears "Walk, footsteps" in every floor at the pace of a walk and of a run. The air of the lands lies under the steps and never over them.

## Air

The air of a land is one to three long field recordings (`air_<number>` in `Tools/Sound/Source`, silent where nothing of them is used), hardly filtered. The loop walks through each of them twice, once more to the left and once more to the right, in pieces of changing order that melt into each other over three and a half seconds, and the last piece melts into the first. Rare single sounds (a gull, a bird, a chime, a frog) come from other recordings. The level of each loop is set so that YAMNet still hears "Walk, footsteps" when the steps of that land play over it at game volume.

The rush of a fall (`rush_loop`) and the slide (`slide_loop`) are still made ones.

## Recordings and their authors

All recordings are in `Tools/Sound/Source`. They have been cut, filtered, re-pitched and mixed. Those marked CC BY are under the [Creative Commons Attribution 3.0 license](https://creativecommons.org/licenses/by/3.0/). CC0 is the [public domain dedication](https://creativecommons.org/publicdomain/zero/1.0/).

From Freesound, by way of the FSD50K collection (Fonseca and others, 2020):

| File | What | Author | License | Source |
|---|---|---|---|---|
| feet_50725 | roof tiles: Footsteps on Tiles.wav | RutgerMuller | CC0 | freesound.org/s/50725 |
| feet_235470 | stone: Running_Boots_medium_speed.wav | jcdecha | CC0 | freesound.org/s/235470 |
| feet_348753 | wet street: Human Runs in Boots | scriotxstudios | CC BY 3.0 | freesound.org/s/348753 |
| feet_273399 | wood: wood_17c_boots_run.wav | sturmankin | CC0 | freesound.org/s/273399 |
| feet_179339 | leaves, roots: Crunchy Footsteps On Leaves.wav | lolamadeus | CC0 | freesound.org/s/179339 |
| feet_155920 | grass: Grass Running.aif | Shadowedhunter | CC0 | freesound.org/s/155920 |
| feet_213209 | roots: running in fall forest.mp3 | Taira Komori | CC BY 3.0 | freesound.org/s/213209 |
| feet_210866 | ash, mud: Running On Dirt.wav | FocusBay | CC0 | freesound.org/s/210866 |
| feet_160605 | snow, salt, ash, sand: Running in the snow | mallement | CC BY 3.0 | freesound.org/s/160605 |
| feet_398778 | salt: footsteps - gravel 01.wav | Anthousai | CC0 | freesound.org/s/398778 |
| feet_267499 | grit: Footsteps_On_Rough_Gravel.wav | purplewalrus23 | CC0 | freesound.org/s/267499 |
| feet_319225 | sand, silt: Running Dirt Tennis Shoes.wav | worthahep88 | CC0 | freesound.org/s/319225 |
| feet_36362 | mud, silt: Pas dans la boue 2.aif | roubignolle | CC BY 3.0 | freesound.org/s/36362 |
| feet_194993 | water, wet street: splashing footsteps.mp3 | soundmary | CC BY 3.0 | freesound.org/s/194993 |
| feet_273117 | metal: paving_18c_trekkingboots_run.wav | sturmankin | CC0 | freesound.org/s/273117 |
| feet_50724 | metal: Footsteps Metallic Muffled Louder.wav | RutgerMuller | CC0 | freesound.org/s/50724 |
| horse_75091 | hooves on stone: bled_horseclops2.wav | LukeIRL | CC BY 3.0 | freesound.org/s/75091 |
| horse_14618 | hooves on turf: cavallicorsa.aif | man | CC BY 3.0 | freesound.org/s/14618 |
| horse_321943 | hooves on earth, sand, mud: Horse Gallop & Stop In Dirt.wav | n_audioman | CC BY 3.0 | freesound.org/s/321943 |
| beast_322445 | Sable calls: Horse Whinny 1.wav | GoodListener | CC BY 3.0 | freesound.org/s/322445 |
| beast_321950 | Flint calls: Horse_Neigh 01.wav | n_audioman | CC BY 3.0 | freesound.org/s/321950 |
| beast_169540 | Bracken calls: Roaring male Deer in Mating season | jorickhoofd | CC BY 3.0 | freesound.org/s/169540 |
| beast_399186 | Rill calls, howl: wolf 2.wav | genel | CC0 | freesound.org/s/399186 |
| beast_365408 | Slate calls: sheep bleats 03 160830_0957.wav | klankbeeld | CC BY 3.0 | freesound.org/s/365408 |
| beast_338674 | Veil calls: wolf-growl.wav | newagesoup | CC BY 3.0 | freesound.org/s/338674 |
| beast_392307 | snort: 20170507_horse.snort.wav | dobroide | CC BY 3.0 | freesound.org/s/392307 |
| beast_275388 | breath of a mount: Horse Breathing.wav | metaepitome | CC0 | freesound.org/s/275388 |
| air_231686 | crownreach: rain 2.wav | FenrirFangs | CC0 | freesound.org/s/231686 |
| air_50061 | crownreach: rain_session_27sec_2007.wav | vibe_crc | CC0 | freesound.org/s/50061 |
| air_238039 | cedar, ochre: !rm_wind_distortion.wav | raremess | CC0 | freesound.org/s/238039 |
| air_415286 | cedar: Rural Outdoor Sounds.m4a | TheScarlettWitch89 | CC BY 3.0 | freesound.org/s/415286 |
| air_427085 | cedar, orchard: Forest Birds singing | Maxyspb | CC0 | freesound.org/s/427085 |
| air_434196 | cedar: woodpecker.wav | goinon | CC0 | freesound.org/s/434196 |
| air_323781 | harbor: Opatija Choppy Waves.WAV | freesoundjon01 | CC0 | freesound.org/s/323781 |
| air_43778 | harbor, stillwater: Lapping Waves and Sea Gulls 1.wav | digifishmusic | CC BY 3.0 | freesound.org/s/43778 |
| air_322855 | harbor: Seagulls 1.wav | GoodListener | CC BY 3.0 | freesound.org/s/322855 |
| air_17144 | ash, white, court, basalt: lg wind3.wav | lgarrett | CC BY 3.0 | freesound.org/s/17144 |
| air_3202 | ash: fire_minidisk (suonho).wav | suonho | CC BY 3.0 | freesound.org/s/3202 |
| air_333900 | white, mirror: Winter, Windy (Looped) | TheDweebMan | CC BY 3.0 | freesound.org/s/333900 |
| air_426309 | court: Wind Chimes.wav | MTJohnson | CC0 | freesound.org/s/426309 |
| air_344679 | delta: Outside Ambiance | dipstick88 | CC0 | freesound.org/s/344679 |
| air_38574 | delta: Lake Euramoo Frogs.mp3 | digifishmusic | CC BY 3.0 | freesound.org/s/38574 |
| air_18678 | delta: 20060426.marsh.crikets.day.stereo.02.flac | dobroide | CC BY 3.0 | freesound.org/s/18678 |
| air_392647 | basalt: Ambience EXT day beach medium waves splash (estoril portugal).flac | corkob | CC0 | freesound.org/s/392647 |
| air_415971 | orchard: birds in caraguatatuba.WAV | Droeee | CC0 | freesound.org/s/415971 |
| air_17350 | orchard: 20060326.marshes.beeswarm02.wav | dobroide | CC BY 3.0 | freesound.org/s/17350 |
| air_268928 | orchard: wind gust garden 150402_0572.wav | klankbeeld | CC BY 3.0 | freesound.org/s/268928 |
| air_39052 | mirror: summer_beach.aif | Heigh-hoo | CC0 | freesound.org/s/39052 |
| air_363112 | stillwater: Down by the lake | FractalStudios | CC0 | freesound.org/s/363112 |
| air_98121 | stillwater: frogs3_300510.mp3 | miastodzwiekow | CC BY 3.0 | freesound.org/s/98121 |

Collected in Minetest Game:

| File | Author | License | Source |
|---|---|---|---|
| default_hard_footstep | Erdie | CC BY 3.0 | freesound.org/people/Erdie/sounds/41579 |
| default_water_footstep | AGFX | CC BY 3.0 | freesound.org/people/AGFX/packs/1253 |
| default_sand_footstep | worthahep88 | CC0 | freesound.org/people/worthahep88/sounds/319224 |
| default_snow_footstep | Ryding | CC0 | freesound.org/people/Ryding/sounds/94337 |
| default_metal_footstep | mypantsfelldown | CC0 | freesound.org/people/mypantsfelldown/sounds/398937 |
| default_gravel_dig, default_gravel_dug | lolamadeus | CC0 | freesound.org/people/lolamadeus/sounds/179341 |
| default_dig_choppy | Sheyvan | CC0 | freesound.org/people/Sheyvan/sounds/476113 |
| default_dig_snappy | blukotek | CC0 | freesound.org/people/blukotek/sounds/251660 |
| default_dig_cracky | Benboncan | CC BY 3.0 | freesound.org/people/Benboncan/sounds/71823 |
| default_dig_metal | yadronoff | CC BY 3.0 | freesound.org/people/yadronoff/sounds/320397 |
| default_dug_metal | Iwan Gabovitch (qubodup) | CC0 | opengameart.org/users/qubodup |
| default_place_node_metal | Ogrebane | CC0 | opengameart.org/content/wood-and-metal-sound-effects-volume-2 |
| default_tool_breaks | HerbertBoland | CC BY 3.0 | freesound.org/people/HerbertBoland/sounds/33206 |
| default_break_glass | cmusounddesign, Tomlija, lsprice | CC BY 3.0 | freesound.org sounds 71947, 97669, 88808 |
| default_ice_dig | dheming | CC BY 3.0 | freesound.org |
| default_ice_dug | Angel_Perez_Grandi | CC BY 3.0 | freesound.org |
| default_furnace_active | iankath | CC0 | freesound.org |
| default_chest_open, default_chest_close | Sevin7, Yoyodaman234 (CC0), Percy Duke, kingsamas, bulbastre (CC BY 3.0), mixed by sofar | CC BY 3.0 | freesound.org sounds 269722, 183541, 23448, 135576, 126887 |
| player_damage | sonictechtonic | CC BY 3.0 | freesound.org/people/sonictechtonic/sounds/241872 |
| doors_door_open | CGEffex, changed by BlockMen | CC BY 3.0 | freesound.org |
| doors_door_close | bennstir | CC BY 3.0 | freesound.org |
| doors_steel_door_open, doors_steel_door_close | HazMatt | CC BY 3.0 | freesound.org/people/HazMattt/sounds/187283 |
| fire_fire, fire_large | Dynamicell | CC BY 3.0 | freesound.org/people/Dynamicell/sounds/17548 |
| fire_flint_and_steel | Benboncan | CC BY 3.0 | freesound.org/people/Benboncan/sounds/66457 |
| env_sounds_water | Yuval | CC0 | freesound.org/people/Yuval/sounds/197023 |
| env_sounds_lava | Halion | CC0 | freesound.org/people/Halion/sounds/17785 |
| tnt_explode | steveygos93 | CC0 | freesound.org/s/80401 |
| tnt_ignite | theneedle.tv | CC0 | freesound.org/s/316682 |

From *Yo Frankie!* by the Apricot project of the Blender Foundation (CC BY 3.0, yofrankie.org), as shipped with Cube 2: watersplash2, amb_waterdrip_2.

From the samples of Sonic Pi (all CC0): perc_bell (AlaskaRobotics); perc_swoosh, perc_swash, perc_impact1, perc_snap, perc_snap2, perc_bell2, ambi_swoosh, ambi_dark_woosh, drum_cymbal_soft, drum_splash_soft, misc_crow.

## Instruments

*MuseScore General* by S. Christian Collins (2018 to 2021), an adaptation of *FluidR3* by Frank Wen (2000 to 2002, 2008), with work by Michael Cowgill, MIT license. The game contains music played with it, not the sound font.
