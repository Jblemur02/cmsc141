#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ab/Progress.h"
#include "ab/Screens.h"
#include "AbSave.generated.h"

/** One save slot on disk. The payload is the rules' own text form with a version and a checksum. */
UCLASS()
class AFTERBELL_API UAbSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	static constexpr int32 kFormat = 1;
	UPROPERTY() int32 Format = kFormat;
	UPROPERTY() FString Payload;
	UPROPERTY() FDateTime SavedAt;
};

/**
 * Three slots, each with a backup. Writing is asynchronous: the last good save is copied to the backup first, and the
 * main file is replaced only after that succeeded, so a crash at any moment leaves one readable save.
 */
UCLASS()
class AFTERBELL_API UAbSaves : public UObject
{
	GENERATED_BODY()
public:
	/** `Session` keeps hosted players apart. Letters, digits and dashes only. */
	void Open(const FString& Session, const ab::SkillGraph* Graph);
	void Info(ab::SlotInfo (&Out)[ab::Screens::kSlots]) const;
	const FString& Main(int32 Slot) const { return Slots[Slot].Main; }
	const FString& Backup(int32 Slot) const { return Slots[Slot].Backup; }
	void Write(int32 Slot, const FString& Payload);
	/** Used on shutdown, when nobody is left to wait for the disk. */
	void WriteNow(int32 Slot, const FString& Payload);
	void Erase(int32 Slot);
	/** Saves a text copy under Saved/Afterbell/Export and on the clipboard. Returns the path, or nothing. */
	FString Export(int32 Slot) const;
	/** Reads the newest file from the same folder, or the clipboard. The slot changes only when the save is valid. */
	bool Import(int32 Slot, FString& OutMessage);
	bool Busy() const { return Slots[0].bBusy || Slots[1].bBusy || Slots[2].bBusy; }

private:
	struct FSlot { FString Main, Backup, Next; bool bBusy = false, bHasNext = false; };
	FSlot Slots[ab::Screens::kSlots];
	FString Prefix;
	const ab::SkillGraph* Graph = nullptr;
	FString File(int32 Slot, bool bBackup) const;
	static FString Read(const FString& Name);
	static UAbSaveGame* Wrap(const FString& Payload);
	bool Good(const FString& Payload, ab::Progress& Out, FString& OutWhy) const;
	void Begin(int32 Slot);
	void WriteMain(int32 Slot, const FString& Payload);
	void Finish(int32 Slot, const FString& Payload, bool bOk);
	static FString Folder();
};
