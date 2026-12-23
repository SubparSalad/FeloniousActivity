// Places around town, in plain C++: renting one, buying one, what each gives you, and how
// you lose it.
//
// The first place past the studio is the house on Calder, in stage 3 of the roadmap. Before
// then it stays switched off: DT_GameRules names no DT_PropertyRules row, so FRules::bEnabled
// is false, and every call below returns EResult::Off (or nothing) and changes nothing.
//
// The design is "Places you can hold" in docs/world/README.md. In short:
// - Three kinds of money open three kinds of place. Any money rents one, clean money buys
//   one, and only pay you can prove gets a mortgage.
// - Moving in costs a deposit and the first weeks' rent. After that a bill comes every week.
// - Falling behind takes time and gives warnings: a late fee, then a notice with a date on
//   it. Paying everything before that date ends the trouble.
// - Police who find a grow tear out what you built there. The second time, the place is gone.
// - The studio, 4B, is where everybody starts. The selling code takes its rent and ends the
//   run over it, so here it costs nothing, and it can't be left or lost.
//
// It doesn't move the player's money: it says what something costs and which money it takes,
// and PropertyMoney.h takes it. Two things live elsewhere on purpose. A front business is
// bought and run by the money-washing code (Laundering/LaunderingModel.h). And who holds a
// block is decided by sales, in the rival crew's code: having a place on a block gives you
// no share of it.
//
// Every balance number arrives through FData, from DT_PropertyRules and DT_Properties in
// Data/World and DT_Unlocks in Data/Progression. Time is in-game minutes since midnight at the
// start of day 1, the clock the other models and the save use. Nothing here is random. Server
// only: one set of places for the host's run, shared by everybody in it.
//
// Like the other models, this file and PropertyModel.cpp include no Unreal headers, so the
// tests (Plugins/FeloniousSim/Tests) play years of rent in a moment.

#pragma once

#include "Heat/HeatModel.h" // the clock

#include <cstdint>
#include <vector>

namespace PropertySim
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;

	inline constexpr int MinutesPerHour = HeatSim::MinutesPerHour;
	inline constexpr int MinutesPerDay = HeatSim::MinutesPerDay;
	inline constexpr int DaysPerWeek = 7;
	inline constexpr int WeeksPerYear = 52;
	// The last day anybody can be locked up until: over 2,700 years, and half of what a save
	// holds, so the date on a notice that waits for them still fits. Not a balance number.
	inline constexpr int LastHomeDay = 1'000'000;

	// What a place can be fitted with, by its name under Grants in DT_Unlocks.
	enum class ERoom : std::uint8_t
	{
		GrowRoom, // wired for more plants
		Lab,      // the bench for invented products
		Count
	};
	inline constexpr int RoomCount = static_cast<int>(ERoom::Count);
	inline constexpr const char* RoomNames[RoomCount] = { "GrowRoom", "Lab" };

	// People who open a door here, by row name in DT_Contacts.
	enum class EContact : std::uint8_t
	{
		Realtor,
		Electrician,
		OldCook,
		Count
	};
	inline constexpr int ContactCount = static_cast<int>(EContact::Count);
	inline constexpr const char* ContactNames[ContactCount] = { "Realtor", "Electrician", "OldCook" };

	// Which money pays for something.
	enum class EMoney : std::uint8_t
	{
		Either,
		Dirty,
		Clean,
		Count
	};
	inline constexpr const char* MoneyNames[static_cast<int>(EMoney::Count)] = { "Either", "Dirty", "Clean" };

	// One row of DT_PropertyRules.
	struct FRules
	{
		bool bEnabled = false;          // false with no rules row: nothing to rent or buy
		int BillHour = 0;               // when the day's bills and notices come
		float DepositPercent = 0.f;     // of the money to move in. The rest is rent paid ahead
		int LateFeeAfterDays = 0;       // a bill later than this gets the fee, once until you're square
		FCents LateFee = 0;
		int RentNoticeAfterDays = 0;    // days late before a landlord sets a date...
		int RentOutAfterDays = 0;       // ...and how far off that date is
		int LoanNoticeAfterDays = 0;    // the same for a place you own: the bank, or the county for its taxes
		int LoanOutAfterDays = 0;
		int RefusedWeeks = 0;           // after you lose a place, how long nobody lets you have it again
		int SearchesToLose = 0;         // searches of one place that found a grow before it's gone
		float DownPaymentPercent = 0.f; // of the price, in clean money
		int LoanYears = 0;
		float LoanInterestPercent = 0.f; // a year
		float LoanPaymentPercent = 0.f; // the most of your proven pay that owning places may cost
		int ProvenWeeks = 0;            // weeks of pay the bank wants to see
		EContact LoanContact = EContact::Count; // who takes you to the bank. Count: nobody has to
		int SellAfterWeeks = 0;         // a place can't be sold sooner than this after you bought it
		float SellFeePercent = 0.f;     // the agent and the transfer tax
		float ForeclosurePercent = 0.f; // of the price, what a place taken over debts sells for
	};

	// One way to get something: what it costs, and who you have to be.
	struct FRoute
	{
		bool bActive = false;
		FCents Cost = 0;
		EMoney Money = EMoney::Either;
		int Customers = 0;                  // you need this many
		EContact Contact = EContact::Count; // you have to know them. Count: nobody
		int Engineering = 0;                // or do it yourself, at this level
	};

	// One row of DT_Properties. A front, somewhere you're sent and a place of a later release
	// aren't active, and neither is any way to have one that comes later.
	struct FPlaceRow
	{
		bool bActive = false;
		bool bStarter = false;         // the studio
		bool bHome = false;            // somewhere to live
		FRoute Rent;                   // moving in: the deposit and the rent paid ahead
		FCents RentPerWeek = 0;
		FRoute Buy;                    // with clean money
		FRoute BuyCash;                // from a seller who doesn't ask
		bool bMortgage = false;
		FCents Price = 0;              // what it's worth: what the bank lends on, and what it sells for
		FCents UpkeepPerWeek = 0;      // taxes, insurance and repairs, once it's yours
		int PlantSpots = 0;            // plants there's room and power for...
		int PlantSpotsWired = 0;       // ...and with a grow room
		int CrewSlots = 0;             // people who can work there in a day before it looks odd
		int StashLevel = 0;            // how well it hides what you keep there
		int PowerLimitWatts = 0;
		int ParkingSpaces = 0;
		bool bFits[RoomCount] = {};
	};

	// The ways to fit a room, wherever it fits.
	struct FRoomRow
	{
		FRoute Hired;
		FRoute Yourself;
	};

	struct FData
	{
		FRules Rules;
		std::vector<FPlaceRow> Places; // every row of DT_Properties, in the table's order
		FRoomRow Rooms[RoomCount];
	};

	// ----- what the model remembers -----

	enum class EHold : std::uint8_t
	{
		None,
		Rented,
		Owned,
		Count
	};
	inline constexpr const char* HoldNames[static_cast<int>(EHold::Count)] = { "None", "Rented", "Owned" };

	// One place you have, or had and can't have back yet.
	struct FPlace
	{
		int Row = -1;             // in FData::Places
		EHold Hold = EHold::None;
		int SinceDay = 0;         // you moved in, or bought it
		FCents Deposit = 0;       // what the landlord holds
		bool bHoles = false;      // you wired it, or police took it apart: no deposit back
		std::uint8_t Rooms = 0;   // one bit per ERoom that's fitted
		int Searches = 0;         // that found a grow
		int NextBillDay = 0;
		FCents Owed = 0;          // billed and not paid
		int LateSinceDay = 0;     // the day you fell behind: it stays until all of it is paid. 0 with nothing owed
		bool bFeeAdded = false;
		int OutDay = 0;           // the date on the notice: pay by then. 0 for none
		FCents LoanLeft = 0;
		FCents LoanPerWeek = 0;   // stays until the last bill with a loan payment in it is paid
		bool bStreetMoney = false; // bought for cash, with no papers: it sells for cash too
		int NotBeforeDay = 0;     // you lost it: nobody lets you have it again before this day
	};

	struct FProperty
	{
		FMinute Minute = 0;
		std::vector<FPlace> Places;
		int Home = -1;                  // where you live, a row. -1: the studio
		int InsideUntilDay = 0;         // locked up until this day: a notice doesn't count the days before it
		FCents PayThisWeek = 0;         // clean pay the bank can see...
		std::vector<FCents> ProvenPay;  // ...and in the weeks before, oldest first, at most ProvenWeeks
	};

	// Who you are, as the people on the other side see it. The game fills it in.
	struct FStanding
	{
		int Customers = 0;
		std::uint8_t Contacts = 0; // one bit per EContact you know
		int Engineering = 0;       // the best level among the players here
	};
	constexpr std::uint8_t Bit(EContact Contact) { return static_cast<std::uint8_t>(1u << static_cast<int>(Contact)); }
	constexpr std::uint8_t Bit(ERoom Room) { return static_cast<std::uint8_t>(1u << static_cast<int>(Room)); }

	enum class EDeal : std::uint8_t
	{
		Rent,
		Buy,     // the whole price, in clean money
		BuyCash, // the whole price, in street money
		Mortgage,
		Count
	};
	inline constexpr const char* DealNames[static_cast<int>(EDeal::Count)] = { "Rent", "Buy", "BuyCash", "Mortgage" };

	enum class EResult : std::uint8_t
	{
		Done,
		Off,           // no property in this preset: nothing changed
		NoSuchPlace,
		NotOffered,    // not this way, or not in this release
		HaveIt,        // it's yours already, or fitted already
		DontHaveIt,
		Refused,       // you lost it, and nobody lets you have it again yet (FPlace::NotBeforeDay)
		MoreCustomers, // you aren't known well enough
		NeedsContact,  // you don't know the person who does this
		NeedsSkill,
		PayFirst,      // you owe on it
		NeedsHistory,  // the bank wants more weeks of pay than you can show
		NeedsMorePay,  // ...or more pay
		TooSoon,       // you bought it not long ago
		NotEnoughMoney, // from PropertyMoney.h
		WrongMoney     // the same: this takes the other kind
	};

	// What a deal comes to. Filled in for every deal the place has, also when you can't have
	// it yet, so the screen can say what's missing.
	struct FQuote
	{
		FCents Now = 0;
		EMoney Money = EMoney::Either;
		FCents PerWeek = 0;    // rent, or upkeep and the loan
		int PaidAheadWeeks = 0; // before the first bill
		FCents Deposit = 0;    // part of Now you can get back
		FCents Back = 0;       // buying the place you rent: the old deposit, back in cash (TakeAndPay does it)
		FCents Loan = 0;
		FCents PayNeeded = 0;  // a mortgage: the proven pay a week the bank wants to see
	};

	enum class EEvent : std::uint8_t
	{
		BillDue,      // Cents
		FeeAdded,     // Cents
		NoticeServed, // Day: pay everything before it
		LoanPaidOff,
		RoomsTornOut, // police took out what you had built
		PlaceLost,    // Why. Cents and Money: what is left over after the debts, for you
		HomeMoved,    // you lost your home: you live in the studio again
		Count
	};
	inline constexpr int EventCount = static_cast<int>(EEvent::Count);
	// The shared game events they become, in the same order.
	inline constexpr const char* EventNames[EventCount] = {
		"Property.Bill.Due", "Property.Fee.Added", "Property.Notice.Served", "Property.Loan.PaidOff",
		"Property.Rooms.TornOut", "Property.Place.Lost", "Property.Home.Moved",
	};

	enum class ELost : std::uint8_t
	{
		Debt,
		Search,
		Sentence,
		Count
	};
	inline constexpr const char* LostNames[static_cast<int>(ELost::Count)] = { "Debt", "Search", "Sentence" };

	struct FEvent
	{
		EEvent Type = EEvent::BillDue;
		FMinute Minute = 0;
		int Row = -1;
		FCents Cents = 0;
		int Day = 0;
		ELost Why = ELost::Debt;
		EMoney Money = EMoney::Either; // of Cents, when it's money for you
	};
	using FEvents = std::vector<FEvent>;

	// A new game's places at Minute: the studio.
	FProperty NewProperty(const FData& Data, FMinute Minute);

	// ----- getting a place -----

	// Whether you could take this deal today, and what it comes to.
	EResult Quote(const FProperty& Property, const FData& Data, const FStanding& Standing, int Row, EDeal Deal, FQuote& Out);
	// Takes it. The money has to be on the table: PropertyMoney.h does both.
	EResult Take(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, EDeal Deal, FQuote& Out);

	// Hands back the keys of a place you rent. OutBack is the deposit, less what you owe, and
	// nothing if you knocked holes in it. It comes back in cash, whatever you paid it with.
	EResult MoveOut(FProperty& Property, const FData& Data, int Row, FCents& OutBack, FEvents& OutEvents);
	// Sells a place you own. OutBack is the price less the fee, the loan and what you owe. It's
	// clean money, unless you bought the place with street money: buying and selling a house
	// never washes anything.
	EResult Sell(FProperty& Property, const FData& Data, int Row, FCents& OutBack, EMoney& OutMoney, FEvents& OutEvents);

	// Fits a room, by hiring somebody or yourself.
	EResult QuoteRoom(const FProperty& Property, const FData& Data, const FStanding& Standing, int Row, ERoom Room, bool bYourself, FQuote& Out);
	EResult Fit(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, ERoom Room, bool bYourself, FQuote& Out);

	// Lives somewhere else from now on: a home you have. It's where the landlord, the
	// neighbors and a search look for you.
	EResult MoveHome(FProperty& Property, const FData& Data, int Row);

	// ----- keeping it -----

	// Runs the days: bills, fees, notices and what a missed one costs. One call for a week
	// gives the same as a call an hour, as long as nothing is paid in between.
	void AdvanceTo(FProperty& Property, const FData& Data, FMinute Minute, FEvents& OutEvents);

	// Pays what a place owes. OutTaken is how much of it was needed.
	EResult Pay(FProperty& Property, const FData& Data, int Row, FCents Cents, FCents& OutTaken);

	// Clean pay the bank can see, such as a front's (LaunderingSim::CleanPay of the closed books).
	void RecordPay(FProperty& Property, const FData& Data, FCents Cents);

	// Police searched a place. Tell it only what they found: with no grow, nothing changes.
	EResult Searched(FProperty& Property, const FData& Data, int Row, bool bFoundGrow, FEvents& OutEvents);

	// You're locked up until HomeDay (LastHomeDay at most). Bills go on, but a notice counts only the
	// days you're home: the days it had left stop, and go on from HomeDay, never fewer than one, so
	// nobody is thrown out while they're inside. One served while you're inside has its whole wait
	// from HomeDay. After a long one every lease has ended; what you own waits for you. Call it at
	// the booking too, with today, or a notice can run out in the cell, and for house arrest. Bring
	// the places up to today (AdvanceTo) first, or the days in between count as days inside.
	void LockedUp(FProperty& Property, const FData& Data, int HomeDay, bool bLong, FEvents& OutEvents);
	// You're home, on that day or sooner. Out early, every date comes forward by the days you didn't serve.
	void CameHome(FProperty& Property, const FData& Data);

	// ----- what it gives you -----

	// Everything a place gives you while you have it. All zero for one you don't have.
	struct FGives
	{
		int PlantSpots = 0;
		int CrewSlots = 0; // CrewSim::SetQuietWorkers takes it
		int StashLevel = 0;
		int PowerLimitWatts = 0;
		int ParkingSpaces = 0;
		std::uint8_t Rooms = 0;     // one bit per ERoom that's fitted...
		std::uint8_t RoomsToFit = 0; // ...and that still could be
	};
	FGives Gives(const FProperty& Property, const FData& Data, int Row);

	const FPlace* Find(const FProperty& Property, int Row);
	bool Has(const FProperty& Property, int Row);
	bool HasRoom(const FProperty& Property, int Row, ERoom Room);
	int HomeRow(const FProperty& Property, const FData& Data);             // where you live
	int DaysLate(const FProperty& Property, const FData& Data, int Row);
	int PlacesHeld(const FProperty& Property, const FData& Data);          // past the studio: several interest the State Bureau
	FCents BillPerWeek(const FProperty& Property, const FData& Data, int Row);
	EMoney BillMoney(const FProperty& Property, int Row);                  // a bank takes its payments from a bank account
	FCents BillsPerWeek(const FProperty& Property, const FData& Data);
	FCents ProvenPerWeek(const FProperty& Property, const FData& Data);    // as the bank counts it
	int DayOf(FMinute Minute);

	// Checks the data for mistakes the CSV check can't see. Report(Where, Problem) is called
	// once per problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = 0;
		const auto Require = [&Problems, &Report](bool bOk, const char* Where, const char* Problem)
		{
			if (!bOk)
			{
				Report(Where, Problem);
				++Problems;
			}
		};
		const FRules& Rules = Data.Rules;
		if (!Rules.bEnabled)
		{
			return 0;
		}
		constexpr FCents Most = 1'000'000'000'000; // ten billion dollars: only catches typing mistakes
		const auto Money = [](FCents Value) { return Value >= 0 && Value <= Most; };
		const auto Days = [](int Value, int Least) { return Value >= Least && Value <= 365; };
		const auto Percent = [](float Value, float Highest) { return Value >= 0.f && Value <= Highest; }; // a NaN fails too
		const char* const Table = "DT_PropertyRules";
		Require(Rules.BillHour >= 0 && Rules.BillHour < HeatSim::HoursPerDay, Table, "BillHour must be 0 to 23");
		Require(Percent(Rules.DepositPercent, 100.f), Table, "DepositPercent must be 0 to 100");
		Require(Days(Rules.LateFeeAfterDays, 0) && Money(Rules.LateFee), Table, "LateFeeAfterDays must be 0 to 365 and LateFeeUSD 0 or more");
		Require(Days(Rules.RentNoticeAfterDays, 1) && Days(Rules.RentOutAfterDays, 1), Table, "a landlord needs at least a day before the notice and a day after it");
		Require(Days(Rules.LoanNoticeAfterDays, 1) && Days(Rules.LoanOutAfterDays, 1), Table, "a bank needs at least a day before the notice and a day after it");
		Require(Rules.RefusedWeeks >= 0 && Rules.RefusedWeeks <= 520, Table, "RefusedWeeks must be 0 to 520");
		Require(Rules.SearchesToLose >= 2 && Rules.SearchesToLose <= 100, Table, "SearchesToLose must be 2 to 100: a first search never takes the place");
		Require(Percent(Rules.DownPaymentPercent, 100.f) && Percent(Rules.LoanInterestPercent, 50.f), Table, "DownPaymentPercent must be 0 to 100 and LoanInterestPercent 0 to 50");
		Require(Rules.LoanYears >= 1 && Rules.LoanYears <= 50, Table, "LoanYears must be 1 to 50");
		Require(Rules.LoanPaymentPercent > 0.f && Rules.LoanPaymentPercent <= 100.f, Table, "LoanPaymentPercent must be above 0 and at most 100");
		Require(Rules.ProvenWeeks >= 1 && Rules.ProvenWeeks <= 104, Table, "ProvenWeeks must be 1 to 104");
		Require(Rules.SellAfterWeeks >= 0 && Rules.SellAfterWeeks <= 520, Table, "SellAfterWeeks must be 0 to 520");
		Require(Percent(Rules.SellFeePercent, 100.f) && Percent(Rules.ForeclosurePercent, 100.f), Table, "SellFeePercent and ForeclosurePercent must be 0 to 100");

		int Starters = 0;
		const auto Route = [&](const FRoute& Way, const char* Where)
		{
			Require(!Way.bActive || (Money(Way.Cost) && Way.Customers >= 0 && Way.Engineering >= 0), Where, "a price, customers and a level must be 0 or more");
		};
		for (const FPlaceRow& Row : Data.Places)
		{
			if (!Row.bActive)
			{
				continue;
			}
			const char* const Where = "DT_Properties";
			Starters += Row.bStarter ? 1 : 0;
			Route(Row.Rent, Where);
			Route(Row.Buy, Where);
			Route(Row.BuyCash, Where);
			Require(Money(Row.Price) && Money(Row.RentPerWeek) && Money(Row.UpkeepPerWeek), Where, "money must be 0 or more");
			Require(!Row.Rent.bActive || Row.RentPerWeek > 0, Where, "a place you can rent needs a rent");
			// A place remembers how it was bought by the way it was bought (bStreetMoney). A way
			// that took either kind of money would take cash and sell as clean.
			Require(!Row.Buy.bActive || Row.Buy.Money == EMoney::Clean, Where, "buying with papers has to ask for clean money, or street money comes back clean when the place is sold");
			Require(!Row.BuyCash.bActive || Row.BuyCash.Money == EMoney::Dirty, Where, "buying for cash has to ask for street money");
			Require((!Row.Buy.bActive && !Row.BuyCash.bActive && !Row.bMortgage) || Row.Price > 0, Where, "a place you can buy needs a price");
			Require(Row.PlantSpots >= 0 && Row.PlantSpotsWired >= Row.PlantSpots && Row.PlantSpotsWired <= 10000, Where, "PlantSpotsWired must be at least PlantSpots");
			Require(Row.CrewSlots >= 0 && Row.StashLevel >= 0 && Row.PowerLimitWatts >= 0 && Row.ParkingSpaces >= 0, Where,
				"CrewSlots, StashLevel, PowerLimitWatts and ParkingSpaces must be 0 or more");
			Require(!Row.bStarter || Row.bHome, Where, "the studio has to be a home");
		}
		Require(Starters == 1, "DT_Properties", "exactly one place has to be the one you start in");
		for (const FRoomRow& Room : Data.Rooms)
		{
			Route(Room.Hired, "DT_Unlocks");
			Route(Room.Yourself, "DT_Unlocks");
		}
		return Problems;
	}
}
