// Weeks of selling with somebody always looking at who is at the door. Every knock is kept
// as it was sent, and from then until the visit ends VisitorsAtDoor has to give that same
// event again, every field of it, whatever happens in between: nobody opens, the door opens
// late, a price is haggled over, a free sample is tried at home, the story tells them
// something, or somebody else knocks too.
//
// EconomyModelTests.cpp watches version one, RegularsModelTests.cpp the versions where
// regulars remember, and EconomySaveTests.cpp both, with a save and a load before every look.

#pragma once

#include "EconomyFingerprint.h" // the player's own dice

#include "Economy/EconomyModel.h"
#include "Economy/PreRolls.h"
#include "Economy/RegularsModel.h"

#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <utility>

namespace SimTest
{
	// Every field of an event as text, its numbers in full, so two events are the same when
	// their texts are, and a test that fails can show both.
	inline std::string EventText(const EconomySim::FEvent& Event)
	{
		// A field added to FEvent stops the build here until it is written down below too.
		const auto& [Type, Minute, OrderId, Customer, Package, Bill, Amount, Asked, Grams, VisitMinute, bFirstVisit, Line, BagLine,
			MemoryLine, TrustEvent, TrustChange, Friend, bOnCredit, TrustLevel, MemoryDetail, Count, bAway, Offer, Reason, bByText,
			bFoundAtHome, AskedPackage] = Event;
		char Text[512];
		std::snprintf(Text, sizeof(Text),
			"type %d, minute %lld, order %d, customer %d, package %d, bill %d, amount %lld, asked %lld, grams %.9g, visit %lld, first visit %d, line %d, bag line %d, "
			"memory line '%s', trust event %d, trust change %.17g, friend %d, on credit %d, trust level %d, memory detail %.9g, count %d, away %d, offer %d, reason %d, by text %d, found at home %d, asked package %d",
			static_cast<int>(Type), static_cast<long long>(Minute), OrderId, Customer, Package, Bill, static_cast<long long>(Amount), static_cast<long long>(Asked),
			static_cast<double>(Grams), static_cast<long long>(VisitMinute), bFirstVisit ? 1 : 0, static_cast<int>(Line), static_cast<int>(BagLine),
			MemoryLine.c_str(), static_cast<int>(TrustEvent), TrustChange, Friend, bOnCredit ? 1 : 0, static_cast<int>(TrustLevel),
			static_cast<double>(MemoryDetail), Count, bAway ? 1 : 0, static_cast<int>(Offer), Reason, bByText ? 1 : 0, bFoundAtHome ? 1 : 0, AskedPackage);
		return Text;
	}

	inline std::string EventTexts(const EconomySim::FEvents& Events)
	{
		std::string Out;
		for (const EconomySim::FEvent& Event : Events)
		{
			Out += (Out.empty() ? "" : "\n      ") + EventText(Event);
		}
		return Out.empty() ? "nobody" : Out;
	}

	// What a watched run came across, so a test can show that it saw what it says it checks.
	struct FDoorSeen
	{
		long Knocks = 0;
		long Looks = 0;         // times a customer at the door was compared with their own knock
		long Opened = 0;        // of those, how many had seen the door open
		long Haggling = 0;      // ...were waiting for an answer to their offer
		long Together = 0;      // ...weren't the only one there
		long FirstVisits = 0;   // ...were there for the first time ever
		long Remembering = 0;   // ...had brought something up at the knock
		long Loyal = 0;         // ...were loyal then
		long Wary = 0;          // ...were wary then
		long ChangedSince = 0;  // ...feel different about you by now
		long PreRolls = 0;      // pre-rolls sold on the doorstep
		long Wrong = 0;         // looks where the list wasn't exactly the knocks of who was there
		std::string FirstWrong; // the first of those
	};

	// Compares the list with the knocks of everyone who is at the door now. Knocks has every
	// knock of the run by order id. Order ids and knocks both count up, but not together, so
	// "in the order they knocked" is worked out here from the minutes.
	inline void LookAtDoor(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		const std::map<int, EconomySim::FEvent>& Knocks, FDoorSeen& Seen)
	{
		using namespace EconomySim;
		std::map<std::pair<FMinute, int>, const FOrder*> There;
		for (const FOrder& Order : Economy.Orders)
		{
			if (Order.Status == EOrderStatus::AtDoor || Order.Status == EOrderStatus::Haggling)
			{
				There[{ Knocks.at(Order.Id).Minute, Order.Id }] = &Order;
			}
		}
		FEvents Sent;
		for (const auto& [When, Order] : There)
		{
			const FEvent& Knock = Knocks.at(Order->Id);
			Sent.push_back(Knock);
			++Seen.Looks;
			Seen.Opened += Order->bDoorAnswered ? 1 : 0;
			Seen.Haggling += Order->Status == EOrderStatus::Haggling ? 1 : 0;
			Seen.Together += There.size() > 1 ? 1 : 0;
			Seen.FirstVisits += Knock.bFirstVisit ? 1 : 0;
			Seen.Remembering += Knock.MemoryLine.empty() ? 0 : 1;
			Seen.Loyal += Knock.TrustLevel == ETrustLevel::Loyal ? 1 : 0;
			Seen.Wary += Knock.TrustLevel == ETrustLevel::Wary ? 1 : 0;
			Seen.ChangedSince += TrustLevelOf(Economy, Setup, Order->Customer) != Knock.TrustLevel ? 1 : 0;
		}
		const std::string Told = EventTexts(VisitorsAtDoor(Economy, Setup));
		const std::string Wanted = EventTexts(Sent);
		if (Told != Wanted && ++Seen.Wrong == 1)
		{
			Seen.FirstWrong = "at minute " + std::to_string(Economy.Minute) + " the knocks were\n      " + Wanted + "\n    and the list says\n      " + Told;
		}
	}

	// Plays Days days from Seed, adding to Seen. Even seeds are a careful seller, whose
	// regulars grow loyal; odd ones are careless with weights, grades and the time.
	// PreRolls: sells them at the door too, when this version has them.
	// Reload, when given, replaces the economy with a saved and loaded one before every look.
	inline void WatchTheDoor(const EconomySim::FSetup& Setup, std::uint64_t Seed, int Days, FDoorSeen& Seen,
		const PreRollSim::FData* PreRolls = nullptr, const std::function<void(EconomySim::FEconomy&)>& Reload = {})
	{
		using namespace EconomySim;
		const bool bCareless = Seed % 2 != 0;
		const FMinute Step = 5;
		FPlayerDice Dice{ Seed * 6007ull + 29ull };
		FEvents Events;
		FEconomy Economy = NewEconomy(Setup, StartOfDay(1) + Setup.Rules.WakeUpHour * MinutesPerHour, Seed, Events);
		Economy.Cash = 100'000'00; // the rent is not what this is about

		std::map<int, FEvent> Knocks;     // every knock, by its order
		std::map<int, FMinute> AnswerAt;  // texts the player will answer, and when
		std::map<int, FMinute> DoorAt;    // customers the player will do something about at the door, and when
		size_t Read = 0;
		const auto Look = [&]
		{
			for (; Read < Events.size(); ++Read)
			{
				const FEvent& Event = Events[Read];
				if (Event.Type == EEventType::OrderTexted && Dice.Roll(20) != 0) // one in twenty is never answered
				{
					AnswerAt[Event.OrderId] = Event.Minute + (bCareless ? Step * Dice.Roll(36) : 0);
				}
				else if (Event.Type == EEventType::VisitorArrived)
				{
					Knocks[Event.OrderId] = Event;
					++Seen.Knocks;
					if (Dice.Roll(bCareless ? 5 : 20) != 0) // the others are left knocking
					{
						DoorAt[Event.OrderId] = Event.Minute + Step * Dice.Roll(bCareless ? 20 : 3);
					}
				}
			}
			if (Reload)
			{
				Reload(Economy);
			}
			LookAtDoor(Economy, Setup, Knocks, Seen);
		};

		static const FCents Prices[] = { 800, 900, 1000, 1000, 1050, 1100, 1250, 1400 }; // per gram
		const FMinute End = StartOfDay(Days + 1);
		for (FMinute Minute = Economy.Minute; Minute <= End; Minute += Step)
		{
			AdvanceTo(Economy, Setup, Minute, Events);
			Look();
			if (Minute % MinutesPerDay == Setup.Rules.WakeUpHour * MinutesPerHour)
			{
				SetPricePerGram(Economy, Setup, Prices[Dice.Roll(bCareless ? 8 : 5)]);
			}
			if (Setup.Trust.bEnabled && Dice.Roll(150) == 0)
			{
				// The story, or a friend, tells a regular something. It can be anything.
				RecordTrustEvent(Economy, Setup, Dice.Roll(static_cast<int>(Setup.Customers.size())),
					static_cast<ETrustEvent>(Dice.Roll(TrustEventCount)), static_cast<float>(Dice.Roll(9)), Events);
				Look();
			}
			for (auto It = AnswerAt.begin(); It != AnswerAt.end();)
			{
				if (It->second > Minute)
				{
					++It;
					continue;
				}
				AnswerOrder(Economy, Setup, It->first, Dice.Roll(15) != 0, Events);
				It = AnswerAt.erase(It);
			}
			for (auto It = DoorAt.begin(); It != DoorAt.end();)
			{
				if (It->second > Minute)
				{
					++It;
					continue;
				}
				// One thing at a time, so there is a look between opening the door, a sample,
				// pre-rolls, the bag and the haggle, and time passes between them.
				const int Id = It->first;
				const FOrder* Order = FindOrder(Economy, Id);
				const FOrder Before = Order != nullptr ? *Order : FOrder();
				bool bDone = Order == nullptr;
				if (Before.Status == EOrderStatus::AtDoor && !Before.bDoorAnswered)
				{
					AnswerDoor(Economy, Setup, Id, Events);
				}
				else if (Before.Status == EOrderStatus::AtDoor)
				{
					FBag Bag;
					Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Before.Package)].Grams;
					if (Dice.Roll(bCareless ? 3 : 8) == 0)
					{
						Bag.Grams += Dice.Roll(2) == 0 ? -0.6f : 0.5f;
					}
					if (Dice.Roll(bCareless ? 2 : 10) == 0)
					{
						Bag.Grade = static_cast<PlantSim::EGrade>(Dice.Roll(GradeCount));
					}
					const int Choice = Dice.Roll(10);
					if (Choice < 3)
					{
						FBag Free = Bag;
						Free.Grams = 0.5f;
						GiveSample(Economy, Setup, Id, Free, Events);
					}
					else if (Choice == 3 && PreRolls != nullptr)
					{
						PreRollSim::FPile Pile{ 2, 100.f };
						Seen.PreRolls += PreRollSim::SellAtDoor(Economy, Setup, Id, Pile, 2, *PreRolls, Events);
					}
					else if (Choice == 4 && bCareless)
					{
						SendAway(Economy, Setup, Id, Events);
					}
					else if (Choice > 4)
					{
						OfferBag(Economy, Setup, Id, Bag, Events);
					}
				}
				else if (Before.Status == EOrderStatus::Haggling && Dice.Roll(4) == 0)
				{
					AnswerHaggle(Economy, Setup, Id, Dice.Roll(2) == 0 ? EHaggleAnswer::Hold : EHaggleAnswer::MeetInMiddle, Events);
				}
				bDone = bDone || FindOrder(Economy, Id) == nullptr;
				Look();
				if (bDone)
				{
					It = DoorAt.erase(It);
				}
				else
				{
					It->second = Minute + Step * Dice.Roll(bCareless ? 6 : 3);
					++It;
				}
			}
		}
	}

	inline void PrintDoorSeen(const char* What, const FDoorSeen& Seen)
	{
		std::printf("    %s: %ld knocks, %ld looks (%ld after the door opened, %ld while haggling, %ld with somebody else there, %ld on a first visit), "
			"%ld with a memory, %ld loyal, %ld wary, %ld who feel different since, %ld pre-rolls\n",
			What, Seen.Knocks, Seen.Looks, Seen.Opened, Seen.Haggling, Seen.Together, Seen.FirstVisits,
			Seen.Remembering, Seen.Loyal, Seen.Wary, Seen.ChangedSince, Seen.PreRolls);
	}
}
