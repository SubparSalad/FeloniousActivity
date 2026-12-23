// Automated tests for places around town: renting, buying, mortgages, bills, and how a place
// is lost. They read the real data tables, so they also check that the tuned numbers play the
// way "Places you can hold" in docs/world/README.md wants: any money rents, clean money buys,
// only proven pay gets a mortgage, nobody loses a place without a warning, and houses never
// wash money.
// Run them with: bash Tools/test-sim.sh

#include "LaunderingData.h"
#include "PropertyData.h"
#include "TestFramework.h"

#include "Property/PropertyModel.h"
#include "Property/PropertyMoney.h"
#include "Saving/PropertySaveSections.h"

#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace PropertySim;

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPropertyDataLoad& Load(const std::string& Row = "Update2")
	{
		static const SimTest::FPropertyDataLoad Third = SimTest::LoadPropertyData(Root() + "/Data", "Stage3");
		static const SimTest::FPropertyDataLoad First = SimTest::LoadPropertyData(Root() + "/Data", "Update1");
		static const SimTest::FPropertyDataLoad Second = SimTest::LoadPropertyData(Root() + "/Data", "Update2");
		return Row == "Stage3" ? Third : (Row == "Update1" ? First : Second);
	}

	constexpr FCents Usd(std::int64_t Dollars) { return Dollars * 100; }
	constexpr FMinute Morning(int Day) { return static_cast<FMinute>(Day - 1) * MinutesPerDay + 7 * MinutesPerHour; }

	int Row(const char* Name) { return Load().Row(Name); }

	// Somebody everyone in town deals with.
	FStanding Known()
	{
		FStanding Standing;
		Standing.Customers = 1000;
		Standing.Contacts = 0xff;
		Standing.Engineering = 10;
		return Standing;
	}

	FProperty Start(const FData& Data = Load().Data, int Day = 1) { return NewProperty(Data, Morning(Day)); }

	void Go(FProperty& Property, int Day, FEvents& Events, const FData& Data = Load().Data) { AdvanceTo(Property, Data, Morning(Day + 1), Events); }

	int Count(const FEvents& Events, EEvent Type)
	{
		int Number = 0;
		for (const FEvent& Event : Events)
		{
			Number += Event.Type == Type ? 1 : 0;
		}
		return Number;
	}

	const FEvent* First(const FEvents& Events, EEvent Type)
	{
		for (const FEvent& Event : Events)
		{
			if (Event.Type == Type)
			{
				return &Event;
			}
		}
		return nullptr;
	}

	FCents Owed(const FProperty& Property, int Which)
	{
		const FPlace* const Place = Find(Property, Which);
		return Place != nullptr ? Place->Owed : -1;
	}

	FCents PayAll(FProperty& Property, int Which)
	{
		FCents Taken = 0;
		Pay(Property, Load().Data, Which, Usd(1'000'000), Taken);
		return Taken;
	}

	EResult Try(FProperty& Property, const char* Name, EDeal Deal, const FStanding& Standing = Known())
	{
		FQuote Bill;
		return Take(Property, Load().Data, Standing, Row(Name), Deal, Bill);
	}

	// Weeks of the same clean pay, with every bill paid as it comes.
	void Earn(FProperty& Property, FCents PerWeek, int Weeks)
	{
		FEvents Events;
		for (int Week = 0; Week < Weeks; ++Week)
		{
			RecordPay(Property, Load().Data, PerWeek);
			Go(Property, DayOf(Property.Minute) + 6, Events);
			for (const FPlace& Place : std::vector<FPlace>(Property.Places))
			{
				PayAll(Property, Place.Row);
			}
		}
	}

	// Never pays again, and is booked every so many days (0: never) for so many nights. The day the place goes, or 0.
	int LostOn(FProperty Property, int Which, int Every, int Nights)
	{
		FEvents Events;
		for (int Day = DayOf(Property.Minute); Day < 2 * 365; ++Day)
		{
			Go(Property, Day, Events);
			if (!Has(Property, Which))
			{
				return Day;
			}
			if (Every > 0 && (Day + 1) % Every == 0)
			{
				LockedUp(Property, Load().Data, Day + 1 + Nights, false, Events);
			}
		}
		return 0;
	}

	// Everything the model remembers, to compare two of them.
	std::string Told(const FProperty& Property)
	{
		std::string Text = std::to_string(Property.Minute) + "/" + std::to_string(Property.Home) + "/" + std::to_string(Property.InsideUntilDay) + "/" + std::to_string(Property.PayThisWeek);
		for (const FCents Week : Property.ProvenPay)
		{
			Text += "," + std::to_string(Week);
		}
		for (const FPlace& Place : Property.Places)
		{
			for (const std::int64_t Value : { std::int64_t(Place.Row), std::int64_t(Place.Hold), std::int64_t(Place.SinceDay), Place.Deposit, std::int64_t(Place.bHoles),
				std::int64_t(Place.Rooms), std::int64_t(Place.Searches), std::int64_t(Place.NextBillDay), Place.Owed, std::int64_t(Place.LateSinceDay),
				std::int64_t(Place.bFeeAdded), std::int64_t(Place.OutDay), Place.LoanLeft, Place.LoanPerWeek, std::int64_t(Place.bStreetMoney), std::int64_t(Place.NotBeforeDay) })
			{
				Text += " " + std::to_string(Value);
			}
			Text += ";";
		}
		return Text;
	}
}

// ----- the tables -----

SIM_TEST("property: the tables load for every release, and each one opens the places the town guide promises")
{
	for (const char* Release : { "Stage3", "Update1", "Update2" })
	{
		for (const std::string& Problem : Load(Release).Problems)
		{
			EXPECT_TRUE(false, std::string(Release) + ": " + Problem);
		}
	}
	const auto Offers = [](const char* Release, const char* Name, EDeal Deal)
	{
		FQuote Bill;
		const FData& Data = Load(Release).Data;
		const EResult Result = Quote(Start(Data), Data, Known(), Row(Name), Deal, Bill);
		return Result != EResult::NotOffered && Result != EResult::NoSuchPlace;
	};
	EXPECT_TRUE(Offers("Stage3", "Calder_House", EDeal::Rent) && !Offers("Stage3", "Calder_House", EDeal::Buy), "stage 3 rents the house and sells nothing");
	EXPECT_TRUE(!Offers("Stage3", "Ropewalk_LockUp", EDeal::Rent) && Offers("Update1", "Ropewalk_LockUp", EDeal::Rent), "the lock-up comes in Update 1");
	EXPECT_TRUE(!Offers("Stage3", "Ropewalk_GrowHouse", EDeal::Rent) && Offers("Update1", "Ropewalk_GrowHouse", EDeal::Rent), "so does the grow house");
	EXPECT_TRUE(!Offers("Update1", "Ropewalk_Warehouse", EDeal::Rent) && Offers("Update2", "Ropewalk_Warehouse", EDeal::Rent), "the warehouse comes in Update 2");
	EXPECT_TRUE(!Offers("Update1", "Calder_House", EDeal::Mortgage) && Offers("Update2", "Calder_House", EDeal::Mortgage), "so do mortgages");
	EXPECT_TRUE(Offers("Update2", "Kilnside_StashHouse", EDeal::Buy) && Offers("Update2", "Kilnside_StashHouse", EDeal::BuyCash), "and the stash house, two ways");
	EXPECT_TRUE(!Offers("Update2", "Calder_Laundromat", EDeal::Buy), "a front is bought in the money-washing code, never here");
	EXPECT_TRUE(!Offers("Update2", "Exchange_HalfwayRoom", EDeal::Rent), "nobody can ask for a place they're sent to");
}

SIM_TEST("property: it is off in both one-room demo presets, and switched off every call says so and changes nothing")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FPropertyDataLoad Demo = SimTest::LoadPropertyDataForPreset(Root() + "/Data", Preset);
		EXPECT_TRUE(Demo.Problems.empty() && Demo.RulesRow == "None" && !Demo.Data.Rules.bEnabled, std::string(Preset) + " has nothing to rent or buy");
	}
	EXPECT_TRUE(SimTest::LoadPropertyDataForPreset(Root() + "/Data", "FullGame").Data.Rules.bEnabled, "the full game has it on");

	FData Off = Load().Data;
	Off.Rules.bEnabled = false;
	FProperty Property = NewProperty(Off, 0);
	FProperty Before = Property;
	FQuote Bill;
	FEvents Events;
	FCents Cents = 0;
	EMoney Money = EMoney::Either;
	const int House = Row("Calder_House");
	EXPECT_TRUE(Take(Property, Off, Known(), House, EDeal::Rent, Bill) == EResult::Off, "take");
	EXPECT_TRUE(MoveOut(Property, Off, House, Cents, Events) == EResult::Off, "move out");
	EXPECT_TRUE(Sell(Property, Off, House, Cents, Money, Events) == EResult::Off, "sell");
	EXPECT_TRUE(Fit(Property, Off, Known(), House, ERoom::GrowRoom, false, Bill) == EResult::Off, "fit");
	EXPECT_TRUE(MoveHome(Property, Off, House) == EResult::Off, "move home");
	EXPECT_TRUE(Pay(Property, Off, House, 100, Cents) == EResult::Off, "pay");
	EXPECT_TRUE(Searched(Property, Off, House, true, Events) == EResult::Off, "searched");
	RecordPay(Property, Off, 100);
	LockedUp(Property, Off, 50, true, Events);
	EXPECT_TRUE(Told(Property) == Told(Before) && Events.empty(), "nothing changed");
	AdvanceTo(Property, Off, Morning(400), Events);
	EXPECT_TRUE(Property.Places.empty() && Events.empty() && BillsPerWeek(Property, Off) == 0, "a year later there is still nothing");
}

// ----- renting -----

SIM_TEST("property: a new game has the studio, which costs nothing here and can't be left or lost")
{
	const FData& Data = Load().Data;
	const int Studio = Row("Halcyon_4B");
	FProperty Property = Start();
	EXPECT_TRUE(Has(Property, Studio) && HomeRow(Property, Data) == Studio, "you live in the studio");
	EXPECT_TRUE(Gives(Property, Data, Studio).PlantSpots == 3 && Gives(Property, Data, Studio).CrewSlots == 0, "three plants and nobody to help");
	EXPECT_TRUE(PlacesHeld(Property, Data) == 0, "it doesn't count as a place you took on");
	FEvents Events;
	FCents Back = 0;
	EXPECT_TRUE(MoveOut(Property, Data, Studio, Back, Events) == EResult::NotOffered, "it can't be handed back");
	Searched(Property, Data, Studio, true, Events);
	Searched(Property, Data, Studio, true, Events);
	LockedUp(Property, Data, 60, true, Events);
	Go(Property, 365, Events);
	EXPECT_TRUE(Events.empty() && Has(Property, Studio), "after two searches, a sentence and a year, it's still there");
}

SIM_TEST("property: the house on Calder takes ten customers and $2,000, half of it a deposit, and the first bill comes four weeks later")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FStanding Nobody;
	Nobody.Customers = 9;
	FQuote Bill;
	EXPECT_TRUE(Take(Property, Data, Nobody, House, EDeal::Rent, Bill) == EResult::MoreCustomers, "nine customers aren't enough");
	EXPECT_TRUE(Bill.Now == Usd(2000) && Bill.PerWeek == Usd(230), "the price shows anyway");
	Nobody.Customers = 10;
	EXPECT_TRUE(Take(Property, Data, Nobody, House, EDeal::Rent, Bill) == EResult::Done, "ten are");
	EXPECT_TRUE(Bill.Deposit == Usd(1000) && Bill.PaidAheadWeeks == 4 && Bill.Money == EMoney::Either, "a deposit and a month, in any money");
	EXPECT_TRUE(Take(Property, Data, Nobody, House, EDeal::Rent, Bill) == EResult::HaveIt, "once");

	const FGives Gets = Gives(Property, Data, House);
	EXPECT_TRUE(Gets.PlantSpots == 6 && Gets.CrewSlots == 2 && Gets.StashLevel == 2 && Gets.ParkingSpaces == 1, "six plants, two people, a better stash and a parking space");
	EXPECT_TRUE(Gets.Rooms == 0 && Gets.RoomsToFit == (Bit(ERoom::GrowRoom) | Bit(ERoom::Lab)), "room for a grow room and a lab");

	FEvents Events;
	Go(Property, 28, Events);
	EXPECT_TRUE(Events.empty(), "no bill in the first four weeks");
	Go(Property, 29, Events);
	EXPECT_TRUE(Count(Events, EEvent::BillDue) == 1 && Owed(Property, House) == Usd(230), "then one a week");
	EXPECT_TRUE(PayAll(Property, House) == Usd(230) && Owed(Property, House) == 0, "paid");
	Go(Property, 36, Events);
	EXPECT_TRUE(Count(Events, EEvent::BillDue) == 2, "and the next one a week later");
}

SIM_TEST("property: a run saved before places had rules gets its studio, once")
{
	const FData& Data = Load().Data;
	FProperty Old; // what an empty save section reads as
	FEvents Events;
	Go(Old, 3, Events);
	Go(Old, 9, Events);
	EXPECT_TRUE(Old.Places.size() == 1 && HomeRow(Old, Data) == Row("Halcyon_4B"), "one studio, and it's home");
	Try(Old, "Calder_House", EDeal::Rent);
	EXPECT_TRUE(MoveHome(Old, Data, Row("Calder_House")) == EResult::Done && MoveHome(Old, Data, Row("Halcyon_4B")) == EResult::Done, "there and back again");
}

SIM_TEST("property: falling behind gives a fee, then a letter with a date, and only then the street, three weeks after the first missed rent")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	Try(Property, "Calder_House", EDeal::Rent);
	MoveHome(Property, Data, House);
	FEvents Events;
	Go(Property, 34, Events);
	EXPECT_TRUE(Count(Events, EEvent::FeeAdded) == 0 && DaysLate(Property, Data, House) >= 5, "five days late costs nothing yet");
	Go(Property, 35, Events);
	EXPECT_TRUE(Count(Events, EEvent::FeeAdded) == 1 && Owed(Property, House) == Usd(255), "the sixth day adds $25");
	Go(Property, 36, Events);
	const FEvent* const Letter = First(Events, EEvent::NoticeServed);
	EXPECT_TRUE(Letter != nullptr && Letter->Day == 50, "a week late, the letter: two weeks to pay");
	FProperty Payer = Property;
	Go(Property, 49, Events);
	EXPECT_TRUE(Has(Property, House) && Count(Events, EEvent::FeeAdded) == 1, "still there the day before, and the fee came once");
	Go(Property, 50, Events);
	const FEvent* const Gone = First(Events, EEvent::PlaceLost);
	EXPECT_TRUE(!Has(Property, House) && Gone != nullptr && Gone->Why == ELost::Debt && Gone->Cents == 0, "then it's gone, and the deposit with it");
	EXPECT_TRUE(Count(Events, EEvent::HomeMoved) == 1 && HomeRow(Property, Data) == Row("Halcyon_4B"), "and you're back in the studio");
	EXPECT_TRUE(Gives(Property, Data, House).PlantSpots == 0, "it gives you nothing any more");
	EXPECT_TRUE(Try(Property, "Calder_House", EDeal::Rent) == EResult::Refused, "the landlord remembers");
	Go(Property, 50 + 8 * 7, Events);
	EXPECT_TRUE(Try(Property, "Calder_House", EDeal::Rent) == EResult::Done, "for eight weeks");

	// Paying everything ends it. Paying a part doesn't.
	FCents Taken = 0;
	Pay(Payer, Data, House, Usd(100), Taken);
	EXPECT_TRUE(Taken == Usd(100) && Find(Payer, House)->OutDay == 50, "part of it leaves the date standing");
	EXPECT_TRUE(PayAll(Payer, House) > 0 && Find(Payer, House)->OutDay == 0 && DaysLate(Payer, Data, House) == 0, "all of it takes the letter back");
}

SIM_TEST("property: moving out gives the deposit back, unless you owe more than it or knocked holes in the walls")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FEvents Events;
	FCents Back = 0;
	FProperty Tidy = Start();
	Try(Tidy, "Calder_House", EDeal::Rent);
	MoveHome(Tidy, Data, House);
	Go(Tidy, 29, Events);
	EXPECT_TRUE(MoveOut(Tidy, Data, House, Back, Events) == EResult::Done && Back == Usd(1000 - 230), "the deposit, less the week you owe");
	EXPECT_TRUE(!Has(Tidy, House) && HomeRow(Tidy, Data) == Row("Halcyon_4B"), "you live in the studio again");
	EXPECT_TRUE(Try(Tidy, "Calder_House", EDeal::Rent) == EResult::Done, "and leaving in order, you can come back");

	FProperty Wired = Start();
	FQuote Bill;
	Try(Wired, "Calder_House", EDeal::Rent);
	Fit(Wired, Data, Known(), House, ERoom::GrowRoom, false, Bill);
	EXPECT_TRUE(MoveOut(Wired, Data, House, Back, Events) == EResult::Done && Back == 0, "somebody wired the bedroom: no deposit");

	FProperty Behind = Start();
	Try(Behind, "Calder_House", EDeal::Rent);
	Fit(Behind, Data, Known(), House, ERoom::GrowRoom, false, Bill);
	Go(Behind, 29, Events);
	EXPECT_TRUE(MoveOut(Behind, Data, House, Back, Events) == EResult::PayFirst && Has(Behind, House), "and what you owe comes first");
}

SIM_TEST("property: a grow room costs $2,500 from the electrician or $600 yourself, once, and only where one fits")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FQuote Bill;
	EXPECT_TRUE(Fit(Property, Data, Known(), House, ERoom::GrowRoom, false, Bill) == EResult::DontHaveIt, "not in a house you don't have");
	Try(Property, "Calder_House", EDeal::Rent);
	FStanding Alone;
	Alone.Customers = 20;
	Alone.Engineering = 5;
	EXPECT_TRUE(Fit(Property, Data, Alone, House, ERoom::GrowRoom, false, Bill) == EResult::NeedsContact && Bill.Now == Usd(2500), "you need to know the electrician");
	EXPECT_TRUE(Fit(Property, Data, Alone, House, ERoom::GrowRoom, true, Bill) == EResult::NeedsSkill && Bill.Now == Usd(600), "or level 6 in Engineering");
	Alone.Engineering = 6;
	EXPECT_TRUE(Fit(Property, Data, Alone, House, ERoom::GrowRoom, true, Bill) == EResult::Done, "which will do");
	EXPECT_TRUE(Gives(Property, Data, House).PlantSpots == 12 && HasRoom(Property, House, ERoom::GrowRoom), "twice the plants");
	EXPECT_TRUE(Fit(Property, Data, Known(), House, ERoom::GrowRoom, false, Bill) == EResult::HaveIt, "once");
	EXPECT_TRUE(Fit(Property, Data, Known(), House, ERoom::Lab, true, Bill) == EResult::NotOffered, "nobody teaches themselves the lab");
	EXPECT_TRUE(Fit(Property, Data, Known(), House, ERoom::Lab, false, Bill) == EResult::Done && Bill.Now == Usd(5000), "the old cook sets it up");
	EXPECT_TRUE(Gives(Property, Data, House).RoomsToFit == 0, "and the house is full");

	Try(Property, "Ropewalk_LockUp", EDeal::Rent);
	Try(Property, "Ropewalk_GrowHouse", EDeal::Rent);
	EXPECT_TRUE(Fit(Property, Data, Known(), Row("Ropewalk_LockUp"), ERoom::GrowRoom, false, Bill) == EResult::NotOffered, "a lock-up can't take one");
	EXPECT_TRUE(Fit(Property, Data, Known(), Row("Ropewalk_GrowHouse"), ERoom::GrowRoom, false, Bill) == EResult::HaveIt, "the grow house comes wired, so nobody pays for nothing");
	EXPECT_TRUE(Gives(Property, Data, Row("Ropewalk_GrowHouse")).PlantSpots == 36, "for 36 plants");
}

// ----- buying -----

SIM_TEST("property: a mortgage wants the realtor, eight weeks of clean pay, and pay three times what the house costs a week")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FQuote Bill;
	FProperty Property = Start();
	FStanding Standing = Known();
	Standing.Contacts = 0;
	EXPECT_TRUE(Take(Property, Data, Standing, House, EDeal::Mortgage, Bill) == EResult::NeedsContact, "somebody has to take you to the bank");
	EXPECT_TRUE(Take(Property, Data, Known(), House, EDeal::Mortgage, Bill) == EResult::NeedsHistory, "with nothing to show, no");
	EXPECT_TRUE(Bill.Now == Usd(28000) && Bill.Loan == Usd(112000) && Bill.Money == EMoney::Clean, "a fifth down, in clean money");
	EXPECT_NEAR(Bill.PerWeek, Usd(217), 100.0, "about $217 a week with taxes, a little under the rent");
	EXPECT_NEAR(Bill.PayNeeded, Usd(657), 300.0, "so about $657 a week of proven pay");

	Earn(Property, Bill.PayNeeded - 100, 8);
	EXPECT_TRUE(Take(Property, Data, Known(), House, EDeal::Mortgage, Bill) == EResult::NeedsMorePay, "a dollar short is short");
	Earn(Property, Bill.PayNeeded, 7);
	EXPECT_TRUE(Take(Property, Data, Known(), House, EDeal::Mortgage, Bill) == EResult::NeedsMorePay, "and one old week still counts");
	Earn(Property, Bill.PayNeeded, 1);
	EXPECT_TRUE(Take(Property, Data, Known(), House, EDeal::Mortgage, Bill) == EResult::Done, "eight good weeks do it");
	EXPECT_TRUE(Find(Property, House)->Hold == EHold::Owned && BillMoney(Property, House) == EMoney::Clean, "yours, and the bank is paid from a bank account");
	const FCents WithHouse = Bill.PayNeeded;
	Quote(Property, Data, Known(), Row("Pellmoor_Bungalow"), EDeal::Mortgage, Bill);
	EXPECT_GT(Bill.PayNeeded, 2 * WithHouse, "a second one counts the first");
}

SIM_TEST("property: a loan is paid off after thirty years of weekly payments, to the cent, and then only the taxes are left")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	Earn(Property, Usd(5000), 8);
	EXPECT_TRUE(Try(Property, "Calder_House", EDeal::Mortgage) == EResult::Done, "bought");
	FEvents Events;
	FCents Paid = 0;
	int Bills = 0;
	while (Find(Property, House)->LoanPerWeek > 0 && Bills < 2000)
	{
		Go(Property, DayOf(Property.Minute), Events);
		const FCents Bill = PayAll(Property, House);
		Paid += Bill > 0 ? Bill - Usd(45) : 0;
		Bills += Bill > 0 ? 1 : 0;
	}
	EXPECT_TRUE(Bills >= 30 * 52 - 2 && Bills <= 30 * 52 + 1, "thirty years: " + std::to_string(Bills) + " bills");
	EXPECT_TRUE(Count(Events, EEvent::LoanPaidOff) == 1 && Find(Property, House)->LoanLeft == 0, "paid off once");
	EXPECT_TRUE(Paid > Usd(260000) && Paid < Usd(276000), "for well over twice what was borrowed: $" + std::to_string(Paid / 100));
	EXPECT_TRUE(BillPerWeek(Property, Data, House) == Usd(45) && BillMoney(Property, House) == EMoney::Either, "after that, taxes and repairs");
}

SIM_TEST("property: buying the house you rent gives the deposit back in cash, and keeps what you built in it")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FQuote Bill;
	Try(Property, "Calder_House", EDeal::Rent);
	MoveHome(Property, Data, House);
	Earn(Property, Usd(2000), 8);
	Quote(Property, Data, Known(), House, EDeal::Mortgage, Bill);
	EXPECT_TRUE(Bill.Now == Usd(28000) && Bill.Back == Usd(1000), "the price is the price, and the deposit comes back");
	Fit(Property, Data, Known(), House, ERoom::GrowRoom, false, Bill);
	EXPECT_TRUE(Take(Property, Data, Known(), House, EDeal::Mortgage, Bill) == EResult::Done && Bill.Now == Usd(28000) && Bill.Back == 0, "but not with holes in the wall");
	EXPECT_TRUE(HasRoom(Property, House, ERoom::GrowRoom) && Property.Home == House, "the room and your bed stay");
	EXPECT_TRUE(Find(Property, House)->Deposit == 0, "there is no landlord any more");
}

SIM_TEST("property: a bank warns after four weeks and takes the house eight weeks later, and what the debts leave is yours")
{
	const int House = Row("Calder_House");
	FProperty Property = Start();
	Earn(Property, Usd(2000), 8);
	Try(Property, "Calder_House", EDeal::Mortgage);
	const int FirstBill = Find(Property, House)->NextBillDay;
	FEvents Events;
	Go(Property, FirstBill + 27, Events);
	EXPECT_TRUE(Count(Events, EEvent::NoticeServed) == 0, "nothing in the first four weeks");
	Go(Property, FirstBill + 28 + 55, Events);
	EXPECT_TRUE(Count(Events, EEvent::NoticeServed) == 1 && Has(Property, House), "a date, and the house stands until it");
	Go(Property, FirstBill + 28 + 56, Events);
	EXPECT_TRUE(!Has(Property, House), "twelve weeks after the first missed payment it's gone");
	const FEvent* const Gone = First(Events, EEvent::PlaceLost);
	EXPECT_TRUE(Gone != nullptr && Gone->Cents == 0, "with a new loan on it there is nothing left over");

	FProperty Owner = Start();
	FEvents Sold;
	Try(Owner, "Calder_House", EDeal::Buy);
	Go(Owner, 200, Sold);
	const FEvent* const Taxes = First(Sold, EEvent::PlaceLost);
	EXPECT_TRUE(Taxes != nullptr && Taxes->Cents > Usd(96000) && Taxes->Cents < Usd(98000) && Taxes->Money == EMoney::Clean,
		"owned outright, it goes for unpaid taxes, sells for 70% and the rest is yours");
}

SIM_TEST("property: houses never make money and never wash it")
{
	const FData& Data = Load().Data;
	const int Stash = Row("Kilnside_StashHouse");
	FEvents Events;
	FCents Back = 0;
	EMoney Money = EMoney::Either;
	FQuote Bill;

	FProperty Street = Start();
	EXPECT_TRUE(Take(Street, Data, FStanding{}, Stash, EDeal::BuyCash, Bill) == EResult::Done && Bill.Now == Usd(26000) && Bill.Money == EMoney::Dirty, "a stranger can buy it for cash");
	EXPECT_TRUE(Sell(Street, Data, Stash, Back, Money, Events) == EResult::TooSoon, "but not turn it around the same day");
	Go(Street, 7 * 7, Events);
	EXPECT_TRUE(Sell(Street, Data, Stash, Back, Money, Events) == EResult::TooSoon, "or the same month");
	Go(Street, 8 * 7 + 1, Events);
	EXPECT_TRUE(Sell(Street, Data, Stash, Back, Money, Events) == EResult::Done, "after eight weeks");
	EXPECT_TRUE(Money == EMoney::Dirty && Back > Usd(17000) && Back < Usd(18400), "bought with street money, it sells for street money, and less of it");

	for (std::size_t Which = 0; Which < Data.Places.size(); ++Which)
	{
		for (const EDeal Deal : { EDeal::Buy, EDeal::BuyCash, EDeal::Mortgage })
		{
			FProperty Property = Start();
			Earn(Property, Usd(100000), 8);
			if (Take(Property, Data, Known(), static_cast<int>(Which), Deal, Bill) != EResult::Done)
			{
				continue;
			}
			FCents Spent = Bill.Now;
			for (int Week = 0; Week < 30; ++Week)
			{
				Go(Property, DayOf(Property.Minute) + 6, Events);
				Spent += PayAll(Property, static_cast<int>(Which));
			}
			const EResult Result = Sell(Property, Data, static_cast<int>(Which), Back, Money, Events);
			const std::string Name = Load().PlaceNames[Which] + " by " + DealNames[static_cast<int>(Deal)];
			EXPECT_TRUE(Result == EResult::Done && Back < Spent, Name + " costs more than it brings back");
			EXPECT_TRUE((Money == EMoney::Dirty) == (Deal == EDeal::BuyCash), Name + " gives back the money it took");
		}
	}
}

// ----- the police -----

SIM_TEST("property: police who find a grow tear the room out, the second time the place is gone, and a clean search changes nothing")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FQuote Bill;
	FEvents Events;
	Try(Property, "Calder_House", EDeal::Rent);
	Fit(Property, Data, Known(), House, ERoom::GrowRoom, false, Bill);
	for (int Time = 0; Time < 5; ++Time)
	{
		Searched(Property, Data, House, false, Events);
	}
	EXPECT_TRUE(Events.empty() && HasRoom(Property, House, ERoom::GrowRoom), "five searches that find no plants change nothing");
	Searched(Property, Data, House, true, Events);
	EXPECT_TRUE(Has(Property, House) && !HasRoom(Property, House, ERoom::GrowRoom) && Count(Events, EEvent::RoomsTornOut) == 1, "the first find costs the room");
	EXPECT_TRUE(Gives(Property, Data, House).PlantSpots == 6, "and leaves the house");
	EXPECT_TRUE(Fit(Property, Data, Known(), House, ERoom::GrowRoom, false, Bill) == EResult::Done, "which can be wired again");

	FCents Back = 0;
	FProperty Dodger = Property;
	FEvents Ignored;
	MoveOut(Dodger, Data, House, Back, Ignored);
	Try(Dodger, "Calder_House", EDeal::Rent);
	Searched(Dodger, Data, House, true, Ignored);
	EXPECT_TRUE(!Has(Dodger, House), "moving out and back in doesn't make anybody forget");

	FProperty Sentenced = Property;
	LockedUp(Sentenced, Data, 200, true, Ignored);
	EXPECT_TRUE(Try(Sentenced, "Calder_House", EDeal::Rent) == EResult::Done, "the lease ended with a long sentence, and a new one starts");
	Searched(Sentenced, Data, House, true, Ignored);
	EXPECT_TRUE(!Has(Sentenced, House), "but police remember the first time");

	FProperty Evicted = Property;
	Go(Evicted, 60, Ignored);
	EXPECT_TRUE(!Has(Evicted, House), "nobody paid the rent");
	Go(Evicted, 120, Ignored);
	EXPECT_TRUE(Try(Evicted, "Calder_House", EDeal::Rent) == EResult::Done, "and months later it can be had again");
	Searched(Evicted, Data, House, true, Ignored);
	EXPECT_TRUE(!Has(Evicted, House), "an eviction doesn't make them forget either");

	Searched(Property, Data, House, true, Events);
	const FEvent* const Gone = First(Events, EEvent::PlaceLost);
	EXPECT_TRUE(!Has(Property, House) && Gone != nullptr && Gone->Why == ELost::Search, "the second ends the lease");
	EXPECT_TRUE(Has(Property, Row("Halcyon_4B")), "and never touches the studio");

	FProperty Owner = Start();
	FEvents Taken;
	Try(Owner, "Calder_House", EDeal::Buy);
	Searched(Owner, Data, House, true, Taken);
	Searched(Owner, Data, House, true, Taken);
	const FEvent* const Seized = First(Taken, EEvent::PlaceLost);
	EXPECT_TRUE(!Has(Owner, House) && Seized != nullptr && Seized->Cents == 0, "a house you own is seized, and nobody pays you for it");
}

SIM_TEST("property: nobody is thrown out while they're locked up, and a long sentence ends every lease but no deed")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Short = Start();
	FEvents Events;
	Try(Short, "Calder_House", EDeal::Rent);
	Go(Short, 36, Events);
	EXPECT_TRUE(Count(Events, EEvent::NoticeServed) == 1, "a letter already on the mat");
	LockedUp(Short, Data, 70, false, Events);
	Go(Short, 82, Events);
	EXPECT_TRUE(Has(Short, House) && Owed(Short, House) >= 8 * Usd(230), "the rent runs on, and the place waits");
	Go(Short, 83, Events);
	EXPECT_TRUE(!Has(Short, House), "for the thirteen days you had left when they took you");

	FProperty Later = Start();
	Try(Later, "Calder_House", EDeal::Rent);
	LockedUp(Later, Data, 70, false, Events);
	Go(Later, 83, Events);
	EXPECT_TRUE(Has(Later, House), "the same when the letter comes while you're away");

	// Arrested the day before the date on the letter, and home the same day: a booking leaves two days at least.
	FProperty Booked = Start();
	FEvents Cell;
	Try(Booked, "Calder_House", EDeal::Rent);
	Go(Booked, 36, Cell);
	EXPECT_TRUE(Find(Booked, House)->OutDay == 50, "pay by day 50");
	Go(Booked, 48, Cell);
	LockedUp(Booked, Data, 49, false, Cell);
	Go(Booked, 50, Cell);
	EXPECT_TRUE(Has(Booked, House), "the cell isn't where you lose it");
	Go(Booked, 51, Cell);
	EXPECT_TRUE(!Has(Booked, House), "once the two days a booking leaves are up, with nothing paid, you do");

	// Told day 60, out on day 31.
	FProperty Early = Start();
	Try(Early, "Calder_House", EDeal::Rent);
	Go(Early, 30, Cell);
	LockedUp(Early, Data, 60, false, Cell);
	FProperty Waiting = Early;
	Go(Early, 31, Cell);
	CameHome(Early, Data);
	Go(Early, 36, Cell);
	EXPECT_TRUE(Find(Early, House)->OutDay == 50, "home early, the letter gives the usual two weeks");
	Go(Waiting, 40, Cell);
	EXPECT_TRUE(Find(Waiting, House)->OutDay == 74, "still inside, it waits for the day you're due home");
	CameHome(Waiting, Data);
	EXPECT_TRUE(Find(Waiting, House)->OutDay == 55, "and home on the morning of day 41 takes the extra days back");

	FProperty Long = Start();
	FEvents Lost;
	Try(Long, "Calder_House", EDeal::Rent);
	Try(Long, "Kilnside_StashHouse", EDeal::Buy);
	LockedUp(Long, Data, 200, true, Lost);
	EXPECT_TRUE(!Has(Long, House) && Has(Long, Row("Kilnside_StashHouse")), "the lease is gone and the deed is not");
	EXPECT_TRUE(First(Lost, EEvent::PlaceLost)->Why == ELost::Sentence, "because of the sentence");
	EXPECT_TRUE(Try(Long, "Calder_House", EDeal::Rent) == EResult::Done, "and nobody holds that against you");
}

// ----- the money -----

SIM_TEST("property: dirty cash rents and never buys a place with papers, and nothing is taken unless the deal goes through")
{
	const SimTest::FLaunderingData Washing = SimTest::LoadLaunderingData(Root() + "/Data", "FullGame");
	EXPECT_TRUE(Washing.Problems.empty() && Washing.Setup.bEnabled, "the money tables load");
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	const int Stash = Row("Kilnside_StashHouse");
	const int Shed = Row("Ropewalk_Warehouse");
	FProperty Property = Start();
	LaunderingSim::FMoney Money = LaunderingSim::NewMoney(Washing.Setup, Property.Minute);
	Money.Bank = Usd(1000);
	FCents Cash = Usd(1999);
	LaunderingSim::FSignals Signals;
	const FPurse Purse{ Cash, Money, Washing.Setup, Signals };
	FQuote Bill;
	EXPECT_TRUE(TakeAndPay(Property, Data, Known(), House, EDeal::Rent, EFrom::Jar, Purse, Bill) == EResult::NotEnoughMoney, "a dollar short");
	EXPECT_TRUE(Cash == Usd(1999) && !Has(Property, House), "nothing was taken");
	Cash = Usd(200000);
	EXPECT_TRUE(TakeAndPay(Property, Data, Known(), House, EDeal::Rent, EFrom::Jar, Purse, Bill) == EResult::Done && Cash == Usd(198000), "paid from the jar");
	EXPECT_TRUE(Signals.empty(), "a normal rent interests nobody");
	EXPECT_TRUE(TakeAndPay(Property, Data, Known(), House, EDeal::Buy, EFrom::Jar, Purse, Bill) == EResult::WrongMoney, "$140,000 from a jar doesn't buy a house");
	EXPECT_TRUE(TakeAndPay(Property, Data, Known(), House, EDeal::Buy, EFrom::Bank, Purse, Bill) == EResult::NotEnoughMoney, "and $1,000 in the bank doesn't either");
	EXPECT_TRUE(TakeAndPay(Property, Data, Known(), Stash, EDeal::BuyCash, EFrom::Bank, Purse, Bill) == EResult::WrongMoney, "the quiet seller won't take a transfer");

	// The deposit was street money, so it comes back as street money and not off the clean price.
	FProperty Buyer = Property;
	LaunderingSim::FMoney Clean = LaunderingSim::NewMoney(Washing.Setup, Property.Minute);
	Clean.Bank = Usd(140000);
	FCents Pocket = 0;
	const FPurse Other{ Pocket, Clean, Washing.Setup, Signals };
	EXPECT_TRUE(TakeAndPay(Buyer, Data, Known(), House, EDeal::Buy, EFrom::Bank, Other, Bill) == EResult::Done, "the whole price from the bank");
	EXPECT_TRUE(Clean.Bank == 0 && Pocket == Usd(1000), "and the deposit back in cash");

	const LaunderingSim::FCoverMeter Before = LaunderingSim::CoverMeter(Money, Washing.Setup);
	EXPECT_TRUE(TakeAndPay(Property, Data, Known(), Stash, EDeal::BuyCash, EFrom::Jar, Purse, Bill) == EResult::Done, "only cash");
	EXPECT_TRUE(LaunderingSim::CoverMeter(Money, Washing.Setup).Visible == Before.Visible + Usd(26000), "and people saw you spend it");
	EXPECT_TRUE(Signals.empty(), "though he reports nothing");

	EXPECT_TRUE(TakeAndPay(Property, Data, Known(), Shed, EDeal::Rent, EFrom::Jar, Purse, Bill) == EResult::Done, "a warehouse for $12,000 in cash");
	EXPECT_TRUE(Signals.size() == 1, "and that landlord has to report it");

	const FCents Jar = Cash;
	EXPECT_TRUE(FitAndPay(Property, Data, Known(), House, ERoom::GrowRoom, false, EFrom::Jar, Purse, Bill) == EResult::Done && Cash == Jar - Usd(2500), "the electrician takes cash");
	EXPECT_TRUE(FitAndPay(Property, Data, Known(), House, ERoom::GrowRoom, false, EFrom::Jar, Purse, Bill) == EResult::HaveIt && Cash == Jar - Usd(2500), "once");
}

SIM_TEST("property: a bill takes what there is, and a bank only takes money from a bank")
{
	const SimTest::FLaunderingData Washing = SimTest::LoadLaunderingData(Root() + "/Data", "FullGame");
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	LaunderingSim::FMoney Money = LaunderingSim::NewMoney(Washing.Setup, Property.Minute);
	LaunderingSim::FSignals Signals;
	FCents Cash = Usd(100);
	const FPurse Purse{ Cash, Money, Washing.Setup, Signals };
	FEvents Events;
	FCents Taken = 0;
	Try(Property, "Calder_House", EDeal::Rent);
	Go(Property, 29, Events);
	EXPECT_TRUE(PayBill(Property, Data, House, EFrom::Jar, Purse, Taken) == EResult::Done && Taken == Usd(100) && Cash == 0, "what there is");
	EXPECT_TRUE(Owed(Property, House) == Usd(130), "and the rest is still owed");
	Money.Bank = Usd(1000);
	EXPECT_TRUE(PayBill(Property, Data, House, EFrom::Bank, Purse, Taken) == EResult::Done && Money.Bank == Usd(870), "rent from the bank is fine");

	Earn(Property, Usd(2000), 8);
	Try(Property, "Calder_House", EDeal::Mortgage);
	Go(Property, DayOf(Property.Minute) + 6, Events);
	Cash = Usd(5000);
	EXPECT_TRUE(PayBill(Property, Data, House, EFrom::Jar, Purse, Taken) == EResult::WrongMoney && Cash == Usd(5000), "a mortgage from the jar is not");
	EXPECT_TRUE(PayBill(Property, Data, House, EFrom::Bank, Purse, Taken) == EResult::Done && Owed(Property, House) == 0, "from the bank it is");

	TakeBack(Usd(10), EMoney::Dirty, Purse);
	const FCents Bank = Money.Bank;
	TakeBack(Usd(20), EMoney::Clean, Purse);
	EXPECT_TRUE(Cash == Usd(5010) && Money.Bank == Bank + Usd(20), "what comes back goes where it came from");
}

// ----- the clock -----

SIM_TEST("property: one call for two years gives the same as a call every hour")
{
	const FData& Data = Load().Data;
	FProperty Whole = Start();
	Earn(Whole, Usd(5000), 8);
	Try(Whole, "Calder_House", EDeal::Mortgage);
	Try(Whole, "Ropewalk_LockUp", EDeal::Rent);
	Try(Whole, "Kilnside_StashHouse", EDeal::BuyCash);
	RecordPay(Whole, Data, Usd(300));
	FProperty Hourly = Whole;
	FEvents Once;
	FEvents Often;
	const FMinute End = Whole.Minute + 2 * 365LL * MinutesPerDay + 77;
	AdvanceTo(Whole, Data, End, Once);
	while (Hourly.Minute < End)
	{
		AdvanceTo(Hourly, Data, std::min(End, Hourly.Minute + 61), Often);
	}
	EXPECT_TRUE(Told(Whole) == Told(Hourly), "the same places");
	EXPECT_TRUE(Once.size() == Often.size() && Once.size() > 10, "and the same letters");
	for (std::size_t Index = 0; Index < std::min(Once.size(), Often.size()); ++Index)
	{
		EXPECT_TRUE(Once[Index].Minute == Often[Index].Minute && Once[Index].Type == Often[Index].Type && Once[Index].Row == Often[Index].Row, "in the same order");
	}
	AdvanceTo(Whole, Data, 0, Once);
	EXPECT_TRUE(Told(Whole) == Told(Hourly), "and time never runs back");
}

SIM_TEST("property: numbers that would break it are refused with a reason")
{
	const auto Broken = [](auto&& Break)
	{
		FData Data = Load().Data;
		Break(Data);
		return ValidateData(Data, [](const char*, const char*) {});
	};
	EXPECT_TRUE(Broken([](FData&) {}) == 0, "the real tables are fine");
	EXPECT_TRUE(Broken([](FData& Data) { Data.Rules.BillHour = 24; }) > 0, "an hour that doesn't exist");
	EXPECT_TRUE(Broken([](FData& Data) { Data.Rules.SearchesToLose = 1; }) > 0, "a place lost to the first search");
	EXPECT_TRUE(Broken([](FData& Data) { Data.Rules.LoanYears = 0; }) > 0, "a loan over no years");
	EXPECT_TRUE(Broken([](FData& Data) { Data.Rules.RentOutAfterDays = 0; }) > 0, "no time to pay");
	EXPECT_TRUE(Broken([](FData& Data) { Data.Places[static_cast<std::size_t>(Row("Halcyon_4B"))].bActive = false; }) > 0, "nowhere to start");
	EXPECT_TRUE(Broken([](FData& Data) { Data.Places[static_cast<std::size_t>(Row("Calder_House"))].RentPerWeek = 0; }) > 0, "a free house");

	FProperty Property = Start();
	FQuote Bill;
	for (const int Which : { -1, 100000 })
	{
		EXPECT_TRUE(Take(Property, Load().Data, Known(), Which, EDeal::Rent, Bill) == EResult::NoSuchPlace, "a place that isn't there");
	}
}

// ---------------------------------------------------------------------------
// Numbers nobody has (bug hunt, 23 December 2026)

SIM_TEST("property: a stay with no end in sight doesn't run the calendar off its edge, and a buy route for either kind of money is a table mistake")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FEvents Events;
	Try(Property, "Calder_House", EDeal::Rent);
	Go(Property, 36, Events);
	EXPECT_TRUE(Count(Events, EEvent::NoticeServed) == 1, "a letter on the mat");
	LockedUp(Property, Data, std::numeric_limits<int>::max(), false, Events);
	EXPECT_TRUE(Property.InsideUntilDay == LastHomeDay, "locked up for good is the last day the calendar has");
	const FPlace* Place = Find(Property, House);
	EXPECT_TRUE(Place != nullptr && Place->OutDay > LastHomeDay && Place->OutDay <= LastHomeDay + 365, "and the letter's date comes after it, not before the beginning of time");
	Go(Property, 400, Events);
	EXPECT_TRUE(Has(Property, House), "so the place waits");

	const auto Broken = [](auto&& Break)
	{
		FData Changed = Load().Data;
		Break(Changed);
		return ValidateData(Changed, [](const char*, const char*) {});
	};
	int Papers = -1;
	int Street = -1;
	for (std::size_t Which = 0; Which < Data.Places.size(); ++Which)
	{
		Papers = Papers < 0 && Data.Places[Which].bActive && Data.Places[Which].Buy.bActive ? static_cast<int>(Which) : Papers;
		Street = Street < 0 && Data.Places[Which].bActive && Data.Places[Which].BuyCash.bActive ? static_cast<int>(Which) : Street;
	}
	EXPECT_TRUE(Papers >= 0 && Street >= 0, "the tables have a place to buy with papers and one to buy for cash");
	EXPECT_TRUE(Broken([Papers](FData& Changed) { Changed.Places[static_cast<std::size_t>(Papers)].Buy.Money = EMoney::Either; }) > 0,
		"bought with papers for either kind of money, a house would turn street money clean when it's sold");
	EXPECT_TRUE(Broken([Papers](FData& Changed) { Changed.Places[static_cast<std::size_t>(Papers)].Buy.Money = EMoney::Dirty; }) > 0, "papers never take street money");
	EXPECT_TRUE(Broken([Street](FData& Changed) { Changed.Places[static_cast<std::size_t>(Street)].BuyCash.Money = EMoney::Either; }) > 0, "and a cash sale takes nothing else");
}

// ---------------------------------------------------------------------------
// A lock-up stops a notice's count, and doesn't start it again (bug hunt, 23 December 2026)

SIM_TEST("property: being booked again and again doesn't keep a place for free: only days you're home count")
{
	const int House = Row("Calder_House");
	FProperty Renter = Start();
	Try(Renter, "Calder_House", EDeal::Rent);
	EXPECT_TRUE(LostOn(Renter, House, 0, 0) == 50, "never booked: gone on the date on the letter, day 50");
	const int Booked = LostOn(Renter, House, 13, 0);
	EXPECT_TRUE(Booked == 50, "booked every 13 days and home the same day: the same day, not " + std::to_string(Booked));
	const int Nights = LostOn(Renter, House, 13, 1);
	EXPECT_TRUE(Nights == 51, "a night in the cells every 13 days: one day later for the one night with a letter out, not " + std::to_string(Nights));

	FProperty Owner = Start();
	Earn(Owner, Usd(5000), 8);
	EXPECT_TRUE(Try(Owner, "Calder_House", EDeal::Mortgage) == EResult::Done, "a house on a loan");
	const int Free = LostOn(Owner, House, 0, 0);
	const int Often = LostOn(Owner, House, 55, 0);
	EXPECT_TRUE(Free > 0 && Often == Free, "nor does a booking every 55 days keep the bank away: " + std::to_string(Free) + " and " + std::to_string(Often));
}

SIM_TEST("property: a lock-up holds the days a notice had left, gives them back from the day you're home, and takes back the ones you didn't serve")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FEvents Events;
	Try(Property, "Calder_House", EDeal::Rent);
	Go(Property, 39, Events);
	const auto Date = [House](const FProperty& Which) { return Find(Which, House)->OutDay; };
	EXPECT_TRUE(Date(Property) == 50, "a letter with day 50 on it");

	FProperty SameDay = Property;
	LockedUp(SameDay, Data, 40, false, Events);
	EXPECT_TRUE(Date(SameDay) == 50, "booked and let go the same day: nothing moves");
	CameHome(SameDay, Data);
	EXPECT_TRUE(Date(SameDay) == 50, "and coming home moves nothing either");

	FProperty Inside = Property;
	LockedUp(Inside, Data, 70, false, Events);
	EXPECT_TRUE(Date(Inside) == 80, "ten days left on day 40, so ten from day 70");

	FProperty Early = Inside;
	Go(Early, 54, Events);
	CameHome(Early, Data);
	EXPECT_TRUE(Date(Early) == 65, "home on day 55, fifteen days sooner: the date comes fifteen days forward");

	LockedUp(Inside, Data, 90, false, Events);
	EXPECT_TRUE(Date(Inside) == 100, "a second sentence on top holds the same ten days longer");
	LockedUp(Inside, Data, 60, false, Events);
	EXPECT_TRUE(Date(Inside) == 100 && Inside.InsideUntilDay == 90, "and one that ends inside it changes nothing");
	Go(Inside, 74, Events);
	CameHome(Inside, Data);
	EXPECT_TRUE(Date(Inside) == 85, "out on day 75: ten days from there");
	Go(Inside, 84, Events);
	EXPECT_TRUE(Has(Inside, House), "and they're yours");
	Go(Inside, 85, Events);
	EXPECT_TRUE(!Has(Inside, House), "all ten, and no more");

	// The morning of the date, before the bills go round: there is always a day to pay after a stay.
	FProperty Last = Property;
	Go(Last, 49, Events);
	LockedUp(Last, Data, 50, false, Events);
	Go(Last, 50, Events);
	EXPECT_TRUE(Has(Last, House) && Date(Last) == 52, "nobody is thrown out while they're in the cell");
}

SIM_TEST("property: a sentence with no end keeps the days a notice had left, through a save and an early release")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FEvents Events;
	Try(Property, "Calder_House", EDeal::Rent);
	Go(Property, 39, Events);
	LockedUp(Property, Data, std::numeric_limits<int>::max(), false, Events);
	EXPECT_TRUE(Find(Property, House)->OutDay == LastHomeDay + 10, "ten days left, after the last day there is");

	FProperty Back;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadProperty(SaveSim::WriteProperty(Property, Load().PlaceNames), Load().PlaceNames, Back, Problem), "it saves and loads: " + Problem);
	EXPECT_TRUE(Told(Back) == Told(Property), "with the date as it was");
	Go(Back, 399, Events);
	EXPECT_TRUE(Has(Back, House), "a year on, still inside, the place waits");
	CameHome(Back, Data);
	EXPECT_TRUE(Find(Back, House)->OutDay == 410, "let out on day 400 after all: ten days from then");
}

SIM_TEST("property: booked the day before the date on the letter, you aren't thrown out from the cell next morning")
{
	const FData& Data = Load().Data;
	const int House = Row("Calder_House");
	FProperty Property = Start();
	FEvents Events;
	Try(Property, "Calder_House", EDeal::Rent);
	Go(Property, 48, Events);
	LockedUp(Property, Data, 49, false, Events); // booked: nobody knows yet when you'll be out
	Go(Property, 50, Events);
	EXPECT_TRUE(Has(Property, House), "the choice is still open when day 50's bills come, and the house is still yours");
}
