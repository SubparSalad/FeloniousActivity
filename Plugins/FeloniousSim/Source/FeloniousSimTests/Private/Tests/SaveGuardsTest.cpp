// What must never reach a save, tested as the game would do it: buds from a plant the
// save doesn't know about, a number too big to load back, a harvest that arrives before
// the tray has read its own save, anything on top of a pot or a tray that couldn't be read,
// and an order without its text. Most of these once wrote a save that came back with a
// second crop, or without the pot or the buds.
//
// The files are in Saved/SaveGames/FeloniousTests/, never in the folder of the run
// you're playing. Each test checks that first, and does nothing if it isn't so.

#include "Saving/SaveGameSubsystem.h"

#include "Economy/EconomyComponent.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/AutomationTest.h"
#include "Saving/SaveSections.h"
#include "Tests/TestRoom.h"
#include "Tests/TestWatcher.h"

namespace
{
	// These two have names of their own, because Unreal may compile every test file in
	// this folder as one, and two helpers with the same name would then clash.
	bool GuardedSamePlant(const FPlantLook& A, const FPlantLook& B)
	{
		return A.bHasPlant == B.bHasPlant && A.Stage == B.Stage && A.HeightCm == B.HeightCm && A.BudFill == B.BudFill
			&& A.WaterLevel == B.WaterLevel && A.Yellowing == B.Yellowing && A.TipBurn == B.TipBurn;
	}

	// Deletes the tests' own save, so nothing is left from the last test. False if the save
	// subsystem isn't there or isn't using the tests' folder.
	bool GuardedClearSave(FAutomationTestBase& Test, const SimTests::FRoom& Room)
	{
		const FString Folder = USaveGameSubsystem::GetSaveFolder();
		if (!Test.TestTrue(FString::Printf(TEXT("The save folder is the tests' own (%s)"), *Folder), Folder.EndsWith(TEXT("FeloniousTests"))))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		if (!Test.TestTrue(TEXT("The room has a save, and it can be written"), Save != nullptr && Save->CanSave()))
		{
			return false;
		}
		// Deletes nothing unless the save that is open is in that folder too.
		return Test.TestTrue(FString::Printf(TEXT("The open save is the tests' own (%s)"), *Save->GetOpenFolder()), Save->GetOpenFolder() == Folder)
			&& Test.TestTrue(TEXT("The tests' last save can be deleted"), Save->DeleteSave() && Save->CanSave());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveStandInPlantTest, "FeloniousActivity.Save.A stand-in plant can't be harvested",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveStandInPlantTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	SimTests::FPlantTables Renamed;
	if (!Tables.Read(*this) || !Renamed.Read(*this))
	{
		return false;
	}
	Renamed.Strains = SimTests::ReadTable(*this, TEXT("Growing/DT_PlantStrains.csv"), FPlantStrainRow::StaticStruct(), TEXT("ShortNotice,"), TEXT("NewName,"));
	if (!Renamed.Strains.IsValid())
	{
		return false;
	}

	// The pot is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("pick a Strain row from DT_PlantStrains"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("is no longer in the data tables"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("so its plant can't be harvested"), EAutomationExpectedErrorFlags::Contains, 0);

	// The first evening: a ripe plant, saved.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::GrowUntilRipe(*Pot);
		if (!TestTrue(TEXT("The plant got ripe"), Pot->CanHarvest()))
		{
			return false;
		}
	}

	// Someone renames the strain in the CSV. The pot can't load its plant, so a stand-in seed grows
	// on screen instead. The save still holds the real plant, so the stand-in has to stay in its
	// pot: cut into the tray, its buds would be saved, and one plant would have given two crops.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Renamed, TEXT("NewName"), true))
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Room.Pot);
		SimTests::FRoom::GrowUntilRipe(*Room.Pot);
		if (!TestTrue(TEXT("The stand-in got ripe"), Room.Pot->GetLook().Stage == EPlantStage::Ripe))
		{
			return false;
		}
		TestTrue(TEXT("Its look says it isn't being saved"), Room.Pot->GetLook().bNotBeingSaved);
		TestFalse(TEXT("No harvest is offered for the stand-in"), Room.Pot->CanHarvest());
		TestFalse(TEXT("The stand-in can't be harvested"), Room.Pot->HarvestInto(Room.Tray));
		TestTrue(TEXT("The tray stays empty"), !Room.Tray->HasProduct());
		TestTrue(TEXT("The stand-in is still in its pot"), Room.Pot->GetLook().bHasPlant);
	}

	// Once the name is put back there is one ripe plant and no buds, as on the first evening.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(TEXT("The saved plant is back, and ripe"), Room.Pot->CanHarvest());
		TestFalse(TEXT("A pot that saves isn't marked"), Room.Pot->GetLook().bNotBeingSaved);
		TestFalse(TEXT("A tray that saves isn't marked"), Room.Tray->GetView().bNotBeingSaved);
		TestFalse(TEXT("An empty tray offers nothing"), Room.Tray->CanTakeProduct());
		TestTrue(TEXT("The tray is empty: one plant gave no second crop"), !Room.Tray->HasProduct());
		TestTrue(TEXT("An empty tray can take a harvest"), Room.Tray->CanTakeHarvest());
		TestTrue(TEXT("The saved plant can be harvested"), Room.Pot->HarvestInto(Room.Tray) && Room.Tray->HasProduct());
		TestTrue(TEXT("And its buds are offered"), Room.Tray->CanTakeProduct());
		TestFalse(TEXT("A full tray can't take another"), Room.Tray->CanTakeHarvest());
		return GuardedClearSave(*this, Room);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveHugeLampNumberTest, "FeloniousActivity.Save.A lamp number too big to save is refused",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveHugeLampNumberTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// The pot is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("Set Lamp was given a number"), EAutomationExpectedErrorFlags::Contains, 0);

	FPlantLook AtTheEnd;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::LookAfter(*Pot, 50);
		AtTheEnd = Pot->GetLook();

		// A real number, but far past what a save can hold: a slip in a Blueprint, or a modified game.
		// The lamp is saved with the pot, so taking it would stop the pot loading ever again.
		FGrowLampLight TooBright;
		TooBright.LightOutput = 1.0e13f;
		TooBright.BestDistanceCm = 40.f;
		TooBright.BurnDistanceCm = 25.f;
		Pot->SetLamp(TooBright, 80.f, true);

		FGrowLampLight Starter;
		Starter.LightOutput = 0.35f;
		Starter.BestDistanceCm = 40.f;
		Starter.BurnDistanceCm = 25.f;
		Pot->SetLamp(Starter, -1.0e13f, true);
	}

	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(TEXT("The plant is back as it was"), GuardedSamePlant(Room.Pot->GetLook(), AtTheEnd));
		return GuardedClearSave(*this, Room);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveHugePotNumberTest, "FeloniousActivity.Save.A pot with a number too big to save keeps its last save",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveHugePotNumberTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// The pot is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("isn't saved again in this run"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("so its plant can't be harvested"), EAutomationExpectedErrorFlags::Contains, 0);

	FPlantLook AtTheEnd;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), true);
		if (Pot == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::GrowUntilRipe(*Pot);
		if (!TestTrue(TEXT("The plant got ripe"), Pot->CanHarvest()))
		{
			return false;
		}
		AtTheEnd = Pot->GetLook();

		// A lamp with a slip in its table: every number in it fits in a save, but its best distance is
		// far below zero, which makes an hour of its light a number no save can hold. Written down,
		// it would stop the pot loading ever again, so the save has to keep the plant as it last was.
		UTestWatcher* Watcher = NewObject<UTestWatcher>(Pot);
		Watcher->WatchPot(*Pot);
		FGrowLampLight Slip;
		Slip.LightOutput = 1.f;
		Slip.BestDistanceCm = -1.0e12f;
		Pot->SetLamp(Slip, 300.f, true); // well above the plant
		TestTrue(TEXT("The lamp itself can be saved"), !Pot->GetLook().bNotBeingSaved && Pot->CanHarvest());
		Pot->AdvanceGameHours(1);
		TestTrue(TEXT("The pot's look says it isn't being saved"), Pot->GetLook().bNotBeingSaved);
		TestTrue(TEXT("Whoever draws the pot heard it at once"), Watcher->LastLook.bNotBeingSaved);
		TestFalse(TEXT("No harvest is offered"), Pot->CanHarvest());

		// What is on screen now isn't what the save holds, so it can't go to the tray either: the
		// save would keep the ripe plant, and the tray would get its buds as well.
		TestFalse(TEXT("A plant that isn't saved can't be harvested"), Pot->HarvestInto(Room.Tray));
		TestTrue(TEXT("The tray stays empty"), !Room.Tray->HasProduct());
	}

	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(TEXT("The plant is back as it last was saved"), GuardedSamePlant(Room.Pot->GetLook(), AtTheEnd));
		return GuardedClearSave(*this, Room);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveHugeBudNumberTest, "FeloniousActivity.Save.Buds with a number too big to save keep their last save",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveHugeBudNumberTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// The tray is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("aren't saved again in this run"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("so none can be taken"), EAutomationExpectedErrorFlags::Contains, 0);

	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
		{
			return false;
		}
	}

	float Grams = 0.f;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Room.Pot);
		SimTests::FRoom::GrowUntilRipe(*Room.Pot);
		if (!TestTrue(TEXT("The plant was harvested"), Room.Pot->HarvestInto(Room.Tray)))
		{
			return false;
		}
		Room.Tray->AdvanceGameHours(5);
		Grams = Room.Tray->GetView().WeightGrams;
		TestTrue(TEXT("Buds that are saved are offered"), Room.Tray->CanTakeProduct());

		// A drying spot hotter than the sun: a real number, but an hour of it leaves the buds with
		// numbers a save can't hold. The save has to keep them as they last were.
		UTestWatcher* Watcher = NewObject<UTestWatcher>(Room.Tray);
		Watcher->WatchTray(*Room.Tray);
		Room.Tray->DryingSpeed = 1.0e20f;
		Room.Tray->AdvanceGameHours(1);
		TestTrue(TEXT("The tray's view says they aren't being saved"), Room.Tray->GetView().bNotBeingSaved);
		TestTrue(TEXT("Whoever draws the tray heard it at once"), Watcher->LastView.bNotBeingSaved);
		TestTrue(TEXT("The buds are still there to look at"), Room.Tray->HasProduct());
		TestFalse(TEXT("They aren't offered"), Room.Tray->CanTakeProduct());

		// And none of them can be bagged: the save would give the same buds back as well.
		FPlantQualityReport Report;
		TestTrue(TEXT("Nothing can be taken from buds that aren't saved"), Room.Tray->TakeProduct(1.f, Report) == 0.f);
	}

	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("The tray holds the same %.1f g it last saved"), Grams), Grams > 1.f && Room.Tray->GetView().WeightGrams == Grams);
		TestTrue(TEXT("And they are offered again"), Room.Tray->CanTakeProduct() && !Room.Tray->GetView().bNotBeingSaved);
		FPlantQualityReport Report;
		TestTrue(TEXT("And they can be taken again"), Room.Tray->TakeProduct(1.f, Report) > 0.f);
		return GuardedClearSave(*this, Room);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveUnloadedTrayTest, "FeloniousActivity.Save.A tray that couldn't load its buds says so",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveUnloadedTrayTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	SimTests::FPlantTables Renamed;
	if (!Tables.Read(*this) || !Renamed.Read(*this))
	{
		return false;
	}
	Renamed.Rules = SimTests::ReadTable(*this, TEXT("Growing/DT_PlantRules.csv"), FPlantRulesRow::StaticStruct(), TEXT("VersionOne,"), TEXT("NewName,"));
	if (!Renamed.Rules.IsValid())
	{
		return false;
	}

	// The tray is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("which isn't in Rules Table"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("so nothing new can be hung here"), EAutomationExpectedErrorFlags::Contains, 0);

	// The first evening: a harvest on the tray, saved.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
		{
			return false;
		}
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), false);
		UProductBatchComponent* Tray = Room.AddTray(*this, Tables, true);
		if (Pot == nullptr || Tray == nullptr)
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Pot);
		SimTests::FRoom::GrowUntilRipe(*Pot);
		if (!TestTrue(TEXT("The plant was harvested"), Pot->HarvestInto(Tray)))
		{
			return false;
		}
	}

	// The rules row is renamed, so the tray can't load its buds. It shows none, and says why.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		UProductBatchComponent* Tray = Room.AddTray(*this, Renamed, true);
		if (Tray == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("Its view says it isn't being saved"), Tray->GetView().bNotBeingSaved);
		TestFalse(TEXT("It offers nothing"), Tray->CanTakeProduct());

		// It looks empty, but the save still holds a harvest here. A new one would be lost when the
		// first comes back, so no cut is offered, and one that comes anyway stays in its pot.
		TestFalse(TEXT("It can't take a harvest"), Tray->CanTakeHarvest());
		SimTests::FRoom::HangLamp(*Room.Pot);
		SimTests::FRoom::GrowUntilRipe(*Room.Pot);
		if (!TestTrue(TEXT("Another plant got ripe"), Room.Pot->CanHarvest()))
		{
			return false;
		}
		TestFalse(TEXT("It refuses one"), Room.Pot->HarvestInto(Tray));
		TestTrue(TEXT("The plant is still in its pot, and ripe"), Room.Pot->CanHarvest());
	}

	// Once the name is put back, the first harvest is there again.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		UProductBatchComponent* Tray = Room.AddTray(*this, Tables, true);
		TestTrue(TEXT("The first harvest is back, and offered"), Tray != nullptr && Tray->CanTakeProduct());
		return GuardedClearSave(*this, Room);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveUnreadableTest, "FeloniousActivity.Save.A pot and a tray that can't be read are left as they are",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveUnreadableTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// The pot and the tray are meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("couldn't load this pot from the save"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("couldn't load these buds from the save"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("so its plant can't be harvested"), EAutomationExpectedErrorFlags::Contains, 0);

	// A plant and buds whose saved bytes make no sense, in a file that is fine: the slip of some
	// other version of the game.
	SaveSim::FSection Plant;
	Plant.Version = SaveSim::PlantVersion;
	Plant.Payload = { 1, 2, 3 };
	SaveSim::FSection Buds;
	Buds.Version = SaveSim::BatchVersion;
	Buds.Payload = { 4, 5, 6, 7 };
	const auto StillThere = [&](const SimTests::FRoom& Room)
	{
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		const SaveSim::FSection* PlantNow = Save->FindSection(SaveSim::Section::Plant, TEXT("TestPot"));
		const SaveSim::FSection* BudsNow = Save->FindSection(SaveSim::Section::Batch, TEXT("TestTray"));
		return PlantNow != nullptr && *PlantNow == Plant && BudsNow != nullptr && *BudsNow == Buds;
	};
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		TestTrue(TEXT("Both were saved"), Save->WriteSection(SaveSim::Section::Plant, TEXT("TestPot"), Plant, Save->GetRunNumber())
			&& Save->WriteSection(SaveSim::Section::Batch, TEXT("TestTray"), Buds, Save->GetRunNumber()) && StillThere(Room));
	}

	// The room plays on with what it can show: a new seed and an empty tray. Neither is saved, or the
	// plant and the buds would be gone for the version that can read them.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(TEXT("The pot's look says it isn't being saved"), Room.Pot->GetLook().bNotBeingSaved);
		TestTrue(TEXT("The tray's view says so too"), Room.Tray->GetView().bNotBeingSaved);
		SimTests::FRoom::HangLamp(*Room.Pot);
		SimTests::FRoom::GrowUntilRipe(*Room.Pot);
		Room.Tray->AdvanceGameHours(5);
		TestTrue(TEXT("The new plant got ripe"), Room.Pot->GetLook().Stage == EPlantStage::Ripe);
		TestFalse(TEXT("No harvest is offered"), Room.Pot->CanHarvest() || Room.Tray->CanTakeHarvest());
		TestFalse(TEXT("And none is possible"), Room.Pot->HarvestInto(Room.Tray));
		TestTrue(TEXT("The save still holds both as they were"), StillThere(Room));
	}

	// And so do the files, after the game was closed.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		TestTrue(TEXT("Closing the game changed neither"), StillThere(Room));
		return GuardedClearSave(*this, Room);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveTextWithOrderTest, "FeloniousActivity.Save.An order and its text are saved together",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveTextWithOrderTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Plants;
	SimTests::FMoneyTables Tables;
	if (!Plants.Read(*this) || !Tables.Read(*this))
	{
		return false;
	}
	SimTests::FRoom Room;
	if (!Room.Open(*this, Plants, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
	{
		return false;
	}
	UEconomyComponent* Money = Room.AddMoney(*this, Tables, true);
	if (Money == nullptr)
	{
		return false;
	}

	// The first customer texts. The money side saves the order, and the phone, which hears of it from
	// the event, saves the text.
	UTestWatcher* Phone = NewObject<UTestWatcher>(Money);
	Phone->SaveTextsOf(*Money);
	SaveSim::FSection Before;
	for (int32 Hour = 0; Hour < 48 && Phone->TextsSaved == 0; ++Hour)
	{
		Before = Phone->SavedNow(SaveSim::Section::Orders);
		Money->AdvanceGameMinutes(60);
	}
	if (!TestTrue(TEXT("Somebody texted an order"), Phone->TextsSaved > 0))
	{
		return false;
	}

	// Both reach the save in one go, when everybody has heard. Were the order there already while the
	// phone was still writing, a crash just then would keep it and lose its text.
	TestTrue(TEXT("The order wasn't in the save yet when the phone saved its text"), Phone->OrdersThen == Before);
	TestFalse(TEXT("The order is in the save now"), Phone->SavedNow(SaveSim::Section::Orders) == Before);
	const SaveSim::FBytes Texts = Phone->SavedNow(SaveSim::Section::Phone).Payload;
	TestTrue(TEXT("And so is its text"), Texts.size() == 1 && Texts[0] == Phone->TextsSaved);
	return GuardedClearSave(*this, Room);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveEarlyHarvestTest, "FeloniousActivity.Save.A harvest before the tray has started is refused",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSaveEarlyHarvestTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// The tray is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("while this tray wasn't in play"), EAutomationExpectedErrorFlags::Contains, 0);

	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !GuardedClearSave(*this, Room))
		{
			return false;
		}
	}

	// The first evening: one harvest drying in the tray for two days, and the next plant ripe in the pot.
	float Grams = 0.f;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		SimTests::FRoom::HangLamp(*Room.Pot);
		SimTests::FRoom::GrowUntilRipe(*Room.Pot);
		if (!TestTrue(TEXT("The first plant was harvested"), Room.Pot->HarvestInto(Room.Tray)))
		{
			return false;
		}
		Room.Tray->AdvanceGameHours(48);
		Grams = Room.Tray->GetView().WeightGrams;
		Room.Pot->PlantSeed();
		SimTests::FRoom::GrowUntilRipe(*Room.Pot);
		if (!TestTrue(TEXT("The next plant got ripe"), Room.Pot->CanHarvest()))
		{
			return false;
		}
	}

	// The second evening. Actors in a level start in no fixed order, so something can ask the pot
	// for a harvest before the tray's own Begin Play. The tray hasn't read its save by then: taking
	// the new buds would lose a harvest: these, or the ones that were drying.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		// A tray as it is before its Begin Play: made and set up, but not started.
		UProductBatchComponent* Early = NewObject<UProductBatchComponent>(Room.Tray->GetOwner());
		Early->RulesTable = Tables.Rules.Get();
		Early->bSaveAndLoad = true;
		Early->SaveId = TEXT("TestTray");
		TestFalse(TEXT("A tray that hasn't started refuses the harvest"), Room.Pot->HarvestInto(Early));
		TestTrue(TEXT("The plant is still in its pot, and ripe"), Room.Pot->CanHarvest());
	}

	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), true))
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("The tray still holds the first harvest (%.1f g)"), Grams), Grams > 1.f && Room.Tray->GetView().WeightGrams == Grams);
		TestTrue(TEXT("The next plant is still in its pot, and ripe"), Room.Pot->CanHarvest());
		return GuardedClearSave(*this, Room);
	}
}
