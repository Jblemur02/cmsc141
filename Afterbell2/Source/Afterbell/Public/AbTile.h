#pragma once
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "ab/World.h"
#include "AbTile.generated.h"

class UAbCatalogue;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * One 128 m square of one world layer: the ground, its water, and every building piece on it as instances. The editor setup
 * writes these into the World Partition map, one per square and layer, and assigns each to the matching Data Layer.
 */
UCLASS()
class AFTERBELL_API AAbTile : public AActor
{
	GENERATED_BODY()
public:
	AAbTile();
	UPROPERTY(VisibleAnywhere, Category="Afterbell") int32 X = 0;
	UPROPERTY(VisibleAnywhere, Category="Afterbell") int32 Y = 0;
	/** Number of an ab::Layer. */
	UPROPERTY(VisibleAnywhere, Category="Afterbell") uint8 Layer = 0;

	static int32 Index(int32 Row, int32 Column) { return Row * ab::kLandCols + Column; }
	static FVector Corner(int32 Row, int32 Column) { return FVector(ab::kMapSouth + Row * ab::kTile, ab::kMapWest + Column * ab::kTile, 0.0); }
	static FIntPoint At(const ab::Vec3& P);
	/** Creates the components. Returns false when this square has nothing on this layer. */
	bool Build(const UAbCatalogue& Book, const ab::World& Map, int32 InX, int32 InY, uint8 InLayer);
	void Show(bool bOn);
	/** Takes one placed piece out of the picture, or puts it back. `Instance` counts the pieces of its kind on this square. */
	bool Lift(const UStaticMesh* Mesh, int32 Instance, const ab::Placement& P, bool bAway);
	/** Harbor water follows the tide. */
	void SetTide(float Rise);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Afterbell") TObjectPtr<UStaticMeshComponent> Ground;
	UPROPERTY(VisibleAnywhere, Category="Afterbell") TObjectPtr<UStaticMeshComponent> Sea;
	UPROPERTY(VisibleAnywhere, Category="Afterbell") TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sets;
	template <class T> T* Add(const TCHAR* Name, EComponentMobility::Type Mobility);
};
