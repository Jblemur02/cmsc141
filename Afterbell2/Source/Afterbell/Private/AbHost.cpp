#include "AbHost.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbSave.h"
#include "AbStage.h"
#include "AbTags.h"
#include "AbTile.h"
#include "AbTour.h"
#include "AbUserSettings.h"
#include "AbWindow.h"
#include "Components/PrimitiveComponent.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "WorldPartition/DataLayer/DataLayerManager.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include <algorithm>

// ---- Probe ----

/** The baked town, and the loose pieces the stage holds: the rules know both already. */
bool FAbProbe::Ours(const AActor* Actor) { return Actor && (Actor->IsA<AAbTile>() || Actor->IsA<AAbStage>()); }
bool FAbProbe::Ours(const FHitResult& Hit) { return Ours(Hit.GetActor()); }
uint32 FAbProbe::FloorTags(const FHitResult& Hit) const
{
	if (!Ours(Hit) && Hit.GetComponent()) { return AbTags::SurfaceBits(Hit.GetComponent()->ComponentTags); }
	const ab::Vec3 P = AbFrom::Vec(Hit.ImpactPoint);
	const ab::RayHit Down = Map->Ray(P + ab::Vec3(0.f, 0.f, 20.f), P - ab::Vec3(0.f, 0.f, 20.f));
	return Down.hit ? Down.tags : 0u;
}
ab::RayHit FAbProbe::Ray(const ab::Vec3& A, const ab::Vec3& B) const
{
	ab::RayHit Best = Map->Ray(A, B);
	const UWorld* W = World.Get();
	FHitResult Hit;
	if (W && W->LineTraceSingleByObjectType(Hit, AbTo::Vec(A), AbTo::Vec(B), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(AbRay), false)) && !Ours(Hit) && !Hit.bStartPenetrating
		&& (!Best.hit || Hit.Distance < Best.dist))
	{
		Best.hit = true; Best.pos = AbFrom::Vec(Hit.ImpactPoint); Best.normal = AbFrom::Vec(Hit.ImpactNormal); Best.dist = Hit.Distance; Best.tags = FloorTags(Hit);
	}
	return Best;
}
bool FAbProbe::Free(const ab::Vec3& Feet, float Radius, float Height) const
{
	if (!Map->Free(Feet, Radius, Height)) { return false; }
	const UWorld* W = World.Get();
	if (!W) { return true; }
	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(Radius, FMath::Max(Height * 0.5f, Radius));
	TArray<FOverlapResult> Found;
	W->OverlapMultiByObjectType(Found, AbTo::Vec(Feet) + FVector(0.0, 0.0, Height * 0.5), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Capsule, FCollisionQueryParams(SCENE_QUERY_STAT(AbFree), false));
	for (const FOverlapResult& O : Found) { if (O.GetActor() && !Ours(O.GetActor())) { return false; } }
	return true;
}
float FAbProbe::Ground(const ab::Vec3& From, float Drop) const
{
	const float Own = Map->Ground(From, Drop);
	const UWorld* W = World.Get();
	FHitResult Hit;
	const FVector A = AbTo::Vec(From);
	if (W && W->LineTraceSingleByObjectType(Hit, A, A - FVector(0.0, 0.0, Drop), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(AbGround), false)) && !Ours(Hit) && !Hit.bStartPenetrating)
	{
		return FMath::Max(Own, static_cast<float>(Hit.ImpactPoint.Z));
	}
	return Own;
}
float FAbProbe::Reach(const ab::Vec3& A, const ab::Vec3& B, float Radius) const
{
	const float Own = Map->Reach(A, B, Radius);
	const UWorld* W = World.Get();
	FHitResult Hit;
	if (W && W->SweepSingleByObjectType(Hit, AbTo::Vec(A), AbTo::Vec(B), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(Radius), FCollisionQueryParams(SCENE_QUERY_STAT(AbReach), false)) && !Ours(Hit) && !Hit.bStartPenetrating)
	{
		return FMath::Min(Own, Hit.Time);
	}
	return Own;
}

// ---- Host ----

const TCHAR* UAbHost::EventName(ab::Ev E)
{
	switch (E)
	{
	case ab::Ev::Swing: return TEXT("Swing");
	case ab::Ev::Hit: return TEXT("Hit");
	case ab::Ev::HeroHit: return TEXT("HeroHit");
	case ab::Ev::Block: return TEXT("Block");
	case ab::Ev::Parry: return TEXT("Parry");
	case ab::Ev::GuardBreak: return TEXT("GuardBreak");
	case ab::Ev::Dodged: return TEXT("Dodged");
	case ab::Ev::Kill: return TEXT("Kill");
	case ab::Ev::BossDown: return TEXT("BossDown");
	case ab::Ev::BossPhase: return TEXT("BossPhase");
	case ab::Ev::Telegraph: return TEXT("Telegraph");
	case ab::Ev::Unblockable: return TEXT("Unblockable");
	case ab::Ev::EchoSpawn: return TEXT("EchoSpawn");
	case ab::Ev::EchoHit: return TEXT("EchoHit");
	case ab::Ev::PincerStart: return TEXT("PincerStart");
	case ab::Ev::PincerBlocked: return TEXT("PincerBlocked");
	case ab::Ev::AwakenStart: return TEXT("AwakenStart");
	case ab::Ev::AwakenEnd: return TEXT("AwakenEnd");
	case ab::Ev::Swap: return TEXT("Swap");
	case ab::Ev::HealStart: return TEXT("HealStart");
	case ab::Ev::HealDone: return TEXT("HealDone");
	case ab::Ev::Art: return TEXT("Art");
	case ab::Ev::Mark: return TEXT("Mark");
	case ab::Ev::Reveal: return TEXT("Reveal");
	case ab::Ev::PropHit: return TEXT("PropHit");
	case ab::Ev::PropBroken: return TEXT("PropBroken");
	case ab::Ev::Expose: return TEXT("Expose");
	case ab::Ev::Floor: return TEXT("Floor");
	case ab::Ev::Footstep: return TEXT("Footstep");
	case ab::Ev::CopyBurst: return TEXT("CopyBurst");
	case ab::Ev::HymnBreak: return TEXT("HymnBreak");
	case ab::Ev::HymnFail: return TEXT("HymnFail");
	case ab::Ev::Wave: return TEXT("Wave");
	case ab::Ev::Eruption: return TEXT("Eruption");
	case ab::Ev::Volley: return TEXT("Volley");
	case ab::Ev::Chain: return TEXT("Chain");
	case ab::Ev::DecoySwap: return TEXT("DecoySwap");
	case ab::Ev::Rewind: return TEXT("Rewind");
	case ab::Ev::Deflect: return TEXT("Deflect");
	case ab::Ev::LastCrossing: return TEXT("LastCrossing");
	case ab::Ev::HeroDown: return TEXT("HeroDown");
	case ab::Ev::FightStart: return TEXT("FightStart");
	case ab::Ev::FightEnd: return TEXT("FightEnd");
	case ab::Ev::MasteryKill: return TEXT("MasteryKill");
	case ab::Ev::EliteCounter: return TEXT("EliteCounter");
	case ab::Ev::Trial: return TEXT("Trial");
	case ab::Ev::Fear: return TEXT("Fear");
	case ab::Ev::Deny: return TEXT("Deny");
	case ab::Ev::Cast: return TEXT("Cast");
	case ab::Ev::Bolt: return TEXT("Bolt");
	case ab::Ev::Doubt: return TEXT("Doubt");
	case ab::Ev::Spotted: return TEXT("Spotted");
	case ab::Ev::Lost: return TEXT("Lost");
	case ab::Ev::Found: return TEXT("Found");
	case ab::Ev::Slay: return TEXT("Slay");
	case ab::Ev::Toss: return TEXT("Toss");
	case ab::Ev::Clack: return TEXT("Clack");
	case ab::Ev::Alarm: return TEXT("Alarm");
	case ab::Ev::Omen: return TEXT("Omen");
	case ab::Ev::Thunder: return TEXT("Thunder");
	case ab::Ev::Bang: return TEXT("Bang");
	case ab::Ev::Raise: return TEXT("Raise");
	case ab::Ev::Bound: return TEXT("Bound");
	case ab::Ev::Snap: return TEXT("Snap");
	case ab::Ev::Worked: return TEXT("Worked");
	case ab::Ev::Thaw: return TEXT("Thaw");
	case ab::Ev::Burst: return TEXT("Burst");
	case ab::Ev::Burn: return TEXT("Burn");
	case ab::Ev::Nock: return TEXT("Nock");
	case ab::Ev::Loose: return TEXT("Loose");
	case ab::Ev::Report: return TEXT("Report");
	case ab::Ev::Stick: return TEXT("Stick");
	case ab::Ev::Load: return TEXT("Load");
	case ab::Ev::Dry: return TEXT("Dry");
	case ab::Ev::Pick: return TEXT("Pick");
	case ab::Ev::Infuse: return TEXT("Infuse");
	case ab::Ev::Sign: return TEXT("Sign");
	case ab::Ev::PerfectDodge: return TEXT("PerfectDodge");
	case ab::Ev::Glint: return TEXT("Glint");
	case ab::Ev::Tumble: return TEXT("Tumble");
	case ab::Ev::Answer: return TEXT("Answer");
	case ab::Ev::Riposte: return TEXT("Riposte");
	case ab::Ev::Reach: return TEXT("Reach");
	}
	return TEXT("Unknown");
}

UAbHost* UAbHost::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UAbHost>() : nullptr;
}

void UAbHost::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Data = MakeUnique<FAbCore>();
	bHosted = FParse::Param(FCommandLine::Get(), TEXT("AfterbellBrowser"));
	Assets = GetDefault<UAbSettings>()->Catalogue.LoadSynchronous();
	if (!Assets || !Assets->Skills)
	{
		Trouble = TEXT("The baked game data is missing. Run Scripts/Setup.ps1 once, then start the game again.");
		UE_LOG(LogAfterbell, Error, TEXT("%s"), *Trouble);
		return;
	}
	Assets->Apply();
	FAbCore& C = *Data;
	C.Map.Build();
	if (Assets->Encounters)
	{
		for (const FAbEncounterRow& Row : Assets->Encounters->Rows)
		{
			const std::string Id = AbFrom::Str(Row.Id.ToString());
			for (ab::Encounter& E : C.Map.encounters)
			{
				if (E.id != Id) { continue; }
				E.pos = AbFrom::Vec(Row.Location); E.radius = FMath::Max(Row.Radius, 200.f);
				std::vector<ab::Foe> Foes;
				for (const FName& Name : Row.Foes)
				{
					const std::string Want = AbFrom::Str(Name.ToString());
					for (int I = 0; I < static_cast<int>(ab::Foe::Count); ++I) { if (Want == ab::GetFoe(static_cast<ab::Foe>(I)).id) { Foes.push_back(static_cast<ab::Foe>(I)); } }
				}
				if (!Foes.empty()) { E.foes = Foes; }
			}
		}
	}
	C.Map.BuildSolids();
	C.Probe.Map = &C.Map;
	std::string Error;
	if (!C.Game.Setup(&C.Map, &C.Probe, AbFrom::Str(Assets->Skills->Source), Error))
	{
		Trouble = AbTo::Str(Error);
		UE_LOG(LogAfterbell, Error, TEXT("The rules could not start: %s"), *Trouble);
		return;
	}
	FString Session;
	FParse::Value(FCommandLine::Get(), TEXT("AfterbellSession="), Session);
	if (UAbTour::Wanted()) { Session = TEXT("tour"); }
#if !UE_BUILD_SHIPPING
	// Developers only: -AfterbellSpar=watchman,halberdier puts these foes in front of him and plays him. -AfterbellWatch leaves him to the keys.
	FString Partners;
	if (FParse::Value(FCommandLine::Get(), TEXT("AfterbellSpar="), Partners, false))
	{
		TArray<FString> Names;
		Partners.ParseIntoArray(Names, TEXT(","));
		for (const FString& Name : Names)
		{
			const std::string Want = AbFrom::Str(Name);
			for (int I = 0; I < static_cast<int>(ab::Foe::Count); ++I) { if (Want == ab::GetFoe(static_cast<ab::Foe>(I)).id) { C.Spar.foes.push_back(static_cast<ab::Foe>(I)); } }
		}
		C.Spar.hands = !FParse::Param(FCommandLine::Get(), TEXT("AfterbellWatch"));
		Session = TEXT("spar");
	}
#endif
	Saves = NewObject<UAbSaves>(this);
	Saves->Open(Session, &C.Game.graph);
	Saves->Info(C.Screens.slots);
	if (const UAbUserSettings* Settings = UAbUserSettings::Get()) { Settings->Read(C.Prefs); }
	C.Prefs.Apply(C.Game.view);
	C.Screens.streamed = bHosted;
	C.Screens.version = "0.1.0";
	C.Screens.Home(ab::Page::Title);
	bReady = true;
}

void UAbHost::Deinitialize()
{
	// Closing the window counts as leaving. The rules only store safe places, so this can never trap a save.
	if (bReady && Data->Game.phase == ab::Phase::Play && Data->Game.SafeGround()) { Saves->WriteNow(Data->Screens.slot, AbTo::Str(Data->Game.SaveText())); }
	bReady = false;
	AbWindow::Release();
	Super::Deinitialize();
}

void UAbHost::Enter(UWorld* World)
{
	Where = World;
	Data->Probe.World = World;
	bGroundReady = false; Waited = 0.f; LayerStamp = 0;
	if (bReady) { ApplyPrefs(); }
}

bool UAbHost::Holding() const
{
	return !bReady || !bGroundReady || Data->Screens.Pauses() || Data->Game.phase == ab::Phase::Title || Data->Game.travelling;
}

void UAbHost::Advance(float DeltaTime)
{
	ab::Game& G = Data->Game;
	const ab::Phase Before = G.phase;
#if !UE_BUILD_SHIPPING
	Data->Spar.Before(G, Data->Pad, DeltaTime);
#endif
	G.Tick(DeltaTime, Data->Pad);
#if !UE_BUILD_SHIPPING
	if (!Data->Spar.foes.empty())
	{
		const int Seen = Data->Spar.Asked();
		Data->Spar.After(G);
		if (Data->Spar.Asked() != Seen) { UE_LOG(LogAfterbell, Display, TEXT("Spar at %.1f ms a frame: %s"), DeltaTime * 1000.f, *AbTo::Str(Data->Spar.Report())); }
	}
#endif
	if (G.phase == ab::Phase::Dead && Before != ab::Phase::Dead) { OnGame.Broadcast(TEXT("Died")); }
	for (const ab::Event& E : G.events)
	{
		OnCombat.Broadcast(EventName(E.type), AbTo::Vec(E.pos));
		if (E.type == ab::Ev::BossDown) { OnGame.Broadcast(TEXT("BossDown")); }
	}
	// Presses are used once, even when the next frame arrives before the next input.
	Data->Pad = ab::Pad();
}

void UAbHost::Finish(float DeltaTime, float Aspect)
{
	if (!bReady) { return; }
	FAbCore& C = *Data;
	AbWindow::Keep();
	Stream(DeltaTime);
	if (LayerStamp != C.Game.worldStamp) { SyncLayers(); }
	C.Screens.loading = !bGroundReady || C.Game.travelling;
	C.Screens.Frame(DeltaTime, C.Game, C.Prefs, C.Ui, Aspect, Ruler);
	const std::vector<ab::Request> Wants = std::move(C.Screens.wants);
	C.Screens.wants.clear();
	for (const ab::Request& R : Wants) { Serve(R); bSlotsStale = true; }
	if (C.Game.wantSave)
	{
		C.Game.wantSave = false;
		if (C.Game.phase == ab::Phase::Play) { SaveNow(); }
	}
	if (!Saves->Busy() && bSlotsStale) { Saves->Info(C.Screens.slots); bSlotsStale = false; }
	// Sound, effects and the interface have all seen this frame's events now.
	C.Game.events.clear(); C.Game.steps.clear();
}

void UAbHost::SaveNow() { bSlotsStale = true; Saves->Write(Data->Screens.slot, AbTo::Str(Data->Game.SaveText())); }

void UAbHost::Serve(const ab::Request& R)
{
	FAbCore& C = *Data;
	const auto Tell = [&C](ab::NoteKind Kind, const TCHAR* Head, const FString& Body) { C.Game.notes.push_back({Kind, AbFrom::Str(Head), AbFrom::Str(Body)}); };
	const auto Leave = [this, &C]() { if (C.Game.phase == ab::Phase::Play && C.Game.SafeGround()) { SaveNow(); } };
	switch (R.want)
	{
	case ab::Want::New:
		C.Troupe.Clear(); C.Fx.Clear();
		// Every game rolls its own perks and finds. The picture tour always gets the same ones.
		C.Game.NewGame(UAbTour::Wanted() ? 0u : static_cast<uint32_t>(FMath::RandRange(1, 0x3FFFFFFF)));
		C.Screens.slot = R.slot; C.Screens.Home(ab::Page::None);
		AwaitGround();
		OnGame.Broadcast(TEXT("NewGame"));
		break;
	case ab::Want::Load:
	{
		std::string Error;
		C.Troupe.Clear(); C.Fx.Clear();
		if (C.Game.LoadGame(AbFrom::Str(Saves->Main(R.slot)), AbFrom::Str(Saves->Backup(R.slot)), Error))
		{
			C.Screens.slot = R.slot; C.Screens.Home(ab::Page::None);
			AwaitGround();
			OnGame.Broadcast(TEXT("Loaded"));
		}
		else { Tell(ab::NoteKind::Denied, TEXT("This save cannot be read"), AbTo::Str(Error)); }
		break;
	}
	case ab::Want::Save: SaveNow(); Tell(ab::NoteKind::Save, TEXT("Saved"), FString::Printf(TEXT("Slot %d"), C.Screens.slot + 1)); break;
	case ab::Want::Erase: Saves->Erase(R.slot); break;
	case ab::Want::Export:
	{
		if (C.Game.phase == ab::Phase::Play && R.slot == C.Screens.slot && C.Game.SafeGround()) { SaveNow(); }
		const FString Path = Saves->Export(R.slot);
		Tell(ab::NoteKind::Toast, Path.IsEmpty() ? TEXT("Nothing was exported") : TEXT("Save exported and copied"), Path);
		break;
	}
	case ab::Want::Import:
	{
		FString Message;
		const bool bOk = Saves->Import(R.slot, Message);
		Tell(ab::NoteKind::Toast, bOk ? TEXT("Save imported") : TEXT("Nothing was imported"), Message);
		break;
	}
	case ab::Want::ToTitle:
		Leave();
		C.Game.phase = ab::Phase::Title;
		C.Game.events.clear(); C.Game.steps.clear();
		C.Troupe.Clear(); C.Fx.Clear();
		C.Screens.Home(ab::Page::Title);
		OnGame.Broadcast(TEXT("Title"));
		break;
	case ab::Want::Quit:
		// Deinitialize writes the save, because an asynchronous write could be cut off here.
		if (UWorld* World = Where.Get()) { UKismetSystemLibrary::QuitGame(World, World->GetFirstPlayerController(), EQuitPreference::Quit, false); }
		break;
	case ab::Want::ApplyPrefs: ApplyPrefs(); break;
	case ab::Want::Unpause: C.Controls.Release(); break;
	}
}

void UAbHost::ApplyPrefs()
{
	Data->Prefs.Apply(Data->Game.view);
	Data->Fx.density = Data->Prefs.Get(ab::Opt::Weather);
	Data->Fx.softFlash = Data->Prefs.On(ab::Opt::SoftFlash);
	if (UAbUserSettings* Settings = UAbUserSettings::Get()) { Settings->Write(Data->Prefs, bHosted || UAbTour::Wanted()); }
	OnGame.Broadcast(TEXT("Settings"));
}

// ---- World streaming ----

void UAbHost::Register(AAbTile* Tile)
{
	Tiles.Add(Tile);
	if (bReady) { Tile->Show(Data->Map.layers.test(static_cast<size_t>(Tile->Layer))); Tile->SetTide(Tide); }
}
void UAbHost::Unregister(AAbTile* Tile) { Tiles.Remove(Tile); }
AAbTile* UAbHost::TileAt(const ab::Vec3& Pos, uint8 Layer) const
{
	const FIntPoint At = AAbTile::At(Pos);
	for (const TWeakObjectPtr<AAbTile>& T : Tiles) { AAbTile* Tile = T.Get(); if (Tile && Tile->X == At.X && Tile->Y == At.Y && Tile->Layer == Layer) { return Tile; } }
	return nullptr;
}
void UAbHost::SetTide(float Rise)
{
	Tide = Rise;
	for (const TWeakObjectPtr<AAbTile>& T : Tiles) { if (AAbTile* Tile = T.Get()) { Tile->SetTide(Rise); } }
}

void UAbHost::SyncLayers()
{
	LayerStamp = Data->Game.worldStamp;
	const auto& On = Data->Map.layers;
	// Loaded cells change at once. The Data Layers then follow, so distant cells arrive in the right state.
	for (const TWeakObjectPtr<AAbTile>& T : Tiles) { if (AAbTile* Tile = T.Get()) { Tile->Show(On.test(static_cast<size_t>(Tile->Layer))); } }
	UWorld* World = Where.Get();
	UDataLayerManager* Manager = World ? UDataLayerManager::GetDataLayerManager(World) : nullptr;
	if (!Manager || !Assets) { return; }
	for (int32 I = 1; I < Assets->Layers.Num() && I < ab::kLayers; ++I)
	{
		const UDataLayerAsset* Asset = Assets->Layers[I];
		if (Asset && Manager->GetDataLayerInstanceFromAsset(Asset)) { Manager->SetDataLayerRuntimeState(Asset, On.test(static_cast<size_t>(I)) ? EDataLayerRuntimeState::Activated : EDataLayerRuntimeState::Loaded); }
	}
}

void UAbHost::Stream(float DeltaTime)
{
	UWorld* World = Where.Get();
	if (!World) { return; }
	ab::Game& G = Data->Game;
	if (G.travelling)
	{
		// The destination is loaded by its own streaming source while the picture is dark. Only then does the hero move.
		if (!Scout)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Scout = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
			USceneComponent* Root = NewObject<USceneComponent>(Scout, TEXT("Root"));
			Scout->SetRootComponent(Root); Root->RegisterComponent();
			UWorldPartitionStreamingSourceComponent* Source = NewObject<UWorldPartitionStreamingSourceComponent>(Scout, TEXT("Source"));
			Source->Priority = EStreamingSourcePriority::Highest;
			Source->RegisterComponent();
			Scout->SetActorLocation(AbTo::Vec(G.travelTo));
			Source->EnableStreamingSource();
			Waited = 0.f;
			return;
		}
		Waited += DeltaTime;
		const UWorldPartitionStreamingSourceComponent* Source = Scout->FindComponentByClass<UWorldPartitionStreamingSourceComponent>();
		const bool bLoaded = !World->IsPartitionedWorld() || (Source && Source->IsStreamingCompleted());
		if ((bLoaded && Waited > 0.35f) || Waited > 20.f)
		{
			if (!bLoaded) { UE_LOG(LogAfterbell, Warning, TEXT("The destination was still loading after 20 seconds.")); }
			G.Arrive();
			OnGame.Broadcast(TEXT("Travel"));
			Waited = 0.f;
		}
		return;
	}
	Waited += DeltaTime;
	if (Scout && Waited > 3.f) { Scout->Destroy(); Scout = nullptr; }
	if (!bGroundReady)
	{
		UWorldPartitionSubsystem* Partition = World->GetSubsystem<UWorldPartitionSubsystem>();
		const bool bLoaded = !World->IsPartitionedWorld() || !Partition || Partition->IsAllStreamingCompleted();
		bGroundReady = (bLoaded && Waited > 0.3f) || Waited > 30.f;
	}
}

// ---- Blueprint reads ----

float UAbHost::HealthShare() const { return bReady ? Data->Game.duel.hero.hp / FMath::Max(Data->Game.duel.hero.MaxHp(Data->Game.book), 1.f) : 1.f; }
int32 UAbHost::Level() const { return bReady ? Data->Game.prog.level : 0; }
bool UAbHost::HasTrophy(int32 Boss) const { return bReady && Boss >= 0 && Boss < ab::kBosses && Data->Game.prog.Has(static_cast<ab::Boss>(Boss)); }
bool UAbHost::SkillOwned(FName Id) const
{
	if (!bReady) { return false; }
	const std::string Want = AbFrom::Str(Id.ToString());
	const std::vector<std::string> Owned = Data->Game.book.SaveIds();
	return std::find(Owned.begin(), Owned.end(), Want) != Owned.end();
}
