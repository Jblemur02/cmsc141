#include "AbTags.h"
#include "ab/Stride.h"

namespace AbTags
{
	UE_DEFINE_GAMEPLAY_TAG(State_Awakened, "State.Awakened");
	UE_DEFINE_GAMEPLAY_TAG(State_InFight, "State.InFight");
	UE_DEFINE_GAMEPLAY_TAG(State_Invulnerable, "State.Invulnerable");

	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Free, "State.Act.Free");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Attack, "State.Act.Attack");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Charge, "State.Act.Charge");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Guard, "State.Act.Guard");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Dodge, "State.Act.Dodge");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Roll, "State.Act.Roll");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Stagger, "State.Act.Stagger");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_GuardBroken, "State.Act.GuardBroken");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Heal, "State.Act.Heal");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Cast, "State.Act.Cast");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Pincer, "State.Act.Pincer");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Awaken, "State.Act.Awaken");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Sheathe, "State.Act.Sheathe");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Aim, "State.Act.Aim");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Reload, "State.Act.Reload");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Rush, "State.Act.Rush");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Reel, "State.Act.Reel");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Lifted, "State.Act.Lifted");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Suspended, "State.Act.Suspended");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Exposed, "State.Act.Exposed");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Dead, "State.Act.Dead");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Act_Dormant, "State.Act.Dormant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Ground, "State.Gait.Ground");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Air, "State.Gait.Air");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Slide, "State.Gait.Slide");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Roll, "State.Gait.Roll");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Vault, "State.Gait.Vault");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Climb, "State.Gait.Climb");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Ledge, "State.Gait.Ledge");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Mantle, "State.Gait.Mantle");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_WallRun, "State.Gait.WallRun");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Swing, "State.Gait.Swing");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Dash, "State.Gait.Dash");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Cloud, "State.Gait.Cloud");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Hook, "State.Gait.Hook");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Swim, "State.Gait.Swim");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(Gait_Ride, "State.Gait.Ride");

	FGameplayTag Act(uint8 Value)
	{
		switch (static_cast<ab::Act>(Value))
		{
		case ab::Act::Free: return Act_Free;
		case ab::Act::Attack: return Act_Attack;
		case ab::Act::Charge: return Act_Charge;
		case ab::Act::Guard: return Act_Guard;
		case ab::Act::Dodge: return Act_Dodge;
		case ab::Act::Roll: return Act_Roll;
		case ab::Act::Stagger: return Act_Stagger;
		case ab::Act::GuardBroken: return Act_GuardBroken;
		case ab::Act::Heal: return Act_Heal;
		case ab::Act::Cast: return Act_Cast;
		case ab::Act::Pincer: return Act_Pincer;
		case ab::Act::Awaken: return Act_Awaken;
		case ab::Act::Sheathe: return Act_Sheathe;
		case ab::Act::Aim: return Act_Aim;
		case ab::Act::Reload: return Act_Reload;
		case ab::Act::Rush: return Act_Rush;
		case ab::Act::Reel: return Act_Reel;
		case ab::Act::Lifted: return Act_Lifted;
		case ab::Act::Suspended: return Act_Suspended;
		case ab::Act::Exposed: return Act_Exposed;
		case ab::Act::Dead: return Act_Dead;
		case ab::Act::Dormant: return Act_Dormant;
		default: return Act_Free;
		}
	}
	FGameplayTag Gait(uint8 Value)
	{
		switch (static_cast<ab::Gait>(Value))
		{
		case ab::Gait::Ground: return Gait_Ground;
		case ab::Gait::Air: return Gait_Air;
		case ab::Gait::Slide: return Gait_Slide;
		case ab::Gait::Roll: return Gait_Roll;
		case ab::Gait::Vault: return Gait_Vault;
		case ab::Gait::Climb: return Gait_Climb;
		case ab::Gait::Ledge: return Gait_Ledge;
		case ab::Gait::Mantle: return Gait_Mantle;
		case ab::Gait::WallRun: return Gait_WallRun;
		case ab::Gait::Swing: return Gait_Swing;
		case ab::Gait::Dash: return Gait_Dash;
		case ab::Gait::Cloud: return Gait_Cloud;
		case ab::Gait::Hook: return Gait_Hook;
		case ab::Gait::Swim: return Gait_Swim;
		case ab::Gait::Ride: return Gait_Ride;
		default: return Gait_Ground;
		}
	}

	uint32 SurfaceBits(const TArray<FName>& Tags)
	{
		struct FKnown { const TCHAR* Name; uint32 Bit; };
		static const FKnown Known[] = {
			{TEXT("Rough"), ab::ST_Rough}, {TEXT("NoClimb"), ab::ST_NoClimb}, {TEXT("Beam"), ab::ST_Beam}, {TEXT("Wire"), ab::ST_Wire},
			{TEXT("Mirror"), ab::ST_Mirror}, {TEXT("Water"), ab::ST_Water}, {TEXT("Hot"), ab::ST_Hot},
			{TEXT("Mud"), ab::ST_Mud}, {TEXT("Sand"), ab::ST_Sand}, {TEXT("Scree"), ab::ST_Scree}, {TEXT("Shallow"), ab::ST_Shallow}, {TEXT("Trail"), ab::ST_Trail}, {TEXT("Ice"), ab::ST_Ice}};
		uint32 Bits = 0;
		for (const FName& Tag : Tags) { for (const FKnown& K : Known) { if (Tag == FName(K.Name)) { Bits |= K.Bit; } } }
		return Bits;
	}
}
