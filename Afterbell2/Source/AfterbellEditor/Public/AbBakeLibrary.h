#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AbBakeLibrary.generated.h"

class AAbTile;
class UAbCatalogue;

/**
 * Turns the rules' own models, sounds, tables and land into real project assets. Content/Python/afterbell_setup.py calls
 * these in order. Running it again refreshes baked assets and leaves everything a designer may have edited alone.
 */
UCLASS()
class UAbBakeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** The catalogue asset, created on first use. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static UAbCatalogue* Catalogue();
	/** One line per material: name|r|g|b|roughness|metal|glow|texture set|tint r|tint g|tint b|two sided. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static TArray<FString> MaterialRows();
	/** Names of the world layers in order. The first one is always on. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static TArray<FString> LayerRows();
	/** Imports and validates the skill file. Returns the reason when it is refused, nothing when it is fine. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static FString BakeSkills(const FString& JsonFile);
	/** Weapons, attacks, transformations, foes, bosses, encounters, tuning and regional looks. Existing assets keep their values. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static int32 BakeTables();
	/** Puts light, fog, sky and weather of every region back to the values in the code. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static void ResetLooks();
	/** Pieces First to Last. Meshes that have not changed since the last time are kept. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static int32 BakeKit(int32 First, int32 Last);
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static int32 PieceCount();
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static int32 BakeFigures();
	/** Skinned bodies from Content/Afterbell/Import/People. Their surfaces must exist first. Returns how many there are, or -1 after an error. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static int32 BakePeople();
	/** The sky dome, and the rain and snow that wrap round the camera. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static bool BakeSky();
	/** Ground and water for rows First to Last of the 32 by 32 squares. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static int32 BakeLand(int32 First, int32 Last);
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static bool BakeFarLand();
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static bool BakeMapPicture(int32 Size);
	/** Writes every sound as a WAV file. Returns "name|loop" for each, in the order the game expects. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static TArray<FString> WriteSounds(const FString& Folder);
	/** Places the squares of one layer in the open level. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static TArray<AAbTile*> PlaceSquares(int32 Layer);
	/** Removes every loaded square, so that a rebuild cannot double them. Hand-placed actors stay. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static int32 ClearSquares();
	/** What is still missing from the catalogue. Empty when the project is ready to play. */
	UFUNCTION(BlueprintCallable, Category="Afterbell Bake") static TArray<FString> Check();
};
