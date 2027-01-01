#pragma once
#include "ab/Figure.h"
#include "ab/Gear.h"
#include <array>
#include <string>
#include <vector>

namespace ab
{
/** What one point of a skinned body hangs from: up to four bones, and how much of it each has. Always 255 together. */
struct Pull { std::array<uint8_t, 4> which{}, much{}; };
/** All points of a body that share a surface. A name may have a tail after '@': for Ren the place a piece of armor can take, for armor the stage of its fittings. */
struct SkinSheet
{
	std::string name;
	std::vector<Vec3> pos, nrm;
	std::vector<Vec2> uv;
	std::vector<uint8_t> shade;
	std::vector<Pull> pull;
	std::vector<uint32_t> idx;
};
/** A skinned body the way the .abm files hold it: the bones it was modelled around, and its sheets at each level of detail. */
struct SkinBody
{
	std::vector<Frame3> bind;
	std::vector<std::vector<SkinSheet>> lods;
	size_t Triangles(int lod) const { size_t n = 0; for (const SkinSheet& s : lods[static_cast<size_t>(lod)]) { n += s.idx.size() / 3; } return n; }
};
AFTERBELLRULES_API bool ReadBody(const uint8_t* data, size_t size, SkinBody& out);
AFTERBELLRULES_API std::vector<uint8_t> WriteBody(const SkinBody& b);

/** The places on Ren that are hidden while a piece covers them. */
enum class Under : uint8_t { Face, Hair, Top, Sash, Fore, Wrist, Hand, Legs, Boot, Scarf, Count };
/** Cuts Ren's sheets at those places and names them after it. Also lays the loose ends of his belt on the cloth of the leg they hang before, so that no knee goes through them. */
AFTERBELLRULES_API void CutRen(SkinBody& ren);
/** The surface that a sheet is painted with: its name without the tail. */
AFTERBELLRULES_API std::string SurfaceOf(const std::string& sheet);
/** Whether a sheet of Ren shows under what he wears. `dress` as in Body: the set seen in each slot, or -1. */
AFTERBELLRULES_API bool RenShows(const std::string& sheet, const int8_t dress[kGearSlots]);
/** His teal scarf is tucked in under a chest piece that has a collar of its own. The two ends of it that fly behind him go with it. */
AFTERBELLRULES_API bool ScarfShows(const int8_t dress[kGearSlots]);
/** Whether a sheet of a piece shows at a stage of its fittings, 0 to 3. */
AFTERBELLRULES_API bool ArmorShows(const std::string& sheet, int fitting);
/** Name of the mesh of a piece. */
AFTERBELLRULES_API std::string ArmorName(ArmorSet s, GearSlot g);

struct Measures;
/** Makes the 80 pieces to measure, on Ren's own body and with its weights, so they bend as he does. Only the asset bake, the tests and the previews need it. */
class AFTERBELLRULES_API ArmorForge
{
public:
	/** `ren` must have been through CutRen. */
	explicit ArmorForge(const SkinBody& ren);
	~ArmorForge();
	ArmorForge(const ArmorForge&) = delete;
	ArmorForge& operator=(const ArmorForge&) = delete;
	SkinBody Make(ArmorSet s, GearSlot g) const;

private:
	Measures* on;
};
} // namespace ab
