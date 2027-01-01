#include "AbTile.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbHost.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"

AAbTile::AAbTile()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
}

FIntPoint AAbTile::At(const ab::Vec3& P)
{
	return FIntPoint(FMath::Clamp(FMath::FloorToInt32((P.x - ab::kMapSouth) / ab::kTile), 0, ab::kLandRows - 1), FMath::Clamp(FMath::FloorToInt32((P.y - ab::kMapWest) / ab::kTile), 0, ab::kLandCols - 1));
}

template <class T> T* AAbTile::Add(const TCHAR* Name, EComponentMobility::Type Mobility)
{
	T* C = NewObject<T>(this, FName(Name), RF_Transactional);
	C->CreationMethod = EComponentCreationMethod::Instance;
	C->SetMobility(Mobility);
	C->SetupAttachment(RootComponent);
	C->SetCanEverAffectNavigation(false);
	AddInstanceComponent(C);
	return C;
}

bool AAbTile::Build(const UAbCatalogue& Book, const ab::World& Map, int32 InX, int32 InY, uint8 InLayer)
{
	X = InX; Y = InY; Layer = InLayer;
	const FVector Base = Corner(X, Y);
	bool bAny = false;
	if (Layer == 0)
	{
		if (UStaticMesh* Mesh = Book.Land.IsValidIndex(Index(X, Y)) ? Book.Land[Index(X, Y)].LoadSynchronous() : nullptr)
		{
			Ground = Add<UStaticMeshComponent>(TEXT("Ground"), EComponentMobility::Static);
			Ground->SetStaticMesh(Mesh);
			Ground->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Ground->RegisterComponent();
			bAny = true;
		}
		if (UStaticMesh* Mesh = Book.Water.IsValidIndex(Index(X, Y)) ? Book.Water[Index(X, Y)].LoadSynchronous() : nullptr)
		{
			Sea = Add<UStaticMeshComponent>(TEXT("Water"), EComponentMobility::Static);
			Sea->SetStaticMesh(Mesh);
			Sea->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			Sea->SetCastShadow(false);
			Sea->RegisterComponent();
			bAny = true;
		}
	}
	TArray<FTransform> Where[ab::kPieces];
	for (const ab::Placement& P : Map.items)
	{
		if (static_cast<uint8>(P.layer) != Layer || At(P.pos) != FIntPoint(X, Y)) { continue; }
		Where[static_cast<int32>(P.piece)].Add(FTransform(FRotator(0.f, P.yaw, 0.f), AbTo::Vec(P.pos) - Base, AbTo::Vec(P.scale)));
	}
	for (int32 I = 0; I < ab::kPieces; ++I)
	{
		UStaticMesh* Mesh = Book.Pieces.IsValidIndex(I) ? Book.Pieces[I].Get() : nullptr;
		if (Where[I].Num() == 0 || !Mesh) { continue; }
		const ab::KitMesh& Kit = ab::GetPiece(static_cast<ab::Piece>(I));
		UInstancedStaticMeshComponent* Set = Add<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Set_%s"), *AbTo::Str(Kit.id)), EComponentMobility::Static);
		Set->SetStaticMesh(Mesh);
		Set->SetCollisionProfileName(Kit.solids.empty() ? UCollisionProfile::NoCollision_ProfileName : UCollisionProfile::BlockAll_ProfileName);
		// Large things are seen from farther than small ones, and every kind goes at last, so a small thing costs nothing far away.
		float Fades = 0.f, Gone = 0.f;
		ab::DrawReach(static_cast<ab::Piece>(I), Fades, Gone);
		double Large = 1.0;
		for (const FTransform& T : Where[I]) { Large = FMath::Max(Large, T.GetScale3D().GetMax()); }
		if (Gone > 0.f) { Set->SetCullDistances(FMath::RoundToInt32(Fades * Large), FMath::RoundToInt32(Gone * Large)); }
		Set->RegisterComponent();
		Set->AddInstances(Where[I], false, false);
		Sets.Add(Set);
		bAny = true;
	}
	return bAny;
}

void AAbTile::BeginPlay()
{
	Super::BeginPlay();
	if (UAbHost* Host = UAbHost::Get(this)) { Host->Register(this); }
}
void AAbTile::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UAbHost* Host = UAbHost::Get(this)) { Host->Unregister(this); }
	Super::EndPlay(Reason);
}
void AAbTile::Show(bool bOn) { SetActorHiddenInGame(!bOn); SetActorEnableCollision(bOn); }
bool AAbTile::Lift(const UStaticMesh* Mesh, int32 Instance, const ab::Placement& P, bool bAway)
{
	for (const TObjectPtr<UInstancedStaticMeshComponent>& Set : Sets)
	{
		const UStaticMesh* Worn = Set ? Set->GetStaticMesh() : nullptr;
		if (!Worn || Worn != Mesh || Instance >= Set->GetInstanceCount()) { continue; }
		const FVector Size = bAway ? FVector::ZeroVector : AbTo::Vec(P.scale);
		return Set->UpdateInstanceTransform(Instance, FTransform(FRotator(0.f, P.yaw, 0.f), AbTo::Vec(P.pos), Size), true, true, true);
	}
	return false;
}
void AAbTile::SetTide(float Rise)
{
	// The material lifts each point by this much times World::TideShare, so the river mouth has no step in it.
	const FVector Low = Corner(X, Y);
	if (Sea && (Low.X < ab::kTideEdge || Low.Y + ab::kTile > ab::kCoveEast)) { Sea->SetCustomPrimitiveDataFloat(0, Rise); }
}
