// Tests for offering less on a real order (EconomySim::OfferLess), from the text to the sale and
// the save. The rule by itself is tested in OfferLessTests.cpp, and random players offer less in
// FuzzSellTests.cpp and PhonePlays.h.
//
// Not every preset has the button, so these tests switch bCanOfferLess on.

#include "EconomyData.h"
#include "SaveCoverageLists.h"
#include "SaveFixtureMaker.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Economy/OfferLess.h"
#include "Phone/PhoneLog.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <vector>

using namespace EconomySim;
using SaveSim::FEconomySave;
using SaveSim::FFieldReader;
using SaveSim::FFieldWriter;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FEconomyData& Data(int Version)
	{
		static const SimTest::FEconomyData One = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne");
		static const SimTest::FEconomyData Three = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 3);
		return Version == 1 ? One : Three;
	}

	FSetup WithButton(int Version = 1)
	{
		FSetup Setup = Data(Version).Setup;
		Setup.Rules.bCanOfferLess = true;
		return Setup;
	}

	int Who(const char* Name)
	{
		return Data(1).CustomerIndex(Name);
	}

	int Size(const char* Name)
	{
		return Data(1).PackageIndex(Name);
	}

	// Day 4, a bit after 1 p.m., with one order: they texted 20 minutes ago for their usual, and knock at 7 p.m.
	constexpr int OrderId = 5;
	constexpr FMinute Noon = 3 * MinutesPerDay + 13 * MinutesPerHour;
	constexpr FMinute Knock = 3 * MinutesPerDay + 19 * MinutesPerHour;

	FEconomy Texted(const FSetup& Setup, const char* Customer)
	{
		FEvents Ignored;
		FEconomy Economy = NewEconomy(Setup, Noon, 7, Ignored);
		Economy.Orders.clear();
		FOrder Order;
		Order.Id = OrderId;
		Order.Customer = Who(Customer);
		Order.Package = Setup.Customers[static_cast<size_t>(Order.Customer)].UsualOrder;
		Order.Status = EOrderStatus::Texted;
		Order.TextMinute = Noon - 20;
		Order.VisitMinute = Knock;
		Economy.Orders.push_back(Order);
		Economy.NextOrderId = OrderId + 1;
		FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
		State.bHasTexted = true;
		State.Urge = 1.0;
		return Economy;
	}

	// A start of the answers' own stream whose next roll gives this answer to an offer of the smaller size.
	std::uint64_t StreamFor(const FSetup& Setup, const char* Customer, int Smaller, ELine Answer)
	{
		for (std::uint64_t Seed = 1; Seed < 1000; ++Seed)
		{
			FEconomy Economy = Texted(Setup, Customer);
			Economy.OffersRandomState = Seed;
			FEvents Events;
			OfferLess(Economy, Setup, OrderId, Smaller, Setup.PackageSizes[static_cast<size_t>(Smaller)].Grams, 0, Events);
			if (!Events.empty() && Events.back().Line == Answer)
			{
				return Seed;
			}
		}
		EXPECT_TRUE(false, "some roll gives that answer");
		return 0;
	}

	std::vector<const FEvent*> Of(const FEvents& Events, EEventType Type)
	{
		std::vector<const FEvent*> Found;
		for (const FEvent& Event : Events)
		{
			if (Event.Type == Type)
			{
				Found.push_back(&Event);
			}
		}
		return Found;
	}

	bool Load(const FEconomySave& Saved, const FSetup& Setup, FEconomy& Out, std::vector<std::string>& Notes, std::string& Problem)
	{
		FEvents Ignored;
		Out = NewEconomy(Setup, 0, 7, Ignored); // the seed of Texted: version one doesn't save the regulars' own stream, which it never uses
		return SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, Saved.bHasRegulars ? &Saved.Regulars : nullptr, Setup, Out, Notes, Problem);
	}

	FEconomy Reload(const FEconomy& Economy, const FSetup& Setup)
	{
		FEconomy Out;
		std::vector<std::string> Notes;
		std::string Problem;
		EXPECT_TRUE(Load(SaveSim::WriteEconomy(Economy, Setup), Setup, Out, Notes, Problem) && Notes.empty(), "it loads: " + Problem + (Notes.empty() ? "" : Notes[0]));
		return Out;
	}
}

SIM_TEST("offering less, a yes: the order is the smaller bag at the price you said, they knock when they said, and they want the rest sooner")
{
	const FSetup Setup = WithButton();
	FEconomy Economy = Texted(Setup, "Lenny");
	SetPricePerGram(Economy, Setup, 900);
	Economy.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), ELine::OfferTakes);
	const std::uint64_t Dice = Economy.RandomState;

	FEvents Events;
	EXPECT_TRUE(OfferLess(Economy, Setup, OrderId, Size("Eighth"), 5.f, 12, Events), "5 grams can't fill a quarter, so an eighth can be offered");
	EXPECT_TRUE(Events.size() == 1 && Events[0].Type == EEventType::OfferedLess && Events[0].Package == Size("Eighth") && Events[0].AskedPackage == Size("Quarter")
		&& Events[0].Amount == 3200 && Events[0].Line == ELine::None, "the phone hears the offer, with half of the quarter's $63 to the whole dollar");
	EXPECT_TRUE(Economy.Orders[0].Status == EOrderStatus::Offered && Economy.Orders[0].Package == Size("Quarter") && Economy.Orders[0].AskPrice == 0, "they're thinking");
	EXPECT_TRUE(!OfferLess(Economy, Setup, OrderId, Size("Gram"), 5.f, 12, Events) && !AnswerOrder(Economy, Setup, OrderId, true, Events)
		&& !AnswerOrder(Economy, Setup, OrderId, false, Events) && Events.size() == 1, "one offer an order, and no other answer while they think");

	SetPricePerGram(Economy, Setup, 1200); // too late for this order
	AdvanceTo(Economy, Setup, Noon + 11, Events);
	EXPECT_TRUE(Events.size() == 1 && Economy.Orders[0].Status == EOrderStatus::Offered, "Lenny takes 12 minutes to write back");
	AdvanceTo(Economy, Setup, Noon + 12, Events);
	EXPECT_TRUE(Events.size() == 2 && Events[1].Type == EEventType::OfferAnswered && Events[1].Line == ELine::OfferTakes && Events[1].Minute == Noon + 12
		&& Events[1].Package == Size("Eighth") && Events[1].AskedPackage == Size("Quarter") && Events[1].Amount == 3200, "that'll do");
	EXPECT_TRUE(Economy.Orders[0].Status == EOrderStatus::Accepted && Economy.Orders[0].Package == Size("Eighth") && Economy.Orders[0].AskPrice == 3200
		&& Economy.Orders[0].VisitMinute == Knock, "the order is an eighth for $32, at the time they first said");
	EXPECT_TRUE(Economy.RandomState == Dice, "the answer doesn't touch the dice of the rest of the game");

	AdvanceTo(Economy, Setup, Knock, Events);
	const size_t Lenny = static_cast<size_t>(Who("Lenny"));
	const double Want = Economy.Customers[Lenny].Urge;
	FBag Bag;
	Bag.Grams = 3.5f;
	EXPECT_TRUE(OfferBag(Economy, Setup, OrderId, Bag, Events) == EOfferResult::Sold && Events.back().Amount == 3200 && Events.back().BagLine == ELine::None,
		"an eighth is the right bag now, at the price from the text");
	EXPECT_NEAR(Economy.Customers[Lenny].Urge, Want - 0.5, 1e-9, "half of what they asked for fills half of what they want");
}

SIM_TEST("offering less, a no: the order is off exactly as if you had declined it")
{
	const FSetup Setup = WithButton();
	FEconomy Offered = Texted(Setup, "Nadia");
	FEconomy Declined = Offered;
	Offered.OffersRandomState = StreamFor(Setup, "Nadia", Size("Gram"), ELine::OfferWaits);
	FEvents Events;
	EXPECT_TRUE(OfferLess(Offered, Setup, OrderId, Size("Gram"), 1.f, 2, Events), "a gram can be offered");
	AdvanceTo(Offered, Setup, Noon + 2, Events);
	EXPECT_TRUE(Events.back().Type == EEventType::OfferAnswered && Events.back().Line == ELine::OfferWaits && Offered.Orders.empty(), "she'd rather wait");
	FEvents Other;
	AdvanceTo(Declined, Setup, Noon + 2, Other);
	AnswerOrder(Declined, Setup, OrderId, false, Other);
	Offered.OffersRandomState = 0; // the one thing that moved
	const std::string Different = SimTest::Difference(Declined, Offered);
	EXPECT_TRUE(Different.empty(), "everything else is as after a decline: " + Different);
}

SIM_TEST("offering less: only while the switch is on, the text is waiting and you are short, and only a size you can fill")
{
	const FSetup Setup = WithButton();
	const FEconomy Start = Texted(Setup, "Lenny");
	const auto Refused = [&](const FSetup& With, const FEconomy& From, int Order, int Package, float Spare, const std::string& What)
	{
		FEconomy Economy = From;
		FEvents Events;
		EXPECT_TRUE(!OfferLess(Economy, With, Order, Package, Spare, 5, Events) && Events.empty() && SimTest::Difference(From, Economy).empty(), What + " is refused, and changes nothing");
	};
	Refused(Data(1).Setup, Start, OrderId, Size("Eighth"), 5.f, "an offer with the switch off");
	Refused(Setup, Start, OrderId, Size("Eighth"), 7.f, "an offer when you have the whole quarter");
	Refused(Setup, Start, OrderId, Size("Eighth"), 3.f, "a bag you can't fill");
	Refused(Setup, Start, OrderId, Size("Quarter"), 5.f, "the size they asked for");
	Refused(Setup, Start, OrderId, -1, 5.f, "no size");
	Refused(Setup, Start, OrderId, 99, 5.f, "a size that doesn't exist");
	Refused(Setup, Start, OrderId + 1, Size("Eighth"), 5.f, "an order that doesn't exist");
	Refused(Setup, Start, OrderId, Size("Eighth"), std::nanf(""), "broken grams");
	for (const EOrderStatus Status : { EOrderStatus::Planned, EOrderStatus::Offered, EOrderStatus::Accepted, EOrderStatus::AtDoor, EOrderStatus::Haggling, EOrderStatus::PushedByText })
	{
		FEconomy Other = Start;
		Other.Orders[0].Status = Status;
		Refused(Setup, Other, OrderId, Size("Eighth"), 5.f, "an order with status " + std::to_string(static_cast<int>(Status)));
	}
	FEconomy Over = Start;
	Over.bEvicted = true;
	Refused(Setup, Over, OrderId, Size("Eighth"), 5.f, "an offer after the run is over");
}

SIM_TEST("offering less: over 10,000 texts each customer says yes as often as the design's table says")
{
	const FSetup Setup = WithButton();
	const struct
	{
		const char* Name;
		const char* Smaller;
		double Chance;
	} Cases[] = { { "Lenny", "Eighth", 0.90 }, { "Lenny", "Gram", 0.257 }, { "Kai", "Gram", 0.429 }, { "Nadia", "Gram", 0.20 } };
	std::uint64_t Stream = 1;
	for (const auto& Case : Cases)
	{
		const FEconomy Start = Texted(Setup, Case.Name);
		const int Tries = 10'000;
		int Yes = 0;
		for (int Try = 0; Try < Tries; ++Try)
		{
			FEconomy Economy = Start;
			Economy.OffersRandomState = Stream;
			FEvents Events;
			OfferLess(Economy, Setup, OrderId, Size(Case.Smaller), Setup.PackageSizes[static_cast<size_t>(Size(Case.Smaller))].Grams, 0, Events);
			Yes += Events.size() == 2 && Events[1].Line == ELine::OfferTakes ? 1 : 0;
			Stream = Economy.OffersRandomState;
		}
		EXPECT_NEAR(static_cast<double>(Yes) / Tries, Case.Chance, 0.02, std::string(Case.Name) + " offered one " + Case.Smaller);
	}
}

SIM_TEST("offering less: no answer comes after the knock, and one that can't wait comes at once")
{
	const FSetup Setup = WithButton();
	for (const int Reply : { -5, 0, 1, 12, 30, 31, 500 })
	{
		FEconomy Economy = Texted(Setup, "Lenny");
		Economy.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), ELine::OfferTakes);
		FEvents Events;
		AdvanceTo(Economy, Setup, Knock - 30, Events);
		Events.clear();
		OfferLess(Economy, Setup, OrderId, Size("Eighth"), 5.f, Reply, Events);
		const bool bAtOnce = Reply <= 0 || Reply > 30;
		EXPECT_TRUE(static_cast<int>(Events.size()) == (bAtOnce ? 2 : 1), "a reply time of " + std::to_string(Reply) + " minutes, half an hour before the knock");
		AdvanceTo(Economy, Setup, Knock, Events);
		const auto Answers = Of(Events, EEventType::OfferAnswered);
		const auto Knocks = Of(Events, EEventType::VisitorArrived);
		EXPECT_TRUE(Answers.size() == 1 && Answers[0]->Minute == (bAtOnce ? Knock - 30 : Knock - 30 + Reply) && Knocks.size() == 1 && Knocks[0]->Minute == Knock
			&& Answers[0] < Knocks[0], "the answer, then the knock at the time they said");
	}
}

SIM_TEST("offering less to the very first customer: an answer after their early knock still leaves an hour to weigh the bag")
{
	FSetup Setup = WithButton();
	Setup.Rules.FirstVisitHoursAfterText = 2; // as the phone's preset has it
	FEvents Events;
	FEconomy Economy = NewEconomy(Setup, Setup.Rules.WakeUpHour * MinutesPerHour, 3, Events);
	const auto First = std::find_if(Economy.Orders.begin(), Economy.Orders.end(), [](const FOrder& Order) { return Order.Id == 1; });
	EXPECT_TRUE(First != Economy.Orders.end() && First->VisitMinute < Setup.Rules.VisitFirstHour * MinutesPerHour, "the first order knocks before the evening");
	const FMinute Early = First->VisitMinute;
	AdvanceTo(Economy, Setup, Early + 10, Events);
	const FOrder* Order = FindOrder(Economy, 1);
	EXPECT_TRUE(Order != nullptr && Order->Status == EOrderStatus::Texted, "nobody answered, and they still wait for an answer");
	Economy.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), ELine::OfferTakes);
	EXPECT_TRUE(OfferLess(Economy, Setup, 1, Size("Eighth"), 5.f, 12, Events) && Events.back().Line == ELine::OfferTakes, "the knock has gone, so they answer at once");
	Order = FindOrder(Economy, 1);
	EXPECT_TRUE(Order != nullptr && Order->VisitMinute >= Economy.Minute + MinutesPerHour && Order->VisitMinute < Economy.Minute + MinutesPerHour + 15
		&& Events.back().VisitMinute == Order->VisitMinute, "and come in an hour, as after a late yes");
}

SIM_TEST("offering less costs no trust, but a slow reply is still a slow reply")
{
	const FSetup Setup = WithButton(3);
	for (const bool bSlow : { false, true })
	{
		FEconomy Economy = Texted(Setup, "Lenny");
		FEvents Events;
		if (bSlow)
		{
			Economy.Orders[0].TextMinute = Economy.Minute - Setup.Trust.Rules.ReplyWithinMinutes - 1;
		}
		const double Trust = Economy.Regulars[0].Trust;
		OfferLess(Economy, Setup, OrderId, Size("Eighth"), 5.f, 0, Events);
		EXPECT_TRUE(Of(Events, EEventType::Remembered).size() == (bSlow ? 1u : 0u) && (Economy.Regulars[0].Trust < Trust) == bSlow,
			bSlow ? "a late offer counts as a slow reply" : "an offer in time costs nothing");
	}
}

SIM_TEST("offering less: the same price a gram is no news to a regular, whatever rounding to whole dollars does to it")
{
	const FSetup Setup = WithButton(3);
	const size_t Lenny = static_cast<size_t>(Who("Lenny"));
	for (const FCents PerGram : { 790, 850, 875, 900 })
	{
		FEconomy Economy = Texted(Setup, "Lenny");
		SetPricePerGram(Economy, Setup, PerGram);
		Economy.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), ELine::OfferTakes);
		FRegular& Regular = Economy.Regulars[Lenny];
		Regular.bHasBought = true;
		Regular.LastGrade = PlantSim::EGrade::Good;
		const double Before = static_cast<double>(BagPrice(PerGram, 7.f)) / 7.0; // what his whole quarter cost
		Regular.LastPaidPerGram = Before;
		FEvents Events;
		OfferLess(Economy, Setup, OrderId, Size("Eighth"), 5.f, 0, Events);
		AdvanceTo(Economy, Setup, Knock, Events);
		FBag Bag;
		Bag.Grams = 3.5f;
		OfferBag(Economy, Setup, OrderId, Bag, Events);
		const std::vector<const FEvent*> Remembered = Of(Events, EEventType::Remembered);
		EXPECT_TRUE(Of(Events, EEventType::SaleCompleted).size() == 1 && std::none_of(Remembered.begin(), Remembered.end(), [](const FEvent* Event)
			{ return Event->TrustEvent == ETrustEvent::PriceAboveUsual || Event->TrustEvent == ETrustEvent::PriceBelowUsual; }), "he sees no new price at " + std::to_string(PerGram));
		EXPECT_NEAR(Economy.Regulars[Lenny].LastPaidPerGram, Before, 1e-9, "and the next whole quarter is held against the last one");
	}
}

SIM_TEST("offering less to somebody who asked to pay later: they pay now if they can pay for the smaller bag")
{
	const FSetup Setup = WithButton(3);
	for (const FCents Budget : { 5000, 1000 })
	{
		FEconomy Economy = Texted(Setup, "Lenny");
		SetPricePerGram(Economy, Setup, 900);
		Economy.Orders[0].bOnCredit = true;
		Economy.Customers[static_cast<size_t>(Who("Lenny"))].BudgetLeft = Budget;
		Economy.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), ELine::OfferTakes);
		PhoneSim::FLog Log;
		PhoneSim::MatchOrders(Log, Economy, Setup);
		FEvents Events;
		OfferLess(Economy, Setup, OrderId, Size("Eighth"), 5.f, 12, Events);
		AdvanceTo(Economy, Setup, Noon + 12, Events);
		PhoneSim::Heard(Log, Events.back(), Setup, Economy.PricePerGram);
		const bool bLater = Budget < 3200;
		EXPECT_TRUE(Economy.Orders[0].Status == EOrderStatus::Accepted && Economy.Orders[0].bOnCredit == bLater && Log.Cards[0].bOnCredit == bLater,
			bLater ? "still on credit" : "cash, and the phone says so");
	}
}

SIM_TEST("offering less: with the switch on and nobody offering, a run plays event for event as with it off")
{
	const auto Play = [](FSetup Setup, std::uint64_t Seed)
	{
		Setup.Rules.StartingCash = 2000 * CentsPerDollar; // so the run outlasts the rent
		Setup.Rules.StartingPricePerGram = 800;
		FEvents Events;
		FEconomy Economy = NewEconomy(Setup, Setup.Rules.WakeUpHour * MinutesPerHour, Seed, Events);
		for (FMinute Minute = Economy.Minute; Minute < 21 * MinutesPerDay; Minute += 10)
		{
			AdvanceTo(Economy, Setup, Minute, Events);
			const std::vector<FOrder> Open = Economy.Orders;
			for (const FOrder& Order : Open)
			{
				AnswerOrder(Economy, Setup, Order.Id, true, Events);
				FBag Bag;
				Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
				OfferBag(Economy, Setup, Order.Id, Bag, Events);
			}
		}
		EXPECT_TRUE(Of(Events, EEventType::SaleCompleted).size() > 5, "the weeks had sales");
		return SaveSim::WriteEconomy(Economy, Setup);
	};
	for (const std::uint64_t Seed : { 1ull, 2ull, 3ull })
	{
		const FEconomySave Off = Play(Data(1).Setup, Seed);
		const FEconomySave On = Play(WithButton(), Seed);
		EXPECT_TRUE(Off.Money == On.Money && Off.Orders == On.Orders && Off.Bills == On.Bills, "seed " + std::to_string(Seed) + ": the same save, byte for byte");
		EXPECT_TRUE(!FFieldReader(On.Orders.Payload).Has(220), "and nothing at number 220");
	}
}

SIM_TEST("offering less, the save: quitting while they think gives the same answer, and what they took comes back")
{
	const FSetup Setup = WithButton();
	int Yes = 0;
	for (std::uint64_t Seed = 0; Seed < 60; ++Seed)
	{
		FEconomy Economy = Texted(Setup, "Kai");
		Economy.OffersRandomState = Seed; // 0: the first answer of the run starts the stream
		FEvents Events;
		OfferLess(Economy, Setup, OrderId, Size("Gram"), 2.f, 1, Events);
		FEconomy Loaded = Reload(Economy, Setup);
		EXPECT_TRUE(SimTest::Difference(Economy, Loaded).empty(), "thinking: " + SimTest::Difference(Economy, Loaded));
		Events.clear();
		FEvents After;
		AdvanceTo(Economy, Setup, Noon + 30, Events);
		AdvanceTo(Loaded, Setup, Noon + 30, After);
		EXPECT_TRUE(Events.size() == 1 && After.size() == 1 && Events[0].Line == After[0].Line && SimTest::Difference(Economy, Loaded).empty(), "the same answer after a load");
		Yes += Events[0].Line == ELine::OfferTakes ? 1 : 0;
		const FEconomy Again = Reload(Economy, Setup);
		EXPECT_TRUE(SimTest::Difference(Economy, Again).empty(), "answered: " + SimTest::Difference(Economy, Again));
	}
	EXPECT_TRUE(Yes > 10 && Yes < 50, "both answers were in there: " + std::to_string(Yes));
}

SIM_TEST("offering less, the save: an offer that can't be answered any more is taken back, and nothing damaged keeps them thinking for good")
{
	const FSetup Setup = WithButton();
	FEconomy Thinking = Texted(Setup, "Lenny");
	SetPricePerGram(Thinking, Setup, 900);
	FEvents Events;
	OfferLess(Thinking, Setup, OrderId, Size("Eighth"), 5.f, 12, Events);
	const FEconomySave Good = SaveSim::WriteEconomy(Thinking, Setup);
	FEconomy Out;
	std::vector<std::string> Notes;
	std::string Problem;

	// The tables no longer have the smaller size.
	FSetup Fewer = Setup;
	Fewer.PackageSizes[static_cast<size_t>(Size("Eighth"))].Name = "Renamed";
	EXPECT_TRUE(Load(Good, Fewer, Out, Notes, Problem) && !Notes.empty() && Out.Orders.size() == 1 && Out.Orders[0].Status == EOrderStatus::Texted
		&& Out.Orders[0].Offer.Asked == -1, "the order waits for your answer again, with a note: " + Problem);

	// Sizes that weigh something else now: a bag they took still sells, as an ordinary one.
	FEconomy Took = Thinking;
	Took.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), ELine::OfferTakes);
	AdvanceTo(Took, Setup, Knock, Events);
	FSetup Odd = Setup;
	Odd.PackageSizes[static_cast<size_t>(Size("Quarter"))].Grams = 2.f;
	Notes.clear();
	EXPECT_TRUE(Load(SaveSim::WriteEconomy(Took, Setup), Odd, Out, Notes, Problem) && Out.Orders.size() == 1 && Out.Orders[0].Offer.Asked == Size("Quarter"), "it loads: " + Problem);
	const double Want = Out.Customers[static_cast<size_t>(Who("Lenny"))].Urge;
	FBag Bag;
	Bag.Grams = 3.5f;
	EXPECT_TRUE(OfferBag(Out, Odd, OrderId, Bag, Events) == EOfferResult::Sold, "they buy it");
	EXPECT_NEAR(Out.Customers[static_cast<size_t>(Who("Lenny"))].Urge, std::max(0.0, Want - 1.0), 1e-9, "which fills a whole want");

	// Values by hand, in place of what the game writes.
	const auto ByHand = [&](EOrderStatus Status, FFieldWriter* Offer, bool bBringIt = false)
	{
		FFieldWriter Order;
		Order.WriteInt32(1, OrderId);
		Order.WriteString(2, "Lenny");
		Order.WriteString(3, "Quarter");
		Order.WriteInt32(4, static_cast<std::int32_t>(Status));
		Order.WriteInt64(6, Noon - 20);
		Order.WriteInt64(7, Knock);
		if (bBringIt)
		{
			Order.WriteBool(21, true);
		}
		if (Offer != nullptr)
		{
			Order.WriteObject(220, *Offer);
		}
		FFieldWriter Orders;
		Orders.WriteObject(2, Order);
		Orders.WriteInt32(3, OrderId + 1);
		Orders.WriteUInt64(4, 99);
		FEconomySave Saved = Good;
		Saved.Orders.Payload = Orders.Bytes();
		return Saved;
	};
	const auto Offer = [](const char* Asked, const char* Offered, FMinute Answer, FCents Price)
	{
		FFieldWriter Object;
		Object.WriteString(1, Asked);
		Object.WriteString(2, Offered);
		Object.WriteInt64(3, Answer);
		Object.WriteInt64(4, Price);
		return Object;
	};
	EXPECT_TRUE(Load(ByHand(EOrderStatus::Offered, nullptr), Setup, Out, Notes, Problem) && Out.Orders[0].Status == EOrderStatus::Texted, "thinking about nothing: " + Problem);
	FFieldWriter Other = Offer("Eighth", "Gram", Noon + 5, 900);
	EXPECT_TRUE(Load(ByHand(EOrderStatus::Offered, &Other), Setup, Out, Notes, Problem) && Out.Orders[0].Status == EOrderStatus::Texted, "an offer on another size than the order's: " + Problem);
	FFieldWriter Late = Offer("Quarter", "Eighth", Knock + 100 * MinutesPerDay, 3200);
	EXPECT_TRUE(Load(ByHand(EOrderStatus::Offered, &Late), Setup, Out, Notes, Problem) && Out.Orders[0].Offer.AnswerMinute == Knock, "an answer in a hundred days comes at the knock: " + Problem);
	Events.clear();
	AdvanceTo(Out, Setup, Knock, Events);
	EXPECT_TRUE(Of(Events, EEventType::OfferAnswered).size() == 1, "and does come");
	FFieldWriter Left = Offer("Quarter", "Eighth", Noon, 3200);
	EXPECT_TRUE(Load(ByHand(EOrderStatus::Accepted, &Left), Setup, Out, Notes, Problem) && Out.Orders[0].Offer.Asked == Size("Quarter") && Out.Orders[0].Offer.Offered == -1
		&& Out.Orders[0].Offer.Price == 0, "an order that isn't thinking keeps only what they first asked for: " + Problem);
	EXPECT_TRUE(Load(ByHand(EOrderStatus::Texted, &Left), Setup, Out, Notes, Problem) && AnswerOrder(Out, Setup, OrderId, true, Events) && Out.Orders[0].Offer.Asked == -1,
		"a plain yes is to the whole bag, whatever the save says of an offer: " + Problem);
	EXPECT_TRUE(Load(ByHand(EOrderStatus::Offered, &Left, true), Setup, Out, Notes, Problem) && Out.Orders[0].Status == EOrderStatus::Offered && !Out.Orders[0].bBringIt,
		"nobody thinks about a bag you said you'd bring: " + Problem);
	FFieldWriter Before = Offer("Quarter", "Eighth", -1, 3200);
	FFieldWriter Owed = Offer("Quarter", "Eighth", Noon, -1);
	for (FFieldWriter* const Wrong : { &Before, &Owed })
	{
		Problem.clear();
		EXPECT_TRUE(!Load(ByHand(EOrderStatus::Offered, Wrong), Setup, Out, Notes, Problem) && !Problem.empty(), "a minute or a price below 0 is refused, with a reason");
	}

	// And damage anywhere in the section.
	const std::string Wrong = SimTest::TryDamagedCopies(Good.Orders, 2000, [&](const SaveSim::FSection& Damaged) -> std::string
	{
		FEconomySave Copy = Good;
		Copy.Orders = Damaged;
		std::string Why;
		if (!Load(Copy, Setup, Out, Notes, Why))
		{
			return Why.empty() ? "it was refused without a reason" : "";
		}
		const FEconomySave Again = SaveSim::WriteEconomy(Out, Setup);
		FEconomy Back;
		return Load(Again, Setup, Back, Notes, Why) && SaveSim::WriteEconomy(Back, Setup).Orders == Again.Orders ? "" : "it loads as something that can't be saved and loaded again: " + Why;
	});
	EXPECT_TRUE(Wrong.empty(), Wrong);
}

SIM_TEST("offering less, the phone: the card keeps both sizes, and a load changes nothing on it")
{
	const FSetup Setup = WithButton();
	for (const ELine Answer : { ELine::OfferTakes, ELine::OfferWaits })
	{
		FEconomy Economy = Texted(Setup, "Lenny");
		SetPricePerGram(Economy, Setup, 900);
		Economy.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), Answer);
		PhoneSim::FLog Log;
		PhoneSim::MatchOrders(Log, Economy, Setup);
		const auto Matches = [&](const std::string& When)
		{
			PhoneSim::FLog Copy = Log;
			PhoneSim::MatchOrders(Copy, Economy, Setup);
			EXPECT_TRUE(SimTest::Difference(Log, Copy).empty(), When + ": matching the orders changes nothing: " + SimTest::Difference(Log, Copy));
			PhoneSim::FLog Back;
			std::string Problem;
			EXPECT_TRUE(SaveSim::ReadPhone(SaveSim::WritePhone(Log), Back, Problem) && SimTest::Difference(Log, Back).empty(), When + ": the phone comes back from its save: " + Problem);
		};
		FEvents Events;
		OfferLess(Economy, Setup, OrderId, Size("Eighth"), 5.f, 12, Events);
		PhoneSim::Heard(Log, Events.back(), Setup, Economy.PricePerGram);
		Matches("thinking");
		EXPECT_TRUE(Log.Cards.size() == 1 && Log.Cards[0].Package == "Quarter" && Log.Cards[0].AskedPackage.empty() && Log.Cards[0].Ended == PhoneSim::EEnding::Open, "still a quarter");
		AdvanceTo(Economy, Setup, Noon + 12, Events);
		PhoneSim::Heard(Log, Events.back(), Setup, Economy.PricePerGram);
		Matches("answered");
		const PhoneSim::FCard& Card = Log.Cards[0];
		if (Answer == ELine::OfferTakes)
		{
			EXPECT_TRUE(Card.Package == "Eighth" && Card.AskedPackage == "Quarter" && Card.Ended == PhoneSim::EEnding::Open && Card.VisitMinute == Knock, "an eighth instead of a quarter, still to come");
			FSetup Renamed = Setup;
			Renamed.PackageSizes[static_cast<size_t>(Size("Quarter"))].Name = "Renamed";
			FEconomy Later = Economy;
			Later.Orders[0].Offer.Asked = -1; // as it loads when the size they asked for has left the tables
			PhoneSim::FLog Copy = Log;
			PhoneSim::MatchOrders(Copy, Later, Renamed);
			EXPECT_TRUE(Copy.Cards.size() == 1 && Copy.Texts.size() == Log.Texts.size() && Copy.Cards[0].Package == "Eighth" && Copy.Cards[0].AskedPackage.empty(),
				"a size that has left the tables doesn't make a second text");
		}
		else
		{
			EXPECT_TRUE(Card.Package == "Quarter" && Card.AskedPackage.empty() && Card.Ended == PhoneSim::EEnding::TheyWait && Card.Price == 6300, "off: they wait for the whole quarter, $63 today");
		}
	}
}

SIM_TEST("offering less, the save: the run in OfferLessVersion1 loads with the values it was made with")
{
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/OfferLessVersion1/";
	FSetup Setup = SimTest::LoadEconomyData(RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/EconomyVersion1", "VersionOne").Setup; // that day's tables, so a later row moves nothing
	Setup.Rules.bCanOfferLess = true;
	SimTest::MakeFrozenSave(Folder, [&] // only with SAVE_FIXTURE=add and no file there yet
	{
		// Lenny took an eighth instead of a quarter, and Kai still thinks about a gram.
		FEconomy Economy = Texted(Setup, "Lenny");
		Economy.OffersRandomState = StreamFor(Setup, "Lenny", Size("Eighth"), ELine::OfferTakes);
		PhoneSim::FLog Log;
		PhoneSim::MatchOrders(Log, Economy, Setup);
		FEvents Events;
		OfferLess(Economy, Setup, OrderId, Size("Eighth"), 5.f, 0, Events);
		FOrder Second = Texted(Setup, "Kai").Orders[0];
		Second.Id = OrderId + 1;
		Second.VisitMinute = Knock + 60;
		Economy.Orders.push_back(Second);
		Economy.NextOrderId = OrderId + 2;
		OfferLess(Economy, Setup, Second.Id, Size("Gram"), 2.f, 9, Events);
		for (const FEvent& Event : Events)
		{
			PhoneSim::Heard(Log, Event, Setup, Economy.PricePerGram);
		}
		PhoneSim::MatchOrders(Log, Economy, Setup);
		const FEconomySave Saved = SaveSim::WriteEconomy(Economy, Setup);
		SaveSim::FSections Sections;
		Sections[{ SaveSim::Section::Money, "" }] = Saved.Money;
		Sections[{ SaveSim::Section::Orders, "" }] = Saved.Orders;
		Sections[{ SaveSim::Section::Bills, "" }] = Saved.Bills;
		Sections[{ SaveSim::Section::Phone, "" }] = SaveSim::WritePhone(Log);
		return Sections;
	});

	SimTest::FMemoryStorage Disk;
	bool bFound = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bFound);
	SaveSim::FLoadReport Report;
	const SaveSim::FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(bFound && Report.bLoaded && Report.Problem.empty() && Report.Notes.empty() && Loaded.size() == 4, "it loads cleanly: " + Report.Problem);
	if (Loaded.size() != 4)
	{
		return;
	}
	FEconomySave Saved;
	Saved.Money = Loaded.at({ SaveSim::Section::Money, "" });
	Saved.Orders = Loaded.at({ SaveSim::Section::Orders, "" });
	Saved.Bills = Loaded.at({ SaveSim::Section::Bills, "" });
	FEconomy Economy;
	PhoneSim::FLog Log;
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(Load(Saved, Setup, Economy, Notes, Problem) && Notes.empty() && SaveSim::ReadPhone(Loaded.at({ SaveSim::Section::Phone, "" }), Log, Problem), "both sides load: " + Problem);
	EXPECT_TRUE(Economy.Orders.size() == 2 && Economy.Orders[0].Status == EOrderStatus::Accepted && Economy.Orders[0].Package == Size("Eighth")
		&& Economy.Orders[0].Offer.Asked == Size("Quarter") && Economy.Orders[1].Status == EOrderStatus::Offered && Economy.Orders[1].Offer.Offered == Size("Gram")
		&& Economy.Orders[1].Offer.AnswerMinute == Noon + 9 && Economy.OffersRandomState != 0, "Lenny took an eighth, and Kai is thinking about a gram");
	EXPECT_TRUE(Log.Cards.size() == 2 && Log.Cards[0].Package == "Eighth" && Log.Cards[0].AskedPackage == "Quarter", "and Lenny's card has both sizes");

	// Every value, against the list frozen with the save. A value added later has no line there.
	const std::map<std::string, std::vector<std::string>> Got = { { "Selling", SimTest::InWords(Economy.Orders) }, { "Phone", SimTest::InWords(Log) } };
	SimTest::MakeFrozenValues(Folder, Got);
	std::ifstream Frozen(Folder + "Values.txt");
	int Checked = 0;
	for (std::string Line; std::getline(Frozen, Line); ++Checked)
	{
		const std::size_t Colon = Line.find(": ");
		const auto Now = Got.find(Line.substr(0, Colon));
		EXPECT_TRUE(Colon != std::string::npos && Now != Got.end() && std::find(Now->second.begin(), Now->second.end(), Line.substr(Colon + 2)) != Now->second.end(),
			"it was saved with " + Line + ", and loads differently now");
	}
	EXPECT_TRUE(Checked > 40, "Values.txt still has its lines (the list is frozen with the save): " + std::to_string(Checked));
}
