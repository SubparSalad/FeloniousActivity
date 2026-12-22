// A fingerprint of everything the selling model does over a few weeks of
// play: every event, every day's summary and the state at the end, folded into
// one number. A scripted player with its own dice accepts, declines and ignores
// texts, answers late, makes exact, light, heavy and wrong-size bags, holds and
// meets haggles, sends people away, leaves them knocking and changes the price
// every morning, so nearly every path of the model is walked.
//
// The memory tests (RegularsModelTests.cpp) use it to prove that version one and
// two play exactly as they did before regulars could remember: the number is
// written into the test, taken from the selling model before the memory code
// existed. Only fields that existed then go into it.

#pragma once

#include "Economy/EconomyModel.h"

#include <cmath>
#include <cstdint>
#include <map>
#include <vector>

namespace SimTest
{
	// FNV-1a, 64 bits: a short, well-known way to fold numbers into one.
	struct FFingerprint
	{
		std::uint64_t Value = 14695981039346656037ull;

		void Add(std::int64_t Number)
		{
			std::uint64_t Bits = static_cast<std::uint64_t>(Number);
			for (int Byte = 0; Byte < 8; ++Byte)
			{
				Value ^= Bits & 0xFFull;
				Value *= 1099511628211ull;
				Bits >>= 8;
			}
		}

		// Grams to a tenth of a milligram, so the number is the same on every compiler.
		void AddGrams(double Grams)
		{
			Add(std::llround(Grams * 10000.0));
		}
	};

	// Dice for the scripted player, apart from the model's own random stream.
	struct FPlayerDice
	{
		std::uint64_t State = 0;

		std::uint64_t Next()
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return Mixed ^ (Mixed >> 31);
		}

		int Roll(int Sides)
		{
			return static_cast<int>(Next() % static_cast<std::uint64_t>(Sides));
		}
	};

	inline void AddEvent(FFingerprint& Print, const EconomySim::FEvent& Event)
	{
		Print.Add(static_cast<std::int64_t>(Event.Type));
		Print.Add(Event.Minute);
		Print.Add(Event.OrderId);
		Print.Add(Event.Customer);
		Print.Add(Event.Package);
		Print.Add(Event.Bill);
		Print.Add(Event.Amount);
		Print.AddGrams(Event.Grams);
		Print.Add(Event.VisitMinute);
		Print.Add(Event.bFirstVisit ? 1 : 0);
		// NoAnswer, the text after a knock nobody answered, came after the number was taken: that
		// event used to name no line. Counting it as None proves nothing else moved, and
		// EconomyModelTests.cpp checks the text itself.
		Print.Add(static_cast<std::int64_t>(Event.Line == EconomySim::ELine::NoAnswer ? EconomySim::ELine::None : Event.Line));
		Print.Add(static_cast<std::int64_t>(Event.BagLine));
	}

	inline void AddLedger(FFingerprint& Print, const EconomySim::FDayLedger& Day)
	{
		Print.Add(Day.Day);
		Print.Add(Day.MoneyIn);
		Print.Add(Day.MoneyOut);
		Print.Add(Day.BagsSold);
		Print.AddGrams(Day.GramsSold);
		Print.Add(Day.OrdersTexted);
		Print.Add(Day.CustomersLost);
		Print.Add(Day.CashAtEnd);
	}

	// Plays Days days of selling on Setup from Seed and returns the fingerprint.
	// The player looks every 15 in-game minutes.
	// TypeCounts, when given, counts the events of each type, to show which paths were walked.
	// OutEnd, when given, receives the economy as the run left it, and OutAll every event in order.
	// BagSafety is the Safety score of every bag handed over: 100 is clean, 0 is full of mold.
	inline std::uint64_t FingerprintRun(const EconomySim::FSetup& Setup, std::uint64_t Seed, int Days,
		std::map<int, int>* TypeCounts = nullptr, EconomySim::FEconomy* OutEnd = nullptr, EconomySim::FEvents* OutAll = nullptr,
		float BagSafety = 100.f)
	{
		using namespace EconomySim;
		FFingerprint Print;
		FPlayerDice Dice{ Seed * 7919ull + 17ull };
		FEvents Events;
		FEconomy Economy = NewEconomy(Setup, StartOfDay(1) + Setup.Rules.WakeUpHour * MinutesPerHour, Seed, Events);

		static const FCents Prices[] = { 900, 1000, 1000, 1050, 1100, 1250, 1400, 3000 }; // per gram; 3000 sends everyone away
		std::map<int, FMinute> AnswerAt;   // texted orders the player will answer, and when
		std::map<int, bool> AnswerAccept;
		std::map<int, FMinute> DoorAt;     // customers at the door the player will open to, and when

		const FMinute End = StartOfDay(Days + 1);
		const FMinute Step = 15;
		for (FMinute Minute = Economy.Minute; Minute <= End; Minute += Step)
		{
			Events.clear();
			AdvanceTo(Economy, Setup, Minute, Events);
			if (Minute % MinutesPerDay == Setup.Rules.WakeUpHour * MinutesPerHour)
			{
				SetPricePerGram(Economy, Setup, Prices[Dice.Roll(8)]);
			}

			// Read what happened, plan answers, and carry out every answer due now, until
			// nothing more happens at this minute.
			size_t Seen = 0;
			bool bActed = true;
			while (bActed)
			{
				for (; Seen < Events.size(); ++Seen)
				{
					const FEvent Event = Events[Seen];
					AddEvent(Print, Event);
					if (OutAll != nullptr)
					{
						OutAll->push_back(Event);
					}
					if (TypeCounts != nullptr)
					{
						++(*TypeCounts)[static_cast<int>(Event.Type)];
					}
					if (Event.Type == EEventType::OrderTexted)
					{
						const int Choice = Dice.Roll(20);
						if (Choice < 3)
						{
							continue; // never answered: it expires
						}
						AnswerAccept[Event.OrderId] = Choice >= 6; // 3 in 20 declined
						AnswerAt[Event.OrderId] = Minute + Step * Dice.Roll(13); // now, or up to 3 hours later
					}
					else if (Event.Type == EEventType::VisitorArrived)
					{
						const int Choice = Dice.Roll(10);
						if (Choice < 2)
						{
							continue; // left knocking: they give up
						}
						DoorAt[Event.OrderId] = Minute + (Choice < 5 ? 2 * Step : 0); // late, or straight away
					}
					else if (Event.Type == EEventType::DayEnded)
					{
						AddLedger(Print, Economy.Yesterday);
					}
				}

				bActed = false;
				for (auto It = AnswerAt.begin(); It != AnswerAt.end();)
				{
					if (It->second <= Minute)
					{
						AnswerOrder(Economy, Setup, It->first, AnswerAccept[It->first], Events);
						It = AnswerAt.erase(It);
						bActed = true;
					}
					else
					{
						++It;
					}
				}
				for (auto It = DoorAt.begin(); It != DoorAt.end();)
				{
					if (It->second > Minute)
					{
						++It;
						continue;
					}
					const int OrderId = It->first;
					It = DoorAt.erase(It);
					bActed = true;
					const FOrder* Order = FindOrder(Economy, OrderId);
					if (Order == nullptr || Order->Status != EOrderStatus::AtDoor)
					{
						continue;
					}
					const float Grams = Setup.PackageSizes[static_cast<size_t>(Order->Package)].Grams;
					FBag Bag;
					Bag.Grams = Grams;
					Bag.Safety = BagSafety;
					const int Choice = Dice.Roll(20);
					if (Choice < 2)
					{
						SendAway(Economy, Setup, OrderId, Events);
						continue;
					}
					if (Choice < 5)
					{
						Bag.Grams = Grams - 0.6f; // light enough for a grumble
					}
					else if (Choice < 7)
					{
						Bag.Grams = Grams + 0.5f; // heavy
					}
					else if (Choice < 8)
					{
						FBag Wrong;
						Wrong.Grams = Grams * 0.4f; // looks like a smaller size: refused
						OfferBag(Economy, Setup, OrderId, Wrong, Events);
					}
					if (Choice == 19)
					{
						Bag.Grade = PlantSim::EGrade::Loud;
					}
					else if (Choice == 18)
					{
						Bag.Grade = PlantSim::EGrade::Mids;
					}
					const EOfferResult Result = OfferBag(Economy, Setup, OrderId, Bag, Events);
					if (Result == EOfferResult::Haggling)
					{
						AnswerHaggle(Economy, Setup, OrderId, Dice.Roll(2) == 0 ? EHaggleAnswer::Hold : EHaggleAnswer::MeetInMiddle, Events);
					}
				}
			}
		}
		if (OutEnd != nullptr)
		{
			*OutEnd = Economy;
		}
		Print.Add(Economy.Cash);
		Print.Add(Economy.Minute);
		Print.Add(Economy.PricePerGram);
		Print.Add(Economy.NextOrderId);
		Print.Add(static_cast<std::int64_t>(Economy.RandomState));
		Print.Add(Economy.bEvicted ? 1 : 0);
		for (const FCustomerState& State : Economy.Customers)
		{
			Print.Add(std::llround(State.Urge * 1e9));
			Print.Add(State.BudgetLeft);
			Print.Add(State.bHasTexted ? 1 : 0);
			Print.Add(State.Visits);
		}
		return Print.Value;
	}

	// Many runs folded together.
	inline std::uint64_t FingerprintRuns(const EconomySim::FSetup& Setup, int Runs, int Days,
		std::map<int, int>* TypeCounts = nullptr, float BagSafety = 100.f)
	{
		FFingerprint Print;
		for (int Run = 1; Run <= Runs; ++Run)
		{
			Print.Add(static_cast<std::int64_t>(FingerprintRun(Setup, static_cast<std::uint64_t>(Run), Days, TypeCounts, nullptr, nullptr, BagSafety)));
		}
		return Print.Value;
	}
}
