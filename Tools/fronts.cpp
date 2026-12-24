// The books behind Tools/fronts.py, which builds and runs this for you.
//
// It keeps no rules of its own: every week goes through the game's own money code
// (Plugins/FeloniousSim, LaunderingModel), so the numbers in docs/design/fronts.md can't drift
// from what the game will do. It only passes lines back and forth.
//
// Reads one command a line, and answers "open" and "close" with one line. Money is in cents:
//   new <bank>                                          a fresh start, owning one front
//   type <sales> <hours> <machines> <supply %> <uncounted %> <fixed costs> <extra hour>
//                                                       what kind of front it is, from now on
//   open <machines> <hours> <real sales> <extra supplies>
//                                                       the week so far. Answers: room, believable,
//                                                       capacity, supply support, customer support
//   close <cash>                                        the cash you write in, then the books close.
//                                                       Answers: reported, profit, tax, paid to you,
//                                                       paid in by you, debt, bank, and the size of
//                                                       the "doesn't add up" signal (0 for none)

#include "LaunderingData.h"

#include "Laundering/LaunderingModel.h"

#include <cstdio>
#include <iostream>
#include <string>

using namespace LaunderingSim;

int main(int count, char** words)
{
	const auto Data = SimTest::LoadMoneyRules(count > 1 ? words[1] : "Data", "Standard");
	for (const std::string& Problem : Data.Problems)
	{
		std::fprintf(stderr, "%s\n", Problem.c_str());
	}
	if (!Data.Problems.empty() || Data.Setup.FrontTypes.empty())
	{
		return 1;
	}
	FSetup Setup = Data.Setup;
	FFrontType& Type = Setup.FrontTypes[0];
	FMoney Money;
	FSignals Signals;
	FEvents Events;

	// Every week is a whole one: the front changes hands at the minute the books close.
	const auto Start = [&](FCents Bank)
	{
		Money = NewMoney(Setup, 0);
		AdvanceTo(Money, Setup, Money.NextBooksMinute, Signals, Events);
		Money.Bank = Type.Price;
		int Front = -1;
		const bool bBought = BuyFront(Money, Setup, 0, Front) == EResult::Done;
		Money.Bank = Bank;
		return bBought;
	};

	std::string Command;
	while (std::cin >> Command)
	{
		bool bFine = true;
		if (Command == "new")
		{
			FCents Bank = 0;
			std::cin >> Bank;
			bFine = Start(Bank);
		}
		else if (Command == "type")
		{
			std::cin >> Type.TypicalWeeklySales >> Type.StandardOpenHoursPerWeek >> Type.StandardMachines >> Type.SupplyCostPercent
				>> Type.UncountedTradePercent >> Type.WeeklyFixedCosts >> Type.ExtraHourCost;
		}
		else if (Command == "open")
		{
			int Machines = 0, Hours = 0;
			FCents Real = 0, Supplies = 0;
			std::cin >> Machines >> Hours >> Real >> Supplies;
			Money.Fronts[0].Machines = Machines; // machines that work: the proposal in docs/design/fronts.md
			bFine = SetOpenHours(Money, Setup, 0, Hours) == EResult::Done;
			bFine = bFine && (Real <= 0 || RecordRealSales(Money, Setup, 0, Real) == EResult::Done);
			bFine = bFine && (Supplies <= 0 || BuySupplies(Money, Setup, 0, Supplies) == EResult::Done);
			const FFrontLimit Limit = FrontLimit(Money, Setup, 0);
			std::printf("%lld %lld %lld %lld %lld\n", static_cast<long long>(Limit.Room), static_cast<long long>(Limit.Believable),
				static_cast<long long>(Limit.Capacity), static_cast<long long>(Limit.SupplySupport), static_cast<long long>(Limit.TrafficSupport));
		}
		else if (Command == "close")
		{
			FCents Cash = 0;
			std::cin >> Cash;
			bFine = Cash <= 0 || PutCashThroughTill(Money, Setup, 0, Cash) == EResult::Done;
			Signals.clear();
			Events.clear();
			AdvanceTo(Money, Setup, Money.NextBooksMinute, Signals, Events);
			float Size = 0.f;
			for (const FSignal& Signal : Signals)
			{
				if (Signal.Signal == ESignal::FrontDoesntAddUp)
				{
					Size += Signal.Size;
				}
			}
			const FBooks& Books = Money.Fronts[0].LastWeek;
			std::printf("%lld %lld %lld %lld %lld %lld %lld %.4f\n", static_cast<long long>(Books.Reported), static_cast<long long>(Books.Profit),
				static_cast<long long>(Books.Tax), static_cast<long long>(Books.PaidToOwner), static_cast<long long>(Books.OwnerPaidIn),
				static_cast<long long>(Books.DebtAfter), static_cast<long long>(Money.Bank), static_cast<double>(Size));
		}
		else
		{
			bFine = false;
		}
		if (!bFine || !std::cin)
		{
			std::fprintf(stderr, "couldn't do: %s\n", Command.c_str());
			return 1;
		}
		std::fflush(stdout);
	}
	return 0;
}
