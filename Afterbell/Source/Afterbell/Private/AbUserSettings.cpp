#include "AbUserSettings.h"
#include "AbConvert.h"
#include "Engine/Engine.h"

UAbUserSettings* UAbUserSettings::Get() { return GEngine ? Cast<UAbUserSettings>(GEngine->GetGameUserSettings()) : nullptr; }
void UAbUserSettings::SetToDefaults() { Super::SetToDefaults(); Afterbell.Reset(); }
void UAbUserSettings::Read(ab::Prefs& Out) const { Out.Reset(); Out.ResetKeys(); if (!Afterbell.IsEmpty()) { Out.Decode(AbFrom::Str(Afterbell)); } }

void UAbUserSettings::Write(const ab::Prefs& Prefs, bool bHosted)
{
	Afterbell = AbTo::Str(Prefs.Encode());
	static const float Caps[] = {30.f, 60.f, 120.f, 144.f, 0.f};
	const auto Pick = [&Prefs](ab::Opt O) { return FMath::RoundToInt(Prefs.Get(O)); };
	SetOverallScalabilityLevel(FMath::Clamp(Pick(ab::Opt::Quality), 0, 3));
	SetResolutionScaleValueEx(Prefs.Get(ab::Opt::RenderScale));
	// A stream shows 60 pictures a second at most, so a hosted game never draws more.
	const float Cap = Caps[FMath::Clamp(Pick(ab::Opt::FrameCap), 0, 4)];
	SetFrameRateLimit(bHosted ? (Cap > 0.f ? FMath::Min(Cap, 60.f) : 60.f) : Cap);
	SetVSyncEnabled(!bHosted && Prefs.On(ab::Opt::VSync));
	if (!bHosted && !GIsEditor)
	{
		static const EWindowMode::Type Modes[] = {EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed};
		const EWindowMode::Type Mode = Modes[FMath::Clamp(Pick(ab::Opt::WindowMode), 0, 2)];
		if (Mode != GetFullscreenMode()) { SetFullscreenMode(Mode); SetScreenResolution(Mode == EWindowMode::Windowed ? FIntPoint(1600, 900) : GetDesktopResolution()); ApplyResolutionSettings(false); }
	}
	ApplyNonResolutionSettings();
	SaveSettings();
}
