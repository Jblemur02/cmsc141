#include "AbPlayerController.h"
#include "AbConvert.h"
#include "AbHero.h"
#include "AbHost.h"
#include "AbScreenWidget.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

AAbPlayerController::AAbPlayerController()
{
	PlayerCameraManagerClass = AAbCameraManager::StaticClass();
	bEnableStreamingSource = true;
	// Fixed 450 m around the camera. The fastest glide covers that in about twenty seconds.
	FStreamingSourceShape Shape;
	Shape.bUseGridLoadingRange = false;
	Shape.Radius = 45000.f;
	StreamingSourceShapes.Add(Shape);
}

void AAbPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input) { UE_LOG(LogAfterbell, Error, TEXT("Enhanced Input is not the default input component. Check DefaultInput.ini.")); return; }
	const auto Make = [this](const FString& Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, FName(*Name));
		A->ValueType = Type;
		return A;
	};
	for (int32 I = 0; I < ab::kBinds; ++I)
	{
		UInputAction* A = Make(TEXT("IA_") + AbTo::Str(ab::GetBind(static_cast<ab::Bind>(I)).id), EInputActionValueType::Boolean);
		Actions.Add(A);
		// "Started" also fires for a tap that begins and ends between two frames.
		Input->BindAction(A, ETriggerEvent::Started, this, &AAbPlayerController::Press, I);
	}
	LookMouse = Make(TEXT("IA_LookMouse"), EInputActionValueType::Axis2D);
	LookStick = Make(TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
	MoveStick = Make(TEXT("IA_MoveStick"), EInputActionValueType::Axis2D);
	for (const TObjectPtr<UInputAction>& A : {LookMouse, LookStick, MoveStick}) { Input->BindActionValue(A); }
	for (const TObjectPtr<UInputAction>& A : Actions) { Input->BindActionValue(A); }
	Keys = NewObject<UInputMappingContext>(this, TEXT("IMC_Afterbell"));
}

void AAbPlayerController::BeginPlay()
{
	Super::BeginPlay();
	Host = UAbHost::Get(this);
	Remap(TEXT("Settings"));
	if (Host) { Host->OnGame.AddDynamic(this, &AAbPlayerController::Remap); }
	if (IsLocalController())
	{
		Screen = CreateWidget<UAbScreenWidget>(this, UAbScreenWidget::StaticClass());
		if (Screen) { Screen->AddToViewport(); }
	}
}
void AAbPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Host) { Host->OnGame.RemoveDynamic(this, &AAbPlayerController::Remap); }
	if (Screen) { Screen->RemoveFromParent(); Screen = nullptr; }
	Super::EndPlay(Reason);
}

void AAbPlayerController::Press(int32 Bind) { if (Bind >= 0 && Bind < ab::kBinds) { Hits[Bind] = true; } }

void AAbPlayerController::Remap(FName What)
{
	if (What != FName(TEXT("Settings")) || !Keys) { return; }
	const ab::Prefs Default;
	const ab::Prefs& P = Host ? Host->Core().Prefs : Default;
	const std::string Now = P.Encode();
	if (bMapped && Now == Mapped) { return; }
	Mapped = Now; bMapped = true;
	Keys->UnmapAll();
	for (int32 I = 0; I < Actions.Num(); ++I)
	{
		for (const std::string& Name : {P.key[I], P.pad[I]})
		{
			const FKey Key(*AbTo::Str(Name));
			if (!Name.empty() && Key.IsValid()) { Keys->MapKey(Actions[I], Key); }
		}
	}
	Keys->MapKey(LookMouse, EKeys::Mouse2D);
	Keys->MapKey(LookStick, EKeys::Gamepad_Right2D);
	Keys->MapKey(MoveStick, EKeys::Gamepad_Left2D);
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->ClearAllMappings();
		Input->AddMappingContext(Keys, 0);
	}
}

void AAbPlayerController::Mode(bool bMenu)
{
	if (bModeSet && bMenu == bMenuMode) { return; }
	bModeSet = true; bMenuMode = bMenu;
	SetShowMouseCursor(bMenu);
	if (bMenu) { FInputModeGameAndUI In; In.SetHideCursorDuringCapture(false); In.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); SetInputMode(In); }
	else { SetInputMode(FInputModeGameOnly()); }
}

void AAbPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (Host && Host->Ready()) { Gather(DeltaTime); }
	FMemory::Memzero(Hits);
}

void AAbPlayerController::Gather(float DeltaTime)
{
	FAbCore& C = Host->Core();
	const UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input) { return; }

	ab::Hands& H = C.Hands;
	for (int32 I = 0; I < ab::kBinds; ++I) { H.hit[I] = Hits[I]; H.down[I] = Input->GetBoundActionValue(Actions[I]).Get<bool>(); }
	// Enhanced Input hands over raw stick values, so a resting stick needs its own dead zone.
	const auto Dead = [](const FVector2D& V) -> FVector2D { const double Size = V.Size(); return Size > 0.2 ? V * (FMath::Min((Size - 0.2) / 0.8, 1.0) / Size) : FVector2D(0.0, 0.0); };
	const FVector2D Mouse = Input->GetBoundActionValue(LookMouse).Get<FVector2D>();
	const FVector2D Look = Dead(Input->GetBoundActionValue(LookStick).Get<FVector2D>()), Move = Dead(Input->GetBoundActionValue(MoveStick).Get<FVector2D>());
	H.mouseX = static_cast<float>(Mouse.X); H.mouseY = static_cast<float>(Mouse.Y);
	H.lookX = static_cast<float>(Look.X); H.lookY = static_cast<float>(Look.Y);
	H.moveX = static_cast<float>(Move.X); H.moveY = static_cast<float>(Move.Y);

	// Menus read keys by name, so rebinding and typing need no extra machinery.
	ab::UiInput& U = C.Ui;
	U = ab::UiInput();
	bool bPadKey = false, bDeskKey = false;
	static const TArray<FKey> All = [] { TArray<FKey> Out; EKeys::GetAllKeys(Out); Out.RemoveAll([](const FKey& K) { return K.IsAxis1D() || K.IsAxis2D() || K.IsAxis3D() || K.IsTouch() || K == EKeys::AnyKey; }); return Out; }();
	for (const FKey& K : All)
	{
		const bool bHit = WasInputKeyJustPressed(K), bDown = IsInputKeyDown(K);
		if (!bHit && !bDown) { continue; }
		const std::string Name = AbFrom::Str(K.GetFName().ToString());
		if (bHit) { U.pressed.push_back(Name); }
		if (bDown) { U.down.push_back(Name); }
		(K.IsGamepadKey() ? bPadKey : bDeskKey) = true;
	}
	const bool bStick = Look.SizeSquared() > 0.09 || Move.SizeSquared() > 0.09, bMouse = Mouse.SizeSquared() > 1.0;
	if (bPadKey || bStick) { H.gamepad = true; }
	else if (bDeskKey || bMouse) { H.gamepad = false; }
	U.gamepad = H.gamepad;
	U.wheel = (U.Has("MouseScrollUp") ? 1.f : 0.f) - (U.Has("MouseScrollDown") ? 1.f : 0.f);
	U.lx = H.moveX; U.ly = H.moveY; U.rx = H.lookX; U.ry = H.lookY;
	U.zoom = GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) - GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
	float X = 0.f, Y = 0.f;
	int32 W = 0, T = 0;
	GetViewportSize(W, T);
	if (T > 0 && GetMousePosition(X, Y)) { U.px = X * 1080.f / static_cast<float>(T); U.py = Y * 1080.f / static_cast<float>(T); }

	// A window in the background, or a browser that went away, must not leave the hero standing in a fight.
	Idle = bPadKey || bDeskKey || bStick || bMouse ? 0.f : Idle + DeltaTime;
	const bool bAway = Host->Hosted() ? Idle > (C.Game.duel.InFight() ? 8.f : 60.f) : !GIsEditor && FSlateApplication::IsInitialized() && !FSlateApplication::Get().IsActive();
	if (bAway && !Host->Pilot && C.Game.phase == ab::Phase::Play && !C.Screens.Menu() && !C.Game.travelling) { C.Screens.Open(ab::Page::System); }

	const bool bMenu = C.Screens.Menu();
	Mode(bMenu);
	if (bMenu) { C.Pad = ab::Pad(); C.Controls.Release(); }
	else { C.Pad = C.Controls.Read(FMath::Min(DeltaTime, 0.05f), H, C.Game, C.Prefs); }
	if (Host->Pilot) { Host->Pilot(C); }
}
