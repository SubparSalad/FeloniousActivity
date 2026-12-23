// "Bring it" orders (docs/vehicles.md, "The run"): the selling model and the road
// model joined by Road/RoadSales.h, on the real data tables.

#include "EconomyData.h"
#include "HallwayData.h"
#include "RoadData.h"
#include "TestFramework.h"

#include "Economy/RegularsModel.h"
#include "Hallway/HallwayEconomy.h"
#include "Road/RoadSales.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/RoadSaveSections.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

using namespace RoadSim;
using EconomySim::EEventType;
using EconomySim::EOrderStatus;
using EconomySim::ETrustEvent;

namespace
{
	constexpr int Seller = 0;
	constexpr std::uint32_t TheirPlace = 1;
	constexpr float WindowHours = 2.f;

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FEconomyData& Selling()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne", 3);
		return Loaded;
	}

	const FData& Rd()
	{
		static const SimTest::FRoadDataLoad Loaded = SimTest::LoadRoadData(Root() + "/Data", "Stage3");
		return Loaded.Data;
	}

	// One run with a text waiting for an answer, and the road at the same minute.
	struct FRun
	{
		EconomySim::FEconomy Economy;
		FRoad Road;
		EconomySim::FEvents Events;
		FEvents RoadEvents;
		int Id = 0;
		int Customer = -1;

		FRun()
		{
			const EconomySim::FSetup& Setup = Selling().Setup;
			Economy = EconomySim::NewEconomy(Setup, EconomySim::StartOfDay(1) + Setup.Rules.WakeUpHour * 60, 7, Events);
			while (Id == 0 && Economy.Minute < EconomySim::StartOfDay(8))
			{
				EconomySim::AdvanceTo(Economy, Setup, Economy.Minute + 1, Events);
				for (const EconomySim::FOrder& Order : Economy.Orders)
				{
					if (Order.Status == EOrderStatus::Texted && !Order.bOnCredit)
					{
						Id = Order.Id;
						Customer = Order.Customer;
					}
				}
			}
			EXPECT_TRUE(Id != 0, "somebody texts in the first week");
			Road = NewRoad(Rd(), 7, Economy.Minute);
			Events.clear();
		}

		const EconomySim::FOrder* Order() const
		{
			for (const EconomySim::FOrder& Open : Economy.Orders)
			{
				if (Open.Id == Id)
				{
					return &Open;
				}
			}
			return nullptr;
		}

		EResult Accept(const FData& Data = Rd())
		{
			return RoadSim::AcceptToBring(Road, Data, Economy, Selling().Setup, Id, TheirPlace, WindowHours, Events);
		}

		void To(EconomySim::FMinute Minute)
		{
			EconomySim::AdvanceTo(Economy, Selling().Setup, Minute, Events);
			RoadSim::AdvanceTo(Road, Rd(), Minute, RoadEvents);
		}

		EArrival Arrive(const FData& Data = Rd())
		{
			return ArriveAtTheirs(Road, Data, Economy, Selling().Setup, Seller, Id, Events);
		}

		EResult Call(const FData& Data = Rd())
		{
			return CallOffSale(Road, Data, Economy, Selling().Setup, Id, Events);
		}

		EconomySim::FMinute From() const { return FindDelivery(Road, Id)->From; }
		EconomySim::FMinute GiveUp() const { return FindDelivery(Road, Id)->Until + Rd().Rules.LateMinutes + 1; }

		bool Remembers(ETrustEvent What) const
		{
			return std::any_of(Events.begin(), Events.end(), [this, What](const EconomySim::FEvent& Event)
			{
				return Event.Type == EEventType::Remembered && Event.Customer == Customer && Event.TrustEvent == What;
			});
		}

		const EconomySim::FEvent* Of(EEventType Type) const
		{
			for (const EconomySim::FEvent& Event : Events)
			{
				if (Event.Type == Type && Event.OrderId == Id)
				{
					return &Event;
				}
			}
			return nullptr;
		}

		EconomySim::FBag GoodBag() const
		{
			EconomySim::FBag Bag;
			Bag.Grams = Selling().Setup.PackageSizes[static_cast<size_t>(Order()->Package)].Grams;
			return Bag;
		}
	};
}

SIM_TEST("a bring-it order is sold at their door: no knock, no 'I'm outside', cash in hand, on time")
{
	FRun Run;
	EXPECT_TRUE(Run.Accept() == EResult::Done, "accepted to bring");
	EXPECT_TRUE(Run.Order()->bBringIt && Run.Order()->Status == EOrderStatus::Accepted, "a bring-it order");
	EXPECT_TRUE(Run.From() == Run.Order()->VisitMinute, "the window opens at the time they named");
	Run.To(Run.From() + 30);
	EXPECT_TRUE(Run.Order() != nullptr && Run.Order()->Status == EOrderStatus::Accepted, "they wait at home");
	EXPECT_TRUE(Run.Arrive() == EArrival::OnTime, "on time");
	EXPECT_TRUE(Run.Order()->Status == EOrderStatus::AtDoor, "at their door");
	EXPECT_TRUE(Run.Remembers(ETrustEvent::OnTime) && !Run.Remembers(ETrustEvent::Late), "remembered as on time");
	const EconomySim::FCents Before = Run.Economy.Cash;
	EXPECT_TRUE(EconomySim::OfferBag(Run.Economy, Selling().Setup, Run.Id, Run.GoodBag(), Run.Events) != EconomySim::EOfferResult::NotAtDoor,
		"a bag can be offered");
	if (Run.Order() != nullptr)
	{
		EconomySim::AnswerHaggle(Run.Economy, Selling().Setup, Run.Id, EconomySim::EHaggleAnswer::MeetInMiddle, Run.Events);
	}
	const EconomySim::FEvent* Sale = Run.Of(EEventType::SaleCompleted);
	EXPECT_TRUE(Sale != nullptr && Sale->bAway, "sold, away from home");
	EXPECT_TRUE(Run.Economy.Cash > Before, "the cash goes in the jar, as at your own door");
	EXPECT_TRUE(Run.Of(EEventType::VisitorArrived) == nullptr && Run.Of(EEventType::WaitingAtDoor) == nullptr, "nobody knocked or waited outside");
}

SIM_TEST("too early changes nothing, and arriving up to an hour after the window is late")
{
	FRun Run;
	Run.Accept();
	Run.To(Run.From() - Rd().Rules.EarlyMinutes - 1);
	const size_t Before = Run.Events.size();
	EXPECT_TRUE(Run.Arrive() == EArrival::TooEarly, "too early");
	EXPECT_TRUE(Run.Order()->Status == EOrderStatus::Accepted && Run.Events.size() == Before, "and nothing changed");
	Run.To(Run.GiveUp() - 1);
	EXPECT_TRUE(Run.Arrive() == EArrival::Late, "late, on the last minute they wait");
	EXPECT_TRUE(Run.Order()->Status == EOrderStatus::AtDoor, "still a sale to make");
	EXPECT_TRUE(Run.Remembers(ETrustEvent::Late) && !Run.Remembers(ETrustEvent::OnTime), "remembered as late");
}

SIM_TEST("an early arrival inside the grace is on time")
{
	FRun Run;
	Run.Accept();
	Run.To(Run.From() - Rd().Rules.EarlyMinutes);
	EXPECT_TRUE(Run.Arrive() == EArrival::OnTime, "half an hour early is fine");
}

SIM_TEST("the economy and the road give up on the same minute, and they remember a missed meeting")
{
	FRun Run;
	Run.Accept();
	const EconomySim::FMinute GiveUp = Run.GiveUp();
	Run.To(GiveUp - 1);
	EXPECT_TRUE(Run.Order() != nullptr && FindDelivery(Run.Road, Run.Id)->State == EDelivery::Waiting, "both still waiting");
	const int Lost = Run.Economy.Today.CustomersLost;
	Run.To(GiveUp);
	EXPECT_TRUE(Run.Order() == nullptr && FindDelivery(Run.Road, Run.Id)->State == EDelivery::Missed, "both gave up");
	EXPECT_TRUE(Run.Remembers(ETrustEvent::MissedMeeting), "a missed meeting");
	const EconomySim::FEvent* Left = Run.Of(EEventType::VisitorLeft);
	EXPECT_TRUE(Left != nullptr && Left->bAway && Left->Line == EconomySim::ELine::None, "no line about knocking at your door");
	EXPECT_TRUE(Run.Economy.Today.CustomersLost == Lost + 1 || EconomySim::DayOf(GiveUp) != EconomySim::DayOf(GiveUp - 1), "a lost customer");
	EXPECT_TRUE(Run.Arrive() == EArrival::NotExpected, "turning up after that is nothing");
}

SIM_TEST("calling off before the window costs the sale and no memory; after it opens, a missed meeting")
{
	FRun Early;
	Early.Accept();
	Early.To(Early.From() - 1);
	Early.Events.clear();
	EXPECT_TRUE(Early.Call() == EResult::Done, "called off early");
	EXPECT_TRUE(Early.Order() == nullptr && FindDelivery(Early.Road, Early.Id)->State == EDelivery::CalledOff, "both dropped it");
	EXPECT_TRUE(!Early.Remembers(ETrustEvent::MissedMeeting), "nothing to remember");
	EXPECT_TRUE(Early.Of(EEventType::OrderDeclined) != nullptr && Early.Of(EEventType::OrderDeclined)->bAway, "the sale is off");

	FRun Late;
	Late.Accept();
	Late.To(Late.From());
	EXPECT_TRUE(Late.Call() == EResult::Done, "called off with them waiting");
	EXPECT_TRUE(Late.Order() == nullptr && Late.Remembers(ETrustEvent::MissedMeeting), "a missed meeting");
	EXPECT_TRUE(Late.Call() == EResult::NoSuchOrder, "only once");
}

SIM_TEST("a delivery is never in your hallway and never a visit or sale at home")
{
	static const SimTest::FHallwayData Hallway = SimTest::LoadHallwayData(Root() + "/Data", "Stage3");
	FRun Run;
	Run.Accept();
	Run.To(Run.From());
	const auto Callers = [&Run]()
	{
		const auto List = HallwaySim::CallersFromOrders(Hallway.Setup, Run.Economy, Selling().Setup, 24 * 60);
		return std::count_if(List.begin(), List.end(), [&Run](const HallwaySim::FCaller& Caller) { return Caller.Id == Run.Id; });
	};
	EXPECT_TRUE(Callers() == 0, "not on the way to you");
	Run.Arrive();
	EXPECT_TRUE(Callers() == 0, "not at your door either");
	EconomySim::SendAway(Run.Economy, Selling().Setup, Run.Id, Run.Events);
	// Heat is fed from VisitorArrived, and from SaleCompleted that isn't bAway.
	for (const EconomySim::FEvent& Event : Run.Events)
	{
		EXPECT_TRUE(Event.OrderId != Run.Id || (Event.Type != EEventType::VisitorArrived && (Event.Type == EEventType::Remembered || Event.bAway)),
			"every event of the order says it happened away");
	}
}

SIM_TEST("a delivery saved half way loads and finishes the same")
{
	FRun Run;
	Run.Accept();
	Run.To(Run.From());
	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Run.Economy, Selling().Setup);
	SaveSim::FRoadNames Names;
	for (const EconomySim::FCustomer& Customer : Selling().Setup.Customers)
	{
		Names.Customers.push_back(Customer.Name);
	}
	const SaveSim::FSection SavedRoad = SaveSim::WriteRoad(Run.Road, Names);

	FRun Loaded;
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, Selling().Setup, Loaded.Economy, Notes, Problem),
		"the economy loads: " + Problem);
	EXPECT_TRUE(SaveSim::ReadRoad(SavedRoad, Names, Loaded.Road, Problem), "the road loads: " + Problem);
	Loaded.Id = Run.Id;
	EXPECT_TRUE(Loaded.Order() != nullptr && Loaded.Order()->bBringIt && Loaded.Order()->LeaveMinute == Run.Order()->LeaveMinute,
		"still a bring-it order with the same deadline");
	EXPECT_TRUE(Loaded.Arrive() == EArrival::OnTime, "and it can be delivered");
}

SIM_TEST("an order that ends for another reason takes its delivery off the road")
{
	FRun Run;
	Run.Accept();
	EXPECT_TRUE(CallOffDropped(Run.Road, Rd(), Run.Economy) == 0, "an open order stays");
	Run.Economy.Orders.clear(); // they stopped texting, or got sick
	EXPECT_TRUE(CallOffDropped(Run.Road, Rd(), Run.Economy) == 1 && FindDelivery(Run.Road, Run.Id)->State == EDelivery::CalledOff,
		"the delivery goes too");

	FRun Lagging;
	Lagging.Accept();
	EconomySim::AdvanceTo(Lagging.Economy, Selling().Setup, Lagging.GiveUp(), Lagging.Events); // the road not yet
	EXPECT_TRUE(CallOffDropped(Lagging.Road, Rd(), Lagging.Economy) == 0, "a deadline is the road's to report");
}

SIM_TEST("with the road switched off every delivery call changes nothing")
{
	FData Off = Rd();
	Off.Rules.bEnabled = false;
	FRun Run;
	const auto Snapshot = [&Run]()
	{
		const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Run.Economy, Selling().Setup);
		std::vector<std::uint8_t> Bytes = Saved.Orders.Payload;
		Bytes.insert(Bytes.end(), Saved.Money.Payload.begin(), Saved.Money.Payload.end());
		return Bytes;
	};
	const auto Before = Snapshot();
	EXPECT_TRUE(Run.Accept(Off) == EResult::Off, "accept is off");
	EXPECT_TRUE(Run.Arrive(Off) == EArrival::NotExpected, "arrive is off");
	EXPECT_TRUE(Run.Call(Off) == EResult::Off, "call off is off");
	EXPECT_TRUE(CallOffDropped(Run.Road, Off, Run.Economy) == 0, "clean-up is off");
	EXPECT_TRUE(Snapshot() == Before && Run.Events.empty() && WaitingCount(Run.Road) == 0, "nothing changed");
}
