// Automated tests for what getting caught takes and what was going on before it
// (CaughtKeeps.h and CustodyPast.h). They play the real tables of every system that is on
// main against each other: the jar, the stash, the bank, the regulars, the crew, the case
// file and the week on bail. Nothing may vanish without being written on the property
// sheet, and nobody may come home to an eviction they couldn't have stopped.
// Run them with: bash Tools/test-sim.sh

#include "FrontRun.h"
#include "CrewData.h"
#include "CustodyData.h"
#include "EconomyData.h"
#include "LaunderingData.h"
#include "PropertyData.h"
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
#include "Property/PropertyModel.h"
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
				CrewSim::Hire(Crew, Workers().Data, Hired, 1, 77, CrewSim::PayToStart(Workers().Data, Hired), Worker);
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
			const int Today = CaseSim::DayOf(Economy.Minute);
			return static_cast<int>(std::count_if(Economy.Regulars.begin(), Economy.Regulars.end(), [Stops, Today](const EconomySim::FRegular& Regular) { return Regular.Trust >= Stops && Regular.WellDay <= Today; }));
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
		const FLost Lost = SearchHome(Player.Has(), Custody2().Data, Carryover(), Search, At(17, 9), Player.Random, Player.Heard);
		FoundIt += Lost.bFoundStash ? 1 : 0;
		// The same search with the same luck, the hour the boards went down.
		FPlayer Hurried(10, static_cast<std::uint64_t>(Seed));
		CaseSim::FSearch TooSoon = Knock();
		FoundNew += SearchHome(Hurried.Has(), Custody2().Data, Carryover(), TooSoon, At(10, 10), Hurried.Random, Hurried.Heard).bFoundStash ? 1 : 0;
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
	const int Today = CaseSim::DayOf(Player.Economy.Minute);
	const FLost Lost = TakeFor(Player.Has(), Custody2().Data, Carryover(), ECaught::None, ECaught::Jail, Player.Heard);
	EXPECT_TRUE(Lost.Regulars == Before - Player.Texting() && Lost.Regulars == (Before - 1) - static_cast<int>(std::llround((Before - 1) * 0.5)), "half of them");
	EXPECT_TRUE(Player.Economy.Regulars[static_cast<size_t>(Undercover)].Trust > 0.0, "a detective doesn't get scared off");
	EXPECT_TRUE(Player.Economy.Regulars[static_cast<size_t>(Lenny)].Trust > 90.0, "Lenny stays");
	bool bStayed = true;
	for (size_t Index = 0; Index < Player.Economy.Regulars.size(); ++Index)
	{
		// They were put in order of trust: once somebody goes, so does everybody after them.
		if (static_cast<int>(Index) != Undercover && static_cast<int>(Index) != Lenny)
		{
			const bool bStays = Player.Economy.Regulars[Index].WellDay <= Today;
			EXPECT_TRUE(bStayed || !bStays, "whoever trusts you more stays longer");
			bStayed = bStays;
		}
	}
	for (const EconomySim::FEvent& Event : Player.Heard.Economy)
	{
		EXPECT_TRUE(Event.Type == EconomySim::EEventType::StoppedTexting && Event.Line == EconomySim::ELine::StopsTexting && Event.Customer != Undercover && Event.Customer != Lenny, "each says so");
	}

	// Then they come back, one a week, the ones who trusted you most first.
	Player.Economy.Cash = Dollars(5000); // for the rent in the meantime
	EconomySim::FEvents Events;
	EconomySim::AdvanceTo(Player.Economy, Trade().Setup, At(Today + 7 * (Lost.Regulars + 8), 9), Events);
	for (size_t Which = 0; Which < Player.Heard.Economy.size(); ++Which)
	{
		const int Gone = Player.Heard.Economy[Which].Customer;
		const auto Text = std::find_if(Events.begin(), Events.end(), [Gone](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::OrderTexted && Event.Customer == Gone; });
		const int Back = Today + 7 * (static_cast<int>(Which) + 1);
		EXPECT_TRUE(Player.Economy.Regulars[static_cast<size_t>(Gone)].WellDay == Back && Text != Events.end() && CaseSim::DayOf(Text->Minute) >= Back, "gone for as many weeks as there were people ahead of them");
	}

	// A table with 0 means never.
	FPlayer Lonely;
	FData Never = Custody2().Data;
	Never.Rules.RegularBackDays = 0;
	const int Had = Lonely.Texting();
	const int Left = Had - TakeFor(Lonely.Has(), Never, Carryover(), ECaught::None, ECaught::Jail, Lonely.Heard).Regulars;
	EconomySim::AdvanceTo(Lonely.Economy, Trade().Setup, At(200, 9), Events);
	EXPECT_TRUE(Left < Had && Lonely.Texting() == Left, "nobody comes back");
}

SIM_TEST("A regular who already buys from a rival crew isn't scared off a second time")
{
	FPlayer Player;
	const int Undercover = Trade().CustomerIndex("Undercover");
	double Trust = 60.0;
	std::vector<int> Named;
	for (size_t Index = 0; Index < Player.Economy.Regulars.size(); ++Index)
	{
		Player.Economy.Regulars[Index].Trust = Trust--;
		if (static_cast<int>(Index) != Undercover)
		{
			Named.push_back(static_cast<int>(Index));
		}
	}
	const std::vector<int> Away = { Named.front(), Named.back() }; // one who trusts you a lot, and the first who'd leave
	for (const int Customer : Away)
	{
		EXPECT_TRUE(EconomySim::SetElsewhere(Player.Economy, Trade().Setup, Customer, true), "the crew has them");
	}
	const int Yours = static_cast<int>(Named.size() - Away.size());
	const FLost Lost = TakeFor(Player.Has(), Custody2().Data, Carryover(), ECaught::None, ECaught::Jail, Player.Heard);
	EXPECT_TRUE(Lost.Regulars == Yours - static_cast<int>(std::llround(Yours * 0.5)), "half of the ones who still text you");
	for (const int Customer : Away)
	{
		const EconomySim::FRegular& Regular = Player.Economy.Regulars[static_cast<size_t>(Customer)];
		EXPECT_TRUE(Regular.bElsewhere && Regular.WellDay == 0 && Regular.Trust == 60.0 - Customer, "nothing changes for somebody who had already gone");
		EXPECT_TRUE(std::none_of(Player.Heard.Economy.begin(), Player.Heard.Economy.end(), [Customer](const EconomySim::FEvent& Event) { return Event.Customer == Customer; }), "and they don't say goodbye");
	}
}

SIM_TEST("An arrest and then a stay take what the table says, and never the same thing twice")
{
	FPlayer Player;
	const FCents Before = Player.AllMoney();
	const FLost Arrest = TakeFor(Player.Has(), Custody2().Data, Carryover(), ECaught::None, ECaught::Bail, Player.Heard);
	EXPECT_TRUE(Arrest.JarCash == Dollars(900) && Arrest.Bags == 6 && Player.Economy.Cash == 0 && Player.Bags.empty(), "the jar and what was on you");
	EXPECT_NEAR(Arrest.Grams, 21.0, 1e-4, "21 g of it");
	EXPECT_TRUE(Arrest.CleanMoney == 0 && Arrest.StashCash == 0 && Player.Stash.Bags.size() == 2, "the bank and the stash are untouched");
	Player.Economy.Cash = Dollars(210); // earned since, two shifts and two eighths
	const FLost Stay = TakeFor(Player.Has(), Custody2().Data, Carryover(), ECaught::Bail, ECaught::Jail, Player.Heard);
	EXPECT_TRUE(Stay.JarCash == 0 && Player.Economy.Cash == Dollars(210), "day work isn't dirty cash");
	EXPECT_TRUE(Stay.CleanMoney == Dollars(100) && Player.Money.Bank == Dollars(900), "a tenth of the clean money goes on lawyers");
	EXPECT_TRUE(Player.AllMoney() + Arrest.JarCash + Stay.CleanMoney == Before + Dollars(210), "to the cent");
	const FLost Again = TakeFor(Player.Has(), Custody2().Data, Carryover(), ECaught::Jail, ECaught::Jail, Player.Heard);
	EXPECT_TRUE(Again.CleanMoney == 0 && Again.Regulars == 0 && Again.Crew == 0 && Again.JarCash == 0, "a longer stay of the same kind takes nothing more");
	const FLost Warned = TakeFor(Player.Has(), Custody2().Data, Carryover(), ECaught::None, ECaught::Warning, Player.Heard);
	EXPECT_TRUE(Warned.JarCash == 0 && Warned.Regulars == 0 && Player.Economy.Cash == Dollars(210), "let go with a warning: you keep everything");
}

SIM_TEST("The demo's player has no bank, no stash and no crew, and it works the same")
{
	FPlayer Player;
	CaseSim::FSearch Search = Knock();
	const FLost Lost = SearchHome(Player.HasLittle(), Custody2().Data, Carryover(), Search, At(17, 9), Player.Random, Player.Heard);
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
	EXPECT_TRUE(TakeFor(Bare, Custody2().Data, Carryover(), ECaught::None, ECaught::Jail, Player.Heard).Regulars == 0, "nobody leaves");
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
	const auto Owes = [&](const char* Talked) { Known.Talked = Trade().CustomerIndex(Talked); return PastOf(Known, Economy, Setup, nullptr).bHelps[static_cast<int>(EHelp::CustomerOwes)]; };
	EXPECT_TRUE(!Past.bHelps[static_cast<int>(EHelp::CustomerOwes)] && Owes("Nadia") && !Owes("Kai"), "Nadia owes you, which only helps if it was Nadia who talked");
	Known.bHelps[static_cast<int>(EHelp::CustomerOwes)] = true;
	EXPECT_TRUE(Owes("Lenny") && !Owes("Kai"), "and what the story fronted Lenny only if it was Lenny");
	Known.Talked = -1;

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
		WhileAway(Player.Has(), FCustody{}, Rules, HomeDay, 0);
		EconomySim::AdvanceTo(Economy, Trade().Setup, At(HomeDay, 9), Events);
		const std::string Stay = std::to_string(Days) + " days: ";
		EXPECT_TRUE(!Economy.bEvicted && Economy.Bills[0].DaysLate == 0, Stay + "the rent isn't late");
		EXPECT_TRUE(std::none_of(Events.begin(), Events.end(), [HomeDay](const EconomySim::FEvent& Event)
			{ return Event.Type == EconomySim::EEventType::OrderTexted && Event.Minute < At(HomeDay, 0); }), Stay + "nobody texts an empty room");

		// A week's day work and one eighth sold, before the grace runs out.
		EconomySim::AdvanceTo(Economy, Trade().Setup, At(LastDayOfGrace(Rules, HomeDay), 20), Events);
		Economy.Cash += Rules.Rules.DayWorkPerWeek * Rules.Work[Custody2().Work("OddJob")].Pays + Dollars(35);
		EconomySim::AdvanceTo(Economy, Trade().Setup, At(HomeDay + 5, 9), Events);
		const auto Paid = std::count_if(Events.begin(), Events.end(), [](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::BillPaid; });
		EXPECT_TRUE(Paid == 1 && Economy.Cash > 0 && Economy.Bills[0].DaysLate == 0, Stay + "one week's rent out of day work and a sale, and something over");
		FCustody Custody;
		EXPECT_TRUE(HearOfRent(Custody, Events) && !HearOfRent(Custody, {}), Stay + "the judge would hear about it");
	}

	FPlayer Called;
	EconomySim::FBillState& Rent = Called.Economy.Bills[0];
	Rent.NextDueDay = 11;
	FCustody Custody;
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 0 && Rent.NextDueDay == 11, "nobody was called");
	Custody.Docket.Call = Custody2().Call("Kai");
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 0 && Rent.NextDueDay == 11, "Kai can't do anything about the rent");
	Custody.Docket.Call = Custody2().Call("Pruitt");
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 4 && Rent.NextDueDay == 15, "Mr. Pruitt can: four days");
	Rent.NextDueDay = 8;
	Rent.DaysLate = 2;
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 0) == 4 && Rent.NextDueDay == 14 && Rent.DaysLate == 0, "from today, when it's already late");
	EXPECT_TRUE(RentWaits(Called.Has(), Custody, Rules, 9) == 0, "and there's no bill number 9");
	for (const int Due : { 10, 13, 16 })
	{
		// He said once you're back, so a week inside doesn't use them up.
		FPlayer Plain, Lucky;
		Plain.Economy.Bills[0].NextDueDay = Lucky.Economy.Bills[0].NextDueDay = Due;
		Custody.RentWaitDays = 4;
		RentWaits(Lucky.Has(), Custody, Rules, 0);
		WhileAway(Plain.Has(), FCustody{}, Rules, 17, 0);
		WhileAway(Lucky.Has(), Custody, Rules, 17, 0);
		EXPECT_TRUE(Plain.Economy.Bills[0].NextDueDay == 19 && Lucky.Economy.Bills[0].NextDueDay == 23, "rent due on day " + std::to_string(Due) + ": four days more than without the call");
	}

	// The case is dropped at the rulings, two days before anybody expected you.
	FPlayer Early;
	const int Lenny = Trade().CustomerIndex("Lenny");
	const int Nadia = Trade().CustomerIndex("Nadia");
	Early.Economy.Regulars[static_cast<size_t>(Nadia)].WellDay = 24; // scared off for two weeks
	WhileAway(Early.Has(), FCustody{}, Rules, 17, 0);
	EXPECT_TRUE(Early.Economy.Regulars[static_cast<size_t>(Lenny)].WellDay == 17 && Early.Economy.Regulars[static_cast<size_t>(Nadia)].WellDay == 31, "a week inside doesn't count toward her two");
	EconomySim::FEvents Quiet;
	EconomySim::AdvanceTo(Early.Economy, Trade().Setup, At(15, 9), Quiet);
	HomeEarly(Early.Has(), 17);
	EXPECT_TRUE(Early.Economy.Regulars[static_cast<size_t>(Lenny)].WellDay == 15 && Early.Economy.Regulars[static_cast<size_t>(Nadia)].WellDay == 29, "they hear you're home the same day");

	FPlayer Off;
	const int Due = Off.Economy.Bills[0].NextDueDay;
	WhileAway(Off.Has(), FCustody{}, FData{}, 40, 0);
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
		size_t Heard = 0;                   // how much of Trade SellToRegulars has answered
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
		// Set, the judge reads the file by these rules instead: a strict one drops every case.
		const CaseSim::FData* Judge = nullptr;
		FFile File() { return FFile{ Case, Judge && Custody.Phase == EPhase::OnBail ? *Judge : CaseRules() }; }

		// One call into the custody code: the purse goes in, what's left is settled, and what it
		// takes is taken.
		template <typename TCall>
		auto Do(TCall&& Call)
		{
			const FCents Before = PurseOf(Has());
			FCents Purse = Before;
			const auto Result = Call(Purse);
			Settle(Has(), Custody, Purse, Signals);
			bWrong = bWrong || Purse < 0 || PurseOf(Has()) != Purse;
			Ledger += Purse - Before;
			Hear();
			return Result;
		}
		void Hear()
		{
			for (; Read < Events.size(); ++Read)
			{
				Count(Follow(Has(), Custody, Rules, Carryover(), Events[Read], 0, Player.Heard));
			}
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
			Count(SearchHome(Has(), Rules, Carryover(), Search, Custody.Minute, Player.Random, Player.Heard));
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
			return Choose(Custody2().Route(Route));
		}
		EResult Choose(int Route)
		{
			const FCents Before = PurseOf(Has());
			const EResult Result = PayWayOut(Has(), Custody, File(), Rules, Route, Helpers, Events, Signals);
			Ledger += PurseOf(Has()) - Before;
			Hear();
			return Result;
		}
		// Answers every text and every knock with a good bag at the going price, when at home. The
		// product is free here, so an arrest costs less than it would in the game.
		void SellToRegulars()
		{
			const bool bHome = Custody.Phase == EPhase::Free || Custody.Phase == EPhase::OnBail || Custody.Phase == EPhase::ServingAtHome;
			const EconomySim::FSetup& Setup = FullTrade();
			EconomySim::FEconomy& Economy = Player.Economy;
			for (size_t Index = Heard; bHome && Index < Trade.size(); ++Index)
			{
				const EconomySim::FEvent Event = Trade[Index];
				if (Event.Customer < 0 || Setup.Customers[static_cast<size_t>(Event.Customer)].bUndercover)
				{
					continue;
				}
				const FCents Before = Economy.Cash;
				if (Event.Type == EconomySim::EEventType::OrderTexted)
				{
					EconomySim::AnswerOrder(Economy, Setup, Event.OrderId, true, Trade);
				}
				else if (Event.Type == EconomySim::EEventType::VisitorArrived && EconomySim::AnswerDoor(Economy, Setup, Event.OrderId, Trade))
				{
					EconomySim::FBag Bag;
					Bag.Grams = Setup.PackageSizes[static_cast<size_t>(EconomySim::FindOrder(Economy, Event.OrderId)->Package)].Grams;
					if (EconomySim::OfferBag(Economy, Setup, Event.OrderId, Bag, Trade) == EconomySim::EOfferResult::Haggling)
					{
						EconomySim::AnswerHaggle(Economy, Setup, Event.OrderId, EconomySim::EHaggleAnswer::MeetInMiddle, Trade);
					}
				}
				Ledger += Economy.Cash - Before;
			}
			Heard = Trade.size();
		}
		// One hour of somebody who keeps every rule, turns up in court and takes what's offered.
		// Returns the shifts they worked.
		int KeepGoing(bool bSells, bool bWorks)
		{
			int Shifts = 0;
			AnswerBondCall(Custody);
			for (int Duty = 0; Duty < RuleCount; ++Duty)
			{
				KeepDuty(Custody, Rules, static_cast<ERule>(Duty));
			}
			while (bWorks && CaseSim::HourOfDay(Custody.Minute) == 18 && Work("OddJob") == EResult::Done)
			{
				++Shifts;
			}
			if (Custody.Phase == EPhase::OnBail)
			{
				Do([&](FCents& Purse) { return ArriveAtCourt(Custody, File(), Rules, Purse, Events); });
			}
			if (Custody.Phase == EPhase::InCourt && Do([&](FCents& Purse) { return TakeDeal(Custody, File(), Rules, EDeal::CourthouseSteps, Purse, Events); }) != EResult::Done)
			{
				Do([&](FCents& Purse) { return PleadGuilty(Custody, File(), Rules, Purse, Events); });
			}
			if (bSells)
			{
				SellToRegulars();
			}
			Hour();
			return Shifts;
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
	const FCents NewStart = Dollars(98); // docs/design/after-the-arrest.md section 6: a pot, a lamp, a seed and soil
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
				Story.Choose(Pick(Story.Rules.RouteCount));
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
		const auto Home = std::find_if(Story.Events.rbegin(), Story.Events.rend(), [](const FEvent& Event) { return Event.Type == EEventType::CameHome; });
		if (Home != Story.Events.rend() && LastDayOfGrace(Story.Rules, CaseSim::DayOf(Home->Minute)) >= CaseSim::DayOf(Story.Custody.Minute))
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

SIM_TEST("A warrant that comes while you're locked up is one more folder in the case, or a hearing at the gate")
{
	int Waited = 0, AtTheGate = 0;
	for (std::uint64_t Seed = 1; Seed <= 60; ++Seed)
	{
		// Four more sales, and nobody at home when the police come.
		FStory Story(Seed, Custody2().Data);
		Story.SellToTheDetective();
		const bool bInside = Seed % 2 == 0;
		if (Story.Arrest() != EResult::Done || Story.Choose(bInside ? "WaitInside" : "Supervised") != EResult::Done)
		{
			continue;
		}
		const int Case = Story.Custody.Docket.CaseNumber;
		const auto WithCourt = [&Story](int Number)
		{
			int Items = 0;
			for (int Index = 0; Index < Story.Case.ItemCount; ++Index)
			{
				Items += Story.Case.Items[Index].bWithCourt && (Number == 0 || Story.Case.Items[Index].CaseNumber == Number) ? 1 : 0;
			}
			return Items;
		};
		const std::string Who = "seed " + std::to_string(Seed) + ": ";
		if (bInside)
		{
			const int Before = WithCourt(Case);
			Story.SellToTheDetective();
			if (Story.Arrest() != EResult::Done)
			{
				continue;
			}
			++Waited;
			EXPECT_TRUE(Story.Custody.Phase == EPhase::WaitingInside && Story.Count(EEventType::ChargesAdded) == 1 && Story.Count(EEventType::Booked) == 1, Who + "still waiting, for more");
			EXPECT_TRUE(WithCourt(Case) > Before && WithCourt(Case) == WithCourt(0) && !Story.Custody.Docket.bArrestedOnBail, Who + "all of it in one case, and none of it was on bail");
			continue;
		}
		while (Story.Custody.Phase == EPhase::OnBail && CaseSim::DayOf(Story.Custody.Minute) < Story.Custody.Docket.CourtDay)
		{
			Story.KeepGoing(false, true);
		}
		if (Story.Custody.Phase != EPhase::OnBail)
		{
			continue;
		}
		Story.Do([&](FCents& Purse) { AdvanceTo(Story.Custody, Story.File(), Story.Rules, At(Story.Custody.Docket.CourtDay, 9), Purse, Story.Events); return true; });
		Story.Do([&](FCents& Purse) { return ArriveAtCourt(Story.Custody, Story.File(), Story.Rules, Purse, Story.Events); });
		if (Story.Custody.Phase != EPhase::InCourt)
		{
			continue;
		}
		Story.Custody.Convictions = 2; // a record, so it's county
		Story.Do([&](FCents& Purse) { return PleadGuilty(Story.Custody, Story.File(), Story.Rules, Purse, Story.Events); });
		if (Story.Custody.Phase != EPhase::InsideCounty)
		{
			continue;
		}
		EXPECT_TRUE(WithCourt(0) == 0, Who + "the first case is closed");
		Story.SellToTheDetective();
		if (Story.Arrest() != EResult::Done)
		{
			continue;
		}
		++AtTheGate;
		EXPECT_TRUE(Story.Custody.Phase == EPhase::InsideCounty && Story.Count(EEventType::ChargesAdded) == 1, Who + "nobody moves you");
		Story.SellToTheDetective();
		Story.Arrest(); // and once more
		for (int Hours = 0; Hours < 40 * HoursPerDay && Story.Custody.Phase == EPhase::InsideCounty; ++Hours)
		{
			Story.Hour();
		}
		EXPECT_TRUE(Story.Custody.Phase == EPhase::Booked && Story.Count(EEventType::CameHome) == 0 && Story.Count(EEventType::Booked) == 2, Who + "booked again at the gate");
		EXPECT_TRUE(WithCourt(Story.Custody.Docket.CaseNumber) == WithCourt(0) && WithCourt(0) > 0, Who + "for everything that came in the meantime");
		EXPECT_TRUE(BailSheet(Story.Custody, Story.Rules).Total > 0 && Story.Choose("WaitInside") == EResult::Done, Who + "with a hearing like any other");
		for (int Hours = 0; Hours < 80 * HoursPerDay && Story.Custody.Phase != EPhase::Free; ++Hours)
		{
			Story.KeepGoing(false, false);
		}
		EXPECT_TRUE(Story.Custody.Phase == EPhase::Free && WithCourt(0) == 0 && Story.AddsUp() && !Story.Player.Economy.bEvicted, Who + "and it ends");
	}
	EXPECT_TRUE(Waited > 20 && AtTheGate > 15, std::to_string(Waited) + " waited and " + std::to_string(AtTheGate) + " were met at the gate");

	// In the cell, before the hearing, it's simply a higher bail.
	FStory Cell(5, Custody2().Data);
	Cell.SellToTheDetective();
	EXPECT_TRUE(Cell.Arrest() == EResult::Done, "booked");
	const FCents Bail = BailSheet(Cell.Custody, Cell.Rules).Total;
	Cell.SellToTheDetective();
	CaseSim::RecordEvidence(Cell.Case, CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
	for (int Hours = 0; Hours < 40 * HoursPerDay && Cell.Count(EEventType::ChargesAdded) == 0; ++Hours)
	{
		Cell.Hour();
	}
	EXPECT_TRUE(Cell.Count(EEventType::ChargesAdded) >= 1 && Cell.Custody.Phase == EPhase::Booked && BailSheet(Cell.Custody, Cell.Rules).Total > Bail, "they searched the room while you were in the cell");
}

SIM_TEST("Bail that was paid from the bank goes back to the bank, and a friend's bail to the friend")
{
	for (const int Jar : { 0, 1500, 9000 })
	{
		FStory Story(6, Custody2().Data);
		Story.Player.Stash.Cash = 0;
		Story.Player.Money.Bank = Dollars(20000);
		Story.SellToTheDetective();
		EXPECT_TRUE(Story.Arrest() == EResult::Done, "booked");
		Story.Player.Economy.Cash = Dollars(Jar); // earned since
		Story.Player.Economy.Bills[0].NextDueDay = 60;
		Story.Ledger = Story.Player.AllMoney();
		EXPECT_TRUE(Story.Choose("PayInFull") == EResult::Done, "all of it");
		const FCents Bail = Story.Custody.Docket.Bail;
		EXPECT_TRUE(Story.Custody.Docket.FromBank == std::max<FCents>(Bail - Dollars(Jar), 0), "the jar first, then the bank");
		while (Story.Custody.Phase == EPhase::OnBail)
		{
			Story.KeepGoing(false, false);
		}
		EXPECT_TRUE(Story.Count(EEventType::BailReturned) == 1 && Story.AddsUp() && Story.Custody.ToBank == 0, "you showed up, so it came back");
		if (Story.Count(EEventType::Takes) == 1) // no lawyers, no county
		{
			EXPECT_TRUE(Story.Player.Money.Bank == Dollars(20000) && Story.Player.Economy.Cash == Dollars(Jar), "each dollar where it was: " + std::to_string(Jar) + " in the jar");
		}
	}

	const SimTest::FCustodyDataLoad Later = SimTest::LoadCustodyData(Data(), "Stage3");
	FStory Story(6, Later.Data);
	Story.Helpers.bFriend = true;
	Story.SellToTheDetective();
	EXPECT_TRUE(Story.Arrest() == EResult::Done, "booked");
	FCents Friend = Dollars(30000);
	const int Route = Later.Route("FriendsPay");
	EXPECT_TRUE(ChooseRoute(Story.Custody, Story.File(), Story.Rules, Route, Story.Helpers, Friend, Story.Events) == EResult::Done && Friend < Dollars(30000), "somebody came up with it");
	Story.Player.Economy.Bills[0].NextDueDay = 60;
	Story.Hear();
	const FCents Mine = Story.Player.AllMoney();
	while (Story.Custody.Phase == EPhase::OnBail)
	{
		Story.KeepGoing(false, false);
	}
	const auto Back = std::find_if(Story.Events.begin(), Story.Events.end(), [](const FEvent& Event) { return Event.Type == EEventType::BailReturned; });
	EXPECT_TRUE(Back != Story.Events.end() && Back->Index == Route && Friend + Back->Amount == Dollars(30000), "and gets all of it back");
	EXPECT_TRUE(Story.Player.AllMoney() <= Mine && Story.AddsUp(), "none of it was ever yours");
}

SIM_TEST("Rent that was late before the arrest is one week's rent after it, whatever way out you take")
{
	for (const char* Route : { "Supervised", "WaitInside" })
	{
		for (int Late = 0; Late <= FullTrade().Rules.EvictionDaysLate; ++Late)
		{
			FStory Story(static_cast<std::uint64_t>(Late) + 21, Custody2().Data);
			Story.Player.Economy.Cash = 0;
			Story.Player.Stash.Cash = 0;
			Story.Player.Money.Bank = 0;
			Story.Ledger = 0;
			Story.Player.Economy.Bills[0].NextDueDay = 10 - Late;
			Story.Player.Economy.Bills[0].DaysLate = Late;
			Story.SellToTheDetective();
			const std::string When = std::string(Route) + ", " + std::to_string(Late) + " nights late: ";
			EXPECT_TRUE(Story.Arrest() == EResult::Done, When + "booked");
			for (int Hours = 0; Hours < 14; ++Hours)
			{
				Story.Hour(); // a night in the cell
			}
			EXPECT_TRUE(Story.Choose(Route) == EResult::Done, When + "a free way out");
			for (int Hours = 0; Hours < 28 * HoursPerDay; ++Hours)
			{
				Story.KeepGoing(false, true);
			}
			EXPECT_TRUE(!Story.Player.Economy.bEvicted && Story.Player.Economy.Bills[0].DaysLate == 0 && Story.AddsUp(), When + "still has a room four weeks later");
		}
	}
}

SIM_TEST("House arrest is spent at home: no day work, and the rent waits for the last day of it")
{
	const SimTest::FCustodyDataLoad Later = SimTest::LoadCustodyData(Data(), "Stage3");
	FStory Story(8, Later.Data);
	Story.Player.Stash.Cash = 0;
	Story.Player.Money.Bank = 0;
	Story.Player.Economy.Cash = 0;
	Story.Ledger = 0;
	Story.SellToTheDetective();
	EXPECT_TRUE(Story.Arrest() == EResult::Done, "booked");
	FEvent Sentenced;
	Sentenced.Type = EEventType::Sentenced;
	Sentenced.Minute = Story.Custody.Minute;
	Sentenced.Index = Later.Rung("HouseArrest");
	Follow(Story.Has(), Story.Custody, Story.Rules, Carryover(), Sentenced, 0, Story.Player.Heard);
	EXPECT_TRUE(Story.Player.Economy.Bills[0].NextDueDay == LastDayOfGrace(Story.Rules, CaseSim::DayOf(Story.Custody.Minute) + 5), "five days and the usual grace");
	Story.Custody.Phase = EPhase::ServingAtHome;
	Story.Custody.Terms.Sets = 1u << static_cast<unsigned>(ERuleSet::HouseArrest);
	Story.Custody.Terms.Days = 5;
	EXPECT_TRUE(Story.Work("OddJob") == EResult::NotNow, "no couches with that on your ankle");
	Story.Custody.Terms.Sets = 1u << static_cast<unsigned>(ERuleSet::Probation);
	EXPECT_TRUE(Story.Work("OddJob") == EResult::Done, "on probation there are");
}

SIM_TEST("A letter from the landlord across town waits while you're in a cell, and only prison ends the lease")
{
	const SimTest::FPropertyDataLoad Places = SimTest::LoadPropertyData(Data(), "Update2");
	const SimTest::FCustodyDataLoad Later = SimTest::LoadCustodyData(Data(), "Stage3");
	EXPECT_TRUE(Places.Problems.empty() && Later.Problems.empty(), "the tables load");
	const int House = Places.Row("Calder_House");
	const int StashHouse = Places.Row("Kilnside_StashHouse");
	PropertySim::FStanding Known;
	Known.Customers = 100;
	Known.Contacts = 0xff;
	PropertySim::FQuote Bill;
	PropertySim::FEvents Letters;
	// Rented on day 1 and never paid: the letter of day 36 says day 50.
	PropertySim::FProperty Rented = PropertySim::NewProperty(Places.Data, At(1, 9));
	EXPECT_TRUE(PropertySim::Take(Rented, Places.Data, Known, House, PropertySim::EDeal::Rent, Bill) == PropertySim::EResult::Done, "a house");
	EXPECT_TRUE(PropertySim::Take(Rented, Places.Data, Known, StashHouse, PropertySim::EDeal::Buy, Bill) == PropertySim::EResult::Done, "and one of their own");
	PropertySim::AdvanceTo(Rented, Places.Data, At(48, 12), Letters);
	EXPECT_TRUE(PropertySim::Find(Rented, House)->OutDay == 50, "out tomorrow");

	const auto After = [&](EEventType Type, int Index, FHeard& Heard)
	{
		PropertySim::FProperty Property = Rented;
		FPlayer Player(49);
		FHoldings Has = Player.Has();
		Has.Property = &Property;
		Has.PropertyData = &Places.Data;
		FEvent Event;
		Event.Type = Type;
		Event.Minute = At(49, 12);
		Event.Index = Index;
		Follow(Has, NewCustody(1, At(49, 12)), Later.Data, Carryover(), Event, 0, Heard);
		return Property;
	};
	const auto StillThere = [&](PropertySim::FProperty Property, int Day)
	{
		PropertySim::AdvanceTo(Property, Places.Data, At(Day, 12), Letters);
		return PropertySim::Has(Property, House);
	};
	FHeard Heard;
	EXPECT_TRUE(!StillThere(Rented, 50), "with nobody arrested, it's gone tomorrow");
	const PropertySim::FProperty Booked = After(EEventType::Booked, 0, Heard);
	EXPECT_TRUE(StillThere(Booked, 50) && !StillThere(Booked, 51), "booked: two days are left at least, the cell can run into tomorrow's bills");
	const PropertySim::FProperty Inside = After(EEventType::WentInside, 70, Heard);
	EXPECT_TRUE(StillThere(Inside, 70) && !StillThere(Inside, 71), "inside until day 70: the one day that was left, from then");
	const int Ankle = Later.Rung("HouseArrest");
	const PropertySim::FProperty AtHome = After(EEventType::Sentenced, Ankle, Heard);
	const int Freed = 49 + Later.Data.Ladder[Ankle].Days;
	EXPECT_TRUE(StillThere(AtHome, Freed) && !StillThere(AtHome, Freed + 1), "house arrest: the one day left, from the last day of it");
	// Waited inside, then the monitor: the sentence is heard first and coming home second.
	FCustody Anklet = NewCustody(1, At(49, 12));
	Anklet.Phase = EPhase::ServingAtHome;
	Anklet.Terms.Sets = static_cast<decltype(Anklet.Terms.Sets)>(1u << static_cast<unsigned>(ERuleSet::HouseArrest));
	Anklet.Terms.Days = Later.Data.Ladder[Ankle].Days;
	PropertySim::FProperty Worn = Rented;
	FPlayer Wearer(49);
	FHoldings Wears = Wearer.Has();
	Wears.Property = &Worn;
	Wears.PropertyData = &Places.Data;
	FEvent Step;
	Step.Minute = At(49, 12);
	Step.Type = EEventType::Sentenced;
	Step.Index = Ankle;
	Follow(Wears, Anklet, Later.Data, Carryover(), Step, 0, Heard);
	Step.Type = EEventType::CameHome;
	Step.Index = 49;
	Follow(Wears, Anklet, Later.Data, Carryover(), Step, 0, Heard);
	EXPECT_TRUE(StillThere(Worn, Freed) && !StillThere(Worn, Freed + 1), "coming home to a monitor doesn't bring the date forward");
	EXPECT_TRUE(Heard.Property.empty(), "nobody lost anything yet");

	// Home sooner than the court said.
	PropertySim::FProperty Early = Inside;
	FPlayer Player(55);
	FHoldings Has = Player.Has();
	Has.Property = &Early;
	Has.PropertyData = &Places.Data;
	FEvent Home;
	Home.Type = EEventType::CameHome;
	Home.Minute = At(55, 12);
	Home.Index = 70;
	Follow(Has, NewCustody(1, At(55, 12)), Later.Data, Carryover(), Home, 0, Heard);
	EXPECT_TRUE(StillThere(Early, 55) && !StillThere(Early, 56), "home on day 55: the one day left, from then");

	// Prison isn't on the ladder before Update 3, so this puts it there.
	FData Prison = Later.Data;
	Prison.Ladder[Ankle].Kind = ESentence::Prison;
	Heard.Property.clear();
	PropertySim::FProperty Convict = Rented;
	Has.Property = &Convict;
	FEvent Sentenced;
	Sentenced.Type = EEventType::Sentenced;
	Sentenced.Minute = At(49, 12);
	Sentenced.Index = Ankle;
	Follow(Has, NewCustody(1, At(49, 12)), Prison, Carryover(), Sentenced, 0, Heard);
	EXPECT_TRUE(!PropertySim::Has(Convict, House) && PropertySim::Has(Convict, StashHouse), "prison ends the lease and not the deed");
	EXPECT_TRUE(!Heard.Property.empty() && Heard.Property[0].Why == PropertySim::ELost::Sentence, "and says so");
}

SIM_TEST("A bond has to be paid: what the bondsman never got, the court collects")
{
	double Cost[2] = {};
	int Players = 0;
	for (std::uint64_t Seed = 1; Seed <= 100; ++Seed)
	{
		FCents Left[2] = {};
		int Strikes[2] = {};
		bool bBoth = true;
		for (const int Skips : { 0, 1 })
		{
			FStory Story(Seed, Custody2().Data);
			Story.Player.Economy.Cash = 0;
			Story.Player.Stash.Cash = 0;
			Story.Player.Money.Bank = Dollars(5000);
			Story.Ledger = Dollars(5000);
			Story.SellToTheDetective();
			bBoth = bBoth && Story.Arrest() == EResult::Done && Story.Choose("Bondsman") == EResult::Done;
			if (!bBoth)
			{
				break;
			}
			Story.Player.Economy.Bills[0].NextDueDay = 500;
			if (Skips == 0)
			{
				Story.Do([&](FCents& Purse) { return PayBond(Story.Custody, Purse); });
			}
			for (int Hours = 0; Hours < 80 * HoursPerDay; ++Hours)
			{
				Strikes[Skips] = std::max(Strikes[Skips], Story.Custody.Phase == EPhase::OnBail ? Story.Custody.Terms.Strikes : 0);
				Story.KeepGoing(false, false);
			}
			EXPECT_TRUE(Story.Custody.FineOwed == 0 && Story.AddsUp() && Story.Count(EEventType::BondOwed) == Skips, "seed " + std::to_string(Seed) + ": nothing is owed in the end");
			Left[Skips] = Story.Player.AllMoney();
			Cost[Skips] += static_cast<double>(Dollars(5000) - Left[Skips]) / 100.0;
		}
		if (bBoth)
		{
			++Players;
			EXPECT_TRUE(Left[1] < Left[0] && Strikes[1] > Strikes[0], "seed " + std::to_string(Seed) + ": not paying costs more, and a strike");
		}
	}
	EXPECT_TRUE(Players > 80, "most of them had a bond: $" + std::to_string(Cost[0] / Players) + " paid, $" + std::to_string(Cost[1] / Players) + " not paid");
}

SIM_TEST("Getting caught costs something every time, and leaves a way forward every time")
{
	// The same player twice, with the same regulars and the same luck: once caught, once never. Both
	// answer every text for twelve weeks and pay nothing for the product, so whatever the raid took
	// from the grow would come on top of this. One keeps what they make. The other spends all but
	// $189 every evening, on gear or anything else, and what they still owe the court counts.
	struct FLife
	{
		double Money = 0.0;     // what they have, and spent, more than they started with, less what they owe
		int Shifts = 0;
		bool bEvicted = false;
		bool bDropped = false;
	};
	struct FArrest
	{
		int Day = 0;            // 0: never
		bool bSearched = false; // by warrant, a while after this day. Otherwise in the street, on it
		int Convictions = 0;
		const char* Route = "";
		bool bDropped = false;
	};
	static const CaseSim::FData Strict = []
	{
		CaseSim::FData Out = CaseRules();
		Out.Rules.ProbableCauseAt = Out.Rules.BeyondDoubtAt = 9999.f;
		return Out;
	}();
	constexpr int Weeks = 12;
	const auto Live = [](std::uint64_t Seed, int Jar, bool bSells, bool bSpends, const FArrest& Arrest, int Regulars = 99)
	{
		FStory Story(Seed, Custody2().Data);
		for (size_t Index = 0; Index < Story.Player.Economy.Regulars.size(); ++Index)
		{
			// Everybody you know by name texts you, or only the first few.
			Story.Player.Economy.Regulars[Index].bIntroduced = FullTrade().Customers[Index].bUndercover || Regulars-- > 0;
		}
		Story.Player.Stash.Cash = 0;
		Story.Player.Money.Bank = std::string(Arrest.Route) == "PayInFull" || std::string(Arrest.Route) == "Bondsman" ? Dollars(30000) : 0;
		Story.Judge = Arrest.bDropped ? &Strict : nullptr;
		Story.Player.Economy.Cash = Dollars(Jar);
		Story.Ledger = Story.Player.AllMoney();
		Story.Custody.Convictions = Arrest.Convictions;
		const FCents Start = Story.Ledger;
		FLife Life;
		FCents Spent = 0;
		bool bCaught = Arrest.Day == 0;
		while (Story.Custody.Minute < At(10 + Weeks * DaysPerWeek, 9))
		{
			if (!bCaught && Story.Custody.Minute >= At(Arrest.Day, 13))
			{
				bCaught = true;
				Story.SellToTheDetective();
				if (Arrest.bSearched)
				{
					CaseSim::RecordEvidence(Story.Case, CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
				}
				else
				{
					Story.Arrest();
				}
			}
			if (Story.Custody.Phase == EPhase::Booked)
			{
				EXPECT_TRUE(Story.Choose(Arrest.Route) == EResult::Done, std::string(Arrest.Route) + " is open");
			}
			if (bSpends && CaseSim::HourOfDay(Story.Custody.Minute) == 19)
			{
				const FCents Now = std::max<FCents>(Story.Player.Economy.Cash - Dollars(189), 0);
				Story.Player.Economy.Cash -= Now;
				Story.Ledger -= Now;
				Spent += Now;
			}
			Life.Shifts += Story.KeepGoing(bSells, true);
		}
		EXPECT_TRUE(Story.AddsUp() && Story.Custody.Phase == EPhase::Free, "seed " + std::to_string(Seed) + ": it's over, and it adds up");
		Life.Money = static_cast<double>(Story.Player.AllMoney() + Spent - Story.Custody.FineOwed - Start) / 100.0;
		Life.bEvicted = Story.Player.Economy.bEvicted;
		Life.bDropped = Story.Count(EEventType::CaseDropped) > 0;
		return Life;
	};
	// Every way out, by warrant and in the street, on different days of the rent week, with a clean
	// record, a long one, and a judge who drops the case.
	for (std::uint64_t Seed = 1; Seed <= 5; ++Seed)
	{
		for (const bool bSpends : { false, true })
		{
			const int Jar = Seed % 2 == 0 ? 300 : 0;
			const std::string Who = "seed " + std::to_string(Seed) + ", $" + std::to_string(Jar) + " in the jar" + (bSpends ? ", spends it" : "");
			const FLife Free = Live(Seed, Jar, true, bSpends, FArrest{});
			EXPECT_TRUE(!Free.bEvicted && Free.Money > 1000.0, Who + ": somebody who sells and is never caught does well");
			for (const char* Route : { "PayInFull", "Bondsman", "Supervised", "WaitInside" })
			{
				for (const int Day : { 10, 15, 24 })
				{
					for (const bool bSearched : { false, true })
					{
						for (const int Ends : { 0, 2, -1 }) // convictions so far, or a dropped case
						{
							const FLife Caught = Live(Seed, Jar, true, bSpends, FArrest{ Day, bSearched, std::max(Ends, 0), Route, Ends < 0 });
							const std::string What = Who + ", " + Route + ", day " + std::to_string(Day) + (bSearched ? ", searched" : ", in the street") + (Ends < 0 ? ", dropped" : ", " + std::to_string(Ends) + " convictions");
							EXPECT_TRUE(Caught.Money < Free.Money, What + ": it cost $" + std::to_string(static_cast<int>(Free.Money - Caught.Money)));
							EXPECT_TRUE(!Caught.bEvicted, What + ": they keep the room");
							EXPECT_TRUE(Ends >= 0 || std::string(Route) == "WaitInside" || Caught.bDropped, What + ": the judge dropped it");
						}
					}
				}
			}
		}
		// Broke, with one regular: day work and that one customer keep the room, caught or not.
		for (const char* Route : { "", "Supervised", "WaitInside" })
		{
			for (const int Day : { 10, 12, 15, 17, 24 })
			{
				const FLife Small = Live(Seed, 0, true, false, FArrest{ *Route ? Day : 0, false, 0, Route }, 1);
				EXPECT_TRUE(!Small.bEvicted, "seed " + std::to_string(Seed) + ", " + Route + ", day " + std::to_string(Day) + ": one regular and day work keep the room");
			}
		}
		// Day work alone doesn't, and an arrest makes nobody better off. They may work off the court
		// with a shift the other one didn't need, so the two can end a few dollars apart.
		for (const bool bSpends : { false, true })
		{
			const FLife Free = Live(Seed, 0, false, bSpends, FArrest{});
			const FLife Idle = Live(Seed, 0, false, bSpends, FArrest{ 10, false, 0, "Supervised" });
			EXPECT_TRUE(Free.bEvicted && Idle.Money < Free.Money + 70.0, "seed " + std::to_string(Seed) + ": an arrest isn't a job, and it left $" + std::to_string(static_cast<int>(Idle.Money)) + " against $" + std::to_string(static_cast<int>(Free.Money)));
		}
	}
}

SIM_TEST("The collector goes to the bank first and leaves the rent in the jar")
{
	struct FHad { int Jar, Stash, Bank; };
	for (const FHad& Had : { FHad{ 234, 0, 30000 }, FHad{ 234, 2000, 0 }, FHad{ 234, 40, 50 }, FHad{ 900, 0, 0 } })
	{
		FStory Story(4, Custody2().Data);
		Story.Player.Economy.Cash = Dollars(Had.Jar);
		Story.Player.Stash.Cash = Dollars(Had.Stash);
		Story.Player.Money.Bank = Dollars(Had.Bank);
		Story.Player.Economy.Bills[0].NextDueDay = 99;
		Story.Ledger = Story.Player.AllMoney();
		Story.Custody.FineOwed = Story.Custody.FinePart = Story.Custody.FineLate = Dollars(100);
		Story.Custody.FineDueAt = Story.Custody.Minute;
		Story.Hour();
		const std::string What = "$" + std::to_string(Had.Jar) + " in the jar, $" + std::to_string(Had.Stash) + " in the stash, $" + std::to_string(Had.Bank) + " in the bank: ";
		const int Taken = std::min(100, Had.Jar + Had.Stash + Had.Bank - 260);
		const int FromBank = std::min(Taken, Had.Bank);
		const int FromStash = std::min(Taken - FromBank, Had.Stash);
		EXPECT_TRUE(Story.Count(EEventType::FineCollected) == 1 && Story.AddsUp() && Story.Custody.Collected == 0, What + "collected, to the cent");
		EXPECT_TRUE(Story.Player.Money.Bank == Dollars(Had.Bank - FromBank) && Story.Player.Stash.Cash == Dollars(Had.Stash - FromStash)
			&& Story.Player.Economy.Cash == Dollars(Had.Jar - (Taken - FromBank - FromStash)), What + "the jar last");
	}
}

SIM_TEST("A stay after a booking at the gate takes as much as any other")
{
	// Home from the gate on bail, there have been days to earn something again.
	FStory Story(3, Custody2().Data);
	Story.SellToTheDetective();
	EXPECT_TRUE(Story.Arrest() == EResult::Done, "booked");
	Story.Custody.Took = ECaught::Jail; // as after a stay, met at the gate
	Story.Player.Money.Bank = Dollars(2000);
	Story.Ledger = Story.Player.AllMoney();
	EXPECT_TRUE(Story.Choose("Supervised") == EResult::Done && Story.Custody.Took == ECaught::Bail, "out");
	FStory Inside(3, Custody2().Data);
	Inside.SellToTheDetective();
	EXPECT_TRUE(Inside.Arrest() == EResult::Done, "booked");
	Inside.Custody.Took = ECaught::Jail;
	EXPECT_TRUE(Inside.Choose("WaitInside") == EResult::Done && Inside.Custody.Took == ECaught::Jail, "waiting inside, there haven't");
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
	WhileAway(Story.Has(), Story.Custody, Story.Rules, 30, 0);
	EXPECT_TRUE(Story.Player.AllMoney() == Plain.Player.AllMoney() && Story.Player.Bags.size() == Plain.Player.Bags.size()
		&& Story.Player.Economy.Bills[0].NextDueDay == Plain.Player.Economy.Bills[0].NextDueDay, "nothing moves");
}

SIM_TEST("Getting booked keeps the man who reads a shop's books away until you're home")
{
	const SimTest::FCustodyDataLoad Later = SimTest::LoadCustodyData(Data(), "Stage3");
	const SimTest::FFrontDataLoad& Shops = SimTest::FrontTables();
	FrontSim::FFronts Fronts = FrontSim::NewFronts(Shops.Data, 1, At(49, 9));
	FPlayer Player(49);
	FHoldings Has = Player.Has();
	Has.Fronts = &Fronts;
	Has.FrontData = &Shops.Data;
	FHeard Heard;
	FEvent Event;
	Event.Type = EEventType::WentInside;
	Event.Minute = At(49, 12);
	Event.Index = 70;
	Follow(Has, NewCustody(1, At(49, 12)), Later.Data, Carryover(), Event, 0, Heard);
	EXPECT_TRUE(Fronts.AwayUntilDay == 70, "he waits till then");
	Event.Type = EEventType::CameHome;
	Event.Minute = At(55, 12);
	Fronts.Minute = At(55, 12);
	Follow(Has, NewCustody(1, At(55, 12)), Later.Data, Carryover(), Event, 0, Heard);
	EXPECT_TRUE(Fronts.AwayUntilDay == 55, "home early, and he knows");
}

SIM_TEST("money that comes back from court never takes the bank past what it can hold")
{
	FStory Story(1, Custody2().Data);
	Story.Player.Money.Bank = LaunderingSim::MostOnTheBooks - Dollars(10);
	Story.Custody.ToBank = Dollars(7500); // bail on its way back
	const FCents Purse = PurseOf(Story.Has()) + Story.Custody.ToBank;
	Settle(Story.Has(), Story.Custody, Purse, Story.Signals);
	EXPECT_TRUE(Story.Player.Money.Bank == LaunderingSim::MostOnTheBooks && Story.Custody.ToBank == 0,
		"it stops at the most a bank holds, which is also the most a save holds: " + std::to_string(Story.Player.Money.Bank));
	EXPECT_TRUE(PurseOf(Story.Has()) == Purse, "and what didn't fit came back as cash, so not a cent is lost");
}

SIM_TEST("after eviction an arrest scares off no regulars: nobody's trust moves and nobody says goodbye")
{
	FData Data = Custody2().Data;
	Data.Rules.bEnabled = true;
	FPlayer Player;
	Player.Economy.bEvicted = true;
	const std::vector<EconomySim::FRegular> Before = Player.Economy.Regulars;
	FHoldings Has = Player.Has();
	FHeard Heard;
	const SkillSim::FCarryover None; // nothing is kept, so in a run that is still going every regular is scared off
	const FLost Lost = TakeFor(Has, Data, None, ECaught::None, ECaught::Jail, Heard);
	bool bSame = Before.size() == Player.Economy.Regulars.size();
	for (size_t Index = 0; bSame && Index < Before.size(); ++Index)
	{
		bSame = Before[Index].Trust == Player.Economy.Regulars[Index].Trust && Before[Index].WellDay == Player.Economy.Regulars[Index].WellDay;
	}
	EXPECT_TRUE(Lost.Regulars == 0 && Heard.Economy.empty() && bSame, "the run is over: no regular is lost, texts or changes");
}

SIM_TEST("an arrest with somebody still home keeps the customer being served and tonight's order, and they can still be served")
{
	using EconomySim::EOrderStatus;
	FData Data = Custody2().Data;
	Data.Rules.bEnabled = true;
	for (const bool bHome : {false, true})
	{
		FPlayer Player;
		const EconomySim::FSetup& Setup = Trade().Setup;
		const FMinute Now = Player.Economy.Minute;
		const int Today = CaseSim::DayOf(Now);
		Player.Economy.Orders.clear();
		const auto Add = [&](int Customer, EOrderStatus Status, FMinute Visit)
		{
			EconomySim::FOrder Order;
			Order.Id = Player.Economy.NextOrderId++;
			Order.Customer = Customer;
			Order.Package = Setup.Customers[static_cast<size_t>(Customer)].UsualOrder;
			Order.Status = Status;
			Order.TextMinute = Now;
			Order.VisitMinute = Visit;
			Order.LeaveMinute = Now + Setup.Rules.DoorWaitMinutes;
			Player.Economy.Orders.push_back(Order);
			return Order.Id;
		};
		const int Door = Add(0, EOrderStatus::AtDoor, Now);
		const int Haggle = Add(1, EOrderStatus::Haggling, Now);
		const int Texted = Add(2, EOrderStatus::Texted, Now + 120);
		const int Accepted = Add(3, EOrderStatus::Accepted, Now + 180);
		Add(4, EOrderStatus::Accepted, At(Today + 1, 19));
		Add(5, EOrderStatus::Planned, Now + 60);
		const int Pushed = Add(3, EOrderStatus::PushedByText, Now + 200); // tonight's too, with their text still to be answered
		Player.Economy.Orders[1].AskPrice = Dollars(40);
		Player.Economy.Orders[1].MiddlePrice = Dollars(35);
		FHoldings Has = Player.Has();
		Has.bSomebodyStillHome = bHome;
		FHeard Heard;

		const SkillSim::FCarryover None; // nothing is kept, so every regular is scared off
		const FLost Lost = TakeFor(Has, Data, None, ECaught::None, ECaught::Jail, Heard);
		EXPECT_TRUE(Lost.Regulars > 0, "some regulars are scared off");
		if (bHome)
		{
			EXPECT_TRUE(std::none_of(Heard.Economy.begin(), Heard.Economy.end(), [](const EconomySim::FEvent& Event) { return Event.Customer >= 0 && Event.Customer <= 3; }),
				"nobody the partner is serving or expecting tonight is scared off or says goodbye");
		}
		WhileAway(Has, NewCustody(1, Now), Data, Today + 5, 0);
		const auto Has_ = [&](int Id)
		{
			return std::any_of(Player.Economy.Orders.begin(), Player.Economy.Orders.end(), [Id](const EconomySim::FOrder& Order) { return Order.Id == Id; });
		};
		if (!bHome)
		{
			EXPECT_TRUE(Player.Economy.Orders.empty(), "playing alone, every order is cancelled");
			continue;
		}
		EXPECT_TRUE(Has_(Door) && Has_(Haggle) && Has_(Texted) && Has_(Accepted) && Has_(Pushed) && Player.Economy.Orders.size() == 5, "only the customers of today stay");

		EconomySim::FEvents Events;
		EXPECT_TRUE(EconomySim::AnswerHaggle(Player.Economy, Setup, Haggle, EconomySim::EHaggleAnswer::MeetInMiddle, Events) == EconomySim::EOfferResult::Sold, "the haggle closes");
		EconomySim::FBag Bag;
		Bag.Grams = 100.f;
		EXPECT_TRUE(EconomySim::OfferBag(Player.Economy, Setup, Door, Bag, Events) != EconomySim::EOfferResult::NotAtDoor, "the one at the door is served");
		EXPECT_TRUE(EconomySim::AnswerOrder(Player.Economy, Setup, Texted, true, Events), "the text can be answered");
		EconomySim::AdvanceTo(Player.Economy, Setup, Now + 120, Events);
		EXPECT_TRUE(EconomySim::AnswerDoor(Player.Economy, Setup, Texted, Events), "and they knock");
		EconomySim::AdvanceTo(Player.Economy, Setup, Now + 180, Events);
		EXPECT_TRUE(EconomySim::AnswerDoor(Player.Economy, Setup, Accepted, Events), "tonight's order knocks too");
	}
}
