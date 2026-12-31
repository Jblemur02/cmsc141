#pragma once
#include "GameFramework/PlayerController.h"
#include "ab/Prefs.h"
#include "AbPlayerController.generated.h"

class UAbHost;
class UAbScreenWidget;
class UInputAction;
class UInputMappingContext;

/** Enhanced Input for play, raw keys for menus, the interface widget, and the player's streaming source. */
UCLASS()
class AFTERBELL_API AAbPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AAbPlayerController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	void Press(int32 Bind);
	/** Fills the mapping context from the player's own key choices. */
	UFUNCTION() void Remap(FName What);
	void Gather(float DeltaTime);
	void Mode(bool bMenu);

	UPROPERTY() TArray<TObjectPtr<UInputAction>> Actions;     // one per ab::Bind
	UPROPERTY() TObjectPtr<UInputAction> LookMouse;
	UPROPERTY() TObjectPtr<UInputAction> LookStick;
	UPROPERTY() TObjectPtr<UInputAction> MoveStick;
	UPROPERTY() TObjectPtr<UInputMappingContext> Keys;
	UPROPERTY() TObjectPtr<UAbScreenWidget> Screen;
	UPROPERTY() TObjectPtr<UAbHost> Host;
	bool Hits[ab::kBinds] = {};
	bool bMenuMode = false, bModeSet = false;
	float Idle = 0.f;
	std::string Mapped;       // empty for the defaults, so it cannot say by itself that nothing is mapped yet
	bool bMapped = false;
};
