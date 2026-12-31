// Who is standing at the front door, through quitting and playing again. A knock is sent once,
// so a hallway that waits for it shows nobody after loading. The hallway in these tests
// (TestHallway.h) follows the rule the real one is built by in build week 15, and must never
// miss anybody or show anybody twice.
//
// The files are in Saved/SaveGames/FeloniousTests/, never in the folder of the run you're
// playing. Each test checks that first, and does nothing if it isn't so.

#include "Economy/EconomyComponent.h"
#include "Economy/EconomyDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "Misc/AutomationTest.h"
#include "Saving/SaveGameSubsystem.h"
#include "Tests/TestHallway.h"
#include "Tests/TestRoom.h"

// The helpers have names of their own, because Unreal may compile every test file in this
// folder as one, and two helpers with the same name would then clash.
namespace
{
	struct FDoorTables
	{
		SimTests::FPlantTables Plants; // every test room has a pot in it
		SimTests::FMoneyTables Money;

		bool Read(FAutomationTestBase& Test)
		{
			return Plants.Read(Test) && Money.Read(Test);
		}
	};

	// Deletes the tests' own save, so nothing is left from the last test. False if the save
	// subsystem isn't there or isn't using the tests' folder.
	bool ClearDoorTestSave(FAutomationTestBase& Test, const FDoorTables& Tables)
	{
		const FString Folder = USaveGameSubsystem::GetSaveFolder();
		SimTests::FRoom Room;
		if (!Test.TestTrue(FString::Printf(TEXT("The save folder is the tests' own (%s)"), *Folder), Folder.EndsWith(TEXT("FeloniousTests")))
			|| !Room.Open(Test, Tables.Plants, TEXT("ShortNotice"), false))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		return Test.TestTrue(TEXT("The room has a save, and it can be written"), Save != nullptr && Save->CanSave())
			&& Test.TestTrue(FString::Printf(TEXT("The open save is the tests' own (%s)"), *Save->GetOpenFolder()), Save->GetOpenFolder() == Folder)
			&& Test.TestTrue(TEXT("The tests' last save can be deleted"), Save->DeleteSave() && Save->CanSave());
	}

	// Starts a game that saves, with a hallway in it. It carries on from the save if there is one.
	UTestHallway* PlayWithHallway(FAutomationTestBase& Test, SimTests::FRoom& Room, const FDoorTables& Tables, bool bHallwayFirst, int32 AsVersion)
	{
		return Room.Open(Test, Tables.Plants, TEXT("ShortNotice"), false)
			? Room.AddMoneyAndHallway(Test, Tables.Money, true, bHallwayFirst, AsVersion) : nullptr;
	}

	// Everything an event says, on one line. A new field in FEconomyEvent stops the build here
	// until it is added.
	FString DoorEventText(const FEconomyEvent& Event)
	{
		const auto& [Type, Minute, OrderId, Customer, Package, Bill, AmountUSD, Grams, VisitMinute, bFirstVisit, Line, BagLine, MemoryLine,
			TrustEvent, TrustChange, Friend, bOnCredit, TrustLevel, MemoryDetail, Count, AskedPackage, bByText, bFoundAtHome] = Event;
		return FString::Printf(TEXT("%s, order %d for %s, knocked at %lld, due at %lld, first visit %d, says %s, or %s about %s (%.3f), trust level %d, type %d; ")
			TEXT("and what a knock leaves empty: %s %.2f %.2f %s %.3f %s %d %d %s %d %d"),
			*Customer.ToString(), OrderId, *Package.ToString(), static_cast<long long>(Minute), static_cast<long long>(VisitMinute), static_cast<int32>(bFirstVisit),
			*Line.ToString(), *MemoryLine.ToString(), *TrustEvent.ToString(), MemoryDetail, static_cast<int32>(TrustLevel), static_cast<int32>(Type),
			*Bill.ToString(), AmountUSD, Grams, *BagLine.ToString(), TrustChange, *Friend.ToString(), static_cast<int32>(bOnCredit), Count, *AskedPackage.ToString(),
			static_cast<int32>(bByText), static_cast<int32>(bFoundAtHome));
	}

	bool IsAtDoor(const FEconomyOrderView& Order)
	{
		return Order.Status == EEconomyOrderStatus::AtDoor || Order.Status == EEconomyOrderStatus::Haggling;
	}

	// Whether this visitor should haggle. The weeks below decide it by the order's number.
	bool ShouldHaggle(int32 OrderId)
	{
		return OrderId % 3 == 1;
	}

	// Says yes to every text. The yes fixes the price, so the phone's price is set just before each one:
	// the lowest there is, which everybody pays, or half way from what they usually pay to the
	// most they would, so that they haggle.
	template <typename ToHaggleType>
	void AcceptEveryOrderAtItsPrice(UEconomyComponent& Economy, const FDoorTables& Tables, ToHaggleType ToHaggle)
	{
		const FEconomyView View = Economy.GetView();
		for (const FEconomyOrderView& Order : View.Orders)
		{
			if (Order.Status != EEconomyOrderStatus::Texted)
			{
				continue;
			}
			const FCustomerRow* Customer = Tables.Money.Customers->FindRow<FCustomerRow>(Order.Customer, TEXT("DoorVisitorsTest"));
			if (Customer != nullptr)
			{
				Economy.SetPricePerGram(ToHaggle(Order.OrderId) ? (Customer->PaysPerGramUSD + Customer->HaggleLimitPerGramUSD) / 2.f : 0.f);
			}
			Economy.AnswerOrder(Order.OrderId, true);
		}
	}

	// Hands over the bag this order asks for.
	EEconomyOfferResult HandOverTheBag(UEconomyComponent& Economy, const FDoorTables& Tables, const FEconomyOrderView& Order)
	{
		const FPackageSizeRow* Size = Tables.Money.PackageSizes->FindRow<FPackageSizeRow>(Order.Package, TEXT("DoorVisitorsTest"));
		return Size == nullptr ? EEconomyOfferResult::NotAtDoor : Economy.DebugOfferBag(Order.OrderId, Size->Grams);
	}

	// How far the visit had got when the game was quit.
	enum class EDoorMoment : uint8
	{
		Knocking,
		Opened,
		Haggling
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDoorQuitAndPlayAgainTest, "FeloniousActivity.Door.Whoever is at the door when you quit stands there once when you play again",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDoorQuitAndPlayAgainTest::RunTest(const FString& Parameters)
{
	FDoorTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}

	for (const EDoorMoment Moment : { EDoorMoment::Knocking, EDoorMoment::Opened, EDoorMoment::Haggling })
	{
		// Things in a level start in no fixed order, so the hallway may ask who is there before
		// the money side has read its save, or after.
		for (const bool bHallwayFirst : { false, true })
		{
			const FString Case = FString::Printf(TEXT("(quit while %s, %s starts first) "),
				Moment == EDoorMoment::Knocking ? TEXT("they knock") : Moment == EDoorMoment::Opened ? TEXT("the door is open") : TEXT("they haggle"),
				bHallwayFirst ? TEXT("the hallway") : TEXT("the money side"));
			if (!ClearDoorTestSave(*this, Tables))
			{
				return false;
			}

			// The first evening: somebody knocks, and the game is quit.
			FEconomyEvent Knock;
			int64 FirstOffer = 0;
			{
				SimTests::FRoom Evening;
				UTestHallway* Hallway = PlayWithHallway(*this, Evening, Tables, bHallwayFirst, 0);
				if (Hallway == nullptr)
				{
					return false;
				}
				for (int32 Hour = 0; Hour < 14 * 24 && Hallway->Figures.IsEmpty(); ++Hour)
				{
					AcceptEveryOrderAtItsPrice(*Hallway->Economy, Tables, [Moment](int32) { return Moment == EDoorMoment::Haggling; });
					Hallway->Economy->AdvanceGameMinutes(60);
				}
				if (!TestTrue(Case + TEXT("One customer walked in and knocked once"), Hallway->Figures.Num() == 1 && Hallway->Figures[0].bWalkedIn
					&& Hallway->Figures[0].Knocks == 1 && Hallway->KnocksHeard.Num() == 1))
				{
					return false;
				}
				Knock = Hallway->KnocksHeard[0];
				if (Moment != EDoorMoment::Knocking)
				{
					Hallway->OpenDoorTo(Knock.OrderId);
					TestTrue(Case + TEXT("They said hello when the door opened"), Hallway->Figures[0].Hellos == 1);
				}
				if (Moment == EDoorMoment::Haggling)
				{
					TestTrue(Case + TEXT("They made a counter-offer"),
						HandOverTheBag(*Hallway->Economy, Tables, Hallway->Economy->GetView().Orders[0]) == EEconomyOfferResult::Haggling);
					const EconomySim::FOrder* Offered = EconomySim::FindOrder(Hallway->Economy->GetModel(), Knock.OrderId);
					FirstOffer = Offered ? Offered->OfferPrice : 0;
				}
			}

			// Played again.
			SimTests::FRoom Again;
			UTestHallway* Hallway = PlayWithHallway(*this, Again, Tables, bHallwayFirst, 0);
			if (Hallway == nullptr || !TestTrue(Case + TEXT("They stand there again"), Hallway->Figures.Num() == 1))
			{
				return false;
			}
			const FString Said = DoorEventText(Knock);
			const FString Now = DoorEventText(Hallway->Figures[0].Visitor);
			TestTrue(FString::Printf(TEXT("%sThe hallway is told what the knock said (%s) and not (%s)"), *Case, *Said, *Now), Now == Said);
			TestTrue(Case + TEXT("They were already standing there, and nobody knocks again"), !Hallway->Figures[0].bWalkedIn && Hallway->KnocksHeard.IsEmpty());

			UEconomyComponent& Economy = *Hallway->Economy;
			const FEconomyView View = Economy.GetView();
			const int32 At = View.Orders.IndexOfByPredicate([&Knock](const FEconomyOrderView& Each) { return Each.OrderId == Knock.OrderId; });
			if (!TestTrue(Case + TEXT("Their order is still open"), View.Orders.IsValidIndex(At)))
			{
				return false;
			}
			const FEconomyOrderView& Order = View.Orders[At];
			TestTrue(Case + TEXT("The view says whether they have seen the door open"), Order.bDoorAnswered == (Moment != EDoorMoment::Knocking));
			Hallway->OpenDoorTo(Knock.OrderId);
			TestTrue(Case + TEXT("They say hello now, unless they had already"), Hallway->Figures[0].Hellos == (Moment == EDoorMoment::Knocking ? 1 : 0));
			Economy.AdvanceGameMinutes(1);
			TestTrue(Case + TEXT("A minute later there is still that one figure"), Hallway->Figures.Num() == 1 && Hallway->FiguresMade == 1);

			EEconomyOfferResult Result = HandOverTheBag(Economy, Tables, Order);
			if (Moment == EDoorMoment::Haggling)
			{
				// An open haggle is saved as before the offer. The same bag gets the same offer again.
				TestTrue(Case + TEXT("They haggle again over the same bag"), Result == EEconomyOfferResult::Haggling);
				const EconomySim::FOrder* Offered = EconomySim::FindOrder(Economy.GetModel(), Knock.OrderId);
				TestTrue(Case + TEXT("And offer what they did before"), Offered && FirstOffer > 0 && Offered->OfferPrice == FirstOffer);
				Result = Economy.AnswerHaggle(Knock.OrderId, false);
			}
			TestTrue(Case + TEXT("They can still be sold to"), Result == EEconomyOfferResult::Sold);
			TestTrue(Case + TEXT("And then nobody stands there"), Hallway->Figures.IsEmpty() && Hallway->FiguresMade == 1);
		}
	}
	return true;
}

namespace
{
	constexpr int32 DoorWeeksDays = 21;
	constexpr int32 DoorWeeksStepMinutes = 12; // what the build weeks' clock moves each second, on their 2-minute test day
	constexpr int64 DoorHour = 60;
	constexpr int64 DoorDay = 24 * DoorHour;

	// Some weeks at the door, through every time the game was quit.
	struct FDoorWeeks
	{
		TArray<FEconomyEvent> Knocks; // every one there was
		TArray<int32> Greeted;        // the orders of those who said hello before the game was last quit
		TArray<int32> Met;            // the orders of everybody who stood there since then
		int32 Loaded = 0;             // how often somebody was there after loading
		int32 LoadedOpened = 0;       // and had seen the door open
		int32 SleptThrough = 0;       // knocks by somebody who was gone again when the player woke up
	};

	// What is wrong with the hallway right now, or nothing. The open orders in the view say who
	// should be standing there.
	FString WhatIsWrongAtTheDoor(const UTestHallway& Hallway, FDoorWeeks& Weeks)
	{
		const FEconomyView View = Hallway.Economy->GetView();
		int32 AtTheDoor = 0;
		for (const FEconomyOrderView& Order : View.Orders)
		{
			if (!IsAtDoor(Order))
			{
				continue;
			}
			++AtTheDoor;
			Weeks.Met.AddUnique(Order.OrderId);
			const FString Who = FString::Printf(TEXT("%s, order %d, "), *Order.Customer.ToString(), Order.OrderId);
			const int32 At = Hallway.Figures.IndexOfByPredicate([&Order](const FTestFigure& Each) { return Each.Visitor.OrderId == Order.OrderId; });
			if (!Hallway.Figures.IsValidIndex(At))
			{
				return Who + TEXT("is at the door and nobody stands there");
			}
			const FTestFigure& Figure = Hallway.Figures[At];
			const int32 Knock = Weeks.Knocks.IndexOfByPredicate([&Order](const FEconomyEvent& Each) { return Each.OrderId == Order.OrderId; });
			if (!Weeks.Knocks.IsValidIndex(Knock) || DoorEventText(Figure.Visitor) != DoorEventText(Weeks.Knocks[Knock]))
			{
				return Who + TEXT("isn't who knocked: ") + DoorEventText(Figure.Visitor);
			}
			if (Figure.Knocks != (Figure.bWalkedIn ? 1 : 0))
			{
				return Who + FString::Printf(TEXT("%s, and their knock was played %d times"), Figure.bWalkedIn ? TEXT("walked in") : TEXT("was already there"), Figure.Knocks);
			}
			const int32 Hellos = Figure.Hellos + (Weeks.Greeted.Contains(Order.OrderId) ? 1 : 0);
			if (Hellos != (Order.bDoorAnswered ? 1 : 0))
			{
				return Who + FString::Printf(TEXT("said hello %d times"), Hellos);
			}
		}
		if (Hallway.bWentInCircles)
		{
			return TEXT("the hallway and the money side kept calling each other");
		}
		if (Hallway.Figures.Num() != AtTheDoor)
		{
			return FString::Printf(TEXT("%d figures stand there for %d customers at the door"), Hallway.Figures.Num(), AtTheDoor);
		}
		if (Hallway.FiguresMade != Weeks.Met.Num())
		{
			return FString::Printf(TEXT("%d figures were made for %d customers"), Hallway.FiguresMade, Weeks.Met.Num());
		}
		return FString();
	}

	// Of every six orders, two are left alone, two haggle and are kept waiting for most of an hour,
	// one is sold to and one is sent away.
	void WelcomeVisitors(UTestHallway& Hallway, const FDoorTables& Tables)
	{
		UEconomyComponent& Economy = *Hallway.Economy;
		const FEconomyView View = Economy.GetView();
		for (const FEconomyOrderView& Order : View.Orders)
		{
			const int64 Waited = View.Minute - Order.VisitMinute;
			if (!IsAtDoor(Order) || Order.OrderId % 3 == 0 || Waited < 24)
			{
				continue;
			}
			const bool bToHaggle = ShouldHaggle(Order.OrderId);
			if (!Order.bDoorAnswered)
			{
				Hallway.OpenDoorTo(Order.OrderId);
			}
			else if (Order.Status == EEconomyOrderStatus::Haggling)
			{
				if (Waited >= 80)
				{
					Economy.AnswerHaggle(Order.OrderId, true);
				}
			}
			else if (!bToHaggle && Order.OrderId % 2 == 0)
			{
				Economy.SendAway(Order.OrderId);
			}
			else
			{
				HandOverTheBag(Economy, Tables, Order);
			}
		}
	}

	// Whether to quit now: always with somebody at the door, and in turn while they knock, with
	// the door open and in the middle of a haggle. After three days any of them will do.
	bool IsMomentToQuit(const UTestHallway& Hallway, EDoorMoment Moment, int64 MinutesPlayed)
	{
		const FEconomyView View = Hallway.Economy->GetView();
		for (const FEconomyOrderView& Order : View.Orders)
		{
			const EDoorMoment Now = Order.Status == EEconomyOrderStatus::Haggling ? EDoorMoment::Haggling : Order.bDoorAnswered ? EDoorMoment::Opened : EDoorMoment::Knocking;
			if (IsAtDoor(Order) && ((Now == Moment && MinutesPlayed >= DoorDay) || MinutesPlayed >= 3 * DoorDay))
			{
				return true;
			}
		}
		return false;
	}

	// Plays the weeks: steps of a few minutes by day, one long one for each night, and every day or
	// two a quit with somebody at the door. The hallway is checked after everything that happens.
	bool PlayWeeksAtTheDoor(FAutomationTestBase& Test, const FDoorTables& Tables, const FString& Case, bool bHallwayFirst, int32 AsVersion, FDoorWeeks& Weeks)
	{
		int64 Minute = 0;
		for (int32 Quits = 0; Minute < DoorWeeksDays * DoorDay; ++Quits)
		{
			SimTests::FRoom Room;
			UTestHallway* Hallway = PlayWithHallway(Test, Room, Tables, bHallwayFirst, AsVersion);
			if (Hallway == nullptr)
			{
				return false;
			}
			UEconomyComponent& Economy = *Hallway->Economy;
			Minute = Economy.GetView().Minute;
			const int64 Started = Minute;
			if (Quits == 0)
			{
				Economy.DebugSetCash(100000.f); // so the rent never ends the run
			}
			Hallway->bDoorIsOpen = Quits % 2 == 1; // left standing open every other time
			Weeks.Met.Empty();

			const auto Check = [&](const TCHAR* After) -> bool
			{
				const FString Wrong = WhatIsWrongAtTheDoor(*Hallway, Weeks);
				if (!Wrong.IsEmpty())
				{
					Test.AddError(FString::Printf(TEXT("%sDay %d at %02d:%02d, after %s: %s"), *Case, static_cast<int32>(Minute / DoorDay + 1),
						static_cast<int32>(Minute % DoorDay / DoorHour), static_cast<int32>(Minute % DoorHour), After, *Wrong));
				}
				return Wrong.IsEmpty();
			};

			if (!Check(TEXT("loading")))
			{
				return false;
			}
			const FEconomyView Loaded = Economy.GetView();
			for (const FEconomyOrderView& Order : Loaded.Orders)
			{
				if (IsAtDoor(Order))
				{
					++Weeks.Loaded;
					Weeks.LoadedOpened += Order.bDoorAnswered ? 1 : 0;
				}
			}
			if (Hallway->Figures.ContainsByPredicate([](const FTestFigure& Each) { return Each.bWalkedIn; }))
			{
				Test.AddError(Case + TEXT("Somebody who was already at the door walked in after loading"));
				return false;
			}

			while (Minute < DoorWeeksDays * DoorDay && !IsMomentToQuit(*Hallway, static_cast<EDoorMoment>(Quits % 3), Minute - Started))
			{
				AcceptEveryOrderAtItsPrice(Economy, Tables, ShouldHaggle);
				WelcomeVisitors(*Hallway, Tables);
				if (!Check(TEXT("a welcome")))
				{
					return false;
				}

				// To bed at 10 p.m., or at 6:30 on every third day, when most knocks are still to come.
				const bool bToBed = Minute % DoorDay >= ((Minute / DoorDay) % 3 == 2 ? 18 * DoorHour + 30 : 22 * DoorHour);
				const int32 HeardBefore = Hallway->KnocksHeard.Num();
				Economy.AdvanceToMinute(bToBed ? (Minute / DoorDay + 1) * DoorDay + 7 * DoorHour : Minute + DoorWeeksStepMinutes);
				Minute = Economy.GetView().Minute;
				for (int32 At = HeardBefore; At < Hallway->KnocksHeard.Num(); ++At)
				{
					const FEconomyEvent& Knock = Hallway->KnocksHeard[At];
					Weeks.Knocks.Add(Knock);
					Weeks.SleptThrough += Hallway->FindFigure(Knock.OrderId) == nullptr ? 1 : 0;
				}
				if (!Check(bToBed ? TEXT("a night's sleep") : TEXT("a few minutes")))
				{
					return false;
				}
			}
			for (const FTestFigure& Figure : Hallway->Figures)
			{
				if (Figure.Hellos > 0)
				{
					Weeks.Greeted.Add(Figure.Visitor.OrderId);
				}
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDoorWeeksTest, "FeloniousActivity.Door.In weeks of quitting and playing again nobody at the door is missed or there twice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDoorWeeksTest::RunTest(const FString& Parameters)
{
	FDoorTables Tables;
	if (!Tables.Read(*this))
	{
		return false;
	}
	for (const int32 AsVersion : { 1, 3 }) // before and after regulars remember
	{
		for (const bool bHallwayFirst : { false, true })
		{
			const FString Case = FString::Printf(TEXT("(version %d, %s starts first) "), AsVersion, bHallwayFirst ? TEXT("the hallway") : TEXT("the money side"));
			FDoorWeeks Weeks;
			if (!ClearDoorTestSave(*this, Tables) || !PlayWeeksAtTheDoor(*this, Tables, Case, bHallwayFirst, AsVersion, Weeks))
			{
				return false;
			}
			TestTrue(FString::Printf(TEXT("%sThe weeks had every kind of visit in them (%d knocks, %d slept through; after loading somebody was there %d times, and had seen the door open %d times)"),
				*Case, Weeks.Knocks.Num(), Weeks.SleptThrough, Weeks.Loaded, Weeks.LoadedOpened), Weeks.SleptThrough > 0 && Weeks.LoadedOpened > 0 && Weeks.Loaded > Weeks.LoadedOpened);
		}
	}
	return true;
}
