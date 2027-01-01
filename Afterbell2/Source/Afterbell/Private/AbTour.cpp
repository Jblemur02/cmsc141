#include "AbTour.h"
#include "AbConvert.h"
#include "AbHost.h"
#include "AssetCompilingManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

/** A whole set of armor, found, upgraded and worn. */
static void PutOn(FAbCore& C, int32 Set, int32 Rank)
{
	ab::Wardrobe& Own = C.Game.prog.wardrobe;
	for (int32 P = 0; P < ab::kGearSlots; ++P)
	{
		Own.Grant(static_cast<ab::ArmorSet>(Set), static_cast<ab::GearSlot>(P));
		Own.Wear(static_cast<ab::ArmorSet>(Set), static_cast<ab::GearSlot>(P));
		Own.rank[Set][P] = static_cast<int8>(FMath::Clamp(Rank, 0, ab::kTopRank));
	}
}

bool UAbTour::Wanted()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return FParse::Param(FCommandLine::Get(), TEXT("AfterbellTour"));
#endif
}
bool UAbTour::ShouldCreateSubsystem(UObject* Outer) const { const UWorld* World = Cast<UWorld>(Outer); return Wanted() && World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer); }
TStatId UAbTour::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UAbTour, STATGROUP_Tickables); }

void UAbTour::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	Host = UAbHost::Get(&World);
	if (!Host || !Host->Ready()) { UE_LOG(LogAfterbell, Error, TEXT("Tour: the game is not ready. %s"), Host ? *Host->Problem() : TEXT("No host.")); return; }
	IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("Tour")), true);
	if (IConsoleVariable* Cap = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) { Cap->Set(60, ECVF_SetByCode); }
	Plan();
	At = 0;
	Host->Pilot = [this](FAbCore& C) { if (Stops.IsValidIndex(At) && bEntered && Stops[At].Drive) { Stops[At].Drive(C, Spent); } };
}

void UAbTour::Deinitialize()
{
	if (Host) { Host->Pilot = nullptr; }
	Super::Deinitialize();
}

void UAbTour::Plan()
{
	const auto Add = [this](const TCHAR* Name, float Seconds, TFunction<void(FAbCore&)> Enter, TFunction<void(FAbCore&, float)> Drive = nullptr) { Stops.Add({Name, Seconds, MoveTemp(Enter), MoveTemp(Drive)}); };
	const auto Go = [](FAbCore& C, const ab::Vec3& To, float Yaw) { C.Screens.Home(ab::Page::None); C.Game.duel.EndBoss(); C.Game.duel.ClearFoes(); if (C.Game.stride.Riding()) { C.Pad.mount = true; } C.Game.atShrine.clear(); C.Game.travelTo = To; C.Game.travelYaw = Yaw; C.Game.travelling = true; };
	const auto Run = [](FAbCore& C, float) { C.Pad.move = ab::YawDir(C.Game.lens.yaw); C.Pad.sprint = true; };
	const auto Fight = [](FAbCore& C, float T)
	{
		const ab::Fighter* Near = nullptr;
		for (const ab::Fighter& F : C.Game.duel.foes) { if (F.Alive() && (!Near || ab::Dist2D(F.pos, C.Game.stride.pos) < ab::Dist2D(Near->pos, C.Game.stride.pos))) { Near = &F; } }
		if (!Near) { return; }
		const ab::Vec3 Way = Near->pos - C.Game.stride.pos;
		C.Game.lock.id = Near->id;
		if (ab::Len2D(Way) > 190.f) { C.Pad.move = ab::Norm(ab::Flat(Way)); C.Pad.sprint = ab::Len2D(Way) > 600.f; }
		else { C.Pad.light = FMath::Fmod(T, 0.5f) < 0.05f; }
	};
	const auto Page = [](ab::Page P) { return [P](FAbCore& C) { C.Screens.Home(P); }; };

	// -AfterbellViews=<file> stands the hero at chosen places instead: one line each, name, metres north, metres east, yaw, pitch.
	FString ViewFile;
	if (FParse::Value(FCommandLine::Get(), TEXT("AfterbellViews="), ViewFile))
	{
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *ViewFile);
		Add(TEXT("title"), 2.f, nullptr);
		Add(TEXT("intro"), 2.f, [](FAbCore& C) { C.Screens.wants.push_back({ab::Want::New, 0}); });
		Add(TEXT("start"), 3.f, [](FAbCore& C) { C.Game.SkipIntro(); C.Game.duel.invincible = true; });
		for (const FString& Line : Lines)
		{
			TArray<FString> W;
			Line.ParseIntoArrayWS(W);
			if (W.Num() < 5) { continue; }
			const float X = FCString::Atof(*W[1]) * 100.f, Y = FCString::Atof(*W[2]) * 100.f, Yaw = FCString::Atof(*W[3]), Pitch = FCString::Atof(*W[4]);
			// Words after the numbers: run, fight, front (seen from the front), close (through a long lens), horse (Sable is called and waits),
			// ride (and is ridden), arm=<weapon id> (carries that ranged weapon), draw (has it in the hand), aim (at the shoulder), shoot (fires just
			// before the picture), load (is in the middle of a reload), bolt (lightning at the nearest enemy just before the picture), dial (the element wheel is open), watch (the camera
			// follows the nearest enemy), crouch, slay (takes the takedown that is on offer near the end). up= looks for ground that many metres
			// higher, on roofs and towers. turn=, for= and fov= set how far the hero faces away from the camera, how long to wait and how wide to look.
			// wear=0 and so on puts a whole set of armor on him, rank= how far it is upgraded.
			// mount=1 to 5 takes Bracken, Rill, Flint, Slate or Veil instead of Sable, won or not.
			const auto Says = [&W](const TCHAR* Word) { for (int32 I = 5; I < W.Num(); ++I) { if (W[I] == Word) { return true; } } return false; };
			const auto Reads = [&W](const TCHAR* Word, float Else) { for (int32 I = 5; I < W.Num(); ++I) { if (W[I].StartsWith(Word)) { return static_cast<float>(FCString::Atof(*W[I].Mid(FCString::Strlen(Word)))); } } return Else; };
			const bool bFight = Says(TEXT("fight")), bRun = Says(TEXT("run")), bRide = Says(TEXT("ride")), bHorse = bRide || Says(TEXT("horse")), bBolt = Says(TEXT("bolt")), bDial = Says(TEXT("dial")), bWatch = Says(TEXT("watch")), bCrouch = Says(TEXT("crouch")), bSlay = Says(TEXT("slay"));
			const bool bAim = Says(TEXT("aim")), bShoot = Says(TEXT("shoot")), bLoad = Says(TEXT("load")), bDraw = bAim || bShoot || bLoad || Says(TEXT("draw"));
			std::string Arm;
			for (const FString& Word : W) { if (Word.StartsWith(TEXT("arm="))) { Arm = AbFrom::Str(Word.Mid(4)); } }
			const float Up = Reads(TEXT("up="), 0.f) * 100.f;
			const float Fov = Reads(TEXT("fov="), Says(TEXT("close")) ? 17.f : 0.f), Faces = Yaw + Reads(TEXT("turn="), Says(TEXT("front")) ? 180.f : 0.f);
			const float Wait = Reads(TEXT("for="), bRide ? 9.f : bHorse ? 6.f : bFight ? 5.f : 3.f);
			const int32 Animal = FMath::Clamp(FMath::RoundToInt32(Reads(TEXT("mount="), 0.f)), 0, ab::kMounts - 1);
			const int32 Wears = FMath::RoundToInt32(Reads(TEXT("wear="), -1.f)), Rank = FMath::RoundToInt32(Reads(TEXT("rank="), 10.f));
			Add(*W[0], Wait, [Go, X, Y, Faces, Fov, Up, Arm, Wears, Rank](FAbCore& C)
				{
					if (Wears >= 0 && Wears < ab::kSets) { PutOn(C, Wears, Rank); }
					if (const ab::Weapon Gun = ab::FindArm(Arm); ab::IsRanged(Gun))
					{
						C.Game.prog.Grant(Gun); C.Game.prog.ranged = Gun; C.Game.prog.quiver.undone[static_cast<int>(Gun)] = 0;
						C.Game.prog.quiver.Of(ab::GetRanged(Gun).ammo) = 12;
					}
					Go(C, ab::Vec3(X, Y, C.Map.Ground(ab::Vec3(X, Y, ab::World::Height(X, Y) + 300.f + Up), 600.f) + 20.f), Faces);
					if (IConsoleVariable* Lens = IConsoleManager::Get().FindConsoleVariable(TEXT("ab.Fov"))) { Lens->Set(Fov, ECVF_SetByCode); }
				},
				[=](FAbCore& C, float T)
				{
					ab::Game& G = C.Game;
					if (bHorse && !G.stride.Riding())
					{
						if (!G.steed.Out()) { G.prog.mounts |= 1u << Animal; G.prog.mount = static_cast<ab::Mount>(Animal); }
						const bool bNear = bRide && G.steed.state == ab::Ride::Waiting;
						C.Pad.mount = (T > 0.4f && !G.steed.Out()) || (bNear && FMath::Fmod(T, 0.4f) < 0.03f);
						if (bNear && ab::Dist2D(G.steed.pos, G.stride.pos) > 180.f) { C.Pad.move = ab::Norm(ab::Flat(G.steed.pos - G.stride.pos)); }
					}
					if (bRun || (bRide && G.stride.Riding())) { C.Pad.move = ab::YawDir(Faces); C.Pad.sprint = true; }
					if (bFight) { Fight(C, T); }
					if (bDraw)
					{
						// Fired or half loaded exactly when the picture is taken.
						const ab::RangedDef& D = ab::GetRanged(G.prog.ranged);
						const bool bPulls = ab::Pulls(D.style);
						const float Shot = bLoad ? 2.2f : Wait - 0.06f;
						C.Pad.ranged = T > 0.8f && !G.duel.hero.drawn && FMath::Fmod(T, 0.5f) < 0.03f;
						C.Pad.guard = (bAim || bShoot || (bLoad && T < Shot + 0.3f)) && T > 1.2f;
						C.Pad.lightHeld = bPulls && T > 1.4f && (bAim || T < Shot);
						C.Pad.light = bPulls ? T > 1.4f && T < 1.44f : (bShoot || bLoad) && T > Shot && T < Shot + 0.04f;
						C.Pad.reload = bLoad && T > Shot + 0.6f && G.duel.hero.act == ab::Act::Free;
					}
					if (bCrouch) { C.Pad.slide = !G.stride.crouched && T > 0.6f && FMath::Fmod(T, 0.5f) < 0.03f; }
					if (bSlay) { C.Pad.takedown = T > Wait - 0.75f && T < Wait - 0.70f; }
					if (bBolt) { C.Pad.cast = T > Wait - 0.14f && T < Wait - 0.10f; }
					if (bDial) { C.Pad.wheel = T > 0.5f ? 1 : 0; C.Pad.pointX = T < 1.f ? 0.03f : 0.f; }
					if (bWatch)
					{
						const ab::Fighter* Near = nullptr;
						for (const ab::Fighter& F : G.duel.foes) { if (F.Alive() && (!Near || ab::Dist2D(F.pos, G.stride.pos) < ab::Dist2D(Near->pos, G.stride.pos))) { Near = &F; } }
						if (Near) { G.lens.yaw = ab::DirYaw(Near->pos - G.stride.pos) + 15.f; G.lens.pitch = Pitch; }
					}
					else if (!bFight) { G.lens.yaw = Yaw; G.lens.pitch = Pitch; }
				});
		}
		return;
	}
	Add(TEXT("title"), 4.f, nullptr);
	Add(TEXT("slots"), 1.5f, Page(ab::Page::Slots));
	Add(TEXT("intro"), 3.f, [](FAbCore& C) { C.Screens.wants.push_back({ab::Want::New, 0}); });
	Add(TEXT("start"), 3.f, [](FAbCore& C) { C.Game.SkipIntro(); C.Game.duel.invincible = true; });
	Add(TEXT("run"), 2.5f, nullptr, Run);
	Add(TEXT("jump"), 0.45f, nullptr, [Run](FAbCore& C, float T) { Run(C, T); C.Pad.jump = T < 0.05f; C.Pad.jumpHeld = true; });
	Add(TEXT("fight-start"), 2.f, [Go](FAbCore& C) { for (const ab::Encounter& E : C.Map.encounters) { if (E.id == "market-watch") { Go(C, E.pos + ab::Vec3(0.f, -900.f, 60.f), 90.f); return; } } }, Fight);
	Add(TEXT("fight-1"), 1.6f, nullptr, Fight);
	Add(TEXT("fight-2"), 1.3f, nullptr, Fight);
	for (const char* Id : {"shrine-crownreach", "shrine-cedar", "shrine-harbor", "shrine-ash", "shrine-white", "shrine-court"})
	{
		const std::string Shrine = Id;
		Add(*AbTo::Str(Shrine), 3.f, [Go, Shrine](FAbCore& C) { if (const ab::Thing* T = C.Map.FindThing(Shrine)) { Go(C, T->pos + ab::Vec3(250.f, 0.f, 60.f), 90.f); } });
		Add(*(AbTo::Str(Shrine) + TEXT("-back")), 2.f, [](FAbCore& C) { C.Game.lens.yaw += 180.f; });
	}
	for (int32 I = 0; I < ab::kBosses; I += 3)
	{
		Add(*FString::Printf(TEXT("arena-%d"), I), 4.f, [Go, I](FAbCore& C) { const ab::Arena& A = C.Map.arenas[I]; Go(C, A.pos + ab::Vec3(-700.f, 0.f, 60.f), 0.f); }, Fight);
	}
	Add(TEXT("menu-pause"), 1.5f, Page(ab::Page::System));
	Add(TEXT("menu-skills"), 1.5f, Page(ab::Page::Skills));
	Add(TEXT("menu-map"), 1.5f, Page(ab::Page::Map));
	Add(TEXT("menu-journal"), 1.5f, Page(ab::Page::Journal));
	Add(TEXT("menu-arts"), 1.5f, Page(ab::Page::Arts));
	Add(TEXT("menu-trophies"), 1.5f, Page(ab::Page::Trophies));
	Add(TEXT("menu-gear"), 1.5f, Page(ab::Page::Gear));
	Add(TEXT("menu-options"), 1.5f, Page(ab::Page::Options));
	Add(TEXT("menu-keys"), 1.5f, Page(ab::Page::Keys));
	// Every set of armor in the window of the gear page, with all its fittings.
	for (int32 I = 0; I < ab::kSets; ++I)
	{
		Add(*FString::Printf(TEXT("armor-%02d"), I), 3.f, [I](FAbCore& C)
		{
			PutOn(C, I, 10);
			C.Screens.Home(ab::Page::Gear);
		});
	}
}

/** The world has streamed in, and in the editor's version of the game no shader or mesh is still being made. */
bool UAbTour::Settled() const
{
	const FAbCore& C = Host->Core();
	if (C.Game.travelling || (C.Game.phase != ab::Phase::Title && !Host->GroundReady())) { return false; }
#if WITH_EDITOR
	return FAssetCompilingManager::Get().GetNumRemainingAssets() == 0;
#else
	return true;
#endif
}

void UAbTour::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Stops.IsValidIndex(At)) { return; }
	FAbCore& C = Host->Core();
	const FStop& Stop = Stops[At];
	if (!bEntered) { if (Stop.Enter) { Stop.Enter(C); } bEntered = true; bAsked = false; Spent = Loading = Slowest = 0.f; Frames = 0; return; }
	if (Spent == 0.f && !Settled() && Loading < 600.f) { Loading += DeltaTime; return; }
	Spent += DeltaTime; ++Frames; Slowest = FMath::Max(Slowest, DeltaTime);
	if (Spent < Stop.Seconds) { return; }
	if (!bAsked)
	{
		// The picture is taken at the end of this frame, so the next stop starts on the frame after.
		bAsked = true;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Tour") / FString::Printf(TEXT("%02d-%s.png"), At + 1, *Stop.Name));
		FScreenshotRequest::RequestScreenshot(File, true, false);
		const ab::Vec3 P = C.Game.stride.pos;
		UE_LOG(LogAfterbell, Display, TEXT("Tour: %02d %s at %.0f %.0f %.0f, ground %.0f, phase %d, foes %d, loaded in %.1f s, %.0f frames a second, slowest %.0f ms"), At + 1, *Stop.Name, P.x, P.y, P.z,
			C.Map.Ground(P + ab::Vec3(0.f, 0.f, 80.f), 5000.f), static_cast<int32>(C.Game.phase), static_cast<int32>(C.Game.duel.foes.size()), Loading, static_cast<float>(Frames) / FMath::Max(Spent, 0.001f), Slowest * 1000.f);
		return;
	}
	bEntered = false;
	if (++At >= Stops.Num())
	{
		UE_LOG(LogAfterbell, Display, TEXT("Tour: finished"));
		UKismetSystemLibrary::QuitGame(GetWorld(), GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
	}
}
