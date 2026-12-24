// Automated tests for play after an arrest (CustodyModel.h). They read the real tables in
// Data/Custody and Data/Law, so they also check that the tuned numbers still keep the
// promises of docs/design/after-the-arrest.md: there's always a free way out, the judge's odds
// are on screen before you choose, and the week you had decides the rung you end on.
// Run them with: bash Tools/test-sim.sh
//
// The table of 20 typical endings in the design is read from the page itself and played
// through the model hour by hour, so the page, Tools/caught.py and this code can't drift
// apart.

#include "CustodyData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Custody/CustodyModel.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

using namespace CustodySim;
using CaseSim::ECaught;

// The save copies it as it is, so it must stay plain data.
static_assert(std::is_trivially_copyable_v<FCustody>, "FCustody must stay plain data so saves can copy it");

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FCustodyDataLoad& Load(const std::string& Stage = "Stage2")
	{
		static std::map<std::string, SimTest::FCustodyDataLoad> Loads;
		const auto Found = Loads.find(Stage);
		return Found != Loads.end() ? Found->second : (Loads[Stage] = SimTest::LoadCustodyData(Root() + "/Data", Stage));
	}

	// The case file's numbers with no broken paperwork, so every strength is exact.
	const CaseSim::FData& CaseRules(const std::string& Stage = "Stage2")
	{
		static std::map<std::string, CaseSim::FData> Loads;
		const auto Found = Loads.find(Stage);
		if (Found != Loads.end())
		{
			return Found->second;
		}
		CaseSim::FData Data = SimTest::LoadCaseData(Root() + "/Data", Stage).Data;
		Data.Rules.SkippedStepChance = 0.f;
		Data.Rules.CustodyGapChance = 0.f;
		return Loads[Stage] = Data;
	}

	constexpr CaseSim::FLink Me{ CaseSim::ELinkKind::Person, 1 };
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 10 };

	FMinute At(int Day, int Hour, int Minute = 0)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(Hour) * MinutesPerHour + Minute;
	}

	// The evidence of a typical case, as Tools/caught.py lists it.
	using FEvidenceList = std::vector<std::pair<EEvidence, float>>;
	const FEvidenceList TwoSales = { { EEvidence::UndercoverBuy, 40.f }, { EEvidence::SmellComplaint, 6.f }, { EEvidence::NeighborTip, 3.f } };
	const FEvidenceList ThreeSales = { { EEvidence::UndercoverBuy, 60.f }, { EEvidence::SmellComplaint, 6.f }, { EEvidence::NeighborTip, 3.f } };
	const FEvidenceList Raid = { { EEvidence::UndercoverBuy, 40.f }, { EEvidence::SmellComplaint, 9.f }, { EEvidence::NeighborTip, 3.f },
		{ EEvidence::ProductSeized, 40.f }, { EEvidence::GrowSeized, 40.f }, { EEvidence::PackagingSeized, 15.f } };
	const FEvidenceList RaidWarrant = { { EEvidence::UndercoverBuy, 35.f }, { EEvidence::SmellComplaint, 7.f }, { EEvidence::NeighborTip, 1.6f } };

	// One player, their case and their way through it.
	struct FRun
	{
		const SimTest::FCustodyDataLoad& Rows;
		const CaseSim::FData& CaseData;
		CaseSim::FCase Case;
		FCustody Custody;
		FCents Cash = 0;
		FEvents Events;
		FHelpers Helpers;

		explicit FRun(const std::string& Stage = "Stage2", std::uint64_t Seed = 1)
			: Rows(Load(Stage)), CaseData(CaseRules(Stage)), Case(CaseSim::NewCase(CaseData, Seed, Me, Home, At(10, 9))), Custody(NewCustody(Seed, At(10, 9)))
		{
		}

		const FData& Data() const { return Rows.Data; }
		FFile File() { return FFile{ Case, CaseData }; }
		FFile File() const { return FFile{ const_cast<CaseSim::FCase&>(Case), CaseData }; }

		// Evidence that goes straight to court, as an arrest leaves it.
		int PutInCourt(const FEvidenceList& Evidence, const FEvidenceList& Warrant)
		{
			const int Number = Case.CaseNumber++;
			++Case.Arrests;
			int Search = 0;
			const auto AddItem = [&](EEvidence Kind, float Strength, int LedBy)
			{
				CaseSim::FItem& Item = Case.Items[Case.ItemCount++];
				Item = CaseSim::FItem{};
				Item.Id = Case.NextItemId++;
				Item.CaseNumber = Number;
				Item.Kind = Kind;
				Item.Strength = Strength;
				Item.AddedAtMinute = Custody.Minute;
				Item.LastAtMinute = Custody.Minute;
				Item.Links[0] = Me;
				Item.LinkCount = 1;
				Item.LedBy = LedBy;
				Item.Basis = LedBy ? CaseSim::EBasis::Warrant : CaseSim::EBasis::Report;
				Item.bConfirmed = true;
				Item.bWithCourt = true;
				return Item.Id;
			};
			if (!Warrant.empty())
			{
				Search = AddItem(EEvidence::SearchRecord, 0.f, 0);
				CaseSim::FSearchMade& Made = Case.Searches[Case.SearchCount++];
				Made = CaseSim::FSearchMade{};
				Made.Item = Search;
				Made.Ruling.Result = CaseSim::ERuling::Approved;
				Made.Ruling.Needed = CaseData.Rules.ProbableCauseAt;
				for (const auto& [Kind, Weight] : Warrant)
				{
					Made.Ruling.Kinds[Made.Ruling.ItemCount] = Kind;
					Made.Ruling.Weights[Made.Ruling.ItemCount++] = Weight;
				}
			}
			for (const auto& [Kind, Strength] : Evidence)
			{
				AddItem(Kind, Strength, (Kind >= EEvidence::ProductSeized && Kind <= EEvidence::PhoneSeized) || Kind == EEvidence::NotebookSeized ? Search : 0);
			}
			return Number;
		}

		// The report of an arrest on this evidence, and the booking.
		EResult Arrest(const FEvidenceList& Evidence, const FEvidenceList& Warrant = {}, const FPast& Past = {}, int PriorArrests = 0)
		{
			const int Number = PutInCourt(Evidence, Warrant);
			CaseSim::FArrestReport Report = CaseSim::CourtReview(Case, CaseData, Number);
			Report.Caught = ECaught::Bail;
			Report.PriorArrests = PriorArrests;
			for (int Index = 0; Index < Case.ItemCount && !Report.bHeld; ++Index)
			{
				// Too little to hold you: the file stays with the detective.
				Case.Items[Index].bWithCourt = Case.Items[Index].bWithCourt && Case.Items[Index].CaseNumber != Number;
			}
			return Book(Custody, File(), Data(), Report, Past, Events);
		}

		EResult Choose(const std::string& Route) { return ChooseRoute(Custody, File(), Data(), Rows.Route(Route), Helpers, Cash, Events); }
		void Go(FMinute Minute) { AdvanceTo(Custody, File(), Data(), Minute, Cash, Events); }
		// To an hour of a day of the week on bail, or of the sentence at home.
		void GoTo(int Day, int Hour, int Minute = 0) { Go(At(Custody.Terms.FirstDay + Day - 1, Hour, Minute)); }
		EResult Spot(EEvidence Kind) { return WorkSpot(Custody, File(), Data(), Kind, Cash); }
		EResult Work(const std::string& Row) { return DoWork(Custody, Data(), Rows.Work(Row), Cash); }
		EResult Arrive() { return ArriveAtCourt(Custody, File(), Data(), Cash, Events); }
		EResult Deal(EDeal Which) { return TakeDeal(Custody, File(), Data(), Which, Cash, Events); }
		EResult Plead() { return PleadGuilty(Custody, File(), Data(), Cash, Events); }
		EResult Prove() { return ProveIt(Custody, File(), Data(), Cash, Events); }
		int Points() const { return JudgesView(Custody, Data()).Points; }
		float Strength() const { return CaseSim::CourtFile(Case, CaseData, Custody.Docket.CaseNumber).Split.Total; }

		int Count(EEventType Type) const
		{
			return static_cast<int>(std::count_if(Events.begin(), Events.end(), [Type](const FEvent& Event) { return Event.Type == Type; }));
		}
		const FEvent* Last(EEventType Type) const
		{
			for (size_t Index = Events.size(); Index > 0; --Index)
			{
				if (Events[Index - 1].Type == Type)
				{
					return &Events[Index - 1];
				}
			}
			return nullptr;
		}
		std::string Title(const FSentence& Sentence) const
		{
			return Sentence.Row < 0 ? "nothing" : Rows.LadderTitles[static_cast<size_t>(Sentence.Row)];
		}
		// The name of the sentence that was given.
		std::string Given() const
		{
			const FEvent* Event = Last(EEventType::Sentenced);
			return Event ? Rows.LadderNames[static_cast<size_t>(Event->Index)] : "none";
		}
	};

	constexpr FCents Dollars(int Amount) { return static_cast<FCents>(Amount) * 100; }

	FPast Helped(std::initializer_list<EHelp> Helps, int Ties = 0, int Speakers = 0)
	{
		FPast Past;
		for (const EHelp Help : Helps)
		{
			Past.bHelps[static_cast<int>(Help)] = true;
		}
		Past.Ties = Ties;
		Past.Speakers = Speakers;
		return Past;
	}

	// The same numbers, with one thing changed.
	template <typename TChange>
	FData With(TChange&& Change, const std::string& Stage = "Stage2")
	{
		FData Data = Load(Stage).Data;
		Change(Data);
		return Data;
	}

	int Problems(const FData& Data)
	{
		return ValidateData(Data, [](const char*, const char*) {});
	}

	std::vector<std::vector<std::string>> TableOfEndings()
	{
		std::ifstream File(Root() + "/docs/design/after-the-arrest.md");
		std::vector<std::vector<std::string>> Rows;
		bool bInside = false;
		for (std::string Line; std::getline(File, Line);)
		{
			if (Line.rfind("| Case | The week |", 0) == 0)
			{
				bInside = true;
				std::getline(File, Line); // the row of dashes
				continue;
			}
			if (bInside && (Line.empty() || Line[0] != '|'))
			{
				break;
			}
			if (bInside)
			{
				std::vector<std::string> Cells;
				std::stringstream Split(Line.substr(1));
				for (std::string Text; std::getline(Split, Text, '|');)
				{
					Text.erase(std::remove(Text.begin(), Text.end(), '*'), Text.end());
					const size_t First = Text.find_first_not_of(" \r");
					Cells.push_back(First == std::string::npos ? "" : Text.substr(First, Text.find_last_not_of(" \r") - First + 1));
				}
				Rows.push_back(Cells);
			}
		}
		return Rows;
	}
}

// ----- The tables

SIM_TEST("the custody tables load for every stage that has them, and every name in them is one the code knows")
{
	for (const char* Stage : { "Stage2", "Stage3", "Update2", "Update3" })
	{
		for (const std::string& Problem : Load(Stage).Problems)
		{
			EXPECT_TRUE(false, std::string(Stage) + ": " + Problem);
		}
		EXPECT_TRUE(Load(Stage).Data.Rules.bEnabled, "and the rules are on");
	}
	const FData& Stage2 = Load().Data;
	EXPECT_TRUE(!Stage2.RuleRows[static_cast<int>(ERule::AnkleMonitor)].bActive && Load("Stage3").Data.RuleRows[static_cast<int>(ERule::AnkleMonitor)].bActive,
		"the ankle monitor waits for stage 3");
	EXPECT_TRUE(!Load("Update3").Data.Ladder[Load("Update3").Rung("PrisonTwo")].bActive, "and prison for its own code");
}

SIM_TEST("a mistake in the custody numbers is reported by name")
{
	EXPECT_TRUE(Problems(Load().Data) == 0, "the real tables are fine");
	EXPECT_TRUE(Problems(FData{}) == 0, "and so is a stage with none");
	EXPECT_TRUE(FData{}.Calendar[static_cast<int>(ECalendar::HomeAgain)] == -1,
		"a table without HomeAgain leaves its place empty, not pointing at the first event");
	const std::vector<std::pair<const char*, FData>> Broken = {
		{ "no free way out", With([](FData& D) { D.Routes[Load().Route("WaitInside")].bActive = false; }) },
		{ "a bond that gives back more than it costs", With([](FData& D) { D.Routes[Load().Route("Bondsman")].ReturnedPercent = 50.f; }) },
		{ "a second payment with no day", With([](FData& D) { D.Routes[Load().Route("Bondsman")].PayLaterByDay = 0; }) },
		{ "odds that fall as the case grows", With([](FData& D) { D.Rules.GuiltyAtBeyondDoubtPercent = 20.f; }) },
		{ "odds that aren't a number", With([](FData& D) { D.Rules.GuiltyMinPercent = std::numeric_limits<float>::quiet_NaN(); }) },
		{ "help that makes evidence stronger", With([](FData& D) { D.Spots[0].KeepsShareHelped = 0.9f; }) },
		{ "a rung nobody can land on", With([](FData& D) { D.Ladder[Load().Rung("Fine")].bActive = false; }) },
		{ "no county", With([](FData& D) { for (FLadderRow& Row : D.Ladder) { Row.bActive = Row.bActive && Row.Kind != ESentence::County; } }) },
		{ "prison before it's built", With([](FData& D) { D.Ladder[Load().Rung("PrisonTwo")].bActive = true; }) },
		{ "a sentence at home with no days", With([](FData& D) { D.Ladder[Load().Rung("Probation")].Days = 0; }) },
		{ "a week with no rulings", With([](FData& D) { D.Calendar[1] = -1; }) },
		{ "no day you come home", With([](FData& D) { D.Calendar[static_cast<int>(ECalendar::HomeAgain)] = -1; }) },
		{ "court on the wrong day", With([](FData& D) { D.Rules.BailWeekDays = 6; }) },
		{ "no lawyer for the poor", With([](FData& D) { D.Lawyers[0].bActive = false; }) },
		{ "a letter that comes after itself", With([](FData& D) { D.Work[0].AfterWork = 0; }) },
		{ "a class nobody has to go to", With([](FData& D) { D.Work[Load().Work("EveningClass")].Appointments = 0; }) },
	};
	for (const auto& [What, Data] : Broken)
	{
		EXPECT_GT(Problems(Data), 0, What);
	}
}

SIM_TEST("with no custody rules an arrest books nobody, and nothing else does anything")
{
	const FData Off;
	FRun Run;
	const int Number = Run.PutInCourt(Raid, RaidWarrant);
	const CaseSim::FArrestReport Report = CaseSim::CourtReview(Run.Case, Run.CaseData, Number);
	const FCustody Before = Run.Custody;
	const int Items = Run.Case.ItemCount;
	Run.Cash = Dollars(500);
	EXPECT_TRUE(Book(Run.Custody, Run.File(), Off, Report, FPast{}, Run.Events) == EResult::Off, "no booking");
	EXPECT_TRUE(TakePhoto(Run.Custody, EFace::Blank) == EResult::NotNow && AnswerQuestion(Run.Custody, EAnswer::Lie) == EResult::NotNow, "no photo and no questions");
	EXPECT_TRUE(ChooseRoute(Run.Custody, Run.File(), Off, 0, Run.Helpers, Run.Cash, Run.Events) == EResult::NotNow, "no way out to choose");
	EXPECT_TRUE(DoWork(Run.Custody, Off, 0, Run.Cash) == EResult::Off && HireLawyer(Run.Custody, Off, 0) == EResult::Off, "no work and no lawyer");
	EXPECT_TRUE(KeepDuty(Run.Custody, Off, ERule::CheckIn) == EResult::NotYourRule && BreakRule(Run.Custody, Off, ERule::Curfew, Run.Events) == EResult::NotYourRule, "no rules");
	EXPECT_TRUE(ArriveAtCourt(Run.Custody, Run.File(), Off, Run.Cash, Run.Events) == EResult::NotNow && EndStay(Run.Custody, Run.File(), Off, Run.Cash, Run.Events) == EResult::Off, "no court");
	AdvanceTo(Run.Custody, Run.File(), Off, At(100, 0), Run.Cash, Run.Events);
	EXPECT_TRUE(Run.Events.empty() && Run.Cash == Dollars(500) && Run.Case.ItemCount == Items, "90 days pass and nothing happens");
	EXPECT_TRUE(Run.Custody.RandomState == Before.RandomState && Run.Custody.Minute == At(100, 0), "only the clock has moved");
}

// ----- The endings in the design

SIM_TEST("the 20 typical endings in docs/design/after-the-arrest.md come out of a week played hour by hour")
{
	const std::vector<std::vector<std::string>> Endings = TableOfEndings();
	EXPECT_TRUE(Endings.size() == 20, "the design has its table of 20");
	for (const std::vector<std::string>& Row : Endings)
	{
		if (Row.size() < 8)
		{
			EXPECT_TRUE(false, "a row of the table has eight cells");
			continue;
		}
		const std::string What = Row[0] + ", " + Row[1];
		const bool bRaid = Row[0].find("raid") != std::string::npos;
		const bool bSecond = Row[0].rfind("Second raid", 0) == 0;
		const bool bWorked = Row[1] != "No work, bad week";
		const bool bFull = Row[1].rfind("Full week", 0) == 0;
		const bool bHelped = Row[1] == "Full week, and it helped" || Row[1] == "Full week, own lawyer";

		FRun Run;
		Run.Cash = Dollars(100000);
		Run.Custody.Convictions = bSecond ? 1 : 0;
		const FPast Past = bHelped ? Helped({ EHelp::DoreenFriendly, EHelp::PipeBurst }) : FPast{};
		Run.Arrest(bRaid ? Raid : (Row[0].rfind("Two", 0) == 0 ? TwoSales : ThreeSales), bRaid ? RaidWarrant : FEvidenceList{}, Past, bSecond ? 1 : 0);
		if (Row[1] == "Full week, own lawyer")
		{
			HireLawyer(Run.Custody, Run.Data(), Run.Rows.Lawyer("Retained"));
		}
		EXPECT_TRUE(std::to_string(static_cast<long>(std::nearbyint(Run.Strength()))) == Row[2], What + ": strength at first is " + std::to_string(Run.Strength()));
		const FDealOffer Today = DealOffer(Run.Custody, Run.File(), Run.Data(), EDeal::Today);
		EXPECT_TRUE(Today.Why == EResult::Done && Run.Title(Today.Sentence) == Row[4], What + ": today's deal is " + Run.Title(Today.Sentence) + ", not " + Row[4]);

		Run.Choose("PayInFull");
		const auto Do = [&](EResult Result) { EXPECT_TRUE(Result == EResult::Done, What + ": the week's work gets done"); };
		if (bWorked)
		{
			Do(Run.Spot(EEvidence::SmellComplaint));
			Run.GoTo(2, 9);
			Do(Run.Spot(EEvidence::NeighborTip));
			Do(Run.Work("CourtClothes"));
			RentWasPaid(Run.Custody);
			if (bFull)
			{
				Run.GoTo(3, 9);
				Do(Run.Work("WriteAStatement"));
				Do(Run.Work("EveningClass"));
				Run.GoTo(4, 9);
				Do(Run.Work("EveningClass"));
			}
		}
		else
		{
			// Two broken rules that somebody noticed.
			const FData Seen = With([](FData& D) { D.RuleRows[static_cast<int>(ERule::StayAway)].NoticedPercent = 100.f; });
			BreakRule(Run.Custody, Seen, ERule::StayAway, Run.Events);
			Run.GoTo(2, 9);
			BreakRule(Run.Custody, Seen, ERule::StayAway, Run.Events);
		}
		Run.GoTo(5, 12);
		const int Points = !bWorked ? -2 : (bFull ? 6 : 3);
		EXPECT_TRUE(Run.Points() == Points, What + ": the judge's view is " + std::to_string(Run.Points()));
		const FDealOffer Midweek = DealOffer(Run.Custody, Run.File(), Run.Data(), EDeal::Midweek);
		EXPECT_TRUE(Midweek.Why == EResult::Done && Run.Title(Midweek.Sentence) == Row[5], What + ": the midweek call offers " + Run.Title(Midweek.Sentence) + ", not " + Row[5]);

		Run.GoTo(8, 8, 30);
		std::string Left = std::to_string(static_cast<long>(std::nearbyint(Run.Strength()))) + (Run.Count(EEventType::SearchFell) > 0 ? " (search fell)" : "");
		EXPECT_TRUE(Left == Row[3], What + ": after the rulings it is " + Left + ", not " + Row[3]);
		EXPECT_TRUE(Run.Arrive() == EResult::Done && Run.Custody.Phase == EPhase::InCourt, What + ": and it goes to court");
		// With a strong case there is no offer, so what's left is pleading guilty to what's there.
		const FDealOffer Steps = DealOffer(Run.Custody, Run.File(), Run.Data(), EDeal::CourthouseSteps);
		const FSentence Offered = Steps.Why == EResult::Done ? Steps.Sentence : SentenceIf(Run.Custody, Run.File(), Run.Data(), false);
		EXPECT_TRUE(Run.Title(Offered) == Row[6], What + ": the last offer is " + Run.Title(Offered) + ", not " + Row[6]);
		const std::string Odds = std::to_string(static_cast<long>(std::nearbyint(GuiltyChance(Run.Custody, Run.File(), Run.Data())))) + "%: "
			+ Run.Title(SentenceIf(Run.Custody, Run.File(), Run.Data(), true));
		EXPECT_TRUE(Odds == Row[7], What + ": making them prove it is " + Odds + ", not " + Row[7]);
	}
}

// ----- Booking

SIM_TEST("an arrest that nothing sticks to lets you go, and the file on it is closed")
{
	FRun Run;
	EXPECT_TRUE(Run.Arrest({ { EEvidence::NeighborTip, 12.f } }) == EResult::NothingToCharge, "a tip isn't enough to hold anyone");
	EXPECT_TRUE(Run.Custody.Phase == EPhase::Free && Run.Count(EEventType::LetGo) == 1 && Run.Count(EEventType::Takes) == 0, "you walk, with everything you own");
	// Enough to hold you, from four kinds of witness, and no crime any of it proves.
	FRun Odd;
	EXPECT_TRUE(Odd.Arrest({ { EEvidence::NeighborTip, 12.f }, { EEvidence::SmellComplaint, 15.f }, { EEvidence::WitnessStatement, 20.f }, { EEvidence::CustomerTalks, 16.f } })
		== EResult::NothingToCharge, "everybody knows, and nobody can say what you did");
	EXPECT_TRUE(Odd.Custody.Phase == EPhase::Free && Odd.Case.ItemCount == 0, "the file is closed");
}

SIM_TEST("an arrest books you, and everything on you and in the jar goes with what the bail column says")
{
	FRun Run;
	EXPECT_TRUE(Run.Arrest(Raid, RaidWarrant) == EResult::Done && Run.Custody.Phase == EPhase::Booked, "booked");
	const FEvent* Takes = Run.Last(EEventType::Takes);
	EXPECT_TRUE(Takes && Takes->From == ECaught::None && Takes->To == ECaught::Bail, "the Bail column applies");
	EXPECT_TRUE(Run.Custody.Docket.WorstCharge == 3 && Run.Custody.Docket.GaveAway == EEvidence::SmellComplaint, "intent to sell. The buyer counts most, and the smell is what somebody can do something about");
	FRun Only;
	Only.Arrest({ { EEvidence::UndercoverBuy, 60.f } });
	EXPECT_TRUE(Only.Custody.Docket.GaveAway == EEvidence::UndercoverBuy, "with nothing else in the file, it was the buyer");
	const CaseSim::FArrestReport Again = CaseSim::CourtReview(Run.Case, Run.CaseData, 1);
	EXPECT_TRUE(Book(Run.Custody, Run.File(), Run.Data(), Again, FPast{}, Run.Events) == EResult::NotNow, "nobody is booked twice at once");
}

SIM_TEST("the photo is this run's picture, three questions end early with a lawyer, and you get one guess and one call")
{
	FRun Run;
	EXPECT_TRUE(TakePhoto(Run.Custody, EFace::Smiling) == EResult::NotNow, "no camera at home");
	Run.Arrest(TwoSales);
	EXPECT_TRUE(TakePhoto(Run.Custody, EFace::None) == EResult::NoSuchThing && TakePhoto(Run.Custody, EFace::Smiling) == EResult::Done, "hold a face");
	EXPECT_TRUE(AnswerQuestion(Run.Custody, EAnswer::Dodge) == EResult::Done && AnswerQuestion(Run.Custody, EAnswer::Lawyer) == EResult::Done, "a dodge, then a lawyer");
	EXPECT_TRUE(AnswerQuestion(Run.Custody, EAnswer::Lie) == EResult::AlreadyDone && !Run.Custody.Docket.bLied, "and the questions are over");
	EXPECT_TRUE(GuessWhy(Run.Custody, EEvidence::Count) == EResult::NoSuchThing && GuessWhy(Run.Custody, EEvidence::NeighborTip) == EResult::Done, "a guess");
	EXPECT_TRUE(!Run.Custody.Docket.bGuessedRight && GuessWhy(Run.Custody, EEvidence::SmellComplaint) == EResult::AlreadyDone, "a wrong one, and there's only one");
	const auto Call = [&Run](const char* Who, bool bTake = false) { return MakeCall(Run.Custody, Run.Data(), Run.Rows.Call(Who), Run.Helpers, bTake, Run.Cash); };
	EXPECT_TRUE(Call("Nobody") == EResult::NoSuchThing && Call("Friend") == EResult::NoSuchThing, "a friend's phone rings from stage 3");
	EXPECT_TRUE(Call("Mom") == EResult::NoSuchThing && Call("Kai") == EResult::Done, "and so does Mom's. Kai's rings now");
	EXPECT_TRUE(Call("Lenny") == EResult::AlreadyDone, "one call");
	Run.Choose("Supervised");
	EXPECT_TRUE(Run.Custody.Photo == EFace::Smiling && TakePhoto(Run.Custody, EFace::Sorry) == EResult::NotNow, "that's the picture now");

	FRun Broke("Stage3");
	Broke.Arrest(TwoSales);
	EXPECT_TRUE(MakeCall(Broke.Custody, Broke.Data(), Broke.Rows.Call("Mom"), Broke.Helpers, true, Broke.Cash) == EResult::Done && Broke.Cash == Dollars(100), "Mom sends $100 she doesn't have");
	FRun Proud("Stage3");
	Proud.Arrest(TwoSales);
	EXPECT_TRUE(MakeCall(Proud.Custody, Proud.Data(), Proud.Rows.Call("Mom"), Proud.Helpers, false, Proud.Cash) == EResult::Done && Proud.Cash == 0, "you can say no to Mom");
	FRun Later("Update2");
	Later.Arrest(TwoSales);
	EXPECT_TRUE(MakeCall(Later.Custody, Later.Data(), Later.Rows.Call("Manager"), Later.Helpers, false, Later.Cash) == EResult::NobodyToHelp, "no manager without a crew");
	Later.Helpers.bCrew = true;
	EXPECT_TRUE(MakeCall(Later.Custody, Later.Data(), Later.Rows.Call("Manager"), Later.Helpers, false, Later.Cash) == EResult::Done, "and one with");
}

SIM_TEST("a public defender has time for three lines of the file, your own lawyer six, and a call can add more")
{
	const auto Lines = [](const char* Lawyer, const char* Call)
	{
		FRun Run;
		HireLawyer(Run.Custody, Run.Data(), Run.Rows.Lawyer(Lawyer));
		Run.Arrest(Raid, RaidWarrant);
		MakeCall(Run.Custody, Run.Data(), Run.Rows.Call(Call), Run.Helpers, false, Run.Cash);
		return QuestionsLeft(Run.Custody, Run.Data());
	};
	EXPECT_TRUE(Lines("PublicDefender", "Lenny") == 3 && Lines("PublicDefender", "PublicDefender") == 4 && Lines("PublicDefender", "Nadia") == 5, "three, four and five");
	EXPECT_TRUE(Lines("Retained", "Lenny") == 6, "six");
	FRun Run;
	Run.Arrest(Raid, RaidWarrant);
	const auto Ask = [&Run](EEvidence Kind) { return AskAbout(Run.Custody, Run.File(), Run.Data(), Kind); };
	EXPECT_TRUE(Ask(EEvidence::PhoneSeized) == EResult::NotInFile, "they never had your phone");
	EXPECT_TRUE(Ask(EEvidence::SmellComplaint) == EResult::Done && Ask(EEvidence::SmellComplaint) == EResult::AlreadyDone && QuestionsLeft(Run.Custody, Run.Data()) == 2, "asking twice costs nothing");
	EXPECT_TRUE(Ask(EEvidence::NeighborTip) == EResult::Done && Ask(EEvidence::GrowSeized) == EResult::Done && Ask(EEvidence::UndercoverBuy) == EResult::NoAppointments, "and then the time is up");
	EXPECT_TRUE(HireLawyer(Run.Custody, Run.Data(), Run.Rows.Lawyer("Yourself")) == EResult::NoSuchThing, "nobody defends themselves before Update 3");
}

// ----- The hearing

SIM_TEST("bail is added up line by line: the charges, earlier arrests, a missed court day, then ties to the town")
{
	FRun First;
	First.Arrest(Raid, RaidWarrant);
	const FBailSheet Plain = BailSheet(First.Custody, First.Data());
	EXPECT_TRUE(Plain.Charges == Dollars(15000) && Plain.Total == Dollars(15000) && Plain.ForPriors == 0 && Plain.OffForTies == 0, "a first raid is $15,000");
	FRun Ash;
	Ash.Arrest(Raid, RaidWarrant, Helped({}, 2));
	EXPECT_TRUE(BailSheet(Ash.Custody, Ash.Data()).Total == Dollars(12000), "rent on time and a friend make it $12,000, as in the design");
	FRun Known;
	Known.Custody.bEverMissedCourt = true;
	Known.Arrest(Raid, RaidWarrant, Helped({}, 9), 2);
	const FBailSheet Sheet = BailSheet(Known.Custody, Known.Data());
	EXPECT_TRUE(Sheet.ForPriors == Dollars(15000) && Sheet.ForMissedCourt == Dollars(30000), "two earlier arrests double it, and a missed day doubles that");
	EXPECT_TRUE(Sheet.OffForTies == Dollars(18000) && Sheet.Total == Dollars(42000), "ties take off 30% at most, however many there are");
}

SIM_TEST("each way out has its price, says why it's closed, and waiting inside never is")
{
	FRun Run;
	Run.Arrest(Raid, RaidWarrant);
	const auto Offer = [](const FRun& Of, const char* Route) { return RouteOffer(Of.Custody, Of.Data(), Of.Rows.Route(Route), Of.Helpers, Of.Cash); };
	const FRouteOffer Full = Offer(Run, "PayInFull");
	EXPECT_TRUE(Full.Why == EResult::NotEnoughMoney && Full.Now == Dollars(15000) && Full.Back == Dollars(15000) && Full.Later == 0, "all of it, and all of it back");
	const FRouteOffer Bond = Offer(Run, "Bondsman");
	EXPECT_TRUE(Bond.Now == Dollars(375) && Bond.Later == Dollars(1125) && Bond.Back == 0, "$375 now, $1,125 before court, and you never see it again");
	EXPECT_TRUE(Offer(Run, "Supervised").Why == EResult::Done && Offer(Run, "WaitInside").Why == EResult::Done, "two ways are free");
	EXPECT_TRUE(Offer(Run, "FriendsPay").Why == EResult::NoSuchThing, "friends can pay from stage 3");
	EXPECT_TRUE(Run.Choose("PayInFull") == EResult::NotEnoughMoney && Run.Custody.Phase == EPhase::Booked, "no money, no way out that way");

	FRun Regular;
	Regular.Arrest(Raid, RaidWarrant, FPast{}, 2);
	EXPECT_TRUE(Offer(Regular, "Supervised").Why == EResult::TooManyArrests && Offer(Regular, "WaitInside").Why == EResult::Done, "a third arrest closes supervised release");
	FRun Called;
	Called.Arrest(Raid, RaidWarrant);
	MakeCall(Called.Custody, Called.Data(), Called.Rows.Call("Bondsman"), Called.Helpers, false, Called.Cash);
	EXPECT_TRUE(Offer(Called, "Bondsman").Now == 25125 && Offer(Called, "Bondsman").Later == Dollars(1125), "Night Heron takes a third off the first payment");

	FRun Friends("Stage3");
	Friends.Arrest(Raid, RaidWarrant);
	Friends.Cash = Dollars(20000);
	EXPECT_TRUE(Offer(Friends, "FriendsPay").Why == EResult::NobodyToHelp, "alone in the game");
	Friends.Helpers.bFriend = true;
	EXPECT_TRUE(Offer(Friends, "FriendsPay").Why == EResult::Done, "and with a friend in it");
	// A kilogram: trafficking.
	FRun Big;
	Big.PutInCourt(Raid, RaidWarrant);
	for (int Index = 0; Index < Big.Case.ItemCount; ++Index)
	{
		Big.Case.Items[Index].Grams = Big.Case.Items[Index].Kind == EEvidence::ProductSeized ? 1200.f : 0.f;
	}
	const CaseSim::FArrestReport Report = CaseSim::CourtReview(Big.Case, Big.CaseData, 1);
	Book(Big.Custody, Big.File(), Big.Data(), Report, FPast{}, Big.Events);
	EXPECT_TRUE(Big.Custody.Docket.WorstCharge == 4 && Offer(Big, "Supervised").Why == EResult::TooSerious && Offer(Big, "WaitInside").Why == EResult::Done, "too serious for supervised release");
	EXPECT_TRUE(DealOffer(Big.Custody, Big.File(), Big.Data(), EDeal::Today).Why == EResult::TooSerious, "and for a deal today");
}

SIM_TEST("today's deal ends it on the spot, one rung down")
{
	FRun Run;
	Run.Arrest(TwoSales);
	const FDealOffer Offer = DealOffer(Run.Custody, Run.File(), Run.Data(), EDeal::Today);
	EXPECT_TRUE(Offer.RungsDown == 1 && Offer.Sentence.StepCount == 2 && Offer.Sentence.Steps[1].Factor == EFactor::Count && Offer.Sentence.Steps[1].Rungs == -1, "a serious charge, one off");
	EXPECT_TRUE(Run.Deal(EDeal::Today) == EResult::Done && Run.Given() == "CountyWeekend" && Run.Custody.Phase == EPhase::InsideCounty, "a long weekend");
	EXPECT_TRUE(Run.Case.ItemCount == 0 && Run.Custody.Docket.CaseNumber == 0, "and the case is over");
	EXPECT_TRUE(Run.Deal(EDeal::Today) == EResult::NoOffer, "once");
}

// ----- The week

SIM_TEST("a week has 13 appointments, a right guess adds one, and an unused one is gone by morning")
{
	for (const bool bRight : { false, true })
	{
		FRun Run;
		Run.Arrest(TwoSales);
		GuessWhy(Run.Custody, bRight ? EEvidence::SmellComplaint : EEvidence::NeighborTip);
		Run.Choose("Supervised");
		int Total = 0;
		for (int Day = 1; Day <= 8; ++Day)
		{
			Run.GoTo(Day, Day == 1 ? 9 : 7);
			Total += AppointmentsLeft(Run.Custody, Run.Data());
		}
		EXPECT_TRUE(Total == (bRight ? 14 : 13), "13, or 14 for a right guess: " + std::to_string(Total));
	}
	FRun Run;
	Run.Arrest(TwoSales);
	Run.Choose("Supervised");
	EXPECT_TRUE(Run.Work("OddJob") == EResult::Done && Run.Work("OddJob") == EResult::NoAppointments && Run.Cash == Dollars(70), "one shift on the day you get out");
	Run.GoTo(3, 9);
	EXPECT_TRUE(Run.Work("OddJob") == EResult::Done && Run.Work("OddJob") == EResult::Done && Run.Work("OddJob") == EResult::NoAppointments, "yesterday's two aren't kept");
}

SIM_TEST("a weak spot costs its appointments and its price once, and what has none says so")
{
	FRun Run;
	Run.Arrest({ { EEvidence::UndercoverBuy, 40.f }, { EEvidence::UtilityRecords, 10.f }, { EEvidence::SmellComplaint, 6.f } });
	EXPECT_TRUE(Run.Spot(EEvidence::SmellComplaint) == EResult::NotNow, "not from the cell");
	Run.Choose("Supervised");
	EXPECT_TRUE(Run.Spot(EEvidence::UtilityRecords) == EResult::NotEnoughMoney && AppointmentsLeft(Run.Custody, Run.Data()) == 1, "an electrician wants $40, and asking is free");
	EXPECT_TRUE(Run.Spot(EEvidence::UndercoverBuy) == EResult::NoWeakSpot && Run.Spot(EEvidence::PhoneSeized) == EResult::NotInFile, "he's proud of the tape");
	Run.Cash = Dollars(50);
	EXPECT_TRUE(Run.Spot(EEvidence::UtilityRecords) == EResult::Done && Run.Cash == Dollars(10) && SpotReady(Run.Custody, Run.Data(), EEvidence::UtilityRecords), "the letter is written");
	Run.GoTo(2, 9);
	EXPECT_TRUE(Run.Spot(EEvidence::UtilityRecords) == EResult::AlreadyDone, "once is enough");
	Run.GoTo(6, 16);
	EXPECT_TRUE(Run.Spot(EEvidence::SmellComplaint) == EResult::NotNow, "after the rulings it's too late");

	FRun Books("Stage3");
	Books.Arrest({ { EEvidence::UndercoverBuy, 40.f }, { EEvidence::FrontAudit, 20.f }, { EEvidence::NeighborTip, 6.f } });
	Books.Cash = Dollars(200);
	Books.Choose("Supervised");
	EXPECT_TRUE(Books.Spot(EEvidence::FrontAudit) == EResult::Done && Books.Cash == Dollars(80) && !SpotReady(Books.Custody, Books.Data(), EEvidence::FrontAudit), "the accountant needs two sessions");
	Books.GoTo(2, 9);
	EXPECT_TRUE(Books.Spot(EEvidence::FrontAudit) == EResult::Done && Books.Cash == Dollars(80) && SpotReady(Books.Custody, Books.Data(), EEvidence::FrontAudit), "and is paid once");
}

SIM_TEST("supervised release asks for two check-ins, each in its own half of the week, and a missed one is a strike")
{
	FRun Run;
	Run.Arrest(TwoSales);
	Run.Choose("Supervised");
	EXPECT_TRUE(DutyTimes(Run.Custody, Run.Data(), ERule::CheckIn) == 2 && DutyDeadline(Run.Custody, Run.Data(), ERule::CheckIn, 1) == 4
		&& DutyDeadline(Run.Custody, Run.Data(), ERule::CheckIn, 2) == 7, "by the end of day 4, and of day 7");
	const auto Keep = [&Run](ERule Rule) { return KeepDuty(Run.Custody, Run.Data(), Rule); };
	EXPECT_TRUE(Keep(ERule::Classes) == EResult::NotYourRule && Keep(ERule::Curfew) == EResult::NotYourRule, "nobody asked for a class");
	Run.GoTo(2, 7);
	EXPECT_TRUE(Keep(ERule::CheckIn) == EResult::NotNow, "the office opens at nine");
	Run.GoTo(2, 9);
	EXPECT_TRUE(Keep(ERule::CheckIn) == EResult::Done && AppointmentsLeft(Run.Custody, Run.Data()) == 1 && Keep(ERule::CheckIn) == EResult::AlreadyDone, "it takes an appointment, and one can't be done early");
	Run.GoTo(7, 23);
	EXPECT_TRUE(Run.Custody.Terms.Strikes == 0, "still nothing broken");
	Run.GoTo(8, 1);
	const FEvent* Strike = Run.Last(EEventType::Strike);
	EXPECT_TRUE(Run.Custody.Terms.Strikes == 1 && Strike && Strike->Rule == ERule::CheckIn, "the second one was never kept");
}

SIM_TEST("the bondsman calls once a day at any hour, and two calls you don't pick up are one strike")
{
	FRun Run;
	Run.Cash = Dollars(1500);
	Run.Arrest(Raid, RaidWarrant);
	Run.Choose("Bondsman");
	EXPECT_TRUE(Run.Cash == Dollars(1125) && Run.Custody.Docket.StillToPay == Dollars(1125), "a quarter of the bond down");
	EXPECT_TRUE(PayBond(Run.Custody, Run.Cash) == EResult::Done && Run.Cash == 0 && PayBond(Run.Custody, Run.Cash) == EResult::NotNow, "and the rest when you have it");
	std::set<int> Hours;
	int Calls = 0;
	for (FMinute Minute = Run.Custody.Minute; Minute < At(Run.Custody.Terms.FirstDay + 7, 0); Minute += 30)
	{
		Run.Go(Minute);
		if (Run.Custody.Terms.bCallRinging)
		{
			EXPECT_TRUE(AnswerBondCall(Run.Custody) == EResult::Done, "you pick up");
			Hours.insert(CaseSim::HourOfDay(Minute));
			++Calls;
		}
	}
	EXPECT_TRUE(Calls == 7 && Run.Custody.Terms.Strikes == 0 && Hours.size() > 2, "seven friendly calls: " + std::to_string(Calls));
	EXPECT_TRUE(*Hours.begin() >= 8 && *Hours.rbegin() < 22, "never before eight or after ten");

	FRun Deaf;
	Deaf.Cash = Dollars(1500);
	Deaf.Arrest(Raid, RaidWarrant);
	Deaf.Choose("Bondsman");
	PayBond(Deaf.Custody, Deaf.Cash);
	Deaf.GoTo(3, 0);
	EXPECT_TRUE(Deaf.Count(EEventType::RuleBroken) == 2 && Deaf.Custody.Terms.Strikes == 1, "two missed, one strike");
	Deaf.GoTo(8, 0);
	EXPECT_TRUE(Deaf.Custody.Phase == EPhase::WaitingInside && Deaf.Count(EEventType::Revoked) == 1, "six missed, and you're back in");
	EXPECT_TRUE(Deaf.Last(EEventType::Revoked)->Minute < At(Deaf.Custody.Terms.FirstDay + 6, 0), "on day 6");
}

SIM_TEST("an appointment takes two hours: a late class is home by curfew, and the bondsman's call comes along")
{
	FRun Run;
	EXPECT_TRUE(BackAt(Run.Custody, Run.Data()) == Run.Custody.Minute + 2 * MinutesPerHour && BackAt(Run.Custody, Run.Data(), 0) == Run.Custody.Minute, "two hours, and none for a rule kept at home");
	EXPECT_TRUE(BackAt(Run.Custody, FData{}) == Run.Custody.Minute, "none before its stage");
	const int Curfew = Run.Data().RuleRows[static_cast<int>(ERule::Curfew)].FromHour;
	for (const ERule Rule : { ERule::CheckIn, ERule::Classes })
	{
		Run.Custody.Minute = At(20, Run.Data().RuleRows[static_cast<int>(Rule)].ToHour) - 1;
		EXPECT_TRUE(BackAt(Run.Custody, Run.Data()) <= At(20, Curfew), "out the door at the last minute, and home before curfew");
	}

	// Out twice a day, picking up wherever the call finds you.
	FRun Bond;
	Bond.Cash = Dollars(1500);
	Bond.Arrest(Raid, RaidWarrant);
	Bond.Choose("Bondsman");
	PayBond(Bond.Custody, Bond.Cash);
	int Away = 0;
	const auto Hourly = [&Bond, &Away](FMinute Until, bool bOut)
	{
		while (Bond.Custody.Minute < Until)
		{
			Bond.Go(std::min(Until, Bond.Custody.Minute + MinutesPerHour));
			Away += AnswerBondCall(Bond.Custody) == EResult::Done && bOut ? 1 : 0;
		}
	};
	for (int Day = 2; Day <= 7; ++Day)
	{
		for (const int Hour : { 9, 13 })
		{
			Hourly(At(Bond.Custody.Terms.FirstDay + Day - 1, Hour), false);
			EXPECT_TRUE(Bond.Work(Day <= 3 ? "OddJob" : Day <= 4 ? "HelpOut" : Day <= 5 ? "AskForALetter" : "WriteAStatement") != EResult::NoAppointments, "one in the morning, one in the afternoon");
			Hourly(BackAt(Bond.Custody, Bond.Data()), true);
		}
	}
	EXPECT_TRUE(Away > 0 && Bond.Custody.Terms.Strikes == 0 && Bond.Count(EEventType::RuleBroken) == 0, "nobody misses a call by being out: " + std::to_string(Away) + " came while they were");
}

SIM_TEST("missing the bond's second payment is a strike with supervised release's rules on top, and paying late lifts only the debt")
{
	FRun Run;
	Run.Cash = Dollars(400);
	Run.Arrest(Raid, RaidWarrant);
	Run.Choose("Bondsman");
	const FData Quiet = With([](FData& D) { D.RuleRows[static_cast<int>(ERule::BondCalls)].bActive = false; });
	AdvanceTo(Run.Custody, Run.File(), Quiet, At(Run.Custody.Terms.FirstDay + 4, 23), Run.Cash, Run.Events);
	EXPECT_TRUE(Run.Custody.Terms.Strikes == 0 && !RuleApplies(Run.Custody, Quiet, ERule::Curfew), "until the end of day 5");
	AdvanceTo(Run.Custody, Run.File(), Quiet, At(Run.Custody.Terms.FirstDay + 5, 0), Run.Cash, Run.Events);
	EXPECT_TRUE(Run.Custody.Terms.Strikes == 1 && Run.Last(EEventType::PaymentMissed)->Amount == Dollars(1125), "then it's a strike");
	EXPECT_TRUE(RuleApplies(Run.Custody, Quiet, ERule::Curfew) && RuleApplies(Run.Custody, Quiet, ERule::CheckIn), "and a curfew, check-ins and deputies");
	Run.Cash = Dollars(2000);
	EXPECT_TRUE(PayBond(Run.Custody, Run.Cash) == EResult::Done && RuleApplies(Run.Custody, Quiet, ERule::Curfew), "they keep the rules on");
}

SIM_TEST("deputies come twice in a supervised week, in the evening, once in each half")
{
	std::set<FMinute> When;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FRun Run("Stage2", Seed);
		Run.Arrest(TwoSales);
		Run.Choose("Supervised");
		Run.GoTo(8, 0);
		std::vector<int> Days;
		for (const FEvent& Event : Run.Events)
		{
			if (Event.Type == EEventType::DeputyVisit)
			{
				const int Hour = CaseSim::HourOfDay(Event.Minute);
				EXPECT_TRUE(Hour >= 17 && Hour < 22, "between five and ten in the evening");
				Days.push_back(CaseSim::DayOf(Event.Minute) - 9);
				When.insert(Event.Minute);
			}
		}
		// Missed check-ins never send anybody back in on their own.
		EXPECT_TRUE(Days.size() == 2 && Days[0] <= 4 && Days[1] >= 5, "one by day 4 and one after, run " + std::to_string(Seed));
	}
	EXPECT_GT(static_cast<int>(When.size()), 20, "and nobody can tell when");
}

SIM_TEST("a broken rule only counts when somebody notices, once a day at most, and the curfew starts at ten")
{
	int Noticed = 0;
	constexpr int Runs = 2000;
	for (std::uint64_t Seed = 1; Seed <= Runs; ++Seed)
	{
		FRun Run("Stage2", Seed);
		Run.Arrest(TwoSales);
		Run.Choose("Supervised");
		EXPECT_TRUE(BreakRule(Run.Custody, Run.Data(), ERule::Curfew, Run.Events) == EResult::NotNow, "a visitor at nine in the morning is nobody's business");
		Run.GoTo(1, 23);
		BreakRule(Run.Custody, Run.Data(), ERule::Curfew, Run.Events);
		Noticed += Run.Custody.Terms.Strikes;
	}
	EXPECT_NEAR(static_cast<double>(Noticed) / Runs, 0.40, 0.03, "four late visitors in ten are noticed");
	FRun Run;
	const FData Eyes = With([](FData& D) { D.RuleRows[static_cast<int>(ERule::StayAway)].NoticedPercent = 100.f; });
	Run.Arrest(TwoSales);
	Run.Cash = Dollars(20000);
	Run.Choose("PayInFull");
	EXPECT_TRUE(BreakRule(Run.Custody, Eyes, ERule::CheckIn, Run.Events) == EResult::NotYourRule && BreakRule(Run.Custody, Eyes, ERule::Curfew, Run.Events) == EResult::NotYourRule, "money buys fewer rules");
	BreakRule(Run.Custody, Eyes, ERule::StayAway, Run.Events);
	BreakRule(Run.Custody, Eyes, ERule::StayAway, Run.Events);
	EXPECT_TRUE(Run.Custody.Terms.Strikes == 1, "twice in a day is one strike");
	Run.GoTo(2, 9);
	BreakRule(Run.Custody, Eyes, ERule::StayAway, Run.Events);
	EXPECT_TRUE(Run.Custody.Phase == EPhase::OnBail, "two is a bad week");
	Run.GoTo(3, 9);
	BreakRule(Run.Custody, Eyes, ERule::StayAway, Run.Events);
	EXPECT_TRUE(Run.Custody.Phase == EPhase::WaitingInside && Run.Custody.Terms.Strikes == 3, "three sends you back in until court");
	EXPECT_TRUE(AppointmentsLeft(Run.Custody, Run.Data()) == 0 && Run.Last(EEventType::Takes)->To == ECaught::Jail, "with no appointments, and the Jail column on what you left behind");
}

SIM_TEST("the judge sees rent paid, steady work, rules kept, lies and new trouble without being told")
{
	FRun Run;
	Run.Arrest(TwoSales, {}, Helped({}, 1, 1));
	EXPECT_TRUE(Run.Points() == 0, "nothing on the sheet yet");
	Run.Choose("Supervised");
	EXPECT_TRUE(Run.Points() == 1, "no strikes so far");
	EXPECT_TRUE(Run.Work("OddJob") == EResult::Done, "a shift");
	RentWasPaid(Run.Custody);
	Run.GoTo(2, 9);
	Run.Work("OddJob");
	EXPECT_TRUE(Run.Points() == 2, "the rent counts, and two shifts don't yet");
	Run.Work("OddJob");
	EXPECT_TRUE(Run.Points() == 3, "a third makes it steady work");
	EXPECT_TRUE(DoWork(Run.Custody, Run.Data(), Run.Rows.Work("RentPaid"), Run.Cash) == EResult::NoSuchThing, "nobody can work on being noticed");
	Run.GoTo(3, 9);
	EXPECT_TRUE(Run.Work("AskForALetter") == EResult::Done && Run.Work("AskForALetter") == EResult::NobodyToHelp && Run.Points() == 4, "one person would speak for you");
	EXPECT_TRUE(Run.Work("CourtClothes") == EResult::Done && Run.Cash == Dollars(185), "a jacket for $25");
	Run.GoTo(4, 9);
	EXPECT_TRUE(Run.Work("CourtClothes") == EResult::AlreadyDone && KeepDuty(Run.Custody, Run.Data(), ERule::CheckIn) == EResult::Done, "one jacket is enough");
	const int Good = Run.Points();
	// The same hallway, again: twice in the file, and the judge counts two at most.
	for (int Time = 0; Time < 3; ++Time)
	{
		CaseSim::RecordEvidence(Run.Case, Run.CaseData, EEvidence::PatrolSighting, 1.f, Home, CaseSim::EBasis::PlainView, 0);
		CaseSim::RecordEvidence(Run.Case, Run.CaseData, EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
		for (int Hour = 0; Hour < 48; ++Hour)
		{
			CaseSim::AdvanceGameHour(Run.Case, Run.CaseData);
		}
		Run.Case.Items[Run.Case.ItemCount - 1].AddedAtMinute = Run.Custody.Minute;
	}
	Run.Go(Run.Custody.Minute + MinutesPerHour);
	EXPECT_TRUE(Run.Custody.Docket.SeenAgain >= 1 && Run.Points() == Good - std::min(2, Run.Custody.Docket.SeenAgain), "new sightings at home count against you");

	FRun Liar;
	Liar.Arrest(TwoSales);
	AnswerQuestion(Liar.Custody, EAnswer::Lie);
	Liar.Choose("WaitInside");
	EXPECT_TRUE(Liar.Points() == 0, "no rules inside, so none of them kept, and the lie isn't found yet");
	Liar.GoTo(6, 15);
	EXPECT_TRUE(Liar.Points() == -1 && Liar.Count(EEventType::LieFound) == 1, "by the rulings it is");
}

SIM_TEST("things happen on their days, and the small ones only where they fit")
{
	const auto Seen = [](const FRun& Run, const char* Name)
	{
		int Times = 0;
		for (const FEvent& Event : Run.Events)
		{
			Times += Event.Type == EEventType::Calendar && Event.Index == Run.Rows.Event(Name) ? 1 : 0;
		}
		return Times;
	};
	std::map<std::string, int> Small;
	for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
	{
		for (const char* Route : { "Supervised", "PayInFull" })
		{
			FRun Run("Stage2", Seed);
			Run.Cash = Dollars(20000);
			Run.Arrest(TwoSales);
			Run.Choose(Route);
			Run.GoTo(8, 8);
			int Picked = 0;
			std::set<int> Days;
			for (const char* Name : { "DetectiveSaysHi", "WrongFile", "OnTheList", "BriefFame" })
			{
				Picked += Seen(Run, Name);
				Small[std::string(Route) + Name] += Seen(Run, Name);
			}
			for (int Slot = 0; Slot < MaxSmallEvents; ++Slot)
			{
				if (Run.Custody.Docket.SmallEventDay[Slot] > 0)
				{
					EXPECT_TRUE(Run.Custody.Docket.SmallEventDay[Slot] >= 2 && Run.Custody.Docket.SmallEventDay[Slot] <= 7, "from day 2 to day 7");
					Days.insert(Run.Custody.Docket.SmallEventDay[Slot]);
				}
			}
			EXPECT_TRUE(Picked == 2 && Days.size() == 2, "two small ones, on two days");
			for (const char* Name : { "HomeAgain", "NewsTravels", "DoreenKnows", "TheOffer", "OneBox", "RulingsCall", "LastNight", "CourtDay" })
			{
				EXPECT_TRUE(Seen(Run, Name) == 1, std::string(Name) + " happens once");
			}
		}
	}
	EXPECT_TRUE(Small["PayInFullWrongFile"] == 0 && Small["SupervisedWrongFile"] > 20, "the wrong file is for people with check-ins");
	EXPECT_TRUE(Small["PayInFullOnTheList"] == 0 && Small["SupervisedOnTheList"] == 0, "and nobody on this list talked");
	FRun Inside;
	Inside.Arrest(TwoSales);
	Inside.Choose("WaitInside");
	Inside.GoTo(7, 23);
	EXPECT_TRUE(Seen(Inside, "TheOffer") == 1 && Seen(Inside, "RulingsCall") == 1 && Seen(Inside, "DoreenKnows") == 0 && Seen(Inside, "HomeAgain") == 0, "in a cell only the lawyers call");

	// Whatever the hour, and whichever way you got there, there's one first time through your own door.
	for (int Hour = 0; Hour < HoursPerDay; ++Hour)
	{
		FRun Out;
		Out.Arrest(TwoSales);
		Out.Go(At(11, Hour) + 30);
		Out.Choose("Supervised");
		EXPECT_TRUE(Seen(Out, "HomeAgain") == 1 && Seen(Out, "NewsTravels") == (Hour >= 12 ? 1 : 0), "home at " + std::to_string(Hour) + ":30, and what the day held is waiting");
		Out.GoTo(2, 0);
		EXPECT_TRUE(Seen(Out, "HomeAgain") == 1 && Seen(Out, "NewsTravels") == 1, "the rest comes at its hour, once");
	}
	Inside.GoTo(8, 9);
	EXPECT_TRUE(PleadGuilty(Inside.Custody, Inside.File(), Inside.Data(), Inside.Cash, Inside.Events) == EResult::Done, "court");
	Inside.Go(Inside.Custody.Minute + 40 * MinutesPerDay);
	EXPECT_TRUE(Seen(Inside, "HomeAgain") == 1 && Inside.Count(EEventType::CameHome) >= 1, "a week or a month later, after waiting inside");
	FRun Today;
	Today.Arrest(TwoSales);
	EXPECT_TRUE(Today.Deal(EDeal::Today) == EResult::Done, "today's deal");
	Today.Go(Today.Custody.Minute + 40 * MinutesPerDay);
	EXPECT_TRUE(Seen(Today, "HomeAgain") == 1, "and after today's deal");
}

// ----- The rulings

SIM_TEST("the midweek offer is open from its call to the end of the next day, also for someone waiting inside")
{
	for (const char* Route : { "Supervised", "WaitInside" })
	{
		FRun Run;
		Run.Arrest(TwoSales);
		Run.Choose(Route);
		const auto Open = [&Run] { return DealOffer(Run.Custody, Run.File(), Run.Data(), EDeal::Midweek).Why == EResult::Done; };
		Run.GoTo(4, 9, 59);
		EXPECT_TRUE(!Open(), "not before the phone rings");
		Run.GoTo(4, 10);
		EXPECT_TRUE(Open(), "good from the call");
		Run.GoTo(5, 23, 59);
		EXPECT_TRUE(Open(), "until midnight");
		Run.GoTo(6, 0);
		EXPECT_TRUE(!Open() && Run.Deal(EDeal::Midweek) == EResult::NoOffer, "and then it's a different conversation");
	}
	FRun Run;
	Run.Cash = Dollars(20000);
	Run.Arrest(TwoSales);
	Run.Choose("PayInFull");
	Run.GoTo(5, 12);
	EXPECT_TRUE(Run.Deal(EDeal::Midweek) == EResult::Done && Run.Cash == Dollars(20000) && Run.Count(EEventType::BailReturned) == 1, "taking it gives the bail back");
	EXPECT_TRUE(Run.Custody.Convictions == 1, "and goes on the record");
}

SIM_TEST("a lawyer argues the spots that weaken the case most, as many as there's time for")
{
	FEvidenceList Many = { { EEvidence::UndercoverBuy, 20.f }, { EEvidence::NeighborTip, 4.f }, { EEvidence::PatrolSighting, 15.f }, { EEvidence::PlainView, 35.f }, { EEvidence::TrashPull, 5.f } };
	for (const char* Lawyer : { "PublicDefender", "Retained" })
	{
		FRun Run;
		HireLawyer(Run.Custody, Run.Data(), Run.Rows.Lawyer(Lawyer));
		Run.Arrest(Many, {}, Helped({ EHelp::BlackoutCurtains }));
		Run.Choose("Supervised");
		Run.Spot(EEvidence::NeighborTip);
		Run.GoTo(2, 9);
		Run.Spot(EEvidence::TrashPull);
		Run.Spot(EEvidence::PatrolSighting);
		Run.GoTo(3, 9);
		Run.Spot(EEvidence::PlainView);
		Run.GoTo(6, 15);
		std::set<EEvidence> Argued;
		for (const FEvent& Event : Run.Events)
		{
			if (Event.Type == EEventType::Argued)
			{
				Argued.insert(Event.Kind);
				EXPECT_TRUE(Event.bHelped == (Event.Kind == EEvidence::PatrolSighting) && Event.After < Event.Before, "the curtains helped with the light");
			}
		}
		const std::set<EEvidence> Best = { EEvidence::PatrolSighting, EEvidence::PlainView };
		EXPECT_TRUE(Argued.size() == (std::string(Lawyer) == "Retained" ? 4u : 2u) && std::includes(Argued.begin(), Argued.end(), Best.begin(), Best.end()),
			std::string(Lawyer) + " argues what tells most");
	}
}

SIM_TEST("what helps is what was true before the arrest: curtains hung during the week change nothing")
{
	FRun Run;
	Run.Arrest({ { EEvidence::UndercoverBuy, 40.f }, { EEvidence::PatrolSighting, 15.f }, { EEvidence::NeighborTip, 6.f } });
	Run.Choose("Supervised");
	Run.Spot(EEvidence::PatrolSighting);
	Run.GoTo(6, 15);
	EXPECT_TRUE(Run.Last(EEventType::Argued) && !Run.Last(EEventType::Argued)->bHelped && std::fabs(Run.Last(EEventType::Argued)->After - 7.5f) < 1e-3f, "half of it is left, not none");
}

SIM_TEST("the lawyer finds broken paperwork for free, even while you wait inside, and too weak a case is dropped")
{
	FRun Run;
	Run.PutInCourt(TwoSales, {});
	for (int Index = 0; Index < Run.Case.ItemCount; ++Index)
	{
		if (Run.Case.Items[Index].Kind == EEvidence::UndercoverBuy)
		{
			Run.Case.Items[Index].Custody = CaseSim::ECustody::Gap;
		}
	}
	Book(Run.Custody, Run.File(), Run.Data(), CaseSim::CourtReview(Run.Case, Run.CaseData, 1), FPast{}, Run.Events);
	Run.Choose("WaitInside");
	Run.GoTo(6, 14);
	EXPECT_TRUE(Run.Custody.Phase == EPhase::WaitingInside, "nothing before the rulings");
	Run.GoTo(6, 15);
	EXPECT_TRUE(Run.Count(EEventType::PaperworkGap) == 1 && Run.Last(EEventType::PaperworkGap)->Kind == EEvidence::UndercoverBuy, "nobody signed for the tape");
	EXPECT_TRUE(Run.Count(EEventType::CaseDropped) == 1 && Run.Custody.Phase == EPhase::Free && Run.Count(EEventType::CameHome) == 1, "so the case is dropped, and you go home");
	EXPECT_TRUE(Run.Custody.Convictions == 0 && Run.Case.ItemCount == 0 && Run.Last(EEventType::CaseDropped)->Before > 60.f, "with a clean record");
	EXPECT_TRUE(Run.Count(EEventType::Sentenced) == 0 && Run.Last(EEventType::CourtCosts)->Amount == Run.Data().Rules.CourtCosts && Run.Custody.FineOwed == Run.Data().Rules.CourtCosts, "and the court's bill for its trouble");
	Run.Cash = Run.Custody.FineOwed;
	EXPECT_TRUE(PayFine(Run.Custody, Run.Custody.FineOwed, Run.Cash, Run.Events) == EResult::Done, "which is paid");
	const size_t Events = Run.Events.size();
	Run.Go(Run.Custody.Minute + 10 * MinutesPerDay);
	EXPECT_TRUE(Run.Events.size() == Events, "and nothing more comes of it");
}

// ----- Court

SIM_TEST("late for court is a strike, and not going loses the bail, the last offer and the next judge's patience")
{
	FRun Early;
	Early.Arrest(TwoSales);
	Early.Choose("Supervised");
	Early.GoTo(8, 7);
	EXPECT_TRUE(Early.Arrive() == EResult::NotNow, "the doors are shut");
	Early.GoTo(8, 9);
	const int Strikes = Early.Custody.Terms.Strikes;
	EXPECT_TRUE(Early.Arrive() == EResult::Done && Early.Custody.Terms.Strikes == Strikes && Early.Count(EEventType::LateForCourt) == 0, "nine is on time");

	FRun Late;
	Late.Cash = Dollars(20000);
	Late.Arrest(TwoSales);
	Late.Choose("PayInFull");
	Late.GoTo(8, 9, 1);
	EXPECT_TRUE(Late.Arrive() == EResult::Done && Late.Custody.Terms.Strikes == 1 && Late.Custody.Phase == EPhase::InCourt, "a minute past is a strike, and you're in court all the same");
	EXPECT_TRUE(DealOffer(Late.Custody, Late.File(), Late.Data(), EDeal::CourthouseSteps).Why == EResult::Done && Late.Plead() == EResult::Done && Late.Cash == Dollars(20000), "with an offer, and the bail comes back");

	FRun Gone;
	Gone.Cash = Dollars(20000);
	Gone.Arrest(TwoSales);
	Gone.Choose("PayInFull");
	Gone.GoTo(9, 0);
	EXPECT_TRUE(Gone.Count(EEventType::MissedCourt) == 1 && Gone.Last(EEventType::BailLost)->Amount == Dollars(7500) && Gone.Custody.Phase == EPhase::WaitingInside, "they come for you that night");
	Gone.GoTo(9, 9);
	EXPECT_TRUE(Gone.Custody.Phase == EPhase::InCourt && Gone.Count(EEventType::BroughtToCourt) == 1, "and bring you in at nine");
	EXPECT_TRUE(Gone.Deal(EDeal::CourthouseSteps) == EResult::NoOffer, "nobody sits down beside you");
	EXPECT_TRUE(Gone.Plead() == EResult::Done && Gone.Cash == Dollars(12500) && Gone.Given() == "CountyThirty", "no bail back, and a bad week's rung");
	Gone.Go(Gone.Custody.Minute + 31 * MinutesPerDay);
	Gone.Arrest(TwoSales, {}, FPast{}, 1);
	EXPECT_TRUE(BailSheet(Gone.Custody, Gone.Data()).ForMissedCourt == Dollars(11250), "and it doubles the bail for good");
}

SIM_TEST("an arrest on bail joins the first case, ends bail at once and adds a rung, with court on the same day")
{
	FRun Run;
	Run.Cash = Dollars(20000);
	Run.Arrest(TwoSales);
	Run.Choose("PayInFull");
	const int Court = Run.Custody.Docket.CourtDay;
	Run.GoTo(3, 20);
	EXPECT_TRUE(Run.Arrest(Raid, RaidWarrant, FPast{}, 1) == EResult::Done && Run.Custody.Phase == EPhase::WaitingInside, "straight back in");
	EXPECT_TRUE(Run.Custody.Docket.CaseNumber == 1 && Run.Custody.Docket.CourtDay == Court && Run.Custody.Docket.bArrestedOnBail, "one case, one court day");
	EXPECT_TRUE(Run.Count(EEventType::Booked) == 2 && Run.Last(EEventType::Takes)->From == ECaught::None && Run.Last(EEventType::Takes)->To == ECaught::Jail, "and a new arrest takes what it finds");
	EXPECT_NEAR(CaseSim::CourtFile(Run.Case, Run.CaseData, 1).Split.ByKind[static_cast<int>(EEvidence::UndercoverBuy)], 60.f, 1e-3, "four sales on tape, up to the most tapes can count for");
	Run.GoTo(8, 9);
	EXPECT_TRUE(Run.Custody.Phase == EPhase::InCourt, "they bring you");
	const FSentence Sentence = SentenceIf(Run.Custody, Run.File(), Run.Data(), false);
	bool bStep = false;
	for (int Index = 0; Index < Sentence.StepCount; ++Index)
	{
		bStep = bStep || (Sentence.Steps[Index].Factor == EFactor::ArrestedOnBail && Sentence.Steps[Index].Rungs == 1);
	}
	EXPECT_TRUE(bStep && Sentence.AddsUpTo == 8 && Sentence.Rung == 6, "serious, more than one, on bail and a bad week: a month in county");
	EXPECT_TRUE(Run.Plead() == EResult::Done && Run.Cash == Dollars(20000), "you did show up, so the bail comes back");
	EXPECT_TRUE(Run.Custody.Convictions == 1 && Run.Case.ItemCount == 0, "one conviction for all of it");
}

SIM_TEST("the verdict falls at the odds that were on screen, and a reload can't change it")
{
	int Guilty = 0;
	constexpr int Runs = 4000;
	float Odds = 0.f;
	for (std::uint64_t Seed = 1; Seed <= Runs; ++Seed)
	{
		FRun Run("Stage2", Seed);
		Run.Arrest(TwoSales);
		Run.Choose("WaitInside");
		Run.GoTo(8, 9);
		Odds = GuiltyChance(Run.Custody, Run.File(), Run.Data());
		const FRun Saved = Run;
		Run.Prove();
		const FEvent* Verdict = Run.Last(EEventType::Verdict);
		EXPECT_TRUE(Verdict && std::fabs(Verdict->Before - Odds) < 1e-4f, "rolled at the odds that were shown");
		Guilty += Verdict->bGuilty ? 1 : 0;
		FRun Again("Stage2", Seed);
		Again.Case = Saved.Case;
		Again.Custody = Saved.Custody;
		Again.Prove();
		EXPECT_TRUE(Again.Last(EEventType::Verdict)->bGuilty == Verdict->bGuilty, "the same save gives the same verdict");
		EXPECT_TRUE(Verdict->bGuilty ? Run.Custody.Convictions == 1 : (Run.Custody.Convictions == 0 && Run.Custody.Phase == EPhase::Free), "win and you walk");
	}
	EXPECT_NEAR(100.0 * Guilty / Runs, Odds, 2.5, "as often as it said");
	const FData& Data = Load().Data;
	EXPECT_NEAR(GuiltyChance(Data, CaseRules(), 50.f, 0), 35.f, 1e-3, "35% at probable cause");
	EXPECT_NEAR(GuiltyChance(Data, CaseRules(), 85.f, 0), 90.f, 1e-3, "90% at beyond a reasonable doubt");
	EXPECT_NEAR(GuiltyChance(Data, CaseRules(), 5000.f, 0), 90.f, 1e-3, "and never more than that");
	EXPECT_NEAR(GuiltyChance(Data, CaseRules(), 0.f, Load().Lawyer("Retained")), 5.f, 1e-3, "never less than 5%");
	EXPECT_NEAR(GuiltyChance(Data, CaseRules(), 85.f, Load().Lawyer("Retained")), 78.f, 1e-3, "your own lawyer takes 12 points off");
}

SIM_TEST("every step of a sentence is named and they add up, and a first arrest that isn't trafficking stays off the top")
{
	for (const char* Stage : { "Stage2", "Stage3", "Update3" })
	{
		const FData& Data = Load(Stage).Data;
		for (int Worst = 0; Worst <= SeverityCount; ++Worst)
		{
			for (int Case = 0; Case < 7 * 21 * 4 * 2 * 2; ++Case)
			{
				FSentenceAsk Ask;
				int Left = Case;
				const auto Next = [&Left](int Count) { const int Value = Left % Count; Left /= Count; return Value; };
				Ask.WorstCharge = Worst;
				Ask.Charges = Worst > 0 ? 1 + Case % 2 : 0;
				Ask.Convictions = Next(7);
				Ask.ViewPoints = Next(21) - 10;
				Ask.DealRungs = Next(4);
				Ask.bArrestedOnBail = Next(2) == 1;
				Ask.bLostInCourt = Next(2) == 1;
				const FSentence Sentence = WorkOutSentence(Data, Ask);
				int Sum = 0;
				for (int Index = 0; Index < Sentence.StepCount; ++Index)
				{
					Sum += Sentence.Steps[Index].Rungs;
				}
				const bool bRow = Sentence.Row >= 0 && Data.Ladder[Sentence.Row].bActive && Data.Ladder[Sentence.Row].Rung == Sentence.Rung
					&& Ask.Convictions <= Data.Ladder[Sentence.Row].MaxPriors;
				EXPECT_TRUE(Sum == Sentence.AddsUpTo && bRow, "every step is on screen, and there's always a row");
				EXPECT_TRUE(Worst == 0 ? Sentence.Rung == 0 : Sentence.Rung == std::clamp(Sum, 1, 6), "between the program and a month in county");
			}
		}
	}
	FSentenceAsk Ask;
	Ask.WorstCharge = 2;
	Ask.Charges = 1;
	Ask.DealRungs = 2;
	EXPECT_TRUE(Load().LadderNames[static_cast<size_t>(WorkOutSentence(Load().Data, Ask).Row)] == "FirstOffender", "the program is for a clean record");
	Ask.Convictions = 1;
	Ask.DealRungs = 3;
	EXPECT_TRUE(Load().LadderNames[static_cast<size_t>(WorkOutSentence(Load().Data, Ask).Row)] == "TimeServed", "the same rung with a record is time served");
	Ask.DealRungs = 0;
	EXPECT_TRUE(Load().LadderNames[static_cast<size_t>(WorkOutSentence(Load().Data, Ask).Row)] == "CountyWeekend"
		&& Load("Stage3").LadderNames[static_cast<size_t>(WorkOutSentence(Load("Stage3").Data, Ask).Row)] == "HouseArrest", "a weekend in county becomes house arrest in stage 3");
}

// ----- The sentence

SIM_TEST("a fine is paid in parts, a late part is a phone call and then a hand at the door, and none of it is ever an arrest")
{
	const auto Fined = []
	{
		FRun Run;
		Run.Arrest(TwoSales);
		Run.Custody.Docket.WorstCharge = 3;
		Run.Choose("Supervised");
		Run.GoTo(2, 9);
		KeepDuty(Run.Custody, Run.Data(), ERule::CheckIn);
		RentWasPaid(Run.Custody);
		Run.Cash = Dollars(1000);
		Run.Work("CourtClothes");
		Run.GoTo(5, 9);
		KeepDuty(Run.Custody, Run.Data(), ERule::CheckIn);
		Run.GoTo(8, 9);
		Run.Arrive();
		Run.Deal(EDeal::CourthouseSteps);
		return Run;
	};
	FRun Run = Fined();
	EXPECT_TRUE(Run.Given() == "Fine" && Run.Last(EEventType::Sentenced)->Amount == Dollars(250) && Run.Last(EEventType::CourtCosts)->Amount == Dollars(300)
		&& Run.Custody.FineOwed == Dollars(550) && Run.Custody.FinePart == Dollars(110) && Run.Custody.Phase == EPhase::Free, "$250 and $300 in costs, in five parts, and you go home");
	// Somebody who has it and doesn't pay.
	FRun Stubborn = Run;
	const FCents Had = Stubborn.Cash;
	Stubborn.Go(Stubborn.Custody.Minute + 8 * MinutesPerDay);
	EXPECT_TRUE(Stubborn.Count(EEventType::FineCall) == 1 && Stubborn.Last(EEventType::FineCall)->Amount == Dollars(121) && Stubborn.Cash == Had, "the first week it's a call, and a tenth more");
	Stubborn.Go(Stubborn.Custody.Minute + 7 * MinutesPerDay);
	EXPECT_TRUE(Stubborn.Count(EEventType::FineCollected) == 1 && Stubborn.Last(EEventType::FineCollected)->Amount == Dollars(121) && Stubborn.Cash == Had - Dollars(121), "the second, somebody comes for it");
	Stubborn.Go(Stubborn.Custody.Minute + 60 * MinutesPerDay);
	EXPECT_TRUE(Stubborn.Cash == Had - Dollars(605) && Stubborn.Custody.FineOwed == 0 && Stubborn.Custody.FineLate == 0 && Stubborn.Count(EEventType::FinePaid) == 1, "so it's paid in the end, and it costs more");
	EXPECT_TRUE(Stubborn.Custody.Phase == EPhase::Free && Stubborn.Count(EEventType::Strike) == 0 && Stubborn.Count(EEventType::Booked) == 1, "and nothing worse");

	// Somebody who hasn't got it. Nobody takes the last of what they have.
	Run.Cash = Run.Data().Rules.BrokeBelow + Dollars(20);
	Run.Go(Run.Custody.Minute + 60 * MinutesPerDay);
	EXPECT_TRUE(Run.Count(EEventType::FineCall) == 8 && Run.Last(EEventType::FineCall)->Amount == Dollars(585) && Run.Cash == Run.Data().Rules.BrokeBelow, "a call a week for two months, and $20 is all anybody could take");
	EXPECT_TRUE(Run.Custody.Phase == EPhase::Free && Run.Custody.FineOwed == Dollars(585), "five late parts with five fees, and it stops growing");
	Run.Cash = Dollars(630);
	EXPECT_TRUE(PayFine(Run.Custody, Dollars(9999), Run.Cash, Run.Events) == EResult::Done && Run.Cash == Dollars(45) && Run.Count(EEventType::FinePaid) == 1 && Run.Custody.FineLate == 0, "you never pay more than you owe");
	EXPECT_TRUE(PayFine(Run.Custody, Dollars(1), Run.Cash, Run.Events) == EResult::NotNow, "and then it's done");
	FRun Good = Fined();
	Good.Cash = Dollars(250);
	EXPECT_TRUE(PayFine(Good.Custody, Dollars(220), Good.Cash, Good.Events) == EResult::Done, "two parts at once");
	Good.Go(Good.Custody.Minute + 15 * MinutesPerDay);
	EXPECT_TRUE(Good.Count(EEventType::FineCall) == 0, "keeps the phone quiet for two weeks");
	Good.Go(Good.Custody.Minute + 7 * MinutesPerDay);
	EXPECT_TRUE(Good.Count(EEventType::FineCall) == 1, "and not a third");
}

SIM_TEST("day work is there for anybody who's broke, two shifts a week, whether they were ever arrested or not")
{
	const FCents Pay = Load().Data.Work[Load().Work("OddJob")].Pays;
	const auto Week = [](FRun& Run, FCents Keep)
	{
		int Shifts = 0;
		for (int Day = 0; Day < DaysPerWeek; ++Day)
		{
			while (Run.Work("OddJob") == EResult::Done)
			{
				++Shifts;
				Run.Cash = std::min(Run.Cash, Keep);
			}
			Run.Go(Run.Custody.Minute + MinutesPerDay);
		}
		return Shifts;
	};
	const auto Monday = [](FRun& Run) { Run.Go(static_cast<FMinute>((CaseSim::DayOf(Run.Custody.Minute) - 1) / DaysPerWeek + 1) * DaysPerWeek * MinutesPerDay); };
	FRun Never;
	Monday(Never);
	EXPECT_TRUE(Week(Never, 0) == 2 && Week(Never, 0) == 2, "two every week, however fast the money goes");
	Never.Cash = Never.Data().Rules.BrokeBelow;
	EXPECT_TRUE(Never.Work("OddJob") == EResult::NotNow, "none for somebody who isn't broke");
	Never.Cash -= 1;
	EXPECT_TRUE(Never.Work("OddJob") == EResult::Done && Never.Cash == Never.Data().Rules.BrokeBelow - 1 + Pay, "and one for somebody a cent short");
	FRun Caught;
	Caught.Arrest(TwoSales);
	Caught.Deal(EDeal::Today);
	while (Caught.Custody.Phase != EPhase::Free)
	{
		Caught.Go(Caught.Custody.Minute + MinutesPerDay);
	}
	Monday(Caught);
	Caught.Cash = 0;
	EXPECT_TRUE(Week(Caught, 0) == 2 && Week(Caught, 0) == 2, "an arrest doesn't bring a job with it");
	EXPECT_TRUE(Caught.Work("EveningClass") == EResult::NotNow, "and there's no judge left to look good for");
}

SIM_TEST("the first-offender program leaves no conviction when it's finished, and one when it's broken")
{
	const auto Start = [](const std::string& Stage, const char* Row)
	{
		FRun Run(Stage);
		Run.Arrest(TwoSales);
		Run.Choose("Supervised");
		// Straight to this rung, as a judge would send you.
		const int Index = Run.Rows.Rung(Row);
		FData Only = Run.Data();
		for (FLadderRow& Other : Only.Ladder)
		{
			Other.bActive = false;
		}
		Only.Ladder[Index] = Run.Data().Ladder[Index];
		Only.Ladder[Index].bActive = true;
		Only.Ladder[Index].Rung = 1;
		Run.GoTo(8, 9);
		Run.Custody.Docket.bRuled = true;
		Run.Arrive();
		PleadGuilty(Run.Custody, Run.File(), Only, Run.Cash, Run.Events);
		return Run;
	};
	FRun Done = Start("Stage2", "FirstOffender");
	EXPECT_TRUE(Done.Custody.Phase == EPhase::ServingAtHome && RuleApplies(Done.Custody, Done.Data(), ERule::Classes) && !RuleApplies(Done.Custody, Done.Data(), ERule::Curfew), "four days with a class in them");
	Done.GoTo(3, 18);
	EXPECT_TRUE(KeepDuty(Done.Custody, Done.Data(), ERule::Classes) == EResult::Done && Done.Work("OddJob") == EResult::Done, "a class, and a shift");
	Done.GoTo(5, 0);
	EXPECT_TRUE(Done.Custody.Phase == EPhase::Free && Done.Custody.Convictions == 0 && Done.Count(EEventType::SentenceServed) == 1, "and this never happened");

	FRun Again = Start("Stage2", "FirstOffender");
	EXPECT_TRUE(Again.Arrest(TwoSales, {}, FPast{}, 1) == EResult::Done && Again.Custody.Phase == EPhase::Booked, "arrested in the program");
	EXPECT_TRUE(Again.Custody.Convictions == 1 && Again.Count(EEventType::SentenceBroken) == 1, "and it did happen after all");

	FRun Skipped = Start("Stage2", "Probation");
	EXPECT_TRUE(Skipped.Custody.Convictions == 1 && DutyTimes(Skipped.Custody, Skipped.Data(), ERule::CheckIn) == 2 && DutyTimes(Skipped.Custody, Skipped.Data(), ERule::Classes) == 1, "probation is on the record, with two check-ins and a class");
	Skipped.GoTo(8, 0);
	EXPECT_TRUE(Skipped.Count(EEventType::SentenceBroken) == 1 && Skipped.Custody.Phase == EPhase::InsideCounty && Skipped.Given() == "Probation", "none of them kept: a long weekend instead");
	EXPECT_TRUE(Skipped.Custody.Convictions == 1 && Skipped.Last(EEventType::WentInside)->Number == 3, "on the same conviction");

	FRun Tethered = Start("Stage3", "HouseArrest");
	EXPECT_TRUE(DutyTimes(Tethered.Custody, Tethered.Data(), ERule::AnkleMonitor) == 5, "the ankle monitor charges every day");
	for (int Day = 1; Day <= 5; ++Day)
	{
		Tethered.GoTo(Day, 20);
		EXPECT_TRUE(KeepDuty(Tethered.Custody, Tethered.Data(), ERule::AnkleMonitor) == EResult::Done && AppointmentsLeft(Tethered.Custody, Tethered.Data()) == 2, "beside the lamp's socket, for no appointment");
	}
	EXPECT_TRUE(RuleApplies(Tethered.Custody, Tethered.Data(), ERule::StayHome) && RuleApplies(Tethered.Custody, Tethered.Data(), ERule::DeputyVisits), "one room, with visits");
	Tethered.GoTo(6, 0);
	EXPECT_TRUE(Tethered.Custody.Phase == EPhase::Free && Tethered.Custody.Terms.Strikes == 0, "five days, and out");
}

SIM_TEST("county runs its days in solo and ends with your scenes in co-op, with honest work waiting when you're out")
{
	for (const bool bFriends : { false, true })
	{
		FRun Run;
		Run.Arrest(Raid, RaidWarrant);
		Run.Deal(EDeal::Today);
		EXPECT_TRUE(Run.Given() == "CountyTen" && Run.Custody.InsideUntil == Run.Custody.Minute + 10 * MinutesPerDay, "ten days");
		EXPECT_TRUE(Run.Work("OddJob") == EResult::NotNow, "no couches in here");
		if (bFriends)
		{
			Run.Go(Run.Custody.Minute + 20);
			EXPECT_TRUE(EndStay(Run.Custody, Run.File(), Run.Data(), Run.Cash, Run.Events) == EResult::Done, "the scenes are over");
		}
		else
		{
			Run.Go(Run.Custody.InsideUntil - 1);
			EXPECT_TRUE(Run.Custody.Phase == EPhase::InsideCounty, "to the minute");
			Run.Go(Run.Custody.InsideUntil);
		}
		EXPECT_TRUE(Run.Custody.Phase == EPhase::Free && Run.Count(EEventType::CameHome) == 1, "home");
		const auto WorkFor = [&Run](int Days)
		{
			int Shifts = 0;
			for (int Day = 0; Day < Days; ++Day)
			{
				while (Run.Work("OddJob") == EResult::Done)
				{
					++Shifts;
				}
				Run.Go(Run.Custody.Minute + MinutesPerDay);
			}
			return Shifts;
		};
		const int First = WorkFor(3);
		Run.Cash += Dollars(35); // one eighth sold
		EXPECT_TRUE(First >= 2 && First <= 4 && Run.Cash >= Dollars(160), "with one eighth sold, enough for a week's rent before it's late");
		Run.Cash -= Dollars(160);
		WorkFor(7);
		EXPECT_TRUE(Run.Cash >= Dollars(98), "and for a new start in the week after");
		EXPECT_TRUE(EndStay(Run.Custody, Run.File(), Run.Data(), Run.Cash, Run.Events) == EResult::NotNow, "nothing left to end");
	}
	FRun Waiting;
	Waiting.Arrest(TwoSales);
	Waiting.Choose("WaitInside");
	EXPECT_TRUE(EndStay(Waiting.Custody, Waiting.File(), Waiting.Data(), Waiting.Cash, Waiting.Events) == EResult::Done && Waiting.Custody.Phase == EPhase::InCourt && Waiting.Custody.Docket.bRuled,
		"in co-op a wait for court ends at the court's door, with the rulings heard");
}

// ----- All of it, at random

SIM_TEST("5,000 random players all come out the other end: never stuck, never charged twice, never paid for nothing")
{
	const auto StartedAt = std::chrono::steady_clock::now();
	std::map<std::string, int> Endings;
	int WentInside = 0;
	for (std::uint64_t Seed = 1; Seed <= 5000; ++Seed)
	{
		const std::string Stage = Seed % 3 == 0 ? "Stage3" : (Seed % 3 == 1 ? "Stage2" : "Update3");
		FRun Run(Stage, Seed);
		std::uint64_t State = Seed * 7919;
		const auto Pick = [&State](int Count)
		{
			State = State * 6364136223846793005ull + 1442695040888963407ull;
			return static_cast<int>((State >> 33) % static_cast<std::uint64_t>(Count));
		};
		FCents Money = 0; // everything that should have come in or gone out
		const auto SetCash = [&](FCents Amount) { Money += Amount - Run.Cash; Run.Cash = Amount; };
		Run.Custody.Convictions = Pick(4);
		SetCash(Dollars(Pick(3) == 0 ? Pick(60000) : Pick(500)));
		HireLawyer(Run.Custody, Run.Data(), Pick(3) == 0 ? 1 : 0);
		const int Arrests = 1 + Pick(3);
		for (int Arrest = 0; Arrest < Arrests; ++Arrest)
		{
			FEvidenceList Evidence = { { EEvidence::SmellComplaint, static_cast<float>(Pick(15)) + 1.f }, { EEvidence::NeighborTip, static_cast<float>(Pick(12)) + 1.f } };
			const int Kind = Pick(4);
			const bool bRaid = Kind != 0;
			if (Kind != 1)
			{
				Evidence.push_back({ EEvidence::UndercoverBuy, 20.f * static_cast<float>(1 + Pick(3)) });
			}
			if (bRaid)
			{
				Evidence.push_back({ EEvidence::ProductSeized, 40.f });
				Evidence.push_back({ EEvidence::PhoneSeized, 15.f });
			}
			if (Kind == 2)
			{
				Evidence.push_back({ EEvidence::GrowSeized, 40.f });
			}
			FPast Past = Helped({}, Pick(4), Pick(3));
			for (bool& bHelp : Past.bHelps)
			{
				bHelp = Pick(2) == 0;
			}
			const EResult Booked = Run.Arrest(Evidence, bRaid ? RaidWarrant : FEvidenceList{}, Past, Run.Case.Arrests);
			EXPECT_TRUE(Booked == EResult::Done || Booked == EResult::NothingToCharge, "an arrest is an arrest");
			const FMinute GivesUp = Run.Custody.Minute + 120 * MinutesPerDay;
			while (Run.Custody.Phase != EPhase::Free && Run.Custody.Minute < GivesUp)
			{
				const EPhase Phase = Run.Custody.Phase;
				const FCents Before = Run.Cash;
				if (Phase == EPhase::Booked)
				{
					TakePhoto(Run.Custody, static_cast<EFace>(1 + Pick(4)));
					AnswerQuestion(Run.Custody, static_cast<EAnswer>(Pick(4)));
					GuessWhy(Run.Custody, static_cast<EEvidence>(Pick(EvidenceCount)));
					MakeCall(Run.Custody, Run.Data(), Pick(MaxCalls), Run.Helpers, false, Run.Cash);
					bool bFree = false;
					for (int Route = 0; Route < Run.Data().RouteCount; ++Route)
					{
						const FRouteOffer Offer = RouteOffer(Run.Custody, Run.Data(), Route, Run.Helpers, 0);
						bFree = bFree || (Offer.Why == EResult::Done && Offer.Now == 0);
					}
					EXPECT_TRUE(bFree, "there's a free way out");
					if (Pick(5) == 0 && Run.Deal(EDeal::Today) == EResult::Done)
					{
						continue;
					}
					const int Route = Pick(Run.Data().RouteCount);
					const FRouteOffer Offer = RouteOffer(Run.Custody, Run.Data(), Route, Run.Helpers, Run.Cash);
					const EResult Chosen = ChooseRoute(Run.Custody, Run.File(), Run.Data(), Route, Run.Helpers, Run.Cash, Run.Events);
					EXPECT_TRUE(Chosen == Offer.Why && Run.Cash == Before - (Chosen == EResult::Done ? Offer.Now : 0), "you pay what the offer said");
				}
				else if (Phase == EPhase::OnBail || Phase == EPhase::ServingAtHome)
				{
					if (Pick(30) == 0)
					{
						break; // caught again
					}
					switch (Pick(8))
					{
					case 0: Run.Spot(static_cast<EEvidence>(Pick(EvidenceCount))); break;
					case 1: DoWork(Run.Custody, Run.Data(), Pick(MaxWork), Run.Cash); break;
					case 2: KeepDuty(Run.Custody, Run.Data(), ERule::CheckIn); break;
					case 3: BreakRule(Run.Custody, Run.Data(), static_cast<ERule>(Pick(RuleCount)), Run.Events); break;
					case 4: PayBond(Run.Custody, Run.Cash); break;
					case 5: RentWasPaid(Run.Custody); break;
					case 6: Run.Deal(EDeal::Midweek); break;
					default: AnswerBondCall(Run.Custody); break;
					}
					EXPECT_GE(Run.Cash, 0, "nobody spends money they haven't got");
					if (Run.Custody.Phase == EPhase::OnBail && Pick(3) == 0)
					{
						Run.Arrive();
					}
					Run.Go(Run.Custody.Minute + 60 * (1 + Pick(9)));
				}
				else if (Phase == EPhase::InCourt)
				{
					const int Choice = Pick(3);
					const EResult Result = Choice == 0 ? Run.Deal(EDeal::CourthouseSteps) : (Choice == 1 ? Run.Prove() : Run.Plead());
					EXPECT_TRUE(Result == EResult::Done || Choice == 0, "you can always plead or fight");
				}
				else
				{
					Run.Go(Run.Custody.Minute + MinutesPerDay);
				}
				WentInside += Run.Custody.Phase == EPhase::InsideCounty && Phase != EPhase::InsideCounty ? 1 : 0;
			}
			EXPECT_LT(Run.Custody.Minute, GivesUp, "nobody is still in it after 120 days, run " + std::to_string(Seed));
			PayFine(Run.Custody, Dollars(Pick(300)), Run.Cash, Run.Events);
		}
		EXPECT_GE(Run.Cash, 0, "nobody ends up below nothing");
		const FEvent* Given = Run.Last(EEventType::Sentenced);
		Endings[Given ? Run.Rows.LadderNames[static_cast<size_t>(Given->Index)] : "None"] += 1;
		int Convictions = 0;
		FMinute Last = 0;
		for (const FEvent& Event : Run.Events)
		{
			EXPECT_GE(Event.Minute, Last, "events come in the order they happened");
			Last = Event.Minute;
			Convictions += Event.Type == EEventType::Sentenced && Run.Data().Ladder[Event.Index].bConviction ? 1 : 0;
		}
		EXPECT_TRUE(Run.Custody.Convictions <= 3 + Arrests && Convictions <= Arrests, "one conviction for each case at most");
		if (Run.Custody.Phase == EPhase::Free)
		{
			for (int Index = 0; Index < Run.Case.ItemCount; ++Index)
			{
				EXPECT_TRUE(!Run.Case.Items[Index].bWithCourt, "nothing is left in court when it's over");
			}
		}
	}
	for (const char* Name : { "FirstOffender", "TimeServed", "Fine", "Probation", "CountyWeekend", "HouseArrest", "CountyTen", "CountyThirty" })
	{
		EXPECT_GT(Endings[Name], 0, std::string("somebody ends with ") + Name);
	}
	EXPECT_GT(WentInside, 100, "and plenty go inside");
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - StartedAt).count();
	EXPECT_SECONDS(Seconds, 5.0, "5,000 players");
}
