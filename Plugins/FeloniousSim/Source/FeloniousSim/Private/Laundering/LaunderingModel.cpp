// The money-washing model. See LaunderingModel.h for what it does and how it's driven.

#include "Laundering/LaunderingModel.h"

#include <algorithm>
#include <cmath>

namespace LaunderingSim
{
	namespace
	{
		constexpr FMinute MinutesPerWeek = DaysPerWeek * MinutesPerDay;
		constexpr FMinute MinutesPerMonth = DaysPerMonth * MinutesPerDay;

		bool IsOn(const FMoney& Money, const FSetup& Setup)
		{
			return Setup.bEnabled && Money.bEnabled;
		}

		bool HasFront(const FMoney& Money, const FSetup& Setup, int Front)
		{
			if (Front < 0 || Front >= static_cast<int>(Money.Fronts.size()))
			{
				return false;
			}
			const int Type = Money.Fronts[static_cast<size_t>(Front)].Type;
			return Type >= 0 && Type < static_cast<int>(Setup.FrontTypes.size());
		}

		// Whether a week that holds Already can take Amount more. Not Already + Amount, which a huge Amount would overflow.
		bool FitsInWeek(FCents Already, FCents Amount)
		{
			return Amount <= MostInAWeek - Already;
		}

		// Whether a list of dated amounts can take Amount more: all of it together stays within
		// MostOnTheBooks. Every entry got in under this rule, or came out of a save that holds
		// no more, so neither this sum nor any other the model makes of the list can overflow.
		template <typename TEntries>
		bool FitsOnTheBooks(const TEntries& Entries, FCents Amount)
		{
			FCents Sum = 0;
			for (const auto& Entry : Entries)
			{
				Sum += Entry.Amount;
			}
			return Amount <= MostOnTheBooks - Sum;
		}

		FCents Round(double Cents)
		{
			return static_cast<FCents>(std::llround(Cents));
		}

		FCents PercentOf(FCents Amount, float Percent)
		{
			return Round(static_cast<double>(Amount) * static_cast<double>(Percent) / 100.0);
		}

		// The gap as a share of what explains it, capped at MaxGapShare.
		float GapShareOf(FCents Gap, FCents Explained)
		{
			if (Gap <= 0)
			{
				return 0.f;
			}
			if (Explained <= 0)
			{
				return MaxGapShare;
			}
			const double Share = static_cast<double>(Gap) / static_cast<double>(Explained);
			return static_cast<float>(std::min(Share, static_cast<double>(MaxGapShare)));
		}

		void Send(FSignals& Out, ESignal Signal, FMinute Minute, float Size, FCents Amount, ELink Link, int LinkId)
		{
			FSignal Fact;
			Fact.Signal = Signal;
			Fact.Minute = Minute;
			Fact.Size = Size;
			Fact.AmountCents = Amount;
			Fact.Link = Link;
			Fact.LinkId = LinkId;
			Out.push_back(Fact);
		}

		// The first books moment strictly after Minute.
		FMinute FirstBooksAfter(const FRules& Rules, FMinute Minute)
		{
			const int Today = DayOf(Minute);
			for (int Day = Today; Day <= Today + DaysPerWeek; ++Day)
			{
				const FMinute At = StartOfDay(Day) + Rules.BooksHour * MinutesPerHour;
				if (WeekdayOf(Rules, Day) == Rules.BooksDay && At > Minute)
				{
					return At;
				}
			}
			return Minute + MinutesPerWeek; // unreachable with a valid weekday
		}

		// Share of a full week the front's open books cover when they close at
		// CloseAt: 1 for every week after the first.
		double WeekShare(FMinute OpenedAt, FMinute CloseAt)
		{
			const double Share = static_cast<double>(CloseAt - OpenedAt) / static_cast<double>(MinutesPerWeek);
			return std::clamp(Share, 0.0, 1.0);
		}

		FFrontLimit LimitOf(const FFront& Front, FMinute OpenedAt, FMinute CloseAt, const FFrontType& Type)
		{
			const FBooks& Books = Front.ThisWeek;
			FFrontLimit Limit;
			const double Hours = static_cast<double>(Front.OpenHoursPerWeek) / static_cast<double>(std::max(1, Type.StandardOpenHoursPerWeek));
			const int Running = Front.WorkingMachines < 0 ? Front.Machines : std::min(Front.WorkingMachines, Front.Machines);
			const double Machines = static_cast<double>(Running) / static_cast<double>(std::max(1, Type.StandardMachines));
			const double Uncounted = std::clamp(static_cast<double>(Type.UncountedTradePercent) + static_cast<double>(Front.ExtraUncountedPoints), 0.0, 100.0);
			Limit.Capacity = Round(static_cast<double>(Type.TypicalWeeklySales) * Hours * Machines * WeekShare(OpenedAt, CloseAt));
			// Real customers' own supplies are bought as they go, so real sales are
			// always supplied; extra supplies make room for sales on top.
			Limit.SupplySupport = Type.SupplyCostPercent > 0.f
				? Books.RealSales + Round(static_cast<double>(Books.ExtraSupplies) * 100.0 / static_cast<double>(Type.SupplyCostPercent))
				: Limit.Capacity;
			Limit.TrafficSupport = Round(static_cast<double>(Books.RealSales) * (100.0 + Uncounted) / 100.0);
			// Real sales always explain themselves, even past what the hours suggest.
			Limit.Believable = std::max(Books.RealSales, std::min({ Limit.Capacity, Limit.SupplySupport, Limit.TrafficSupport }));
			Limit.ReportedSoFar = Books.RealSales + Books.CashThroughTill;
			Limit.Room = std::max<FCents>(0, Limit.Believable - Limit.ReportedSoFar);
			return Limit;
		}

		// Drops records too old for any rule to look at.
		void Prune(FMoney& Money, const FSetup& Setup)
		{
			const FMinute Now = Money.Minute;
			const auto Old = [Now](FMinute Since)
			{
				return [Now, Since](const auto& Entry) { return Entry.Minute < Now - Since; };
			};
			const FMinute DepositSince = std::max<FMinute>(Now - StartOfDay(DayOf(Now)), static_cast<FMinute>(Setup.Laws.StructuringWindowHours) * MinutesPerHour);
			const FMinute PaymentSince = static_cast<FMinute>(Setup.Laws.RelatedPaymentHours) * MinutesPerHour;
			std::erase_if(Money.Deposits, Old(DepositSince));
			std::erase_if(Money.Payments, Old(PaymentSince));
			std::erase_if(Money.Visible, Old(MinutesPerMonth));
			std::erase_if(Money.Salary, Old(MinutesPerMonth));
		}

		void CloseBooks(FMoney& Money, const FSetup& Setup, int Index, FSignals& OutSignals, FEvents& OutEvents)
		{
			FFront& Front = Money.Fronts[static_cast<size_t>(Index)];
			const FFrontType& Type = Setup.FrontTypes[static_cast<size_t>(Front.Type)];
			FBooks Books = Front.ThisWeek;
			const FMinute OpenedAt = Books.ClosedAt; // while a week is open, ClosedAt holds when it opened
			const FFrontLimit Limit = LimitOf(Front, OpenedAt, Money.Minute, Type);

			Books.Reported = Limit.ReportedSoFar;
			Books.Capacity = Limit.Capacity;
			Books.SupplySupport = Limit.SupplySupport;
			Books.TrafficSupport = Limit.TrafficSupport;
			Books.Believable = Limit.Believable;
			const int ExtraHours = std::max(0, Front.OpenHoursPerWeek - Type.StandardOpenHoursPerWeek);
			Books.FixedCosts = Round(static_cast<double>(Type.WeeklyFixedCosts + Front.ExtraWeeklyCosts + Type.ExtraHourCost * ExtraHours) * WeekShare(OpenedAt, Money.Minute));
			Books.CustomerSupplies = PercentOf(Books.RealSales, Type.SupplyCostPercent);
			Books.Profit = Books.Reported - Books.CustomerSupplies - Books.ExtraSupplies - Books.FixedCosts;
			Books.Tax = Books.Profit > 0 ? PercentOf(Books.Profit, Setup.Laws.IncomeTaxPercent) : 0;

			// The extra supplies were paid from the bank when bought; the rest comes
			// out of the week's takings here, and old debts come off first.
			FCents Net = Books.Reported - Books.CustomerSupplies - Books.FixedCosts - Books.Tax;
			const FCents Repaid = std::min(Front.Debt, std::max<FCents>(0, Net));
			Front.Debt -= Repaid;
			Net -= Repaid;
			if (Net >= 0)
			{
				// The seller's share is of what the week really left, so after the extra supplies too.
				Books.PaidToSeller = std::min(Front.SellerOwed, PercentOf(std::max<FCents>(0, Net - Books.ExtraSupplies), Type.SellerSharePercent));
				Front.SellerOwed -= Books.PaidToSeller;
				Net -= Books.PaidToSeller;
				Money.Bank = std::min(MostOnTheBooks, Money.Bank + Net);
				Books.PaidToOwner = Net;
			}
			else
			{
				const FCents Short = -Net;
				const FCents FromBank = std::min(Money.Bank, Short);
				Money.Bank -= FromBank;
				Books.OwnerPaidIn = FromBank;
				Front.Debt += Short - FromBank;
			}
			Books.DebtAfter = Front.Debt;
			Books.ClosedAt = Money.Minute;

			// Declared income after tax is what the owner's life can now explain. The seller's share never was theirs.
			const FCents Earned = Books.Profit - Books.Tax - Books.PaidToSeller;
			if (Earned > 0)
			{
				Money.Salary.push_back({ Money.Minute, Earned });
			}

			if (Books.Reported > Books.Believable)
			{
				const FCents Gap = Books.Reported - Books.Believable;
				Send(OutSignals, ESignal::FrontDoesntAddUp, Money.Minute, GapShareOf(Gap, Books.Believable), Gap, ELink::Front, Index);
			}

			Front.LastWeek = Books;
			Front.ThisWeek = FBooks{};
			Front.ThisWeek.ClosedAt = Money.Minute;
			if (Front.NextOpenHours > 0)
			{
				Front.OpenHoursPerWeek = Front.NextOpenHours;
				Front.NextOpenHours = 0;
			}
			OutEvents.push_back({ EEventType::BooksClosed, Money.Minute, Index, Books.PaidToOwner });
		}

		void CheckCover(FMoney& Money, const FSetup& Setup, FSignals& OutSignals, FEvents& OutEvents)
		{
			const FCoverMeter Meter = CoverMeter(Money, Setup);
			OutEvents.push_back({ EEventType::CoverChecked, Money.Minute, -1, std::max<FCents>(0, Meter.Gap) });
			if (Meter.Gap > 0)
			{
				Send(OutSignals, ESignal::LifestyleGap, Money.Minute, Meter.GapShare, Meter.Gap, ELink::Person, 0);
			}
		}

		template <typename TEntries>
		FCents SumSince(const TEntries& Entries, FMinute Since, FMinute Now)
		{
			FCents Sum = 0;
			for (const auto& Entry : Entries)
			{
				if (Entry.Minute > Since && Entry.Minute <= Now)
				{
					Sum += Entry.Amount;
				}
			}
			return Sum;
		}
	}

	std::vector<std::string> ValidateSetup(const FSetup& Setup)
	{
		std::vector<std::string> Problems;
		if (!Setup.bEnabled)
		{
			return Problems;
		}
		const auto Require = [&Problems](bool bOk, const std::string& Problem)
		{
			if (!bOk)
			{
				Problems.push_back(Problem);
			}
		};
		constexpr FCents MaxMoney = 100000000 * CentsPerDollar; // a typing mistake, not a balance limit

		const FRules& Rules = Setup.Rules;
		Require(Rules.StartingBank >= 0 && Rules.StartingBank <= MaxMoney, "DT_MoneyRules: StartingBankUSD must be 0 to 100,000,000");
		Require(Rules.BaseCoverPerMonth >= 0 && Rules.BaseCoverPerMonth <= MaxMoney, "DT_MoneyRules: BaseCoverPerMonthUSD must be 0 to 100,000,000");
		Require(Rules.CoverAmberPercent >= 0.f && Rules.CoverAmberPercent <= 1000.f, "DT_MoneyRules: CoverAmberPercent must be 0 to 1000");
		Require(Rules.BooksHour >= 0 && Rules.BooksHour < 24, "DT_MoneyRules: BooksHour must be 0 to 23");

		const FLaws& Laws = Setup.Laws;
		Require(Laws.CashDepositReportLimit >= 0 && Laws.CashDepositReportLimit <= MaxMoney, "DT_MoneyLaws: CashDepositReport AmountUSD must be 0 to 100,000,000");
		Require(Laws.CashPurchaseReportLimit >= 0 && Laws.CashPurchaseReportLimit <= MaxMoney, "DT_MoneyLaws: CashPurchaseReport AmountUSD must be 0 to 100,000,000");
		Require(Laws.StructuringWindowHours >= 0 && Laws.StructuringWindowHours <= 366 * 24, "DT_MoneyLaws: Structuring WindowHours must be 0 to 8784 (a year)");
		Require(Laws.RelatedPaymentHours >= 0 && Laws.RelatedPaymentHours <= 366 * 24, "DT_MoneyLaws: CashPurchaseReport WindowHours must be 0 to 8784 (a year)");
		Require(Laws.IncomeTaxPercent >= 0.f && Laws.IncomeTaxPercent <= 100.f, "DT_MoneyLaws: IncomeTax Percent must be 0 to 100");
		Require(Laws.StructuringWindowHours == 0 || Laws.CashDepositReportLimit > 0,
			"DT_MoneyLaws: Structuring is in force but CashDepositReport isn't, so there is no limit to split deposits under");

		Require(!Setup.FrontTypes.empty(), "DT_FrontTypes: needs at least one front type");
		for (const FFrontType& Type : Setup.FrontTypes)
		{
			const std::string Where = "DT_FrontTypes, row " + Type.Name + ": ";
			Require(Type.Price >= 0 && Type.Price <= MaxMoney, Where + "PriceUSD must be 0 to 100,000,000");
			Require(Type.TypicalWeeklySales > 0 && Type.TypicalWeeklySales <= MaxMoney, Where + "TypicalWeeklySalesUSD must be above 0");
			Require(Type.StandardOpenHoursPerWeek >= 1 && Type.StandardOpenHoursPerWeek <= HoursPerWeek, Where + "StandardOpenHoursPerWeek must be 1 to 168");
			Require(Type.StandardMachines >= 1, Where + "StandardMachines must be at least 1");
			Require(Type.MaxMachines >= Type.StandardMachines, Where + "MaxMachines must be at least StandardMachines");
			Require(Type.MachinePrice >= 0 && Type.MachinePrice <= MaxMoney, Where + "MachinePriceUSD must be 0 to 100,000,000");
			Require(Type.SupplyCostPercent > 0.f && Type.SupplyCostPercent <= 100.f, Where + "SupplyCostPercent must be above 0 and at most 100");
			Require(Type.UncountedTradePercent >= 0.f && Type.UncountedTradePercent <= 100.f, Where + "UncountedTradePercent must be 0 to 100");
			Require(Type.WeeklyFixedCosts >= 0 && Type.WeeklyFixedCosts <= MaxMoney, Where + "WeeklyFixedCostsUSD must be 0 to 100,000,000");
			Require(Type.DownPayment >= 0 && Type.DownPayment <= Type.Price, Where + "DownPaymentUSD in DT_FrontRules must be 0 up to its price");
			Require(Type.SellerSharePercent >= 0.f && Type.SellerSharePercent <= 100.f, Where + "SellerSharePercent in DT_FrontRules must be 0 to 100");
			Require(Type.DownPayment == 0 || Type.DownPayment == Type.Price || Type.SellerSharePercent > 0.f, Where + "SellerSharePercent in DT_FrontRules must be above 0, or the seller is never paid");
			Require(Type.ExtraHourCost >= 0 && Type.ExtraHourCost <= MaxMoney, Where + "ExtraHourCostUSD in DT_FrontRules must be 0 to 100,000,000");
		}
		return Problems;
	}

	FMoney NewMoney(const FSetup& Setup, FMinute StartMinute)
	{
		FMoney Money;
		if (!Setup.bEnabled)
		{
			return Money;
		}
		Money.bEnabled = true;
		Money.Minute = StartMinute;
		Money.Bank = Setup.Rules.StartingBank;
		Money.NextBooksMinute = FirstBooksAfter(Setup.Rules, StartMinute);
		return Money;
	}

	void AdvanceTo(FMoney& Money, const FSetup& Setup, FMinute Minute, FSignals& OutSignals, FEvents& OutEvents)
	{
		if (!IsOn(Money, Setup) || Minute <= Money.Minute)
		{
			return;
		}
		while (Money.NextBooksMinute <= Minute)
		{
			Money.Minute = Money.NextBooksMinute;
			Prune(Money, Setup);
			for (int Index = 0; Index < static_cast<int>(Money.Fronts.size()); ++Index)
			{
				if (HasFront(Money, Setup, Index))
				{
					CloseBooks(Money, Setup, Index, OutSignals, OutEvents);
				}
			}
			CheckCover(Money, Setup, OutSignals, OutEvents);
			Money.NextBooksMinute += MinutesPerWeek;
		}
		Money.Minute = Minute;
		Prune(Money, Setup);
	}

	EResult DepositCash(FMoney& Money, const FSetup& Setup, FCents Amount, FSignals& OutSignals)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		// Not Bank + Amount, which a huge Amount would overflow.
		if (Amount <= 0 || Money.Bank > MostOnTheBooks - Amount || !FitsOnTheBooks(Money.Visible, Amount) || !FitsOnTheBooks(Money.Deposits, Amount))
		{
			return EResult::BadAmount;
		}
		const FMinute Now = Money.Minute;
		Money.Bank += Amount;
		Money.Visible.push_back({ Now, Amount });
		Money.Deposits.push_back({ Now, Amount, false, false });

		const FLaws& Laws = Setup.Laws;
		if (Laws.CashDepositReportLimit <= 0)
		{
			return EResult::Done;
		}

		// The bank adds up the day's cash deposits. It reports a day over the limit for the day's
		// total, then each later deposit that day for itself, so a day's reports add up to its money.
		const FMinute DayStart = StartOfDay(DayOf(Now));
		FCents DayTotal = 0;
		bool bDayReported = false;
		for (const FDeposit& Deposit : Money.Deposits)
		{
			if (Deposit.Minute >= DayStart && Deposit.Minute <= Now)
			{
				DayTotal += Deposit.Amount;
				bDayReported = bDayReported || Deposit.bDayReported;
			}
		}
		if (DayTotal > Laws.CashDepositReportLimit)
		{
			for (FDeposit& Deposit : Money.Deposits)
			{
				if (Deposit.Minute >= DayStart && Deposit.Minute <= Now)
				{
					Deposit.bDayReported = true;
				}
			}
			// Size counts in report limits: $270,000 against a $10,000 limit is 27, and $10,001 is about 1.
			const FCents Reported = bDayReported ? Amount : DayTotal;
			const float Size = static_cast<float>(static_cast<double>(Reported) / static_cast<double>(Laws.CashDepositReportLimit));
			Send(OutSignals, ESignal::LargeCashReport, Now, Size, Reported, ELink::Person, 0);
			return EResult::Done;
		}

		// Splitting: deposits on days that stayed under the limit, which together
		// went over it within the window. Each deposit counts toward one flag only.
		if (Laws.StructuringWindowHours > 0)
		{
			const FMinute Since = Now - static_cast<FMinute>(Laws.StructuringWindowHours) * MinutesPerHour;
			FCents Split = 0;
			for (const FDeposit& Deposit : Money.Deposits)
			{
				if (Deposit.Minute >= Since && Deposit.Minute <= Now && !Deposit.bDayReported && !Deposit.bCountedInFlag)
				{
					Split += Deposit.Amount;
				}
			}
			if (Split > Laws.CashDepositReportLimit)
			{
				for (FDeposit& Deposit : Money.Deposits)
				{
					if (Deposit.Minute >= Since && Deposit.Minute <= Now && !Deposit.bDayReported)
					{
						Deposit.bCountedInFlag = true;
					}
				}
				Send(OutSignals, ESignal::StructuringFlag, Now, 1.f, Split, ELink::Person, 0);
			}
		}
		return EResult::Done;
	}

	EResult PayCash(FMoney& Money, const FSetup& Setup, const FCashPurchase& Purchase, FSignals& OutSignals)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		const FLaws& Laws = Setup.Laws;
		const bool bListed = Purchase.bSellerReports && Laws.CashPurchaseReportLimit > 0;
		if (Purchase.Amount <= 0 || Purchase.Amount > MostOnTheBooks || (Purchase.bVisible && !FitsOnTheBooks(Money.Visible, Purchase.Amount))
			|| (bListed && !FitsOnTheBooks(Money.Payments, Purchase.Amount)))
		{
			return EResult::BadAmount;
		}
		const FMinute Now = Money.Minute;
		if (Purchase.bVisible)
		{
			Money.Visible.push_back({ Now, Purchase.Amount });
		}
		if (!bListed)
		{
			return EResult::Done;
		}
		Money.Payments.push_back({ Now, Purchase.Amount, Purchase.Seller, false });

		// Related payments: to the same seller within the window, not yet reported.
		// A payment to nobody in particular stands alone.
		const FMinute Since = Now - static_cast<FMinute>(Laws.RelatedPaymentHours) * MinutesPerHour;
		const size_t Newest = Money.Payments.size() - 1;
		const auto Related = [&Money, &Purchase, Since, Newest](size_t Index)
		{
			const FCashPayment& Payment = Money.Payments[Index];
			if (Purchase.Seller < 0)
			{
				return Index == Newest;
			}
			return !Payment.bReported && Payment.Minute >= Since && Payment.Seller == Purchase.Seller;
		};
		FCents Total = 0;
		for (size_t Index = 0; Index < Money.Payments.size(); ++Index)
		{
			if (Related(Index))
			{
				Total += Money.Payments[Index].Amount;
			}
		}
		if (Total > Laws.CashPurchaseReportLimit)
		{
			for (size_t Index = 0; Index < Money.Payments.size(); ++Index)
			{
				if (Related(Index))
				{
					Money.Payments[Index].bReported = true;
				}
			}
			Send(OutSignals, ESignal::BigCashPurchase, Now, 1.f, Total, ELink::Person, 0);
		}
		return EResult::Done;
	}

	EResult PayFromBank(FMoney& Money, const FSetup& Setup, FCents Amount)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (Amount <= 0)
		{
			return EResult::BadAmount;
		}
		if (Money.Bank < Amount)
		{
			return EResult::NotEnoughMoney;
		}
		Money.Bank -= Amount;
		return EResult::Done;
	}

	EResult TakeOutCash(FMoney& Money, const FSetup& Setup, FCents Amount, FCents& Cash)
	{
		// A jar already past what the books hold takes no more: not Cash + Amount, which would overflow.
		if (IsOn(Money, Setup) && Amount > 0 && Cash > MostOnTheBooks - Amount)
		{
			return EResult::BadAmount;
		}
		const EResult Result = PayFromBank(Money, Setup, Amount);
		if (Result == EResult::Done)
		{
			Cash += Amount;
		}
		return Result;
	}

	namespace
	{
		EResult TakeOver(FMoney& Money, const FSetup& Setup, int Type, bool bOnTerms, int& OutFront)
		{
			OutFront = -1;
			if (!IsOn(Money, Setup))
			{
				return EResult::Off;
			}
			if (Type < 0 || Type >= static_cast<int>(Setup.FrontTypes.size()))
			{
				return EResult::NoSuchFront;
			}
			// Nobody sells you, on terms, a second one of what you have: each would be another week's washing for one down payment.
			if (bOnTerms && std::any_of(Money.Fronts.begin(), Money.Fronts.end(), [Type](const FFront& Owned) { return Owned.Type == Type; }))
			{
				return EResult::AlreadyOwned;
			}
			const FFrontType& Row = Setup.FrontTypes[static_cast<size_t>(Type)];
			const FCents Now = bOnTerms && Row.DownPayment > 0 ? Row.DownPayment : Row.Price;
			if (Money.Bank < Now)
			{
				return EResult::NotEnoughMoney;
			}
			Money.Bank -= Now;
			FFront Front;
			Front.Type = Type;
			Front.OpenHoursPerWeek = Row.StandardOpenHoursPerWeek;
			Front.Machines = Row.StandardMachines;
			Front.ThisWeek.ClosedAt = Money.Minute; // the first week opens now
			Front.SellerOwed = Row.Price - Now;
			Money.Fronts.push_back(Front);
			OutFront = static_cast<int>(Money.Fronts.size()) - 1;
			return EResult::Done;
		}
	}

	EResult BuyFront(FMoney& Money, const FSetup& Setup, int Type, int& OutFront)
	{
		return TakeOver(Money, Setup, Type, false, OutFront);
	}

	EResult BuyFrontOnTerms(FMoney& Money, const FSetup& Setup, int Type, int& OutFront)
	{
		return TakeOver(Money, Setup, Type, true, OutFront);
	}

	EResult PaySeller(FMoney& Money, const FSetup& Setup, int Front, FCents Amount, FCents& OutPaid)
	{
		OutPaid = 0;
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		FCents& Owed = Money.Fronts[static_cast<size_t>(Front)].SellerOwed;
		if (Amount <= 0 || Owed <= 0)
		{
			return EResult::BadAmount;
		}
		const FCents Paid = std::min(Amount, Owed);
		if (Money.Bank < Paid)
		{
			return EResult::NotEnoughMoney;
		}
		Money.Bank -= Paid;
		Owed -= Paid;
		OutPaid = Paid;
		return EResult::Done;
	}

	EResult TakeOffPrice(FMoney& Money, const FSetup& Setup, int Front, FCents Amount)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		if (Amount < 0)
		{
			return EResult::BadAmount;
		}
		FCents& Owed = Money.Fronts[static_cast<size_t>(Front)].SellerOwed;
		Owed -= std::min(Amount, Owed);
		return EResult::Done;
	}

	EResult SetShop(FMoney& Money, const FSetup& Setup, int Front, int WorkingMachines, float ExtraUncountedPoints, FCents ExtraWeeklyCosts)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		FFront& Shop = Money.Fronts[static_cast<size_t>(Front)];
		if (WorkingMachines < -1 || WorkingMachines > Shop.Machines || !(std::fabs(ExtraUncountedPoints) <= 100.f) || ExtraWeeklyCosts < 0 || ExtraWeeklyCosts > MostInAWeek)
		{
			return EResult::BadAmount;
		}
		Shop.WorkingMachines = WorkingMachines;
		Shop.ExtraUncountedPoints = ExtraUncountedPoints;
		Shop.ExtraWeeklyCosts = ExtraWeeklyCosts;
		return EResult::Done;
	}

	EResult SetOpenHours(FMoney& Money, const FSetup& Setup, int Front, int Hours)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		if (Hours < 1 || Hours > HoursPerWeek)
		{
			return EResult::BadAmount;
		}
		FFront& Shop = Money.Fronts[static_cast<size_t>(Front)];
		const bool bJustOpened = Shop.ThisWeek.ClosedAt == Money.Minute; // while a week is open, ClosedAt holds when it opened
		if (bJustOpened)
		{
			Shop.OpenHoursPerWeek = Hours;
		}
		Shop.NextOpenHours = Hours == Shop.OpenHoursPerWeek ? 0 : Hours;
		return EResult::Done;
	}

	EResult BuyMachines(FMoney& Money, const FSetup& Setup, int Front, int Count)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		if (Count <= 0)
		{
			return EResult::BadAmount;
		}
		FFront& Owned = Money.Fronts[static_cast<size_t>(Front)];
		const FFrontType& Type = Setup.FrontTypes[static_cast<size_t>(Owned.Type)];
		if (Count > Type.MaxMachines - Owned.Machines) // not Machines + Count, which a huge Count would overflow
		{
			return EResult::NoRoom;
		}
		const FCents Cost = Type.MachinePrice * Count;
		if (Money.Bank < Cost)
		{
			return EResult::NotEnoughMoney;
		}
		Money.Bank -= Cost;
		Owned.Machines += Count;
		return EResult::Done;
	}

	EResult RecordRealSales(FMoney& Money, const FSetup& Setup, int Front, FCents Amount)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		if (Amount <= 0)
		{
			return EResult::BadAmount;
		}
		FCents& Week = Money.Fronts[static_cast<size_t>(Front)].ThisWeek.RealSales;
		if (!FitsInWeek(Week, Amount))
		{
			return EResult::NoRoom;
		}
		Week += Amount;
		return EResult::Done;
	}

	EResult BuySupplies(FMoney& Money, const FSetup& Setup, int Front, FCents Amount)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		if (Amount <= 0)
		{
			return EResult::BadAmount;
		}
		FCents& Week = Money.Fronts[static_cast<size_t>(Front)].ThisWeek.ExtraSupplies;
		if (!FitsInWeek(Week, Amount))
		{
			return EResult::NoRoom;
		}
		if (Money.Bank < Amount)
		{
			return EResult::NotEnoughMoney;
		}
		Money.Bank -= Amount;
		Week += Amount;
		return EResult::Done;
	}

	EResult PutCashThroughTill(FMoney& Money, const FSetup& Setup, int Front, FCents Amount)
	{
		if (!IsOn(Money, Setup))
		{
			return EResult::Off;
		}
		if (!HasFront(Money, Setup, Front))
		{
			return EResult::NoSuchFront;
		}
		if (Amount <= 0)
		{
			return EResult::BadAmount;
		}
		FCents& Week = Money.Fronts[static_cast<size_t>(Front)].ThisWeek.CashThroughTill;
		if (!FitsInWeek(Week, Amount))
		{
			return EResult::NoRoom;
		}
		Week += Amount;
		return EResult::Done;
	}

	FFrontLimit FrontLimit(const FMoney& Money, const FSetup& Setup, int Front)
	{
		if (!IsOn(Money, Setup) || !HasFront(Money, Setup, Front))
		{
			return FFrontLimit{};
		}
		const FFront& Owned = Money.Fronts[static_cast<size_t>(Front)];
		return LimitOf(Owned, Owned.ThisWeek.ClosedAt, Money.NextBooksMinute, Setup.FrontTypes[static_cast<size_t>(Owned.Type)]);
	}

	FCoverMeter CoverMeter(const FMoney& Money, const FSetup& Setup)
	{
		FCoverMeter Meter;
		if (!IsOn(Money, Setup))
		{
			return Meter;
		}
		const FMinute Since = Money.Minute - MinutesPerMonth;
		Meter.Explained = Setup.Rules.BaseCoverPerMonth + SumSince(Money.Salary, Since, Money.Minute);
		Meter.Visible = SumSince(Money.Visible, Since, Money.Minute);
		Meter.Gap = Meter.Visible - Meter.Explained;
		Meter.GapShare = GapShareOf(Meter.Gap, Meter.Explained);
		if (Meter.Gap <= 0)
		{
			Meter.Band = ECoverBand::Green;
		}
		else if (Meter.GapShare * 100.f <= Setup.Rules.CoverAmberPercent)
		{
			Meter.Band = ECoverBand::Amber;
		}
		else
		{
			Meter.Band = ECoverBand::Red;
		}
		return Meter;
	}

	int DayOf(FMinute Minute)
	{
		return static_cast<int>(Minute / MinutesPerDay) + 1;
	}

	FMinute StartOfDay(int Day)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay;
	}

	EWeekday WeekdayOf(const FRules& Rules, int Day)
	{
		const int Start = static_cast<int>(Rules.StartDayOfWeek);
		const int Offset = ((Day - 1) % DaysPerWeek + DaysPerWeek) % DaysPerWeek;
		return static_cast<EWeekday>((Start + Offset) % DaysPerWeek);
	}
}
