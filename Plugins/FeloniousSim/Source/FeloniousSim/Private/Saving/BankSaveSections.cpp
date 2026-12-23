// The clean side of the money in the save. See BankSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/BankSaveSections.h"

#include "FieldList.h"

namespace SaveSim
{
	namespace
	{
		inline constexpr int MostMachines = 1'000'000; // far past any building, and safe to multiply by a week's sales

		// Closing the books multiplies what a front took in and bought in the week (extra supplies make room
		// for about three times their cost in sales), so a week stops well short of the most cash there can be.
		static_assert(LaunderingSim::MostInAWeek <= Limits::HighestCents / 1000);
		static_assert(LaunderingSim::MostOnTheBooks <= Limits::HighestCents); // the model never makes a bank or a list a save refuses

		using FTypeNames = std::vector<std::string>;

		FTypeNames FrontTypeNames(const LaunderingSim::FSetup& Setup)
		{
			FTypeNames Names;
			for (const LaunderingSim::FFrontType& Type : Setup.FrontTypes)
			{
				Names.push_back(Type.Name);
			}
			return Names;
		}

		template <typename TFields, typename TBooks>
		void BooksFields(TFields& Fields, TBooks& Books)
		{
			auto& [RealSales, CashThroughTill, ExtraSupplies, CustomerSupplies, Reported, Capacity, SupplySupport, TrafficSupport, Believable,
				FixedCosts, Profit, Tax, PaidToOwner, PaidToSeller, OwnerPaidIn, DebtAfter, ClosedAt] = Books;
			Fields.Cents(1, RealSales);
			Fields.Cents(2, CashThroughTill);
			Fields.Cents(3, ExtraSupplies);
			Fields.Cents(4, CustomerSupplies);
			Fields.Cents(5, Reported);
			Fields.Cents(6, Capacity);
			Fields.Cents(7, SupplySupport);
			Fields.Cents(8, TrafficSupport);
			Fields.Cents(9, Believable);
			Fields.Cents(10, FixedCosts);
			Fields.CentsEitherWay(11, Profit); // a losing week is below 0
			Fields.Cents(12, Tax);
			Fields.Cents(13, PaidToOwner);
			Fields.Cents(14, OwnerPaidIn);
			Fields.Cents(15, DebtAfter);
			Fields.Minute(16, ClosedAt);
			Fields.Cents(17, PaidToSeller);
			Fields.Check(RealSales <= LaunderingSim::MostInAWeek && CashThroughTill <= LaunderingSim::MostInAWeek && ExtraSupplies <= LaunderingSim::MostInAWeek);
		}

		template <typename TFields, typename TFront>
		void FrontFields(TFields& Fields, TFront& Front, const FTypeNames& TypeNames)
		{
			auto& [Type, OpenHoursPerWeek, NextOpenHours, Machines, ThisWeek, LastWeek, Debt, SellerOwed, WorkingMachines, ExtraUncountedPoints, ExtraWeeklyCosts] = Front;
			Fields.RowOrNone(1, Type, TypeNames);
			Fields.Whole(2, OpenHoursPerWeek, 0, LaunderingSim::HoursPerWeek);
			Fields.Whole(3, Machines, 0, MostMachines);
			Fields.Object(4, [&Front](auto& Inner) { BooksFields(Inner, Front.ThisWeek); });
			Fields.Object(5, [&Front](auto& Inner) { BooksFields(Inner, Front.LastWeek); });
			Fields.Cents(6, Debt);
			Fields.Whole(7, NextOpenHours, 0, LaunderingSim::HoursPerWeek);
			Fields.Cents(8, SellerOwed);
			Fields.Whole(9, WorkingMachines, -1, MostMachines);
			Fields.Number(10, ExtraUncountedPoints);
			Fields.Cents(11, ExtraWeeklyCosts);
			Fields.Check(ExtraUncountedPoints >= -100.f && ExtraUncountedPoints <= 100.f && ExtraWeeklyCosts <= LaunderingSim::MostInAWeek);
		}

		template <typename TFields, typename TDeposit>
		void DepositFields(TFields& Fields, TDeposit& Deposit)
		{
			auto& [Minute, Amount, bDayReported, bCountedInFlag] = Deposit;
			Fields.Minute(1, Minute);
			Fields.Cents(2, Amount);
			Fields.Bool(3, bDayReported);
			Fields.Bool(4, bCountedInFlag);
		}

		template <typename TFields, typename TPayment>
		void CashPaymentFields(TFields& Fields, TPayment& Payment)
		{
			auto& [Minute, Amount, Seller, bReported] = Payment;
			Fields.Minute(1, Minute);
			Fields.Cents(2, Amount);
			Fields.Whole(3, Seller, -1, Limits::HighestCount); // the game's own number for who was paid
			Fields.Bool(4, bReported);
		}

		template <typename TFields, typename TDated>
		void DatedFields(TFields& Fields, TDated& Dated)
		{
			auto& [Minute, Amount] = Dated;
			Fields.Minute(1, Minute);
			Fields.Cents(2, Amount);
		}

		// The model adds these up, so together they may not pass the top of the range either.
		template <typename TEntries>
		bool AddsUp(const TEntries& Entries)
		{
			std::int64_t Sum = 0;
			for (const auto& Entry : Entries)
			{
				if (Entry.Amount < 0 || Entry.Amount > Limits::HighestCents - Sum)
				{
					return false;
				}
				Sum += Entry.Amount;
			}
			return true;
		}

		template <typename TFields, typename TMoney>
		void BankFields(TFields& Fields, TMoney& Money, const FTypeNames& TypeNames)
		{
			auto& [bEnabled, Minute, Bank, Fronts, Deposits, Payments, Visible, Salary, NextBooksMinute] = Money;
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.Bool(2, bEnabled);
			Fields.Cents(3, Bank);
			Fields.List(4, Fronts, [&TypeNames](auto& Inner, auto& Front) { FrontFields(Inner, Front, TypeNames); });
			Fields.List(5, Deposits, [](auto& Inner, auto& Deposit) { DepositFields(Inner, Deposit); });
			Fields.List(6, Payments, [](auto& Inner, auto& Payment) { CashPaymentFields(Inner, Payment); });
			Fields.List(7, Visible, [](auto& Inner, auto& Dated) { DatedFields(Inner, Dated); });
			Fields.List(8, Salary, [](auto& Inner, auto& Dated) { DatedFields(Inner, Dated); });
			Fields.Minute(9, NextBooksMinute);
			if constexpr (TFields::bReading)
			{
				Fields.Check(AddsUp(Deposits) && AddsUp(Payments) && AddsUp(Visible) && AddsUp(Salary));
				// The books always close in the future: a moment in the past would turn the clock back.
				Fields.Check(!bEnabled || NextBooksMinute > Minute);
			}
		}
	}

	FSection WriteBank(const LaunderingSim::FMoney& Money, const LaunderingSim::FSetup& Setup)
	{
		const FTypeNames TypeNames = FrontTypeNames(Setup);
		return WriteSectionWith(BankVersion, Money, [&TypeNames](auto& Fields, auto& Model) { BankFields(Fields, Model, TypeNames); });
	}

	bool ReadBank(const FSection& Section, const LaunderingSim::FSetup& Setup, LaunderingSim::FMoney& Out, std::string& OutProblem)
	{
		const FTypeNames TypeNames = FrontTypeNames(Setup);
		return ReadSectionWith(Section, BankVersion, "bank", Out, OutProblem,
			[&TypeNames](auto& Fields, auto& Model) { BankFields(Fields, Model, TypeNames); });
	}
}
