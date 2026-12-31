// The phone beside the selling model, as the players meet it: what is on its screen when an order
// comes, after a yes or a no and after loading, and when it must leave the save alone. The words
// and the log have tests of their own, which need no Unreal (bash Tools/test-sim.sh).
//
// The files are in Saved/SaveGames/FeloniousTests/, never in the folder of the run you're
// playing. Each test checks that first, and does nothing if it isn't so.

#include "Phone/PhoneComponent.h"

#include "Economy/EconomyComponent.h"
#include "Economy/EconomyDataRows.h"
#include "GameFramework/Actor.h"
#include "Growing/PlantGrowthComponent.h"
#include "Misc/AutomationTest.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "Story/StoryRows.h"
#include "Tests/TestRoom.h"

// The helpers have names of their own, because Unreal may compile every test file in this
// folder as one, and two helpers with the same name would then clash.
namespace
{
	struct FPhoneTables
	{
		SimTests::FPlantTables Plants; // every test room has a pot in it
		SimTests::FMoneyTables Money;
		TStrongObjectPtr<UDataTable> Lines; // DT_Barks

		bool Read(FAutomationTestBase& Test)
		{
			Lines = SimTests::ReadTable(Test, TEXT("Story/DT_Barks.csv"), FBarkRow::StaticStruct());
			return Plants.Read(Test) && Money.Read(Test) && Lines.IsValid();
		}
	};

	// One evening with the phone: a room, its save, and the phone with the money side beside it.
	struct FPhoneEvening
	{
		SimTests::FRoom Room;
		USaveGameSubsystem* Save = nullptr;
		UPhoneComponent* Phone = nullptr;
		UEconomyComponent* Money = nullptr;

		// The room and the tests' own save, before anything plays. False if the save isn't theirs.
		bool Open(FAutomationTestBase& Test, const FPhoneTables& Tables)
		{
			const FString Folder = USaveGameSubsystem::GetSaveFolder();
			if (!Test.TestTrue(FString::Printf(TEXT("The save folder is the tests' own (%s)"), *Folder), Folder.EndsWith(TEXT("FeloniousTests")))
				|| !Room.Open(Test, Tables.Plants, TEXT("ShortNotice"), false))
			{
				return false;
			}
			Save = USaveGameSubsystem::Get(Room.Pot);
			return Test.TestTrue(TEXT("The room has a save, and it can be written"), Save != nullptr && Save->CanSave())
				&& Test.TestTrue(FString::Printf(TEXT("The open save is the tests' own (%s)"), *Save->GetOpenFolder()), Save->GetOpenFolder() == Folder);
		}

		// The run starts, or carries on from the save.
		bool Play(FAutomationTestBase& Test, const FPhoneTables& Tables, bool bSave)
		{
			Phone = Room.AddMoneyAndPhone(Test, Tables.Money, Tables.Lines.Get(), bSave);
			Money = Phone ? Phone->GetOwner()->FindComponentByClass<UEconomyComponent>() : nullptr;
			return Money != nullptr;
		}

		const SaveSim::FSection* Saved() const
		{
			return Save->FindSection(SaveSim::Section::Phone, FString());
		}
	};

	bool ClearPhoneTestSave(FAutomationTestBase& Test, FPhoneEvening& Evening)
	{
		return Test.TestTrue(TEXT("The tests' last save can be deleted"), Evening.Save->DeleteSave() && Evening.Save->CanSave());
	}

	const FPhoneCardView* FindPhoneCard(const UPhoneComponent& Phone, int32 Order)
	{
		for (const FPhoneCardView& Card : Phone.GetCards())
		{
			if (Card.Order == Order)
			{
				return &Card;
			}
		}
		return nullptr;
	}

	const FPhoneTextView* FindPhoneText(const UPhoneComponent& Phone, int32 Order)
	{
		for (const FPhoneTextView& Text : Phone.GetTexts())
		{
			if (Text.Order == Order)
			{
				return &Text;
			}
		}
		return nullptr;
	}

	bool AsksOnPhone(const UPhoneComponent& Phone, int32 Order)
	{
		const FPhoneCardView* Card = FindPhoneCard(Phone, Order);
		return Card != nullptr && Card->bNeedsAnswer;
	}

	// An order that waits for a yes or a no, as the money side has it, or 0.
	int32 WaitingOrder(const UEconomyComponent& Money)
	{
		const FEconomyView View = Money.GetView();
		for (const FEconomyOrderView& Order : View.Orders)
		{
			if (Order.Status == EEconomyOrderStatus::Texted)
			{
				return Order.OrderId;
			}
		}
		return 0;
	}

	// Plays until somebody texts an order, for two weeks at most. Its number, or 0 and a failed test.
	int32 WaitForPhoneOrder(FAutomationTestBase& Test, UEconomyComponent& Money)
	{
		for (int32 Step = 0; Step < 14 * 24 * 4 && WaitingOrder(Money) == 0; ++Step)
		{
			Money.AdvanceGameMinutes(15);
		}
		const int32 Order = WaitingOrder(Money);
		Test.TestTrue(TEXT("Somebody texts an order"), Order != 0);
		return Order;
	}

	bool SamePhoneTexts(const UPhoneComponent& Phone, const TArray<FPhoneTextView>& Texts)
	{
		if (Phone.GetTexts().Num() != Texts.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < Texts.Num(); ++Index)
		{
			const FPhoneTextView& A = Phone.GetTexts()[Index];
			const FPhoneTextView& B = Texts[Index];
			if (A.Thread != B.Thread || A.Minute != B.Minute || A.Row != B.Row || A.Order != B.Order || A.bRead != B.bRead || A.Values.Num() != B.Values.Num())
			{
				return false;
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhoneAnswersTest, "FeloniousActivity.Phone.An order takes one answer and its card shows it",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPhoneAnswersTest::RunTest(const FString& Parameters)
{
	FPhoneTables Tables;
	FPhoneEvening Evening;
	if (!Tables.Read(*this) || !Evening.Open(*this, Tables) || !ClearPhoneTestSave(*this, Evening) || !Evening.Play(*this, Tables, false))
	{
		return false;
	}
	UPhoneComponent& Phone = *Evening.Phone;
	TestTrue(TEXT("A new run starts with an empty phone"), Phone.GetTexts().IsEmpty() && Phone.GetCards().IsEmpty());

	const int32 First = WaitForPhoneOrder(*this, *Evening.Money);
	const FPhoneTextView* Text = FindPhoneText(Phone, First);
	if (First == 0 || !TestTrue(TEXT("The order is a text on the phone"), Text != nullptr))
	{
		return false;
	}
	TestTrue(TEXT("The text has words and is unread"), !Text->Row.IsNone() && !Text->bRead && Phone.GetUnread() > 0);
	TestTrue(TEXT("Its card asks for an answer"), AsksOnPhone(Phone, First));

	// In version one nothing else happens at a yes, so the card has only the answer itself to go by.
	TestTrue(TEXT("The order takes a yes"), Phone.Answer(First, true));
	const FPhoneCardView* Card = FindPhoneCard(Phone, First);
	TestTrue(TEXT("At once, its card is still open and asks no more"), Card != nullptr && !Card->bNeedsAnswer && Card->Ended == static_cast<uint8>(PhoneSim::EEnding::Open));
	TestFalse(TEXT("It takes no second answer"), Phone.Answer(First, false));

	const int32 Second = WaitForPhoneOrder(*this, *Evening.Money);
	if (Second == 0)
	{
		return false;
	}
	TestTrue(TEXT("The next order asks for an answer too"), Second != First && AsksOnPhone(Phone, Second));
	TestTrue(TEXT("It takes a no"), Phone.Answer(Second, false));
	Card = FindPhoneCard(Phone, Second);
	TestTrue(TEXT("At once, its card says you declined"), Card != nullptr && !Card->bNeedsAnswer && Card->Ended == static_cast<uint8>(PhoneSim::EEnding::Declined));

	// The debug room says yes without the phone.
	const int32 Third = WaitForPhoneOrder(*this, *Evening.Money);
	TestTrue(TEXT("A yes that didn't come from the phone shows on it too"),
		Third != 0 && AsksOnPhone(Phone, Third) && Evening.Money->AnswerOrder(Third, true) && !AsksOnPhone(Phone, Third));
	TestTrue(TEXT("A run that doesn't save leaves no phone in the save"), Evening.Saved() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhoneComesBackTest, "FeloniousActivity.Phone.The texts are there as soon as the game is loaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPhoneComesBackTest::RunTest(const FString& Parameters)
{
	FPhoneTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	// The first evening ends with an order nobody has answered.
	TArray<FPhoneTextView> Texts;
	int32 Order = 0;
	{
		FPhoneEvening Evening;
		if (!Evening.Open(*this, Tables) || !ClearPhoneTestSave(*this, Evening) || !Evening.Play(*this, Tables, true))
		{
			return false;
		}
		Order = WaitForPhoneOrder(*this, *Evening.Money);
		Texts = Evening.Phone->GetTexts();
	}
	if (Order == 0)
	{
		return false;
	}

	// The next one looks at the phone before a single minute has passed.
	{
		FPhoneEvening Evening;
		if (!Evening.Open(*this, Tables) || !Evening.Play(*this, Tables, true))
		{
			return false;
		}
		TestTrue(TEXT("Every text is back as it was"), !Texts.IsEmpty() && SamePhoneTexts(*Evening.Phone, Texts));
		TestTrue(TEXT("The order still asks for its answer"), AsksOnPhone(*Evening.Phone, Order));

		// Next, a save from before the phone kept anything.
		TestTrue(TEXT("The phone's part can be taken out of the save"), Evening.Save->RemoveSection(SaveSim::Section::Phone, FString(), Evening.Save->GetRunNumber()));
	}
	{
		FPhoneEvening Evening;
		if (!Evening.Open(*this, Tables) || !Evening.Play(*this, Tables, true))
		{
			return false;
		}
		TestTrue(TEXT("In a save from before the phone, the open order asks for its answer"), AsksOnPhone(*Evening.Phone, Order));
		TestTrue(TEXT("The phone is in the save from then on"), Evening.Saved() != nullptr);
		TestTrue(TEXT("The order takes a yes"), Evening.Phone->Answer(Order, true) && !AsksOnPhone(*Evening.Phone, Order));
		return ClearPhoneTestSave(*this, Evening);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhoneDeletedRunTest, "FeloniousActivity.Phone.A deleted run's texts stay out of the next run",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPhoneDeletedRunTest::RunTest(const FString& Parameters)
{
	FPhoneTables Tables;
	FPhoneEvening Evening;
	if (!Tables.Read(*this) || !Evening.Open(*this, Tables) || !ClearPhoneTestSave(*this, Evening) || !Evening.Play(*this, Tables, true))
	{
		return false;
	}
	UPhoneComponent& Old = *Evening.Phone;
	UEconomyComponent& OldMoney = *Evening.Money;
	if (WaitForPhoneOrder(*this, OldMoney) == 0)
	{
		return false;
	}
	TestTrue(TEXT("The run's texts are in the save"), Evening.Saved() != nullptr);
	TestTrue(TEXT("The save can be deleted for a new run"), Evening.Save->DeleteSave());

	// The old level plays on for two days before the next one opens, and more texts come.
	const int32 TextsBefore = Old.GetTexts().Num();
	OldMoney.AdvanceGameMinutes(2 * 24 * 60);
	TestTrue(TEXT("The old phone went on getting texts"), Old.GetTexts().Num() > TextsBefore);
	TestTrue(TEXT("None of them is in the save"), Evening.Saved() == nullptr);
	TestFalse(TEXT("So there is no run to continue"), Evening.Save->HasLoadedSave());

	// The new run, in the same room as the level opened again would be.
	if (!Evening.Play(*this, Tables, true))
	{
		return false;
	}
	TestTrue(TEXT("The new run starts with an empty phone"), Evening.Phone->GetTexts().IsEmpty() && Evening.Phone->GetCards().IsEmpty());
	return ClearPhoneTestSave(*this, Evening);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhoneUnreadableMoneyTest, "FeloniousActivity.Phone.When the money can't be read the saved texts are left as they are",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPhoneUnreadableMoneyTest::RunTest(const FString& Parameters)
{
	FPhoneTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}
	// The money side is meant to complain here, in red. Anything else that goes wrong still fails the test.
	AddExpectedError(TEXT("couldn't load the cash and orders from the save"), EAutomationExpectedErrorFlags::Contains, 0);

	SaveSim::FSection Before;
	{
		FPhoneEvening Evening;
		if (!Evening.Open(*this, Tables) || !ClearPhoneTestSave(*this, Evening) || !Evening.Play(*this, Tables, true)
			|| WaitForPhoneOrder(*this, *Evening.Money) == 0 || !TestTrue(TEXT("The run's texts are in the save"), Evening.Saved() != nullptr))
		{
			return false;
		}
		Before = *Evening.Saved();

		const SaveSim::FSection* Money = Evening.Save->FindSection(SaveSim::Section::Money, FString());
		if (!TestTrue(TEXT("The run's cash is in the save"), Money != nullptr))
		{
			return false;
		}
		SaveSim::FSection Damaged = *Money;
		Damaged.Payload.clear();
		TestTrue(TEXT("The cash can be damaged"), Evening.Save->WriteSection(SaveSim::Section::Money, FString(), MoveTemp(Damaged), Evening.Save->GetRunNumber()));
	}
	{
		FPhoneEvening Evening;
		if (!Evening.Open(*this, Tables) || !Evening.Play(*this, Tables, true))
		{
			return false;
		}
		TestFalse(TEXT("The money side says the run playing isn't the saved one"), Evening.Money->IsSaving());
		TestTrue(TEXT("The stand-in run starts with an empty phone"), Evening.Phone->GetTexts().IsEmpty() && Evening.Phone->GetCards().IsEmpty());
		const int32 Order = WaitForPhoneOrder(*this, *Evening.Money);
		TestTrue(TEXT("Its orders still come and can be answered"), Order != 0 && AsksOnPhone(*Evening.Phone, Order) && Evening.Phone->Answer(Order, false));
		TestTrue(TEXT("The saved texts are just as they were"), Evening.Saved() != nullptr && *Evening.Saved() == Before);
		return ClearPhoneTestSave(*this, Evening);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhoneOwnTablesTest, "FeloniousActivity.Phone.With nothing set by hand an order still arrives",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPhoneOwnTablesTest::RunTest(const FString& Parameters)
{
	FPhoneTables Tables;
	FPhoneEvening Evening;
	if (!Tables.Read(*this) || !Evening.Open(*this, Tables) || !ClearPhoneTestSave(*this, Evening))
	{
		return false;
	}
	UPhoneComponent* Phone = Evening.Room.AddPhoneAsTheGameDoes(*this);
	UEconomyComponent* Money = Phone ? Phone->GetOwner()->FindComponentByClass<UEconomyComponent>() : nullptr;
	if (Money == nullptr)
	{
		return false;
	}
	const int32 Order = WaitForPhoneOrder(*this, *Money);
	TestTrue(TEXT("The order is a text on the phone, and it asks for an answer"), Order != 0 && FindPhoneText(*Phone, Order) != nullptr && AsksOnPhone(*Phone, Order));
	return ClearPhoneTestSave(*this, Evening);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhoneOldClockSaveTest, "FeloniousActivity.Phone.A save from before the money carries on from its clock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPhoneOldClockSaveTest::RunTest(const FString& Parameters)
{
	FPhoneTables Tables;
	FPhoneEvening Evening;
	if (!Tables.Read(*this) || !Evening.Open(*this, Tables) || !ClearPhoneTestSave(*this, Evening))
	{
		return false;
	}
	SaveSim::FClockSave Clock;
	Clock.GameMinutes = 19 * SaveSim::MinutesPerDay + 12 * 60; // noon on day 20
	Evening.Save->WriteSection(SaveSim::Section::Clock, FString(), SaveSim::WriteClock(Clock), Evening.Save->GetRunNumber());
	if (!Evening.Play(*this, Tables, true))
	{
		return false;
	}
	const FEconomyView View = Evening.Money->GetView();
	TestTrue(TEXT("The money starts on the clock's day"), View.Day == 20);
	TestTrue(TEXT("No order was made up for the days before"), View.Orders.IsEmpty());
	// Rent is on, so the landlord may remind the player of the next one.
	for (const FPhoneTextView& Text : Evening.Phone->GetTexts())
	{
		TestTrue(TEXT("Only the landlord writes"), Text.Thread == FName(TEXT("Pruitt")) && Text.Order == 0);
	}
	return ClearPhoneTestSave(*this, Evening);
}

