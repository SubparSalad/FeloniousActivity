// The scale, played as a player would: buds from the stash jar by the handful, the pinch and the
// crumb, an exact bag, a light one and a heavy one, and all of it back after the game is closed
// and opened again.

#include "Crafting/WeighingComponent.h"

#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/AutomationTest.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "Tests/TestRoom.h"

namespace
{
	const FName ScaleEighth(TEXT("Eighth"));
	const FName ScaleGram(TEXT("Gram"));
	constexpr float ScaleJarGrams = 8.f;

	// Adds and takes back until the screen says this much, as a careful player does. The number of
	// presses it took, or 0 when it never got there.
	int32 ScaleWeighTo(UWeighingComponent& Scale, UProductBatchComponent& From, float Grams)
	{
		for (int32 Press = 1; Press < 200; ++Press)
		{
			const float ToGo = Grams - Scale.GetView().ReadingGrams;
			if (FMath::Abs(ToGo) < 0.01f)
			{
				return Press;
			}
			const EScaleGrab Grab = ToGo > 1.5f ? EScaleGrab::Handful : ToGo > 0.45f ? EScaleGrab::Pinch : EScaleGrab::Crumb;
			const EScaleAnswer Answer = ToGo > 0.f ? Scale.AddBuds(&From, Grab) : Scale.TakeBack(Grab);
			if (Answer != EScaleAnswer::Done)
			{
				return 0;
			}
		}
		return 0;
	}

	float ScaleGramsInBags(const UWeighingComponent& Scale)
	{
		float Grams = 0.f;
		for (const int32 Id : Scale.GetBagIds())
		{
			Grams += Scale.FindBag(Id)->Bag.TrueGrams;
		}
		return Grams;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeighThreeBagsTest, "FeloniousActivity.Scale.An exact bag, a light one and a heavy one",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeighThreeBagsTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Plants;
	SimTests::FScaleTables Tables;
	SimTests::FRoom Room;
	if (!Plants.Read(*this) || !Tables.Read(*this) || !Room.Open(*this, Plants, TEXT("ShortNotice"), false))
	{
		return false;
	}
	UWeighingComponent* Scale = Room.AddScale(*this, Tables, false);
	UProductBatchComponent* Other = Room.AddTray(*this, Plants, false);
	if (Scale == nullptr || Other == nullptr)
	{
		return false;
	}
	UProductBatchComponent& Jar = *Room.Tray;
	const TArray<FName> Sizes = Scale->GetSizes();
	TestTrue(TEXT("Version one has three bag sizes, smallest first"), Sizes.Num() == 3 && Sizes[0] == ScaleGram && Sizes[1] == ScaleEighth);
	TestTrue(TEXT("A new run has a whole pack of baggies"), Scale->GetView().BaggiesLeft == 100);
	TestTrue(TEXT("An empty jar has nothing to weigh"), Scale->AddBuds(&Jar, EScaleGrab::Handful) == EScaleAnswer::NothingLeft);

	if (!TestTrue(TEXT("The stash jar fills"), SimTests::FRoom::FillJar(Jar, Plants, Tables, ScaleJarGrams))
		|| !TestTrue(TEXT("So does another"), SimTests::FRoom::FillJar(*Other, Plants, Tables, 1.f)))
	{
		return false;
	}
	TestTrue(TEXT("It holds what the rules say"), FMath::IsNearlyEqual(SimTests::TrueGrams(Jar), ScaleJarGrams, 0.01f));
	TestTrue(TEXT("Its buds have their own name"), Jar.GetView().Product == FName(TEXT("PlumbersChoice")));
	TestFalse(TEXT("And are dry enough to sell"), Jar.GetView().bTooDamp);
	TestFalse(TEXT("A jar with buds in it can't be filled again"), SimTests::FRoom::FillJar(Jar, Plants, Tables, ScaleJarGrams));

	int32 Id = 0;
	TestTrue(TEXT("An empty pan can't be sealed"), Scale->Seal(ScaleEighth, 0.f, Id) == EScaleAnswer::PanEmpty && Id == 0);
	TestTrue(TEXT("Nothing can be taken off it"), Scale->TakeBack(EScaleGrab::Handful) == EScaleAnswer::PanEmpty);

	const struct
	{
		float Reading;
		CraftSim::EBagVerdict Verdict;
	} Makes[] = { { 3.5f, CraftSim::EBagVerdict::Exact }, { 3.3f, CraftSim::EBagVerdict::Light } };
	for (int32 Bag = 0; Bag < 2; ++Bag)
	{
		const int32 Presses = ScaleWeighTo(*Scale, Jar, Makes[Bag].Reading);
		AddInfo(FString::Printf(TEXT("%.1f g took %d presses"), Makes[Bag].Reading, Presses));
		TestTrue(TEXT("The screen gets to the weight, in a sensible number of presses"), Presses > 0 && Presses <= 30);
		TestTrue(TEXT("The buds on the pan still count as the jar's"),
			FMath::IsNearlyEqual(SimTests::TrueGrams(Jar) + ScaleGramsInBags(*Scale), ScaleJarGrams, 0.01f));
		TestTrue(TEXT("Buds of another jar don't go on top"), Scale->AddBuds(Other, EScaleGrab::Crumb) == EScaleAnswer::PanNotEmpty);
		TestTrue(TEXT("A player who saw another number seals nothing"),
			Scale->Seal(ScaleEighth, Makes[Bag].Reading - 0.1f, Id) == EScaleAnswer::ReadingChanged && Id == 0);
		TestTrue(TEXT("A size that isn't sold yet seals nothing"),
			Scale->Seal(FName(TEXT("Ounce")), Makes[Bag].Reading, Id) == EScaleAnswer::NotReady && Id == 0);
		if (!TestTrue(TEXT("The bag is sealed"), Scale->Seal(ScaleEighth, Scale->GetView().ReadingGrams, Id) == EScaleAnswer::Done))
		{
			return false;
		}
		const SaveSim::FBagSave* Made = Scale->FindBag(Id);
		if (!TestTrue(TEXT("And it's there"), Made != nullptr))
		{
			return false;
		}
		TestTrue(TEXT("It knows whether it's exact or light"), Made->Bag.Verdict == Makes[Bag].Verdict);
		TestTrue(TEXT("It knows what the screen said"), FMath::IsNearlyEqual(Made->Bag.ShownGrams, Makes[Bag].Reading, 0.01f));
		TestTrue(TEXT("It knows its size, its product and its baggie"), Scale->GetSizeOf(*Made) == ScaleEighth
			&& Made->ProductKey == "PlumbersChoice" && Made->PackagingRow == "Baggies_100" && Made->Bag.SmellReductionPercent > 0.f);
		TestTrue(TEXT("The pan is empty"), Scale->GetView().Source == nullptr && Scale->GetView().ReadingGrams == 0.f);
		TestTrue(TEXT("One baggie is gone"), Scale->GetView().BaggiesLeft == 99 - Bag);
		TestTrue(TEXT("The jar lost what the bags hold"),
			FMath::IsNearlyEqual(SimTests::TrueGrams(Jar) + ScaleGramsInBags(*Scale), ScaleJarGrams, 0.01f));
	}

	// The jar runs out: whatever is left goes in a bag sold as a gram.
	while (Scale->AddBuds(&Jar, EScaleGrab::Handful) == EScaleAnswer::Done)
	{
	}
	TestTrue(TEXT("The last bud is on the pan"), Scale->GetView().bNothingLeft && Scale->WhyNotAdd(&Jar) == EScaleAnswer::NothingLeft);
	TestTrue(TEXT("The rest is sealed"), Scale->Seal(ScaleGram, Scale->GetView().ReadingGrams, Id) == EScaleAnswer::Done);
	TestTrue(TEXT("It's more than a gram"), Scale->FindBag(Id) && Scale->FindBag(Id)->Bag.Verdict == CraftSim::EBagVerdict::Heavy);
	TestFalse(TEXT("The jar is empty, with no dust left to block it"), Jar.HasProduct());
	TestTrue(TEXT("Every gram is in a bag"), FMath::IsNearlyEqual(ScaleGramsInBags(*Scale), ScaleJarGrams, 0.01f));

	// Hands in the jar while its buds are on the pan: the pan gives way, and never shows buds that are gone.
	Scale->AddBuds(Other, EScaleGrab::Handful);
	FPlantQualityReport Report;
	Other->TakeProduct(SimTests::TrueGrams(*Other) - 0.2f, Report);
	TestTrue(TEXT("The screen follows the jar down"), Scale->GetView().ReadingGrams <= 0.21f);
	Other->TakeProduct(1.f, Report);
	TestTrue(TEXT("And to nothing"), Scale->GetView().ReadingGrams == 0.f && Scale->GetView().Source == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeighRunsOutOfBaggiesTest, "FeloniousActivity.Scale.No bag without a baggie, and none of wet buds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeighRunsOutOfBaggiesTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Plants;
	SimTests::FScaleTables Tables;
	SimTests::FRoom Room;
	if (!Plants.Read(*this) || !Tables.Read(*this) || !Room.Open(*this, Plants, TEXT("ShortNotice"), false)
		|| !TestTrue(TEXT("The jar fills"), SimTests::FRoom::FillJar(*Room.Tray, Plants, Tables, 200.f)))
	{
		return false;
	}
	UWeighingComponent* Scale = Room.AddScale(*this, Tables, false);
	if (Scale == nullptr)
	{
		return false;
	}
	int32 Id = 0;
	for (int32 Bag = 0; Bag < 100; ++Bag)
	{
		Scale->AddBuds(Room.Tray, EScaleGrab::Handful);
		if (Scale->Seal(ScaleGram, Scale->GetView().ReadingGrams, Id) != EScaleAnswer::Done)
		{
			AddError(FString::Printf(TEXT("Bag %d wasn't sealed"), Bag + 1));
			return false;
		}
	}
	const float InJar = SimTests::TrueGrams(*Room.Tray);
	Scale->AddBuds(Room.Tray, EScaleGrab::Handful);
	TestTrue(TEXT("The hundred-and-first has no baggie"), Scale->WhyNotSeal() == EScaleAnswer::NoBaggies
		&& Scale->Seal(ScaleGram, Scale->GetView().ReadingGrams, Id) == EScaleAnswer::NoBaggies);
	Scale->EmptyPan();
	TestTrue(TEXT("Its buds go back, and nothing was lost"), Scale->GetView().Source == nullptr && SimTests::TrueGrams(*Room.Tray) == InJar);

	// Buds as they come off a plant that is cut wet.
	UProductBatchComponent* Wet = Room.AddTray(*this, Plants, false);
	if (Wet == nullptr)
	{
		return false;
	}
	PlantSim::FBatch Cut = *Room.Tray->GetBuds();
	Cut.Moisture = 0.75f;
	FDataTableRowHandle Rules;
	Rules.DataTable = Plants.Rules.Get();
	Rules.RowName = FName(TEXT("VersionOne"));
	TestTrue(TEXT("Wet buds go in a tray"), Wet->ReceiveHarvest(Cut, Rules));
	TestTrue(TEXT("But not on the scale"), Wet->GetView().bTooDamp && Scale->AddBuds(Wet, EScaleGrab::Handful) == EScaleAnswer::TooDamp);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeighDustTest, "FeloniousActivity.Scale.Dust too light to weigh does not block the tray",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeighDustTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Plants;
	SimTests::FScaleTables Tables;
	SimTests::FRoom Room;
	if (!Plants.Read(*this) || !Tables.Read(*this) || !Room.Open(*this, Plants, TEXT("ShortNotice"), false)
		|| !TestTrue(TEXT("The tray fills"), SimTests::FRoom::FillJar(*Room.Tray, Plants, Tables, 0.3f)))
	{
		return false;
	}
	UWeighingComponent* Scale = Room.AddScale(*this, Tables, false);
	if (Scale == nullptr)
	{
		return false;
	}

	// One crumb often weighs too little to show. That isn't a bag.
	for (int32 Try = 0; Try < 50 && (Scale->GetView().Source == nullptr || Scale->GetView().ReadingGrams > 0.f); ++Try)
	{
		Scale->EmptyPan();
		Scale->AddBuds(Room.Tray, EScaleGrab::Crumb);
	}
	int32 Id = 0;
	TestTrue(TEXT("A crumb lies on the pan, and the scale says nothing"), Scale->GetView().Source != nullptr && Scale->GetView().ReadingGrams == 0.f);
	TestTrue(TEXT("It can't be sealed"), Scale->Seal(ScaleGram, 0.f, Id) == EScaleAnswer::PanEmpty && Scale->GetView().BaggiesLeft == 100);

	// The scale says 0.3 with a little less than that on it. The rest can't be weighed any more.
	for (int32 Try = 0; Try < 50 && Scale->GetView().ReadingGrams < 0.29f; ++Try)
	{
		Scale->AddBuds(Room.Tray, EScaleGrab::Crumb);
	}
	TestFalse(TEXT("There is dust left on the tray"), Scale->GetView().bNothingLeft);
	TestTrue(TEXT("What the other players are sent never says how much"), Room.Tray->GetView().WeightGrams == FMath::RoundToFloat(3.f) / 10.f);
	const float Reading = Scale->GetView().ReadingGrams;
	TestTrue(TEXT("The bag is sealed"), Scale->Seal(ScaleGram, Reading, Id) == EScaleAnswer::Done);
	const SaveSim::FBagSave* Made = Scale->FindBag(Id);
	TestTrue(TEXT("The dust is in it, and it remembers what the scale said"), Made
		&& FMath::IsNearlyEqual(Made->Bag.TrueGrams, 0.3f, 0.001f) && Made->Bag.ShownGrams == Reading);
	TestTrue(TEXT("The tray is empty and takes the next harvest"), !Room.Tray->HasProduct() && Room.Tray->CanTakeHarvest());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeighSaveTest, "FeloniousActivity.Scale.Bags, baggies and the jar come back after a restart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeighSaveTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Plants;
	SimTests::FScaleTables Tables;
	if (!Plants.Read(*this) || !Tables.Read(*this))
	{
		return false;
	}
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Plants, TEXT("ShortNotice"), false) || !SimTests::ClearTestSave(*this, Room))
		{
			return false;
		}
	}

	float InJar = 0.f;
	float InBag = 0.f;
	float InSecond = 0.f;
	{
		SimTests::FRoom Room;
		UWeighingComponent* Scale = Room.Open(*this, Plants, TEXT("ShortNotice"), true) ? Room.AddScale(*this, Tables, true) : nullptr;
		if (Scale == nullptr)
		{
			return false;
		}
		TestFalse(TEXT("A new run's jar wasn't in the save, so it's filled"), Room.Tray->WasRestored());
		SimTests::FRoom::FillJar(*Room.Tray, Plants, Tables, ScaleJarGrams);

		// Buds that aren't saved would come back on the next load, with the bag beside them.
		UProductBatchComponent* Unsaved = Room.AddTray(*this, Plants, false);
		AddExpectedError(TEXT("aren't saved, so none can be weighed out"), EAutomationExpectedErrorFlags::Contains, 1);
		TestTrue(TEXT("Buds that aren't saved can't be weighed out"), Unsaved
			&& SimTests::FRoom::FillJar(*Unsaved, Plants, Tables, 1.f) && Scale->AddBuds(Unsaved, EScaleGrab::Pinch) == EScaleAnswer::NotReady);

		int32 Id = 0;
		if (!TestTrue(TEXT("A bag is sealed"), ScaleWeighTo(*Scale, *Room.Tray, 1.f) > 0
				&& Scale->Seal(ScaleGram, Scale->GetView().ReadingGrams, Id) == EScaleAnswer::Done))
		{
			return false;
		}
		InBag = Scale->FindBag(Id)->Bag.TrueGrams;
		InJar = SimTests::TrueGrams(*Room.Tray);

		// The game stops with buds on the pan.
		Scale->AddBuds(Room.Tray, EScaleGrab::Handful);
	}
	{
		SimTests::FRoom Room;
		UWeighingComponent* Scale = Room.Open(*this, Plants, TEXT("ShortNotice"), true) ? Room.AddScale(*this, Tables, true) : nullptr;
		if (Scale == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The jar is back as it was, and isn't filled again"), Room.Tray->WasRestored() && SimTests::TrueGrams(*Room.Tray) == InJar);
		TestTrue(TEXT("It still says what it holds"), Room.Tray->GetView().Product == FName(TEXT("PlumbersChoice")));
		TestTrue(TEXT("The pan is empty: its buds never left the jar"), Scale->GetView().Source == nullptr);
		const TArray<int32> Ids = Scale->GetBagIds();
		TestTrue(TEXT("The bag is back"), Ids.Num() == 1 && Scale->FindBag(Ids[0])->Bag.TrueGrams == InBag
			&& Scale->FindBag(Ids[0])->ProductKey == "PlumbersChoice");
		TestTrue(TEXT("So is the count of baggies"), Scale->GetView().BaggiesLeft == 99);

		// A second bag is made, and a customer walks off with the first.
		int32 Second = 0;
		SaveSim::FBagSave Sold;
		TestTrue(TEXT("Another bag is sealed"), ScaleWeighTo(*Scale, *Room.Tray, 1.f) > 0
			&& Scale->Seal(ScaleGram, Scale->GetView().ReadingGrams, Second) == EScaleAnswer::Done);
		InSecond = Scale->FindBag(Second)->Bag.TrueGrams;
		TestTrue(TEXT("The first is taken, with all that was in it"), Scale->CanTakeBag(Ids[0]) && Scale->TakeBag(Ids[0], Sold)
			&& Sold.Bag.TrueGrams == InBag && Sold.ProductKey == "PlumbersChoice");
		TestTrue(TEXT("It can't be taken twice"), !Scale->CanTakeBag(Ids[0]) && !Scale->TakeBag(Ids[0], Sold) && Scale->GetView().SealedBags == 1);
	}
	{
		SimTests::FRoom Room;
		UWeighingComponent* Scale = Room.Open(*this, Plants, TEXT("ShortNotice"), true) ? Room.AddScale(*this, Tables, true) : nullptr;
		if (Scale == nullptr)
		{
			return false;
		}
		const TArray<int32> Ids = Scale->GetBagIds();
		TestTrue(TEXT("The bag that was taken stays gone after another restart"), Ids.Num() == 1 && Scale->FindBag(Ids[0])->Bag.TrueGrams == InSecond);
	}

	// A save with bags this game can't read: nothing is weighed out, and nothing is written over them.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Plants, TEXT("ShortNotice"), true))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		SaveSim::FSection Broken = *Save->FindSection(SaveSim::Section::Bags, TEXT("TestScale"));
		Broken.Version = 99;
		Save->WriteSection(SaveSim::Section::Bags, TEXT("TestScale"), Broken, Save->GetRunNumber());

		AddExpectedError(TEXT("couldn't load the scale"), EAutomationExpectedErrorFlags::Contains, 1);
		UWeighingComponent* Scale = Room.AddScale(*this, Tables, true);
		if (Scale == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("Nothing goes on the scale"), Scale->GetView().bNotBeingSaved
			&& Scale->AddBuds(Room.Tray, EScaleGrab::Handful) == EScaleAnswer::NotBeingSaved);
		const SaveSim::FSection* Still = Save->FindSection(SaveSim::Section::Bags, TEXT("TestScale"));
		TestTrue(TEXT("The bags are still in the save"), Still && Still->Version == 99);
		return SimTests::ClearTestSave(*this, Room);
	}
}
