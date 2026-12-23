// The financial investigator. See InvestigatorModel.h.

#include "Investigator/InvestigatorModel.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace InvestigatorSim
{
	namespace
	{
		using CaseSim::MinutesPerDay;

		// The Cover meter's month: BaseCoverPerMonth is spread over this many days,
		// and the money model's own gap signal looks back this far.
		constexpr int DaysPerMonth = 30;
		// A gap share stops here, so a life that explains nothing is large but finite.
		constexpr float MostGapShare = 100.f;

		// Sums stay at or under the most the money model ever holds.
		FCents AddUp(FCents A, FCents B)
		{
			const FCents Most = LaunderingSim::MostOnTheBooks;
			return B >= Most - A ? Most : A + B;
		}

		FCents Percent(FCents Amount, float Of, bool bRoundUp)
		{
			const double Raw = static_cast<double>(Amount) * static_cast<double>(Of) / 100.0;
			return static_cast<FCents>(bRoundUp ? std::ceil(Raw) : std::floor(Raw));
		}

		// The trail's line for a day, added in order if the day has none. A full trail forgets its oldest day.
		FDay& LineFor(FFile& File, int Day)
		{
			int At = File.TrailCount;
			while (At > 0 && File.Trail[At - 1].Day > Day)
			{
				--At;
			}
			if (At > 0 && File.Trail[At - 1].Day == Day)
			{
				return File.Trail[At - 1];
			}
			if (File.TrailCount == MaxTrailDays)
			{
				std::move(File.Trail + 1, File.Trail + File.TrailCount, File.Trail);
				--File.TrailCount;
				At = At > 0 ? At - 1 : 0;
			}
			std::move_backward(File.Trail + At, File.Trail + File.TrailCount, File.Trail + File.TrailCount + 1);
			++File.TrailCount;
			File.Trail[At] = FDay{ Day, 0, 0 };
			return File.Trail[At];
		}

		// Calls Add for each entry of a money list not read yet. The lists are in time order.
		template <typename TAdd>
		void ReadNew(const std::vector<LaunderingSim::FDated>& List, FRead& Read, TAdd&& Add)
		{
			FRead Next = Read;
			int AtReadMinute = 0;
			for (const LaunderingSim::FDated& Entry : List)
			{
				if (Entry.Minute < Read.Minute || (Entry.Minute == Read.Minute && AtReadMinute++ < Read.Count))
				{
					continue;
				}
				Add(Entry);
				if (Entry.Minute > Next.Minute)
				{
					Next = FRead{ Entry.Minute, 1 };
				}
				else
				{
					++Next.Count;
				}
			}
			Read = Next;
		}

		void Observe(FFile& File, const LaunderingSim::FMoney& Money)
		{
			ReadNew(Money.Visible, File.ShownRead, [&File](const LaunderingSim::FDated& Entry)
			{
				FDay& Line = LineFor(File, LaunderingSim::DayOf(Entry.Minute));
				Line.Shown = AddUp(Line.Shown, Entry.Amount);
			});
			ReadNew(Money.Salary, File.PayRead, [&File](const LaunderingSim::FDated& Entry)
			{
				FDay& Line = LineFor(File, LaunderingSim::DayOf(Entry.Minute));
				Line.Pay = AddUp(Line.Pay, Entry.Amount);
			});
		}

		// What showed over the lookback ending on ThroughDay, less what the player's life and pay explain.
		FCents GapThrough(const FFile& File, const FData& Data, const LaunderingSim::FSetup& MoneySetup, int ThroughDay, float* GapShare)
		{
			const int From = std::max({ File.FirstDay, File.UsedThroughDay + 1, ThroughDay - Data.Rules.LookbackWeeks * 7 + 1 });
			FCents Shown = 0;
			FCents Pay = 0;
			const int Count = std::clamp(File.TrailCount, 0, MaxTrailDays);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FDay& Line = File.Trail[Index];
				if (Line.Day >= From && Line.Day <= ThroughDay)
				{
					Shown = AddUp(Shown, Line.Shown);
					Pay = AddUp(Pay, Line.Pay);
				}
			}
			const FCents Days = std::max(0, ThroughDay - From + 1);
			const FCents Base = std::clamp<FCents>(MoneySetup.Rules.BaseCoverPerMonth, 0, LaunderingSim::MostInAWeek) * Days / DaysPerMonth;
			const FCents Explains = AddUp(Base, Pay);
			const FCents Gap = std::max<FCents>(0, Shown - Explains);
			if (GapShare != nullptr)
			{
				const double Ratio = static_cast<double>(Gap) / static_cast<double>(std::max<FCents>(Explains, 1));
				*GapShare = static_cast<float>(std::min(Ratio, static_cast<double>(MostGapShare)));
			}
			return Gap;
		}

		// The inquiry is over. Days up to UsedThroughDay, if later than what was used before, are done with.
		void Close(FFile& File, const FData& Data, int UsedThroughDay)
		{
			File.UsedThroughDay = std::max(File.UsedThroughDay, UsedThroughDay);
			File.Stage = EStage::Watching;
			File.NotBeforeMinute = File.Minute + static_cast<std::int64_t>(Data.Rules.CooldownDays) * MinutesPerDay;
			File.DueMinute = 0;
			File.LetterDay = 0;
			File.Amount = 0;
			File.Explained = 0;
			File.bAccountant = false;
			File.GapShare = 0.f;
		}

		bool IsLifestyle(CaseSim::EEvidence Kind)
		{
			return Kind == CaseSim::EEvidence::NetWorthGap || Kind == CaseSim::EEvidence::NetWorthAnalysis;
		}

		// Takes the current case's lifestyle evidence out of the file, the items Which picks.
		template <typename TWhich>
		void WithdrawLifestyle(CaseSim::FCase& Case, TWhich&& Which)
		{
			const int Count = std::clamp(Case.ItemCount, 0, CaseSim::MaxItems);
			for (int Index = 0; Index < Count; ++Index)
			{
				const CaseSim::FItem& Item = Case.Items[Index];
				if (IsLifestyle(Item.Kind) && !Item.bWithCourt && Item.CaseNumber == Case.CaseNumber && Which(Item))
				{
					CaseSim::WithdrawItem(Case, Item.Id);
				}
			}
		}

		bool CanStart(const FFile& File, const FData& Data, const CaseSim::FCase& Case, const CaseSim::FData& CaseData)
		{
			return Case.State == CaseSim::ECaseState::Open && !Case.bWorkedByPlayer && File.Minute >= File.NotBeforeMinute
				&& CaseSim::TrackStrength(Case, CaseData, CaseSim::ETrack::Money) >= Data.Rules.AssignAtMoney
				&& CaseSim::TrackStrength(Case, CaseData, CaseSim::ETrack::Street) < Data.Rules.DrugThinBelow;
		}

		// The letter's date has come: the gap goes into the case file, or nothing does.
		FReport Decide(FFile& File, const FData& Data, CaseSim::FCase& Case, const CaseSim::FData& CaseData)
		{
			FReport Report;
			const FCents Left = StillAsked(File);
			Report.Amount = Left;
			Report.Sign = ESign::Dropped;
			if (Left >= Data.Rules.MinUnexplained)
			{
				const float Units = static_cast<float>(static_cast<double>(Left) / static_cast<double>(Data.Rules.FindingUnit));
				Report.ItemId = CaseSim::RecordEvidence(Case, CaseData, CaseSim::EEvidence::NetWorthAnalysis, Units, Case.Suspect,
					CaseSim::EBasis::Report, 0);
				if (Report.ItemId != 0)
				{
					Report.Sign = ESign::FindingFiled;
					// The analysis is a lifestyle gap too, the one a tax charge asks for.
					const float Share = File.GapShare * static_cast<float>(static_cast<double>(Left) / static_cast<double>(File.Amount));
					CaseSim::RecordMoneySignal(Case, CaseData, CaseSim::EMoneySignal::LifestyleGap, Share, Left, Case.Suspect, Case.Minute);
				}
			}
			Close(File, Data, File.LetterDay);
			return Report;
		}
	}

	const char* CheckRules(const FData& Data)
	{
		if (!Data.bEnabled)
		{
			return nullptr;
		}
		const FRules& Rules = Data.Rules;
		const auto Share = [](float Value) { return Value >= 0.f && Value <= 100.f; };
		if (!(Rules.AssignAtMoney > 0.f) || !(Rules.DrugThinBelow >= 0.f))
		{
			return "AssignAtMoney must be above 0 and DrugThinBelow at least 0";
		}
		if (Rules.RecordsDays < 1 || Rules.AnswerDays < 1 || Rules.CooldownDays < 0)
		{
			return "the player needs time: RecordsDays and AnswerDays at least 1, CooldownDays at least 0";
		}
		if (Rules.LookbackWeeks < 1 || Rules.LookbackWeeks > MaxLookbackWeeks)
		{
			return "LookbackWeeks must be 1 to MaxLookbackWeeks";
		}
		if (Rules.MinUnexplained <= 0 || Rules.FindingUnit <= 0 || Rules.AccountantFee < 0)
		{
			return "MinUnexplainedUSD and FindingUnitUSD must be above 0, AccountantFeeUSD at least 0";
		}
		if (!Share(Rules.AccountantExplainsPercent) || !Share(Rules.SettleTaxPercent) || !Share(Rules.SettlePenaltyPercent))
		{
			return "percentages must be 0 to 100";
		}
		return nullptr;
	}

	FFile NewFile(std::int64_t StartMinute)
	{
		FFile File;
		const std::int64_t Start = std::max<std::int64_t>(StartMinute, 0);
		File.Minute = Start;
		File.FirstDay = LaunderingSim::DayOf(Start);
		File.ShownRead = FRead{ Start, 0 };
		File.PayRead = FRead{ Start, 0 };
		return File;
	}

	FCents Unexplained(const FFile& File, const FData& Data, const LaunderingSim::FSetup& MoneySetup, float* GapShare)
	{
		return GapThrough(File, Data, MoneySetup, LaunderingSim::DayOf(File.Minute) - 1, GapShare);
	}

	FCents StillAsked(const FFile& File)
	{
		return File.Stage == EStage::Asking ? std::max<FCents>(0, File.Amount - File.Explained) : 0;
	}

	FCents SettlePrice(const FFile& File, const FData& Data)
	{
		return Percent(StillAsked(File), Data.Rules.SettleTaxPercent + Data.Rules.SettlePenaltyPercent, true);
	}

	FReport Advance(FFile& File, const FData& Data, CaseSim::FCase& Case, const CaseSim::FData& CaseData,
		const LaunderingSim::FMoney& Money, const LaunderingSim::FSetup& MoneySetup)
	{
		FReport Report;
		if (!Data.bEnabled || !Money.bEnabled)
		{
			return Report;
		}
		File.Minute = std::max(File.Minute, Case.Minute);
		Observe(File, Money);
		const int Today = LaunderingSim::DayOf(File.Minute);

		// An arrest took the case to court. What was spent before it is that case's business.
		if (Case.CaseNumber != File.CaseNumber)
		{
			if (File.Stage != EStage::Watching)
			{
				Close(File, Data, Today);
			}
			File.UsedThroughDay = Today;
			File.SettledMinute = 0;
			File.CaseNumber = Case.CaseNumber;
		}
		// Settled money still shows on the Cover meter for a month. While nothing new does, its
		// gap signals are about what was already paid for.
		if (File.SettledMinute > 0)
		{
			if (File.Minute >= File.SettledMinute + static_cast<std::int64_t>(DaysPerMonth) * MinutesPerDay)
			{
				File.SettledMinute = 0;
			}
			else if (GapThrough(File, Data, MoneySetup, Today, nullptr) == 0)
			{
				const std::int64_t Since = File.SettledMinute;
				WithdrawLifestyle(Case, [Since](const CaseSim::FItem& Item) { return Item.LastAtMinute >= Since; });
			}
		}

		if (File.Stage != EStage::Watching && Case.State != CaseSim::ECaseState::Open)
		{
			Report.Sign = ESign::Dropped;
			Close(File, Data, File.Stage == EStage::Asking ? File.LetterDay : 0);
			return Report;
		}

		switch (File.Stage)
		{
		case EStage::Watching:
			if (CanStart(File, Data, Case, CaseData))
			{
				File.Stage = EStage::Records;
				File.DueMinute = File.Minute + static_cast<std::int64_t>(Data.Rules.RecordsDays) * MinutesPerDay;
				Report.Sign = ESign::RecordsRequested;
				Report.DueMinute = File.DueMinute;
			}
			break;
		case EStage::Records:
			if (File.Minute >= File.DueMinute)
			{
				float GapShare = 0.f;
				const FCents Gap = Unexplained(File, Data, MoneySetup, &GapShare);
				if (Gap < Data.Rules.MinUnexplained)
				{
					Report.Sign = ESign::Dropped;
					Close(File, Data, 0);
					break;
				}
				File.Stage = EStage::Asking;
				File.LetterDay = Today - 1;
				File.Amount = Gap;
				File.GapShare = GapShare;
				File.Explained = 0;
				File.bAccountant = false;
				File.DueMinute = File.Minute + static_cast<std::int64_t>(Data.Rules.AnswerDays) * MinutesPerDay;
				Report.Sign = ESign::QuestionsAsked;
				Report.Amount = Gap;
				Report.DueMinute = File.DueMinute;
			}
			break;
		case EStage::Asking:
			if (File.Minute >= File.DueMinute)
			{
				Report = Decide(File, Data, Case, CaseData);
			}
			break;
		default:
			break;
		}
		return Report;
	}

	EAnswer HireAccountant(FFile& File, const FData& Data, LaunderingSim::FMoney& Money, const LaunderingSim::FSetup& MoneySetup)
	{
		if (!Data.bEnabled)
		{
			return EAnswer::Off;
		}
		if (File.Stage != EStage::Asking)
		{
			return EAnswer::NothingAsked;
		}
		if (File.bAccountant)
		{
			return EAnswer::AlreadyHired;
		}
		if (Data.Rules.AccountantFee > 0)
		{
			const LaunderingSim::EResult Paid = LaunderingSim::PayFromBank(Money, MoneySetup, Data.Rules.AccountantFee);
			if (Paid != LaunderingSim::EResult::Done)
			{
				return Paid == LaunderingSim::EResult::Off ? EAnswer::Off : EAnswer::NotEnoughMoney;
			}
		}
		File.bAccountant = true;
		File.Explained = Percent(File.Amount, Data.Rules.AccountantExplainsPercent, false);
		return EAnswer::Done;
	}

	EAnswer Settle(FFile& File, const FData& Data, CaseSim::FCase& Case, LaunderingSim::FMoney& Money,
		const LaunderingSim::FSetup& MoneySetup)
	{
		if (!Data.bEnabled)
		{
			return EAnswer::Off;
		}
		if (File.Stage != EStage::Asking || Case.CaseNumber != File.CaseNumber)
		{
			return EAnswer::NothingAsked;
		}
		const FCents Price = SettlePrice(File, Data);
		if (Price > 0)
		{
			const LaunderingSim::EResult Paid = LaunderingSim::PayFromBank(Money, MoneySetup, Price);
			if (Paid != LaunderingSim::EResult::Done)
			{
				return Paid == LaunderingSim::EResult::Off ? EAnswer::Off : EAnswer::NotEnoughMoney;
			}
		}
		const std::int64_t Sent = File.DueMinute - static_cast<std::int64_t>(Data.Rules.AnswerDays) * MinutesPerDay;
		File.SettledMinute = std::max<std::int64_t>(File.Minute, 1);
		Close(File, Data, File.LetterDay);
		// What the file held when the letter went out is paid for. Gap items since then go too
		// when nothing new has shown: they are about the same money.
		const bool bNothingNew = GapThrough(File, Data, MoneySetup, LaunderingSim::DayOf(File.Minute), nullptr) == 0;
		WithdrawLifestyle(Case, [Sent, bNothingNew](const CaseSim::FItem& Item) { return bNothingNew || Item.AddedAtMinute <= Sent; });
		return EAnswer::Done;
	}
}
