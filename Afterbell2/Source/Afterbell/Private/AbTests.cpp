#include "AbConvert.h"
#include "AbData.h"
#include "AbSave.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "Sound/SoundWave.h"
#include "ab/Game.h"

// Run with: Session Frontend, Automation, "Afterbell", or -ExecCmds="Automation RunTests Afterbell; Quit".
#if WITH_DEV_AUTOMATION_TESTS

static constexpr auto kAbTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbCatalogueTest, "Afterbell.Assets.Catalogue", kAbTestFlags)
bool FAbCatalogueTest::RunTest(const FString& Parameters)
{
	const UAbCatalogue* Book = GetDefault<UAbSettings>()->Catalogue.LoadSynchronous();
	if (!Book) { AddError(TEXT("There is no catalogue. Run Scripts/Setup.ps1.")); return false; }
	TestTrue(TEXT("Skill map"), Book->Skills != nullptr);
	if (Book->Skills)
	{
		TestEqual(TEXT("Skill nodes"), Book->Skills->Nodes.Num(), 1200);
		TestEqual(TEXT("Skill links"), Book->Skills->LinkCount, 1476);
	}
	TestEqual(TEXT("Weapons"), Book->Weapons.Num(), static_cast<int32>(ab::kWeapons));
	TestEqual(TEXT("Bosses"), Book->Bosses.Num(), static_cast<int32>(ab::kBosses));
	TestEqual(TEXT("Building pieces"), Book->Pieces.Num(), static_cast<int32>(ab::kPieces));
	TestEqual(TEXT("Land squares"), Book->Land.Num(), static_cast<int32>(ab::kLandRows * ab::kLandCols));
	TestEqual(TEXT("World layers"), Book->Layers.Num(), static_cast<int32>(ab::kLayers));
	for (const TObjectPtr<UStaticMesh>& Mesh : Book->Pieces) { TestTrue(TEXT("Every piece has a mesh"), Mesh != nullptr); }
	for (const TObjectPtr<USoundWave>& Wave : Book->Sounds) { TestTrue(TEXT("Every sound is there"), Wave != nullptr); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbSaveTest, "Afterbell.Saves.RoundTrip", kAbTestFlags)
bool FAbSaveTest::RunTest(const FString& Parameters)
{
	const UAbCatalogue* Book = GetDefault<UAbSettings>()->Catalogue.LoadSynchronous();
	if (!Book || !Book->Skills) { AddError(TEXT("There is no catalogue. Run Scripts/Setup.ps1.")); return false; }
	ab::SkillGraph Graph;
	std::string Why;
	if (!Graph.Load(AbFrom::Str(Book->Skills->Source), Why)) { AddError(AbTo::Str(Why)); return false; }
	ab::SkillBook Skills;
	Skills.Bind(&Graph);
	ab::Progress P;
	P.level = 7;
	const FString First = AbTo::Str(ab::EncodeSave(P, Skills));
	P.level = 8;
	const FString Second = AbTo::Str(ab::EncodeSave(P, Skills));

	// A session name of its own, so that no real save is touched.
	const FString Session = TEXT("automation-test");
	UAbSaves* Saves = NewObject<UAbSaves>();
	Saves->Open(Session, &Graph);
	Saves->Erase(0);
	Saves->WriteNow(0, First);
	Saves->WriteNow(0, Second);
	UAbSaves* Again = NewObject<UAbSaves>();
	Again->Open(Session, &Graph);
	TestTrue(TEXT("The newest save comes back"), Again->Main(0) == Second);
	TestTrue(TEXT("The one before it is the backup"), Again->Backup(0) == First);
	ab::Progress Back;
	ab::SkillBook BackSkills;
	BackSkills.Bind(&Graph);
	TestTrue(TEXT("It decodes"), ab::DecodeSave(AbFrom::Str(Again->Main(0)), Back, BackSkills, Why));
	TestEqual(TEXT("Level"), static_cast<int32>(Back.level), 8);
	Again->Erase(0);
	return true;
}

#endif
