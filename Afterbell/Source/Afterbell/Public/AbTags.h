#pragma once
#include "NativeGameplayTags.h"

/** Mutually exclusive states of a character. One Act tag and one Gait tag are present at any time. */
namespace AbTags
{
	AFTERBELL_API FGameplayTag Act(uint8 Value);
	AFTERBELL_API FGameplayTag Gait(uint8 Value);
	/** Surface tags for hand-placed scenery. Add them to a component's Tags: Rough, NoClimb, Beam, Wire, Mirror, Water, Hot. */
	AFTERBELL_API uint32 SurfaceBits(const TArray<FName>& Tags);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Awakened);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_InFight);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invulnerable);
}
