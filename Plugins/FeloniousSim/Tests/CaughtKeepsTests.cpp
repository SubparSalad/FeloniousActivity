// Automated tests for what getting caught takes and what was going on before it
// (CaughtKeeps.h and CustodyPast.h). They play the real tables of every system that is on
// main against each other: the jar, the stash, the bank, the regulars, the crew, the case
// file and the week on bail. Nothing may vanish without being written on the property
// sheet, and nobody may come home to an eviction they couldn't have stopped.
// Run them with: bash Tools/test-sim.sh

#include "CrewData.h"
#include "CustodyData.h"
#include "EconomyData.h"
#include "LaunderingData.h"
#include "SkillData.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Crew/CrewModel.h"
#include "Custody/CaughtKeeps.h"
#include "Custody/CustodyModel.h"
#include "Custody/CustodyPast.h"
#include "Economy/EconomyModel.h"
#include "Laundering/LaunderingModel.h"
#include "Progression/Carryover.h"
#include "Storage/StashModel.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

using namespace CustodySim;
using CaseSim::ECaught;
using SkillSim::EHolding;

namespace
{
	std::string Data()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const SimTest::FCustodyDataLoad& Custody2()
	{
		static const SimTest::FCustodyDataLoad Loaded = SimTest::LoadCustodyData(Data(), "Stage2");
		return Loaded;
	}
	const SkillSim::FCarryover& Carryover()
	{
		static std::vector<std::string> Problems;
		static const SkillSim::FCarryover Loaded = SimTest::LoadCarryover(Data(), Problems);
		return Loaded;
	}
	const SimTest::FEconomyData& Trade()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(Data(), "VersionOne", 3);
		return Loaded;
	}
	const SimTest::FCrewDataLoad& Workers()
	{
		static const SimTest::FCrewDataLoad Loaded = SimTest::LoadCrewData(Data(), "Update2");
		return Loaded;
	}

	constexpr FCents Dollars(int Amount) { return static_cast<FCents>(Amount) * 100; }
	constexpr CaseSim::FLink Me{ CaseSim::ELinkKind::Person, 1 };
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 10 };

	FMinute At(int Day, int Hour)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(Hour) * MinutesPerHour;
	}

	CraftSim::FBag BagOf(float Grams)
	{
		CraftSim::FBag Bag;
		Bag.TrueGrams = Grams;
		Bag.ShownGrams = Grams;
		Bag.TargetGrams = Grams;
		return Bag;
	}

	// Somebody with everything: $900 in the jar, six bags out, $2,000 and two bags under the
	// floor, $1,000 in the bank, eight people working for them and their regulars.
	struct FPlayer
	{
		EconomySim::FEconomy Economy;
		CashSim::FBricks JarBricks;
		std::vector<CraftSim::FBag> Bags;
		StashSim::FStash Stash;
		StashSim::FData StashData = SimTest::LoadStashData(Data(), "FullDemo").Data;
		LaunderingSim::FSetup MoneySetup = SimTest::LoadMoneyRules(Data(), "Standard").Setup;
		LaunderingSim::FMoney Money;
		CrewSim::FCrew Crew;
		CraftSim::FRandom Random;
		FHeard Heard;

		explicit FPlayer(int Day = 10, std::uint64_t Seed = 7) : Random(CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed)))
		{
			EconomySim::FEvents Start;
			Economy = EconomySim::NewEconomy(Trade().Setup, At(Day, 9), Seed, Start);
			Economy.Cash = Dollars(900);
			for (EconomySim::FRegular& Regular : Economy.Regulars)
			{
				Regular.bIntroduced = true;
			}
			Bags.assign(6, BagOf(3.5f));
			CraftSim::FCraftResult Work;
			Work.Finish = 0.9f;
			Work.OutputAmount = 1.f;
			EXPECT_TRUE(StashSim::Build(Stash, StashData, Work, At(Day, 9)) == StashSim::EResult::Done, "a stash under the floor");
			int Id = 0;
			FCents Jar = Dollars(2000);
			EXPECT_TRUE(StashSim::PutBag(Stash, StashData, BagOf(7.f), Id) == StashSim::EResult::Done && StashSim::PutBag(Stash, StashData, BagOf(7.f), Id) == StashSim::EResult::Done, "two bags in it");
			EXPECT_TRUE(StashSim::PutCash(Stash, StashData, Jar, Dollars(2000)) == StashSim::EResult::Done, "and $2,000");
			Money = LaunderingSim::NewMoney(MoneySetup, At(Day, 9));
			Money.Bank = Dollars(1000);
			Crew = CrewSim::NewCrew(Workers().Data, Seed, At(Day, 9));
			for (int Hired = 0; Hired < 8; ++Hired)
			{
				int Worker = 0;
				CrewSim::Hire(Crew, Workers().Data, Hired, 1, 77, Worker);
			}
		}

		FHoldings Has()
		{
			FHoldings All;
			All.Economy = &Economy;
			All.Setup = &Trade().Setup;
			All.JarBricks = &JarBricks;
			All.Bags = &Bags;
			All.Stash = &Stash;
			All.StashData = &StashData;
			All.Money = &Money;
			All.MoneySetup = &MoneySetup;
			All.Crew = &Crew;
			All.CrewData = &Workers().Data;
			return All;
		}
		// Only the room, the jar and the bags: the demo.
		FHoldings HasLittle()
		{
			FHoldings Little;
			Little.Economy = &Economy;
			Little.Setup = &Trade().Setup;
			Little.Bags = &Bags;
			return Little;
		}
		FCents AllMoney() const { return Economy.Cash + Stash.Cash + Money.Bank; }
		float AllGrams() const
		{
			float Grams = 0.f;
			for (const CraftSim::FBag& Bag : Bags) { Grams += Bag.TrueGrams; }
			for (const StashSim::FStoredBag& Bag : Stash.Bags) { Grams += Bag.Bag.TrueGrams; }
			return Grams;
		}
		int OnTheCrew() const { return CrewSim::CrewSize(Crew); }
		int Texting() const
		{
			const double Stops = static_cast<double>(Trade().Setup.Trust.Rules.StopsOrderingBelowTrust);
			return static_cast<int>(std::count_if(Economy.Regulars.begin(), Economy.Regulars.end(), [Stops](const EconomySim::FRegular& Regular) { return Regular.Trust >= Stops; }));
		}
	};

	CaseSim::FSearch Knock()
	{
		CaseSim::FSearch Search;
		Search.Place = Home;
		Search.bGrowFound = true;
		Search.bPackagingFound = true;
		return Search;
	}
}

SIM_TEST("The tables behind it all load, and the skills and the stash are out of reach")
{
	for (const std::vector<std::string>* Problems : { &Custody2().Problems, &Trade().Problems, &Workers().Problems })
	{
		EXPECT_TRUE(Problems->empty(), "a table doesn't load: " + (Problems->empty() ? std::string() : Problems->front()));
	}
	EXPECT_TRUE(SkillSim::ValidateCarryover(Carryover()).empty(), "DT_CaughtCarryover holds");
	EXPECT_TRUE(Trade().Setup.Trust.bEnabled && !Trade().Setup.Customers.empty(), "the demo has regulars from version 3");
	for (const ECaught Caught : { ECaught::Warning, ECaught::Raid, ECaught::Bail, ECaught::Jail })
	{
		EXPECT_NEAR(ShareLeft(Carryover(), EHolding::Skills, ECaught::None, Caught), 1.0, 1e-9, "a skill is never lost");
		EXPECT_NEAR(ShareLeft(Carryover(), EHolding::SecureStash, ECaught::None, Caught), 1.0, 1e-9, "or the stash");
	}
}

SIM_TEST("Losses stack: going inside after bail only takes what jail takes beyond bail")
{
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::Regulars, ECaught::None, ECaught::Raid), 0.80, 1e-6, "a raid scares off one in five");
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::Regulars, ECaught::None, ECaught::Bail), 0.70, 1e-6, "an arrest, three in ten");
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::Regulars, ECaught::Bail, ECaught::Jail), 50.0 / 70.0, 1e-6, "then a stay takes the rest of half");
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::DirtyCash, ECaught::None, ECaught::Bail), 0.0, 1e-9, "the arrest takes the cash");
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::DirtyCash, ECaught::Bail, ECaught::Jail), 1.0, 1e-9, "and what you earned honestly since is yours");
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::Regulars, ECaught::Jail, ECaught::Bail), 1.0, 1e-9, "nothing is ever given back or taken twice");
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::RoomsAndGear, ECaught::None, ECaught::Raid), 0.25, 1e-6, "the game reads the rooms the same way");
	EXPECT_NEAR(ShareLeft(Carryover(), EHolding::Contacts, ECaught::None, ECaught::None), 1.0, 1e-9, "nothing happened, nothing lost");
}

SIM_TEST("A search takes what it finds, and every gram and dollar of it is in the file")
{
	int FoundIt = 0;
	int FoundNew = 0;
	const int Searches = 400;
	for (int Seed = 1; Seed <= Searches; ++Seed)
	{
		FPlayer Player(10, static_cast<std::uint64_t>(Seed));
		const FCents Before = Player.AllMoney();
		const float Grams = Player.AllGrams();
		const int Crew = Player.OnTheCrew();
		CaseSim::FSearch Search = Knock();
		const FLost Lost = SearchHome(Player.Has(), Carryover(), Search, At(17, 9), Player.Random, Player.Heard);
		FoundIt += Lost.bFoundStash ? 1 : 0;
		// The same search with the same luck, the hour the boards went down.
		FPlayer Hurried(10, static_cast<std::uint64_t>(Seed));
		CaseSim::FSearch TooSoon = Knock();
		FoundNew += SearchHome(Hurried.Has(), Carryover(), TooSoon, At(10, 10), Hurried.Random, Hurried.Heard).bFoundStash ? 1 : 0;
		if (Player.Economy.Cash != 0 || !Player.Bags.empty() || Player.Money.Bank != Dollars(1000)
			|| Player.AllMoney() + Search.CashCents != Before || std::abs(Player.AllGrams() + Search.ProductGrams - Grams) > 0.001f
			|| (Lost.bFoundStash ? Lost.StashCash != Dollars(2000) || Lost.Bags != 8 : Lost.StashCash != 0 || Lost.Bags != 6 || Player.Stash.Cash != Dollars(2000)))
		{
			EXPECT_TRUE(false, "seed " + std::to_string(Seed) + ": the jar and the bags go, the stash only if it's found, and it all adds up");
			break;
		}
		if (Player.OnTheCrew() + Lost.Crew != Crew || static_cast<int>(Player.Heard.Economy.size()) != Lost.Regulars)
		{
			EXPECT_TRUE(false, "seed " + std::to_string(Seed) + ": everybody who left is counted, and every regular says so");
			break;
		}
		EXPECT_TRUE(Search.bGrowFound && Search.Place.Id == Home.Id, "what the game knew stays in the search");
	}
	EXPECT_TRUE(FoundIt > 0 && FoundIt < Searches / 2, "a good hiding place mostly works: found " + std::to_string(FoundIt) + " of 400");
	EXPECT_TRUE(FoundNew > FoundIt * 5 / 4, "and one that still smells of sawdust works less well: found " + std::to_string(FoundNew) + " of 400");
}

SIM_TEST("The regulars who leave are the ones who trust you least, and Mitch is never one of them")
{
	FPlayer Player;
	const int Undercover = Trade().CustomerIndex("Undercover");
	const int Lenny = Trade().CustomerIndex("Lenny");
	EXPECT_TRUE(Undercover >= 0 && Lenny >= 0, "both are in the demo");
	double Trust = 60.0;
	for (EconomySim::FRegular& Regular : Player.Economy.Regulars)
	{
		Regular.Trust = Trust--;
	}
	Player.Economy.Regulars[static_cast<size_t>(Lenny)].Trust = 95.0;
	const int Before = Player.Texting();
	const FLost Lost = TakeFor(Player.Has(), Carryover(), ECaught::None, ECaught::Jail, Player.Heard);
	EXPECT_TRUE(Lost.Regulars == Before - Player.Texting() && Lost.Regulars == (Before - 1) - static_cast<int>(std::llround((Before - 1) * 0.5)), "half of them");
	EXPECT_TRUE(Player.Economy.Regulars[static_cast<size_t>(Undercover)].Trust > 0.0, "a detective doesn't get scared off");
	EXPECT_TRUE(Player.Economy.Regulars[static_cast<size_t>(Lenny)].Trust > 90.0, "Lenny stays");
	bool bStayed = true;
	for (size_t Index = 0; Index < Player.Economy.Regulars.size(); ++Index)
	{
		// They were put in order of trust: once somebody goes, so does everybody after them.
		if (static_cast<int>(Index) != Undercover && static_cast<int>(Index) != Lenny)
		{
			const bool bStays = Player.Economy.Regulars[Index].Trust > 0.0;
			EXPECT_TRUE(bStayed || !bStays, "whoever trusts you more stays longer");
			bStayed = bStays;
		}
	}
	for (const EconomySim::FEvent& Event : Player.Heard.Economy)
	{
		EXPECT_TRUE(Event.Type == EconomySim::EEventType::StoppedTexting && Event.Line == EconomySim::ELine::StopsTexting && Event.Customer != Undercover && Event.Customer != Lenny, "each says so");
	}

	// Nobody who's gone texts again.
	EconomySim::FEvents Events;
	EconomySim::AdvanceTo(Player.Economy, Trade().Setup, At(24, 9), Events);
	for (const EconomySim::FEvent& Gone : Player.Heard.Economy)
	{
		const bool bTexted = std::any_of(Events.begin(), Events.end(), [&Gone](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::OrderTexted && Event.Customer == Gone.Customer; });
		EXPECT_TRUE(!bTexted, "they stopped texting");
	}
}

SIM_TEST("An arrest and then a stay take what the table says, and never the same thing twice")
{
	FPlayer Player;
	const FCents Before = Player.AllMoney();
	const FLost Arrest = TakeFor(Player.Has(), Carryover(), ECaught::None, ECaught::Bail, Player.Heard);
	EXPECT_TRUE(Arrest.JarCash == Dollars(900) && Arrest.Bags == 6 && Player.Economy.Cash == 0 && Player.Bags.empty(), "the jar and what was on you");
	EXPECT_NEAR(Arrest.Grams, 21.0, 1e-4, "21 g of it");
	EXPECT_TRUE(Arrest.CleanMoney == 0 && Arrest.StashCash == 0 && Player.Stash.Bags.size() == 2, "the bank and the stash are untouched");
	Player.Economy.Cash = Dollars(210); // three shifts at the car wash
	const FLost Stay = TakeFor(Player.Has(), Carryover(), ECaught::Bail, ECaught::Jail, Player.Heard);
	EXPECT_TRUE(Stay.JarCash == 0 && Player.Economy.Cash == Dollars(210), "day work isn't dirty cash");
	EXPECT_TRUE(Stay.CleanMoney == Dollars(100) && Player.Money.Bank == Dollars(900), "a tenth of the clean money goes on lawyers");
	EXPECT_TRUE(Player.AllMoney() + Arrest.JarCash + Stay.CleanMoney == Before + Dollars(210), "to the cent");
	const FLost Again = TakeFor(Player.Has(), Carryover(), ECaught::Jail, ECaught::Jail, Player.Heard);
	EXPECT_TRUE(Again.CleanMoney == 0 && Again.Regulars == 0 && Again.Crew == 0 && Again.JarCash == 0, "a longer stay of the same kind takes nothing more");
	const FLost Warned = TakeFor(Player.Has(), Carryover(), ECaught::None, ECaught::Warning, Player.Heard);
	EXPECT_TRUE(Warned.JarCash == 0 && Warned.Regulars == 0 && Player.Economy.Cash == Dollars(210), "let go with a warning: you keep everything");
}

SIM_TEST("The demo's player has no bank, no stash and no crew, and it works the same")
{
	FPlayer Player;
	CaseSim::FSearch Search = Knock();
	const FLost Lost = SearchHome(Player.HasLittle(), Carryover(), Search, At(17, 9), Player.Random, Player.Heard);
	EXPECT_TRUE(Lost.JarCash == Dollars(900) && Search.CashCents == Dollars(900) && Lost.Bags == 6 && !Lost.bFoundStash && Lost.Crew == 0, "the jar and the bags");
	EXPECT_TRUE(Player.Stash.Cash == Dollars(2000) && Player.Money.Bank == Dollars(1000), "nothing else is touched");
	Player.Economy.Cash = Dollars(50);
	EXPECT_TRUE(PurseOf(Player.HasLittle()) == Dollars(50), "the purse is the jar");
	LaunderingSim::FSignals Signals;
	EXPECT_TRUE(!PayFrom(Player.HasLittle(), Dollars(51), Signals) && PayFrom(Player.HasLittle(), Dollars(50), Signals) && Player.Economy.Cash == 0 && Signals.empty(), "and it can't go below nothing");

	// Before demo version 3 the regulars don't remember anything, so there's nobody to lose.
	const SimTest::FEconomyData First = SimTest::LoadEconomyData(Data(), "VersionOne", 1);
	EconomySim::FEvents Events;
	EconomySim::FEconomy Economy = EconomySim::NewEconomy(First.Setup, At(5, 9), 3, Events);
	FHoldings Bare;
	Bare.Economy = &Economy;
	Bare.Setup = &First.Setup;
	EXPECT_TRUE(TakeFor(Bare, Carryover(), ECaught::None, ECaught::Jail, Player.Heard).Regulars == 0, "nobody leaves");
	EXPECT_TRUE(PastOf(FKnown{}, Economy, First.Setup, nullptr).Speakers == 1, "and Lenny would still write you a letter");
}

SIM_TEST("The bondsman and the lawyer are paid from the jar, then the stash, then the bank, and big cash is reported")
{
	FPlayer Player;
	LaunderingSim::FSignals Signals;
	EXPECT_TRUE(PurseOf(Player.Has()) == Dollars(3900), "all of it counts");
	EXPECT_TRUE(!PayFrom(Player.Has(), Dollars(3901), Signals) && !PayFrom(Player.Has(), -1, Signals) && Player.AllMoney() == Dollars(3900), "too much changes nothing");
	EXPECT_TRUE(PayFrom(Player.Has(), Dollars(1500), Signals) && Player.Economy.Cash == 0 && Player.Stash.Cash == Dollars(1400) && Player.Money.Bank == Dollars(1000), "$900 from the jar and $600 from the floor");
	EXPECT_TRUE(Signals.empty(), "$1,500 in cash is nobody's business");
	EXPECT_TRUE(PayFrom(Player.Has(), Dollars(2000), Signals) && Player.Stash.Cash == 0 && Player.Money.Bank == Dollars(400), "then the bank");
	PutBack(Player.Has(), Dollars(300));
	EXPECT_TRUE(Player.Economy.Cash == Dollars(300), "what comes back goes in the jar");
	Player.Economy.Cash = Dollars(12000);
	EXPECT_TRUE(PayFrom(Player.Has(), Dollars(11000), Signals) && !Signals.empty(), "$11,000 in cash is a report");
}

SIM_TEST("What was true before the arrest helps after it")
{
	FPlayer Player;
	EconomySim::FEconomy& Economy = Player.Economy;
	const EconomySim::FSetup& Setup = Trade().Setup;
	const auto Regular = [&](const char* Name) -> EconomySim::FRegular& { return Economy.Regulars[static_cast<size_t>(Trade().CustomerIndex(Name))]; };
	const auto Trust = [&](const char* Name, float Above) { Regular(Name).Trust = std::clamp(static_cast<double>(Setup.Customers[static_cast<size_t>(Trade().CustomerIndex(Name))].StartingTrust + Above), 0.0, 100.0); };
	FKnown Known;
	Known.bHelps[static_cast<int>(EHelp::DoreenFriendly)] = true;
	FPast Past = PastOf(Known, Economy, Setup, &Player.Money);
	EXPECT_TRUE(Past.bHelps[static_cast<int>(EHelp::DoreenFriendly)] && !Past.bHelps[static_cast<int>(EHelp::CustomerOwes)] && !Past.bHelps[static_cast<int>(EHelp::PipeBurst)], "the story's flags come through");
	EXPECT_TRUE(Past.Ties == 1 && Past.Speakers == 1, "the rent's on time, and Lenny would write a letter");

	Trust("Kai", 100.f);
	Trust("Undercover", 100.f);
	Regular("Nadia").Owed = Dollars(40);
	Player.Money.Salary.push_back({ At(9, 9), Dollars(300) });
	Past = PastOf(Known, Economy, Setup, &Player.Money);
	EXPECT_TRUE(Past.Ties == 3, "a loyal regular and a job on the books as well");
	EXPECT_TRUE(Past.Speakers == 2, "Lenny and Kai. Not the detective");
	EXPECT_TRUE(Past.bHelps[static_cast<int>(EHelp::CustomerOwes)], "Nadia owes you, and it shows");

	Trust("Lenny", 100.f);
	EXPECT_TRUE(PastOf(Known, Economy, Setup, &Player.Money).Speakers == 2, "a loyal Lenny isn't two people");
	Trust("Lenny", -100.f);
	EXPECT_TRUE(PastOf(Known, Economy, Setup, &Player.Money).Speakers == 1, "but you can lose even him");
	Economy.Bills[0].DaysLate = 1;
	EXPECT_TRUE(PastOf(Known, Economy, Setup, nullptr).Ties == 1, "late rent and no bank: only Kai is left");
	Regular("Kai").bIntroduced = false;
	EXPECT_TRUE(PastOf(Known, Economy, Setup, nullptr).Ties == 0, "and nobody you haven't met");
}

SIM_TEST("Coming home after a stay: one week's rent, three days to earn it, and nobody gets evicted")
{
	const FData& Rules = Custody2().Data;
	for (const int Days : { 1, 7, 28, 90 })
	{
		FPlayer Player;
		EconomySim::FEconomy& Economy = Player.Economy;
		EconomySim::FEvents Events;
		Economy.Cash = 0;
		const int HomeDay = 10 + Days;
		WhileAway(Player.Has(), Rules, HomeDay);
		EconomySim::AdvanceTo(Economy, Trade().Setup, At(HomeDay, 9), Events);
		const std::string Stay = std::to_string(Days) + " days: ";
		EXPECT_TRUE(!Economy.bEvicted && Economy.Bills[0].DaysLate == 0, Stay + "the rent isn't late");
		EXPECT_TRUE(std::none_of(Events.begin(), Events.end(), [HomeDay](const EconomySim::FEvent& Event)
			{ return Event.Type == EconomySim::EEventType::OrderTexted && Event.Minute < At(HomeDay, 0); }), Stay + "nobody texts an empty room");

		// Two shifts a day at the car wash until the grace runs out.
		for (int Day = HomeDay; Day <= LastDayOfGrace(Rules, HomeDay); ++Day)
		{
			EconomySim::AdvanceTo(Economy, Trade().Setup, At(Day, 20), Events);
			Economy.Cash += 2 * Rules.Work[Custody2().Work("OddJob")].Pays;
		}
		EconomySim::AdvanceTo(Economy, Trade().Setup, At(HomeDay + 5, 9), Events);
		const auto Paid = std::count_if(Events.begin(), Events.end(), [](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::BillPaid; });
		EXPECT_TRUE(Paid == 1 && Economy.Cash > 0 && Economy.Bills[0].DaysLate == 0, Stay + "one week's rent out of day work, and something over");
		FCustody Custody;
		EXPECT_TRUE(HearOfRent(Custody, Events) && !HearOfRent(Custody, {}), Stay + "the judge would hear about it");
	}

	FPlayer Called;
	EconomySim::FBillState& Rent = Called.Economy.Bills[0];
	Rent.NextDueDay = 11;
	FCustody Custody;
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 0 && Rent.NextDueDay == 11, "nobody was called");
	Custody.Docket.Call = Custody2().Call("Mom");
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 0 && Rent.NextDueDay == 11, "Mom can't do anything about the rent");
	Custody.Docket.Call = Custody2().Call("Pruitt");
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 4 && Rent.NextDueDay == 15, "Mr. Pruitt can: four days");
	Rent.NextDueDay = 8;
	Rent.DaysLate = 2;
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 4 && Rent.NextDueDay == 14 && Rent.DaysLate == 0, "from today, when it's already late");
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 9) == 0, "and there's no bill number 9");

	FPlayer Off;
	const int Due = Off.Economy.Bills[0].NextDueDay;
	WhileAway(Off.Has(), FData{}, 40);
	EXPECT_TRUE(Off.Economy.Bills[0].NextDueDay == Due, "a stage without the custody code changes nothing");
}

namespace
{
	// The regulars of the demo, with the full game's landlord: three nights late is late, four is out.
	const EconomySim::FSetup& FullTrade()
	{
		static const EconomySim::FSetup Setup = []
		{
			EconomySim::FSetup Full = Trade().Setup;
			Full.Rules.EvictionDaysLate = SimTest::LoadEconomyData(Data(), "FullGame", 3).Setup.Rules.EvictionDaysLate;
			return Full;
		}();
		return Setup;
	}
	const CaseSim::FData& CaseRules()
	{
		static const CaseSim::FData Loaded = SimTest::LoadCaseData(Data(), "Stage2").Data;
		return Loaded;
	}

	// One player and every system there is, from the first undercover buy to the end of the
	// sentence. The game does this with components; the order of the calls is the same.
	struct FStory
	{
		FPlayer Player;
		const FData& Rules;
		CaseSim::FCase Case;
		FCustody Custody;
		FHelpers Helpers;
		FEvents Events;                     // everything the custody code said
		EconomySim::FEvents Trade;
		LaunderingSim::FSignals Signals;
		LaunderingSim::FEvents BankEvents;
		LaunderingSim::FSignals BankSignals;
		size_t Read = 0;
		FCents Ledger = 0;                  // what the player should have, counted separately
		bool bWrong = false;

		explicit FStory(std::uint64_t Seed, const FData& InRules)
			: Player(10, Seed), Rules(InRules), Case(CaseSim::NewCase(CaseRules(), Seed, Me, Home, At(10, 9))), Custody(NewCustody(Seed, At(10, 9)))
		{
			EconomySim::FEvents Start;
			Player.Economy = EconomySim::NewEconomy(FullTrade(), At(10, 9), Seed, Start);
			Player.Economy.Cash = Dollars(900);
			for (EconomySim::FRegular& Regular : Player.Economy.Regulars)
			{
				Regular.bIntroduced = true;
			}
			Ledger = Player.AllMoney();
		}

		FHoldings Has()
		{
			FHoldings All = Player.Has();
			All.Setup = &FullTrade();
			return All;
		}
		FFile File() { return FFile{ Case, CaseRules() }; }

		// One call into the custody code: the purse goes in, what's left is settled, and what it
		// takes is taken.
		template <typename TCall>
		auto Do(TCall&& Call)
		{
			const FCents Before = PurseOf(Has());
			FCents Purse = Before;
			const auto Result = Call(Purse);
			Settle(Has(), Purse, Signals);
			bWrong = bWrong || Purse < 0 || PurseOf(Has()) != Purse;
			Ledger += Purse - Before;
			for (; Read < Events.size(); ++Read)
			{
				const FEvent Event = Events[Read];
				if (Event.Type == EEventType::Takes)
				{
					Count(TakeFor(Has(), Carryover(), Event.From, Event.To, Player.Heard));
				}
				else if (Event.Type == EEventType::WentInside)
				{
					const int HomeDay = Custody.Phase == EPhase::InsideCounty ? CaseSim::DayOf(Custody.InsideUntil) : Custody.Docket.CourtDay;
					WhileAway(Has(), Rules, HomeDay);
				}
			}
			return Result;
		}
		void Count(const FLost& Lost) { Ledger -= Lost.JarCash + Lost.StashCash + Lost.CleanMoney; }

		// One hour of everything.
		void Hour()
		{
			const FMinute Next = (Custody.Minute / MinutesPerHour + 1) * MinutesPerHour;
			const size_t From = Trade.size();
			EconomySim::AdvanceTo(Player.Economy, FullTrade(), Next, Trade);
			LaunderingSim::AdvanceTo(Player.Money, Player.MoneySetup, Next, BankSignals, BankEvents);
			for (size_t Index = From; Index < Trade.size(); ++Index)
			{
				if (Trade[Index].Type == EconomySim::EEventType::BillPaid)
				{
					Ledger -= Trade[Index].Amount;
					RentWasPaid(Custody);
				}
			}
			Do([&](FCents& Purse) { AdvanceTo(Custody, File(), Rules, Next, Purse, Events); return true; });
			const CaseSim::FHourReport Report = CaseSim::AdvanceGameHour(Case, CaseRules());
			if (Report.bServeWarrant)
			{
				Raid();
			}
		}

		// The police at the door: the search, the arrest, the booking.
		void Raid()
		{
			CaseSim::FSearch Search = Knock();
			Count(SearchHome(Has(), Carryover(), Search, Custody.Minute, Player.Random, Player.Heard));
			CaseSim::ResolveSearch(Case, CaseRules(), Search);
			Arrest();
		}
		EResult Arrest()
		{
			const CaseSim::FArrestReport Report = CaseSim::Arrest(Case, CaseRules());
			const FPast Past = PastOf(FKnown{}, Player.Economy, FullTrade(), &Player.Money);
			return Do([&](FCents&) { return Book(Custody, File(), Rules, Report, Past, Events); });
		}

		void Buy() { CaseSim::RecordUndercoverBuy(Case, CaseRules(), 3.5f, 4200, Home); }
		// Four sales to the detective and a smell in the hallway: enough to arrest somebody.
		void SellToTheDetective()
		{
			for (int Sale = 0; Sale < 4; ++Sale)
			{
				Buy();
			}
			CaseSim::RecordEvidence(Case, CaseRules(), CaseSim::EEvidence::SmellComplaint, 1.f, Home, CaseSim::EBasis::Report, 0);
			CaseSim::RecordEvidence(Case, CaseRules(), CaseSim::EEvidence::NeighborTip, 1.f, Home, CaseSim::EBasis::Report, 0);
		}
		// The same and a grow in plain view: the warrant comes by itself.
		void GetCaught()
		{
			SellToTheDetective();
			CaseSim::RecordEvidence(Case, CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
			for (int Hours = 0; Hours < 40 * HoursPerDay && Custody.Phase == EPhase::Free; ++Hours)
			{
				Hour();
			}
		}
		EResult Choose(const char* Route)
		{
			return Do([&](FCents& Purse) { return ChooseRoute(Custody, File(), Rules, Custody2().Route(Route), Helpers, Purse, Events); });
		}
		EResult Work(const char* Row)
		{
			return Do([&](FCents& Purse) { return DoWork(Custody, Rules, Custody2().Work(Row), Purse); });
		}
		bool AddsUp() const { return !bWrong && Player.AllMoney() == Ledger; }
		int Count(EEventType Type) const
		{
			return static_cast<int>(std::count_if(Events.begin(), Events.end(), [Type](const FEvent& Event) { return Event.Type == Type; }));
		}
	};
}

SIM_TEST("A whole arrest: the case, the warrant, the search, the booking, the week, the court and the way home")
{
	EXPECT_TRUE(FullTrade().Rules.EvictionDaysLate == 3, "the full game gives you three nights");
	FStory Story(11, Custody2().Data);
	Story.GetCaught();
	EXPECT_TRUE(Story.Custody.Phase == EPhase::Booked && Story.Count(EEventType::Takes) == 1, "the detective built the case and served the warrant by themselves");
	EXPECT_TRUE(Story.Player.Economy.Cash == 0 && Story.Player.Bags.empty() && Story.AddsUp(), "the jar and the bags are on a property sheet, and it adds up");
	const CaseSim::FCourtFile File = CaseSim::CourtFile(Story.Case, CaseRules(), Story.Custody.Docket.CaseNumber);
	EXPECT_TRUE(File.bInFile[static_cast<int>(CaseSim::EEvidence::UndercoverBuy)] && File.bInFile[static_cast<int>(CaseSim::EEvidence::ProductSeized)]
		&& File.bInFile[static_cast<int>(CaseSim::EEvidence::GrowSeized)], "the file holds the buys and what the search found");
	EXPECT_TRUE(Story.Choose("Supervised") == EResult::Done && Story.Custody.Phase == EPhase::OnBail, "out for nothing");
	const int First = Story.Custody.Terms.FirstDay;
	while (Story.Custody.Phase == EPhase::OnBail && CaseSim::DayOf(Story.Custody.Minute) < First + 7)
	{
		if (CaseSim::HourOfDay(Story.Custody.Minute) == 12)
		{
			while (Story.Work("OddJob") == EResult::Done)
			{
			}
			for (int Duty = 0; Duty < RuleCount; ++Duty)
			{
				KeepDuty(Story.Custody, Story.Rules, static_cast<ERule>(Duty));
			}
		}
		AnswerBondCall(Story.Custody);
		Story.Hour();
	}
	Story.Do([&](FCents& Purse) { AdvanceTo(Story.Custody, Story.File(), Story.Rules, At(Story.Custody.Docket.CourtDay, 9), Purse, Story.Events); return true; });
	EXPECT_TRUE(Story.Do([&](FCents& Purse) { return ArriveAtCourt(Story.Custody, Story.File(), Story.Rules, Purse, Story.Events); }) == EResult::Done, "you showed up");
	EXPECT_TRUE(Story.Custody.Phase == EPhase::InCourt && Story.AddsUp(), "in court, and the money adds up");
	Story.Do([&](FCents& Purse) { return PleadGuilty(Story.Custody, Story.File(), Story.Rules, Purse, Story.Events); });
	EXPECT_TRUE(Story.Count(EEventType::Sentenced) == 1 && Story.Custody.Convictions == 1, "sentenced");
	for (int Hours = 0; Hours < 120 * HoursPerDay && Story.Custody.Phase != EPhase::Free; ++Hours)
	{
		Story.Hour();
	}
	EXPECT_TRUE(Story.Custody.Phase == EPhase::Free && Story.AddsUp(), "it ends, and every cent is where it should be");
	EXPECT_TRUE(CaseSim::CourtFile(Story.Case, CaseRules(), Story.Custody.Docket.CaseNumber).Split.Total <= 0.f, "the case is out of the file");
}

SIM_TEST("Arrested with nothing, on any day of the rent week, honest work keeps the room and pays for a new start")
{
	const FCents NewStart = Dollars(98); // docs/after-the-arrest.md section 6: a pot, a lamp, a seed and soil
	for (int DaysToRent = 0; DaysToRent < 7; ++DaysToRent)
	{
		FStory Story(static_cast<std::uint64_t>(DaysToRent) + 1, Custody2().Data);
		Story.Player.Economy.Cash = 0;
		Story.Player.Stash.Cash = 0;
		Story.Player.Money.Bank = 0;
		Story.Ledger = 0;
		Story.SellToTheDetective();
		while (Story.Custody.Minute < At(10, 21))
		{
			Story.Hour();
		}
		Story.Player.Economy.Bills[0].NextDueDay = 10 + DaysToRent;
		const std::string When = "arrested " + std::to_string(DaysToRent) + " days before rent: ";
		EXPECT_TRUE(Story.Arrest() == EResult::Done && Story.Choose("Supervised") == EResult::Done, When + "out for nothing");
		while (Story.Custody.Phase == EPhase::OnBail && CaseSim::DayOf(Story.Custody.Minute) < Story.Custody.Terms.FirstDay + 7)
		{
			if (CaseSim::HourOfDay(Story.Custody.Minute) == 14)
			{
				while (Story.Work("OddJob") == EResult::Done)
				{
				}
			}
			Story.Hour();
		}
		EXPECT_TRUE(!Story.Player.Economy.bEvicted, When + "still has a room");
		EXPECT_TRUE(Story.Player.Economy.Bills[0].DaysLate == 0 && Story.Player.Economy.Cash >= NewStart && Story.AddsUp(), When + "the rent is paid, and there's enough for a seedling");
	}
}

SIM_TEST("2,000 players get caught with every system running: the money adds up and nobody gets stuck")
{
	CraftSim::FRandom Random = CraftSim::SeededRandom(2026);
	const auto Pick = [&Random](int Count) { return static_cast<int>(CraftSim::NextUnit(Random) * static_cast<float>(Count)); };
	int Walked = 0, Homes = 0, Inside = 0, Bonds = 0, Fined = 0, LateAfterStay = 0;
	for (std::uint64_t Seed = 1; Seed <= 2000; ++Seed)
	{
		FStory Story(Seed, Custody2().Data);
		Story.Player.Money.Bank = Dollars(Pick(12000));
		Story.Player.Economy.Cash = Dollars(Pick(3000));
		Story.Ledger = Story.Player.AllMoney();
		if (Pick(2) == 0)
		{
			Story.GetCaught();
		}
		else
		{
			Story.SellToTheDetective();
			Story.Arrest(); // in the street: nobody searches the room
		}
		const std::string Who = "seed " + std::to_string(Seed) + ": ";
		if (Story.Custody.Phase != EPhase::Booked)
		{
			// Now and then the paperwork is so bad that nobody can be charged.
			EXPECT_TRUE(Story.Count(EEventType::Takes) == 0 && Story.AddsUp(), Who + "walks, short of what the search took and nothing more");
			++Walked;
			continue;
		}
		bool bWentInside = false, bBond = false, bFined = false;
		int Hours = 0;
		for (; Hours < 200 * HoursPerDay && Story.Custody.Phase != EPhase::Free; ++Hours)
		{
			switch (Story.Custody.Phase)
			{
			case EPhase::Booked:
				Story.Do([&](FCents& Purse) { return ChooseRoute(Story.Custody, Story.File(), Story.Rules, Pick(Story.Rules.RouteCount), Story.Helpers, Purse, Story.Events); });
				break;
			case EPhase::OnBail:
				if (Pick(6) == 0)
				{
					Story.Do([&](FCents& Purse) { return DoWork(Story.Custody, Story.Rules, Pick(Story.Rules.WorkCount), Purse); });
				}
				if (Pick(12) == 0)
				{
					Story.Do([&](FCents& Purse) { return WorkSpot(Story.Custody, Story.File(), Story.Rules, static_cast<CaseSim::EEvidence>(Pick(CaseSim::EvidenceCount)), Purse); });
				}
				if (Pick(4) != 0)
				{
					KeepDuty(Story.Custody, Story.Rules, static_cast<ERule>(Pick(RuleCount)));
					AnswerBondCall(Story.Custody);
				}
				if (Pick(24) == 0)
				{
					Story.Do([&](FCents& Purse) { return PayBond(Story.Custody, Purse); });
				}
				if (Pick(400) == 0)
				{
					Story.Buy();
					Story.Arrest();
				}
				if (Pick(3) != 0)
				{
					Story.Do([&](FCents& Purse) { return ArriveAtCourt(Story.Custody, Story.File(), Story.Rules, Purse, Story.Events); });
				}
				break;
			case EPhase::InCourt:
				Story.Do([&](FCents& Purse)
				{
					switch (Pick(3))
					{
					case 0: return TakeDeal(Story.Custody, Story.File(), Story.Rules, static_cast<EDeal>(Pick(DealCount)), Purse, Story.Events);
					case 1: return PleadGuilty(Story.Custody, Story.File(), Story.Rules, Purse, Story.Events);
					default: return ProveIt(Story.Custody, Story.File(), Story.Rules, Purse, Story.Events);
					}
				});
				break;
			default:
				break;
			}
			bWentInside = bWentInside || Story.Custody.Phase == EPhase::InsideCounty || Story.Custody.Phase == EPhase::WaitingInside;
			bBond = bBond || Story.Custody.Docket.Route == Custody2().Route("Bondsman");
			bFined = bFined || Story.Custody.FineOwed > 0;
			Story.Hour();
			if (!Story.AddsUp())
			{
				break;
			}
		}
		Homes += Story.Custody.Phase == EPhase::Free ? 1 : 0;
		Inside += bWentInside ? 1 : 0;
		Bonds += bBond ? 1 : 0;
		Fined += bFined ? 1 : 0;
		if (Story.Count(EEventType::Sentenced) > 0 && Story.Custody.Phase == EPhase::Free && Story.Custody.DayWorkUntil >= CaseSim::DayOf(Story.Custody.Minute))
		{
			LateAfterStay += Story.Player.Economy.Bills[0].DaysLate > 0 && !Story.Player.Economy.bEvicted ? 1 : 0;
		}
		if (!Story.AddsUp() || Story.Custody.Phase != EPhase::Free)
		{
			EXPECT_TRUE(Story.AddsUp(), Who + "has " + std::to_string(Story.Player.AllMoney()) + " cents and should have " + std::to_string(Story.Ledger));
			EXPECT_TRUE(Story.Custody.Phase == EPhase::Free, Who + "is still in it after 200 days");
			break;
		}
	}
	EXPECT_TRUE(Homes + Walked == 2000 && Walked < 20, "everybody gets to the end of it, and hardly anybody just walks: " + std::to_string(Walked));
	EXPECT_TRUE(Inside > 200 && Bonds > 100 && Fined > 20, "and between them they saw it all: " + std::to_string(Inside) + " inside, " + std::to_string(Bonds) + " with a bondsman, " + std::to_string(Fined) + " fined");
	EXPECT_TRUE(LateAfterStay == 0, "nobody comes home to late rent: " + std::to_string(LateAfterStay));
}

SIM_TEST("Before its stage, all of it together changes nothing")
{
	const FData Off = SimTest::LoadCustodyData(Data(), "None").Data;
	EXPECT_TRUE(!Off.Rules.bEnabled, "no row, no custody code");
	FStory Story(3, Off);
	FStory Plain(3, Off);
	const CaseSim::FArrestReport Report = [&Story]
	{
		Story.SellToTheDetective();
		return CaseSim::Arrest(Story.Case, CaseRules());
	}();
	EXPECT_TRUE(Report.bHeld, "an arrest");
	EXPECT_TRUE(Book(Story.Custody, Story.File(), Story.Rules, Report, FPast{}, Story.Events) == EResult::Off && Story.Events.empty(), "nobody books it");
	WhileAway(Story.Has(), Story.Rules, 30);
	EXPECT_TRUE(Story.Player.AllMoney() == Plain.Player.AllMoney() && Story.Player.Bags.size() == Plain.Player.Bags.size()
		&& Story.Player.Economy.Bills[0].NextDueDay == Plain.Player.Economy.Bills[0].NextDueDay, "nothing moves");
}
