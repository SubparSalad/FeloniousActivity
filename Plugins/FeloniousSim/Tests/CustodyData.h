// Reads the numbers for play after an arrest for the tests: the tables in Data/Custody,
// the same files Unreal will import, for one row of DT_CustodyRules. Rows from a later
// release than that row's are left out, as the game will do.
//
// Every rule, effect, sentence and kind of evidence is matched to a name in
// CustodyModel.h or CaseModel.h, so a typo in a table fails the tests instead of quietly
// doing nothing in the game. The scenes, the routines inside and what soup buys are the
// game's own to play, so they aren't read here (Tools/check-data.py checks them).

#pragma once

#include "CaseData.h" // the cell readers and the releases' names
#include "Custody/CustodyModel.h"

#include <cmath>
#include <string>
#include <vector>

namespace SimTest
{
	struct FCustodyDataLoad
	{
		CustodySim::FData Data;
		// Row names, by the index the model uses.
		std::vector<std::string> CallNames;
		std::vector<std::string> RouteNames;
		std::vector<std::string> WorkNames;
		std::vector<std::string> LawyerNames;
		std::vector<std::string> LadderNames;
		std::vector<std::string> LadderTitles; // DisplayName: what the design's table calls each sentence
		std::vector<std::string> EventNames;
		std::vector<std::string> Problems;

		static int Find(const std::vector<std::string>& Names, const std::string& Name)
		{
			for (size_t Index = 0; Index < Names.size(); ++Index)
			{
				if (Names[Index] == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
		int Call(const std::string& Name) const { return Find(CallNames, Name); }
		int Route(const std::string& Name) const { return Find(RouteNames, Name); }
		int Work(const std::string& Name) const { return Find(WorkNames, Name); }
		int Lawyer(const std::string& Name) const { return Find(LawyerNames, Name); }
		int Rung(const std::string& Name) const { return Find(LadderNames, Name); }
		int Event(const std::string& Name) const { return Find(EventNames, Name); }
	};

	// RulesRow: the row of DT_CustodyRules to play, such as Stage2.
	inline FCustodyDataLoad LoadCustodyData(const std::string& DataFolder, const std::string& RulesRow)
	{
		using namespace CustodySim;
		FCustodyDataLoad Load;
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;
		using FRowCells = std::vector<std::string>;

		const auto Read = [&](const std::string& Name)
		{
			FCsvTable Table = ReadCsv(DataFolder + "/Custody/" + Name + ".csv");
			Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
			if (Table.Rows.empty())
			{
				Problems.push_back(Name + ".csv is missing or has no rows");
			}
			return Table;
		};
		const auto WhereOf = [](const std::string& Table, const FRowCells& Row) { return Table + ".csv row " + Row[0]; };
		const auto Name = [&](const FCsvTable& Table, const FRowCells& Row, const char* Column, const char* const* Names, int Count, const char* What,
			const std::string& Where) { return CaseNameCell(Table, Row, Column, Names, Count, What, Where, Problems, Count); };
		const auto Cents = [&](const FCsvTable& Table, const FRowCells& Row, const char* Column, const std::string& Where)
		{
			float Dollars = 0.f;
			NumberCell(Table, Row, Column, Dollars, Where, Problems);
			return static_cast<FCents>(std::llround(static_cast<double>(Dollars) * 100.0));
		};
		// Room for one more row? Says so when there isn't, instead of leaving it out in silence.
		const auto Room = [&](int Count, int Max, const std::string& Where)
		{
			if (Count >= Max)
			{
				Problems.push_back(Where + ": more rows than CustodyModel.h has room for");
			}
			return Count < Max;
		};
		// A table with one row for each name in a list.
		const auto OneEach = [&](const FCsvTable& Table, const std::string& File, const char* const* Names, int Count, const char* What, auto&& Fill)
		{
			std::vector<bool> Seen(static_cast<size_t>(Count), false);
			for (const FRowCells& Row : Table.Rows)
			{
				const int Index = CaseSim::FindName(Names, Count, Row[0].c_str());
				if (Index < 0)
				{
					Problems.push_back(WhereOf(File, Row) + ": the custody code has no " + What + " by this name");
					continue;
				}
				if (Seen[static_cast<size_t>(Index)])
				{
					Problems.push_back(WhereOf(File, Row) + ": the row name is used twice");
				}
				Seen[static_cast<size_t>(Index)] = true;
				Fill(Row, Index, WhereOf(File, Row));
			}
			for (int Index = 0; Index < Count; ++Index)
			{
				if (!Seen[static_cast<size_t>(Index)])
				{
					Problems.push_back(File + ".csv has no row " + Names[Index]);
				}
			}
		};

		int Release = 0;
		bool bFound = false;
		const FCsvTable Rules = Read("DT_CustodyRules");
		for (const FRowCells& Row : Rules.Rows)
		{
			if (Row[0] != RulesRow)
			{
				continue;
			}
			bFound = true;
			const std::string Where = WhereOf("DT_CustodyRules", Row);
			const auto Whole = [&](const char* Column) { return WholeCell(Rules, Row, Column, Where, Problems); };
			const auto Number = [&](const char* Column, float& Out) { NumberCell(Rules, Row, Column, Out, Where, Problems); };
			Release = CaseReleaseCell(Rules, Row, Where, Problems);
			FRules& Out = Data.Rules;
			Out.bEnabled = true;
			Out.BailWeekDays = Whole("BailWeekDays");
			Out.AppointmentsPerDay = Whole("AppointmentsPerDay");
			Out.AppointmentHours = Whole("AppointmentHours");
			Out.FirstDayAppointments = Whole("FirstDayAppointments");
			Out.GuessAppointments = Whole("GuessAppointments");
			Out.SmallEventsPerWeek = Whole("SmallEventsPerWeek");
			Number("BailPerPriorPercent", Out.BailPerPriorPercent);
			Number("BailMissedCourtPercent", Out.BailMissedCourtPercent);
			Number("BailPerTiePercent", Out.BailPerTiePercent);
			Number("BailMaxTiesPercent", Out.BailMaxTiesPercent);
			Number("GuiltyAtProbableCausePercent", Out.GuiltyAtProbableCausePercent);
			Number("GuiltyAtBeyondDoubtPercent", Out.GuiltyAtBeyondDoubtPercent);
			Number("GuiltyMinPercent", Out.GuiltyMinPercent);
			Number("GuiltyMaxPercent", Out.GuiltyMaxPercent);
			Out.ViewPointsPerRung = Whole("ViewPointsPerRung");
			Out.ViewMaxRungsDown = Whole("ViewMaxRungsDown");
			Out.ViewRungUpBelow = Whole("ViewRungUpBelow");
			Out.StrikesToRevoke = Whole("StrikesToRevoke");
			Out.FirstArrestMaxRung = Whole("FirstArrestMaxRung");
			Out.GraceDaysAfterRelease = Whole("GraceDaysAfterRelease");
			Out.RentWeeksOwedAfterStay = Whole("RentWeeksOwedAfterStay");
			Out.FineParts = Whole("FineParts");
			Out.DaysPerFinePart = Whole("DaysPerFinePart");
			Out.CourtCosts = Cents(Rules, Row, "CourtCostsUSD", Where);
			Number("FineLateFeePercent", Out.FineLateFeePercent);
			Out.BrokeBelow = Cents(Rules, Row, "BrokeBelowUSD", Where);
			Out.DayWorkPerWeek = Whole("DayWorkPerWeek");
			Out.RegularBackDays = Whole("RegularBackDays");
			Number("RegularBackTrustPercent", Out.RegularBackTrustPercent);
		}
		if (!bFound)
		{
			Problems.push_back("DT_CustodyRules.csv has no row " + RulesRow);
			return Load;
		}
		const auto Here = [&](const FCsvTable& Table, const FRowCells& Row, const std::string& Where)
		{
			return CaseReleaseCell(Table, Row, Where, Problems) <= Release;
		};

		const FCsvTable Calls = Read("DT_PhoneCalls");
		for (const FRowCells& Row : Calls.Rows)
		{
			const std::string Where = WhereOf("DT_PhoneCalls", Row);
			if (Room(Data.CallCount, MaxCalls, Where))
			{
				FCallRow& Out = Data.Calls[Data.CallCount++];
				Load.CallNames.push_back(Row[0]);
				Out.bActive = Here(Calls, Row, Where);
				Out.Effect = static_cast<ECallEffect>(Name(Calls, Row, "Effect", CallEffectNames, CallEffectCount, "an effect", Where));
				NumberCell(Calls, Row, "EffectAmount", Out.EffectAmount, Where, Problems);
			}
		}

		const FCsvTable Conditions = Read("DT_Conditions");
		OneEach(Conditions, "DT_Conditions", RuleNames, RuleCount, "rule", [&](const FRowCells& Row, int Index, const std::string& Where)
		{
			FRuleRow& Out = Data.RuleRows[Index];
			Out.bActive = Here(Conditions, Row, Where);
			for (int Set = 0; Set < RuleSetCount; ++Set)
			{
				Out.Sets |= CaseBoolCell(Conditions, Row, RuleSetColumns[Set], Where, Problems) ? 1u << static_cast<unsigned>(Set) : 0u;
			}
			Out.TimesPerWeek = WholeCell(Conditions, Row, "TimesPerWeek", Where, Problems);
			Out.Appointments = WholeCell(Conditions, Row, "Appointments", Where, Problems);
			Out.FromHour = WholeCell(Conditions, Row, "FromHour", Where, Problems);
			Out.ToHour = WholeCell(Conditions, Row, "ToHour", Where, Problems);
			NumberCell(Conditions, Row, "NoticedPercent", Out.NoticedPercent, Where, Problems);
			Out.MissesPerStrike = WholeCell(Conditions, Row, "MissesPerStrike", Where, Problems);
			Out.StrikesIfBroken = WholeCell(Conditions, Row, "StrikesIfBroken", Where, Problems);
		});

		const FCsvTable Routes = Read("DT_ReleaseRoutes");
		for (const FRowCells& Row : Routes.Rows)
		{
			const std::string Where = WhereOf("DT_ReleaseRoutes", Row);
			if (Room(Data.RouteCount, MaxRoutes, Where))
			{
				FRouteRow& Out = Data.Routes[Data.RouteCount++];
				Load.RouteNames.push_back(Row[0]);
				Out.bActive = Here(Routes, Row, Where);
				Out.Needs = static_cast<ENeeds>(Name(Routes, Row, "Needs", NeedsNames, NeedsCount, "a helper", Where));
				NumberCell(Routes, Row, "PayNowPercent", Out.PayNowPercent, Where, Problems);
				NumberCell(Routes, Row, "PayLaterPercent", Out.PayLaterPercent, Where, Problems);
				Out.PayLaterByDay = WholeCell(Routes, Row, "PayLaterByDay", Where, Problems);
				NumberCell(Routes, Row, "ReturnedPercent", Out.ReturnedPercent, Where, Problems);
				Out.MaxSeverity = WholeCell(Routes, Row, "MaxSeverity", Where, Problems);
				Out.MaxPriors = WholeCell(Routes, Row, "MaxPriors", Where, Problems);
				Out.bGetsYouOut = CaseBoolCell(Routes, Row, "bGetsYouOut", Where, Problems);
				// Whose rules come with it: two rows have rules of their own, and everybody else's bail is paid in full.
				Out.Rules = Row[0] == "Bondsman" ? ERuleSet::Bond : (Row[0] == "Supervised" ? ERuleSet::Supervised : ERuleSet::PaidInFull);
			}
		}

		const FCsvTable Spots = Read("DT_WeakSpots");
		OneEach(Spots, "DT_WeakSpots", CaseSim::EvidenceNames, EvidenceCount, "kind of evidence", [&](const FRowCells& Row, int Index, const std::string& Where)
		{
			FSpotRow& Out = Data.Spots[Index];
			Out.bActive = Here(Spots, Row, Where);
			Out.Appointments = WholeCell(Spots, Row, "Appointments", Where, Problems);
			Out.Cost = Cents(Spots, Row, "CostUSD", Where);
			NumberCell(Spots, Row, "KeepsShare", Out.KeepsShare, Where, Problems);
			NumberCell(Spots, Row, "KeepsShareHelped", Out.KeepsShareHelped, Where, Problems);
			Out.HelpedByEvent = static_cast<EHelp>(Name(Spots, Row, "HelpedByEvent", HelpNames, HelpCount, "something from the past", Where));
			Out.HelpedByItem = static_cast<EHelp>(Name(Spots, Row, "HelpedByItem", HelpNames, HelpCount, "something from the past", Where));
		});

		const FCsvTable Work = Read("DT_DefenseWork");
		for (const FRowCells& Row : Work.Rows)
		{
			const std::string Where = WhereOf("DT_DefenseWork", Row);
			if (!Room(Data.WorkCount, MaxWork, Where))
			{
				continue;
			}
			FWorkRow& Out = Data.Work[Data.WorkCount++];
			Load.WorkNames.push_back(Row[0]);
			// Winning back what was seized isn't built yet, so nobody can spend an appointment on it.
			Out.bActive = Here(Work, Row, Where) && Row[0] != "SeizureHearing";
			Out.bNoticed = Cell(Work, Row, "Kind") == "Noticed";
			Out.bAsksSomeone = Row[0] == "AskForALetter";
			if (Out.bNoticed)
			{
				const int Noticed = CaseSim::FindName(NoticedNames, NoticedCount, Row[0].c_str());
				if (Noticed < 0)
				{
					Problems.push_back(Where + ": the custody code doesn't know when a judge would notice this");
				}
				Out.Noticed = Noticed < 0 ? ENoticed::Count : static_cast<ENoticed>(Noticed);
			}
			Out.Appointments = WholeCell(Work, Row, "Appointments", Where, Problems);
			Out.Cost = Cents(Work, Row, "CostUSD", Where);
			Out.Pays = Cents(Work, Row, "PaysUSD", Where);
			Out.ViewPoints = WholeCell(Work, Row, "ViewPoints", Where, Problems);
			Out.MaxTimes = WholeCell(Work, Row, "MaxTimes", Where, Problems);
			Out.AfterTimes = WholeCell(Work, Row, "AfterTimes", Where, Problems);
		}
		for (size_t Index = 0; Index < Load.WorkNames.size(); ++Index)
		{
			const std::string After = Cell(Work, Work.Rows[Index], "AfterWork");
			Data.Work[Index].AfterWork = Load.Work(After);
			if (After != "None" && Data.Work[Index].AfterWork < 0)
			{
				Problems.push_back(WhereOf("DT_DefenseWork", Work.Rows[Index]) + ": AfterWork '" + After + "' isn't a row of the table");
			}
		}

		const FCsvTable Lawyers = Read("DT_Lawyers");
		for (const FRowCells& Row : Lawyers.Rows)
		{
			const std::string Where = WhereOf("DT_Lawyers", Row);
			if (Room(Data.LawyerCount, MaxLawyers, Where))
			{
				FLawyerRow& Out = Data.Lawyers[Data.LawyerCount++];
				Load.LawyerNames.push_back(Row[0]);
				Out.bActive = Here(Lawyers, Row, Where);
				Out.QuestionsAtVisit = WholeCell(Lawyers, Row, "QuestionsAtVisit", Where, Problems);
				Out.SpotsArgued = WholeCell(Lawyers, Row, "SpotsArgued", Where, Problems);
				NumberCell(Lawyers, Row, "GuiltyCutPercent", Out.GuiltyCutPercent, Where, Problems);
			}
		}

		const FCsvTable Deals = Read("DT_Deals");
		OneEach(Deals, "DT_Deals", DealNames, DealCount, "deal", [&](const FRowCells& Row, int Index, const std::string& Where)
		{
			FDealRow& Out = Data.Deals[Index];
			Out.bActive = Here(Deals, Row, Where);
			Out.OfferDay = WholeCell(Deals, Row, "OfferDay", Where, Problems);
			Out.ExpiresDay = WholeCell(Deals, Row, "ExpiresDay", Where, Problems);
			Out.RungsDownWeak = WholeCell(Deals, Row, "RungsDownWeak", Where, Problems);
			Out.RungsDownStrong = WholeCell(Deals, Row, "RungsDownStrong", Where, Problems);
			Out.MaxSeverity = WholeCell(Deals, Row, "MaxSeverity", Where, Problems);
		});

		const FCsvTable Ladder = Read("DT_SentenceLadder");
		for (const FRowCells& Row : Ladder.Rows)
		{
			const std::string Where = WhereOf("DT_SentenceLadder", Row);
			if (!Room(Data.LadderCount, MaxLadder, Where))
			{
				continue;
			}
			FLadderRow& Out = Data.Ladder[Data.LadderCount++];
			Load.LadderNames.push_back(Row[0]);
			Load.LadderTitles.push_back(Cell(Ladder, Row, "DisplayName"));
			Out.Newest = CaseReleaseCell(Ladder, Row, Where, Problems);
			Out.Kind = static_cast<ESentence>(Name(Ladder, Row, "Kind", SentenceKindNames, SentenceKindCount, "a sentence", Where));
			// Prison isn't built yet, so its rungs stay out and the ladder stops below them.
			Out.bActive = Out.Newest <= Release && Out.Kind != ESentence::Prison;
			Out.Rung = WholeCell(Ladder, Row, "Rung", Where, Problems);
			Out.MaxPriors = WholeCell(Ladder, Row, "MaxPriors", Where, Problems);
			Out.bConviction = CaseBoolCell(Ladder, Row, "bConviction", Where, Problems);
			Out.Fine = Cents(Ladder, Row, "FineUSD", Where);
			Out.Days = WholeCell(Ladder, Row, "DaysOutside", Where, Problems);
		}

		const FCsvTable Factors = Read("DT_SentenceFactors");
		OneEach(Factors, "DT_SentenceFactors", FactorNames, FactorCount, "step", [&](const FRowCells& Row, int Index, const std::string& Where)
		{
			FFactorRow& Out = Data.Factors[Index];
			Out.bActive = Here(Factors, Row, Where);
			Out.Rungs = WholeCell(Factors, Row, "Rungs", Where, Problems);
			Out.MaxTimes = WholeCell(Factors, Row, "MaxTimes", Where, Problems);
		});

		const FCsvTable Events = Read("DT_CustodyEvents");
		for (const FRowCells& Row : Events.Rows)
		{
			const std::string Where = WhereOf("DT_CustodyEvents", Row);
			if (Cell(Events, Row, "Where") != "BailWeek" || !Room(Data.EventCount, MaxEvents, Where))
			{
				continue;
			}
			FEventRow& Out = Data.Events[Data.EventCount];
			Load.EventNames.push_back(Row[0]);
			Out.bActive = Here(Events, Row, Where);
			Out.Day = WholeCell(Events, Row, "Day", Where, Problems);
			Out.Hour = WholeCell(Events, Row, "Hour", Where, Problems);
			NumberCell(Events, Row, "Weight", Out.Weight, Where, Problems);
			const std::string Only = Cell(Events, Row, "OnlyWith");
			const int OnlyRule = CaseSim::FindName(RuleNames, RuleCount, Only.c_str());
			const int OnlyKind = CaseSim::FindName(CaseSim::EvidenceNames, EvidenceCount, Only.c_str());
			Out.OnlyWithRule = OnlyRule < 0 ? ERule::Count : static_cast<ERule>(OnlyRule);
			Out.OnlyWithEvidence = OnlyKind < 0 ? CaseSim::NoEvidence : static_cast<EEvidence>(OnlyKind);
			if (Only != "None" && OnlyRule < 0 && OnlyKind < 0)
			{
				Problems.push_back(Where + ": OnlyWith '" + Only + "' is no rule and no kind of evidence");
			}
			const int Calendar = CaseSim::FindName(CalendarNames, CalendarCount, Row[0].c_str());
			if (Calendar >= 0)
			{
				Data.Calendar[Calendar] = Data.EventCount;
			}
			++Data.EventCount;
		}

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}
}
