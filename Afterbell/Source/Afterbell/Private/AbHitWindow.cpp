#include "AbHitWindow.h"
#include "Animation/AnimMontage.h"

void UAbHitWindow::Collect(const UAnimMontage* Montage, TArray<FFloatRange>& Out)
{
	Out.Reset();
	if (!Montage) { return; }
	for (const FAnimNotifyEvent& Event : Montage->Notifies)
	{
		if (Event.NotifyStateClass && Event.NotifyStateClass->IsA<UAbHitWindow>()) { const float At = Event.GetTriggerTime(); Out.Add(FFloatRange(At, At + Event.GetDuration())); }
	}
	Out.Sort([](const FFloatRange& A, const FFloatRange& B) { return A.GetLowerBoundValue() < B.GetLowerBoundValue(); });
}
