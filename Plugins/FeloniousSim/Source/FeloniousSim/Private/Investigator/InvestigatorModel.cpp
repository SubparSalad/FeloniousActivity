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

		using LaunderingSim::DaysPerMonth;
		// A gap share stops here, so a life that explains nothing is large but finite.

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

		void Observe(FFile& File, const LaunderingSim::FMoney& Money, const LaunderingSim::FSetup& MoneySetup)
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
			// Takings a front could not have earned are no honest pay (#27): the books that closed
			// since the last look lose what they claimed beyond that, after its tax.
			std::int64_t NewestBooks = File.BooksReadMinute;
			for (const LaunderingSim::FFront& Front : Money.Fronts)
			{
				const LaunderingSim::FBooks& Books = Front.LastWeek;
				if (Books.ClosedAt <= File.BooksReadMinute)
				{
					continue;
				}
				NewestBooks = std::max<std::int64_t>(NewestBooks, Books.ClosedAt);
				const FCents Over = std::max<FCents>(0, Books.Reported - Books.Believable);
				const FCents Earned = std::max<FCents>(0, Books.Profit - Books.Tax - Books.PaidToSeller);
				const FCents Kept = std::min(Earned, Percent(Over, std::max(0.f, 100.f - MoneySetup.Laws.IncomeTaxPercent), false));
				if (Kept > 0)
				{
					FDay& Line = LineFor(File, LaunderingSim::DayOf(Books.ClosedAt));
					Line.Pay = std::max<FCents>(0, Line.Pay - Kept);
				}
			}
			File.BooksReadMinute = NewestBooks;
		}

		// What showed over the lookback ending on ThroughDay, less what the player's life and pay explain.
		FCents GapThrough(const FFile& File, const FData& Data, const LaunderingSim::FSetup& MoneySetup, int ThroughDay)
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
			return std::max<FCents>(0, Shown - Explains);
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
		}

		// Takes the current case's lifestyle gap items out of the file, the ones Which picks. A
		// net worth analysis already filed stays: only money nobody has decided on is settled.
		template <typename TWhich>
		void WithdrawGaps(CaseSim::FCase& Case, TWhich&& Which)
		{
			const int Count = std::clamp(Case.ItemCount, 0, CaseSim::MaxItems);
			for (int Index = 0; Index < Count; ++Index)
			{
				const CaseSim::FItem& Item = Case.Items[Index];
				if (Item.Kind == CaseSim::EEvidence::NetWorthGap && !Item.bWithCourt && Item.CaseNumber == Case.CaseNumber && Which(Item))
				{
					CaseSim::WithdrawItem(Case, Item.Id);
				}
			}
		}

		// What showed and what front pay explains after UsedThroughDay, up to ThroughDay.
		void SinceUsed(const FFile& File, int ThroughDay, FCents& Shown, FCents& Pay)
		{
			Shown = 0;
			Pay = 0;
			const int Count = std::clamp(File.TrailCount, 0, MaxTrailDays);
			for (int Index = 0; Index < Count; ++Index)
			{
				const FDay& Line = File.Trail[Index];
				if (Line.Day > File.UsedThroughDay && Line.Day <= ThroughDay)
				{
					Shown = AddUp(Shown, Line.Shown);
					Pay = AddUp(Pay, Line.Pay);
				}
			}
		}

		// Since the money last answered for, nothing has shown that would be worth a case, even
		// with a whole month of the life's cover against it: a gap the meter shows now is old money.
		bool NothingNew(const FFile& File, const FData& Data, const LaunderingSim::FSetup& MoneySetup, int ThroughDay)
		{
			FCents Shown = 0;
			FCents Pay = 0;
			SinceUsed(File, ThroughDay, Shown, Pay);
			const FCents Cover = std::clamp<FCents>(MoneySetup.Rules.BaseCoverPerMonth, 0, LaunderingSim::MostInAWeek);
			return Shown - AddUp(Cover, Pay) < Data.Rules.MinUnexplained;
		}

		// Money put in to pay the settlement or the accountant went to them, so it isn't
		// unexplained too.
		void CountAsSpentOnAnswer(FFile& File, const LaunderingSim::FMoney& Money, FCents Paid)
		{
			const std::int64_t Sent = LaunderingSim::StartOfDay(File.LetterDay + 1);
			FCents Deposited = 0;
			for (const LaunderingSim::FDeposit& Deposit : Money.Deposits)
			{
				if (Deposit.Minute >= Sent)
				{
					Deposited = AddUp(Deposited, Deposit.Amount);
				}
			}
			// Only what the bank couldn't have paid without those deposits.
			Paid = std::min(Paid, std::max<FCents>(0, Deposited - Money.Bank));
			const int Today = LaunderingSim::DayOf(File.Minute);
			FCents Shown = 0;
			FCents Pay = 0;
			const int Used = File.UsedThroughDay;
			File.UsedThroughDay = std::max(Used, File.LetterDay);
			SinceUsed(File, Today, Shown, Pay);
			File.UsedThroughDay = Used;
			const FCents Covered = std::min(Paid, std::max<FCents>(0, Shown - Pay));
			if (Covered > 0)
			{
				FDay& Line = LineFor(File, Today);
				Line.Pay = AddUp(Line.Pay, Covered);
			}
		}

		bool HasGapItem(const CaseSim::FCase& Case)
		{
			const int Count = std::clamp(Case.ItemCount, 0, CaseSim::MaxItems);
			for (int Index = 0; Index < Count; ++Index)
			{
				const CaseSim::FItem& Item = Case.Items[Index];
				if (Item.Kind == CaseSim::EEvidence::NetWorthGap && !Item.bWithCourt && Item.CaseNumber == Case.CaseNumber &&
					Item.Excluded == CaseSim::EExclusion::None && Item.Strength > 0.f)
				{
					return true;
				}
			}
			return false;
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
					// The analysis is a lifestyle gap too, the one a tax charge asks for. Only
					// add it if the meter's own items are gone, and only as big as one of its own.
					if (!HasGapItem(Case))
					{
						CaseSim::RecordMoneySignal(Case, CaseData, CaseSim::EMoneySignal::LifestyleGap, 1.f, Left, Case.Suspect,
							Case.Minute);
					}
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
		File.BooksReadMinute = Start;
		return File;
	}

	FCents Unexplained(const FFile& File, const FData& Data, const LaunderingSim::FSetup& MoneySetup)
	{
		return GapThrough(File, Data, MoneySetup, LaunderingSim::DayOf(File.Minute) - 1);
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
		Observe(File, Money, MoneySetup);
		const int Today = LaunderingSim::DayOf(File.Minute);

		// An arrest took the case to court. What was spent before it is that case's business.
		if (Case.CaseNumber != File.CaseNumber)
		{
			if (File.Stage != EStage::Watching)
			{
				Close(File, Data, Today);
			}
			// What was spent today went with the case; anything spent from now on counts.
			if (File.TrailCount > 0 && File.Trail[File.TrailCount - 1].Day == Today)
			{
				File.Trail[File.TrailCount - 1].Shown = 0;
				File.Trail[File.TrailCount - 1].Pay = 0;
			}
			File.UsedThroughDay = Today - 1;
			// The Cover meter still shows that money for a month, and it mustn't come back.
			File.SettledMinute = std::max<std::int64_t>(File.Minute, 1);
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
			else if (NothingNew(File, Data, MoneySetup, Today))
			{
				const std::int64_t Since = File.SettledMinute;
				WithdrawGaps(Case, [Since](const CaseSim::FItem& Item) { return Item.LastAtMinute >= Since; });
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
				const FCents Gap = Unexplained(File, Data, MoneySetup);
				if (Gap < Data.Rules.MinUnexplained)
				{
					Report.Sign = ESign::Dropped;
					Close(File, Data, 0);
					break;
				}
				File.Stage = EStage::Asking;
				File.LetterDay = Today - 1;
				File.Amount = Gap;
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

	void LockedUp(FFile& File, const FData& Data, int HomeDay)
	{
		if (!Data.bEnabled || File.Stage == EStage::Watching)
		{
			return;
		}
		const int Held = std::max(0, HomeDay - LaunderingSim::DayOf(File.Minute));
		File.DueMinute += static_cast<std::int64_t>(Held) * MinutesPerDay;
	}

	EAnswer HireAccountant(FFile& File, const FData& Data, const CaseSim::FCase& Case, LaunderingSim::FMoney& Money,
		const LaunderingSim::FSetup& MoneySetup)
	{
		if (!Data.bEnabled)
		{
			return EAnswer::Off;
		}
		if (File.Stage != EStage::Asking || Case.CaseNumber != File.CaseNumber || Case.State != CaseSim::ECaseState::Open)
		{
			return EAnswer::NothingAsked;
		}
		File.Minute = std::max(File.Minute, Case.Minute);
		Observe(File, Money, MoneySetup);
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
		File.Explained = std::min(File.Amount, Percent(File.Amount, Data.Rules.AccountantExplainsPercent, false));
		CountAsSpentOnAnswer(File, Money, Data.Rules.AccountantFee);
		return EAnswer::Done;
	}

	EAnswer Settle(FFile& File, const FData& Data, CaseSim::FCase& Case, LaunderingSim::FMoney& Money,
		const LaunderingSim::FSetup& MoneySetup)
	{
		if (!Data.bEnabled)
		{
			return EAnswer::Off;
		}
		if (File.Stage != EStage::Asking || Case.CaseNumber != File.CaseNumber || Case.State != CaseSim::ECaseState::Open)
		{
			return EAnswer::NothingAsked;
		}
		File.Minute = std::max(File.Minute, Case.Minute);
		Observe(File, Money, MoneySetup);
		const FCents Price = SettlePrice(File, Data);
		if (Price > 0)
		{
			const LaunderingSim::EResult Paid = LaunderingSim::PayFromBank(Money, MoneySetup, Price);
			if (Paid != LaunderingSim::EResult::Done)
			{
				return Paid == LaunderingSim::EResult::Off ? EAnswer::Off : EAnswer::NotEnoughMoney;
			}
		}
		CountAsSpentOnAnswer(File, Money, Price);
		// The letter went out during the day after the last day it covers. Anything the file
		// got that day is about the same money, whatever the hour.
		const std::int64_t Sent = LaunderingSim::StartOfDay(File.LetterDay + 2) - 1;
		File.SettledMinute = std::max<std::int64_t>(File.Minute, 1);
		Close(File, Data, File.LetterDay);
		// The gap items the file held when the letter went out are paid for. Later ones go too
		// when nothing worth a case has shown since: they are about the same money.
		const bool bNothingNew = NothingNew(File, Data, MoneySetup, LaunderingSim::DayOf(File.Minute));
		WithdrawGaps(Case, [Sent, bNothingNew](const CaseSim::FItem& Item) { return bNothingNew || Item.AddedAtMinute <= Sent; });
		return EAnswer::Done;
	}
}
