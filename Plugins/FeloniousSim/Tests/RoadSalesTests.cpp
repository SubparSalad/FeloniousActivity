// "Bring it" orders (docs/design/vehicles.md, "The run"): the selling model and the road
// model joined by Road/RoadSales.h, on the real data tables.

#include "DoorWatch.h"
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
#include <utility>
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

		const EconomySim::FMemory* Memory(ETrustEvent What) const
		{
			for (const EconomySim::FMemory& Memory : Economy.Regulars[static_cast<size_t>(Customer)].Memories)
			{
				if (Memory.Event == What)
				{
					return &Memory;
				}
			}
			return nullptr;
		}

		EconomySim::FOrder& Change()
		{
			return *std::find_if(Economy.Orders.begin(), Economy.Orders.end(), [this](const EconomySim::FOrder& Open) { return Open.Id == Id; });
		}

		EResult CanSell(int Player = Seller, const FData& Data = Rd()) const
		{
			return CanSellAtTheirs(Road, Data, Economy, Player, Id);
		}

		// Saves both and loads them into a run that knows nothing yet.
		void Reload(bool bWithRoad = true)
		{
			SaveSim::FRoadNames Names;
			for (const EconomySim::FCustomer& Customer : Selling().Setup.Customers)
			{
				Names.Customers.push_back(Customer.Name);
			}
			const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, Selling().Setup);
			const SaveSim::FSection SavedRoad = SaveSim::WriteRoad(Road, Names);
			const EconomySim::FMinute Minute = Road.Minute;
			std::vector<std::string> Notes;
			std::string Problem;
			EconomySim::FEvents Ignored;
			Economy = EconomySim::NewEconomy(Selling().Setup, EconomySim::StartOfDay(1) + Selling().Setup.Rules.WakeUpHour * 60, 99, Ignored);
			Road = NewRoad(Rd(), 99, Minute);
			EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, Selling().Setup, Economy, Notes, Problem), "the economy loads: " + Problem);
			EXPECT_TRUE(!bWithRoad || SaveSim::ReadRoad(SavedRoad, Names, Road, Problem), "the road loads: " + Problem);
			AfterLoading(Road, Rd(), Economy);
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
	EXPECT_TRUE(Run.Remembers(ETrustEvent::OnTime) && !Run.Remembers(ETrustEvent::BroughtLate), "remembered as on time");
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
	EXPECT_TRUE(Run.Remembers(ETrustEvent::BroughtLate) && !Run.Remembers(ETrustEvent::OnTime), "remembered as late");
	const EconomySim::FMemory* Memory = Run.Memory(ETrustEvent::BroughtLate);
	EXPECT_TRUE(Memory != nullptr && Memory->Detail == static_cast<float>(Rd().Rules.LateMinutes), "by the minutes since their window closed, not since it opened");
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
	EXPECT_TRUE(Run.Remembers(ETrustEvent::NeverBrought), "a missed meeting");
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
	EXPECT_TRUE(!Early.Remembers(ETrustEvent::NeverBrought), "nothing to remember");
	EXPECT_TRUE(Early.Of(EEventType::OrderDeclined) != nullptr && Early.Of(EEventType::OrderDeclined)->bAway, "the sale is off");

	FRun Late;
	Late.Accept();
	Late.To(Late.From());
	EXPECT_TRUE(Late.Call() == EResult::Done, "called off with them waiting");
	EXPECT_TRUE(Late.Order() == nullptr && Late.Remembers(ETrustEvent::NeverBrought), "a missed meeting");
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

SIM_TEST("you can only sell on a bring-it order at their door, and never while an officer has you")
{
	FRun Run;
	EXPECT_TRUE(Run.CanSell() == EResult::NoSuchOrder, "a text isn't a bring-it order yet");
	Run.Accept();
	EXPECT_TRUE(Run.CanSell() == EResult::NotNow, "on the way isn't there");
	Run.To(Run.From());
	EXPECT_TRUE(Run.CanSell() == EResult::NotNow, "their window opening doesn't put you at their door");
	Run.Arrive();
	EXPECT_TRUE(Run.CanSell() == EResult::Done, "at their door");
	EXPECT_TRUE(Run.CanSell(-1) == EResult::NotNow && Run.CanSell(MaxPlayers) == EResult::NotNow, "only for a player who exists");
	Run.Road.Travelers[Seller].Stop.Step = EStep::Window;
	EXPECT_TRUE(Run.CanSell() == EResult::NotNow, "not with an officer at the window");
	EXPECT_TRUE(Run.CanSell(Seller + 1) == EResult::Done, "a friend who isn't stopped can");
	Run.Road.Travelers[Seller].Stop = FStop{};
	FData Off = Rd();
	Off.Rules.bEnabled = false;
	EXPECT_TRUE(Run.CanSell(Seller, Off) == EResult::Off, "off with the road");
	EconomySim::FEvents Sold;
	const EconomySim::EOfferResult Looked = EconomySim::OfferBag(Run.Economy, Selling().Setup, Run.Id, Run.GoodBag(), Sold);
	EXPECT_TRUE(!Sold.empty(), "they look at the bag: " + std::to_string(static_cast<int>(Looked)));
	EXPECT_TRUE(Run.CanSell() == (Run.Order() != nullptr ? EResult::Done : EResult::NoSuchOrder), "still there to haggle, or sold");
}

SIM_TEST("leaving their door without selling is remembered as that, and nothing they remember of a delivery is a line about your door")
{
	FRun Run;
	Run.Accept();
	Run.To(Run.From());
	Run.Arrive();
	EXPECT_TRUE(EconomySim::SendAway(Run.Economy, Selling().Setup, Run.Id, Run.Events), "you go without selling");
	EXPECT_TRUE(Run.Remembers(ETrustEvent::LeftTheirDoor) && !Run.Remembers(ETrustEvent::SentAway), "they weren't sent away: you left");
	for (const ETrustEvent What : { ETrustEvent::BroughtLate, ETrustEvent::NeverBrought, ETrustEvent::LeftTheirDoor })
	{
		const EconomySim::FTrustEventRule& Rule = Selling().Setup.Trust.Rule(What);
		EXPECT_TRUE(Rule.bLoaded && (Rule.OrderLine.empty() || Rule.OrderLine == "None") && (Rule.DoorLine.empty() || Rule.DoorLine == "None"),
			std::string(EconomySim::TrustEventName(What)) + " has a row and no line yet");
	}
	for (const auto& [Away, Home] : { std::pair{ ETrustEvent::BroughtLate, ETrustEvent::Late }, std::pair{ ETrustEvent::NeverBrought, ETrustEvent::MissedMeeting },
		std::pair{ ETrustEvent::LeftTheirDoor, ETrustEvent::SentAway } })
	{
		EXPECT_TRUE(Selling().Setup.Trust.Rule(Away).TrustChange == Selling().Setup.Trust.Rule(Home).TrustChange, "and it costs the same trust as at yours");
	}
}

SIM_TEST("saying you'll bring it on credit and then calling it off is still a no to credit")
{
	FRun Run;
	Run.Change().bOnCredit = true;
	Run.Accept();
	Run.Events.clear();
	EXPECT_TRUE(Run.Call() == EResult::Done, "called off before their window");
	EXPECT_TRUE(Run.Remembers(ETrustEvent::RefusedCredit), "they asked for credit and got nothing");
	FRun Paying;
	Paying.Accept();
	Paying.Events.clear();
	Paying.Call();
	EXPECT_TRUE(!Paying.Remembers(ETrustEvent::RefusedCredit), "somebody who was going to pay never asked");
}

SIM_TEST("what they pay back at their own door happened there too")
{
	FRun Run;
	Run.Accept();
	Run.To(Run.From());
	Run.Arrive();
	Run.Economy.Regulars[static_cast<size_t>(Run.Customer)].Owed = 500;
	Run.Economy.Regulars[static_cast<size_t>(Run.Customer)].bHasBought = true;
	Run.Economy.Customers[static_cast<size_t>(Run.Customer)].BudgetLeft = 1000000;
	Run.Events.clear();
	EconomySim::OfferBag(Run.Economy, Selling().Setup, Run.Id, Run.GoodBag(), Run.Events);
	if (Run.Order() != nullptr)
	{
		EconomySim::AnswerHaggle(Run.Economy, Selling().Setup, Run.Id, EconomySim::EHaggleAnswer::MeetInMiddle, Run.Events);
	}
	const bool bRepaid = std::any_of(Run.Events.begin(), Run.Events.end(), [](const EconomySim::FEvent& Event) { return Event.Type == EEventType::CreditRepaid; });
	EXPECT_TRUE(bRepaid, "they pay what they owe");
	EXPECT_TRUE(std::all_of(Run.Events.begin(), Run.Events.end(), [](const EconomySim::FEvent& Event) { return Event.bAway || Event.Type == EEventType::Remembered; }),
		"and none of it was seen in your hallway");
}

SIM_TEST("a bring-it order whose delivery didn't load comes to your door, and one that did gives up when the road does")
{
	FRun Lost;
	Lost.Accept();
	Lost.Reload(false);
	EXPECT_TRUE(Lost.Order() != nullptr && !Lost.Order()->bBringIt, "nobody waits at home for a delivery that doesn't exist");
	const EconomySim::FMinute Visit = Lost.Order()->VisitMinute;
	Lost.To(Visit);
	EXPECT_TRUE(Lost.Order() != nullptr && Lost.Order()->Status == EOrderStatus::AtDoor, "they come to you at the time they named");

	FRun Moved;
	Moved.Accept();
	Moved.Change().LeaveMinute += 1000;
	Moved.Reload();
	EXPECT_TRUE(Moved.Order()->bBringIt && Moved.Order()->LeaveMinute == Moved.GiveUp(), "both give up on the same minute again");
}

SIM_TEST("somebody you brought it to is never at your own door, unless the road is switched off while you're at theirs")
{
	FRun Run;
	Run.Accept();
	Run.To(Run.From());
	Run.Arrive();
	const auto AtMine = [&Run] { return SimTest::EventTexts(EconomySim::VisitorsAtDoor(Run.Economy, Selling().Setup)); };
	EXPECT_TRUE(EconomySim::VisitorsAtDoor(Run.Economy, Selling().Setup).empty(), "they're at home, so nobody stands in your hallway:\n      " + AtMine());
	Run.Reload();
	EXPECT_TRUE(EconomySim::VisitorsAtDoor(Run.Economy, Selling().Setup).empty(), "nor after loading:\n      " + AtMine());
	EXPECT_TRUE(Run.CanSell() == EResult::Done, "and you can still sell there");
	Run.Reload(false);
	EXPECT_TRUE(Run.CanSell() == EResult::Done, "you're at their door, so losing the delivery loses nothing");

	FData Off = Rd();
	Off.Rules.bEnabled = false;
	AfterLoading(Run.Road, Off, Run.Economy);
	EXPECT_TRUE(!Run.Order()->bBringIt && EconomySim::VisitorsAtDoor(Run.Economy, Selling().Setup).size() == 1, "with no road there's only your own door");
	EconomySim::FEvents Sold;
	EXPECT_TRUE(EconomySim::OfferBag(Run.Economy, Selling().Setup, Run.Id, Run.GoodBag(), Sold) != EconomySim::EOfferResult::NotAtDoor && !Sold.empty(), "where the sale can go on");
}

SIM_TEST("the price at their door is the one from when you said you'd bring it, as at your own")
{
	FRun Run;
	EXPECT_TRUE(Run.Order()->AskPrice == 0, "a text you haven't answered has no price yet");
	Run.Accept();
	const EconomySim::FCents Asked = Run.Order()->AskPrice;
	EXPECT_TRUE(Asked == EconomySim::BagPrice(Run.Economy.PricePerGram, Run.GoodBag().Grams) && Asked > 0, "your yes agrees a price: " + std::to_string(Asked));
	const EconomySim::FCents Before = Run.Economy.PricePerGram;
	EXPECT_TRUE(EconomySim::SetPricePerGram(Run.Economy, Selling().Setup, Before / 2) < Before, "a new price on the phone");
	Run.Reload();
	Run.To(Run.From());
	Run.Arrive();
	EXPECT_TRUE(Run.Order()->AskPrice == Asked, "the new price waits for the next yes, on the way and at their door");
	EconomySim::FEvents Sold;
	EconomySim::OfferBag(Run.Economy, Selling().Setup, Run.Id, Run.GoodBag(), Sold);
	const auto Sale = std::find_if(Sold.begin(), Sold.end(), [](const EconomySim::FEvent& Event) { return Event.Type == EEventType::SaleCompleted; });
	EXPECT_TRUE(Sale == Sold.end() || Sale->Amount == Asked, "and they pay the one they were told");
}

SIM_TEST("a text you haven't answered never loads as one you said you'd bring")
{
	FRun Run;
	Run.Change().bBringIt = true;
	Run.Reload();
	EXPECT_TRUE(Run.Order() != nullptr && !Run.Order()->bBringIt, "it is still just a text");
	EXPECT_TRUE(Run.Accept() == EResult::Done && Run.Order()->bBringIt, "and you can still say you'll bring it");
}

SIM_TEST("a delivery left behind by an order that isn't one you're bringing comes off the road, so you can say it again")
{
	FRun Run;
	EXPECT_TRUE(AddDelivery(Run.Road, Rd(), Run.Id, Run.Customer, TheirPlace, Run.Order()->VisitMinute, WindowHours) == EResult::Done, "a leftover");
	EXPECT_TRUE(Run.Accept() != EResult::Done, "it is in the way");
	EXPECT_TRUE(CallOffDropped(Run.Road, Rd(), Run.Economy) == 1, "one taken off");
	EXPECT_TRUE(Run.Accept() == EResult::Done && FindDelivery(Run.Road, Run.Id)->State == EDelivery::Waiting, "and now you can bring it");
	EXPECT_TRUE(CallOffDropped(Run.Road, Rd(), Run.Economy) == 0, "the real one stays");
}

SIM_TEST("random deliveries: saving and loading at any moment changes nothing that happens after")
{
	int Brought = 0;
	int Missed = 0;
	int Off = 0;
	for (std::uint64_t Seed = 1; Seed <= 60; ++Seed)
	{
		std::string Played[2];
		for (const bool bReloads : { false, true })
		{
			std::uint64_t Dice = Seed;
			const auto Below = [&Dice](int Most) { Dice = Dice * 6364136223846793005ull + 1442695040888963407ull; return static_cast<int>((Dice >> 33) % static_cast<std::uint64_t>(Most)); };
			FRun Run;
			Run.Accept();
			while (Run.Order() != nullptr && Run.Economy.Minute < EconomySim::StartOfDay(20))
			{
				Run.To(Run.Economy.Minute + 1 + Below(60));
				CallOffDropped(Run.Road, Rd(), Run.Economy);
				const int Do = Below(12);
				if (Do == 0)
				{
					Off += Run.Call() == EResult::Done ? 1 : 0;
				}
				else if (Do <= 3)
				{
					const EArrival How = Run.Arrive();
					Brought += How == EArrival::OnTime || How == EArrival::Late ? 1 : 0;
				}
				else if (Do <= 6 && Run.CanSell() == EResult::Done)
				{
					EconomySim::OfferBag(Run.Economy, Selling().Setup, Run.Id, Run.GoodBag(), Run.Events);
				}
				if (bReloads)
				{
					Run.Reload();
				}
			}
			Missed += Run.Remembers(ETrustEvent::NeverBrought) ? 1 : 0;
			Played[bReloads ? 1 : 0] = SimTest::EventTexts(Run.Events);
		}
		EXPECT_TRUE(Played[0] == Played[1], "seed " + std::to_string(Seed) + " played the same with a reload after every step");
	}
	EXPECT_TRUE(Brought > 0 && Missed > 0 && Off > 0, "some were brought, some missed and some called off");
}
