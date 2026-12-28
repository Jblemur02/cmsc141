#include "AbSave.h"
#include "AbConvert.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ab/World.h"

FString UAbSaves::Folder() { return FPaths::ProjectSavedDir() / TEXT("Afterbell/Export"); }
FString UAbSaves::File(int32 Slot, bool bBackup) const { return FString::Printf(TEXT("%sSlot%d%s"), *Prefix, Slot + 1, bBackup ? TEXT("_Backup") : TEXT("")); }

FString UAbSaves::Read(const FString& Name)
{
	if (!UGameplayStatics::DoesSaveGameExist(Name, 0)) { return FString(); }
	const UAbSaveGame* Save = Cast<UAbSaveGame>(UGameplayStatics::LoadGameFromSlot(Name, 0));
	// An unreadable file still counts as used, so the menu can say that the backup will be used.
	if (!Save || Save->Format > UAbSaveGame::kFormat) { return TEXT("unreadable"); }
	return Save->Payload;
}
UAbSaveGame* UAbSaves::Wrap(const FString& Payload)
{
	UAbSaveGame* Save = NewObject<UAbSaveGame>();
	Save->Payload = Payload; Save->SavedAt = FDateTime::UtcNow();
	return Save;
}

void UAbSaves::Open(const FString& Session, const ab::SkillGraph* InGraph)
{
	Graph = InGraph;
	Prefix = TEXT("Afterbell_");
	FString Clean;
	for (const TCHAR C : Session) { if (FChar::IsAlnum(C) || C == TEXT('-')) { Clean.AppendChar(C); } }
	if (!Clean.IsEmpty()) { Prefix += Clean.Left(40) + TEXT("_"); }
	for (int32 I = 0; I < ab::Screens::kSlots; ++I) { Slots[I] = FSlot(); Slots[I].Main = Read(File(I, false)); Slots[I].Backup = Read(File(I, true)); }
}

bool UAbSaves::Good(const FString& Payload, ab::Progress& Out, FString& OutWhy) const
{
	ab::SkillBook Book;
	Book.Bind(Graph);
	std::string Error;
	if (Payload.IsEmpty() || !ab::DecodeSave(AbFrom::Str(Payload), Out, Book, Error)) { OutWhy = AbTo::Str(Error); return false; }
	return true;
}

void UAbSaves::Info(ab::SlotInfo (&Out)[ab::Screens::kSlots]) const
{
	for (int32 I = 0; I < ab::Screens::kSlots; ++I)
	{
		ab::SlotInfo& S = Out[I];
		S = ab::SlotInfo();
		if (Slots[I].Main.IsEmpty() && Slots[I].Backup.IsEmpty()) { continue; }
		S.used = true;
		ab::Progress P;
		FString Why;
		if (!Good(Slots[I].Main, P, Why))
		{
			S.damaged = true;
			if (!Good(Slots[I].Backup, P, Why)) { S.title = "Unreadable save"; S.detail = AbFrom::Str(Why); continue; }
		}
		const int Minutes = static_cast<int>(P.seconds / 60.0);
		S.title = std::string(ab::GetRegion(ab::World::RegionAt(P.safe)).name) + ", level " + std::to_string(P.level + 1);
		S.detail = std::to_string(P.BossCount()) + (P.BossCount() == 1 ? " trophy, " : " trophies, ") + std::to_string(Minutes / 60) + " h " + std::to_string(Minutes % 60) + " min";
	}
}

void UAbSaves::Write(int32 Slot, const FString& Payload)
{
	FSlot& S = Slots[Slot];
	S.Next = Payload; S.bHasNext = true;     // only the newest state matters, older waiting ones are dropped
	if (!S.bBusy) { Begin(Slot); }
}
void UAbSaves::Begin(int32 Slot)
{
	FSlot& S = Slots[Slot];
	const FString Payload = MoveTemp(S.Next);
	S.Next.Reset(); S.bHasNext = false; S.bBusy = true;
	ab::Progress Scratch;
	FString Why;
	if (S.Main.IsEmpty() || !Good(S.Main, Scratch, Why)) { WriteMain(Slot, Payload); return; }
	const FString Old = S.Main;
	FAsyncSaveGameToSlotDelegate Done;
	Done.BindWeakLambda(this, [this, Slot, Payload, Old](const FString&, const int32, bool bOk)
	{
		if (bOk) { Slots[Slot].Backup = Old; WriteMain(Slot, Payload); }
		else { Finish(Slot, Payload, false); }
	});
	UGameplayStatics::AsyncSaveGameToSlot(Wrap(Old), File(Slot, true), 0, Done);
}
void UAbSaves::WriteMain(int32 Slot, const FString& Payload)
{
	FAsyncSaveGameToSlotDelegate Done;
	Done.BindWeakLambda(this, [this, Slot, Payload](const FString&, const int32, bool bOk) { Finish(Slot, Payload, bOk); });
	UGameplayStatics::AsyncSaveGameToSlot(Wrap(Payload), File(Slot, false), 0, Done);
}
void UAbSaves::Finish(int32 Slot, const FString& Payload, bool bOk)
{
	FSlot& S = Slots[Slot];
	S.bBusy = false;
	if (bOk) { S.Main = Payload; }
	else { UE_LOG(LogAfterbell, Error, TEXT("Slot %d could not be written. The previous save is unchanged."), Slot + 1); }
	if (S.bHasNext) { Begin(Slot); }
}
void UAbSaves::WriteNow(int32 Slot, const FString& Payload)
{
	FSlot& S = Slots[Slot];
	ab::Progress Scratch;
	FString Why;
	if (Good(S.Main, Scratch, Why)) { UGameplayStatics::SaveGameToSlot(Wrap(S.Main), File(Slot, true), 0); S.Backup = S.Main; }
	if (UGameplayStatics::SaveGameToSlot(Wrap(Payload), File(Slot, false), 0)) { S.Main = Payload; }
}
void UAbSaves::Erase(int32 Slot)
{
	for (const bool bBackup : {false, true}) { if (UGameplayStatics::DoesSaveGameExist(File(Slot, bBackup), 0)) { UGameplayStatics::DeleteGameInSlot(File(Slot, bBackup), 0); } }
	Slots[Slot].Main.Reset(); Slots[Slot].Backup.Reset();
}

FString UAbSaves::Export(int32 Slot) const
{
	ab::Progress P;
	FString Why;
	const FString& Text = Good(Slots[Slot].Main, P, Why) ? Slots[Slot].Main : Slots[Slot].Backup;
	if (Text.IsEmpty()) { return FString(); }
	const FString Path = Folder() / FString::Printf(TEXT("Afterbell-Slot%d-%s.absave"), Slot + 1, *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")));
	FPlatformApplicationMisc::ClipboardCopy(*Text);
	return FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ? FPaths::ConvertRelativePathToFull(Path) : FString();
}
bool UAbSaves::Import(int32 Slot, FString& OutMessage)
{
	TArray<FString> Found;
	IFileManager::Get().FindFiles(Found, *(Folder() / TEXT("*.absave")), true, false);
	FString Newest;
	FDateTime Best = FDateTime::MinValue();
	for (const FString& F : Found) { const FDateTime At = IFileManager::Get().GetTimeStamp(*(Folder() / F)); if (At > Best) { Best = At; Newest = Folder() / F; } }
	ab::Progress P;
	FString Text, Why;
	bool bOk = !Newest.IsEmpty() && FFileHelper::LoadFileToString(Text, *Newest) && Good(Text, P, Why);
	if (!bOk) { FPlatformApplicationMisc::ClipboardPaste(Text); FString Other; bOk = Good(Text, P, Other); }
	if (!bOk) { OutMessage = Newest.IsEmpty() ? FString::Printf(TEXT("Put an .absave file in %s, or copy an exported save first."), *FPaths::ConvertRelativePathToFull(Folder())) : Why; return false; }
	Write(Slot, Text);
	Slots[Slot].Main = Text;
	OutMessage = TEXT("The save is ready to load.");
	return true;
}
