// Pays for places around town. See PropertyMoney.h.

#include "Property/PropertyMoney.h"

#include <algorithm>

namespace PropertySim
{
	namespace
	{
		// Sellers are told apart by number, so payments to one add up. The rest of the game's stay below this.
		constexpr int FirstSeller = 1000;

		FCents Available(EFrom From, const FPurse& Purse)
		{
			return std::max<FCents>(0, From == EFrom::Jar ? Purse.Cash : Purse.Money.Bank);
		}

		EResult CanPay(EMoney Wants, FCents Cents, EFrom From, const FPurse& Purse)
		{
			if ((Wants == EMoney::Clean && From == EFrom::Jar) || (Wants == EMoney::Dirty && From == EFrom::Bank))
			{
				return EResult::WrongMoney;
			}
			return Cents <= Available(From, Purse) ? EResult::Done : EResult::NotEnoughMoney;
		}

		void Spend(FCents Cents, int Row, bool bReports, bool bVisible, EFrom From, FPurse& Purse)
		{
			if (Cents <= 0)
			{
				return;
			}
			if (From == EFrom::Bank)
			{
				LaunderingSim::PayFromBank(Purse.Money, Purse.Setup, Cents);
				return;
			}
			Purse.Cash -= Cents;
			LaunderingSim::FCashPurchase Purchase;
			Purchase.Amount = Cents;
			Purchase.Seller = FirstSeller + Row;
			Purchase.bSellerReports = bReports;
			Purchase.bVisible = bVisible;
			LaunderingSim::PayCash(Purse.Money, Purse.Setup, Purchase, Purse.Signals);
		}
	}

	EResult TakeAndPay(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, EDeal Deal, EFrom From, FPurse Purse, FQuote& Out)
	{
		EResult Result = Quote(Property, Data, Standing, Row, Deal, Out);
		Result = Result == EResult::Done ? CanPay(Out.Money, Out.Now, From, Purse) : Result;
		Result = Result == EResult::Done ? Take(Property, Data, Standing, Row, Deal, Out) : Result;
		if (Result == EResult::Done)
		{
			Spend(Out.Now, Row, Deal == EDeal::Rent, Deal == EDeal::BuyCash, From, Purse);
			TakeBack(Out.Back, EMoney::Dirty, Purse); // apart from the price, or a street deposit would come out clean
		}
		return Result;
	}

	EResult FitAndPay(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, ERoom Room, bool bYourself, EFrom From, FPurse Purse, FQuote& Out)
	{
		EResult Result = QuoteRoom(Property, Data, Standing, Row, Room, bYourself, Out);
		Result = Result == EResult::Done ? CanPay(Out.Money, Out.Now, From, Purse) : Result;
		Result = Result == EResult::Done ? Fit(Property, Data, Standing, Row, Room, bYourself, Out) : Result;
		if (Result == EResult::Done)
		{
			Spend(Out.Now, Row, false, false, From, Purse);
		}
		return Result;
	}

	EResult PayBill(FProperty& Property, const FData& Data, int Row, EFrom From, FPurse Purse, FCents& OutTaken)
	{
		OutTaken = 0;
		const EResult Allowed = CanPay(BillMoney(Property, Row), 0, From, Purse);
		if (Allowed != EResult::Done)
		{
			return Allowed;
		}
		const FPlace* const Place = Find(Property, Row);
		const bool bLandlord = Place != nullptr && Place->Hold == EHold::Rented;
		const EResult Result = Pay(Property, Data, Row, Available(From, Purse), OutTaken);
		Spend(OutTaken, Row, bLandlord, false, From, Purse);
		return Result;
	}

	void TakeBack(FCents Cents, EMoney Money, FPurse Purse)
	{
		if (Cents > 0)
		{
			(Money == EMoney::Clean ? Purse.Money.Bank : Purse.Cash) += Cents;
		}
	}
}
