// Automated tests for saving and loading the shops behind the fronts (section 66).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - years of customers, chores, pages and visits end the same with the game closed and opened
//     again all along, even in the middle of Mr. Ledbetter's questions;
//   - rows are saved by name, so a new one in a table never turns one fault or find into another;
//   - a save from before there were shops loads, and its fronts go on as they were;
//   - numbers that would break the model are refused.

#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Fronts/FrontModel.h"
#include "Saving/BankSaveSections.h"
#include "Saving/FrontSaveSections.h"

#include <limits>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace FrontSim;
using SaveSim::ReadFronts;
using SaveSim::WriteFronts;
namespace Play = SimTest::PlayFronts;

// The script's own struct, so that two of them can be compared. It isn't something the game
// saves, so it isn't on the SAVE_FIELDS list.
template <>
struct SimTest::TSavedStruct<SimTest::PlayFronts::FBusiness>
{
	static constexpr bool bListed = true;
	static constexpr const char* Name = "SimTest::PlayFronts::FBusiness";
	static constexpr const char* ValueNames = "Money, Fronts";
	template <typename TStruct>
	static auto Values(TStruct& Struct)
	{
		return std::tie(Struct.Money, Struct.Fronts);
	}
};

SIM_TEST("front save: years of customers, chores, pages and visits end the same with the game closed after every 1, 6 or 40 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Fronts.Problems.empty() && Play::Tables().bEnabled, "there are shops in these rules");
	const Play::FBusiness Start = Play::Start();
	const int Steps = 2500;
	for (const int Every : { 1, 6, 40 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The years were worth comparing: everything that can happen in a shop did.
	Play::FBusiness Played = Start;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Played, Number, All);
	}
	for (const char* Name : EventNames)
	{
		EXPECT_TRUE(All.find(Name) != std::string::npos, std::string("the script led to ") + Name);
	}
	EXPECT_TRUE(Played.Fronts.Shops.size() == 2 && All.find("FrontDoesntAddUp") != std::string::npos, "with two shops, and pages that didn't add up");

	// And the check can tell: a save that forgot what is waiting for the visit would let you off.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 6, &Play::Step, [](const Play::FBusiness& In, Play::FBusiness& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		for (FShop& Shop : Out.Fronts.Shops)
		{
			Shop.WaitingSize = 0.f;
		}
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that forgot the bad page would be noticed");
}

SIM_TEST("front save: rows are saved by name, and what the tables no longer have is let go")
{
	const FFronts Fronts = SimTest::SaveSample::Fronts();
	const SaveSim::FFrontNames& Names = Play::Names();
	const SaveSim::FSection Saved = WriteFronts(Fronts, Names);
	const auto Turned = [](std::vector<std::string> List) // a new row in front, and the rest the other way round
	{
		std::vector<std::string> Out = { "BrandNew" };
		Out.insert(Out.end(), List.rbegin(), List.rend());
		return Out;
	};
	const SaveSim::FFrontNames Later = { Turned(Names.Faults), Turned(Names.Finds), Turned(Names.News), Turned(Names.Questions), Turned(Names.Upgrades) };
	FFronts Back;
	std::string Problem;
	EXPECT_TRUE(ReadFronts(Saved, Later, Back, Problem) && Back.Shops.size() == 1, "it loads with the tables in another order: " + Problem);
	const auto Same = [](const std::vector<std::string>& Then, int One, const std::vector<std::string>& Now, int Two)
	{
		return One >= 0 && Two >= 0 && Then[static_cast<std::size_t>(One)] == Now[static_cast<std::size_t>(Two)];
	};
	const FShop& Was = Fronts.Shops[0];
	const FShop& Is = Back.Shops[0];
	EXPECT_TRUE(Same(Names.Faults, Was.Broken[1].Fault, Later.Faults, Is.Broken[1].Fault) && Same(Names.News, Was.NextNews, Later.News, Is.NextNews)
		&& Same(Names.News, Was.LastWeek.News, Later.News, Is.LastWeek.News) && Same(Names.Questions, Was.Visit.Asked[1].Question, Later.Questions, Is.Visit.Asked[1].Question),
		"the same faults, news and questions");
	EXPECT_TRUE(Is.FindsHeld == (std::uint64_t{ 1 } << (Later.Finds.size() - 2)) && HasUpgrade(Is, static_cast<int>(Later.Upgrades.size()) - 1), "the same thing in your pocket, and the same upgrade");

	EXPECT_TRUE(ReadFronts(Saved, SaveSim::FFrontNames{}, Back, Problem), "it even loads with every row gone: " + Problem);
	const FShop& Bare = Back.Shops[0];
	EXPECT_TRUE(Bare.Broken.empty() && Bare.News == -1 && Bare.FindsSeen == 0 && Bare.Upgrades == 0 && Bare.Visit.Asked.empty() && Bare.Pile == Was.Pile, "the machines run, and the soap is still there");
	Play::FBusiness Business = Play::With(Back);
	std::string Log;
	for (int Number = 1; Number <= 100; ++Number)
	{
		Play::Step(Business, Number, Log);
	}
	EXPECT_TRUE(Business.Fronts.Shops[0].WeeksClosed > Was.WeeksClosed, "and the weeks go on");
}

SIM_TEST("front save: a front from before there were shops goes on as it was")
{
	// A bank saved before this: its fronts were bought outright, with nothing said about terms or machines.
	LaunderingSim::FMoney Money = LaunderingSim::NewMoney(SimTest::PlayBank::Tables(), 7 * 60);
	Money.Bank = 100'000'000;
	int Front = -1;
	LaunderingSim::BuyFront(Money, SimTest::PlayBank::Tables(), SimTest::SaveTables().Money.FrontType("Laundromat"), Front);
	Play::FBusiness Old;
	EXPECT_TRUE(SimTest::PlayBank::Reload(Money, Old.Money) && Old.Money.Fronts[0].SellerOwed == 0 && Old.Money.Fronts[0].WorkingMachines == -1, "nothing owed, and every machine runs");
	Old.Fronts = NewFronts(Play::Tables(), 5, Old.Money.Minute); // the save has no section 66
	LaunderingSim::FSignals Signals, Plain;
	LaunderingSim::FEvents Books, PlainBooks;
	FEvents Events;
	AdvanceTo(Old.Fronts, FWorld{ Play::Tables(), Old.Money, SimTest::PlayBank::Tables() }, 60 * 24 * 60, Signals, Books, Events);
	LaunderingSim::AdvanceTo(Money, SimTest::PlayBank::Tables(), 60 * 24 * 60, Plain, PlainBooks);
	EXPECT_TRUE(Old.Money.Bank == Money.Bank && Books.size() == PlainBooks.size() && Events.empty(), "two months later the books are the same");
}

SIM_TEST("front save: shops with broken numbers are refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FFronts Fronts = SimTest::SaveSample::Fronts();
		Break(Fronts, Fronts.Shops[0]);
		FFronts Out;
		Out.RandomState = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadFronts(WriteFronts(Fronts, Play::Names()), Play::Names(), Out, Problem) && !Problem.empty() && Out.RandomState == 5 && Out.Shops.empty(), What + " is refused");
	};
	Refused("two shops in one front", [](FFronts& Fronts, FShop& Shop) { Fronts.Shops.push_back(FShop(Shop)); });
	Refused("a shop with no front", [](FFronts&, FShop& Shop) { Shop.Front = -1; });
	Refused("more people than there are", [](FFronts&, FShop& Shop) { Shop.WordPercent = 101.f; });
	Refused("a floor cleaner than clean", [](FFronts&, FShop& Shop) { Shop.Care = 1000.f; });
	Refused("a floor that isn't a number", [](FFronts&, FShop& Shop) { Shop.Care = std::numeric_limits<float>::quiet_NaN(); });
	Refused("a week kept better than it could be", [](FFronts&, FShop& Shop) { Shop.CareSum = 501.0; });
	Refused("a machine broken twice", [](FFronts&, FShop& Shop) { Shop.Broken[1].Machine = Shop.Broken[0].Machine; });
	Refused("less than no soap", [](FFronts&, FShop& Shop) { Shop.Pile = -1; });
	Refused("more soap than a town could use", [](FFronts&, FShop& Shop) { Shop.Pile = MostCounted + 1; });
	Refused("a wash that takes two days", [](FFronts&, FShop& Shop) { Shop.InUse.assign(48, 0); });
	Refused("a visit before its letter", [](FFronts&, FShop& Shop) { Shop.Visit.LetterDay = Shop.Visit.Day + 1; });
	Refused("a page of less than nothing", [](FFronts&, FShop& Shop) { Shop.WrittenIn = -1; });
	Refused("a gap too big to add up", [](FFronts&, FShop& Shop) { Shop.WaitingCents = std::numeric_limits<FCents>::max(); });
	Refused("a clock from before the game", [](FFronts& Fronts, FShop&) { Fronts.Minute = -1; });
}
