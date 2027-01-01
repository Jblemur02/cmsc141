# Sounds

Every sound of the game is one asset in the sound book, named by its id in `Source/AfterbellRules/Private/Sound.cpp`.

| Where it comes from | What |
|---|---|
| `Tools/Sound/blows.py` | Swings, blows, movement, bows, guns, doors, elements, bells: real recordings, each with its takes |
| `Tools/Sound/deeds.py` | Great blows, kills out of the dark, arrows and what they do, spirit arts, camps: built the same way |
| `Tools/Sound/recipes.py` | Feet, hooves, echoes, pages, news: layers cut out of real recordings, filtered, given weight and a room. Breath, whistles and the calls of animals: a modelled throat, mouth and lips |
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

## Blows and everything around them

One good recording, hardly touched, beats five layers. A second layer is there only where weight is missing: a low thud under a heavy blow, a body under the edge that cuts it. The band from 3 to 6 kHz is held down wherever steel rings, because that is what tires an ear. The ring of a parry comes from an anvil, its edge from two real blades.

What is heard often has several takes: `swing_light`, `swing_light_b`, `swing_light_c` and so on. The rules always name the first. `Vary` in `Sound.cpp` chooses the take at the moment of playing: none of the newest takes (half of all, four at most) comes back, and pitch moves by three percent at most. To add a take, add it to the list in `blows.py` or `deeds.py` and raise the number in `MoreTakes` in `Sound.cpp`.

`blow_<number>` in `Tools/Sound/Source` holds the pieces of one recording that are used, one after the other. `CUTS` in `blows.py` has their lengths.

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
| blow_269327 | swing_light, volley, dodged and 4 more: swoosh42.wav | kwahmah_02 | CC BY 3.0 | freesound.org/s/269327 |
| blow_395339 | swing_light, pincer, volley and 1 more: Woosh 4 | ihitokage | CC0 | freesound.org/s/395339 |
| blow_269313 | riposte, volley, great_out and 1 more: swoosh15.wav | kwahmah_02 | CC BY 3.0 | freesound.org/s/269313 |
| blow_216675 | swing_light, volley, hook and 5 more: Stick-Swoosh Whoosh | Hitrison | CC BY 3.0 | freesound.org/s/216675 |
| blow_422505 | volley, string_loose: Swinging staff whoosh (strong) 09.wav | Nightflame | CC BY 3.0 | freesound.org/s/422505 |
| blow_422507 | swing_light, volley, string_loose and 2 more: Swinging staff whoosh (strong) 07.wav | Nightflame | CC BY 3.0 | freesound.org/s/422507 |
| blow_422512 | toss: Swinging staff whoosh (strong) 10.wav | Nightflame | CC BY 3.0 | freesound.org/s/422512 |
| blow_395265 | swing_light: Sword Movement Single 2 | deleted_user_6479820 | CC0 | freesound.org/s/395265 |
| blow_60030 | swing_heavy, swing_huge, kick and 2 more: Swosh / Whoosh / Air Cut | qubodup | CC0 | freesound.org/s/60030 |
| blow_60023 | swing_light, swing_heavy, kick and 2 more: swosh windy 36.flac | qubodup | CC0 | freesound.org/s/60023 |
| blow_60029 | swing_light, swing_heavy, dodged and 2 more: swosh-42.flac | qubodup | CC0 | freesound.org/s/60029 |
| blow_420670 | swing_heavy, dash, hit_wind: Strong Melee Swing | SypherZent | CC0 | freesound.org/s/420670 |
| blow_60016 | swing_light, swing_heavy, dodged: windy movement 29 | qubodup | CC0 | freesound.org/s/60016 |
| blow_60027 | swing_heavy, swing_huge, whirl: Slow Swosh 40 | qubodup | CC0 | freesound.org/s/60027 |
| blow_60024 | swing_heavy, swing_huge, dash and 2 more: swosh swinging sword 37.flac | qubodup | CC0 | freesound.org/s/60024 |
| blow_380488 | swing_heavy, dash: Sword Swipes | Pinball_Wiz | CC0 | freesound.org/s/380488 |
| blow_14609 | swing_huge, wave, dodge_perfect and 4 more: swosh.aif | man | CC BY 3.0 | freesound.org/s/14609 |
| blow_402243 | swing_huge, wave, gale and 1 more: Simple Swoosh_12.wav | s-cheremisinov | CC0 | freesound.org/s/402243 |
| blow_367182 | swing_huge, awake_wave, soul_taken and 3 more: swing.mp3 | orangesheepdog | CC0 | freesound.org/s/367182 |
| blow_395019 | swing_huge, dodge_perfect, roll_perfect and 5 more: Long, Medium Swish.mp3 | deleted_user_6479820 | CC0 | freesound.org/s/395019 |
| blow_161415 | dash, cloud, sails and 8 more: cape-swoosh | CosmicEmbers | CC BY 3.0 | freesound.org/s/161415 |
| blow_326848 | parry, pincer: Sword_Clash (40).wav | JohnBuhr | CC0 | freesound.org/s/326848 |
| blow_326838 | parry, hit_wire: Sword_Clash (22).wav | JohnBuhr | CC0 | freesound.org/s/326838 |
| blow_326795 | parry: Sword_Clash (46).wav | JohnBuhr | CC0 | freesound.org/s/326795 |
| blow_326841 | parry, weapon_drops: Sword_Clash (2).wav | JohnBuhr | CC0 | freesound.org/s/326841 |
| blow_386120 | parry, block: Anvil - Lokomo A 100 kg - Forging very hot steel 1 time short | ldezem | CC0 | freesound.org/s/386120 |
| blow_386123 | parry, block, guard_break and 5 more: Anvil - Lokomo A 100 kg - Forging extremely hot steel 1 times short | ldezem | CC0 | freesound.org/s/386123 |
| blow_386117 | parry, block, weapon_drops and 2 more: Anvil - Lokomo A 100 kg - Forging hot steel 1 time short | ldezem | CC0 | freesound.org/s/386117 |
| blow_386122 | parry, guard_break, hit_bronze: Anvil - Lokomo A 100 kg - Forging extremely hot steel 1 time | ldezem | CC0 | freesound.org/s/386122 |
| blow_386119 | parry, hit_bronze: Anvil - Lokomo A 100 kg - Forging very hot steel 1 time | ldezem | CC0 | freesound.org/s/386119 |
| blow_164579 | latch, saddle_sit, gasp: Pan impact 6.wav | Adam_N | CC0 | freesound.org/s/164579 |
| blow_164578 | latch, switch, glint_cross and 7 more: Pan impact 7.wav | Adam_N | CC0 | freesound.org/s/164578 |
| blow_164573 | great_shield_in, guard_break_great, glint_cross and 7 more: Pan impact 4.wav | Adam_N | CC0 | freesound.org/s/164573 |
| blow_164220 | block, guard_break, great_shield_in and 3 more: Thud_metallic_1.wav | Adam_N | CC0 | freesound.org/s/164220 |
| blow_164219 | parry, block, switch and 3 more: Thud_metallic_2.wav | Adam_N | CC0 | freesound.org/s/164219 |
| blow_234579 | guard_break, expose: Wooden Spoon Hit Pan Filled With Water 6.wav | riddzy | CC BY 3.0 | freesound.org/s/234579 |
| blow_344131 | hit_steel: Sword Slice | TheBuilder15 | CC BY 3.0 | freesound.org/s/344131 |
| blow_184422 | riposte, great_sword_in, great_swords_in and 1 more: Sword Slash Attack | qubodup | CC BY 3.0 | freesound.org/s/184422 |
| blow_394338 | swap, cue_draw, art_dusk: Drawing a sword | Denys | CC0 | freesound.org/s/394338 |
| blow_387957 | swap, unblockable, cue_scrape and 5 more: Metal sound 9 (knife unsheathed) | giddster | CC0 | freesound.org/s/387957 |
| blow_387197 | glint, arrow_cut, hit_steel and 1 more: metal slide zing | Eelke | CC BY 3.0 | freesound.org/s/387197 |
| blow_211190 | hit_wire: Knife-Unsheath.mp3 | Tiger_v15 | CC BY 3.0 | freesound.org/s/211190 |
| blow_172626 | riposte, great_sword_in, great_swords_in and 4 more: RippingCloth8.wav | FrogPrince79 | CC0 | freesound.org/s/172626 |
| blow_172629 | great_knives_in, great_swords_in, great_rapier_in and 5 more: RippingCloth5.wav | FrogPrince79 | CC0 | freesound.org/s/172629 |
| blow_172622 | bind, great_knives_in, great_fans_in and 6 more: RippingCloth4.wav | FrogPrince79 | CC0 | freesound.org/s/172622 |
| blow_172627 | riposte, great_glaive_in, bodies under a cut: RippingCloth7.wav | FrogPrince79 | CC0 | freesound.org/s/172627 |
| blow_172625 | kill, great_through, slay_drag and 1 more: RippingCloth1.wav | FrogPrince79 | CC0 | freesound.org/s/172625 |
| blow_211701 | bodies under a cut: Cutting_cabbage.mp3 | Taira Komori | CC BY 3.0 | freesound.org/s/211701 |
| blow_411743 | riposte, takedown, great_knives_in and 8 more: Knife Stab.wav | neilsher | CC0 | freesound.org/s/411743 |
| blow_204026 | hit_sap: Impacts_Splatter_Pineapple_001.wav | duckduckpony | CC BY 3.0 | freesound.org/s/204026 |
| blow_101733 | riposte, takedown, great_sword_in and 23 more: chopping_meat.wav | helenacm | CC0 | freesound.org/s/101733 |
| blow_148972 | hit_sap: Squelch_4.wav | Adam_N | CC0 | freesound.org/s/148972 |
| blow_269483 | great_spear_in, great_out, slay_thrust and 3 more: Chop Hard and Withdraw | editor_adp | CC0 | freesound.org/s/269483 |
| blow_403642 | arrow_head, arrow_blunt, hit_coral and 1 more: Wood_Bones_Break_Quick_Dry - 04.wav | LamaMakesMusic | CC0 | freesound.org/s/403642 |
| blow_403643 | great_staff_in, hit_coral: Wood_Bones_Break_Quick_Dry - 03.wav | LamaMakesMusic | CC0 | freesound.org/s/403643 |
| blow_403645 | great_shield_in, great_fists_in, slay_shaft and 4 more: Wood_Bones_Break_Quick_Dry - 01.wav | LamaMakesMusic | CC0 | freesound.org/s/403645 |
| blow_403646 | guard_break, expose, great_glaive_in and 6 more: Wood_Bones_Break_Slow_Juicy - 02.ogg | LamaMakesMusic | CC0 | freesound.org/s/403646 |
| blow_348243 | riposte, takedown, hurt and 14 more: PUNCH-BOXING-02.wav | newagesoup | CC0 | freesound.org/s/348243 |
| blow_348244 | takedown, hurt, kick and 11 more: PUNCH-BOXING-01.wav | newagesoup | CC0 | freesound.org/s/348244 |
| blow_209627 | hurt, string_loose, great_swords_in and 7 more: Kung Fu punch 4 | peridactyloptrix | CC0 | freesound.org/s/209627 |
| blow_210897 | hurt, great_fists_in, slay_both and 3 more: Kung Fu punch 5 | peridactyloptrix | CC0 | freesound.org/s/210897 |
| blow_209490 | hurt, kick, bodies under a blow: Kung Fu punch 3 | peridactyloptrix | CC0 | freesound.org/s/209490 |
| blow_209393 | kick: Kung Fu punch 2 | peridactyloptrix | CC0 | freesound.org/s/209393 |
| blow_423106 | guard_break, hurt, great_sword_in and 17 more: Guns & Explosions Album - Bullet Impact 21.wav | OGsoundFX | CC BY 3.0 | freesound.org/s/423106 |
| blow_395361 | guard_break, hurt, pincer and 9 more: Hit 1 | ihitokage | CC0 | freesound.org/s/395361 |
| blow_349193 | vault, grab, slay_throat and 3 more: Whack | Natty23 | CC BY 3.0 | freesound.org/s/349193 |
| blow_345440 | block, guard_break, land_hard and 10 more: Thud_01 | Artmasterrich | CC0 | freesound.org/s/345440 |
| blow_187136 | takedown, kill, fall_back and 3 more: BodyFall.wav | 000600 | CC0 | freesound.org/s/187136 |
| blow_346692 | takedown, kill, land_hard and 11 more: Body fall_04.wav | Adam_N | CC0 | freesound.org/s/346692 |
| blow_346693 | kill, land, mount and 6 more: Body fall_03.wav | Adam_N | CC0 | freesound.org/s/346693 |
| blow_346694 | takedown, kill, down and 8 more: Body fall_02.wav | Adam_N | CC0 | freesound.org/s/346694 |
| blow_346695 | kill, land, roll_perfect and 5 more: Body fall_01.wav | Adam_N | CC0 | freesound.org/s/346695 |
| blow_412125 | fall_back, slay_thrust, hit_wax: Grassy thud | Coolshows101sound | CC BY 3.0 | freesound.org/s/412125 |
| blow_172507 | kill, boss_down, ground and 6 more: bodyslam_into_wall.aiff | nothayama | CC BY 3.0 | freesound.org/s/172507 |
| blow_256857 | kill, break, deepknock and 2 more: Punching a Door | Kodack | CC0 | freesound.org/s/256857 |
| blow_93959 | ground, land, grind and 25 more: Concrete block hitting the ground.flac | CGEffex | CC BY 3.0 | freesound.org/s/93959 |
| blow_396429 | takedown, hurt, kill and 32 more: ClothingEquip.mp3 | SoundEffEcks | CC0 | freesound.org/s/396429 |
| blow_321810 | hurt, swap, land and 14 more: Blocking Arm With Hand | mmasonghi | CC0 | freesound.org/s/321810 |
| blow_244976 | sails, burning_man: Wing Flap (Flag Flapping) 4a | ani_music | CC0 | freesound.org/s/244976 |
| blow_244979 | jump, sails, burning_man: Wing Flap (Flag Flapping) 1a | ani_music | CC0 | freesound.org/s/244979 |
| blow_218997 | kill, land_hard, great_sword_in and 16 more: MedievalArmyRunningLoop.mp3 | Yap_Audio_Production | CC BY 3.0 | freesound.org/s/218997 |
| blow_169547 | vault, grab, slide and 16 more: Gravel climbing | jorickhoofd | CC BY 3.0 | freesound.org/s/169547 |
| blow_145034 | grip_low, mount, string_pull and 19 more: Effect-LeatherSqueak-001.wav | D W | CC BY 3.0 | freesound.org/s/145034 |
| blow_145032 | string_pull, mix_ice, bow_tremble and 2 more: Effect-LeatherSqueak-003.wav | D W | CC BY 3.0 | freesound.org/s/145032 |
| blow_394178 | string_loose, string_deep, great_bow_in and 5 more: Longbow Release 1.wav | saturdaysoundguy | CC0 | freesound.org/s/394178 |
| blow_394185 | string_loose, string_deep, bow_clean and 2 more: Arrow Loose.wav | saturdaysoundguy | CC0 | freesound.org/s/394185 |
| blow_65733 | string_loose: bow01.wav | Erdie | CC BY 3.0 | freesound.org/s/65733 |
| blow_65734 | string_deep, latch: bow02.wav | Erdie | CC BY 3.0 | freesound.org/s/65734 |
| blow_222608 | string_deep: Archers-shooting.wav | copyc4t | CC BY 3.0 | freesound.org/s/222608 |
| blow_394180 | arrowfall, arrow_past, arrow_whistle: Arrow Loose and Flyby | saturdaysoundguy | CC0 | freesound.org/s/394180 |
| blow_394181 | arrowfall, arrow_past: ARCHERY flyby 2.wav | saturdaysoundguy | CC0 | freesound.org/s/394181 |
| blow_387478 | stick, clatter, arrowfall and 5 more: Dart-Thud-1 | CosmicEmbers | CC BY 3.0 | freesound.org/s/387478 |
| blow_387479 | stick, clatter, arrowfall and 5 more: Dart Thud 3 | CosmicEmbers | CC BY 3.0 | freesound.org/s/387479 |
| blow_321129 | stick, arrow_shield: arrow hitting target.wav | dleigh | CC0 | freesound.org/s/321129 |
| blow_46263 | report, musket, thunder and 4 more: Coachgun_Fire2.wav | PhreaKsAccount | CC BY 3.0 | freesound.org/s/46263 |
| blow_423108 | report, musket: Guns & Explosions Album - Autocannon - Shot 1.wav | OGsoundFX | CC BY 3.0 | freesound.org/s/423108 |
| blow_385894 | report, musket: Explosion/Bomb/Cannon SFx | TKhelkar | CC BY 3.0 | freesound.org/s/385894 |
| blow_431822 | musket: Distant shotgun 1.wav | moosegravy | CC0 | freesound.org/s/431822 |
| blow_251759 | boss_down, ground, react and 4 more: BOOMING PUNCHY EXPLOSION - close, big SCHOEPS MK41.wav | misosound | CC0 | freesound.org/s/251759 |
| blow_426164 | ground, report, thunder and 11 more: M224 Mortar Impact Medium Distance 01 | Nanashi | CC BY 3.0 | freesound.org/s/426164 |
| blow_411789 | bolt, camp_cage, hull_bump: Door, Wooden, Close, A (H6 MS).wav | InspectorJ | CC BY 3.0 | freesound.org/s/411789 |
| blow_402465 | bolt: Door Open Close Heavy Wooden Hard Loud Creak Seal Theatre | LampEight | CC0 | freesound.org/s/402465 |
| blow_256842 | bolt_seat, bolt, camp_cage: Squeaking Bolt 1.wav | temawas | CC BY 3.0 | freesound.org/s/256842 |
| blow_339369 | gates, camp_beasts: big-gate-close.wav | newagesoup | CC BY 3.0 | freesound.org/s/339369 |
| blow_401041 | gates, camp_beasts: GateShutThumps.wav | eardeer | CC0 | freesound.org/s/401041 |
| blow_153362 | break, cage, body_wall and 1 more: 020_emergency_gate_closing.wav | Lau7 | CC0 | freesound.org/s/153362 |
| blow_386172 | hook, cage: Chain pulley 750kg - Pulled up 1 short | ldezem | CC0 | freesound.org/s/386172 |
| blow_395042 | winch, cross_winch: Turn crank_Old_Metal_Machine_Loop.wav | AslakHostaker | CC0 | freesound.org/s/395042 |
| blow_319996 | winding, winch, gates and 3 more: Ratchet.wav | KenRT | CC0 | freesound.org/s/319996 |
| blow_273466 | gates, afloat, camp_cage: Big door creak.wav | jemburyturner | CC0 | freesound.org/s/273466 |
| blow_138320 | ready, switch, skill_use and 1 more: Wooden_Door_Closing_with_MetalLatch.wav | Tdude9000 | CC BY 3.0 | freesound.org/s/138320 |
| blow_391951 | owed, hit_coin: coins dropped on wood | ssierra1202 | CC0 | freesound.org/s/391951 |
| blow_211246 | hit_paper: PageRustle | Tomoyo Ichijouji | CC0 | freesound.org/s/211246 |
| blow_426815 | great_fans_in, hit_paper: paper_rustle_2.wav | StarTowerStudio | CC0 | freesound.org/s/426815 |
| blow_31166 | break, great_staff_in, camp_logs and 5 more: woodchop.mp3 | skinhat | CC BY 3.0 | freesound.org/s/31166 |
| blow_31167 | great_oar_in, slay_shaft, camp_boom and 5 more: woodchop2.mp3 | skinhat | CC BY 3.0 | freesound.org/s/31167 |
| blow_420878 | latch, arrow_blunt, hit_wood: Digging, Ice, Hammer, A.wav | InspectorJ | CC BY 3.0 | freesound.org/s/420878 |
| blow_420876 | ice_crack, ice_chip, hit_ice: Digging, Ice, Hammer, C.wav | InspectorJ | CC BY 3.0 | freesound.org/s/420876 |
| blow_183450 | thicket, root_creak, hit_reed: Wood Crack 5 | corkscr3w | CC0 | freesound.org/s/183450 |
| blow_183453 | break, hit_reed: Wood Crack 1 | corkscr3w | CC0 | freesound.org/s/183453 |
| blow_109359 | break, rootfall, arrow_cut and 2 more: wood breaking.aiff | SoundCollectah | CC0 | freesound.org/s/109359 |
| blow_354099 | break, rootfall, thicket and 2 more: pile of boughs and branches breaks, close up, H6.wav | Bini_trns | CC0 | freesound.org/s/354099 |
| blow_415289 | break, thicket, hit_reed: Stick breaking.m4a | TheScarlettWitch89 | CC BY 3.0 | freesound.org/s/415289 |
| blow_177045 | latch, bolt_seat, stick and 10 more: Log Split | Veridiansunrise | CC0 | freesound.org/s/177045 |
| blow_178593 | guard_break, break, great_oar_in and 5 more: Breaking wooden plank | jorickhoofd | CC BY 3.0 | freesound.org/s/178593 |
| blow_257650 | break, rootfall, cross_spar and 1 more: Tree stump breaks and falls.wav | speedygonzo | CC BY 3.0 | freesound.org/s/257650 |
| blow_164472 | thicket, call_wood, root_creak: Crack of branch 3.wav | Adam_N | CC0 | freesound.org/s/164472 |
| blow_258042 | break, rootfall, cage and 7 more: Falling logs 01 | Jagadamba | CC BY 3.0 | freesound.org/s/258042 |
| blow_238764 | boss_down, ground, crumble and 16 more: Work indoor demolition:destruction impact cement:concrete, 1m perspective, falling remains of wall, Hammer, stereo XY.wav | gaby7129 | CC BY 3.0 | freesound.org/s/238764 |
| blow_369981 | ground, clack, crumble and 7 more: Stone dropping to ground_northern87 | northern87 | CC0 | freesound.org/s/369981 |
| blow_390858 | grind, plate, crack and 7 more: RockScrape03.wav | nickyg11p | CC0 | freesound.org/s/390858 |
| blow_381155 | crumble, mix_earth, art_salt and 2 more: Rock drop.wav | 16coreyn | CC0 | freesound.org/s/381155 |
| blow_426205 | crack, frost, freeze and 9 more: Chipping large Ice Block 1.wav | kev_durr | CC BY 3.0 | freesound.org/s/426205 |
| blow_426204 | frost, ice_crack, call_frost and 3 more: Chipping Large Ice Block 2.wav | kev_durr | CC BY 3.0 | freesound.org/s/426204 |
| blow_420877 | freeze, ice_crack, freeze_solid and 4 more: Digging, Ice, Hammer, B.wav | InspectorJ | CC BY 3.0 | freesound.org/s/420877 |
| blow_342546 | frost, freeze, ice_crack and 6 more: Ice cracking | timbreknight | CC0 | freesound.org/s/342546 |
| blow_177214 | frost, freeze, glasswall and 2 more: Ice Crack 8.wav | ecfike | CC0 | freesound.org/s/177214 |
| blow_145559 | react, hit_glass: Glass Break 02.wav | Black Snow | CC BY 3.0 | freesound.org/s/145559 |
| blow_390729 | ice_shatter, hit_glass: Breaking Glass 3.mp3 | FunWithSound | CC BY 3.0 | freesound.org/s/390729 |
| blow_371093 | glasswall, ice_shatter, hit_glass: glass break 2.wav | mccormick_iain | CC0 | freesound.org/s/371093 |
| blow_390708 | react, mix_melt, hit_porcelain: Breaking Glass 18.mp3 | FunWithSound | CC BY 3.0 | freesound.org/s/390708 |
| blow_194684 | ice_shatter, hit_porcelain: BreakingVase02.wav | kingsrow | CC0 | freesound.org/s/194684 |
| blow_214336 | ice_shatter, light_burst, hit_porcelain: Breaking a Vase (remix) | zerolagtime | CC0 | freesound.org/s/214336 |
| blow_267887 | phase, wave, fire and 12 more: Short-Fireball-Woosh.flac | wjl | CC0 | freesound.org/s/267887 |
| blow_426206 | kindle, call_fire, burning_man and 3 more: Torch_Swinging Quickly 1.wav | kev_durr | CC BY 3.0 | freesound.org/s/426206 |
| blow_426208 | wave, cloud, art_shell: Fire Torch_whoosh 1 (medium speed).wav | kev_durr | CC BY 3.0 | freesound.org/s/426208 |
| blow_426209 | fire, mix_blaze: Fire Torch_Whoosh 2(medium speed).wav | kev_durr | CC BY 3.0 | freesound.org/s/426209 |
| blow_386380 | fire, kindle, hit_flint: Torch - Ignite flame bang | ldezem | CC0 | freesound.org/s/386380 |
| blow_223615 | fire: Fireball 1 | CTCollab | CC BY 3.0 | freesound.org/s/223615 |
| blow_423811 | kindle, call_fire, arrow_fire: Match strike 03 | scalywhale | CC0 | freesound.org/s/423811 |
| blow_256642 | arc, fire, kindle and 6 more: Fire Crackle.wav | JomelleJager | CC BY 3.0 | freesound.org/s/256642 |
| blow_9508 | splash, afloat, flood and 7 more: SPLASH.wav | petenice | CC0 | freesound.org/s/9508 |
| blow_110393 | splash, wake, call_water and 7 more: water_splash.wav | soundscalpel.com | CC BY 3.0 | freesound.org/s/110393 |
| blow_398032 | splash, ice_gone, wake and 8 more: Splash | swordofkings128 | CC0 | freesound.org/s/398032 |
| blow_62026 | splash, oar, hull_step and 1 more: Splash rock.wav | LukeIRL | CC BY 3.0 | freesound.org/s/62026 |
| blow_417752 | flood, cross_ship_water: Water splash, emptying a bucket 6 | wormer2 | CC0 | freesound.org/s/417752 |
| blow_167369 | flood, surge, awake_breath and 3 more: 20121014_surf_single_splash.wav | dobroide | CC BY 3.0 | freesound.org/s/167369 |
| blow_368470 | gale, gale_burst, cross_breath and 1 more: wind_mixdown.mp3 | gpugh | CC0 | freesound.org/s/368470 |
| blow_146932 | gust: Wind Gust | crashoverride61088 | CC0 | freesound.org/s/146932 |
| blow_244693 | thunder, storm: TEPC_THUNDERCLAP_v1_14082014.mp3 | pabloepc | CC0 | freesound.org/s/244693 |
| blow_242018 | thunder, storm, cross_fall: Thunder Medium (chill) | Samulis | CC0 | freesound.org/s/242018 |
| blow_19487 | thunder, arc: JacobsLadderSingle2.flac | Halleck | CC BY 3.0 | freesound.org/s/19487 |
| blow_396240 | arc, call_lightning: Welding_Electric Sparks.wav | weaveofkev | CC0 | freesound.org/s/396240 |
| blow_234782 | fades, mix_steam, mix_melt and 3 more: Steam/hiss | wubitog | CC0 | freesound.org/s/234782 |
| blow_365035 | phase: Gong Mongolian temple | Vortichez | CC0 | freesound.org/s/365035 |
| blow_434214 | phase, down, toll and 1 more: Deep Gong | TMPZ_1 | CC BY 3.0 | freesound.org/s/434214 |
| blow_76405 | toll: Old Church Bell.wav | dsp9000 | CC0 | freesound.org/s/76405 |
| blow_121800 | boss_down, toll, awake_breath and 2 more: gong.WAV | BOSS MUSIC | CC0 | freesound.org/s/121800 |
| blow_411487 | bell, cue_lowbell, skill_run and 4 more: singing bowl - single strike 5 | s-light | CC0 | freesound.org/s/411487 |
| blow_202003 | dodge_perfect, roll_perfect, shrine and 14 more: singing bowl hit 3.wav | ryancacophony | CC0 | freesound.org/s/202003 |
| blow_240934 | call_light, awake_wave: NEPTUN-Solo-07 Tibetan Singing Bowl | the_very_Real_Horst | CC0 | freesound.org/s/240934 |
| blow_383192 | alarm, call_art, art_chime and 1 more: Church Bell | Ittaisha | CC0 | freesound.org/s/383192 |
| blow_59239 | hit_bronze: gong.mp3 | Roger | CC BY 3.0 | freesound.org/s/59239 |
| blow_362196 | horn, cross_horn: horn_tone_F#3.wav | TaranP | CC BY 3.0 | freesound.org/s/362196 |
| blow_362187 | unblockable, horn, art_sun and 2 more: horn_tone_G3.wav | TaranP | CC BY 3.0 | freesound.org/s/362187 |
| blow_13344 | camp_drum: bassdrum07.wav | schluppipuppie | CC BY 3.0 | freesound.org/s/13344 |
| blow_373918 | camp_drum: Timpani - F3 (Timpani5_Hit_v3_rr1_Sum.wav) | Samulis | CC0 | freesound.org/s/373918 |
| blow_344407 | slay_throat: Male Gasp 1.wav | jawbutch | CC0 | freesound.org/s/344407 |
| blow_65620 | slay_thrust: Inhale_10115a.wav | otherthings | CC0 | freesound.org/s/65620 |
| blow_65619 | cue_inhale, saddle_sit, skill_run and 11 more: Exhale_10115a.wav | otherthings | CC0 | freesound.org/s/65619 |
| blow_340985 | blow, art_grave: Exhale | SoundsAreGr8 | CC0 | freesound.org/s/340985 |
| blow_270386 | unblockable, guard_break_great, slay_giant: Dragon_Growl_00.wav | LittleRobotSoundFactory | CC BY 3.0 | freesound.org/s/270386 |
| blow_395921 | camp_beasts: Very angry dog | locontrario23 | CC0 | freesound.org/s/395921 |
| blow_427871 | camp_beasts: Aggressive Dog.WAV | larebl | CC0 | freesound.org/s/427871 |
| blow_414213 | great_step: gasp.wav | iokera | CC0 | freesound.org/s/414213 |
| blow_31356 | great_step, gasp_ear: gasp01.wav | FreqMan | CC BY 3.0 | freesound.org/s/31356 |
| blow_31359 | gasp, slay_pull: gasp04.wav | FreqMan | CC BY 3.0 | freesound.org/s/31359 |
| blow_251225 | breath_hold: nose-breathing.aif | Simsym23 | CC0 | freesound.org/s/251225 |
| blow_372237 | breath_gasp: Sleeping_exhale_01.wav | orginaljun | CC BY 3.0 | freesound.org/s/372237 |
| blow_235255 | slay_sleeper: Snoring_Soft.wav | jaredpass24 | CC0 | freesound.org/s/235255 |
| blow_402645 | camp_art: Warcry Yarghh! - British Male | theuncertainman | CC BY 3.0 | freesound.org/s/402645 |
| blow_140725 | art_star, arrow_whistle: whistlingrocket_3.wav | j1987 | CC0 | freesound.org/s/140725 |
| blow_77936 | arrow_rope: Ropeswoosh 1.wav | Benboncan | CC BY 3.0 | freesound.org/s/77936 |
| blow_77937 | arrow_rope: Ropeswoosh 2.wav | Benboncan | CC BY 3.0 | freesound.org/s/77937 |
| blow_252241 | slay_throat, slay_shaft, slay_choke: real choking cough2.wav | Reitanna | CC0 | freesound.org/s/252241 |
| blow_378337 | last_fall, slay_both, arrow_helmet: 13FMikovaA_helma bunda.wav | 13FPanska_Mikova_Adela | CC0 | freesound.org/s/378337 |
| blow_316682 | camp_fuse: sparkler_fuse_nm.wav | theneedle.tv | CC0 | freesound.org/s/316682 |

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
