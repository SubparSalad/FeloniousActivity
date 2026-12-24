// After the arrest. See CustodyModel.h for how it goes, and docs/design/after-the-arrest.md for why.

#include "Custody/CustodyModel.h"

#include <cmath>

namespace CustodySim
{
	namespace
	{
		// Different from every other system's, so custody never shares a random stream (CaseModel.cpp, NewCase).
		constexpr std::uint64_t CustodyStream = 0xBA11B0D5C0A7D8E5ull;

		int ClampInt(int Value, int Low, int High)
		{
			return Value < Low ? Low : (Value > High ? High : Value);
		}

		// Written so that a NaN becomes Low.
		float ClampFloat(float Value, float Low, float High)
		{
			return !(Value > Low) ? Low : (Value < High ? Value : High);
		}

		// splitmix64, as in the case file: the whole random state is one number, so a save can
		// store it and a reload can't try for a better verdict.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		// 0 up to (not including) 1.
		float RandomShare(std::uint64_t& State)
		{
			return static_cast<float>(NextRandom(State) >> 40) / 16777216.f;
		}

		// 0 up to (not including) Count.
		int RandomIndex(std::uint64_t& State, int Count)
		{
			return Count > 1 ? static_cast<int>(NextRandom(State) % static_cast<std::uint64_t>(Count)) : 0;
		}

		// A percentage of some money, to the nearest cent.
		FCents PercentOf(FCents Amount, double Percent)
		{
			// Far past any bail, and small enough that a few of them still add up.
			constexpr double Most = 1e17;
			const double Part = static_cast<double>(Amount) * Percent / 100.0;
			return static_cast<FCents>(std::llround(Part < Most ? (Part > -Most ? Part : -Most) : Most));
		}

		int DayOf(FMinute Minute) { return CaseSim::DayOf(Minute); }
		int HourOf(FMinute Minute) { return CaseSim::HourOfDay(Minute); }

		// Midnight at the start of an in-game day.
		FMinute StartOf(int Day)
		{
			return static_cast<FMinute>(Day - 1) * MinutesPerDay;
		}

		FMinute At(int Day, int Hour)
		{
			return StartOf(Day) + static_cast<FMinute>(Hour) * MinutesPerHour;
		}

		std::uint32_t Bit(int Index) { return 1u << static_cast<unsigned>(Index); }
		std::uint32_t Bit(ERuleSet Set) { return Bit(static_cast<int>(Set)); }

		const FRuleRow& RowOf(const FData& Data, ERule Rule) { return Data.RuleRows[static_cast<int>(Rule)]; }
		const FFactorRow& RowOf(const FData& Data, EFactor Factor) { return Data.Factors[static_cast<int>(Factor)]; }

		// A row that can be used now, or null.
		template <typename TRow, int Max>
		const TRow* FindRow(const TRow (&Rows)[Max], int Count, int Index)
		{
			return Index >= 0 && Index < ClampInt(Count, 0, Max) && Rows[Index].bActive ? &Rows[Index] : nullptr;
		}

		const FRouteRow* RouteOf(const FCustody& Custody, const FData& Data)
		{
			return FindRow(Data.Routes, Data.RouteCount, Custody.Docket.Route);
		}

		// The one phone call, if it does this.
		const FCallRow* CallWith(const FCustody& Custody, const FData& Data, ECallEffect Effect)
		{
			const FCallRow* Row = FindRow(Data.Calls, Data.CallCount, Custody.Docket.Call);
			return Row && Row->Effect == Effect ? Row : nullptr;
		}

		const FLawyerRow& LawyerOf(const FData& Data, int Lawyer)
		{
			const FLawyerRow* Row = FindRow(Data.Lawyers, Data.LawyerCount, Lawyer);
			return Row ? *Row : Data.Lawyers[0]; // the first is the one everybody gets
		}

		const FEventRow* CalendarRow(const FData& Data, ECalendar Which)
		{
			return FindRow(Data.Events, Data.EventCount, Data.Calendar[static_cast<int>(Which)]);
		}

		int CalendarHour(const FData& Data, ECalendar Which)
		{
			const FEventRow* Row = CalendarRow(Data, Which);
			return Row ? Row->Hour : 0;
		}

		// Is this hour inside the row's? 22 to 6 goes past midnight, and 0 to 0 is all day.
		bool InHours(const FRuleRow& Row, int Hour)
		{
			if (Row.FromHour == Row.ToHour)
			{
				return true;
			}
			return Row.FromHour < Row.ToHour ? Hour >= Row.FromHour && Hour < Row.ToHour : Hour >= Row.FromHour || Hour < Row.ToHour;
		}

		bool InCustody(const FCustody& Custody)
		{
			return Custody.Phase != EPhase::Free && Custody.Phase != EPhase::ServingAtHome && Custody.Phase != EPhase::InsideCounty;
		}

		FEvent& Add(const FCustody& Custody, FEvents& OutEvents, EEventType Type)
		{
			FEvent Event;
			Event.Type = Type;
			Event.Minute = Custody.Minute;
			OutEvents.push_back(Event);
			return OutEvents.back();
		}

		// The next column of DT_CaughtCarryover applies.
		void Take(FCustody& Custody, CaseSim::ECaught To, FEvents& OutEvents)
		{
			if (To > Custody.Took)
			{
				FEvent& Event = Add(Custody, OutEvents, EEventType::Takes);
				Event.From = Custody.Took;
				Event.To = To;
				Custody.Took = To;
			}
		}

		// The charges that stand now: before the rulings, everything that was filed.
		CaseSim::FArrestReport Standing(const FCustody& Custody, const FFile& File)
		{
			return CaseSim::CourtReview(File.Case, File.Data, Custody.Docket.CaseNumber, CaseSim::FlatNoLine(File.Data));
		}

		int WorstOf(const CaseSim::FArrestReport& Report)
		{
			int Worst = 0;
			for (int Index = 0; Index < ClampInt(Report.ChargeCount, 0, CaseSim::MaxCharges); ++Index)
			{
				Worst = Report.Charges[Index].Severity > Worst ? Report.Charges[Index].Severity : Worst;
			}
			return Worst;
		}

		// ----- The rules you live under

		bool IsDuty(ERule Rule)
		{
			return Rule == ERule::CheckIn || Rule == ERule::Classes || Rule == ERule::AnkleMonitor || Rule == ERule::HoldAJob;
		}

		int DaysOfTerms(const FCustody& Custody) { return Custody.Terms.Days; }

		void PlanCall(FCustody& Custody, const FData& Data)
		{
			Custody.Terms.CallAt = 0;
			const int Day = DayOfTerms(Custody);
			if (!RuleApplies(Custody, Data, ERule::BondCalls) || Day < 1 || Day > DaysOfTerms(Custody))
			{
				return;
			}
			const FRuleRow& Row = RowOf(Data, ERule::BondCalls);
			const int Today = DayOf(Custody.Minute);
			// The hours of today that are still to come.
			int From = Row.FromHour;
			while (From < Row.ToHour && At(Today, From) <= Custody.Minute)
			{
				++From;
			}
			if (From < Row.ToHour)
			{
				Custody.Terms.CallAt = At(Today, From + RandomIndex(Custody.RandomState, Row.ToHour - From));
			}
		}

		// The days a duty or a visit can fall on, for time number Which: the day after the last one's end, to its own.
		void WindowOf(const FCustody& Custody, const FData& Data, ERule Rule, int Which, int& OutFirst, int& OutLast)
		{
			OutFirst = Which > 1 ? DutyDeadline(Custody, Data, Rule, Which - 1) + 1 : 1;
			OutLast = DutyDeadline(Custody, Data, Rule, Which);
		}

		void PlanVisit(FCustody& Custody, const FData& Data)
		{
			FTerms& Terms = Custody.Terms;
			Terms.VisitAt = 0;
			if (!RuleApplies(Custody, Data, ERule::DeputyVisits))
			{
				return;
			}
			const FRuleRow& Row = RowOf(Data, ERule::DeputyVisits);
			const int Hours = Row.ToHour - Row.FromHour;
			const int Times = DutyTimes(Custody, Data, ERule::DeputyVisits);
			while (Hours > 0 && Terms.VisitsPlanned < Times)
			{
				++Terms.VisitsPlanned;
				int First = 1;
				int Last = 0;
				WindowOf(Custody, Data, ERule::DeputyVisits, Terms.VisitsPlanned, First, Last);
				// The hours of its days that are still to come.
				int Open = 0;
				for (int Slot = 0; Slot < (Last - First + 1) * Hours; ++Slot)
				{
					Open += At(Terms.FirstDay + First - 1 + Slot / Hours, Row.FromHour + Slot % Hours) > Custody.Minute ? 1 : 0;
				}
				if (Open > 0)
				{
					// They are the last ones, so count back from the end.
					const int Slot = (Last - First + 1) * Hours - 1 - RandomIndex(Custody.RandomState, Open);
					Terms.VisitAt = At(Terms.FirstDay + First - 1 + Slot / Hours, Row.FromHour + Slot % Hours);
					return;
				}
			}
		}

		void StartTerms(FCustody& Custody, const FData& Data, std::uint32_t Sets, int Days)
		{
			Custody.Terms = FTerms{};
			Custody.Terms.Sets = Sets;
			Custody.Terms.FirstDay = DayOf(Custody.Minute);
			Custody.Terms.Days = Days;
			PlanCall(Custody, Data);
			PlanVisit(Custody, Data);
		}

		// The small events of a week on bail: different ones, on different days, after the first.
		void PlanSmallEvents(FCustody& Custody, const FFile& File, const FData& Data)
		{
			FDocket& Docket = Custody.Docket;
			const CaseSim::FCourtFile Court = CaseSim::CourtFile(File.Case, File.Data, Docket.CaseNumber);
			const int Rows = ClampInt(Data.EventCount, 0, MaxEvents);
			const int Days = ClampInt(Data.Rules.BailWeekDays, 1, 31) - 1; // days 2 and up
			const int Wanted = ClampInt(Data.Rules.SmallEventsPerWeek, 0, MaxSmallEvents < Days ? MaxSmallEvents : Days);
			bool bUsed[MaxEvents] = {};
			for (int Slot = 0; Slot < Wanted; ++Slot)
			{
				const auto CanHappen = [&](int Index)
				{
					const FEventRow& Row = Data.Events[Index];
					if (!Row.bActive || Row.Day > 0 || bUsed[Index])
					{
						return false;
					}
					if (Row.OnlyWithRule != ERule::Count)
					{
						return RuleApplies(Custody, Data, Row.OnlyWithRule);
					}
					return Row.OnlyWithEvidence == CaseSim::NoEvidence || Court.bInFile[static_cast<int>(Row.OnlyWithEvidence)];
				};
				float Weights = 0.f;
				int Last = -1;
				for (int Index = 0; Index < Rows; ++Index)
				{
					if (CanHappen(Index))
					{
						Weights += Data.Events[Index].Weight;
						Last = Index;
					}
				}
				if (Last < 0)
				{
					return;
				}
				float Left = RandomShare(Custody.RandomState) * Weights;
				int Picked = Last;
				for (int Index = 0; Index < Last; ++Index)
				{
					if (CanHappen(Index))
					{
						Left -= Data.Events[Index].Weight;
						if (Left < 0.f)
						{
							Picked = Index;
							break;
						}
					}
				}
				bUsed[Picked] = true;
				// A day nothing small happens on yet.
				int Day = RandomIndex(Custody.RandomState, Days - Slot);
				for (int Candidate = 2; Candidate <= Days + 1; ++Candidate)
				{
					bool bTaken = false;
					for (int Other = 0; Other < Slot; ++Other)
					{
						bTaken = bTaken || Docket.SmallEventDay[Other] == Candidate;
					}
					if (!bTaken && Day-- == 0)
					{
						Docket.SmallEvent[Slot] = Picked;
						Docket.SmallEventDay[Slot] = Candidate;
						break;
					}
				}
			}
		}

		// ----- Endings

		// The odd jobs somebody has done this week, counted from Monday (day 1).
		int WeekOf(const FCustody& Custody) { return (DayOf(Custody.Minute) - 1) / DaysPerWeek + 1; }
		int ShiftsThisWeek(const FCustody& Custody) { return Custody.DayWorkWeek == WeekOf(Custody) ? Custody.DayWorkShifts : 0; }

		// Through your own door, the first time since the arrest: the room as the search left it.
		void SeeTheRoom(FCustody& Custody, const FData& Data, FEvents& OutEvents)
		{
			if (!Custody.bBeenHome && CalendarRow(Data, ECalendar::HomeAgain))
			{
				Add(Custody, OutEvents, EEventType::Calendar).Index = Data.Calendar[static_cast<int>(ECalendar::HomeAgain)];
			}
			Custody.bBeenHome = true;
		}

		void ComeHome(FCustody& Custody, const FData& Data, int Expected, FEvents& OutEvents)
		{
			Add(Custody, OutEvents, EEventType::CameHome).Index = Expected;
			SeeTheRoom(Custody, Data, OutEvents);
		}

		void GoInside(FCustody& Custody, int Days, int HomeDay, FEvents& OutEvents)
		{
			Take(Custody, CaseSim::ECaught::Jail, OutEvents);
			FEvent& Event = Add(Custody, OutEvents, EEventType::WentInside);
			Event.Number = Days;
			Event.Index = HomeDay;
		}

		// Never more than is owed, whatever a damaged save says.
		FCents LateOf(const FCustody& Custody) { return Custody.FineLate < Custody.FineOwed ? Custody.FineLate : Custody.FineOwed; }

		// One more sum the court collects in parts, the first a while from now.
		void Owe(FCustody& Custody, const FData& Data, FCents Amount)
		{
			const int Parts = ClampInt(Data.Rules.FineParts, 1, 1000);
			Custody.FineLate = LateOf(Custody);
			Custody.FineOwed += Amount;
			Custody.FinePart = (Custody.FineOwed - Custody.FineLate + Parts - 1) / Parts;
			Custody.FinePaid = 0;
			Custody.FineDueAt = StartOf(DayOf(Custody.Minute) + ClampInt(Data.Rules.DaysPerFinePart, 1, 1000) + 1);
		}

		void WaitInside(FCustody& Custody, FEvents& OutEvents)
		{
			Custody.Phase = EPhase::WaitingInside;
			Custody.Docket.bWentInside = true;
			Custody.Terms.Sets = 0; // nobody to check on you
			Custody.Terms.bCallRinging = false;
			Custody.Terms.CallAt = 0;
			Custody.Terms.VisitAt = 0;
			GoInside(Custody, 0, Custody.Docket.CourtDay, OutEvents);
		}

		// Serves a row of the ladder. The conviction is already counted.
		void Serve(FCustody& Custody, const FData& Data, int Row, FEvents& OutEvents)
		{
			const FLadderRow& Sentence = Data.Ladder[Row];
			if (Sentence.Fine > 0)
			{
				Owe(Custody, Data, Sentence.Fine);
			}
			ERuleSet Set = ERuleSet::Count;
			switch (Sentence.Kind)
			{
			case ESentence::Program: Set = ERuleSet::Program; break;
			case ESentence::Probation: Set = ERuleSet::Probation; break;
			case ESentence::HouseArrest: Set = ERuleSet::HouseArrest; break;
			case ESentence::County:
				Custody.Phase = EPhase::InsideCounty;
				Custody.Sentence = Row;
				Custody.InsideUntil = Custody.Minute + static_cast<FMinute>(Sentence.Days) * MinutesPerDay;
				GoInside(Custody, Sentence.Days, DayOf(Custody.InsideUntil), OutEvents);
				return;
			case ESentence::Free:
			case ESentence::Fine:
			case ESentence::Prison:
			case ESentence::Count:
				break;
			}
			if (Set != ERuleSet::Count && Sentence.Days > 0)
			{
				Custody.Phase = EPhase::ServingAtHome;
				Custody.Sentence = Row;
				StartTerms(Custody, Data, Bit(Set), Sentence.Days);
			}
		}

		// The case is over, with this sentence, or none (Row -1: dropped, or not guilty).
		void EndCase(FCustody& Custody, const FFile& File, const FData& Data, const FSentence& Sentence, FCents& Cash, FEvents& OutEvents)
		{
			const FDocket Docket = Custody.Docket;
			const FRouteRow* Route = RouteOf(Custody, Data);
			if (Route && !Docket.bMissedCourt)
			{
				const FCents Back = PercentOf(Docket.Bail, Route->ReturnedPercent);
				if (Back > 0)
				{
					if (Route->Needs == ENeeds::Nothing)
					{
						Cash += Back; // a friend's, a family's or a crew's bail is theirs, not yours
						Custody.ToBank += Docket.FromBank < Back ? Docket.FromBank : Back;
					}
					FEvent& Event = Add(Custody, OutEvents, EEventType::BailReturned);
					Event.Amount = Back;
					Event.Index = Docket.Route;
				}
			}
			CaseSim::CloseCourtCase(File.Case, Docket.CaseNumber);
			Custody.Docket = FDocket{};
			Custody.Terms = FTerms{};
			Custody.Phase = EPhase::Free;
			if (Docket.StillToPay > 0)
			{
				Add(Custody, OutEvents, EEventType::BondOwed).Amount = Docket.StillToPay;
				Owe(Custody, Data, Docket.StillToPay);
			}
			if (Data.Rules.CourtCosts > 0) // even for a case that was dropped
			{
				Add(Custody, OutEvents, EEventType::CourtCosts).Amount = Data.Rules.CourtCosts;
				Owe(Custody, Data, Data.Rules.CourtCosts);
			}

			const FLadderRow* Row = FindRow(Data.Ladder, Data.LadderCount, Sentence.Row);
			if (Row)
			{
				Custody.Convictions += Row->bConviction ? 1 : 0;
				FEvent& Event = Add(Custody, OutEvents, EEventType::Sentenced);
				Event.Index = Sentence.Row;
				Event.Number = Sentence.Rung;
				Event.Amount = Row->Fine;
			}
			if (Docket.bWentInside && !(Row && Row->Kind == ESentence::County))
			{
				ComeHome(Custody, Data, Docket.CourtDay, OutEvents);
			}
			else if (!(Row && Row->Kind == ESentence::County))
			{
				SeeTheRoom(Custody, Data, OutEvents); // today's deal, straight from the cell
			}
			if (Row)
			{
				Serve(Custody, Data, Sentence.Row, OutEvents);
			}
		}

		// A sentence at home ends early: a broken rule too many, or a new arrest.
		void BreakSentence(FCustody& Custody, const FData& Data, ERule Rule, FEvents& OutEvents)
		{
			const FLadderRow* Row = FindRow(Data.Ladder, Data.LadderCount, Custody.Sentence);
			Custody.Convictions += Row && !Row->bConviction ? 1 : 0; // the program that would have kept the record clean
			FEvent& Event = Add(Custody, OutEvents, EEventType::SentenceBroken);
			Event.Index = Custody.Sentence;
			Event.Rule = Rule;
			Custody.Terms = FTerms{};
			Custody.Sentence = -1;
			Custody.Phase = EPhase::Free;
		}

		void SentenceServed(FCustody& Custody, FEvents& OutEvents)
		{
			Add(Custody, OutEvents, EEventType::SentenceServed).Index = Custody.Sentence;
			Custody.Terms = FTerms{};
			Custody.Sentence = -1;
			Custody.InsideUntil = 0;
			Custody.Phase = EPhase::Free;
		}

		// The docket is new: the cell, the call and the hearing are still to come.
		void StartBooking(FCustody& Custody, FEvents& OutEvents)
		{
			Custody.Docket.ArrestedAt = Custody.Minute;
			Custody.Terms = FTerms{};
			Custody.Phase = EPhase::Booked;
			Custody.bBeenHome = false;
			Custody.RentWaitDays = 0;
			Add(Custody, OutEvents, EEventType::Booked).Number = Custody.Docket.PriorArrests;
		}

		// County is over. If a warrant came in the meantime, you get as far as the gate.
		void LeaveCounty(FCustody& Custody, const FData& Data, FEvents& OutEvents)
		{
			const int Expected = DayOf(Custody.InsideUntil);
			SentenceServed(Custody, OutEvents);
			if (Custody.Docket.CaseNumber > 0)
			{
				StartBooking(Custody, OutEvents); // Took stays: there's been no day to earn anything since
				return;
			}
			ComeHome(Custody, Data, Expected, OutEvents);
		}

		// ----- Broken rules

		void AddStrikes(FCustody& Custody, const FData& Data, ERule Rule, int Strikes, FEvents& OutEvents)
		{
			if (Strikes <= 0)
			{
				return;
			}
			Custody.Terms.Strikes += Strikes;
			FEvent& Event = Add(Custody, OutEvents, EEventType::Strike);
			Event.Rule = Rule;
			Event.Number = Custody.Terms.Strikes;
			if (Custody.Terms.Strikes < Data.Rules.StrikesToRevoke)
			{
				return;
			}
			if (Custody.Phase == EPhase::OnBail)
			{
				Add(Custody, OutEvents, EEventType::Revoked).Rule = Rule;
				WaitInside(Custody, OutEvents);
			}
			else if (Custody.Phase == EPhase::ServingAtHome)
			{
				BreakSentence(Custody, Data, Rule, OutEvents);
				// The shortest stay the ladder has.
				int Shortest = -1;
				for (int Index = 0; Index < ClampInt(Data.LadderCount, 0, MaxLadder); ++Index)
				{
					const FLadderRow& Row = Data.Ladder[Index];
					if (Row.bActive && Row.Kind == ESentence::County && (Shortest < 0 || Row.Days < Data.Ladder[Shortest].Days))
					{
						Shortest = Index;
					}
				}
				if (Shortest >= 0)
				{
					Serve(Custody, Data, Shortest, OutEvents);
				}
			}
		}

		// Somebody noticed, or it's a duty nobody turned up for.
		void Broke(FCustody& Custody, const FData& Data, ERule Rule, FEvents& OutEvents)
		{
			const FRuleRow& Row = RowOf(Data, Rule);
			const int Times = ++Custody.Terms.Breaks[static_cast<int>(Rule)];
			FEvent& Event = Add(Custody, OutEvents, EEventType::RuleBroken);
			Event.Rule = Rule;
			Event.Number = Times;
			if (Times % ClampInt(Row.MissesPerStrike, 1, 1000) == 0)
			{
				AddStrikes(Custody, Data, Rule, Row.StrikesIfBroken, OutEvents);
			}
		}

		// The time number of a duty that is due on this day of the terms, or 0 after the last.
		int DueOn(const FCustody& Custody, const FData& Data, ERule Rule, int Day)
		{
			const int Times = DutyTimes(Custody, Data, Rule);
			for (int Which = 1; Which <= Times; ++Which)
			{
				if (Day <= DutyDeadline(Custody, Data, Rule, Which))
				{
					return Which;
				}
			}
			return 0;
		}

		void CheckDuties(FCustody& Custody, const FData& Data, int Day, FEvents& OutEvents)
		{
			const EPhase Phase = Custody.Phase;
			for (int Index = 0; Index < RuleCount && Custody.Phase == Phase; ++Index)
			{
				const ERule Rule = static_cast<ERule>(Index);
				if (!IsDuty(Rule) || !RuleApplies(Custody, Data, Rule))
				{
					continue;
				}
				const int Which = DueOn(Custody, Data, Rule, Day);
				if (Which > 0 && Day == DutyDeadline(Custody, Data, Rule, Which) && Custody.Terms.LastKept[Index] < Which)
				{
					Broke(Custody, Data, Rule, OutEvents);
				}
			}
		}

		// ----- The rulings

		void ThrowOutGaps(FCustody& Custody, const FFile& File, FEvents& OutEvents)
		{
			// Every item of the case, by id: throwing one out can take others with it.
			int Ids[CaseSim::MaxItems] = {};
			int Count = 0;
			for (int Index = 0; Index < ClampInt(File.Case.ItemCount, 0, CaseSim::MaxItems); ++Index)
			{
				const CaseSim::FItem& Item = File.Case.Items[Index];
				if (Item.bWithCourt && Item.CaseNumber == Custody.Docket.CaseNumber && Item.Custody == CaseSim::ECustody::Gap
					&& Item.Excluded == CaseSim::EExclusion::None)
				{
					Ids[Count++] = Item.Id;
				}
			}
			for (int Index = 0; Index < Count; ++Index)
			{
				const CaseSim::FItem* Item = CaseSim::FindItem(File.Case, Ids[Index]);
				const EEvidence Kind = Item ? Item->Kind : CaseSim::NoEvidence;
				if (CaseSim::ChallengeItem(File.Case, File.Data, Ids[Index]) == CaseSim::EChallenge::ThrownOut)
				{
					FEvent& Event = Add(Custody, OutEvents, EEventType::PaperworkGap);
					Event.Kind = Kind;
					Event.Index = Ids[Index];
				}
			}
		}

		// The best Left of the spots from First on, on top of the ones already in Keeps.
		void TryArguments(const FCustody& Custody, const FFile& File, const float (&Shares)[EvidenceCount], const int* Ready, int ReadyCount,
			int First, int Left, float (&Keeps)[EvidenceCount], float (&Best)[EvidenceCount], float& BestStrength)
		{
			if (Left == 0 || First >= ReadyCount)
			{
				const float Strength = CaseSim::WeighArguments(File.Case, File.Data, Custody.Docket.CaseNumber, Keeps).After.Total;
				if (BestStrength < 0.f || Strength < BestStrength)
				{
					BestStrength = Strength;
					for (int Kind = 0; Kind < EvidenceCount; ++Kind)
					{
						Best[Kind] = Keeps[Kind];
					}
				}
				return;
			}
			const int Kind = Ready[First];
			Keeps[Kind] = Shares[Kind];
			TryArguments(Custody, File, Shares, Ready, ReadyCount, First + 1, Left - 1, Keeps, Best, BestStrength);
			Keeps[Kind] = 1.f;
			if (ReadyCount - First > Left) // enough others to fill the lawyer's time
			{
				TryArguments(Custody, File, Shares, Ready, ReadyCount, First + 1, Left, Keeps, Best, BestStrength);
			}
		}

		// The case is dropped when too little is left, or when nothing left is a crime.
		bool DropIfWeak(FCustody& Custody, const FFile& File, const FData& Data, float Before, FCents& Cash, FEvents& OutEvents)
		{
			const CaseSim::FArrestReport Left = Standing(Custody, File);
			if (Left.bHeld && Left.ChargeCount > 0)
			{
				return false;
			}
			FEvent& Event = Add(Custody, OutEvents, EEventType::CaseDropped);
			Event.Before = Before;
			Event.After = Left.Strength;
			EndCase(Custody, File, Data, FSentence{}, Cash, OutEvents);
			return true;
		}

		// The judge's answers. The lawyer checks the paperwork for free, then argues the best of the
		// spots you finished. Returns whether the case was dropped.
		bool HearRulings(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
		{
			FDocket& Docket = Custody.Docket;
			const float AtFirst = CaseSim::CourtFile(File.Case, File.Data, Docket.CaseNumber).Split.Total;
			ThrowOutGaps(Custody, File, OutEvents);
			if (!Docket.bRuled)
			{
				Docket.bRuled = true;
				const CaseSim::FCourtFile Court = CaseSim::CourtFile(File.Case, File.Data, Docket.CaseNumber);
				float Shares[EvidenceCount] = {};
				int Ready[EvidenceCount] = {};
				int ReadyCount = 0;
				for (int Kind = 0; Kind < EvidenceCount; ++Kind)
				{
					const FSpotRow& Spot = Data.Spots[Kind];
					if (Court.bInFile[Kind] && SpotReady(Custody, Data, static_cast<EEvidence>(Kind)))
					{
						const bool bHelped = SpotHelped(Custody, Data, static_cast<EEvidence>(Kind));
						Shares[Kind] = ClampFloat(bHelped ? Spot.KeepsShareHelped : Spot.KeepsShare, 0.f, 1.f);
						Ready[ReadyCount++] = Kind;
					}
				}
				const int Argued = ClampInt(LawyerOf(Data, Custody.Lawyer).SpotsArgued, 0, ReadyCount);
				if (Argued > 0)
				{
					float Keeps[EvidenceCount];
					float Best[EvidenceCount];
					for (int Kind = 0; Kind < EvidenceCount; ++Kind)
					{
						Keeps[Kind] = 1.f;
						Best[Kind] = 1.f;
					}
					float BestStrength = -1.f;
					TryArguments(Custody, File, Shares, Ready, ReadyCount, 0, Argued, Keeps, Best, BestStrength);
					const CaseSim::FCourtRuling Ruling = CaseSim::RuleOnArguments(File.Case, File.Data, Docket.CaseNumber, Best);
					for (int Kind = 0; Kind < EvidenceCount; ++Kind)
					{
						if (Best[Kind] < 1.f)
						{
							FEvent& Event = Add(Custody, OutEvents, EEventType::Argued);
							Event.Kind = static_cast<EEvidence>(Kind);
							Event.Before = Ruling.Before.ByKind[Kind];
							Event.After = Ruling.After.ByKind[Kind];
							Event.bHelped = SpotHelped(Custody, Data, static_cast<EEvidence>(Kind));
						}
					}
					for (int Index = 0; Index < Ruling.FellCount; ++Index)
					{
						Add(Custody, OutEvents, EEventType::SearchFell).Index = Ruling.Fell[Index];
					}
				}
			}
			if (DropIfWeak(Custody, File, Data, AtFirst, Cash, OutEvents))
			{
				return true;
			}
			if (Docket.bLied && !Docket.bLieFound) // with no case left, nobody reads that far
			{
				Docket.bLieFound = true;
				Add(Custody, OutEvents, EEventType::LieFound);
			}
			return false;
		}

		// ----- Court

		void OpenCourt(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
		{
			// Again, for the paperwork of a second arrest. Everything else is ruled on once.
			if (HearRulings(Custody, File, Data, Cash, OutEvents))
			{
				return;
			}
			Custody.Phase = EPhase::InCourt;
			Custody.Terms.bCallRinging = false;
			Custody.Terms.CallAt = 0;
			Custody.Terms.VisitAt = 0;
			Add(Custody, OutEvents, Custody.Docket.bMissedCourt ? EEventType::BroughtToCourt : EEventType::CourtOpens);
		}

		int CourtHour(const FData& Data) { return RowOf(Data, ERule::ShowUp).FromHour; }

		FSentenceAsk AskFor(const FCustody& Custody, const FFile& File, const FData& Data)
		{
			const CaseSim::FArrestReport Charges = Standing(Custody, File);
			FSentenceAsk Ask;
			Ask.Charges = Charges.bHeld ? Charges.ChargeCount : 0;
			Ask.WorstCharge = Ask.Charges > 0 ? WorstOf(Charges) : 0;
			Ask.Convictions = Custody.Convictions;
			Ask.ViewPoints = JudgesView(Custody, Data).Points;
			Ask.bArrestedOnBail = Custody.Docket.bArrestedOnBail;
			return Ask;
		}

		// ----- The clock

		void EndOfDay(FCustody& Custody, const FData& Data, FEvents& OutEvents)
		{
			const int Day = DayOf(Custody.Minute) - 1; // it's just past midnight
			const int Which = Day - Custody.Terms.FirstDay + 1;
			if (Custody.Phase == EPhase::OnBail)
			{
				if (Which <= Custody.Terms.Days)
				{
					CheckDuties(Custody, Data, Which, OutEvents);
				}
				const FRouteRow* Route = RouteOf(Custody, Data);
				if (Custody.Phase == EPhase::OnBail && Route && Custody.Docket.StillToPay > 0 && Which == Route->PayLaterByDay)
				{
					Add(Custody, OutEvents, EEventType::PaymentMissed).Amount = Custody.Docket.StillToPay;
					Custody.Terms.Sets |= Bit(ERuleSet::Supervised);
					AddStrikes(Custody, Data, ERule::Count, 1, OutEvents);
					if (Custody.Phase == EPhase::OnBail)
					{
						PlanVisit(Custody, Data);
					}
				}
				if (Custody.Phase == EPhase::OnBail && Day >= Custody.Docket.CourtDay)
				{
					// Nobody came. Court goes on without you until they find you in the morning.
					Add(Custody, OutEvents, EEventType::MissedCourt);
					Custody.Docket.bMissedCourt = true;
					Custody.bEverMissedCourt = true;
					if (Custody.Docket.Paid > 0 && Route && Route->ReturnedPercent > 0.f)
					{
						FEvent& Event = Add(Custody, OutEvents, EEventType::BailLost);
						Event.Amount = PercentOf(Custody.Docket.Bail, Route->ReturnedPercent);
						Event.Index = Custody.Docket.Route;
					}
					Custody.Docket.CourtDay = Day + 1;
					AddStrikes(Custody, Data, ERule::ShowUp, RowOf(Data, ERule::ShowUp).StrikesIfBroken, OutEvents);
					if (Custody.Phase == EPhase::OnBail)
					{
						WaitInside(Custody, OutEvents);
					}
				}
			}
			else if (Custody.Phase == EPhase::ServingAtHome)
			{
				CheckDuties(Custody, Data, Which, OutEvents);
				if (Custody.Phase == EPhase::ServingAtHome && Which >= Custody.Terms.Days)
				{
					SentenceServed(Custody, OutEvents);
				}
			}
		}

		// What happens at fixed hours of the week, and the small things between.
		void RunCalendar(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
		{
			const int Day = DayOf(Custody.Minute) - Custody.Docket.FirstDay + 1;
			const int Hour = HourOf(Custody.Minute);
			const auto Happens = [&](int Index)
			{
				Add(Custody, OutEvents, EEventType::Calendar).Index = Index;
			};
			const int Offer = Data.Calendar[static_cast<int>(ECalendar::TheOffer)];
			const int Rulings = Data.Calendar[static_cast<int>(ECalendar::RulingsCall)];
			for (int Index = 0; Index < ClampInt(Data.EventCount, 0, MaxEvents); ++Index)
			{
				const FEventRow& Row = Data.Events[Index];
				if (!Row.bActive || Row.Day != Day || Row.Hour != Hour || Index == Data.Calendar[static_cast<int>(ECalendar::HomeAgain)])
				{
					continue;
				}
				if (Index == Rulings)
				{
					Happens(Index);
					if (HearRulings(Custody, File, Data, Cash, OutEvents))
					{
						return;
					}
				}
				else if (Index == Offer)
				{
					if (DealOffer(Custody, File, Data, EDeal::Midweek).Why == EResult::Done)
					{
						Happens(Index);
					}
				}
				else if (Custody.Phase == EPhase::OnBail)
				{
					Happens(Index); // the rest happens at home
				}
			}
			for (int Slot = 0; Slot < MaxSmallEvents && Custody.Phase == EPhase::OnBail; ++Slot)
			{
				const int Index = Custody.Docket.SmallEvent[Slot];
				const FEventRow* Row = Custody.Docket.SmallEventDay[Slot] == Day ? FindRow(Data.Events, Data.EventCount, Index) : nullptr;
				if (Row && Row->Hour == Hour)
				{
					Happens(Index);
				}
			}
		}

		// New trouble at home since the arrest. Police file it in a case of its own, and the judge hears of it.
		void LookAgain(FCustody& Custody, const FFile& File)
		{
			int Seen = 0;
			for (int Index = 0; Index < ClampInt(File.Case.ItemCount, 0, CaseSim::MaxItems); ++Index)
			{
				const CaseSim::FItem& Item = File.Case.Items[Index];
				const bool bAtHome = Item.Kind == EEvidence::NeighborTip || Item.Kind == EEvidence::SmellComplaint || Item.Kind == EEvidence::PatrolSighting;
				Seen += bAtHome && !Item.bWithCourt && Item.AddedAtMinute >= StartOf(Custody.Docket.FirstDay) ? 1 : 0;
			}
			// Some of it can fade from the file before court. The judge has it written down.
			Custody.Docket.SeenAgain = Seen > Custody.Docket.SeenAgain ? Seen : Custody.Docket.SeenAgain;
		}

		// The last of what the court collects.
		void CloseIfPaid(FCustody& Custody, FEvents& OutEvents)
		{
			if (Custody.FineOwed == 0)
			{
				Custody.FinePart = 0;
				Custody.FinePaid = 0;
				Custody.FineDueAt = 0;
				Add(Custody, OutEvents, EEventType::FinePaid);
			}
		}

		// A part is due. Last time's, if nobody paid it, is taken at the door from whatever the player
		// has past BrokeBelow. This time's, if nobody paid it, gets a fee and a phone call.
		void FineIsDue(FCustody& Custody, const FData& Data, FCents& Cash, FEvents& OutEvents)
		{
			Custody.FineDueAt += static_cast<FMinute>(ClampInt(Data.Rules.DaysPerFinePart, 1, 1000)) * MinutesPerDay;
			if (Custody.Phase == EPhase::InsideCounty || Custody.Phase == EPhase::WaitingInside)
			{
				return; // nobody calls a cell about a bill
			}
			Custody.FineLate = LateOf(Custody);
			const FCents Spare = Cash > Data.Rules.BrokeBelow ? Cash - Data.Rules.BrokeBelow : 0;
			const FCents Taken = Spare < Custody.FineLate ? Spare : Custody.FineLate;
			if (Taken > 0)
			{
				Cash -= Taken;
				Custody.Collected += Taken;
				Custody.FineOwed -= Taken;
				Custody.FineLate -= Taken;
				Add(Custody, OutEvents, EEventType::FineCollected).Amount = Taken;
			}
			const FCents ToCome = Custody.FineOwed - Custody.FineLate + Custody.FinePaid; // the parts not late yet
			const FCents Part = Custody.FinePart < ToCome ? Custody.FinePart : ToCome;
			if (Custody.FinePaid < Part)
			{
				const FCents Fee = PercentOf(Part - Custody.FinePaid, static_cast<double>(Data.Rules.FineLateFeePercent));
				Custody.FineOwed += Fee;
				Custody.FineLate += Part - Custody.FinePaid + Fee;
			}
			Custody.FinePaid = Custody.FinePaid > Custody.FinePart ? Custody.FinePaid - Custody.FinePart : 0; // paid ahead
			if (Custody.FineLate > 0)
			{
				Add(Custody, OutEvents, EEventType::FineCall).Amount = Custody.FineLate;
			}
			CloseIfPaid(Custody, OutEvents);
		}

		void RunHour(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
		{
			const int Hour = HourOf(Custody.Minute);
			if (Custody.Terms.bCallRinging)
			{
				Custody.Terms.bCallRinging = false;
				Broke(Custody, Data, ERule::BondCalls, OutEvents);
			}
			if (Hour == 0)
			{
				EndOfDay(Custody, Data, OutEvents);
				if (Custody.Phase == EPhase::OnBail)
				{
					PlanCall(Custody, Data);
				}
			}
			if (Custody.FineOwed > 0 && Custody.Minute >= Custody.FineDueAt)
			{
				FineIsDue(Custody, Data, Cash, OutEvents);
			}
			if (Custody.Terms.CallAt > 0 && Custody.Minute >= Custody.Terms.CallAt)
			{
				Custody.Terms.CallAt = 0;
				Custody.Terms.bCallRinging = true;
				Add(Custody, OutEvents, EEventType::BondCall);
			}
			if (Custody.Terms.VisitAt > 0 && Custody.Minute >= Custody.Terms.VisitAt)
			{
				Add(Custody, OutEvents, EEventType::DeputyVisit);
				PlanVisit(Custody, Data);
			}
			if (Custody.Phase == EPhase::OnBail)
			{
				LookAgain(Custody, File);
			}
			if (Custody.Phase == EPhase::OnBail || Custody.Phase == EPhase::WaitingInside)
			{
				RunCalendar(Custody, File, Data, Cash, OutEvents);
			}
			if (Custody.Phase == EPhase::WaitingInside && Custody.Minute >= At(Custody.Docket.CourtDay, CourtHour(Data)))
			{
				OpenCourt(Custody, File, Data, Cash, OutEvents);
			}
			if (Custody.Phase == EPhase::InsideCounty && Custody.Minute >= Custody.InsideUntil)
			{
				LeaveCounty(Custody, Data, OutEvents);
			}
		}

		// What an appointment costs and pays. Nothing changes unless there's time and money for it.
		EResult Spend(FCustody& Custody, const FData& Data, int Appointments, FCents Cost, FCents Pays, FCents& Cash)
		{
			if (Appointments > AppointmentsLeft(Custody, Data))
			{
				return EResult::NoAppointments;
			}
			if (Cash < Cost)
			{
				return EResult::NotEnoughMoney;
			}
			const int Today = DayOf(Custody.Minute);
			if (Custody.SlotsOnDay != Today)
			{
				Custody.SlotsOnDay = Today;
				Custody.SlotsUsed = 0;
			}
			Custody.SlotsUsed += Appointments;
			Cash += Pays - Cost;
			return EResult::Done;
		}

		void CountShift(FCustody& Custody, const FWorkRow& Row, EResult Result)
		{
			if (Result == EResult::Done && Row.Pays > 0)
			{
				Custody.DayWorkShifts = ShiftsThisWeek(Custody) + 1;
				Custody.DayWorkWeek = WeekOf(Custody);
			}
		}

		// The right answer to the one guess. The undercover buyer nearly always counts most, and knowing
		// that helps nobody, so it's the strongest lead the week can do something about: guessing right
		// saves some digging. What a search found doesn't count, because by then they were in the room.
		EEvidence WhatGaveYouAway(const FFile& File, const FData& Data, const CaseSim::FArrestReport& Report)
		{
			const CaseSim::FCourtFile Court = CaseSim::CourtFile(File.Case, File.Data, Report.CaseNumber);
			EEvidence Best = Report.TopCount > 0 ? Report.TopKinds[0] : CaseSim::NoEvidence;
			float Most = 0.f;
			for (int Kind = 0; Kind < EvidenceCount; ++Kind)
			{
				const bool bFound = (Kind >= static_cast<int>(EEvidence::ProductSeized) && Kind <= static_cast<int>(EEvidence::PhoneSeized))
					|| Kind == static_cast<int>(EEvidence::NotebookSeized);
				const bool bWorkable = Data.Spots[Kind].bActive && Data.Spots[Kind].Appointments > 0;
				if (!bFound && bWorkable && Court.Split.ByKind[Kind] > Most)
				{
					Most = Court.Split.ByKind[Kind];
					Best = static_cast<EEvidence>(Kind);
				}
			}
			return Best;
		}

		// A new case goes into the one on the docket.
		void JoinDocket(FCustody& Custody, const FFile& File, const CaseSim::FArrestReport& Report)
		{
			FDocket& Docket = Custody.Docket;
			CaseSim::JoinCourtCases(File.Case, Report.CaseNumber, Docket.CaseNumber);
			const int Worst = WorstOf(Report);
			Docket.WorstCharge = Worst > Docket.WorstCharge ? Worst : Docket.WorstCharge;
			// Before the hearing the judge adds it all up. Later the bail is set.
			Docket.ChargesBail = Docket.Route < 0 ? Standing(Custody, File).BailCents : Docket.ChargesBail;
		}
	}

	// ----- Booking

	FCustody NewCustody(std::uint64_t Seed, FMinute Minute)
	{
		FCustody Custody;
		Custody.Minute = Minute;
		Custody.RandomState = Seed ^ CustodyStream;
		NextRandom(Custody.RandomState);
		return Custody;
	}

	EResult Book(FCustody& Custody, const FFile& File, const FData& Data, const CaseSim::FArrestReport& Report,
		const FPast& Past, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		const bool bAtLiberty = Custody.Phase == EPhase::Free || Custody.Phase == EPhase::OnBail || Custody.Phase == EPhase::ServingAtHome;
		if (Report.CaseNumber <= 0 || Report.CaseNumber == Custody.Docket.CaseNumber) // nobody is booked twice for one case
		{
			return EResult::NotNow;
		}
		if (!Report.bHeld || Report.ChargeCount <= 0)
		{
			// Everybody knows it was you, and nobody can say what you did.
			if (Report.bHeld)
			{
				CaseSim::CloseCourtCase(File.Case, Report.CaseNumber);
			}
			if (bAtLiberty)
			{
				Add(Custody, OutEvents, EEventType::LetGo);
			}
			return EResult::NothingToCharge;
		}
		if (Custody.Phase == EPhase::OnBail)
		{
			JoinDocket(Custody, File, Report);
			Custody.Docket.bArrestedOnBail = true;
			Custody.Took = CaseSim::ECaught::None; // a new arrest takes what it finds
			Add(Custody, OutEvents, EEventType::Booked).Number = Report.PriorArrests;
			AddStrikes(Custody, Data, ERule::NoNewArrests, RowOf(Data, ERule::NoNewArrests).StrikesIfBroken, OutEvents);
			if (Custody.Phase == EPhase::OnBail)
			{
				// Whatever the table says about strikes, nobody walks out of this one.
				Add(Custody, OutEvents, EEventType::Revoked).Rule = ERule::NoNewArrests;
				WaitInside(Custody, OutEvents);
			}
			return EResult::Done;
		}
		if (!bAtLiberty && Custody.Docket.CaseNumber > 0)
		{
			// The cell, the wait, the courtroom, or a second warrant in county: one more folder in the same case.
			JoinDocket(Custody, File, Report);
			const FRouteRow* Route = RouteOf(Custody, Data);
			Custody.Docket.bArrestedOnBail = Custody.Docket.bArrestedOnBail || (Route && Route->bGetsYouOut);
			if (Custody.Phase == EPhase::InCourt)
			{
				ThrowOutGaps(Custody, File, OutEvents); // everything else is ruled on once
			}
			Add(Custody, OutEvents, EEventType::ChargesAdded).Number = Standing(Custody, File).ChargeCount;
			return EResult::Done;
		}
		if (Custody.Phase == EPhase::ServingAtHome)
		{
			BreakSentence(Custody, Data, ERule::NoNewArrests, OutEvents);
		}
		FDocket Docket;
		Docket.CaseNumber = Report.CaseNumber;
		Docket.PriorArrests = Report.PriorArrests;
		Docket.GaveAway = WhatGaveYouAway(File, Data, Report);
		Docket.ChargesBail = Report.BailCents;
		Docket.WorstCharge = WorstOf(Report);
		Docket.Past = Past;
		Custody.Docket = Docket;
		if (Custody.Phase == EPhase::InsideCounty)
		{
			Custody.Docket.ArrestedAt = Custody.Minute;
			Add(Custody, OutEvents, EEventType::ChargesAdded).Number = Report.ChargeCount;
			return EResult::Done; // the hearing is at the gate (LeaveCounty)
		}
		StartBooking(Custody, OutEvents);
		Custody.Took = CaseSim::ECaught::None;
		Take(Custody, CaseSim::ECaught::Bail, OutEvents);
		return EResult::Done;
	}

	EResult TakePhoto(FCustody& Custody, EFace Face)
	{
		if (Custody.Phase != EPhase::Booked)
		{
			return EResult::NotNow;
		}
		if (Face == EFace::None || Face >= EFace::Count)
		{
			return EResult::NoSuchThing;
		}
		Custody.Photo = Face;
		return EResult::Done;
	}

	EResult AnswerQuestion(FCustody& Custody, EAnswer Answer)
	{
		FDocket& Docket = Custody.Docket;
		if (Custody.Phase != EPhase::Booked)
		{
			return EResult::NotNow;
		}
		if (Answer >= EAnswer::Count)
		{
			return EResult::NoSuchThing;
		}
		if (Docket.bAskedForLawyer || Docket.Answered >= QuestionsAtBooking)
		{
			return EResult::AlreadyDone;
		}
		if (Answer == EAnswer::Lawyer)
		{
			Docket.bAskedForLawyer = true;
			return EResult::Done;
		}
		++Docket.Answered;
		Docket.bLied = Docket.bLied || Answer == EAnswer::Lie;
		return EResult::Done;
	}

	EResult MakeCall(FCustody& Custody, const FData& Data, int Call, const FHelpers& Helpers, bool bTakeMoney, FCents& Cash)
	{
		if (Custody.Phase != EPhase::Booked)
		{
			return EResult::NotNow;
		}
		const FCallRow* Row = FindRow(Data.Calls, Data.CallCount, Call);
		if (!Row)
		{
			return EResult::NoSuchThing;
		}
		if (Custody.Docket.Call >= 0)
		{
			return EResult::AlreadyDone;
		}
		if ((Row->Effect == ECallEffect::FriendHelps && !Helpers.bFriend) || (Row->Effect == ECallEffect::CrewRunsThings && !Helpers.bCrew))
		{
			return EResult::NobodyToHelp;
		}
		Custody.Docket.Call = Call;
		if (Row->Effect == ECallEffect::MoneyOffer && bTakeMoney)
		{
			Cash += PercentOf(100, static_cast<double>(Row->EffectAmount) * 100.0); // dollars to cents
		}
		if (Row->Effect == ECallEffect::RentWaits)
		{
			Custody.RentWaitDays = static_cast<int>(Row->EffectAmount);
		}
		return EResult::Done;
	}

	EResult GuessWhy(FCustody& Custody, EEvidence Kind)
	{
		if (Custody.Phase != EPhase::Booked)
		{
			return EResult::NotNow;
		}
		if (Kind >= EEvidence::Count)
		{
			return EResult::NoSuchThing;
		}
		if (Custody.Docket.bGuessed)
		{
			return EResult::AlreadyDone;
		}
		Custody.Docket.bGuessed = true;
		Custody.Docket.bGuessedRight = Kind == Custody.Docket.GaveAway;
		return EResult::Done;
	}

	int QuestionsLeft(const FCustody& Custody, const FData& Data)
	{
		if (Custody.Phase != EPhase::Booked)
		{
			return 0;
		}
		int Left = LawyerOf(Data, Custody.Lawyer).QuestionsAtVisit;
		for (const ECallEffect Effect : { ECallEffect::LawyerEarly, ECallEffect::ExtraQuestions })
		{
			if (const FCallRow* Row = CallWith(Custody, Data, Effect))
			{
				Left += static_cast<int>(Row->EffectAmount);
			}
		}
		for (std::uint32_t Asked = Custody.Docket.Explained; Asked != 0; Asked &= Asked - 1)
		{
			--Left;
		}
		return Left > 0 ? Left : 0;
	}

	EResult AskAbout(FCustody& Custody, const FFile& File, const FData& Data, EEvidence Kind)
	{
		if (Custody.Phase != EPhase::Booked)
		{
			return EResult::NotNow;
		}
		if (Kind >= EEvidence::Count || !CaseSim::CourtFile(File.Case, File.Data, Custody.Docket.CaseNumber).bInFile[static_cast<int>(Kind)])
		{
			return EResult::NotInFile;
		}
		const std::uint32_t Line = Bit(static_cast<int>(Kind));
		if ((Custody.Docket.Explained & Line) != 0)
		{
			return EResult::AlreadyDone;
		}
		if (QuestionsLeft(Custody, Data) <= 0)
		{
			return EResult::NoAppointments;
		}
		Custody.Docket.Explained |= Line;
		return EResult::Done;
	}

	EResult HireLawyer(FCustody& Custody, const FData& Data, int Lawyer)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (!FindRow(Data.Lawyers, Data.LawyerCount, Lawyer))
		{
			return EResult::NoSuchThing;
		}
		if (Custody.Phase == EPhase::InCourt)
		{
			return EResult::NotNow; // not halfway through a hearing
		}
		Custody.Lawyer = Lawyer;
		return EResult::Done;
	}

	// ----- The hearing

	FBailSheet BailSheet(const FCustody& Custody, const FData& Data)
	{
		FBailSheet Sheet;
		if (Custody.Phase != EPhase::Booked)
		{
			return Sheet;
		}
		const FRules& Rules = Data.Rules;
		const FDocket& Docket = Custody.Docket;
		Sheet.Charges = Docket.ChargesBail;
		Sheet.ForPriors = PercentOf(Sheet.Charges, static_cast<double>(Docket.PriorArrests) * static_cast<double>(Rules.BailPerPriorPercent));
		Sheet.ForMissedCourt = Custody.bEverMissedCourt ? PercentOf(Sheet.Charges + Sheet.ForPriors, static_cast<double>(Rules.BailMissedCourtPercent)) : 0;
		const FCents Before = Sheet.Charges + Sheet.ForPriors + Sheet.ForMissedCourt;
		const double Ties = static_cast<double>(Docket.Past.Ties) * static_cast<double>(Rules.BailPerTiePercent);
		const double Most = static_cast<double>(Rules.BailMaxTiesPercent);
		Sheet.OffForTies = PercentOf(Before, Ties < Most ? Ties : Most);
		Sheet.Total = Before - Sheet.OffForTies;
		return Sheet;
	}

	FRouteOffer RouteOffer(const FCustody& Custody, const FData& Data, int Route, const FHelpers& Helpers, FCents Cash)
	{
		FRouteOffer Offer;
		const FRouteRow* Row = FindRow(Data.Routes, Data.RouteCount, Route);
		if (Custody.Phase != EPhase::Booked)
		{
			Offer.Why = EResult::NotNow;
			return Offer;
		}
		if (!Row)
		{
			return Offer;
		}
		const FCents Bail = BailSheet(Custody, Data).Total;
		Offer.Now = PercentOf(Bail, static_cast<double>(Row->PayNowPercent));
		Offer.Later = PercentOf(Bail, static_cast<double>(Row->PayLaterPercent));
		Offer.Back = PercentOf(Bail, static_cast<double>(Row->ReturnedPercent));
		if (Row->Rules == ERuleSet::Bond)
		{
			if (const FCallRow* Call = CallWith(Custody, Data, ECallEffect::BondReady))
			{
				Offer.Now -= PercentOf(Offer.Now, static_cast<double>(Call->EffectAmount));
			}
		}
		const bool bHelp = Row->Needs == ENeeds::Nothing || (Row->Needs == ENeeds::Friend && Helpers.bFriend)
			|| (Row->Needs == ENeeds::SafetyNet && Helpers.bSafetyNet) || (Row->Needs == ENeeds::Crew && Helpers.bCrew);
		if (Custody.Docket.WorstCharge > Row->MaxSeverity)
		{
			Offer.Why = EResult::TooSerious;
		}
		else if (Custody.Docket.PriorArrests > Row->MaxPriors)
		{
			Offer.Why = EResult::TooManyArrests;
		}
		else if (!bHelp)
		{
			Offer.Why = EResult::NobodyToHelp;
		}
		else
		{
			Offer.Why = Cash < Offer.Now ? EResult::NotEnoughMoney : EResult::Done;
		}
		return Offer;
	}

	EResult ChooseRoute(FCustody& Custody, const FFile& File, const FData& Data, int Route, const FHelpers& Helpers, FCents& Cash, FEvents& OutEvents)
	{
		const FRouteOffer Offer = RouteOffer(Custody, Data, Route, Helpers, Cash);
		if (Offer.Why != EResult::Done)
		{
			return Offer.Why;
		}
		const FRouteRow& Row = Data.Routes[Route];
		FDocket& Docket = Custody.Docket;
		Cash -= Offer.Now;
		Docket.Route = Route;
		Docket.Bail = BailSheet(Custody, Data).Total;
		Docket.Paid = Offer.Now;
		Docket.StillToPay = Offer.Later;
		Docket.FirstDay = DayOf(Custody.Minute);
		Docket.CourtDay = Docket.FirstDay + Data.Rules.BailWeekDays;
		if (Row.bGetsYouOut)
		{
			Custody.Phase = EPhase::OnBail;
			StartTerms(Custody, Data, Bit(Row.Rules), Data.Rules.BailWeekDays);
			PlanSmallEvents(Custody, File, Data);
			Add(Custody, OutEvents, EEventType::OnBail).Index = Route;
			// Days at home again, so a stay in county has something to take.
			Custody.Took = Custody.Took > CaseSim::ECaught::Bail ? CaseSim::ECaught::Bail : Custody.Took;
			SeeTheRoom(Custody, Data, OutEvents);
			// The day didn't wait: what it held before you got out reaches you at the door.
			for (int Index = 0; Index < ClampInt(Data.EventCount, 0, MaxEvents); ++Index)
			{
				const FEventRow& Event = Data.Events[Index];
				if (Event.bActive && Event.Day == 1 && Event.Hour <= HourOf(Custody.Minute) && Index != Data.Calendar[static_cast<int>(ECalendar::HomeAgain)])
				{
					Add(Custody, OutEvents, EEventType::Calendar).Index = Index;
				}
			}
		}
		else
		{
			Custody.Phase = EPhase::WaitingInside;
			StartTerms(Custody, Data, 0, Data.Rules.BailWeekDays);
			WaitInside(Custody, OutEvents);
		}
		return EResult::Done;
	}

	// ----- The clock

	void AdvanceTo(FCustody& Custody, const FFile& File, const FData& Data, FMinute Minute, FCents& Cash, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			Custody.Minute = Minute > Custody.Minute ? Minute : Custody.Minute;
			return;
		}
		while (Custody.Minute < Minute)
		{
			if (Custody.Phase == EPhase::Free && Custody.FineOwed <= 0)
			{
				break; // nothing to do until the next arrest
			}
			const FMinute Next = (Custody.Minute / MinutesPerHour + 1) * MinutesPerHour;
			if (Next > Minute)
			{
				break;
			}
			Custody.Minute = Next;
			RunHour(Custody, File, Data, Cash, OutEvents);
		}
		Custody.Minute = Minute > Custody.Minute ? Minute : Custody.Minute;
	}

	int DayOfTerms(const FCustody& Custody)
	{
		if (Custody.Phase == EPhase::OnBail || Custody.Phase == EPhase::WaitingInside || Custody.Phase == EPhase::ServingAtHome)
		{
			return DayOf(Custody.Minute) - Custody.Terms.FirstDay + 1;
		}
		return 0;
	}

	int LastDayOfGrace(const FData& Data, int HomeDay)
	{
		return HomeDay + (Data.Rules.GraceDaysAfterRelease > 1 ? Data.Rules.GraceDaysAfterRelease - 1 : 0);
	}

	EResult EndStay(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (Custody.Phase == EPhase::WaitingInside)
		{
			OpenCourt(Custody, File, Data, Cash, OutEvents);
			return EResult::Done;
		}
		if (Custody.Phase == EPhase::InsideCounty)
		{
			LeaveCounty(Custody, Data, OutEvents);
			return EResult::Done;
		}
		return EResult::NotNow;
	}

	// ----- The week

	FMinute BackAt(const FCustody& Custody, const FData& Data, int Appointments)
	{
		const int Hours = Appointments > 0 && Data.Rules.bEnabled ? Appointments * Data.Rules.AppointmentHours : 0;
		return Custody.Minute + static_cast<FMinute>(Hours) * MinutesPerHour;
	}

	int AppointmentsLeft(const FCustody& Custody, const FData& Data)
	{
		const FRules& Rules = Data.Rules;
		const int Today = DayOf(Custody.Minute);
		int Total = 0;
		if (!Rules.bEnabled)
		{
			return 0;
		}
		if (Custody.Phase == EPhase::OnBail)
		{
			const int Day = DayOfTerms(Custody);
			if (Day == 1)
			{
				Total = Rules.FirstDayAppointments + (Custody.Docket.bGuessedRight ? Rules.GuessAppointments : 0);
			}
			else if (Day <= Custody.Terms.Days)
			{
				Total = Rules.AppointmentsPerDay;
			}
		}
		else if (Custody.Phase == EPhase::ServingAtHome || Custody.Phase == EPhase::Free)
		{
			Total = Rules.AppointmentsPerDay;
		}
		const int Left = Total - (Custody.SlotsOnDay == Today ? Custody.SlotsUsed : 0);
		return Left > 0 ? Left : 0;
	}

	bool SpotReady(const FCustody& Custody, const FData& Data, EEvidence Kind)
	{
		const int Index = static_cast<int>(Kind);
		return Index < EvidenceCount && Data.Spots[Index].bActive && Data.Spots[Index].Appointments > 0
			&& Custody.Docket.SpotSessions[Index] >= Data.Spots[Index].Appointments;
	}

	bool SpotHelped(const FCustody& Custody, const FData& Data, EEvidence Kind)
	{
		const int Index = static_cast<int>(Kind);
		if (Index >= EvidenceCount || !Data.Spots[Index].bActive)
		{
			return false;
		}
		const auto Has = [&Custody](EHelp Help) { return Help != EHelp::None && Help < EHelp::Count && Custody.Docket.Past.bHelps[static_cast<int>(Help)]; };
		return Has(Data.Spots[Index].HelpedByEvent) || Has(Data.Spots[Index].HelpedByItem);
	}

	EResult WorkSpot(FCustody& Custody, const FFile& File, const FData& Data, EEvidence Kind, FCents& Cash)
	{
		if (Custody.Phase != EPhase::OnBail || Custody.Docket.bRuled)
		{
			return EResult::NotNow;
		}
		const int Index = static_cast<int>(Kind);
		if (Index >= EvidenceCount || !CaseSim::CourtFile(File.Case, File.Data, Custody.Docket.CaseNumber).bInFile[Index])
		{
			return EResult::NotInFile;
		}
		const FSpotRow& Row = Data.Spots[Index];
		if (!Row.bActive || Row.Appointments <= 0)
		{
			return EResult::NoWeakSpot;
		}
		if (SpotReady(Custody, Data, Kind))
		{
			return EResult::AlreadyDone;
		}
		const EResult Result = Spend(Custody, Data, 1, Custody.Docket.SpotSessions[Index] == 0 ? Row.Cost : 0, 0, Cash);
		Custody.Docket.SpotSessions[Index] += Result == EResult::Done ? 1 : 0;
		return Result;
	}

	EResult DoWork(FCustody& Custody, const FData& Data, int Work, FCents& Cash)
	{
		const FWorkRow* Row = FindRow(Data.Work, Data.WorkCount, Work);
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (!Row || Row->bNoticed)
		{
			return EResult::NoSuchThing;
		}
		if (Custody.Phase != EPhase::OnBail)
		{
			// No judge is looking, so all there is is a day's pay for somebody who needs it.
			const bool bOffered = (Custody.Phase == EPhase::ServingAtHome || Custody.Phase == EPhase::Free) && ShiftsThisWeek(Custody) < Data.Rules.DayWorkPerWeek
				&& !RuleApplies(Custody, Data, ERule::StayHome) && Cash < Data.Rules.BrokeBelow;
			const EResult Result = bOffered && Row->Pays > 0 ? Spend(Custody, Data, Row->Appointments, Row->Cost, Row->Pays, Cash) : EResult::NotNow;
			CountShift(Custody, *Row, Result);
			return Result;
		}
		int* Done = Custody.Docket.WorkDone;
		if (Row->AfterWork >= 0 && Done[Row->AfterWork] < Row->AfterTimes)
		{
			return EResult::NotFirst;
		}
		if (Done[Work] >= Row->MaxTimes)
		{
			return EResult::AlreadyDone;
		}
		if (Row->bAsksSomeone && Done[Work] >= Custody.Docket.Past.Speakers)
		{
			return EResult::NobodyToHelp;
		}
		const EResult Result = Spend(Custody, Data, Row->Appointments, Row->Cost, Row->Pays, Cash);
		Done[Work] += Result == EResult::Done ? 1 : 0;
		CountShift(Custody, *Row, Result);
		return Result;
	}

	bool RuleApplies(const FCustody& Custody, const FData& Data, ERule Rule)
	{
		return Rule < ERule::Count && (Custody.Phase == EPhase::OnBail || Custody.Phase == EPhase::ServingAtHome)
			&& RowOf(Data, Rule).bActive && (RowOf(Data, Rule).Sets & Custody.Terms.Sets) != 0;
	}

	int DutyTimes(const FCustody& Custody, const FData& Data, ERule Rule)
	{
		if (!RuleApplies(Custody, Data, Rule) || RowOf(Data, Rule).TimesPerWeek <= 0 || Custody.Terms.Days <= 0)
		{
			return 0;
		}
		// So many a week, to the nearest, over all the days: never none, and never more than one a day.
		const int Times = (RowOf(Data, Rule).TimesPerWeek * Custody.Terms.Days * 2 + DaysPerWeek) / (2 * DaysPerWeek);
		return ClampInt(Times, 1, Custody.Terms.Days);
	}

	int DutyDeadline(const FCustody& Custody, const FData& Data, ERule Rule, int Which)
	{
		const int Times = DutyTimes(Custody, Data, Rule);
		return Times > 0 && Which >= 1 && Which <= Times ? (Custody.Terms.Days * Which + Times - 1) / Times : 0;
	}

	EResult KeepDuty(FCustody& Custody, const FData& Data, ERule Rule)
	{
		if (!RuleApplies(Custody, Data, Rule) || !IsDuty(Rule))
		{
			return EResult::NotYourRule;
		}
		const FRuleRow& Row = RowOf(Data, Rule);
		const int Which = DueOn(Custody, Data, Rule, DayOfTerms(Custody));
		if (Which == 0 || !InHours(Row, HourOf(Custody.Minute)))
		{
			return EResult::NotNow;
		}
		int& Kept = Custody.Terms.LastKept[static_cast<int>(Rule)];
		if (Kept >= Which)
		{
			return EResult::AlreadyDone;
		}
		FCents Nothing = 0;
		const EResult Result = Spend(Custody, Data, Row.Appointments, 0, 0, Nothing);
		Kept = Result == EResult::Done ? Which : Kept;
		return Result;
	}

	EResult AnswerBondCall(FCustody& Custody)
	{
		if (!Custody.Terms.bCallRinging)
		{
			return EResult::NotNow;
		}
		Custody.Terms.bCallRinging = false;
		return EResult::Done;
	}

	EResult BreakRule(FCustody& Custody, const FData& Data, ERule Rule, FEvents& OutEvents)
	{
		const bool bTheirs = Rule == ERule::StayAway || Rule == ERule::Curfew || Rule == ERule::StayHome;
		if (!bTheirs || !RuleApplies(Custody, Data, Rule))
		{
			return EResult::NotYourRule;
		}
		const FRuleRow& Row = RowOf(Data, Rule);
		if (!InHours(Row, HourOf(Custody.Minute)))
		{
			return EResult::NotNow;
		}
		// One roll each time, so a second visitor is a second chance to be seen.
		const bool bNoticed = RandomShare(Custody.RandomState) * 100.f < Row.NoticedPercent;
		int& LastDay = Custody.Terms.NoticedOnDay[static_cast<int>(Rule)];
		const int Today = DayOf(Custody.Minute);
		if (bNoticed && LastDay != Today)
		{
			LastDay = Today;
			Broke(Custody, Data, Rule, OutEvents);
		}
		return EResult::Done;
	}

	EResult PayBond(FCustody& Custody, FCents& Cash)
	{
		if (Custody.Phase != EPhase::OnBail || Custody.Docket.StillToPay <= 0)
		{
			return EResult::NotNow;
		}
		if (Cash < Custody.Docket.StillToPay)
		{
			return EResult::NotEnoughMoney;
		}
		Cash -= Custody.Docket.StillToPay;
		Custody.Docket.Paid += Custody.Docket.StillToPay;
		Custody.Docket.StillToPay = 0;
		return EResult::Done;
	}

	void RentWasPaid(FCustody& Custody)
	{
		if (Custody.Phase == EPhase::OnBail || Custody.Phase == EPhase::WaitingInside)
		{
			Custody.Docket.bRentPaid = true;
		}
	}

	FView JudgesView(const FCustody& Custody, const FData& Data)
	{
		FView View;
		if (!InCustody(Custody))
		{
			return View;
		}
		const FDocket& Docket = Custody.Docket;
		for (int Index = 0; Index < ClampInt(Data.WorkCount, 0, MaxWork); ++Index)
		{
			const FWorkRow& Row = Data.Work[Index];
			if (!Row.bActive)
			{
				continue;
			}
			int Times = Docket.WorkDone[Index];
			if (Row.bNoticed)
			{
				switch (Row.Noticed)
				{
				case ENoticed::RentPaid: Times = Docket.bRentPaid ? 1 : 0; break;
				case ENoticed::SteadyWork: Times = Row.AfterWork >= 0 && Docket.WorkDone[Row.AfterWork] >= Row.AfterTimes ? 1 : 0; break;
				case ENoticed::NoStrikes:
					Times = Docket.Route >= 0 && !Docket.bWentInside && Custody.Terms.Strikes == 0 ? 1 : 0;
					break;
				case ENoticed::Strike: Times = Custody.Terms.Strikes; break;
				case ENoticed::CaughtLying: Times = Docket.bLieFound ? 1 : 0; break;
				case ENoticed::SeenAgain: Times = Docket.SeenAgain; break;
				case ENoticed::Count: Times = 0; break;
				}
			}
			View.Times[Index] = ClampInt(Times, 0, Row.MaxTimes);
			View.Points += View.Times[Index] * Row.ViewPoints;
		}
		return View;
	}

	// ----- Court

	FSentence WorkOutSentence(const FData& Data, const FSentenceAsk& Ask)
	{
		FSentence Sentence;
		const FRules& Rules = Data.Rules;
		const auto Step = [&Sentence, &Data](EFactor Factor, int Times)
		{
			const FFactorRow& Row = RowOf(Data, Factor);
			const int Rungs = Row.bActive ? Row.Rungs * ClampInt(Times, 0, Row.MaxTimes) : 0;
			if (Rungs != 0 && Sentence.StepCount < MaxSteps)
			{
				Sentence.Steps[Sentence.StepCount++] = { Factor, Rungs };
				Sentence.AddsUpTo += Rungs;
			}
		};
		int Top = 0;
		const int Rows = ClampInt(Data.LadderCount, 0, MaxLadder);
		for (int Index = 0; Index < Rows; ++Index)
		{
			Top = Data.Ladder[Index].bActive && Data.Ladder[Index].Rung > Top ? Data.Ladder[Index].Rung : Top;
		}
		if (Ask.WorstCharge > 0 && Ask.Charges > 0)
		{
			// The start: this charge's, or the most serious one this stage has a row for.
			int Severity = ClampInt(Ask.WorstCharge, 1, SeverityCount);
			while (Severity > 1 && !Data.Factors[Severity - 1].bActive)
			{
				--Severity;
			}
			Step(static_cast<EFactor>(Severity - 1), 1);
			Step(EFactor::MoreCharges, Ask.Charges > 1 ? 1 : 0);
			Step(EFactor::Prior, Ask.Convictions);
			Step(EFactor::ArrestedOnBail, Ask.bArrestedOnBail ? 1 : 0);
			if (Ask.ViewPoints < Rules.ViewRungUpBelow)
			{
				Step(EFactor::BadView, 1);
			}
			else if (Ask.ViewPoints > 0)
			{
				Step(EFactor::GoodView, ClampInt(Ask.ViewPoints / ClampInt(Rules.ViewPointsPerRung, 1, 1000), 0, Rules.ViewMaxRungsDown));
			}
			Step(EFactor::LostInCourt, Ask.bLostInCourt ? 1 : 0);
			if (Ask.DealRungs > 0 && Sentence.StepCount < MaxSteps)
			{
				Sentence.Steps[Sentence.StepCount++] = { EFactor::Count, -Ask.DealRungs };
				Sentence.AddsUpTo -= Ask.DealRungs;
			}
			constexpr int FirstArrestSeverity = 3; // trafficking is the exception
			const bool bFirst = Ask.Convictions == 0 && Ask.WorstCharge <= FirstArrestSeverity;
			const int Most = bFirst && Rules.FirstArrestMaxRung < Top ? Rules.FirstArrestMaxRung : Top;
			Sentence.Rung = ClampInt(Sentence.AddsUpTo, 1, Most);
		}
		// Two rows can share a rung: the newer one that takes this record, then the pickier one.
		for (int Index = 0; Index < Rows; ++Index)
		{
			const FLadderRow& Row = Data.Ladder[Index];
			if (!Row.bActive || Row.Rung != Sentence.Rung || Ask.Convictions > Row.MaxPriors)
			{
				continue;
			}
			const FLadderRow* Best = Sentence.Row >= 0 ? &Data.Ladder[Sentence.Row] : nullptr;
			if (!Best || Row.Newest > Best->Newest || (Row.Newest == Best->Newest && Row.MaxPriors < Best->MaxPriors))
			{
				Sentence.Row = Index;
			}
		}
		return Sentence;
	}

	float GuiltyChance(const FData& Data, const CaseSim::FData& CaseData, float Strength, int Lawyer)
	{
		const FRules& Rules = Data.Rules;
		const float Low = CaseData.Rules.ProbableCauseAt;
		const float High = CaseData.Rules.BeyondDoubtAt;
		const float Share = High > Low ? (Strength - Low) / (High - Low) : 0.f;
		float Chance = Rules.GuiltyAtProbableCausePercent + Share * (Rules.GuiltyAtBeyondDoubtPercent - Rules.GuiltyAtProbableCausePercent);
		Chance = Chance < Rules.GuiltyAtBeyondDoubtPercent ? Chance : Rules.GuiltyAtBeyondDoubtPercent;
		return ClampFloat(Chance - LawyerOf(Data, Lawyer).GuiltyCutPercent, Rules.GuiltyMinPercent, Rules.GuiltyMaxPercent);
	}

	float GuiltyChance(const FCustody& Custody, const FFile& File, const FData& Data)
	{
		return InCustody(Custody) ? GuiltyChance(Data, File.Data, CaseSim::CourtFile(File.Case, File.Data, Custody.Docket.CaseNumber).Split.Total, Custody.Lawyer) : 0.f;
	}

	FDealOffer DealOffer(const FCustody& Custody, const FFile& File, const FData& Data, EDeal Deal)
	{
		FDealOffer Offer;
		if (Deal >= EDeal::Cooperate || !Data.Deals[static_cast<int>(Deal)].bActive)
		{
			Offer.Why = EResult::NoSuchThing;
			return Offer;
		}
		const FDealRow& Row = Data.Deals[static_cast<int>(Deal)];
		const bool bWeek = Custody.Phase == EPhase::OnBail || Custody.Phase == EPhase::WaitingInside;
		const int Day = DayOfTerms(Custody);
		switch (Deal)
		{
		case EDeal::Today:
			if (Custody.Phase != EPhase::Booked)
			{
				return Offer;
			}
			break;
		case EDeal::Midweek:
			if (!bWeek || Day > Row.ExpiresDay || Custody.Minute < At(Custody.Docket.FirstDay + Row.OfferDay - 1, CalendarHour(Data, ECalendar::TheOffer)))
			{
				return Offer;
			}
			break;
		case EDeal::CourthouseSteps:
		case EDeal::Cooperate:
		case EDeal::Count:
			if (Custody.Phase != EPhase::InCourt || Custody.Docket.bMissedCourt) // nobody deals with somebody they had to fetch
			{
				return Offer;
			}
			break;
		}
		FSentenceAsk Ask = AskFor(Custody, File, Data);
		if (Ask.WorstCharge > Row.MaxSeverity)
		{
			Offer.Why = EResult::TooSerious;
			return Offer;
		}
		const float Strength = CaseSim::CourtFile(File.Case, File.Data, Custody.Docket.CaseNumber).Split.Total;
		Offer.RungsDown = Strength < File.Data.Rules.BeyondDoubtAt ? Row.RungsDownWeak : Row.RungsDownStrong;
		if (Offer.RungsDown <= 0)
		{
			return Offer; // they'd rather try it
		}
		Ask.DealRungs = Offer.RungsDown;
		Offer.Sentence = WorkOutSentence(Data, Ask);
		Offer.Why = EResult::Done;
		return Offer;
	}

	FSentence SentenceIf(const FCustody& Custody, const FFile& File, const FData& Data, bool bLostInCourt)
	{
		if (!InCustody(Custody))
		{
			return FSentence{};
		}
		FSentenceAsk Ask = AskFor(Custody, File, Data);
		Ask.bLostInCourt = bLostInCourt;
		return WorkOutSentence(Data, Ask);
	}

	EResult ArriveAtCourt(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
	{
		if (Custody.Phase != EPhase::OnBail || Custody.Minute < At(Custody.Docket.CourtDay, CalendarHour(Data, ECalendar::CourtDay)))
		{
			return EResult::NotNow;
		}
		const bool bLate = Custody.Minute > At(Custody.Docket.CourtDay, CourtHour(Data));
		OpenCourt(Custody, File, Data, Cash, OutEvents);
		if (bLate && Custody.Phase == EPhase::InCourt)
		{
			Add(Custody, OutEvents, EEventType::LateForCourt);
			AddStrikes(Custody, Data, ERule::ShowUp, 1, OutEvents); // you did come, so it's one and not all of them
		}
		return EResult::Done;
	}

	EResult TakeDeal(FCustody& Custody, const FFile& File, const FData& Data, EDeal Deal, FCents& Cash, FEvents& OutEvents)
	{
		const FDealOffer Offer = DealOffer(Custody, File, Data, Deal);
		if (Offer.Why == EResult::Done)
		{
			EndCase(Custody, File, Data, Offer.Sentence, Cash, OutEvents);
		}
		return Offer.Why;
	}

	EResult PleadGuilty(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
	{
		if (Custody.Phase != EPhase::InCourt)
		{
			return EResult::NotNow;
		}
		EndCase(Custody, File, Data, SentenceIf(Custody, File, Data, false), Cash, OutEvents);
		return EResult::Done;
	}

	EResult ProveIt(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents)
	{
		if (Custody.Phase != EPhase::InCourt)
		{
			return EResult::NotNow;
		}
		const float Chance = GuiltyChance(Custody, File, Data);
		const bool bGuilty = RandomShare(Custody.RandomState) * 100.f < Chance;
		FEvent& Event = Add(Custody, OutEvents, EEventType::Verdict);
		Event.Before = Chance;
		Event.bGuilty = bGuilty;
		EndCase(Custody, File, Data, bGuilty ? SentenceIf(Custody, File, Data, true) : FSentence{}, Cash, OutEvents);
		return EResult::Done;
	}

	EResult PayFine(FCustody& Custody, FCents Amount, FCents& Cash, FEvents& OutEvents)
	{
		if (Custody.FineOwed <= 0 || Amount <= 0)
		{
			return EResult::NotNow;
		}
		const FCents Pays = Amount < Custody.FineOwed ? Amount : Custody.FineOwed;
		if (Cash < Pays)
		{
			return EResult::NotEnoughMoney;
		}
		Cash -= Pays;
		Custody.FineLate = LateOf(Custody);
		const FCents Late = Pays < Custody.FineLate ? Pays : Custody.FineLate;
		Custody.FineOwed -= Pays;
		Custody.FineLate -= Late;
		Custody.FinePaid += Pays - Late;
		CloseIfPaid(Custody, OutEvents);
		return EResult::Done;
	}
}
