// Automated tests for the one-hour deputy test (DeputyModel.h). They read the real tables in
// Data/Deputy, Data/Law and Data/Custody, so they also check that the tuned numbers keep the
// promises of docs/proposals/solo-cop-career.md: nobody gets a warrant on the first shift,
// there is more than one way to get one after that, the harmless neighbor is never raided,
// the judge can always say why not, and a second try isn't the first one again.
// Run them with: bash Tools/test-sim.sh

#include "DeputyData.h"
#include "TestFramework.h"

#include "Deputy/DeputyModel.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using namespace DeputySim;
using CaseSim::EReason;
using CaseSim::ERuling;

// The save copies it as it is, so it must stay plain data.
static_assert(std::is_trivially_copyable_v<FHour>, "FHour must stay plain data so saves can copy it");

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FDeputyDataLoad& Tables()
	{
		static const SimTest::FDeputyDataLoad Load = SimTest::LoadDeputyData(Root() + "/Data");
		return Load;
	}
	const FData& Data() { return Tables().Data; }
	int Lead(const std::string& Name) { return Tables().Lead(Name); }
	int Spot(const std::string& Name) { return Tables().Spot(Name); }

	// An hour with everything in the places of one row of DT_DeputyHides.
	FHour Hour(const std::string& Hide = "Cereal")
	{
		FHour New = NewHour(Data(), 7);
		New.Hide = Tables().Hide(Hide);
		return New;
	}

	// One thing the deputy does, by name: a lead to work, or "?" and a lead to go back to.
	EResult Do(FHour& Hour, const std::string& What, FNews& News)
	{
		return What[0] == '?' ? FollowUp(Hour, Data(), Lead(What.substr(1)), News) : Work(Hour, Data(), Lead(What), News);
	}
	void DoAll(FHour& Hour, std::initializer_list<const char*> All)
	{
		for (const char* What : All)
		{
			FNews News;
			const EResult Result = Do(Hour, What, News);
			EXPECT_TRUE(Result == EResult::Done, std::string(What) + " works, not result " + std::to_string(static_cast<int>(Result)));
		}
	}
	void KnockAt2C(FHour& Hour, const std::string& Reason = "NightNote")
	{
		FNews News;
		EXPECT_TRUE(Knock(Hour, Data(), Lead("Knock_2C"), Reason.empty() ? -1 : Lead(Reason), News) == EResult::Done && News.bTalk, "2C opens the door");
	}
	EResult Show(FHour& Hour, const std::string& Claim, const std::string& Card, FNews& News)
	{
		return ShowCard(Hour, Data(), Tables().Claim(Claim), Lead(Card), News);
	}
	FNews GoHome(FHour& Hour)
	{
		FNews News;
		EXPECT_TRUE(EndShift(Hour, Data(), News) == EResult::Done, "the deputy goes home");
		return News;
	}

	FAnswer Ask(FHour& Hour, EDoor Door, std::initializer_list<const char*> Cards, EResult Expected = EResult::Done)
	{
		std::vector<int> Leads;
		for (const char* Card : Cards)
		{
			Leads.push_back(Lead(Card));
		}
		FAnswer Answer;
		const EResult Result = AskJudge(Hour, Data(), Door, Leads.data(), static_cast<int>(Leads.size()), Answer);
		EXPECT_TRUE(Result == Expected, "asking gives result " + std::to_string(static_cast<int>(Expected)) + ", not " + std::to_string(static_cast<int>(Result)));
		return Answer;
	}
	// The best cards there are about a door, as a careful deputy would send them.
	FAnswer AskWell(FHour& Hour, EDoor Door)
	{
		const CaseSim::FCase& File = Hour.Files[static_cast<int>(Door)];
		int Items[CaseSim::MaxAffidavitItems] = {};
		const int Count = CaseSim::BuildAffidavit(File, Data().Case, CaseSim::EWarrant::Search, CaseSim::BestPlace(File, Data().Case), Items,
			Data().Case.Warrants[static_cast<int>(CaseSim::EWarrant::Search)].MaxItems);
		std::vector<int> Leads;
		for (int Index = 0; Index < Data().LeadCount; ++Index)
		{
			if (Hour.Items[Index] != 0 && Data().Leads[Index].Door == Door && std::find(Items, Items + Count, Hour.Items[Index]) != Items + Count)
			{
				Leads.push_back(Index);
			}
		}
		FAnswer Answer;
		AskJudge(Hour, Data(), Door, Leads.data(), static_cast<int>(Leads.size()), Answer);
		return Answer;
	}

	float Worth(const FHour& Hour, EDoor Door) { return CaseSim::Strength(Hour.Files[static_cast<int>(Door)], Data().Case); }

	// A deputy with a warrant for 2C in hand and one block left, on the second shift. 2C has noticed hardly anything.
	FHour WithWarrant(const std::string& Hide = "Cereal")
	{
		FHour Now = Hour(Hide);
		DoAll(Now, { "Bin", "Neighbor_2D", "?Tip_2C" });
		GoHome(Now);
		FNews News;
		EXPECT_TRUE(Knock(Now, Data(), Lead("Knock_1B"), Lead("Tip_1B"), News) == EResult::Done && News.bCleared, "a knock clears 1B");
		DoAll(Now, { "Brewer_1B" });
		const FAnswer Answer = AskWell(Now, EDoor::Apt2C);
		EXPECT_TRUE(Answer.Ruling.Result == ERuling::Approved && HasWarrant(Now), "the judge signs, with " + SimTest::Num(Answer.Ruling.Strength));
		return Now;
	}
	// The same, the next morning: a whole shift to search with.
	FHour InTheMorning(const std::string& Hide = "Cereal")
	{
		FHour Now = WithWarrant(Hide);
		GoHome(Now);
		EXPECT_TRUE(StartSearch(Now, Data()) == EResult::Done, "they go in");
		return Now;
	}
}

SIM_TEST("deputy tables: every table loads, and every name in them exists")
{
	for (const std::string& Problem : Tables().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Data().Rules.bEnabled && Data().LeadCount >= 8 && Data().HideCount >= 3, "there is an hour to play");
}

SIM_TEST("deputy tables: a table that makes no sense is caught")
{
	const auto Caught = [](const std::string& What, auto&& Break)
	{
		FData Broken = Data();
		Break(Broken);
		int Said = 0;
		const int Problems = ValidateData(Broken, [&Said](const char*, const char*) { ++Said; });
		EXPECT_TRUE(Problems > 0 && Said == Problems, What + " is caught");
	};
	Caught("a shift past midnight", [](FData& Broken) { Broken.Rules.BlockHours = 6; });
	Caught("2C leaving with no warning", [](FData& Broken) { Broken.Rules.NoticeWaryAt = Broken.Rules.NoticeMovesAt; });
	Caught("a card worth nothing", [](FData& Broken) { Broken.Leads[Lead("Bin")].Times = 0.f; });
	Caught("checking a bag of soil", [](FData& Broken) { Broken.Leads[Lead("Bin")].Shows = EShows::Holds; });
	Caught("clearing 2C", [](FData& Broken) { Broken.Leads[Lead("Neighbor_2D")].Shows = EShows::Clears; });
	Caught("a lie broken by a card about 1B", [](FData& Broken) { Broken.Claims[0].BrokenBy = Lead("Doreen_4A"); });
	Caught("nobody lying", [](FData& Broken) { for (FClaimRow& Claim : Broken.Claims) { Claim.BrokenBy = -1; } });
	Caught("two closets", [](FData& Broken) { Broken.Spots[Spot("Shelf")].bPlants = true; });
	Caught("a spot nobody could ever find", [](FData& Broken) { Broken.Spots[Spot("Floorboard")].Concealment = 100.f; });
	Caught("a stash that moves nowhere", [](FData& Broken) { Broken.Hides[0].MovesTo = Broken.Hides[0].ProductSpot; });
	Caught("two layouts told by one lead", [](FData& Broken) { Broken.Hides[1].ToldBy = Broken.Hides[0].ToldBy; });
	Caught("only one layout", [](FData& Broken) { Broken.HideCount = 1; });
	Caught("no police rules", [](FData& Broken) { Broken.Case.Rules.bEnabled = false; });
}

SIM_TEST("deputy: switched off, there is no hour and nothing answers")
{
	const FData Off = SimTest::LoadDeputyData(Root() + "/Data", "None").Data;
	FHour Now = NewHour(Off, 7);
	EXPECT_TRUE(Now.Phase == EPhase::NotStarted && Now.Files[0].ItemCount == 0, "nothing starts");
	Now = Hour(); // an hour from a save, with the rules switched off since
	const int Blocks = Now.BlocksLeft;
	FNews News;
	FAnswer Answer;
	const int Cards[] = { 0 };
	EXPECT_TRUE(Work(Now, Off, 3, News) == EResult::Off && FollowUp(Now, Off, 0, News) == EResult::Off && Knock(Now, Off, 0, 0, News) == EResult::Off
		&& ShowCard(Now, Off, 0, 0, News) == EResult::Off && EndTalk(Now, Off) == EResult::Off && AskJudge(Now, Off, EDoor::Apt2C, Cards, 1, Answer) == EResult::Off
		&& EndShift(Now, Off, News) == EResult::Off && StartSearch(Now, Off) == EResult::Off && CheckSpot(Now, Off, 0, News) == EResult::Off
		&& SendPartner(Now, Off, 0, News) == EResult::Off && FinishSearch(Now, Off, News) == EResult::Off, "nothing answers");
	EXPECT_TRUE(Now.BlocksLeft == Blocks && Now.Phase == EPhase::OnShift && PageOf(Now, Off).Ending == EEnding::None, "and nothing changed");
}

SIM_TEST("deputy: no preset of the game switches the hour on yet")
{
	const SimTest::FCsvTable Presets = SimTest::ReadCsv(Root() + "/Data/Core/DT_GameRules.csv");
	EXPECT_TRUE(!Presets.Rows.empty(), "the presets load");
	for (const std::vector<std::string>& Row : Presets.Rows)
	{
		EXPECT_TRUE(SimTest::Cell(Presets, Row, "DeputyRules") == "None", Row[0] + " leaves the deputy test off");
	}
	std::ifstream File(Root() + "/Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h");
	std::stringstream Text;
	Text << File.rdbuf();
	EXPECT_TRUE(Text.str().find("FName DeputyRules;") != std::string::npos, "the Unreal game rules row has the DeputyRules switch");
}

SIM_TEST("deputy: on the first morning the two doors look alike, and nobody has done any work")
{
	const FHour Now = Hour();
	EXPECT_TRUE(Now.Phase == EPhase::OnShift && Now.Shift == 1 && Now.BlocksLeft == Data().Rules.BlocksPerShift && Now.AsksLeft == 1, "a whole shift ahead");
	EXPECT_TRUE(CaseSim::HourOfDay(Now.Files[0].Minute) == 8 && Now.Files[0].Minute == Now.Files[1].Minute, "it's eight in the morning");
	const float Guilty = Worth(Now, EDoor::Apt2C);
	const float Harmless = Worth(Now, EDoor::Apt1B);
	EXPECT_TRUE(Harmless > 0.7f * Guilty && Guilty > 0.7f * Harmless, "2C is worth " + SimTest::Num(Guilty) + " and 1B " + SimTest::Num(Harmless));
	EXPECT_TRUE(Guilty < 0.5f * Data().Case.Rules.ProbableCauseAt, "and neither is halfway to a warrant");
	EXPECT_TRUE(Now.Files[0].bWorkedByPlayer && Now.Files[1].bWorkedByPlayer, "both files are the player's to work");
	for (int Index = 0; Index < Data().LeadCount; ++Index)
	{
		EXPECT_TRUE((Now.Items[Index] != 0) == (Data().Leads[Index].How == EHow::InFile), Tables().LeadNames[static_cast<std::size_t>(Index)] + " is in the file, or isn't yet");
	}
}

SIM_TEST("deputy: a block buys one thing, and a shift runs out")
{
	FHour Now = Hour();
	const std::int64_t Started = Now.Files[0].Minute;
	FNews News;
	EXPECT_TRUE(Do(Now, "Bin", News) == EResult::Done && News.Card == Lead("Bin") && !News.bCantUse, "the bin gives a card");
	EXPECT_TRUE(Now.BlocksLeft == 2 && Now.Files[0].Minute == Started + 2 * 60 && Now.Files[1].Minute == Started + 2 * 60, "it took two hours, for both files");
	EXPECT_TRUE(Do(Now, "Bin", News) == EResult::DoneBefore && Now.BlocksLeft == 2, "the bin is empty now, and asking again costs nothing");
	EXPECT_TRUE(Do(Now, "?Bin", News) == EResult::NothingToCheck && Do(Now, "?NightNote", News) == EResult::NothingToCheck, "what you saw yourself needs no checking");
	EXPECT_TRUE(Do(Now, "?Neighbor_2D", News) == EResult::NothingToCheck, "nor does what nobody has said yet");
	EXPECT_TRUE(Do(Now, "Brewer_1B", News) == EResult::NotYet, "1B doesn't talk to somebody who thinks they did it");
	EXPECT_TRUE(Work(Now, Data(), Lead("Knock_2C"), News) == EResult::NoSuchThing && Work(Now, Data(), -1, News) == EResult::NoSuchThing
		&& Work(Now, Data(), 99, News) == EResult::NoSuchThing && FollowUp(Now, Data(), 99, News) == EResult::NoSuchThing, "a knock isn't legwork, and nothing isn't anything");
	DoAll(Now, { "Neighbor_2D", "?Neighbor_2D" });
	EXPECT_TRUE(Do(Now, "?Tip_2C", News) == EResult::NoBlocksLeft, "the shift is over");
	EXPECT_TRUE(Knock(Now, Data(), Lead("Knock_1B"), Lead("Tip_1B"), News) == EResult::NoBlocksLeft, "for knocks too");
	GoHome(Now);
	EXPECT_TRUE(Now.Shift == 2 && Now.BlocksLeft == 3 && CaseSim::HourOfDay(Now.Files[0].Minute) == 8 && CaseSim::DayOf(Now.Files[0].Minute) == CaseSim::DayOf(Started) + 1,
		"it's eight the next morning");
}

SIM_TEST("deputy: the bin is only worth a look before the truck comes")
{
	FHour Now = Hour();
	DoAll(Now, { "Neighbor_2D" });
	FNews News;
	EXPECT_TRUE(Do(Now, "Bin", News) == EResult::OnlyFirst && Now.BlocksLeft == 2, "the truck has been");
	GoHome(Now);
	EXPECT_TRUE(Do(Now, "Bin", News) == EResult::Done, "it's back the next morning");
}

SIM_TEST("deputy: checking a card makes it count for more, and once is enough")
{
	FHour Now = Hour();
	DoAll(Now, { "Neighbor_2D" });
	const float Before = Worth(Now, EDoor::Apt2C);
	FNews News;
	EXPECT_TRUE(Do(Now, "?Neighbor_2D", News) == EResult::Done && News.bHolds && !News.bCleared, "it hums");
	EXPECT_TRUE(Worth(Now, EDoor::Apt2C) > Before + 2.f, "2D counts for more: " + SimTest::Num(Before) + " to " + SimTest::Num(Worth(Now, EDoor::Apt2C)));
	EXPECT_TRUE(Do(Now, "?Neighbor_2D", News) == EResult::DoneBefore && Now.BlocksLeft == 1, "it still hums, and nobody spends a block on that");
}

SIM_TEST("deputy: the neighbor who is wrong clears 1B, and so does a knock")
{
	// Doreen's dates are right. It's beer.
	FHour Now = Hour();
	FNews News;
	EXPECT_TRUE(Do(Now, "?Doreen_4A", News) == EResult::Done && News.bCleared && !News.bHolds && Now.bCleared, "every bottle is beer");
	EXPECT_TRUE(Worth(Now, EDoor::Apt1B) == 0.f, "nothing in 1B's file counts any more");
	EXPECT_TRUE(Do(Now, "?Tip_1B", News) == EResult::NothingToCheck, "so there's nothing to check in it");
	EXPECT_TRUE(Knock(Now, Data(), Lead("Knock_1B"), Lead("Tip_1B"), News) == EResult::NothingToCheck && Now.BlocksLeft == 2, "and no reason to knock");

	// A knock does the same, and shows the same.
	FHour Other = Hour();
	EXPECT_TRUE(Knock(Other, Data(), Lead("Knock_1B"), Lead("Doreen_4A"), News) == EResult::Done && News.bCleared && !News.bTalk && News.Card == -1, "an apology and a glass of water");
	EXPECT_TRUE(Other.Phase == EPhase::OnShift && Worth(Other, EDoor::Apt1B) == 0.f, "and that's all there is");

	// Somebody you cleared will tell you something.
	DoAll(Other, { "Brewer_1B" });
	EXPECT_TRUE(Worth(Other, EDoor::Apt2C) > Worth(Now, EDoor::Apt2C) + 3.f, "1B saw the soil go up the stairs");
}

SIM_TEST("deputy: the harmless neighbor can't be raided, whatever the judge is shown")
{
	FHour Now = Hour();
	DoAll(Now, { "?Tip_1B" }); // true, every word of it
	const FAnswer Answer = Ask(Now, EDoor::Apt1B, { "Tip_1B", "Doreen_4A" });
	EXPECT_TRUE(Answer.Ruling.Result == ERuling::Denied && Answer.Ruling.Reason == EReason::TooWeak, "the judge doesn't sign feelings");
	EXPECT_TRUE(Answer.NoteCount == 2 && Answer.Notes[0] == ECardNote::Counts && Answer.Notes[1] == ECardNote::NotConfirmed, "she'd ask Doreen again");
	EXPECT_TRUE(!HasWarrant(Now) && StartSearch(Now, Data()) == EResult::NoWarrant, "so nobody goes in anywhere");
}

SIM_TEST("deputy: the judge reads six cards once a shift, and says something about every one")
{
	FHour Now = Hour();
	Ask(Now, EDoor::Apt2C, {}, EResult::NoCards);
	Ask(Now, EDoor::Apt2C, { "Tip_2C", "Tip_2C", "Tip_2C", "Tip_2C", "Tip_2C", "Tip_2C", "Tip_2C" }, EResult::TooManyCards);
	Ask(Now, EDoor::Apt2C, { "Bin" }, EResult::NoSuchThing); // a card that isn't in the file
	EXPECT_TRUE(Now.AsksLeft == 1, "none of that counts as asking");

	DoAll(Now, { "Bin", "?Doreen_4A" });
	const FAnswer Answer = Ask(Now, EDoor::Apt2C, { "NightNote", "Tip_2C", "Bin", "Doreen_4A" });
	EXPECT_TRUE(Answer.NoteCount == 4 && Answer.Notes[0] == ECardNote::Counts && Answer.Notes[1] == ECardNote::NotConfirmed && Answer.Notes[2] == ECardNote::Counts
		&& Answer.Notes[3] == ECardNote::OtherDoor, "a card for each");
	EXPECT_TRUE(Answer.Ruling.Result == ERuling::Denied && Answer.Ruling.ItemCount == 3, "and she weighs only the ones about this door");
	EXPECT_TRUE(Now.BlocksLeft == 1, "asking costs no block");
	Ask(Now, EDoor::Apt2C, { "NightNote" }, EResult::AskedToday);

	GoHome(Now);
	const FAnswer Cleared = Ask(Now, EDoor::Apt1B, { "Doreen_4A", "Tip_1B" });
	EXPECT_TRUE(Cleared.Notes[0] == ECardNote::CantUse && Cleared.Notes[1] == ECardNote::CantUse, "a cleared door has no cards left");
}

SIM_TEST("deputy: good cards that aren't enough hear 'come back with more'")
{
	FHour Now = Hour();
	DoAll(Now, { "Bin", "Neighbor_2D", "?Neighbor_2D" });
	const FAnswer Answer = Ask(Now, EDoor::Apt2C, { "NightNote", "Tip_2C", "Bin", "Neighbor_2D" });
	EXPECT_TRUE(Answer.Ruling.Result == ERuling::ComeBackWithMore, "three good reasons: " + SimTest::Num(Answer.Ruling.Strength) + " of " + SimTest::Num(Answer.Ruling.Needed));
	EXPECT_TRUE(!HasWarrant(Now), "and no warrant");
}

SIM_TEST("deputy: a knock with no true reason gives nothing anybody can use")
{
	const auto KnockWith = [](int Reason)
	{
		FHour Now = Hour();
		DoAll(Now, { "Bin", "Neighbor_2D" });
		const float Before = Worth(Now, EDoor::Apt2C);
		FNews News;
		EXPECT_TRUE(Knock(Now, Data(), Lead("Knock_2C"), Reason, News) == EResult::Done && News.bTalk && News.Card == Lead("Knock_2C"), "2C opens the door");
		const bool bCantUse = News.bCantUse;
		EXPECT_TRUE(Show(Now, "QuietHome", "Neighbor_2D", News) == EResult::Done && News.bLie && News.bCantUse == bCantUse, "and lies, either way");
		EXPECT_TRUE(bCantUse ? Worth(Now, EDoor::Apt2C) <= Before : Worth(Now, EDoor::Apt2C) > Before + 3.f, "what it's worth to the file");
		return bCantUse;
	};
	EXPECT_TRUE(!KnockWith(Lead("NightNote")) && !KnockWith(Lead("Bin")), "your own note is a reason, and so is what was in the bin");
	EXPECT_TRUE(KnockWith(-1) && KnockWith(Lead("Tip_1B")) && KnockWith(Lead("Doreen_4A")) && KnockWith(Lead("Brewer_1B")) && KnockWith(99),
		"no reason, a card about 1B, a card you don't have and a card there isn't are not");

	// 1B's door is no different: a wasted block, nothing cleared, and nobody there who'd help.
	for (const int Reason : { -1, Lead("NightNote"), Lead("Knock_1B") })
	{
		FHour Wrong = Hour();
		const float Before = Worth(Wrong, EDoor::Apt1B);
		const int Blocks = Wrong.BlocksLeft;
		FNews Answer;
		EXPECT_TRUE(Knock(Wrong, Data(), Lead("Knock_1B"), Reason, Answer) == EResult::Done && Answer.bCantUse && !Answer.bCleared && !Wrong.bCleared, "no true reason, no glass of water");
		EXPECT_TRUE(Wrong.BlocksLeft == Blocks - 1 && Worth(Wrong, EDoor::Apt1B) > 0.9f * Before, "the block is gone, and 1B's file is as good as it was");
		EXPECT_TRUE(Do(Wrong, "Brewer_1B", Answer) == EResult::NotYet, "1B has nothing to say to you");
		EXPECT_TRUE(Knock(Wrong, Data(), Lead("Knock_1B"), Lead("Tip_1B"), Answer) == EResult::Done && Answer.bCleared && !Answer.bCantUse, "until you come back and say why you're there");
	}

	// The judge says so, when it would have made the difference.
	FHour Now = Hour();
	DoAll(Now, { "Bin", "Neighbor_2D" });
	KnockAt2C(Now, "");
	FNews News;
	Show(Now, "QuietHome", "Neighbor_2D", News);
	const FAnswer Answer = Ask(Now, EDoor::Apt2C, { "NightNote", "Bin", "Neighbor_2D", "Knock_2C", "Lie_2C" });
	EXPECT_TRUE(Answer.Notes[3] == ECardNote::CantUse && Answer.Notes[4] == ECardNote::CantUse, "she can't use what came of it");
	EXPECT_TRUE(Answer.Ruling.Result != ERuling::Approved, "and doesn't sign");
}

SIM_TEST("deputy: at 2C the right card breaks a lie, and a lawyer ends it")
{
	FHour Now = Hour();
	DoAll(Now, { "Bin" });
	FNews News;
	EXPECT_TRUE(Show(Now, "NoGarden", "Bin", News) == EResult::NotNow && EndTalk(Now, Data()) == EResult::NotNow, "nobody is talking yet");
	KnockAt2C(Now);
	EXPECT_TRUE(Do(Now, "Neighbor_2D", News) == EResult::NotNow && EndShift(Now, Data(), News) == EResult::NotNow, "you don't walk off in the middle of it");
	EXPECT_TRUE(Show(Now, "QuietHome", "Neighbor_2D", News) == EResult::NoCards && Show(Now, "QuietHome", "Tip_1B", News) == EResult::Done, "you can only show a card you have");
	EXPECT_TRUE(!News.bLie && !News.bLawyer && Now.Phase == EPhase::Talking, "and that one is about downstairs");
	EXPECT_TRUE(ShowCard(Now, Data(), 99, Lead("Bin"), News) == EResult::NoSuchThing && ShowCard(Now, Data(), -1, Lead("Bin"), News) == EResult::NoSuchThing, "they didn't say that");
	EXPECT_TRUE(Show(Now, "NoGarden", "Bin", News) == EResult::Done && News.bLie && News.bLawyer && News.Card == Lead("Lie_2C"), "that's a lot of soil for a cactus");
	EXPECT_TRUE(Now.Phase == EPhase::OnShift && Now.bLieCaught, "and the talk is over");
	EXPECT_TRUE(Knock(Now, Data(), Lead("Knock_2C"), Lead("NightNote"), News) == EResult::DoneBefore, "they don't open twice");

	// True is true, whatever you hold up to it, and patience runs out.
	FHour Other = Hour();
	DoAll(Other, { "Bin" });
	KnockAt2C(Other);
	EXPECT_TRUE(Show(Other, "Downstairs", "Bin", News) == EResult::Done && !News.bLie && !News.bLawyer, "1B does smell like a brewery");
	EXPECT_TRUE(Show(Other, "Downstairs", "NightNote", News) == EResult::Done && !News.bLie && News.bLawyer && Other.Phase == EPhase::OnShift && !Other.bLieCaught, "that's enough of that");

	// Or say goodbye.
	FHour Polite = Hour();
	KnockAt2C(Polite);
	EXPECT_TRUE(EndTalk(Polite, Data()) == EResult::Done && Polite.Phase == EPhase::OnShift && Polite.Notice == Data().Leads[Lead("Knock_2C")].Notice, "no card shown, nothing more noticed");
}

SIM_TEST("deputy: 2C notices, shows it, and moves everything one night")
{
	FHour Now = Hour("Cereal");
	EXPECT_TRUE(MoodOf(Now, Data()) == EMood::Easy, "nobody has noticed anything");
	DoAll(Now, { "Bin" });
	EXPECT_TRUE(MoodOf(Now, Data()) == EMood::Easy, "nobody looks out at the bins");
	KnockAt2C(Now);
	EXPECT_TRUE(MoodOf(Now, Data()) == EMood::Wary, "they've seen a deputy now");
	FNews News;
	Show(Now, "Downstairs", "Bin", News);
	Show(Now, "NoGarden", "Bin", News);
	EXPECT_TRUE(MoodOf(Now, Data()) == EMood::Wary && !Now.bMoved, "nothing moves before dark");
	News = GoHome(Now);
	EXPECT_TRUE(News.bWentDark && Now.bMoved && MoodOf(Now, Data()) == EMood::Dark, "in the morning the light in 2C is out");
	DoAll(Now, { "Neighbor_2D" });
	EXPECT_TRUE(!GoHome(Now).bWentDark, "and that's news only once");

	// Nobody answers a door they've left.
	FHour Gone = Hour();
	Gone.Notice = Data().Rules.NoticeMovesAt;
	GoHome(Gone);
	EXPECT_TRUE(Knock(Gone, Data(), Lead("Knock_2C"), Lead("NightNote"), News) == EResult::NobodyHome && Gone.BlocksLeft == 3, "nobody home, and no block spent on it");

	// A quiet deputy is never noticed enough.
	FHour Quiet = Hour();
	DoAll(Quiet, { "Bin", "Neighbor_2D", "?Neighbor_2D" });
	EXPECT_TRUE(!GoHome(Quiet).bWentDark && MoodOf(Quiet, Data()) == EMood::Easy, "the light in 2C is on. Good");
}

SIM_TEST("deputy: a night with a signed warrant gets talked about")
{
	FHour Now = WithWarrant();
	const int Before = Now.Notice;
	const FNews News = GoHome(Now);
	EXPECT_TRUE(Now.Notice == Before + Data().Rules.WarrantNightNotice && !News.bWentDark, "courthouses talk, and 2C hasn't heard enough yet");
	EXPECT_TRUE(HasWarrant(Now), "the warrant is still good in the morning");

	// A no doesn't take back what she signed.
	EXPECT_TRUE(Ask(Now, EDoor::Apt2C, { "NightNote" }).Ruling.Result == ERuling::Denied && HasWarrant(Now), "one card won't get a better one, and the first still stands");
}

SIM_TEST("deputy: the judge says when a warrant is thin, the court proves her right, and coming back with more fixes it")
{
	// The least that gets a signature: without 2D, nearly all of it is what 1B said.
	FHour Now = Hour();
	FNews News;
	Knock(Now, Data(), Lead("Knock_1B"), Lead("Tip_1B"), News);
	DoAll(Now, { "Brewer_1B", "?Tip_2C" });
	GoHome(Now);
	DoAll(Now, { "Bin", "?Brewer_1B" });
	const FAnswer Thin = AskWell(Now, EDoor::Apt2C);
	EXPECT_TRUE(Thin.Ruling.Result == ERuling::Approved && Thin.bThin, "it's standing on one leg: " + SimTest::Num(Thin.Ruling.Strength));

	// Go in on it, find the plants, and lose the lot in court.
	FHour Hasty = Now;
	StartSearch(Hasty, Data());
	CheckSpot(Hasty, Data(), Spot("Closet"), News);
	FinishSearch(Hasty, Data(), News);
	const FPage Lost = PageOf(Hasty, Data());
	EXPECT_TRUE(Lost.Ending == EEnding::Arrested && Lost.bSearchFell && Lost.Verdict == EVerdict::Dropped && Lost.Court.ChargeCount == 0 && Lost.Sentence.Rung == 0, "the defense found the leg");
	EXPECT_TRUE(Lost.Argued == CaseSim::EEvidence::WitnessStatement || Lost.Argued == CaseSim::EEvidence::TrashPull, "the page can say which");

	// Or find somebody else first, and go in on the last day.
	DoAll(Now, { "Neighbor_2D" });
	GoHome(Now);
	EXPECT_TRUE(HasWarrant(Now), "the thin one is still good");
	DoAll(Now, { "?Neighbor_2D" });
	KnockAt2C(Now);
	Show(Now, "QuietHome", "Neighbor_2D", News);
	const FAnswer Better = AskWell(Now, EDoor::Apt2C);
	EXPECT_TRUE(Better.Ruling.Result == ERuling::Approved && !Better.bThin, "and this one stands on two: " + SimTest::Num(Better.Ruling.Strength));
	StartSearch(Now, Data());
	CheckSpot(Now, Data(), Spot("Closet"), News);
	FinishSearch(Now, Data(), News);
	EXPECT_TRUE(PageOf(Now, Data()).Verdict == EVerdict::Convicted, "so it holds up");
	EXPECT_TRUE(!Ask(Now = Hour(), EDoor::Apt2C, { "Tip_2C" }).bThin, "a no is a no, and never thin");
}

SIM_TEST("deputy: a thin yes never throws away a warrant that would stand")
{
	// Everything the case has, asked for on the second shift, and then a third morning with an ask to spare.
	FHour Now = Hour();
	FNews News;
	Knock(Now, Data(), Lead("Knock_1B"), Lead("Tip_1B"), News);
	DoAll(Now, { "Brewer_1B", "?Tip_2C" });
	GoHome(Now);
	DoAll(Now, { "Bin", "?Brewer_1B", "Neighbor_2D" });
	const FAnswer First = AskWell(Now, EDoor::Apt2C);
	EXPECT_TRUE(First.Ruling.Result == ERuling::Approved && !First.bThin, "a warrant that stands: " + SimTest::Num(First.Ruling.Strength));
	GoHome(Now);
	DoAll(Now, { "?Neighbor_2D" });
	KnockAt2C(Now);
	Show(Now, "QuietHome", "Neighbor_2D", News);
	const CaseSim::FWarrant Sound = Now.Files[static_cast<int>(EDoor::Apt2C)].Warrant;
	EXPECT_TRUE(HasWarrant(Now), "the good one is still in the deputy's pocket");

	// Every set of cards a deputy could send this morning, until one gets a thin yes on its own.
	std::vector<int> Held;
	for (int Index = 0; Index < Data().LeadCount; ++Index)
	{
		if (Now.Items[Index] != 0 && Data().Leads[Index].Door == EDoor::Apt2C)
		{
			Held.push_back(Index);
		}
	}
	std::vector<int> ThinSet;
	for (unsigned Mask = 1; Mask < (1u << Held.size()) && ThinSet.empty(); ++Mask)
	{
		std::vector<int> Set;
		for (std::size_t Index = 0; Index < Held.size(); ++Index)
		{
			if ((Mask >> Index) & 1u)
			{
				Set.push_back(Held[Index]);
			}
		}
		if (Set.size() > static_cast<std::size_t>(CaseSim::MaxAffidavitItems))
		{
			continue;
		}
		FHour Bare = Now;
		Bare.Files[static_cast<int>(EDoor::Apt2C)].Warrant = CaseSim::FWarrant{};
		FAnswer Answer;
		AskJudge(Bare, Data(), EDoor::Apt2C, Set.data(), static_cast<int>(Set.size()), Answer);
		if (Answer.Ruling.Result == ERuling::Approved && Answer.bThin)
		{
			ThinSet = Set;
		}
	}
	EXPECT_TRUE(!ThinSet.empty(), "there is a thin way to ask");

	FAnswer Answer;
	AskJudge(Now, Data(), EDoor::Apt2C, ThinSet.data(), static_cast<int>(ThinSet.size()), Answer);
	const CaseSim::FWarrant& After = Now.Files[static_cast<int>(EDoor::Apt2C)].Warrant;
	EXPECT_TRUE(After.bActive && After.ApprovedAtMinute == Sound.ApprovedAtMinute && After.ExpiresAtMinute == Sound.ExpiresAtMinute, "the good warrant stays");
}

SIM_TEST("deputy: a lie caught after a bad knock gives nothing away")
{
	FHour Now = Hour("Bath");
	DoAll(Now, { "Bin" });
	KnockAt2C(Now, "");
	FNews News;
	EXPECT_TRUE(Show(Now, "NoGarden", "Bin", News) == EResult::Done && News.bLie && News.bCantUse, "the lie falls, and nobody can use it");
	EXPECT_TRUE(!News.bTell && !Now.bKnowsSpot, "so the deputy learns nothing from the face either");

	FHour Fair = Hour("Bath");
	DoAll(Fair, { "Bin" });
	KnockAt2C(Fair);
	EXPECT_TRUE(Show(Fair, "NoGarden", "Bin", News) == EResult::Done && News.bTell && Fair.bKnowsSpot, "with a true reason, the face still tells");
}

namespace
{
	// Everything a deputy can spend a block on that could help with 2C, in every order.
	struct FRoutes
	{
		std::set<std::set<std::string>> Signed[4]; // by the shift the judge signed on: what had been done
		int Thin = 0;
		int Quiet = 0;    // signed without 2C ever seeing the deputy at the door
		int MustGoNow = 0; // signed, and 2C will be gone by the morning
		int Asked = 0;
		int CloseOnTheFirst = 0; // on the first shift, "come back with more"
		int Harmless = 0; // the times a judge would have signed for 1B
	};
	void PlayOn(const FHour& Now, const std::set<std::string>& Did, FRoutes& Routes)
	{
		FHour Asking = Now;
		const FAnswer Answer = AskWell(Asking, EDoor::Apt2C);
		FHour Wrong = Now;
		Routes.Harmless += AskWell(Wrong, EDoor::Apt1B).Ruling.Result == ERuling::Approved ? 1 : 0;
		++Routes.Asked;
		if (Answer.Ruling.Result == ERuling::Approved)
		{
			Routes.Signed[Now.Shift].insert(Did);
			Routes.Thin += Answer.bThin ? 1 : 0;
			Routes.Quiet += Did.count("Knock_2C") == 0 ? 1 : 0;
			Routes.MustGoNow += Now.Notice + Data().Rules.WarrantNightNotice >= Data().Rules.NoticeMovesAt ? 1 : 0;
			return;
		}
		Routes.CloseOnTheFirst += Now.Shift == 1 && Answer.Ruling.Result == ERuling::ComeBackWithMore ? 1 : 0;
		if (Now.BlocksLeft == 0)
		{
			if (Now.Shift < Data().Rules.Shifts)
			{
				FHour Next = Now;
				GoHome(Next);
				PlayOn(Next, Did, Routes);
			}
			return;
		}
		for (const char* What : { "Bin", "Neighbor_2D", "?Neighbor_2D", "?Tip_2C", "Brewer_1B", "?Brewer_1B", "Knock_1B", "Knock_2C" })
		{
			FHour Next = Now;
			FNews News;
			bool bDone = false;
			if (What[0] == 'K')
			{
				bDone = Knock(Next, Data(), Lead(What), Lead(What == std::string("Knock_1B") ? "Tip_1B" : "NightNote"), News) == EResult::Done;
				if (News.bTalk)
				{
					Show(Next, "EarlyNight", "NightNote", News);
				}
			}
			else
			{
				bDone = Do(Next, What, News) == EResult::Done;
			}
			if (bDone)
			{
				std::set<std::string> Then = Did;
				Then.insert(What);
				PlayOn(Next, Then, Routes);
			}
		}
	}
}

SIM_TEST("deputy: played in every order, there's no warrant on the first shift and more than one way after it")
{
	FRoutes Routes;
	PlayOn(Hour(), {}, Routes);
	EXPECT_TRUE(Routes.Asked > 1000, "every order was tried: " + std::to_string(Routes.Asked) + " mornings and afternoons");
	EXPECT_TRUE(Routes.Signed[1].empty(), "nobody gets a warrant on the first shift");
	EXPECT_TRUE(Routes.CloseOnTheFirst > 0, "though a good one hears 'come back with more'");
	EXPECT_TRUE(Routes.Signed[2].size() >= 8, "there are " + std::to_string(Routes.Signed[2].size()) + " ways to have one by the second");
	std::map<std::string, int> Needed;
	for (const std::set<std::string>& Did : Routes.Signed[2])
	{
		for (const std::string& What : Did)
		{
			++Needed[What];
		}
	}
	for (const auto& [What, Times] : Needed)
	{
		EXPECT_TRUE(Times < static_cast<int>(Routes.Signed[2].size()), What + " isn't in every one of them, so nobody is lost without it");
	}
	EXPECT_TRUE(Routes.Quiet > 20 && Routes.MustGoNow > 20, "quiet ways, and loud ones that have to go in today");
	EXPECT_TRUE(Routes.Thin > 0, "and some that a court would undo");
	EXPECT_TRUE(Routes.Harmless == 0, "and in none of them does a judge sign for 1B");
}

SIM_TEST("deputy: what's left of the shift is the time to search with")
{
	FHour Now = WithWarrant();
	EXPECT_TRUE(Now.BlocksLeft == 1 && SearchSeconds(Now, Data()) == Data().Rules.SearchSecondsPerBlock, "one block, if they go now");
	FHour Morning = Now;
	GoHome(Morning);
	EXPECT_TRUE(SearchSeconds(Morning, Data()) == 3 * Data().Rules.SearchSecondsPerBlock, "a whole shift, if they wait");
	int All = 0;
	int Longest = 0;
	for (int Index = 0; Index < Data().SpotCount; ++Index)
	{
		All += Data().Spots[Index].Seconds;
		Longest = std::max(Longest, Data().Spots[Index].Seconds);
	}
	EXPECT_TRUE(All > SearchSeconds(Morning, Data()) && All - Longest <= SearchSeconds(Morning, Data()), "a whole shift is every spot once, if Coombs takes one");
	EXPECT_TRUE(All > 2 * SearchSeconds(Now, Data()), "and one block isn't half of them");

	// With nothing left of the shift there's no going in today.
	DoAll(Now, { "?Neighbor_2D" });
	EXPECT_TRUE(SearchSeconds(Now, Data()) == 0 && StartSearch(Now, Data()) == EResult::NoBlocksLeft, "not tonight");
}

SIM_TEST("deputy: a search finds what's there, sees some of it coming, and runs out of time")
{
	FHour Now = InTheMorning("Cereal"); // the bin gave the kitchen away
	EXPECT_TRUE(Now.bKnowsSpot, "the cereal was loose in the bin");
	FNews News;
	EXPECT_TRUE(Do(Now, "Bin", News) == EResult::NotNow && StartSearch(Now, Data()) == EResult::NotNow, "one thing at a time");
	EXPECT_TRUE(CheckSpot(Now, Data(), Spot("Closet"), News) == EResult::Done && News.bFound[static_cast<int>(EFind::Plants)], "nobody misses the closet");
	EXPECT_TRUE(CheckSpot(Now, Data(), Spot("Kitchen"), News) == EResult::Done && News.bFound[static_cast<int>(EFind::Product)] && !News.bFound[static_cast<int>(EFind::Plants)],
		"and nobody misses a box they came for");
	EXPECT_TRUE(CheckSpot(Now, Data(), Spot("Kitchen"), News) == EResult::Done && !News.bFound[static_cast<int>(EFind::Product)], "it's only there once");
	EXPECT_TRUE(CheckSpot(Now, Data(), 99, News) == EResult::NoSuchThing && CheckSpot(Now, Data(), -1, News) == EResult::NoSuchThing, "there are no more rooms");
	EXPECT_TRUE(Now.SecondsLeft == 3 * 45 - 20 - 30 - 30, "it all took time: " + std::to_string(Now.SecondsLeft) + " s left");
	EXPECT_TRUE(CheckSpot(Now, Data(), Spot("Floorboard"), News) == EResult::Done && CheckSpot(Now, Data(), Spot("Mattress"), News) == EResult::NoTime, "and then there isn't enough");
	const int Left = Now.SecondsLeft;
	EXPECT_TRUE(SendPartner(Now, Data(), Spot("Mattress"), News) == EResult::Done && Now.SecondsLeft == Left, "Coombs does one for nothing");
	EXPECT_TRUE(SendPartner(Now, Data(), Spot("Shelf"), News) == EResult::PartnerBusy, "one");
}

SIM_TEST("deputy: a spot nobody told you about can be missed, as often as its concealment says")
{
	int Missed = 0;
	int MissedAgain = 0;
	const int Tries = 2000;
	const FHour Ready = InTheMorning("Bed"); // told by 1B: forget it here
	for (int Try = 0; Try < Tries; ++Try)
	{
		FHour Now = Ready;
		Now.bKnowsSpot = false;
		Now.Random = CraftSim::SeededRandom(static_cast<std::uint32_t>(Try + 1));
		FNews News;
		CheckSpot(Now, Data(), Spot("Mattress"), News);
		if (!News.bFound[static_cast<int>(EFind::Product)])
		{
			++Missed;
			CheckSpot(Now, Data(), Spot("Mattress"), News);
			MissedAgain += News.bFound[static_cast<int>(EFind::Product)] ? 0 : 1;
		}
	}
	const double Share = 100.0 * Missed / Tries;
	const double Concealment = static_cast<double>(Data().Spots[Spot("Mattress")].Concealment);
	EXPECT_TRUE(Share > Concealment - 4.0 && Share < Concealment + 4.0, "missed " + SimTest::Num(Share) + "% of the time, for " + SimTest::Num(Concealment));
	EXPECT_TRUE(MissedAgain > 0 && MissedAgain < Missed / 2, "looking twice helps");
}

SIM_TEST("deputy: a deputy who was seen too much finds an empty closet and a stash that moved")
{
	FHour Now = WithWarrant("Cereal");
	Now.Notice = Data().Rules.NoticeMovesAt;
	GoHome(Now);
	EXPECT_TRUE(Now.bMoved && StartSearch(Now, Data()) == EResult::Done, "they go in anyway");
	FNews News;
	CheckSpot(Now, Data(), Spot("Closet"), News);
	CheckSpot(Now, Data(), Spot("Kitchen"), News);
	EXPECT_TRUE(!News.bFound[static_cast<int>(EFind::Product)] && !Now.bFound[static_cast<int>(EFind::Plants)], "a wet floor and an empty box");

	// Nothing found: the file is worse off, and it's over.
	EXPECT_TRUE(FinishSearch(Now, Data(), News) == EResult::Done && News.bOver && Now.Phase == EPhase::Over && Now.Ending == EEnding::NothingThere, "out of the room");
	const FPage Page = PageOf(Now, Data());
	EXPECT_TRUE(Page.Verdict == EVerdict::None && Page.Court.ChargeCount == 0 && Page.bMissed[static_cast<int>(EFind::Product)] && Page.bMissed[static_cast<int>(EFind::Packaging)]
		&& !Page.bMissed[static_cast<int>(EFind::Plants)] && !Page.bMissed[static_cast<int>(EFind::Cash)], "it was in there somewhere, and the plants and the cash weren't");

	// It moved to the row's other place.
	FHour Lucky = WithWarrant("Cereal");
	Lucky.Notice = Data().Rules.NoticeMovesAt;
	GoHome(Lucky);
	StartSearch(Lucky, Data());
	bool bFound = false;
	for (int Look = 0; Look < 5 && !bFound; ++Look)
	{
		CheckSpot(Lucky, Data(), Spot("Bathroom"), News);
		bFound = Lucky.bFound[static_cast<int>(EFind::Product)];
	}
	EXPECT_TRUE(bFound, "it's behind the tub now");
}

SIM_TEST("deputy: the last page says what was found, what was missed and what held up")
{
	FHour Now = InTheMorning("Cereal");
	FNews News;
	CheckSpot(Now, Data(), Spot("Closet"), News);
	FHour OnlyPlants = Now;
	CheckSpot(Now, Data(), Spot("Kitchen"), News);
	for (int Look = 0; Look < 3 && !Now.bFound[static_cast<int>(EFind::Packaging)]; ++Look)
	{
		CheckSpot(Now, Data(), Spot("Shelf"), News);
	}
	EXPECT_TRUE(FinishSearch(Now, Data(), News) == EResult::Done && Now.Ending == EEnding::Arrested, "that's an arrest");
	const FPage Page = PageOf(Now, Data());
	EXPECT_TRUE(Page.Ending == EEnding::Arrested && Page.bCleared && Page.Verdict == EVerdict::Convicted && !Page.bSearchFell, "and it holds up");
	EXPECT_TRUE(Page.Argued != CaseSim::NoEvidence, "though the defense tried");
	EXPECT_TRUE(Page.bMissed[static_cast<int>(EFind::Cash)] && !Page.bMissed[static_cast<int>(EFind::Product)], "the cash you don't find, and the page says so");
	std::set<std::string> Charges;
	for (int Index = 0; Index < Page.Court.ChargeCount; ++Index)
	{
		Charges.insert(Tables().ChargeNames[static_cast<std::size_t>(Page.Court.Charges[Index].Charge)]);
	}
	EXPECT_TRUE(Charges == std::set<std::string>({ "Cultivation", "PossessionWithIntent" }), "growing, and meaning to sell");

	FinishSearch(OnlyPlants, Data(), News);
	const FPage Less = PageOf(OnlyPlants, Data());
	EXPECT_TRUE(Less.Verdict == EVerdict::Convicted && Less.Court.ChargeCount == 1 && Less.Sentence.Rung < Page.Sentence.Rung, "only the plants is only growing, and a smaller sentence");

	// Nothing works after the last page.
	EXPECT_TRUE(EndShift(Now, Data(), News) == EResult::NotNow && CheckSpot(Now, Data(), Spot("Shelf"), News) == EResult::NotNow && FinishSearch(Now, Data(), News) == EResult::NotNow
		&& Do(Now, "?Tip_2C", News) == EResult::NotNow, "the hour is over");
}

SIM_TEST("deputy: three shifts without a search is the end of it")
{
	FHour Now = Hour();
	GoHome(Now);
	GoHome(Now);
	EXPECT_TRUE(Now.Shift == Data().Rules.Shifts && Now.Phase == EPhase::OnShift, "the last shift");
	const FNews News = GoHome(Now);
	EXPECT_TRUE(News.bOver && !News.bWentDark && Now.Phase == EPhase::Over && Now.Ending == EEnding::OutOfTime && PageOf(Now, Data()).Ending == EEnding::OutOfTime, "somebody else's case now");
}

SIM_TEST("deputy: a second try never has the stash in the same place, and one seed is one hour")
{
	std::set<int> Places;
	for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
	{
		const FHour First = NewHour(Data(), Seed);
		const FHour Second = NewHour(Data(), Seed, First.Hide);
		EXPECT_TRUE(First.Hide >= 0 && First.Hide < Data().HideCount && Second.Hide >= 0 && Second.Hide < Data().HideCount && Second.Hide != First.Hide, "somewhere else this time");
		EXPECT_TRUE(NewHour(Data(), Seed).Hide == First.Hide, "the same seed is the same hour");
		Places.insert(First.Hide);
	}
	EXPECT_TRUE(static_cast<int>(Places.size()) == Data().HideCount, "and every place gets its turn");
}

SIM_TEST("deputy: every hiding place has a lead that gives it away, and only that one does")
{
	for (int Hide = 0; Hide < Data().HideCount; ++Hide)
	{
		const std::string& Name = Tables().HideNames[static_cast<std::size_t>(Hide)];
		FHour Now = Hour(Name);
		std::vector<int> Told;
		const auto Heard = [&Told, &Now](const FNews& News, int Lead)
		{
			if (News.bTell)
			{
				Told.push_back(Lead);
			}
			EXPECT_TRUE(Now.bKnowsSpot == !Told.empty(), "what was told is known");
		};
		FNews News;
		Do(Now, "Bin", News);
		Heard(News, Lead("Bin"));
		Do(Now, "Neighbor_2D", News);
		Heard(News, Lead("Neighbor_2D"));
		Knock(Now, Data(), Lead("Knock_1B"), Lead("Tip_1B"), News);
		Heard(News, Lead("Knock_1B"));
		GoHome(Now);
		Do(Now, "Brewer_1B", News);
		Heard(News, Lead("Brewer_1B"));
		KnockAt2C(Now);
		Show(Now, "NoGarden", "Bin", News);
		Heard(News, Lead("Lie_2C"));
		EXPECT_TRUE(Told == std::vector<int>({ Data().Hides[Hide].ToldBy }), Name + " is given away once, by the lead its row names");
	}
}
