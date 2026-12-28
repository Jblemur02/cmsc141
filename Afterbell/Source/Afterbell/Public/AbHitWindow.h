#pragma once
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AbHitWindow.generated.h"

class UAnimMontage;

/** Place one of these on a montage for every moment a blow can land. The rules take their hit windows from it. */
UCLASS(meta=(DisplayName="Afterbell Hit Window"))
class AFTERBELL_API UAbHitWindow : public UAnimNotifyState
{
	GENERATED_BODY()
public:
	virtual FString GetNotifyName_Implementation() const override { return TEXT("Hit window"); }
	/** Every window of a montage in order of time, in seconds at play rate one. */
	static void Collect(const UAnimMontage* Montage, TArray<FFloatRange>& Out);
};
