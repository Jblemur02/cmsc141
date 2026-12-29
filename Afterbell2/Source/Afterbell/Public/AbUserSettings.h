#pragma once
#include "GameFramework/GameUserSettings.h"
#include "ab/Prefs.h"
#include "AbUserSettings.generated.h"

/** Graphics, sound, comfort and controls. The rules' settings travel as one line in GameUserSettings.ini. */
UCLASS()
class AFTERBELL_API UAbUserSettings : public UGameUserSettings
{
	GENERATED_BODY()
public:
	UPROPERTY(Config) FString Afterbell;

	static UAbUserSettings* Get();
	void Read(ab::Prefs& Out) const;
	/** Applies and stores everything. Resolution changes only when the window choice changed. */
	void Write(const ab::Prefs& Prefs, bool bHosted);
	virtual void SetToDefaults() override;
};
