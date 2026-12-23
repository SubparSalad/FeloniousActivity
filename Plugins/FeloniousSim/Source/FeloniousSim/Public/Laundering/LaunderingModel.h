// The money-washing model, in plain C++: dirty cash and clean money, a front
// business with believable takings, the Cover meter, and the money signals the
// case file reads. It follows the economy, money and laundering design ("Money as
// heat", "Front businesses and property" and "Laundering as gameplay") at the size
// of its first build: the playable slice of stage 3, with one laundromat, the
// Cover meter and money signals for the case.
//
// It is switched off in the one-room demo. DT_GameRules names no DT_MoneyRules row
// for VersionOne or FullDemo, so FSetup::bEnabled is false, and then every call
// below returns EResult::Off and changes nothing.
//
// What it keeps is the paper trail, not the notes. Dirty cash is physical: it sits
// in the cash jar or a stash, which other systems own. This model keeps what
// records would show: the bank balance, each front's books, the cash deposits and
// payments a bank or a seller writes down, and the spending people can see. So the
// caller moves the cash itself: take $500 out of the jar, then call DepositCash
// with $500.
//
// The rules, in short:
// - Clean money sits in the bank and buys anything legal. Dirty cash buys only
//   what nobody asks about.
// - A front's believable takings are the least of three things: what it could
//   sell at its size and opening hours, what its supplies could produce, and what
//   the customers seen coming in (plus the trade nobody counts) could have paid.
//   Real sales always explain themselves, and the supplies real customers use
//   are bought as they go; declaring more needs extra supplies to match. Cash put
//   through the till on top of real sales is washed only up to that line (#27: a
//   front can only wash what it could earn).
// - Each week the books close: declared profit is taxed, and what's left is paid
//   to the owner as clean salary, which raises Cover. A front bought on terms pays
//   its seller a share of that first, which is never the owner's income.
// - Cover is the income the player's life can explain. The Cover meter compares
//   the last 30 days of cash deposits and visible cash spending against it.
// - The money signals (MoneySignals.h) go to the case file: big cash days, split
//   deposits, big cash purchases, books that don't add up and a lifestyle gap.
//
// Every balance number arrives through FSetup, which the game fills from the data
// tables DT_MoneyRules, DT_MoneyLaws and DT_FrontTypes (and the start weekday from
// DT_GameRules). Nothing here is a tuning value.
//
// Money is whole cents in an int64 (FCents), as in the economy model. Time is
// in-game minutes since midnight at the start of day 1, the same clock the
// economy, heat and save systems use. The model lives on the server only.
//
// Like the other models, this file and LaunderingModel.cpp include no Unreal
// headers, so the tests (Plugins/FeloniousSim/Tests) run months of business in
// milliseconds.

#pragma once

#include "Laundering/MoneySignals.h"

#include <cstdint>
#include <string>
#include <vector>

namespace LaunderingSim
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;

	// Units, not balance numbers.
	inline constexpr FCents CentsPerDollar = 100;
	inline constexpr FMinute MinutesPerHour = 60;
	inline constexpr FMinute MinutesPerDay = 24 * MinutesPerHour;
	inline constexpr int DaysPerWeek = 7;
	inline constexpr int HoursPerWeek = DaysPerWeek * 24;
	inline constexpr int DaysPerMonth = 30; // Cover is income per month; the meter looks back this many days
	// A gap share stops here, so a front or a life that can explain nothing at all
	// sends a large but finite Size instead of infinity.
	inline constexpr float MaxGapShare = 10.f;

	// The most a front can take in, and buy in, in one week: a trillion dollars, far past anything
	// a run can reach. It isn't a balance number. The save refuses a bigger week as damaged, so the
	// model never makes one. Never lower it: somebody's save may hold any week up to it.
	inline constexpr FCents MostInAWeek = 100'000'000'000'000;

	// The most the bank holds, and the most any list of dated amounts the model adds up
	// (deposits, cash payments, what was seen spent) holds together: a million billion
	// dollars, which is also the most a save holds. Like MostInAWeek it isn't a balance
	// number. An amount that would go past it is refused, so no sum here can overflow.
	inline constexpr FCents MostOnTheBooks = 1000 * MostInAWeek;

	enum class EWeekday : std::uint8_t
	{
		Monday,
		Tuesday,
		Wednesday,
		Thursday,
		Friday,
		Saturday,
		Sunday
	};

	// The laws the model applies: the Rule column of DT_MoneyLaws. Each one needs
	// code, so a new rule needs a new name here and in Tools/check-data.py.
	enum class ELaw : std::uint8_t
	{
		CashDepositReport,  // banks report a day's cash deposits over AmountUSD
		Structuring,        // splitting deposits under that limit is an offense itself, judged over WindowHours
		CashPurchaseReport, // sellers report cash payments over AmountUSD, counting related payments within WindowHours
		IncomeTax,          // Percent of a front's declared profit
		Count
	};
	inline constexpr int LawCount = static_cast<int>(ELaw::Count);
	inline constexpr const char* LawNames[LawCount] = {
		"CashDepositReport", "Structuring", "CashPurchaseReport", "IncomeTax",
	};

	// The rows of DT_MoneyLaws in force in the rules' jurisdiction. 0 means the law
	// isn't in force, so it never sends a signal.
	struct FLaws
	{
		FCents CashDepositReportLimit = 0;  // a day's cash deposits over this are reported
		int StructuringWindowHours = 0;     // deposits under the limit that add up to more than it within this many hours are flagged
		FCents CashPurchaseReportLimit = 0; // cash payments to one seller over this are reported...
		int RelatedPaymentHours = 0;        // ...counting payments to that seller within this many hours as one
		float IncomeTaxPercent = 0.f;       // taken from a front's declared profit each week
	};

	// One row of DT_MoneyRules (the row DT_GameRules names in its MoneyRules column).
	struct FRules
	{
		EWeekday StartDayOfWeek = EWeekday::Monday; // weekday of day 1, from DT_GameRules
		FCents StartingBank = 0;                    // clean money in the bank on day 1
		FCents BaseCoverPerMonth = 0;               // income the player's known life explains each month before any front pays them
		float CoverAmberPercent = 0.f;              // the meter is amber up to this much over Cover, red beyond
		EWeekday BooksDay = EWeekday::Sunday;       // every front closes its week's books, and the meter checks, on this weekday...
		int BooksHour = 0;                          // ...at this hour
	};

	// One row of DT_FrontTypes: a kind of front business.
	struct FFrontType
	{
		std::string Name;                // row name, such as Laundromat
		FCents Price = 0;                // to take it over, in clean money
		FCents TypicalWeeklySales = 0;   // what a busy one sells in a week at the standard hours and machines
		int StandardOpenHoursPerWeek = 0;
		int StandardMachines = 0;        // washers and dryers, chairs, pumps: whatever sets how much it can serve
		int MaxMachines = 0;             // the building fits no more
		FCents MachinePrice = 0;         // one more machine, in clean money
		float SupplyCostPercent = 0.f;   // supplies (soap, water, power) as a share of the sales they make possible
		float UncountedTradePercent = 0.f; // trade an onlooker can't count, as a share of what the customers seen coming in spent
		FCents WeeklyFixedCosts = 0;     // rent, insurance, licences and the attendant, every week whatever it sells
		FCents ExtraHourCost = 0;        // each hour open past the standard ones: an attendant's wage, from the front's row of DT_FrontRules
		FCents DownPayment = 0;          // what its seller asks up front, in clean money, also from DT_FrontRules. 0: only the whole price will do
		float SellerSharePercent = 0.f;  // then the seller's part of what each week leaves after tax, until the price is paid
	};

	// Everything the model reads from the data tables.
	struct FSetup
	{
		bool bEnabled = false; // false when DT_GameRules names no DT_MoneyRules row: the whole model is off
		FRules Rules;
		FLaws Laws;
		std::vector<FFrontType> FrontTypes;
	};

	// One week of a front's books. The first three grow during the week; the rest
	// are filled in when the books close.
	struct FBooks
	{
		FCents RealSales = 0;       // what real customers paid
		FCents CashThroughTill = 0; // cash the player added to the takings on top
		FCents ExtraSupplies = 0;   // supplies bought beyond what real customers use, paid from the bank
		FCents CustomerSupplies = 0; // the supplies real customers used, paid from the takings when the week closes
		FCents Reported = 0;        // sales declared: real sales plus the cash put through
		FCents Capacity = 0;       // what the front could sell at its size and hours
		FCents SupplySupport = 0;  // real sales plus what the extra supplies could produce
		FCents TrafficSupport = 0; // what the customers seen, plus uncounted trade, could have paid
		FCents Believable = 0;     // the least of the three (never below real sales): the most it can declare without standing out
		FCents FixedCosts = 0;
		FCents Profit = 0;         // declared profit: reported sales less all supplies and fixed costs (can be negative)
		FCents Tax = 0;
		FCents PaidToOwner = 0;    // clean money into the bank (after paying off any debt)
		FCents PaidToSeller = 0;   // the seller's share, for a front bought on terms. Not the owner's income.
		FCents OwnerPaidIn = 0;    // a losing week: what the owner covered from the bank
		FCents DebtAfter = 0;      // bills the front still owes when the week closed
		FMinute ClosedAt = 0;      // 0 while the week is still open
	};

	// What a closed week left the owner that they didn't just spend on supplies: what a bank would
	// take for pay (PropertySim::RecordPay).
	inline FCents CleanPay(const FBooks& Books) { return Books.PaidToOwner > Books.ExtraSupplies ? Books.PaidToOwner - Books.ExtraSupplies : 0; }

	struct FFront
	{
		int Type = -1;             // index into FSetup::FrontTypes
		int OpenHoursPerWeek = 0;  // this week's
		int NextOpenHours = 0;     // a new card on the door, from the next week on. 0 for no change.
		int Machines = 0;
		FBooks ThisWeek;           // the open week
		FBooks LastWeek;           // the last closed week: what the ledger shows
		FCents Debt = 0;           // unpaid bills from losing weeks, paid off from the next profits
		FCents SellerOwed = 0;     // what is left of the price, for a front bought on terms
		int WorkingMachines = -1;  // how many of the machines ran, over the week. -1: every one (SetShop)
		float ExtraUncountedPoints = 0.f; // on top of the type's UncountedTradePercent (SetShop)
		FCents ExtraWeeklyCosts = 0;      // on top of the type's WeeklyFixedCosts (SetShop)
	};

	struct FDeposit
	{
		FMinute Minute = 0;
		FCents Amount = 0;
		bool bDayReported = false;  // its day went over the report limit, so the bank reported it
		bool bCountedInFlag = false; // already part of a structuring flag
	};

	struct FCashPayment
	{
		FMinute Minute = 0;
		FCents Amount = 0;
		int Seller = -1;
		bool bReported = false; // already part of a big cash purchase report
	};

	// A dated amount: visible spending or a cash deposit, or a salary payment.
	struct FDated
	{
		FMinute Minute = 0;
		FCents Amount = 0;
	};

	// The money side of one player. Server only.
	struct FMoney
	{
		bool bEnabled = false;
		FMinute Minute = 0;
		FCents Bank = 0;                    // clean money
		std::vector<FFront> Fronts;
		std::vector<FDeposit> Deposits;     // recent cash deposits (the structuring window, or today)
		std::vector<FCashPayment> Payments; // recent cash payments to sellers who report
		std::vector<FDated> Visible;        // cash deposits and visible cash spending, the last 30 days
		std::vector<FDated> Salary;         // clean pay from fronts, the last 30 days
		FMinute NextBooksMinute = 0;        // when the books close next
	};

	// What a cash payment is, as the shop or seller knows it.
	struct FCashPurchase
	{
		FCents Amount = 0;
		int Seller = -1;            // who is paid, so related payments to them add up; -1 for nobody in particular
		bool bSellerReports = false; // a car dealer, jeweler, landlord, lawyer or bail agent: they report big cash payments
		bool bVisible = false;       // people can see it (a car, jewelry, a party), so it counts against Cover
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,            // the model is switched off for this preset: nothing changed
		BadAmount,      // zero, negative, or an hours or machine count out of range
		NoSuchFront,
		NotEnoughMoney, // the bank can't pay it
		NoRoom,         // the building can't fit more machines, or the week more than MostInAWeek
		AlreadyOwned    // a second front of this kind can't be bought on terms
	};

	enum class ECoverBand : std::uint8_t
	{
		Green, // spending and deposits are within Cover
		Amber, // over Cover, by up to CoverAmberPercent
		Red    // further over
	};

	// The Cover meter: what a careful investigator could see, never the state of a case.
	struct FCoverMeter
	{
		FCents Explained = 0; // base Cover for 30 days plus clean pay from fronts in the last 30 days
		FCents Visible = 0;   // cash deposits plus visible cash spending in the last 30 days
		FCents Gap = 0;       // Visible minus Explained; zero or less is fine
		float GapShare = 0.f; // Gap as a share of Explained, 0 when there's no gap
		ECoverBand Band = ECoverBand::Green;
	};

	// How much a front can still take this week, for the ledger screen.
	struct FFrontLimit
	{
		FCents Capacity = 0;
		FCents SupplySupport = 0;
		FCents TrafficSupport = 0;
		FCents Believable = 0;
		FCents ReportedSoFar = 0;
		FCents Room = 0; // Believable minus what's declared so far, never below 0
	};

	enum class EEventType : std::uint8_t
	{
		BooksClosed,  // a front's week closed: its LastWeek holds the books
		CoverChecked  // the weekly Cover check ran (Amount is the gap, if any)
	};

	struct FEvent
	{
		EEventType Type = EEventType::BooksClosed;
		FMinute Minute = 0;
		int Front = -1;
		FCents Amount = 0;
	};

	using FSignals = std::vector<FSignal>;
	using FEvents = std::vector<FEvent>;

	// Mistakes in the data that would break the model, in plain words. Empty when the
	// setup is fine, and always empty when it is switched off.
	std::vector<std::string> ValidateSetup(const FSetup& Setup);

	// A player's money at StartMinute, with the starting bank balance and no fronts.
	// Switched off, it is an empty FMoney that every call leaves alone.
	FMoney NewMoney(const FSetup& Setup, FMinute StartMinute);

	// Runs the model forward to Minute: each week's books close at BooksDay and
	// BooksHour, then the Cover meter checks and a positive gap sends LifestyleGap.
	void AdvanceTo(FMoney& Money, const FSetup& Setup, FMinute Minute, FSignals& OutSignals, FEvents& OutEvents);

	// Cash from the player's hands into the bank, now. It becomes clean money, but
	// every deposit counts against Cover, a day over the report limit is reported
	// (LargeCashReport), and splitting deposits to stay under it is flagged
	// (StructuringFlag).
	EResult DepositCash(FMoney& Money, const FSetup& Setup, FCents Amount, FSignals& OutSignals);

	// Cash paid to someone, now. Visible spending counts against Cover. Payments to a
	// seller who reports are added up with related ones (BigCashPurchase).
	EResult PayCash(FMoney& Money, const FSetup& Setup, const FCashPurchase& Purchase, FSignals& OutSignals);

	// Clean money spent from the bank. It is already explained, so it sends nothing.
	EResult PayFromBank(FMoney& Money, const FSetup& Setup, FCents Amount);

	// The cash machine: clean money out of the bank and into the player's hands, now. Cash is
	// what they hold (EconomySim::FEconomy::Cash). It's the way to pay somebody who only takes
	// cash, like the studio's landlord. Putting it back is a deposit like any other.
	EResult TakeOutCash(FMoney& Money, const FSetup& Setup, FCents Amount, FCents& Cash);

	// Takes over a front of this type, paid from the bank. OutFront is its index.
	EResult BuyFront(FMoney& Money, const FSetup& Setup, int Type, int& OutFront);

	// The same on its seller's terms: DownPayment now, then SellerSharePercent of what
	// each week leaves after tax, until the price is paid.
	EResult BuyFrontOnTerms(FMoney& Money, const FSetup& Setup, int Type, int& OutFront);

	// Extra clean money for the seller, from the bank. OutPaid is how much of it was owed.
	EResult PaySeller(FMoney& Money, const FSetup& Setup, int Front, FCents Amount, FCents& OutPaid);

	// The seller takes something off the price, such as for a machine you fixed yourself.
	EResult TakeOffPrice(FMoney& Money, const FSetup& Setup, int Front, FCents Amount);

	// What the code that runs the shop (Fronts/FrontModel.h) knows better than its type does:
	// how many machines ran over the week, -1 for all of them, and what its upgrades change.
	// Only machines that run count toward what the front could have sold.
	EResult SetShop(FMoney& Money, const FSetup& Setup, int Front, int WorkingMachines, float ExtraUncountedPoints, FCents ExtraWeeklyCosts);

	// Opening hours per week, 1 to 168. More hours, more it could sell, and each one
	// past the standard hours costs ExtraHourCost. New hours count from the next week,
	// or at once if the week has only just opened, so they can't be changed for the books.
	EResult SetOpenHours(FMoney& Money, const FSetup& Setup, int Front, int Hours);

	// Buys machines, paid from the bank, up to the type's MaxMachines.
	EResult BuyMachines(FMoney& Money, const FSetup& Setup, int Front, int Count);

	// Real customers paid this much (the residents' side of the game reports it).
	EResult RecordRealSales(FMoney& Money, const FSetup& Setup, int Front, FCents Amount);

	// Extra supplies for this week, paid from the bank, on top of what real
	// customers use (those are paid from the takings when the week closes). Each
	// dollar makes room for 100 / SupplyCostPercent dollars more of declared sales.
	// They're used up by the week's end.
	EResult BuySupplies(FMoney& Money, const FSetup& Setup, int Front, FCents Amount);

	// Puts cash through the till on top of real sales. Up to the front's Room it
	// blends in; beyond it the books won't add up when the week closes.
	EResult PutCashThroughTill(FMoney& Money, const FSetup& Setup, int Front, FCents Amount);

	// The front's believable takings this week and the room left under them.
	FFrontLimit FrontLimit(const FMoney& Money, const FSetup& Setup, int Front);

	// The Cover meter right now.
	FCoverMeter CoverMeter(const FMoney& Money, const FSetup& Setup);

	// Clock helpers. Day 1 starts at minute 0.
	int DayOf(FMinute Minute);
	FMinute StartOfDay(int Day);
	EWeekday WeekdayOf(const FRules& Rules, int Day);
}
