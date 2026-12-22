// Pays for places around town: takes the money for what PropertyModel.h offers, and tells
// the money-washing code what was paid, so the police can hear about it.
//
// There are two places money comes from. Cash in the jar pays rent, workmen and a seller who
// doesn't ask. Money in the bank pays for all of that too, and it's the only kind that buys a
// place with papers or pays a mortgage. What it leaves behind:
// - A landlord reports big cash payments, like a car dealer does (DT_MoneyLaws).
// - A house bought for cash is spending people can see, so it counts against Cover.
// - Money from the bank is explained already, and leaves nothing.
//
// Nothing is taken unless the whole deal goes through. Plain C++ with no Unreal headers, so
// the automated tests can run it. Server only.

#pragma once

#include "Laundering/LaunderingModel.h"
#include "Property/PropertyModel.h"

namespace PropertySim
{
	// What the player can pay from. Cash is the jar (EconomySim::FEconomy::Cash).
	struct FPurse
	{
		FCents& Cash;
		LaunderingSim::FMoney& Money;
		const LaunderingSim::FSetup& Setup;
		LaunderingSim::FSignals& Signals; // for the case file (CaseSim::RecordMoneySignals)
	};

	// Where to pay from, when both will do. Asking for the wrong one is EResult::WrongMoney.
	enum class EFrom : std::uint8_t
	{
		Jar,
		Bank
	};

	// Take and Fit from PropertyModel.h, paid for.
	EResult TakeAndPay(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, EDeal Deal, EFrom From, FPurse Purse, FQuote& Out);
	EResult FitAndPay(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, ERoom Room, bool bYourself, EFrom From, FPurse Purse, FQuote& Out);

	// Pays what a place owes, or as much of it as there is money for. OutTaken is how much that was.
	EResult PayBill(FProperty& Property, const FData& Data, int Row, EFrom From, FPurse Purse, FCents& OutTaken);

	// Money that comes back: a deposit, a sale, or what the bank had left over (EEvent::PlaceLost).
	void TakeBack(FCents Cents, EMoney Money, FPurse Purse);
}
