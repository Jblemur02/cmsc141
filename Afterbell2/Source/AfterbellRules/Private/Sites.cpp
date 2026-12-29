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
		{"crown-vault", "Crown Vault", R::HangingCourt, C::Fortress, 1240.f, 940.f, "The vault is empty except for a crown the size of a child's head, and a note: not yet.", "Archivist Pell", "Goldsmith Ravi"}};
	return t[i];
}
} // namespace ab
