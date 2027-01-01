# AFTERBELL   /   COMPLETE UNREAL ENGINE 5 PROMPT

## 01   Afterbell

![Reference 1](art/01-Rain.jpg)

Claude Opus 5.6, expand the existing Afterbell project into a single-player open-world action RPG in Unreal Engine 5. Start with the game I played. Implement, package and test the changes.

### The first minute
On a tiled roof above Crownreach, Ren sees his little sister aboard the ferry for the dead. She died seven years ago. Tonight she looks older. As the boat pulls away, she calls, “Ren, why are you on that side?” Give control back as the bell fades. The player can follow the ferry, whistle for a horse in the street below or slip past a patrol to rob the armory.

### A single brief for the project
Inspect the build, engine, source, controls, maps and save format first. Preserve the working game and back up saves. This brief supersedes earlier versions. If only these files are present, start a new UE5 project and identify it as a reconstruction. If the playable project uses another engine, preserve that build and port into a separate UE5 project.

### World scale
Build 12 regions, 24 bosses, 150 weapons (24 trophies), six mounts, eight elements and 1,200 skill nodes. Add 48 fortified outposts, 20 armor sets (12 of the regions, 8 of the old schools) and roaming enemies. Target 60 km² of playable land. Use the routes and regional targets on page 44. Keep the original 600 node IDs and all progress.

### The visual standard
The player’s image above sets lighting, depth, materials and mood. All other images guide movement, characters or atmosphere. Build navigable 3D spaces with original models and sounds. Keep the medieval ferry world throughout. Deliver native Windows play and optional browser access via Pixel Streaming.

## 02   From street to skyline

![Reference 2](art/02-Crownreach.jpg)

A tower seen from the market should be reachable from that street. Show the route through a row of stalls, over sloped roofs, up the bell frame and across to the next district.

### Make the city playable
Use the first image for materials, scale and sightlines. Offer three routes to the docks. Follow the market street, vault over awnings along the canal, or climb the bell tower and leap across rooftops. Each route has its own encounter and discovery. Connect alleys, courtyards, interiors, bridges and roofs. Keep streets populated with residents, animals, patrols and wandering spirits.

### Parkour from the first minute
Preserve momentum through sprinting, vaults, slides, jumps, wall kicks and landing rolls. Let Ren catch a ledge, shimmy, pull up, drop or leap backward. Detect reachable stonework, beams, balconies and rough cliff faces from geometry. Use hand and foot placement, a short jump buffer, grace at edges and a visible grip meter. Allow safe rests on ledges. Sprint freely outside combat.

### Earn the sky
Wall running is an early Stride investment. After two distinct boss victories, Thread Step can grant one directional air dash per jump. After six, unlock the option to buy Cloud Walk for three seconds of powered flight after a dash. Reset on solid ground. Reward new shortcuts to old locations. Give every main objective a ground route so any build can finish.

### Make movement believable
Match stride length to ground speed. Ren leans into a climb, shifts his hips over a parapet and bends his knees on landing. Use separate motions for waist-high vaults and chest-high climbs. Test glancing contacts and low ceilings. Keep the next handhold visible. A failed grab should offer a lower catch where geometry permits. Use the image for distance and vertical routes. The rain reference still governs the finish.

## 03   Camera and swordplay

![Reference 3](art/03-Fighters.jpg)

Keep Ren’s split scarf, ink ring, woven tunic and broken-in boots. Wet cloth darkens and drags. The Bellkeeper wears a smooth mask and suspended bronze halo. Use this sheet for proportions and costume.

### A camera that follows intent
Use Lords of the Fallen (2023) as the movement reference. Start with a smooth, freely orbiting chase camera 4.2 m back, a 1.5 m pivot and 62° vertical field of view. These are tuning values. Widen by 6° at speed, look slightly ahead on jumps and show the next handhold while climbing. Preserve manual input. Sweep a sphere against walls, pull inward quickly and ease back out. Avoid forced recentering during precision jumps.

### Lock onto a threat
Favor visible enemies near screen center. Let the player cycle or release the target. Keep both characters and the striking limb in view, widen for giants, damp vertical movement on stairs and maintain facing through short occlusions. Break lock after sustained loss of sight. Include adjustable sensitivity, shake, motion blur and field of view.

### Make a short exchange satisfying
Use Phantom Blade Zero for the flow of fast martial exchanges and Bleach for the tension of a spiritual awakening. Keep the world, cast, moves, art and sound original. Chain three light cuts. Branch into a heavy, cancel light recovery into defense and commit during heavy follow-through. Use footwork, planted pivots and weapon-specific reach. Sweep hit volumes through active frames. Each hit window can damage a given target once.

### Impact and recovery
Buffer inputs for 120 ms. Start with a 150 ms parry window and 180 ms dodge invulnerability. Hold guard to block. At zero guard stagger for 0.7 seconds, then restore half. Perfect parries restore guard and one of three charges. Stop tracking just before impact. Start with 55 ms parry hit stop, restrained sparks and a steel note. Signal unblockable hits through posture, shape and sound. Keep timing independent of frame rate.

## 04   The stolen halo

![Reference 4](art/04-Halo.jpg)

The Bellkeeper’s halo now floats behind Ren. Across the flooded yard, the Regent lifts six swords. Let the player unleash the very sweep they survived at the ferry.

### A trophy you can wield
Every first boss kill permanently awards its weapon and its signature transformation. Present a safe place to try it immediately. Equip two weapons, swap between attacks and change loadouts at shrines. Each weapon needs a distinct silhouette, idle stance, attack rhythm, reach, impact sound and heavy finisher. Transformations must change the moveset and tactical decisions.

### Base technique and awakening
Start with Refrain, a narrow sword. A perfect parry stores a cut. Spend one charge to dash to a free flank while a cyan echo strikes from your old position. Both attacks land together about 300 ms later. Cancel without cost if blocked. All weapons can perform this pincer. At three charges, awaken the active weapon for eight seconds instead. Refrain’s Second Voice repeats each completed light finisher with one echo. Prevent recursive echoes and end awakening on weapon swap.

### Mastery through play
Give each trophy three mastery challenges. Defeat five foes with its unique heavy, counter an elite with it, then complete a weapon-specific trial. Award an alternate finisher, a longer transformation and a choice of two final modifiers. For the glaive, choose a wider ground wave or a small guard refund on a clean sweep. Keep progress through death and unequipping.

### A lesson in two fights
At the ferry, the Bellkeeper’s raised elbow cues two diagonal cuts. Two taps warn of a thrust. A low bell and expanding ring signal the sweep. At half health the halo cracks and the last cut repeats after 0.6 seconds. At the drowned harbor, use the stolen sweep to stagger the Regent’s lower arms. Ordinary parries must work here too.

## 05   A horse at the gate

![Reference 5](art/05-Riding.jpg)

Grant Sable, a black horse, to every new and existing player immediately. Display “Press V to call Sable” on the first accessible street. No payment, quest or boss kill is required.

### Call, ride and dismount
Tap V to whistle. Sable approaches within three seconds from safe ground. Tap V beside the horse to mount, or while riding to dismount. Hold V to choose an owned mount or dismiss it. On rooftops, mark the nearest street pickup. Prevent duplicate summons. Show a clear reason and the nearest usable spot when blocked indoors, in deep water or in a boss arena.

### Make long trips faster
WASD steers, Shift gallops, Space jumps low obstacles, and Ctrl brakes. Aim for a sustained road speed at least twice Ren’s sprint. Let players ride through gates, across bridges and between regions. Slow naturally in crowded markets. Widen the view slightly, damp hoof motion and ease through turns. Keep the horizon steady and the road ahead visible.

### Each mount has a purpose
Sable is fastest on roads. In Cedar Vale rescue Bracken, a stag that clears fallen trees and lands on narrow trails. Restore Drowned Harbor’s beacon to earn Rill, a silver wolf that runs across marked shallows and mud without slowing.

### Make the rider feel connected
Use rigged bodies, proper rein contact and distinct walk, trot, canter, gallop, jump and landing cycles. Match footfalls to ground speed. R lets Ren interact with a nearby quest giver. Allow passing light attacks and a running dismount into a sword cut. At a boss entrance, put Ren on safe ground and return his mount outside afterward.

### Patrols and mounts
Patrols can hear a gallop before they see the rider. Let Ren stop behind cover and leave the horse outside a camp. A dismissed mount cannot expose the player. Whistling within earshot draws attention. A safe recall stays available if a mount falls behind.

## 06   Elemental swordplay

![Reference 6](art/06-Lightning.jpg)

Ren starts with Lightning equipped, even at zero points or echo charges. Tap T to cast. Hold T for an eight-sector wheel with time slowdown, names, cooldowns and unlock hints.

### Power and timing
Each element has its own six-second cooldown. Casting infuses the active weapon for six seconds. Only one infusion persists unless a skill allows more. Powers stay with Ren when he changes weapons. Cap repeated reactions. Use guard damage in place of stun loops against bosses.

### Lightning  /  Storm Needle
Fire a narrow bolt at a visible target or the aim point. It briefly interrupts an ordinary enemy. On a wet target, arc to two nearby enemies in sight, once per enemy. Electrify a bronze switch to raise a gate. A thin flash should reflect in the puddles and fade within a moment. Use the pictured strike as the scale reference.

### Fire  /  Cinder Wake
At the first roadside brazier outside Crownreach, awaken Fire. Swing a burning crescent that scorches enemies over time and lights braziers or burns marked vines. A heavy hit against a burning enemy bursts outward. Keep the effect localized and short.

### Frost  /  Stillwater
At the harbor shrine, learn a cone that slows enemies and freezes a short path over marked water for eight seconds. Signal melting with visible cracks. Return stranded players to shore safely. A heavy hit shatters chilled armor for extra guard damage.

### Wind  /  Hollow Gale
At the Cedar Vale wind chimes, learn a gust that redirects ordinary arrows, pushes light enemies and turns ancient windmills. Cast in the air to extend a jump once per landing. Preserve the separate unlocks for air dashes and flight.

## 07   The second shore

Cross the old aqueduct to discover three new mounts and four new elements. These rewards open shortcuts. Every story destination still has a route on foot.

### Three more companions
Return the herd in the Ochre Expanse for Flint, a dun caravan horse that keeps its pace on sand. Free Slate, a shaggy cliff ram, by fixing the Basalt March quarry lifts. Slate can climb designated switchbacks on loose scree. Heal the grove in the Orchard of Names for Veil, a dusk lynx with soft footfalls. Approaching a guard in full view still raises suspicion.

### Water  /  Floodgate
At the Reed Delta mill, release a low surge that wets enemies, extinguishes fires and floats a stranded raft. Lightning chains from a soaked target. Mastery widens the wave. The alternate cast pulls enemies toward a shallow whirlpool.

### Stone  /  Rampart
At the quarry lift, raise temporary cover on solid ground. Its first impact interrupts an ordinary charge. Keep exits clear and prevent collision traps. Mastery adds durability. The alternate cast sends a narrow fracture along the ground.

### Wood  /  Green Thread
At the Orchard well, bind an ordinary target or pull an overhead root into climbing reach. Fire burns the binding away. Mastery lengthens the snare. The alternate cast raises a low thorn hedge that redirects enemies.

### Light  /  First Dawn
At the Mirror Coast tower, direct light into a puzzle lens or briefly reveal illusions and hidden foes. Using this power exposes Ren in darkness. Mastery extends detection. The alternate cast projects a convincing moving silhouette.

### Mastery across all eight
In the Spirit panel count ten distinct successful encounters using each power for its passive, then a field trial for its alternate cast. Lightning gains a chain target and a charged spear. Fire gains a longer burn and a fire trail. Frost gains longer chill and an ice wall. Wind gains broader deflection and a vortex. Swap unlocked variants at rest. Keep missed shrines accessible.

## 08   Infiltration

![Reference 10](art/10-Outpost.jpg)

The bell rope hangs over a busy yard. A sentry is about to turn. Let the player drop onto him, wait for the shift change or enter through the culvert. All three routes lead to the armory.

### Detection the player can read
Tap Ctrl at walking speed to crouch or stand. Use sight lines, distance, light on Ren, stance, movement, armor noise and cover. Display a directional suspicion arc and distinct sounds for suspicion, investigation, pursuit and search. A lost guard searches Ren’s last known position. Only witnesses or messengers share information.

### Assassinations from the start
Show a contextual prompt only on an unaware hostile within reach. Tap G for a quiet assassination or hold G for a nonlethal knockout. Support rear, ledge, corner and aerial entries. Check landing clearance and give the player a cancel window before commitment. Ordinary guards fall in one valid action. Show partial damage for elites. A boss ambush only opens a brief advantage. Never target civilians or allies.

### Concealment and escape
Let Ren carry a fallen guard to cover, hide in reeds or behind solid screens, throw a stone to distract a sentry and use a roof exit. A witness can call for help. On discovery flow into ordinary sword combat. Breaking sight and relocating can restore stealth.

### The Scout path
Everyone gets basic stealth. Spend points to acquire quieter exits, patrol scouting and Twin Shadow, a timed second takedown. Keep opportunities readable without requiring upgrades. Teach these actions at Lantern Quay during the opening hour.

## 09   Two connected shores

Measure the current build before extending it. Keep the first six regions recognizable. Give the second shore its own settlements, enemies and story consequences.

### 60 km² of playable land
Build two 30 km² shores, totaling about 23.2 square miles. Measure the union of reachable outdoor ground projected onto the map. Exclude inaccessible water, scenery and duplicate floors. Preserve existing playable land if it already exceeds the target. Record unique authored main encounters separately and at least double the baseline. Use 12 multi-stage regional chapters if no baseline exists.

### The first shore
Crownreach splits into two loops. A forest road leads through Cedar Vale to Drowned Harbor. An inland road climbs the Ash Steps. Both reach White Crown. Restore one bell through either local boss in each of those five regions. Raise the aqueduct from below and defeat the Gate Sculptor in the Hanging Court. Ren finds his own name on a passenger list dated seven years ago.

### The crossing
Open the aqueduct to Reed Delta without a menu transition. Follow the caravan through the Ochre Expanse and Basalt March or cross the Orchard to Mirror Coast. Roads link both branches. Restore one bell in each of those five lands by defeating either local boss. The last crossing leads to Stillwater Reach. Every regional chapter includes a human choice, a traversal challenge and a fight with a persistent consequence.

### The last fare
At Stillwater, defeat the Archivist and the Keeper of Fares. Take the ledger home by ferry. The Last Ferryman waits in the Hanging Court. He offers Ren his sister in exchange for the city’s memories. Let Ren return her and see former friends meet as strangers, or leave her aboard and hear those friends tell her story. Retain free roam, previously opened routes, optional bosses and rematches. Preserve completed endings on imported saves. Offer the new shore as an epilogue there.

### Density and navigation
Add at least three authored side quests per region, including the one listed in its directory. Pair each outpost with a reachable settlement or traffic route. Use lookouts, local directions, quest pins, landmark silhouettes, a discovery map and one fast-travel shrine per region. Keep open stretches between landmarks. Test long rides both ways and add a discovery where a route feels empty. Keep roads viable for all mounts and provide ferries or bridges across deep water.

## 10   Enemies beyond the walls

The space between settlements should feel inhabited. A rider who follows boot prints in the rain might find a merchant in trouble or discover a side gate before the assault.

### Roaming threats
Give each region at least three rotating patrol routes and two habitat-based encounters. Send two to five enemies along roads and ridges. Vary scouts, mounted couriers, archers, escorts and patrols carrying muskets. Use packs of hostile creatures in wilderness, wandering spirits near graves and rare named hunters with visible territory clues. Some groups escort supplies or pursue another faction.

### How encounters begin
Simulate distant parties on paths. Materialize them beyond sight and reasonable hearing distance. Never spawn enemies behind a player in a cleared room. Give warnings through distant hoofbeats, birds lifting, bells, fresh tracks or a glimpse of lanterns. Include roadside ambushes, contested caravans and travelers who can be rescued. Guarantee safe rest areas and occasional uninterrupted rides.

### Player choice
Let the player follow, ambush, evade, distract, bargain with eligible travelers or ride past. Patrols pursue only as long as they have evidence and a route. Let a scout carry a warning to a nearby camp. Interrupting that warning matters. Allow lone stragglers to retreat. Wildlife avoids gunfire. Avoid endlessly chaining encounters.

### Persistent changes
Open a road when a garrison falls. Halve hostile road patrol frequency in that outpost’s territory and increase merchant traffic. Creatures and wild spirits remain. Track patrol IDs, objectives and survivors across streamed cells. Avoid duplicating a caravan on reload. A new night can bring different traffic without restoring a defeated garrison.

### Weather, people and sound
Farmers shelter from heavy rain. Lantern keepers light the main streets at dusk. Guards relieve one another and carry light on night patrol. Mud takes tracks which rain slowly erases. Roofs block rain. Let thunder briefly mask footsteps, snow dampen movement and deep water splash. Occlude sounds behind stone walls and keep positional warnings readable with subtitles.

## 11   Forty-eight outposts

Each region lists four guarded sites in order. Give every site an alarm, a commander, named loot and at least three distinct ways in. Every site is occupied on first arrival.

### Four sizes and guaranteed gear
The lookout starts with 8 enemies and a headpiece. The supply camp has 12 and bracers. The checkpoint has 16 and boots. The fortress has 22 and chest armor. Counts include commanders. Each armory contains its regional set piece, silver and upgrade materials. Add a ranged gear cache, a locked commander chest and evidence of a local story. Vary courtyards, terrain and sightlines across all 48 sites.

### Guard behavior
Mix roaming pairs, archers, watchmen, captains, guards with shields and occasional musket troops. Keep defenders around valuable stores. Give runners time to reach a bell. Disabling it stops that signal. One successful alarm calls one finite relief party by road. Soldiers respond to nearby cries and loud shots even with a disabled bell. Display alert state and reinforcements without revealing unseen enemies.

### Robbery or liberation
Scale a wall, enter through a service route or fight at the gate. Steal a key, locate a duplicate or defeat its holder. Let players take the set piece while the captain still lives. The outpost remains occupied after a theft. To liberate it, neutralize the captain, silence the alarm and break the garrison’s will by securing the objective or defeating its defenders. Knockouts and surrender count. No civilian casualties are required.

### What changes after capture
Raise a local banner, reopen one service, mark a safe travel post and show the changed patrol pattern. Save each chest claim independently from liberation. Keep named rewards available if Ren left them behind. On rematch grant ordinary salvage and experience only. If inventory is full, send unique loot to the shrine stash and notify the player.

### First playable example
At Lantern Quay put a paired watch on the lower pier, a rooftop archer, a bell runner, two armory guards, a roaming scout and the captain. Hide a second key aboard a moored boat. Steal the Night Heron hood, leave unseen, return later to liberate the dock and see traders arrive. Test the same layout by force.

## 12   Bows, blades and muskets

Carry two swappable weapon slots and one dedicated ranged slot. Allow a ranged trophy in either compatible slot without equipping a unique item twice. Put a shortbow and practice arrows at the first street shrine.

### Ranged choices
Shortbows draw quickly on foot and horseback. Longbows reward a steady full draw at distance. Crossbows hold aim while moving but require a reload. Throwing knives offer quick close-range follow-ups. A sling can launch a noisy lure or stagger an unarmored foe. Give each family a different aiming posture, recovery, reticle and carry silhouette. Unlock crossbows and throwing weapons in Crownreach.

### Muskets in a martial fantasy world
Introduce the Ash Steps gunsmith through a traveler at Lion Gate. Guarantee one serviceable matchlock in the fortress armory whether stolen or captured. Offer a second route through the smith’s quest. Give soldiers a visible firing stance, a flash, a loud report, a drifting smoke cloud and a vulnerable reload. Let the player evade shots, interrupt a reload or rush a marksman.

### Three distinct models
The Road Carbine is nimble enough for mounted use with a wide moving reticle. The Gate Musket deals high guard damage and trades mobility for steadier aim. The Rain Bell is a rare spirit musket that spends one echo charge for a delayed second impact. Each has one ready shot before a committed reload. Swap or dodge to interrupt, retain an unloaded state and resume safely. No free reload on unequip or save.

### Stealth and ammunition
Quiet hits can defeat unaware standard guards. Armor, intervening cover and elite resistance affect outcomes. Telegraph expected results. A missed arrow or a fallen witness can attract attention. A musket alerts nearby patrols through the sound system, even with stealth armor. Use recoverable arrows, bolts and knives plus purchasable shot. Offer training supplies at shrines. Keep ammo, loot and upgrades entirely in game.

### Aim, reactions and perks
Hold the aim input for an over-shoulder view, then fire or release the draw. Display loaded state and remaining ammunition. Apply travel time, obstruction and impact reactions. Infuse a projectile with the current element, consuming a single effect on impact. Chain lightning once per victim. Add weapon-specific mastery and compatible Reach skills. Include aim sensitivity, left/right shoulder swap, aim assist and reduced flash.

## 13   Gear worth keeping

Equip head, chest, bracers and boots separately. Add two charm slots, a mount saddle and a utility pouch. Show each item’s name, rarity, rank, weight, set, bonuses, source and comparison with the equipped piece.

### Five rarity tiers on every slot
Common has its base function and no rolled perks. Uncommon adds one minor perk. Rare adds a second distinct minor perk. Epic retains both and adds one major perk. Legendary also grants one named effect that changes play. Use labels and symbols as well as color. Every gear slot has its own allowed perks. Never roll a reload perk on boots or mounted speed on a bow.

### Perks follow the piece
Headgear can reveal patrol tracks. Chest armor increases poise or elemental resistance. Bracers reduce draw sway or improve parry recovery. Boots reduce landing noise or increase grip. Charms alter elemental reactions. Saddles improve control or carrying space. Pouches change capacity or item-use speed. Weapon perks affect the equipped family. Compare actual net changes after weight and caps.

### Upgrade any weapon or armor piece
Give every weapon, including Refrain, boss trophies and muskets, and every armor piece ranks +0 to +10. At a smith preview cost, old and new values and appearance. Each rank adds 3% of base weapon damage or armor protection. At +3, +6 and +10 improve visible fittings. Require silver and salvage, with rarer ingots at milestones. Provide renewable materials from patrols, contracts and rematches.

### Promotion and choice
Separate rank from rarity. A smith can raise an item one rarity tier with a seal and a family trial. Preserve rank, perks, appearance, socket choices and mastery. Offer a choice of two eligible new perks. A Legendary Night Heron hood can briefly show a fleeing patrol’s trail. A Legendary Gate Musket can restore guard after a well-timed reload. Neither effect hides the sound of a shot.

### Set bonuses and protection
Use the directory’s two-piece and four-piece bonuses. Light gear favors quiet movement, medium balances protection and stamina, heavy grants poise with louder landings. Show visible plate, cloth and leather changes. Allow cosmetic overrides. Let players lock gear and salvage duplicates. Protect named items, prevent duplicate grants and guarantee recovery at a smith. Keep boss transformations separate from item rarity.

## 14   The river road

Regional directory    /    The four sites award headgear, bracers, boots and chest armor in that order. Each boss grants the listed weapon and its awakening on the first victory.

### 01    Crownreach

Capital rooftops, canals and the ferry gate. Race a courier to find a roof entrance. Return a courier’s seal to open the palace roofs.

Bellkeeper — Dodge the echo sweep. Reward — Toll Glaive. Golden Hour unfolds a radiant crescent and sends low waves through a crowd.

Silk Widow — Cut web anchors above the bazaar. Reward — Spindle Knives. Red Loom links the blades into wires that trip pursuers when you cross their path.

Outposts    Lantern Quay   /   Potters’ Yard   /   East Tollhouse   /   Lion Gate

Night Heron   ·   Light     |     2 pieces  /  Quieter crouch.     4 pieces  /  A roof takedown refreshes one lure.

### 02    Cedar Vale

Old-growth wilderness and cliffside shrines. Guide a blind spirit by sound. Free Bracken from a snare and guide the blind pilgrim home.

Antler King — Bait a charge into a dead tree. Reward — Briar Spear. Wild Hunt turns a thrust into a steerable rush that pins small enemies.

Moth Oracle — Find the real shadow among copies. Reward — Dust Fans. Pale Veil trades melee range for wind blades that expose hidden enemies.

Outposts    Beech Blind   /   Rope Mill   /   Stag Crossing   /   Hollow Cedar

Mossweave   ·   Light     |     2 pieces  /  Less grip drain.     4 pieces  /  A branch landing absorbs the next footfall.

### 03    Drowned Harbor

A flooded fortress and sunken fleet. Relight the docks at low tide. Relight the beacon to reopen the piers and earn Rill.

Porcelain Regent — Break paired arms between volleys. Reward — Regent Swords. Sixfold summons four ghost blades that replay your last directional attack.

Keel Eater — Jump the wake and break its chain. Reward — Anchor Axe. Undertow casts a chain that pulls small foes in or pulls Ren toward a giant.

Outposts    Salt Pier   /   Tar Sheds   /   Tide Chain   /   North Arsenal

Reef Guard   ·   Medium     |     2 pieces  /  Faster wading.     4 pieces  /  A wet parry chills the attacker.

## 15   The high crossing

Regional directory    /    The four sites award headgear, bracers, boots and chest armor in that order. Each boss grants the listed weapon and its awakening on the first victory.

### 04    The Ash Steps

A volcanic mining city. Climb the furnaces and evacuate the lower streets. Evacuate a forge crew to save their master smith.

Kiln Saint — Vent the forge before the floor ignites. Reward — Cinder Maul. Heartfire stores blocked force and spends it on a delayed eruption.

Glass Dancer — Track footsteps across a mirror floor. Reward — Shard Rapier. Prism creates a decoy at each dodge and lets a thrust swap places with it.

Outposts    Slag Watch   /   Coal Ramp   /   Chain Furnace   /   Black Crucible

Kilnplate   ·   Heavy     |     2 pieces  /  Reduced burn.     4 pieces  /  A perfect heavy block ignites the next swing.

### 05    White Crown

Snowbound passes and a buried monastery. Find the missing bell choir. Find the choir and open the buried monastery.

Snow Marshal — Evade the charge and flank the shield. Reward — Frost Shield. Winter Gate expands into a moving barrier that redirects projectiles.

Mute Choir — Interrupt singers in the order they breathe. Reward — Hush Bow. Silent Rain splits a charged shot into a falling volley at a marked point.

Outposts    Snow Shelf   /   Wool Camp   /   Choir Post   /   Avalanche Wall

Snowmantle   ·   Medium     |     2 pieces  /  Resist chill.     4 pieces  /  An ice shatter restores guard.

### 06    The Hanging Court

Floating ruins above a broken aqueduct. Raise the old bridge from below. Reconnect the aqueduct to reach the second shore.

Gate Sculptor — Cross moving slabs during hammer recovery. Reward — Mason Staff. Stone Path raises temporary pillars for plunging attacks or cover.

The Last Ferryman — Read familiar attacks in unfamiliar pairs. Reward — Oar of Night. Return Tide records your position and lets you rewind once into a sweeping cut.

Outposts    Kite Perch   /   Cloud Winch   /   Suspended Yard   /   Crown Vault

High Silk   ·   Light     |     2 pieces  /  Softer landings.     4 pieces  /  A wall kick primes a diving cut.

## 16   Beyond the delta

Regional directory    /    The four sites award headgear, bracers, boots and chest armor in that order. Each boss grants the listed weapon and its awakening on the first victory.

### 07    Reed Delta

Flooded terraces and reed villages. Follow moving lanterns to the sluice. Repair the rice gates to bring the night market back.

Lock Warden — Slip through the gaps between closing gates. Reward — Sluice Fork. High Water sends a wall of water down the lane and floats light enemies.

The Basket Maker — Strike the only decoy leaving a wake. Reward — Reed Whip. Fish Trap coils into a cage around the last target hit.

Outposts    Eel Rack   /   Dye Barges   /   Flood Locks   /   Heron Fort

Riverglass   ·   Medium     |     2 pieces  /  Quieter wading.     4 pieces  /  Leaving water clears one burn stack.

### 08    Ochre Expanse

Salt flats, canvas bazaars and eroded arches. Navigate by wind flags. Recover the caravan ledger and reunite the lost herd.

Sand Auditor — Read the hand signal before each volley. Reward — Ledger Bow. Debt collects missed arrows and releases them along a second arc.

The Copper Herdsman — Ride around the stampede, then close on foot. Reward — Herd Crook. Roundup hooks a target and redirects its charge into its allies.

Outposts    Dry Well   /   Salt Pens   /   Caravan Arch   /   Sun Bastion

Dunehide   ·   Light     |     2 pieces  /  Faster mounting.     4 pieces  /  A mounted dodge sheds a thrown tether.

### 09    Basalt March

A fault divides a terraced quarry. Descend by counterweight lifts. Shore up the quarry to free a trapped caravan.

Pillar Bearer — Step between the expanding cracks. Reward — Basalt Ram. Faultline drives a stone ridge forward, lifting shields.

Cave Listener — Use falling rubble to mask movement. Reward — Hollow Picks. Deep Knock lets consecutive hits stack a delayed seismic burst.

Outposts    Lava Shelf   /   Mallet Works   /   Split Ravine   /   Anvil Keep

Fault Iron   ·   Heavy     |     2 pieces  /  Less knockback.     4 pieces  /  A timed brace returns a ground wave.

## 17   The road home

Regional directory    /    The four sites award headgear, bracers, boots and chest armor in that order. Each boss grants the listed weapon and its awakening on the first victory.

### 10    Orchard of Names

An orchard grows through an abandoned city. Each trunk bears a name. Recover stolen names to restore a village register.

Graftmother — Sever the illuminated root before it heals her. Reward — Pruning Hook. New Growth converts a successful pull into a thorn barrier.

The Wax Notary — Break the seal that matches the current stance. Reward — Seal Blade. Signet stores a stamped blow and releases it at the next parry.

Outposts    Plum Blind   /   Sap House   /   Root Chapel   /   Briar Manor

Thorncoat   ·   Medium     |     2 pieces  /  Resist snares.     4 pieces  /  A riposte binds a second nearby foe.

### 11    Mirror Coast

Cliff paths, salt mirrors and broken lighthouses. Watch the changing tide. Rebuild the light tower and reunite two stranded crews.

The Lensmaker — Stand in the shadow of a moving reflector. Reward — Sun Lance. Noon focuses a beam through the last enemy pierced.

Reef Knight — Wait for the tide to expose his anchor foot. Reward — Coral Buckler. Breakwater absorbs a volley and returns it as piercing shards.

Outposts    Tern Rock   /   Silver Docks   /   Beacon Tower   /   Tidal Palace

Prism Mail   ·   Heavy     |     2 pieces  /  Projectile guard.     4 pieces  /  A parried dart reveals nearby hidden enemies.

### 12    Stillwater Reach

A silent ferry terminal stands on a lake of paper boats. Search the archives. Find the original manifest to learn who paid Ren’s fare.

The Archivist — Catch the falling pages to cancel a copied attack. Reward — Quill Saber. Marginalia traces a slash that can be redrawn at a new angle.

Keeper of Fares — Pay attention to which of the two hands holds the coin. Reward — Balance Scales. Equal Weight trades half of current guard for a matching shockwave.

Outposts    Reed Lookout   /   Pilgrim Pens   /   Ledger Hall   /   Perimeter Wall

Crossing Robes   ·   Light     |     2 pieces  /  Faster revives.     4 pieces  /  A rescued ally grants a brief guard shield.

## 18   One tree, two charts

Keep the original six paths on Origins. Add six paths on Frontier. Both charts share one free center and one point pool. Give players search, filters and a preview of the cheapest legal route.

### 1,200 purchases  /  1,476 links
Use Afterbell-Skills.json when available. Validate 120 named abilities, 1,080 upgrades and one free origin. All nodes cost one point. Preserve all original IDs, connections and purchased nodes. Each chart has its own local coordinates. Render only visible nodes and show state by icon as well as color. Allow mouse, keyboard and controller navigation.

### Rebuild from this document alone
Each chart uses six clockwise paths in directory order. Each path has ten clusters, one per listed move. Link the free origin to each first entry stat. Each entry connects directly to its ability and also via two side routes of four stats apiece. Link the ability to the next entry. At tiers 3, 6 and 9, link the third stat of each right route to the next path’s third left stat, wrapping around the chart. All edges are bidirectional.

### Stable IDs and values
Use lower-case path, two-digit cluster and index joined by hyphens. In blade-01-0, index 0 is the entry. Use 1 for the ability, 2–5 for the left route, 6–9 for the right. Cycle the three listed stats over the entry and both side routes in sequence. Each adds 1% of its base. Apply sums once. Display the exact effect, prerequisites, exclusions and total route cost before confirmation.

### Exactly 1,200 points
Grant 2 at creation, 2 once on crossing the aqueduct, 2 per level gained across 480 level-ups, 5 for each of 24 first boss wins and 1 for each of 116 hidden shrines. Place 58 per shore, separate from travel shrines. Award XP for exploration, combat, stealth, rescue, liberation and repeatable trials. Target 300–400 purchases at the ending. Allow full completion during free roam.

### Gates and refunds
Thread Step and Sky Hook require two distinct boss wins. Corner Turn requires Sidewinder. Cloud Walk needs Thread Step and six wins. High Note needs Thread Step. Grave Light and Chime need Lantern. Enforce gates on shortcuts. Preview free refunds on safe ground out of combat. Recursively remove disconnected and ineligible nodes. Persist IDs and recalculate stats. Gear, mount and element unlocks survive respec.

## 19   The skill map

Each chart contains 600 purchases and 738 links. Both views return to the same free center. Diamonds are techniques. Small circles are stat upgrades. Zooming in should reveal the actual names and costs.

### Origins — clockwise from the top

- Blade

- Ward

- Stride

- Echo

- Spirit

- Vigor

### Frontier — clockwise from the top

- Rider

- Torrent

- Scout

- Craft

- Reach

- Resolve

## 20   Blade / Ward / Stride

Origins    /    Start with basic traversal and swordplay. Each named technique adds a new option.

### Blade — light attack damage   /   heavy attack damage   /   guard damage dealt

- Draw Cut — Attack from a sprint to draw and slash in one step.

- Rising Edge — Hold light after the second cut to lift a light foe.

- Crosswind — Dodge sideways after a slash to branch into a wide return cut.

- Last Word — Release a charged heavy as the hilt flashes to split armor.

- Rainfall — Heavy attack while descending to drive a target into the ground.

- Half Draw — Cancel a charging heavy into a low guard with a short parry window.

- Turnstile — Press light after a finisher to pivot toward a second enemy and strike.

- Long Measure — Hold heavy after a dodge to extend a thrust across a short gap.

- Riven Steel — A heavy hit on a broken guard opens a follow-up hilt strike.

- Quiet End — Sheathe after a clean three-hit chain to trigger a delayed cut on the last target.

### Ward — max guard   /   guard regeneration rate   /   counter damage

- Return Stroke — Tap light after a parry to cut inside the opponent’s reach.

- Iron Root — Hold guard while stationary to resist knockback from ordinary blows.

- Interception — Parry a normal projectile to return it along its incoming path.

- Slip Guard — Press dodge on block to sidestep without dropping guard.

- Borrowed Force — Parrying a heavy swing accelerates the next heavy windup.

- Bell Metal — Perfectly parry two different enemies in succession to stagger nearby attackers.

- Last Thread — Press guard as your posture breaks to roll free once per encounter.

- Shelter — Hold guard beside an allied spirit to extend your block to them.

- Redirection — Counter a thrust with a directional input to turn a human-sized foe around.

- Still Water — Three consecutive parries send a guard-breaking wave forward.

### Stride — grip endurance   /   sprint acceleration   /   landing roll recovery speed

- Spring Heel — Jump on contact with a low obstacle to vault higher.

- Sidewinder — Hold parkour alongside a wall to run horizontally for two seconds.

- Beam Swing — Grab a projecting bar to swing across an alley and release into a jump.

- Thread Step — Dash once in midair and recharge when grounded.

- Backdraft — Jump away from a vertical climb to catch an opposite ledge.

- Wire Dance — Sprint along cables without a balance penalty.

- Corner Turn — Redirect a wall run around one outside corner.

- Second Wind — A perfectly timed landing roll refreshes the ground dodge.

- Sky Hook — Pull toward a lit bell anchor while airborne.

- Cloud Walk — Hold jump after an air dash for three seconds of directional flight. Land before reuse.

## 21   Echo / Spirit / Vigor

Origins    /    Equip four active spirit arts at once. Put practice targets at shrines.

### Echo — echo damage   /   echo guard damage   /   echo reach

- Aftertone — A clean two-sided hit refunds a portion of guard.

- Blue Shift — Hold the echo input to delay the stored cut until release or one second.

- Split Beat — Aim the stored cut at a second enemy while the hero strikes the first.

- Reprise — Tap dodge after a pincer to swap back to the echo’s last safe position.

- Mute Step — An echo left at the start of a dodge briefly draws a grunt’s attention.

- Resonant Guard — A parry while awakened summons one echo to check the next ordinary strike.

- High Note — Trigger a pincer in midair to strike from above and below.

- Long Rest — Defeating a marked target during Second Voice extends it once by two seconds.

- Counterpoint — Time a heavy with an echo impact to inflict extra posture damage.

- Full Chorus — End Second Voice early to replay its last three recorded player cuts in order.

### Spirit — spirit art damage   /   spirit art radius   /   spirit art cooldown recovery rate

- Lantern — Send a wisp ahead to illuminate hidden tracks and mark a foe.

- Tether — Bind two nearby minor foes so one pulls the other off balance.

- Dusk Fan — Cast a fan of three short-range spirit blades.

- Hollow Shell — Leave a decoy that collapses into mist when struck.

- Salt Circle — Draw a ward that slows incoming mundane projectiles.

- Hush — Interrupt a chanting enemy before its spell resolves.

- Grave Light — Consume a spirit mark to restore a small amount of health.

- Falling Star — Aim a plunging bolt at a visible surface from above.

- Chime — Detonate nearby spirit marks in sequence.

- Black Sun — Spend a full set of echo charges to suspend nearby lesser foes for three seconds.

### Vigor — max health   /   healing received   /   status recovery rate

- Second Breath — Once per fight, a perfect block at critical health restores a little health.

- Steady Hand — A timed input on healing lets the player keep walking.

- Low Profile — Slide under a waist-high hazard and rise directly into a sprint.

- Safe Descent — A timed roll softens damage from a survivable fall.

- Clear Mind — Completing a three-hit chain removes one stack of fear.

- Pursuit — Follow fresh enemy footprints while tracking a bounty.

- Scavenger — Reveal nearby healing supplies when down to the last charge.

- Anchor — Hold guard just before landing to resist a wind gust or shove.

- Kindling — Rescuing a lost spirit replenishes one healing charge.

- Last Crossing — Survive a lethal strike at one health once between checkpoint rests.

## 22   Rider / Torrent / Scout

Frontier    /    Basic riding, elemental casting, stealth and assassinations are available from the start.

### Rider — mounted guard   /   mount acceleration   /   mounted melee reach

- Soft Hand — Release sprint on loose ground to settle your mount before a turn.

- Low Branch — Hold brake while moving to duck under a hanging obstacle.

- Saddle Guard — Block a glancing blow from the side while riding.

- Running Start — Mount from a jog to enter a canter without stopping.

- Heel Turn — Turn sharply from a controlled stop on a wide trail.

- Stirrup Cut — Time a light attack with a stride to slash past a shield.

- Spur — Tap sprint after a clean jump for a short burst of speed.

- Rein Check — Brake before a blocked bridge to pivot toward the nearest road.

- Flying Exit — Aim a dismount strike at a nearby grounded enemy.

- Homeward — Whistle after a running dismount to send your mount to the next safe post.

### Torrent — elemental impact   /   infusion duration   /   elemental recovery rate

- Conductor — A parry with a charged blade primes the next lightning jump.

- Heat Sink — A guard break during a fire infusion leaves a short-lived ember.

- Rime — Frost on a blade slows the next enemy’s first step.

- Crossdraft — Wind changes the angle of a parried projectile toward your target.

- Breakwater — Deflect a single thrown weapon with a rising sheet of water.

- Fault Line — A stone-infused heavy fractures an armored target’s stance.

- Briar Knot — A vine snare ties the feet of two nearby lesser enemies.

- Glass Eye — Sunlight on your weapon reveals a disguised enemy at close range.

- Tempering — Casting frost after fire produces a brief screen of steam.

- Double Current — Switch elements after a perfect parry to carry both on the next hit only.

### Scout — trail visibility distance   /   crouch speed   /   survey range

- Hoofprint — Read the direction of the most recent rider at a trail crossing.

- Reed Cover — Crouch in tall reeds to mask movement from distant sentries.

- Listening Post — Stand still to distinguish boots from the clatter of loose armor.

- Lookout — Tag a visible patrol leader from a high point.

- Veiled Cut — Finish a concealed assassination with a quiet step into adjacent cover.

- Twin Shadow — After a silent kill, chain to one unaware ordinary foe in reach within one second.

- Roofline — Mark the nearest climbable exit after leaving a hiding place.

- Silent Fall — Land on soft ground without alerting nearby patrols after a low drop.

- Old Maps — Compare a recovered map with the terrain to uncover a buried road.

- Vanishing Act — After a ledge takedown, drop out of view to shorten a local search once.

## 23   Craft / Reach / Resolve

Frontier    /    Conditional benefits become active when compatible equipment, an ally or a suitable target is present.

### Craft — repair yield   /   tool duration   /   salvage yield

- Field Kit — Repair a damaged regional mechanism without returning to a workshop.

- Oil Flask — Coat a marked hinge so a heavy gate opens quietly.

- Quick Splice — Reconnect broken rope crossings at marked anchor posts.

- Spring Wire — Rig a trip line between two nearby stakes outside a boss arena.

- Dry Powder — Light soaked signal beacons without using an elemental cast.

- Splint — Stabilize a wounded traveler long enough to reach a healer.

- Mirror Polish — Redirect a puzzle beam from a damaged mirror once per reset.

- Counterweight — Hold a marked pressure plate down with a weighted pack.

- Recast — Recover one use of a tool after dismantling a placed trap.

- Masterwork — Change one trophy’s final modifier at a field workshop.

### Reach — ranged posture damage   /   projectile speed   /   aim stability

- Sight Line — Hold aim briefly to steady the next ranged shot.

- Pinpoint — Hit the buckle of a shield to expose its holder’s arm.

- Shallow Arc — Aim a thrown blade over low cover.

- Return Flight — Call back one missed thrown weapon along its path.

- Bell Ringer — Shoot a bell from a distance to distract an investigating patrol.

- Cut Cord — Sever marked cargo ties with a precise ranged hit.

- Volley Step — Step sideways while releasing a shot after a dodge.

- Skyward — Shoot a diving foe to interrupt its approach.

- Bank Shot — Bounce a charged projectile once off a marked metal plate.

- Clear Lane — A fully drawn shot can pass through a single exposed target.

### Resolve — poise recovery   /   rescue speed   /   ally guard strength

- Rally — A clean finisher steadies a frightened companion.

- Shared Cover — Signal a nearby escort to shelter behind the nearest solid obstacle.

- Stay Close — Guide a wounded traveler through a crowded street at walking speed.

- Second Chance — Spend a heal charge to revive a downed quest ally once per encounter.

- Danger Call — Warn nearby civilians to leave the path of a charging foe.

- Steadfast — Blocking beside a wounded ally briefly reduces guard drain.

- Lantern Line — Set a visible gathering point for rescued travelers.

- Hold Fast — A timed brace keeps a wind blast from interrupting a rescue.

- Relief — A rescued scout can reveal the next safe rest stop.

- Last Escort — Once per rescue, draw all nearby threats away from a vulnerable ally.

## 24   A living world

Make the shift in scale visible at both ends of a journey. The world should look convincing from a mountaintop and still hold up when the player stops beside a gutter.

### My screenshot sets the visual target
This image takes priority over earlier concept art for lighting, materials, camera and atmosphere. Frame Ren slightly left of center with his boots and the road visible. Build an original street with a clear view through the gate. Use pale overcast sky, charcoal timber, rain-dark tiles, worn plaster, muted red lanterns and layers of retreating blue-gray mountain silhouettes. Keep shadow detail in the clothing.

### Start with the ground
Give the stone road uneven slabs, broken edges, dirt in the joints, weeds and shallow puddles in low spots. Vary roughness between dry, damp and pooled areas. Let only wet patches catch the lanterns. Add ripples under raindrops, water streaming from eaves, and splashes that follow feet and hooves. Avoid uniform gloss and thick fog that hides the street.

### Architecture and weather
Rain-darken exposed beams beneath tiled roofs, add translucent mist between receding mountains, and let cold skylight separate Ren’s silhouette from dark walls. Pool lantern light beneath the eaves. Vary wetness under shelter. Make water recede gradually after a storm. Use distinct landmarks, erosion, vegetation, roof types, trades and local materials across all twelve regions.

### What makes a person feel present
Ground characters through foot planting, eye contact, breath, hand contact and reactions to slope and speed. Adjust fabric, hair, reins and loose fittings with momentum. Show damage through posture and clothing wear. A crowded street should part for a mount. Civilians flee fighting and gradually return. Let a liberated route change what a vendor stocks and whom the player meets.

### The sound of the world
Use original sound effects and directional reverberation. Let the player distinguish hooves on stone, a distant alarm, bowstring release, a musket report, a sword parry and the Ferryman’s bell. Lower irrelevant ambient sound around danger cues. Offer separate effects, voice and ambience levels, readable subtitles, optional direction icons, adjustable text size, high contrast and reduced camera shake and flashes.

### A repeatable visual check
Save camera bookmarks at Lantern Quay, the open gate, a forest ford and an exposed ridge. Compare at matching time, weather, lens and graphics settings. Check individual stone and wood surfaces, faces under cover, contact shadows, cloth and distant layers in motion. Use the first image for the rainy street. Retain dry sunlight and snow where they belong.

## 25   Controls and equipment

Keep bindings contextual. Give every action a remappable keyboard and gamepad equivalent. Show the active prompt and resolve collisions in the settings menu.

### Movement
WASD moves relative to camera. Mouse orbits. Shift sprints or wall runs. Space jumps, climbs and sustains unlocked flight after a dash. Tap Ctrl while stationary or walking to crouch. At speed Ctrl slides and while hanging it drops. C dodges or air dashes.

### Melee, stealth and powers
Left click attacks, F strikes heavy and right click guards or parries. Middle click locks on and wheel cycles targets. X swaps the two primary weapons. E spends one charge and Q awakens. Tap T to cast, hold to select. 1–4 use spirit arts. Tap G for a valid assassination, hold for knockout. B throws a distraction. Hold R at a fallen guard to carry or put down.

### Ranged mode
Z toggles the ranged slot. Ranged controls also apply when X selects a ranged trophy. Right click aims, left click draws and releases a bow or fires a loaded weapon. F swaps aiming shoulders. R reloads while aiming or when no interaction is active. Aim takes precedence over interaction. Let players lower the weapon with Z to return to guard. Offer an explicit reload binding. Show reticle, current ammunition, reload progress and target resistance.

### Travel and menus
Tap V to summon, mount or dismount. Hold V for the mount selector. While seated, Shift gallops, Space jumps, Ctrl brakes and C sidesteps when there is room. Tap G while riding for a safe dismount strike against a hostile. R interacts. H heals. K opens skills, I opens gear, M opens map, J opens quests and Esc pauses. Pause from a visible button if the streaming browser captures Esc.

### Readability
Display vitality, guard and three echo diamonds. Keep boss vitality at the top and the target indicator off the weapon. Fade travel HUD outside danger. Inventory compares the chosen piece with its slot, shows two- and four-piece effects and previews how swaps affect noise, weight, handling and defense. Respect safe margins and larger text. Maintain clear focus and pause navigation on a controller.

## 26   Unreal Engine 5 delivery

Implement the revision in the existing workspace. Keep one native game codebase and the existing launch path. A second browser entry should stream the same game from a running host.

### Source and content
Check for the existing .uproject, source, game and editor targets, Config, Content, plugins and launch scripts. Keep the project’s engine version when compatible. Record toolchain versions. On a clean build use Afterbell.uproject. Put core rules in C++ and expose timing, encounters and presentation to Blueprints. Use cooked assets and a playable default map.

### Movement and combat
Use Enhanced Input, Character Movement with custom traversal modes, animation montages and Motion Warping for ledge catches, vaults and finishers. Use a spring arm, obstruction sweeps and camera manager for the follow camera. Convert the camera’s vertical field of view for the viewport aspect ratio. Drive hit windows from animation events. Use Gameplay Tags for mutually exclusive states and data assets for weapons, transformations and attacks.

### Exploration and rendering
Build the connected landscape with World Partition, HLODs and Data Layers for quest changes. Preload destinations before fast travel. Test streaming during the fastest aerial route. Use detailed Nanite architecture where suitable, Lumen on higher presets and Niagara for spiritual effects. Preserve clear combat cues on low settings. Target 60 fps at 1080p on a gaming PC and profile demanding scenes in a packaged build.

### Gameplay data
Use input contexts for riding, stealth and ranged weapons. Use animation blueprints, safe mount possession and grounded hooves. Keep distinct data assets for elemental effects, gear, perks, upgrades, encounters, bosses and outposts. Store item instance IDs separately from definitions. Use stable IDs for patrols, patrol goals and loot claims. Budget lights, fog, smoke, shadows and cloth separately on scalable presets.

### Save migration
Use versioned USaveGame slots, asynchronous writing and recoverable backups. Preserve world state, milestones, XP, mastery and old controls. Maintain equipped item IDs, ranks, perks, ammunition, mount selection and element unlocks across travel, death and relaunch. Grant Sable and Lightning to older saves once. Reconcile previously earned rewards once. Support save export and import. Test migration on copies.

### Windows delivery
Compile the editor and game targets. Cook and package a Win64 Development build for testing, then a Shipping build. Include the executable, cooked content and required runtime files together. Verify offline launch without the editor, a functional New Game and Continue menu, graphics settings, pause and quit. Supply repeatable build commands, prerequisites and asset credits.

### Browser delivery
Configure the compatible Pixel Streaming plugin and matching Epic infrastructure branch. Run the packaged game on a PC or server with a supported GPU encoder. Provide a local launch script for the signalling service, player page and game. Document how to connect, stop and restart. Give the player a single link once the host is running. Keep native offline play independent of these services.

## 27   What counts as playable

Keep the game runnable at each checkpoint. Implement the phases in order and carry on through the remaining work when possible. Never treat an image, a data entry or a menu as a working mechanic.

### 01    Reproduce the first trip
Record a before capture. From both a clean slot and an imported save, whistle for Sable, cross the gate in rain, jump a cart, dismount and chain lightning between wet guards. Unlock Fire at the brazier. Save and reload. Compare the same road on foot and horseback. Test shrine spending, a refund, the Bellkeeper encounter, weapon awakening and a fast retry.

### 02    Make one outpost work end to end
Infiltrate Lantern Quay quietly and escape with a hood. Reload a separate test slot and use a musket to provoke an alarm. Verify one relief party arrives. Clear the site and confirm reduced patrols, new services and continued chest access. Upgrade and promote the hood and a ranged weapon. Check set bonuses, cosmetic changes and save restoration. Package this checkpoint early.

### 03    Complete both shores
Verify the original six regions before opening the new aqueduct. Finish all 12 chapters, at least 36 side quests, 24 bosses and transformations, 150 distinct weapons, 48 outposts, 48 named armor pieces, six mounts, eight elements, 116 hidden shrines and all 1,200 skill effects. Test alternate routes on foot, all mounted specialists, both ending choices, free roam and older endgame saves.

### 04    Stress and regression
Exercise streaming at maximum gallop and in flight, encounters after fast travel, long-range sightlines, boss camera collision, refunds and repeated loot claims. Test skill gates and cooldowns. Confirm civilian safety, smoke visibility, full inventory recovery and ammo persistence. Measure frame times on declared hardware. Test offline launch, browser focus, controller input, reconnect, session isolation and latency during parries.

### 05    Return evidence
Provide the editable project, runnable packaged build where available, credits, build instructions, measured areas and encounter counts, issue list and explicit test results. Supply matched street captures and uncut clips of riding, powers, stealth, ranged combat, gear upgrades and a boss. Report exactly what is missing or untested. If Unreal tools are unavailable, deliver source, configuration, import instructions and the remaining local steps.

## 28   Earlier combat studies

Reference only. Keep the medieval ferry, original fantasy architecture and updated bindings. Use these images to study the distance between fighters and the timing of Refrain.

![Reference 7](art/07-Framing.jpg)

### 07    Hold the frame
Keep Ren low and left, a clear floor plane and the boss’s weapon in view. In the ferry courtyard let rain and paper offerings rise at the bell. “You let her go once,” says the Bellkeeper. Teach the three attacks before varying them. Target two to four minutes on the first clear.

![Reference 8](art/08-Echo.jpg)

### 08    The counter lands
Leave one translucent figure behind Ren. Check free space at both ends. A tight fan of sparks signals each real hit. At awakening the broken ring closes, rain hangs in place for an instant and control stays with the player. Display actual remaining charges.

## 29   Earlier movement study

![Reference 9](art/09-Leap.jpg)

Use the approach angle and the depth below the leap. Replace the urban skyline with the temples, aqueducts and sheer cliffs from the Crownreach image. Exclude trains and modern infrastructure.

### A landing the player can judge
Give the camera a clear view of the destination before takeoff. The jump begins with weight on the rear foot, leads with a reaching knee and ends in a bent landing, ledge catch or roll. Preserve forward speed on clean drops. Keep alternative paths visible below.

### Reference order
01 sets lighting and materials. 02 sets world scale. 03 sets the cast. 04 shows an awakened trophy. 05 and 06 show riding and lightning. 07–09 are early studies only. 10 defines the stealth outpost. Use the included art for visual direction. Keep all final assets original or properly licensed.

### Handoff
This document contains the complete game prompt. If the companion folder is present, import Afterbell-Skills.json, Afterbell-Weapons.json and Afterbell-World.json using the rules in this document. Otherwise reconstruct the graph and roster from the directories. The weapon catalog begins on page 30. Work against the existing project wherever available and keep original player data recoverable.

## 30   150 unique weapons

Treat W001–W150 as the complete collection. The 33 existing designs remain. Add 117 regional finds with their own behaviors. Rarity, rank, cosmetic changes and alternate acquisition routes never increase the count.

### What the count includes
Keep Refrain, the 24 named boss trophies, the three existing muskets and the five original standard ranged weapons. Give those five their catalog names on the next page. Paired blades count as one weapon. The 117 new finds include one distinct weapon at each of the 48 outposts, plus 69 from local activities.

### Reading the catalog
Each entry gives its stable ID, family, initial rarity, acquisition source and defining action. The first two entries in each regional list are that region’s boss rewards. Trophy effects describe awakenings. For other weapons, make the signature part of the base design at every rarity. Give each a distinct profile, animation cue, icon and impact sound.

### Guaranteed finds
Place each outpost weapon in its own rack alongside the guaranteed armor chest. Allow theft or later pickup after liberation. Tie the remaining rewards to the indicated local quests, hunts, caches, trials and vendors in the named region. Show hints in the collection. Restore lost or missed rewards through a shrine claim after the source requirement is met.

### Progression and balance
Retain ranks +0 to +10 and the five rarity tiers on page 13. Distinguish the signature from rolled perks. All weapons can use Refrain’s pincer. Only Refrain and boss trophies receive their own Q transformation. Other weapons use a shared eight-second echo stance on Q. Respect reloads, cooldowns and element limits. Make every progression puzzle solvable without a particular weapon.

### Import and test
If supplied, use Afterbell-Weapons.json as the catalog. Otherwise transcribe the following pages in ID order. Map each prior item to one ID, preserving stats, mods and mastery. Existing item instances keep separate save IDs. Verify 150 unique definitions, 24 boss awards and 48 outpost racks. Test every source, signature, upgrade, save and reload. Surface unimplemented entries in the development report.

## 31   Starting gear and ranged kit

These nine entries retain the opening sword and eight original ranged choices. Each acquisition lists its region. The white smoke, noise and one-shot reload rules apply to all three muskets.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W001 | Refrain | Sword | Common | Crownreach / Starting inventory | Second Voice repeats each completed light finisher with a single echo for eight seconds. |
| W002 | Street Shortbow | Shortbow | Common | Crownreach / First street shrine | Draw at full riding speed. Loose a steady first arrow as Sable enters a gallop. |
| W003 | Yew Longbow | Longbow | Common | Cedar Vale / Vale bowyer | Plant your feet for a full draw to send an arrow through a hanging screen. |
| W004 | Watch Crossbow | Crossbow | Common | Crownreach / Gate quartermaster | Keep a bolt ready through a sideways roll and resume aim on landing. |
| W005 | Courier Knives | Throwing knives | Common | Crownreach / Courier race | A quiet hit leaves the knife easy to reclaim by passing the target. |
| W006 | Shepherd’s Sling | Sling | Common | Crownreach / Market shepherd | Switch between an audible lure and a staggering stone without opening inventory. |
| W007 | Road Carbine | Musket | Uncommon | Ochre Expanse / Caravan escort | Fire from the saddle with a wider moving reticle. Braking immediately narrows the aim. |
| W008 | Gate Musket | Musket | Uncommon | Crownreach / Lion Gate armory | A steady shot deals heavy guard damage. The Ash Steps smith also offers this same model. |
| W009 | Rain Bell | Musket | Rare | The Ash Steps / Gunsmith spirit trial | Spend one echo charge to add a delayed impact to the same shot. It cannot trigger another echo. |

## 32   Crownreach

Weapons 010–020    /    Two boss trophies, four guarded racks and 5 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W010 | Toll Glaive | Glaive | Epic | Bellkeeper | Golden Hour unfolds a radiant crescent and sends low waves through a crowd. |
| W011 | Spindle Knives | Twin knives | Epic | Silk Widow | Red Loom links the blades into wires that trip pursuers when you cross their path. |
| W012 | Dockhand’s Friend | Cudgel | Uncommon | Lantern Quay | A low swing knocks a runner off balance before the alarm. |
| W013 | Potter’s Wheel | Chakram | Uncommon | Potters’ Yard | Catch the returning disc on time to throw it again instantly. |
| W014 | Customs Blade | Saber | Rare | East Tollhouse | A thrust after a block slips past a raised light shield. |
| W015 | Lion’s Answer | Greatsword | Epic | Lion Gate | Plant the blade after a heavy to stop an incoming charge. |
| W016 | Seal Cutter | Dagger | Rare | Local quest | A silent takedown reveals which nearby guard carries the key. |
| W017 | Watchman’s Rest | Spear | Rare | Bounty hunt | A braced point checks the first mounted attacker to reach it. |
| W018 | Ten Nails | Gauntlets | Uncommon | Smith commission | Alternate hands to build a staggering fifth punch. |
| W019 | Gutter Star | Throwing knives | Rare | Hidden cache | A missed throw rings against stone to lure one investigator. |
| W020 | Roof Sparrow | Shortbow | Rare | Marksman trial | Release during a rooftop roll recovery to steady the first shot. |

## 33   Cedar Vale

Weapons 021–032    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W021 | Briar Spear | Spear | Epic | Antler King | Wild Hunt turns a thrust into a steerable rush that pins small enemies. |
| W022 | Dust Fans | War fan | Epic | Moth Oracle | Pale Veil trades melee range for wind blades that expose hidden enemies. |
| W023 | Woodpecker | Hatchet | Uncommon | Beech Blind | A second strike on the same shield forces its rim aside. |
| W024 | Saprunner | Staff | Uncommon | Rope Mill | Vault over a low sweep and land behind the attacker. |
| W025 | Forked Path | Twin daggers | Rare | Stag Crossing | A left dodge primes a low cut, a right dodge a rising cut. |
| W026 | Widow Pine | Longbow | Epic | Hollow Cedar | A shot from tree cover pins a lesser foe’s cloak to wood. |
| W027 | Pilgrim’s Reed | Flute blade | Rare | Local quest | A held guard emits a note that reveals approaching spirits. |
| W028 | Velvet Antler | Trident | Rare | Bounty hunt | Catch a light weapon between the tines and redirect its owner. |
| W029 | Timber Debt | Axe | Uncommon | Smith commission | An overhead chop through a wooden barrier retains its momentum. |
| W030 | Nest Thief | Sling | Rare | Hidden cache | Scatter seed pods to draw wild creatures toward the impact. |
| W031 | Hind’s Leap | Crossbow | Rare | Marksman trial | A bolt fired just after a jump trails a visible tracking ribbon. |
| W032 | Root and Branch | Chain sickle | Epic | Regional trial | Wrap a post to swing around a target and strike its flank. |

## 34   Drowned Harbor

Weapons 033–044    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W033 | Regent Swords | Twin swords | Epic | Porcelain Regent | Sixfold summons four ghost blades that replay your last directional attack. |
| W034 | Anchor Axe | Axe | Epic | Keel Eater | Undertow casts a chain that pulls small foes in or pulls Ren toward a giant. |
| W035 | Rust Tide | Cutlass | Uncommon | Salt Pier | A heavy cut through shallow water sprays the nearest archer. |
| W036 | Tar Heel | War pick | Uncommon | Tar Sheds | Pin an enemy shield to the wet deck for a short opening. |
| W037 | Harbor Rope | Rope dart | Rare | Tide Chain | Catch a departing skiff and draw Ren to its rail. |
| W038 | Broadside | Crossbow | Epic | North Arsenal | A bolt that catches a shield punches it into the next guard. |
| W039 | Wicklighter | Shortbow | Rare | Local quest | A clean shot through a beacon flame lights the next signal. |
| W040 | Crab Claws | Twin axes | Rare | Bounty hunt | Hook an elite’s raised guard open with a crossing chop. |
| W041 | Sounding Lead | Flail | Uncommon | Smith commission | Delay the return swing by holding heavy through the first pass. |
| W042 | Eelgrass | Whip | Rare | Hidden cache | Lash a wet foe to draw a second nearby swimmer to the surface. |
| W043 | Flotsam | Throwing knives | Rare | Marksman trial | Blades that land in water float and mark the current. |
| W044 | Sea Wall | Tower shield | Epic | Regional trial | Advance under guard through surf that usually knocks Ren down. |

## 35   The Ash Steps

Weapons 045–056    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W045 | Cinder Maul | Maul | Epic | Kiln Saint | Heartfire stores blocked force and spends it on a delayed eruption. |
| W046 | Shard Rapier | Rapier | Epic | Glass Dancer | Prism creates a decoy at each dodge and lets a thrust swap places with it. |
| W047 | Clinker | Hammer | Uncommon | Slag Watch | Hits against armor build heat for a short venting blast. |
| W048 | Coal Finch | Sling | Uncommon | Coal Ramp | An ember skips across ash and ignites the first oil patch. |
| W049 | Furnace Tongue | Whip | Rare | Chain Furnace | Crack the tip through flame to lengthen its next sweep. |
| W050 | Slag Splitter | Cleaver | Epic | Black Crucible | A perfect heavy cuts an enemy’s newly raised stone cover. |
| W051 | Tongs of Mercy | Claw blades | Rare | Local quest | Catch a burning projectile and snuff it to clear Ren’s burn. |
| W052 | Flint Chorus | Twin sabers | Rare | Bounty hunt | Crossing the blades throws sparks that disrupt nearby illusions. |
| W053 | Foundry Bell | Mace | Uncommon | Smith commission | Ring a metal shield to send a warning pulse through smoke. |
| W054 | Smoke Needle | Rapier | Rare | Hidden cache | A lunge from smoke leaves a false silhouette at its origin. |
| W055 | Cinder Kite | Longbow | Rare | Marksman trial | A high shot rains embers over a small patch of ground. |
| W056 | Redline | Poleaxe | Epic | Regional trial | Draw a glowing line that erupts when a charging foe crosses it. |

## 36   White Crown

Weapons 057–068    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W057 | Frost Shield | Shield | Epic | Snow Marshal | Winter Gate expands into a moving barrier that redirects projectiles. |
| W058 | Hush Bow | Bow | Epic | Mute Choir | Silent Rain splits a charged shot into a falling volley at a marked point. |
| W059 | Crustbreaker | Ice axe | Uncommon | Snow Shelf | A climbing strike creates a temporary foothold on marked ice. |
| W060 | Hearthguard | Buckler | Uncommon | Wool Camp | Blocking an icy hit releases warmth around an escorted traveler. |
| W061 | Choir String | Shortbow | Rare | Choir Post | Three evenly timed shots silence a chanting foe for one phrase. |
| W062 | Drift Gate | Halberd | Epic | Avalanche Wall | A sweeping butt strike pushes a snow bank into a charging line. |
| W063 | Lost Verse | Chime staff | Rare | Local quest | A note from a bell shrine summons the last patrol’s footprints. |
| W064 | White Hare | Dagger | Rare | Bounty hunt | A backstep on snow leads into a sliding return thrust. |
| W065 | Cold Forged | Greatsword | Uncommon | Smith commission | Hold a guard in snowfall to sheath the blade in brittle ice. |
| W066 | Blue Vein | Chakram | Rare | Hidden cache | The disc slides along frozen ground beneath a high guard. |
| W067 | Hoarfang | Crossbow | Rare | Marksman trial | A bolt into a chilled limb roots a lesser foe until struck. |
| W068 | Quiet Summit | Gauntlets | Epic | Regional trial | A caught punch becomes a shoulder throw on sloping terrain. |

## 37   The Hanging Court

Weapons 069–079    /    Two boss trophies, four guarded racks and 5 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W069 | Mason Staff | Staff | Epic | Gate Sculptor | Stone Path raises temporary pillars for plunging attacks or cover. |
| W070 | Oar of Night | Oar blade | Epic | The Last Ferryman | Return Tide records your position and lets you rewind once into a sweeping cut. |
| W071 | Kite Tail | Ribbon blade | Uncommon | Kite Perch | A falling attack redirects once toward a ledge within reach. |
| W072 | Winch Key | Hook sword | Uncommon | Cloud Winch | A turning strike operates a distant marked crank through a tether. |
| W073 | Air Loom | Throwing knives | Rare | Suspended Yard | Twin throws draw a trip line between two valid anchor points. |
| W074 | Crown of Dust | War fan | Epic | Crown Vault | A low gust exposes pressure plates beneath loose debris. |
| W075 | Archwalker | Staff | Rare | Local quest | A balanced guard lets Ren turn and counter on a narrow beam. |
| W076 | Pendulum | Chain hammer | Rare | Bounty hunt | Reverse a missed downward swing into an upward launch. |
| W077 | Sky Measure | Pike | Uncommon | Smith commission | An aerial thrust plants the tip and springs Ren safely backward. |
| W078 | Falling Seal | War hammer | Rare | Hidden cache | A plunge lands a second pulse on the floor immediately below. |
| W079 | Updraft | Longbow | Rare | Marksman trial | Fire into a wind column to curve a shot over parapet cover. |

## 38   Reed Delta

Weapons 080–091    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W080 | Sluice Fork | Trident | Epic | Lock Warden | High Water sends a wall of water down the lane and floats light enemies. |
| W081 | Reed Whip | Whip | Epic | The Basket Maker | Fish Trap coils into a cage around the last target hit. |
| W082 | Minnow | Dart tube | Uncommon | Eel Rack | A dart striking reeds imitates the sound of a wading scout. |
| W083 | Blue Spindle | Rapier | Uncommon | Dye Barges | A riposte leaves a dye mark visible through river mist. |
| W084 | Lockjaw | Hook blade | Rare | Flood Locks | Catch a retreating guard and turn them toward a closing gate. |
| W085 | Egret | Glaive | Epic | Heron Fort | Standing still in water primes a sudden two-step thrust. |
| W086 | Millrace | Wheel blade | Rare | Local quest | Move with a current to spin the blade before the opening hit. |
| W087 | Teeth of the Weir | Trident | Rare | Bounty hunt | Brace in water to divert an incoming surge to either side. |
| W088 | Rainsong | War fan | Uncommon | Smith commission | Sweep a puddle into a fine spray that wets a group. |
| W089 | Rice Knife | Sickle | Rare | Hidden cache | Cut tall grass to leave a concealed crouch path for an ally. |
| W090 | Kingfisher | Shortbow | Rare | Marksman trial | Shoot a water reflection to mark the enemy casting it. |
| W091 | Twin Banks | Paired clubs | Epic | Regional trial | A timed offhand strike interrupts a second attacker during a duel. |

## 39   Ochre Expanse

Weapons 092–103    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W092 | Ledger Bow | Bow | Epic | Sand Auditor | Debt collects missed arrows and releases them along a second arc. |
| W093 | Herd Crook | Hook staff | Epic | The Copper Herdsman | Roundup hooks a target and redirects its charge into its allies. |
| W094 | Well Diver | Chain sickle | Uncommon | Dry Well | Pull a hanging bucket down as a moving piece of cover. |
| W095 | Salt Wind | Sling | Uncommon | Salt Pens | A burst of salt reveals the outlines of invisible spirits. |
| W096 | Caravan Guard | Saber | Rare | Caravan Arch | A mounted block opens a returning slash to the opposite side. |
| W097 | Sun Disk | Chakram | Epic | Sun Bastion | Bounce daylight from the disc to blind one pursuing archer. |
| W098 | Long Road | Lance | Rare | Local quest | Build momentum on horseback and spend it on a single pass. |
| W099 | Dune Wolf | Claw blades | Rare | Bounty hunt | A dodge through sand hides the direction of a follow-up leap. |
| W100 | Brass Mirage | Buckler | Uncommon | Smith commission | A sunlit parry projects a false guard stance for one beat. |
| W101 | Sandglass | Dagger | Rare | Hidden cache | A clean dodge returns Ren to his last footprint on command. |
| W102 | Oasis | Crossbow | Rare | Marksman trial | Pierce a marked cistern to wash enemies out of cover. |
| W103 | Shade Seeker | Greatbow | Epic | Regional trial | An arrow crossing into shadow bursts into a revealing flare. |

## 40   Basalt March

Weapons 104–115    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W104 | Basalt Ram | Ram | Epic | Pillar Bearer | Faultline drives a stone ridge forward, lifting shields. |
| W105 | Hollow Picks | Twin picks | Epic | Cave Listener | Deep Knock lets consecutive hits stack a delayed seismic burst. |
| W106 | Quarry Tooth | War pick | Uncommon | Lava Shelf | An anchored hit stops Ren sliding down a loose incline. |
| W107 | Trip Hammer | Maul | Uncommon | Mallet Works | Tap heavy on the rebound to repeat a strike at half reach. |
| W108 | Rift Line | Rope dart | Rare | Split Ravine | Cast across a marked fissure to pull a portable bridge latch. |
| W109 | Anvil Song | Greatsword | Epic | Anvil Keep | A strike on a weapon in mid-swing disrupts the enemy’s stance. |
| W110 | Liftmaster | Chain staff | Rare | Local quest | Curl the free end around a low rail to launch a high kick. |
| W111 | Black Glass | Throwing knives | Rare | Bounty hunt | A missed blade fractures into a brief noisy patch underfoot. |
| W112 | Stone Heart | Tower shield | Uncommon | Smith commission | Kneel to shelter an ally from falling rubble, sacrificing movement. |
| W113 | Fault Reader | Tuning fork | Rare | Hidden cache | Strike the ground to reveal hollow walls and concealed tunnels. |
| W114 | High Tension | Crossbow | Rare | Marksman trial | A tether bolt briefly secures a moving lift at its current height. |
| W115 | Column Break | Polehammer | Epic | Regional trial | A broad sweep knocks fragments from an existing stone pillar. |

## 41   Orchard of Names

Weapons 116–127    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W116 | Pruning Hook | Hook blade | Epic | Graftmother | New Growth converts a successful pull into a thorn barrier. |
| W117 | Seal Blade | Sword | Epic | The Wax Notary | Signet stores a stamped blow and releases it at the next parry. |
| W118 | Plum Rain | Twin daggers | Uncommon | Plum Blind | Aerial cuts scatter petals that briefly obscure the landing. |
| W119 | Sap Tap | Spear | Uncommon | Sap House | A thrust into a vine draws sap that slows the next enemy hit. |
| W120 | Rook’s Nest | Longbow | Rare | Root Chapel | Attach an audible decoy to a moving target’s equipment. |
| W121 | Briar Rose | Thorn whip | Epic | Briar Manor | Hold a snared target in place at the cost of Ren’s movement. |
| W122 | Memory Leaf | War fan | Rare | Local quest | A fan parry reveals the real attacker among magical doubles. |
| W123 | Pruner’s Moon | Sickle | Rare | Bounty hunt | Sever a healing tether to pass a small heal to a nearby ally. |
| W124 | Honeycomb | Mace | Uncommon | Smith commission | A charged swing leaves a sticky patch on an enemy shield. |
| W125 | Seed Vault | Sling | Rare | Hidden cache | A missed seed sprouts a temporary climbable vine on marked soil. |
| W126 | Mourner | Throwing knives | Rare | Marksman trial | A quiet hit on an alarm rope delays the next bell strike. |
| W127 | Blood Plum | Curved sword | Epic | Regional trial | Sheathing after a perfect dodge draws an arc behind Ren. |

## 42   Mirror Coast

Weapons 128–139    /    Two boss trophies, four guarded racks and 6 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W128 | Sun Lance | Lance | Epic | The Lensmaker | Noon focuses a beam through the last enemy pierced. |
| W129 | Coral Buckler | Buckler | Epic | Reef Knight | Breakwater absorbs a volley and returns it as piercing shards. |
| W130 | Ternwing | Shortbow | Uncommon | Tern Rock | A shot at the top of a jump briefly steadies midair aim. |
| W131 | Quicksilver | Cutlass | Uncommon | Silver Docks | A timed feint swaps the direction of the next slash. |
| W132 | Beacon Glass | Lens staff | Rare | Beacon Tower | Bank a beam from a puzzle mirror to dispel a false wall. |
| W133 | Mirror Guard | Kite shield | Epic | Tidal Palace | A reflected spell briefly copies its element onto the shield. |
| W134 | Lighthouse Key | Glaive | Rare | Local quest | Spin the blade to focus a beacon on a distant receiver. |
| W135 | Foam Runner | Twin sabers | Rare | Bounty hunt | A wave-backed dash carries both blades through a low stance. |
| W136 | Silver Thread | Needle sword | Uncommon | Smith commission | Trace a thin mark that redirects the next echo to that point. |
| W137 | Moon Pool | Chakram | Rare | Hidden cache | Throw across still water to split the returning disc’s reflection. |
| W138 | Gull’s Luck | Sling | Rare | Marksman trial | Skip a stone over the surface to strike a floating target twice. |
| W139 | Far Shore | Greatbow | Epic | Regional trial | A fully drawn signal shot calls a friendly ferry to a marked pier. |

## 43   Stillwater Reach

Weapons 140–150    /    Two boss trophies, four guarded racks and 5 local rewards.

| ID | Weapon | Family | Rarity | Acquisition | Signature |
|---|---|---|---|---|---|

| W140 | Quill Saber | Saber | Epic | The Archivist | Marginalia traces a slash that can be redrawn at a new angle. |
| W141 | Balance Scales | Scales | Epic | Keeper of Fares | Equal Weight trades half of current guard for a matching shockwave. |
| W142 | Night Watch | Lantern staff | Uncommon | Reed Lookout | Plant a light that warns of approaching spirits while Ren fights. |
| W143 | Broken Yoke | Axe | Uncommon | Pilgrim Pens | A heavy attack breaks marked prisoner chains without harming captives. |
| W144 | Bookbinder | Chain blade | Rare | Ledger Hall | A looping slash closes an enemy’s open spellbook. |
| W145 | Pale Margin | Longsword | Epic | Perimeter Wall | A last-moment sidestep records the attacker’s next windup in ink. |
| W146 | Lost Fare | Coin sling | Rare | Local quest | A chiming coin pulls an investigating patrol toward a second sound. |
| W147 | Debt Collector | Mace | Rare | Bounty hunt | Bank a guarded hit, then cash it in against the attacker’s posture. |
| W148 | Boatwright | Oar blade | Uncommon | Smith commission | Sweep a small boat sideways while keeping the enemy in view. |
| W149 | Paper Crane | Throwing knives | Rare | Hidden cache | A folded blade circles a marked spot before descending. |
| W150 | Final Witness | Longbow | Rare | Marksman trial | A successful rescue primes a shot that knocks down a pursuer. |

## 44   World atlas

Plan for 60 km² of reachable land across two shores. Keep the cities compact and give the longest rides to Cedar Vale and the Ochre Expanse. This route diagram shows connections, not distance.

| ID | Region | Land (km²) | Hidden shrines | Terrain |
|---|---|---:|---:|---|
| 01 | Crownreach | 4 | 8 | Canal roofs and ferry lanes |
| 02 | Cedar Vale | 7 | 13 | Cedar ridges and hunting trails |
| 03 | Drowned Harbor | 5 | 10 | Flooded quays and seawalls |
| 04 | The Ash Steps | 5 | 10 | Furnace terraces and mine roads |
| 05 | White Crown | 6 | 11 | Snow passes and cliff paths |
| 06 | The Hanging Court | 3 | 6 | Ruined courts and raised spans |
| 07 | Reed Delta | 5 | 10 | Levees and reed marshes |
| 08 | Ochre Expanse | 8 | 15 | Salt flats and caravan roads |
| 09 | Basalt March | 5 | 10 | Quarry lifts and fault trails |
| 10 | Orchard of Names | 5 | 10 | Root bridges and orchard paths |
| 11 | Mirror Coast | 4 | 7 | Cliff roads and beacon towers |
| 12 | Stillwater Reach | 3 | 6 | Lake shore and archive yards |

### Travel routes

- 01 ↔ 02 · road · Open

- 02 ↔ 03 · road · Open

- 03 ↔ 05 · road · Open

- 01 ↔ 04 · road · Open

- 04 ↔ 05 · road · Open

- 05 ↔ 06 · road · Restore the first five bells and raise the bridge.

- 06 ↔ 07 · aqueduct · Defeat the Gate Sculptor.

- 07 ↔ 08 · road · Open

- 08 ↔ 09 · road · Open

- 09 ↔ 12 · road · Restore the five second-shore bells.

- 07 ↔ 10 · road · Open

- 10 ↔ 11 · road · Open

- 11 ↔ 12 · road · Restore the five second-shore bells.

- 09 ↔ 11 · road · Open

- 12 → 06 · return ferry · Defeat the Archivist and Keeper of Fares. Return to the Last Ferryman.

### Crossing the water
The aqueduct connects 06 and 07 after the Gate Sculptor falls. After both bosses in 12, take a one-way ferry from 12 to 06 for the final duel. The aqueduct stays open in both directions.

### Measure the routes
Place 58 hidden shrines per shore, separate from one fast-travel shrine per region. Time dry and wet rides, confirm all 48 outposts are reachable and report actual area per region beside its target.
