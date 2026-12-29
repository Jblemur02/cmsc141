#include "Sites.h"

namespace ab
{
const SiteSpot& Spot(int i)
{
	using R = Region; using C = Camp;
	static const SiteSpot t[kSpots] = {
		{"potters-yard", "Potters' Yard", R::Crownreach, C::Supply, -296.f, 64.f, "Forty jars, each with a name scratched under the glaze. The garrison was using them for lamp oil.", "Potter Hana", "Kiln-hand Jiro"},
		{"east-tollhouse", "East Tollhouse", R::Crownreach, C::Checkpoint, 364.f, 16.f, "The toll book charges carts by the wheel and mourners by the head. Mourners stopped coming in the spring.", "Carter Wen", "Wheelwright Suo"},
		{"lion-gate", "Lion Gate", R::Crownreach, C::Fortress, -44.f, -284.f, "The order is sealed by the Regent himself: let the ferry leave, and let nobody ask who is on it.", "Gate steward Rin", "Armorer Tao"},
		{"beech-blind", "Beech Blind", R::CedarVale, C::Lookout, 328.f, 844.f, "Tally marks on the post count deer until midwinter. After that they count people.", "Forager Nell", "Bowyer Ash"},
		{"rope-mill", "Rope Mill", R::CedarVale, C::Supply, 280.f, 700.f, "Every coil is tagged for the harbor. The knots on the last one were tied by a child.", "Roper Lin", "Splicer Dov"},
		{"stag-crossing", "Stag Crossing", R::CedarVale, C::Checkpoint, 112.f, 820.f, "The soldiers left bread for the stag each night. The bread is still here, and so are the hoof marks.", "Drover Mei", "Farrier Colm"},
		{"hollow-cedar", "Hollow Cedar", R::CedarVale, C::Fortress, 292.f, 568.f, "They cut the oldest tree for its heart and found a bell grown into the wood. It has not rung since.", "Warden Ila", "Woodwright Bram"},
		{"salt-pier", "Salt Pier", R::DrownedHarbor, C::Lookout, -1028.f, 280.f, "A line of shoes along the wall, sorted by size, all of them dry.", "Salter Goro", "Netmaker Una"},
		{"tar-sheds", "Tar Sheds", R::DrownedHarbor, C::Supply, -1196.f, 124.f, "Hull tar for nineteen boats. The harbor has not had nineteen boats in ten years.", "Caulker Pim", "Tarman Holt"},
		{"tide-chain", "Tide Chain", R::DrownedHarbor, C::Checkpoint, -1280.f, -32.f, "The chain was raised to keep something out. Scratches on the inner side say it was already in.", "Chainwarden Sefa", "Anchorsmith Odo"},
		{"north-arsenal", "North Arsenal", R::DrownedHarbor, C::Fortress, -764.f, 124.f, "Matchlocks packed in straw, never fired. The powder was sold to pay for lanterns.", "Quartermaster Ise", "Gunsmith Marek"},
		{"slag-watch", "Slag Watch", R::AshSteps, C::Lookout, 340.f, -968.f, "The watch log says 'glow, no sound' on forty nights and 'sound, no glow' on the last.", "Cinder-picker Yua", "Tinker Rolf"},
		{"coal-ramp", "Coal Ramp", R::AshSteps, C::Supply, 172.f, -1160.f, "Payslips for miners who died in the first collapse. Somebody has been signing for them.", "Coalman Deng", "Ramp-smith Edda"},
		{"chain-furnace", "Chain Furnace", R::AshSteps, C::Checkpoint, -68.f, -944.f, "One link in ten is cast hollow, with a prayer inside. The Saint never found out.", "Founder Kesi", "Chainsmith Orin"},
		{"black-crucible", "Black Crucible", R::AshSteps, C::Fortress, 904.f, -764.f, "The mould on the table is for a face. You know the face. It is hers.", "Glassblower Noor", "Crucible-smith Aldo"},
		{"snow-shelf", "Snow Shelf", R::WhiteCrown, C::Lookout, 1312.f, -344.f, "Two cups, one stove, and a letter that begins: if the pass opens, do not wait for me.", "Pilgrim Sana", "Sledwright Per"},
		{"wool-camp", "Wool Camp", R::WhiteCrown, C::Supply, 1360.f, -140.f, "Blankets for two hundred. The roll call stops at eighty, and the fire was fed with the rest.", "Weaver Ada", "Shear-smith Tor"},
		{"choir-post", "Choir Post", R::WhiteCrown, C::Checkpoint, 1456.f, -452.f, "Sheet music with every note rubbed out. In the margin: sing it anyway.", "Cantor Lio", "Bell-tuner Vess"},
		{"avalanche-wall", "Avalanche Wall", R::WhiteCrown, C::Fortress, 1036.f, -68.f, "The Marshal had the wall built facing the city, not the mountain.", "Guide Hedda", "Icewright Stig"},
		{"kite-perch", "Kite Perch", R::HangingCourt, C::Lookout, 1132.f, 832.f, "A kite with a lantern in it. From below it would look like one more island, or one more soul.", "Kitemaker Bao", "Reed-smith Fen"},
		{"cloud-winch", "Cloud Winch", R::HangingCourt, C::Supply, 892.f, 736.f, "The winch log counts loads going up. Nothing in it ever came back down.", "Hauler Juno", "Winchwright Sol"},
		{"suspended-yard", "Suspended Yard", R::HangingCourt, C::Checkpoint, 700.f, 724.f, "Stone blocks hang here on ropes, waiting for a stair that was never drawn.", "Mason Tully", "Rigger Anouk"},
		{"crown-vault", "Crown Vault", R::HangingCourt, C::Fortress, 1240.f, 940.f, "The vault is empty except for a crown the size of a child's head, and a note: not yet.", "Archivist Pell", "Goldsmith Ravi"},
		// The second shore.
		{"eel-rack", "Eel Rack", R::ReedDelta, C::Lookout, 539.f, 2630.f, "The eels were counted twice a day and the watch once a week. Two men are missing. No eels are.", "Eel-wife Tamsin", "Trap-smith Oke"},
		{"dye-barges", "Dye Barges", R::ReedDelta, C::Supply, -222.f, 2714.f, "Three barges of indigo, held for a tax nobody has written yet. The river below them runs blue.", "Dyer Imre", "Vat-smith Lotte"},
		{"flood-locks", "Flood Locks", R::ReedDelta, C::Checkpoint, 422.f, 3176.f, "The lock is opened for paper and shut for people. The keeper's log calls both of them cargo.", "Lockhand Suri", "Sluicewright Benno"},
		{"heron-fort", "Heron Fort", R::ReedDelta, C::Fortress, 58.f, 2740.f, "They built on the only dry island and drove off the herons. The herons stand on the roof and wait.", "Reed-cutter Mirel", "Glass-smith Tahl"},
		{"dry-well", "Dry Well", R::OchreExpanse, C::Lookout, -1378.f, 3642.f, "The bucket comes up with sand, and somebody still draws it every morning and writes down how much.", "Well-digger Sabir", "Tinker Oxana"},
		{"salt-pens", "Salt Pens", R::OchreExpanse, C::Supply, -1048.f, 3276.f, "Goats, tents and one harp, all with the same lead seal. The harp is listed under livestock.", "Drover Ilse", "Seal-cutter Nabil"},
		{"caravan-arch", "Caravan Arch", R::OchreExpanse, C::Checkpoint, -692.f, 2828.f, "Every caravan pays to pass under the arch. The way round it is flat, open and two hundred paces long.", "Tentmaker Rua", "Cartwright Emeka"},
		{"sun-bastion", "Sun Bastion", R::OchreExpanse, C::Fortress, -1556.f, 3592.f, "The banners here never face the same way. The captain had the wind arrested, and it is on the roll.", "Flagmaker Dunya", "Hide-smith Corvin"},
		{"lava-shelf", "Lava Shelf", R::BasaltMarch, C::Lookout, -1798.f, 4554.f, "A chair faces the sea and a second chair faces the first. Only one of them is worn.", "Kelp-picker Runa", "Rivet-man Osk"},
		{"mallet-works", "Mallet Works", R::BasaltMarch, C::Supply, -832.f, 4394.f, "Four hundred mallets, no handles. The order for handles went to a forest that is now a quarry.", "Quarrier Betje", "Mallet-smith Anders"},
		{"split-ravine", "Split Ravine", R::BasaltMarch, C::Checkpoint, -1544.f, 4388.f, "They shout across the fault to change the guard. For a month the answer has come before the question.", "Rope-walker Ines", "Boltmaker Haruk"},
		{"anvil-keep", "Anvil Keep", R::BasaltMarch, C::Fortress, -1114.f, 5244.f, "The anvil was here first. The walls were built because it would not move and the general would not leave it.", "Slate-trader Wim", "Anvil-smith Freya"},
		{"plum-blind", "Plum Blind", R::OrchardOfNames, C::Lookout, 1602.f, 2712.f, "Plum stones in a row along the rail, one for each name called out below. The row goes round twice.", "Fruit-seller Odile", "Pruner Jorn"},
		{"sap-house", "Sap House", R::OrchardOfNames, C::Supply, 1016.f, 3196.f, "Jars of sap, labelled by street. Under Weavers' Row it runs red, and they have taken the most from there.", "Tapper Milo", "Bark-smith Yesenia"},
		{"root-chapel", "Root Chapel", R::OrchardOfNames, C::Checkpoint, 1442.f, 3534.f, "The roots came through the roof and took the pews first. The service book is open at the page for guests.", "Sexton Aurel", "Hinge-smith Pia"},
		{"briar-manor", "Briar Manor", R::OrchardOfNames, C::Fortress, 1572.f, 3840.f, "A house with nineteen beds and one place laid for supper. The thorns were trained to grow inwards.", "Housekeeper Vesna", "Thornwright Eamon"},
		{"tern-rock", "Tern Rock", R::MirrorCoast, C::Lookout, 1626.f, 4788.f, "They signal the lighthouse every night. The lighthouse fell nine years ago, and it signals back.", "Egg-gatherer Sunniva", "Hook-smith Dag"},
		{"silver-docks", "Silver Docks", R::MirrorCoast, C::Supply, 1326.f, 5462.f, "No boat can reach this dock, and no boat has. The crates are here all the same, still wet.", "Salt-raker Paloma", "Mirror-smith Ilias"},
		{"beacon-tower", "Beacon Tower", R::MirrorCoast, C::Checkpoint, 1524.f, 5044.f, "The beacon is lit by day, to spoil the mirrors. At night they sit in the dark and listen for oars.", "Lamplighter Noa", "Lens-grinder Matteo"},
		{"tidal-palace", "Tidal Palace", R::MirrorCoast, C::Fortress, 1412.f, 5400.f, "Twice a day the floor becomes the sky. The garrison walks with its eyes shut and one hand on the wall.", "Pan-keeper Yusra", "Prism-smith Lucan"},
		{"reed-lookout", "Reed Lookout", R::StillwaterReach, C::Lookout, 132.f, 4956.f, "From here you can count the boats on the lake. He did, in pencil, until the pencil was a stub.", "Boat-folder Hanne", "Pin-smith Teo"},
		{"pilgrim-pens", "Pilgrim Pens", R::StillwaterReach, C::Supply, -120.f, 5680.f, "Numbered stakes, one to a pilgrim, down to the water. The numbers start again at every rope.", "Ferry-cook Amina", "Stake-smith Bruno"},
		{"ledger-hall", "Ledger Hall", R::StillwaterReach, C::Checkpoint, 504.f, 5704.f, "Names in, names out. In the last book the two columns are the same column.", "Copyist Ragna", "Clasp-smith Ovid"},
		{"perimeter-wall", "Perimeter Wall", R::StillwaterReach, C::Fortress, -400.f, 5192.f, "The wall is finished on the side that faces the lake. Whatever they feared, it was not coming from the road.", "Gate-widow Selene", "Wall-smith Kofi"}};
	return t[i];
}
} // namespace ab
