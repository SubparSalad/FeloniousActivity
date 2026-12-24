// The phone's log (Phone/PhoneLog.h): what a text keeps, what counts as read, which texts go when
// there are too many, and the card of every order from its text to its ending.
//
// Two kinds of test:
//   - each rule by itself: every event the selling model can send, reading, the size, texts that
//     arrive later, and putting the log back in step with the orders;
//   - weeks of the real selling model with the real tables, in demo versions 1, 3 and 4, with
//     every kind of answer. After every step each open order has an open card, and each ended
//     card says what really became of its order.
// The log in the save is in PhoneSaveTests.cpp.

#include "PhonePlays.h"
#include "SaveCoverageLists.h"
#include "TestFramework.h"

#include "Phone/PhoneLog.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace PhoneSim;
using EconomySim::EEventType;
using EconomySim::ELine;
using EconomySim::EOrderStatus;
using SimTest::Difference;
namespace Play = SimTest::PlayPhone;

namespace
{
	constexpr FCents Price = 1000; // $10 a gram: an eighth is $35 and a quarter $70

	FText Said(const std::string& Thread, FMinute Minute, int Order = 0, bool bRead = false)
	{
		FText Text;
		Text.Thread = Thread;
		Text.Minute = Minute;
		Text.Table = "DT_Barks";
		Text.Row = Thread + "_" + std::to_string(Minute);
		Text.Order = Order;
		Text.bRead = bRead;
		return Text;
	}

	// An event about one of the four people in Play::People: 0 is Lenny, 1 is Kai.
	EconomySim::FEvent Happens(EEventType Type, int Order = 0, ELine Line = ELine::None, int Customer = 0, int Package = 1)
	{
		EconomySim::FEvent Event;
		Event.Type = Type;
		Event.OrderId = Order;
		Event.Line = Line;
		Event.Customer = Customer;
		Event.Package = Package;
		Event.VisitMinute = 1200;
		return Event;
	}

	void Hear(FLog& Log, const EconomySim::FEvent& Event)
	{
		Heard(Log, Event, Play::People(), Price);
	}

	// An order and its text.
	void Orders(FLog& Log, int Order, FMinute Minute, int Customer = 0, bool bRead = false)
	{
		Hear(Log, Happens(EEventType::OrderTexted, Order, ELine::Order, Customer));
		AddText(Log, Said(Play::People().Customers[static_cast<std::size_t>(Customer)].Name, Minute, Order, bRead));
	}

	// An order's card, or an empty one for an order that isn't on the phone.
	FCard CardOf(const FLog& Log, int Order)
	{
		const FCard* const Card = FindCard(Log, Order);
		return Card != nullptr ? *Card : FCard();
	}

	EEnding EndingOf(const FLog& Log, int Order) { return CardOf(Log, Order).Ended; }

	// The minutes of its texts, oldest first, which are as good as names in these tests.
	std::vector<FMinute> Minutes(const FLog& Log)
	{
		std::vector<FMinute> Out;
		for (const FText& Text : Log.Texts)
		{
			Out.push_back(Text.Minute);
		}
		return Out;
	}

	bool Holds(const FLog& Log, FMinute Minute)
	{
		const std::vector<FMinute> All = Minutes(Log);
		return std::find(All.begin(), All.end(), Minute) != All.end();
	}

	bool AnyAbout(const std::vector<FText>& Texts, int Order)
	{
		return std::any_of(Texts.begin(), Texts.end(), [Order](const FText& Text) { return Text.Order == Order; });
	}

	// The selling model with one order in it, for matching.
	EconomySim::FEconomy With(int Order, EOrderStatus Status, int Customer = 0, int Package = 1)
	{
		EconomySim::FEconomy Economy;
		Economy.Minute = 1000;
		Economy.PricePerGram = Price;
		EconomySim::FOrder One;
		One.Id = Order;
		One.Customer = Customer;
		One.Package = Package;
		One.Status = Status;
		One.TextMinute = 700;
		One.VisitMinute = 1200;
		Economy.Orders.push_back(One);
		return Economy;
	}
}

// ---- Orders

SIM_TEST("phone log: an order that is texted gets a card with everything on it, open and without a price")
{
	FLog Log;
	EconomySim::FEvent Event = Happens(EEventType::OrderTexted, 7, ELine::AsksCredit, 1, 2);
	Event.bOnCredit = true;
	Hear(Log, Event);
	const FCard* const Card = FindCard(Log, 7);
	EXPECT_TRUE(Card != nullptr && Card->Order == 7 && Card->Customer == "Kai" && Card->Package == "Quarter" && Card->VisitMinute == 1200 && Card->bOnCredit
		&& Card->Ended == EEnding::Open && Card->Price == 0, "Kai wants a quarter at 8 p.m., on credit");
	EXPECT_TRUE(Log.Texts.empty() && Log.Cards.size() == 1, "the caller picks the words");
	EXPECT_TRUE(FindCard(Log, 8) == nullptr && FindCard(Log, 0) == nullptr, "there is no other order");

	FLog Nothing;
	Hear(Nothing, Happens(EEventType::OrderTexted, 0));
	Hear(Nothing, Happens(EEventType::OrderTexted, 5, ELine::Order, -1));
	Hear(Nothing, Happens(EEventType::OrderTexted, 5, ELine::Order, 99));
	Hear(Nothing, Happens(EEventType::OrderTexted, 5, ELine::Order, 0, 99));
	EXPECT_TRUE(Nothing.Cards.empty(), "an order without a number, a customer or a bag size gets no card");
}

SIM_TEST("phone log: every event of the selling model ends the right card the right way, or changes nothing at all")
{
	struct FCase
	{
		EEventType Type;
		ELine Line;
		EEnding Ended; // Open: this event changes nothing
		FCents Price;
	};
	constexpr FCents Paid = 4200;
	constexpr FCents Asking = 3500;
	const FCase Cases[] = {
		{ EEventType::OrderDeclined, ELine::Declined, EEnding::Declined, Asking },
		{ EEventType::OrderDeclined, ELine::CreditRefused, EEnding::Declined, Asking },
		{ EEventType::OrderExpired, ELine::None, EEnding::Missed, Asking },
		{ EEventType::VisitorArrived, ELine::DoorHello, EEnding::Open, 0 },
		{ EEventType::VisitorLeft, ELine::NoAnswer, EEnding::GaveUp, Asking },
		{ EEventType::VisitorLeft, ELine::GaveUp, EEnding::GaveUp, Asking },
		{ EEventType::VisitorLeft, ELine::None, EEnding::SentAway, Asking },
		{ EEventType::HaggleStarted, ELine::Haggle, EEnding::Open, 0 },
		{ EEventType::SaleCompleted, ELine::Thanks, EEnding::Sold, Paid },
		{ EEventType::SaleCompleted, ELine::MetInMiddle, EEnding::Sold, Paid },
		{ EEventType::SaleCompleted, ELine::HeldPays, EEnding::Sold, Paid },
		{ EEventType::WalkedAway, ELine::TooExpensive, EEnding::WalkedAway, Paid },
		{ EEventType::WalkedAway, ELine::HeldLeaves, EEnding::WalkedAway, Paid },
		{ EEventType::RentReminder, ELine::RentReminder, EEnding::Open, 0 },
		{ EEventType::BillPaid, ELine::RentTaken, EEnding::Open, 0 },
		{ EEventType::BillMissed, ELine::None, EEnding::Open, 0 },
		{ EEventType::DayEnded, ELine::None, EEnding::Open, 0 },
		{ EEventType::WaitingAtDoor, ELine::Waiting, EEnding::Open, 0 },
		{ EEventType::Tipped, ELine::Tip, EEnding::Open, 0 },
		{ EEventType::CreditRepaid, ELine::None, EEnding::Open, 0 },
		{ EEventType::Referred, ELine::Referral, EEnding::Open, 0 },
		{ EEventType::Remembered, ELine::None, EEnding::Open, 0 },
		{ EEventType::StoppedTexting, ELine::StopsTexting, EEnding::Open, 0 }, // an order you've already heard about goes on
		{ EEventType::GotSick, ELine::BadBatch, EEnding::CalledOff, Asking },
		{ EEventType::PreRollsSold, ELine::None, EEnding::Open, 0 },
		{ EEventType::OfferedLess, ELine::None, EEnding::Open, 0 },
		{ EEventType::OfferAnswered, ELine::OfferWaits, EEnding::TheyWait, Asking }, // a yes has a test of its own
	};
	FLog Two;
	Orders(Two, 7, 600);
	Orders(Two, 8, 650, 1);
	std::set<EEventType> Tried = { EEventType::OrderTexted, EEventType::Evicted }; // these two have tests of their own
	for (const FCase& Case : Cases)
	{
		Tried.insert(Case.Type);
		const std::string What = "event " + std::to_string(static_cast<int>(Case.Type)) + " with line " + std::to_string(static_cast<int>(Case.Line));
		EconomySim::FEvent Event = Happens(Case.Type, 7, Case.Line);
		Event.Amount = Paid;
		FLog After = Two;
		Hear(After, Event);
		FLog Expected = Two;
		for (FCard& Card : Expected.Cards)
		{
			if (Card.Order == 7)
			{
				Card.Ended = Case.Ended;
				Card.Price = Case.Price;
			}
		}
		const std::string Different = Difference(Expected, After);
		EXPECT_TRUE(Different.empty(), What + ": " + Different);

		// The same event about an order the phone never heard of, and about none.
		for (const int Order : { 99, 0 })
		{
			After = Two;
			Event.OrderId = Order;
			Hear(After, Event);
			EXPECT_TRUE(Difference(Two, After).empty(), What + " about order " + std::to_string(Order) + " changes nothing");
		}

		// And about one that is over: how it ended stays.
		FLog Over = Two;
		Hear(Over, Happens(EEventType::OrderDeclined, 7));
		After = Over;
		Event.OrderId = 7;
		Hear(After, Event);
		EXPECT_TRUE(Difference(Over, After).empty(), What + " can't change how an order ended");
	}
	EXPECT_TRUE(static_cast<int>(Tried.size()) == static_cast<int>(EEventType::OfferAnswered) + 1, "every kind of event was tried: " + std::to_string(Tried.size()));

	// A yes to a smaller bag: the order goes on as that one, and the card remembers what they first asked for.
	EconomySim::FEvent Yes = Happens(EEventType::OfferAnswered, 7, ELine::OfferTakes);
	Yes.AskedPackage = Yes.Package;
	Yes.Package = 0; // a gram
	FLog Less = Two;
	Hear(Less, Yes);
	EXPECT_TRUE(CardOf(Less, 7).Package == Play::People().PackageSizes[0].Name && CardOf(Less, 7).AskedPackage == CardOf(Two, 7).Package
		&& EndingOf(Less, 7) == EEnding::Open && Difference(CardOf(Two, 8), CardOf(Less, 8)).empty() && Less.Texts.size() == Two.Texts.size(), "the card has the smaller bag, and both sizes");

	FLog Evicted = Two;
	Hear(Evicted, Happens(EEventType::SaleCompleted, 8, ELine::Thanks, 1));
	Hear(Evicted, Happens(EEventType::Evicted, 0, ELine::EvictedPlain, -1, -1));
	EXPECT_TRUE(EndingOf(Evicted, 7) == EEnding::Missed && CardOf(Evicted, 7).Price == Asking && EndingOf(Evicted, 8) == EEnding::Sold,
		"the run is over: what was still open is missed, and what was sold stays sold");
}

SIM_TEST("phone log: an order you said yes to keeps the price you agreed on when it ends with no sale, whatever your price is by then")
{
	constexpr FCents Agreed = 3150; // you said yes at $9 a gram, and ask $10 now
	const std::pair<EEventType, ELine> Cases[] = {
		{ EEventType::VisitorLeft, ELine::None },      // sent away
		{ EEventType::VisitorLeft, ELine::NoAnswer },  // nobody opened
		{ EEventType::GotSick, ELine::BadBatch },
		{ EEventType::OrderDeclined, ELine::Declined }, // you called off bringing it
	};
	for (const auto& [Type, Line] : Cases)
	{
		FLog Log;
		Orders(Log, 7, 600);
		EconomySim::FEvent Event = Happens(Type, 7, Line);
		Event.Asked = Agreed;
		Hear(Log, Event);
		EXPECT_TRUE(CardOf(Log, 7).Price == Agreed, "event " + std::to_string(static_cast<int>(Type)) + ": the card says " + std::to_string(CardOf(Log, 7).Price));
	}
}

SIM_TEST("phone log: a new order with the number of an old one gets a card of its own, and the old text loses its card")
{
	// The money side can start over under a log that didn't, and then it hands out its numbers again.
	FLog Log;
	Orders(Log, 1, 600);
	Hear(Log, Happens(EEventType::SaleCompleted, 1, ELine::Thanks));
	FText Later = Said("Lenny", 900, 1);
	SendLater(Log, Later);
	Orders(Log, 1, 5000, 1);
	EXPECT_TRUE(Log.Cards.size() == 1 && CardOf(Log, 1).Customer == "Kai" && EndingOf(Log, 1) == EEnding::Open, "order 1 is Kai's now, and open");
	EXPECT_TRUE(Log.Texts.size() == 2 && Log.Texts[0].Order == 0 && Log.Texts[1].Order == 1 && Log.OnTheWay[0].Order == 0, "Lenny's old texts keep their words and lose the card");
}

// ---- Reading

SIM_TEST("phone log: reading a thread marks that thread and no other, and says how many unread texts are left")
{
	FLog Log;
	AddText(Log, Said("Lenny", 100));
	AddText(Log, Said("Kai", 200));
	AddText(Log, Said("Lenny", 300));
	AddText(Log, Said("Pruitt", 400));
	AddText(Log, Said("Kai", 500, 0, true)); // it came while somebody was looking at it
	EXPECT_TRUE(Unread(Log) == 4 && UnreadIn(Log, "Lenny") == 2 && UnreadIn(Log, "Kai") == 1 && UnreadIn(Log, "Pruitt") == 1 && UnreadIn(Log, "Nadia") == 0,
		"four unread: two from Lenny, one from Kai, one from the landlord");

	DaySim::FPhone Light;
	Light.bLit = true;
	const int Left = ReadThread(Log, "Lenny");
	DaySim::ThreadRead(Light, Left);
	EXPECT_TRUE(Left == 2 && UnreadIn(Log, "Lenny") == 0 && UnreadIn(Log, "Kai") == 1 && UnreadIn(Log, "Pruitt") == 1 && Light.bLit, "two are left, so the phone stays lit");
	EXPECT_TRUE(ReadThread(Log, "Lenny") == 2 && ReadThread(Log, "Nadia") == 2, "reading it again, or a thread with nothing in it, changes nothing");
	EXPECT_TRUE(ReadThread(Log, "kai") == 1 && UnreadIn(Log, "KAI") == 0, "capitals don't count, as in every table's row names");
	DaySim::ThreadRead(Light, ReadThread(Log, "Pruitt"));
	EXPECT_TRUE(Unread(Log) == 0 && !Light.bLit, "everything is read, and the phone goes dark");
	EXPECT_TRUE(Minutes(Log) == (std::vector<FMinute>{ 100, 200, 300, 400, 500 }), "and every text is still there, in order");

	AddText(Log, Said("Lenny", 600));
	EXPECT_TRUE(Unread(Log) == 1 && UnreadIn(Log, "Lenny") == 1, "a new text in a thread that was read is unread");
}

SIM_TEST("phone log: a text on its way is on nobody's phone until its minute, and arrives unread")
{
	FLog Log;
	SendLater(Log, Said("Kai", 320));
	SendLater(Log, Said("Lenny", 310));
	SendLater(Log, Said("Nadia", 900));
	EXPECT_TRUE(Log.Texts.empty() && Unread(Log) == 0 && UnreadIn(Log, "Kai") == 0 && ReadThread(Log, "Kai") == 0, "nobody sees them yet");
	EXPECT_TRUE(Arrive(Log, 309) == 0 && Log.Texts.empty() && Log.OnTheWay.size() == 3, "a minute too early");
	AddText(Log, Said("Pruitt", 315));
	EXPECT_TRUE(Arrive(Log, 320) == 2 && Unread(Log) == 3 && UnreadIn(Log, "Kai") == 1, "two are due, and reading the empty thread before didn't mark them");
	EXPECT_TRUE(Minutes(Log) == (std::vector<FMinute>{ 310, 315, 320 }), "each goes in at its own minute");
	EXPECT_TRUE(Log.OnTheWay.size() == 1 && Arrive(Log, 320) == 0 && Arrive(Log, 100000) == 1 && Log.OnTheWay.empty() && Holds(Log, 900), "the third comes later, once");
}

// ---- The size

SIM_TEST("phone log: above 60 texts the oldest goes, but not one that is unread or about an open order while another can")
{
	EXPECT_TRUE(MostTexts == 60, "the limit is 60 texts");
	const int Most = static_cast<int>(MostTexts);

	// Sixty read texts. The oldest makes room.
	FLog Full;
	for (int Index = 1; Index <= Most; ++Index)
	{
		AddText(Full, Said("Lenny", Index, 0, true));
	}
	EXPECT_TRUE(Full.Texts.size() == MostTexts && Holds(Full, 1), "sixty fit");
	FLog Log = Full;
	AddText(Log, Said("Kai", 100));
	EXPECT_TRUE(Log.Texts.size() == MostTexts && !Holds(Log, 1) && Holds(Log, 2) && Holds(Log, 100), "the sixty-first pushes the oldest out");

	// The oldest is unread, and the next is about an open order: the third goes.
	Log = FLog();
	AddText(Log, Said("Pruitt", 1));
	Orders(Log, 7, 2, 0, true);
	for (int Index = 3; Index <= Most; ++Index)
	{
		AddText(Log, Said("Lenny", Index, 0, true));
	}
	AddText(Log, Said("Kai", 100));
	EXPECT_TRUE(Log.Texts.size() == MostTexts && Holds(Log, 1) && Holds(Log, 2) && !Holds(Log, 3), "an unread text and an open order stay");
	ReadThread(Log, "Pruitt");
	AddText(Log, Said("Kai", 101));
	EXPECT_TRUE(!Holds(Log, 1) && Holds(Log, 2) && Holds(Log, 4), "once it's read, it goes first");
	Hear(Log, Happens(EEventType::VisitorLeft, 7, ELine::NoAnswer));
	EXPECT_TRUE(EndingOf(Log, 7) == EEnding::GaveUp && Holds(Log, 2), "an order that ends keeps its text while there is room");
	AddText(Log, Said("Kai", 102));
	EXPECT_TRUE(!Holds(Log, 2) && FindCard(Log, 7) == nullptr, "and then goes with its card");

	// Nobody has looked at the phone for weeks: the oldest unread text goes, before one about an open order.
	Log = FLog();
	Orders(Log, 7, 1);
	for (int Index = 2; Index <= Most + 5; ++Index)
	{
		AddText(Log, Said("Lenny", Index));
	}
	EXPECT_TRUE(Log.Texts.size() == MostTexts && Holds(Log, 1) && !Holds(Log, 2) && !Holds(Log, 6) && Holds(Log, 7), "sixty unread texts: the order that waits for an answer stays longest");

	// Every text is about an open order. There is never more than that anyway.
	Log = FLog();
	for (int Index = 1; Index <= Most + 3; ++Index)
	{
		Orders(Log, Index, Index);
	}
	EXPECT_TRUE(Log.Texts.size() == MostTexts && !Holds(Log, 3) && Holds(Log, 4), "sixty open orders: the oldest goes after all");
	EXPECT_TRUE(Log.Cards.size() == MostTexts + 3 && EndingOf(Log, 1) == EEnding::Open && FindCard(Log, 1) != nullptr, "but an open card never does");
}

SIM_TEST("phone log: an ended card stays for as long as any text is about it, one that is still on its way too")
{
	FLog Log;
	Orders(Log, 7, 10, 0, true);
	SendLater(Log, Said("Lenny", 5000, 7));
	Hear(Log, Happens(EEventType::SaleCompleted, 7, ELine::Thanks));
	for (int Index = 0; Index < static_cast<int>(MostTexts); ++Index)
	{
		AddText(Log, Said("Kai", 100 + Index, 0, true));
	}
	EXPECT_TRUE(!Holds(Log, 10) && EndingOf(Log, 7) == EEnding::Sold, "its text is gone, and one about it is still to come");
	Arrive(Log, 5000);
	EXPECT_TRUE(EndingOf(Log, 7) == EEnding::Sold, "now that one is here");
	ReadThread(Log, "Lenny");
	for (int Index = 0; Index < static_cast<int>(MostTexts); ++Index)
	{
		AddText(Log, Said("Kai", 6000 + Index, 0, true));
	}
	EXPECT_TRUE(FindCard(Log, 7) == nullptr && Log.Cards.empty(), "and the card went with it");

	FLog Bare;
	Hear(Bare, Happens(EEventType::OrderTexted, 8, ELine::Order));
	Hear(Bare, Happens(EEventType::OrderExpired, 8));
	EXPECT_TRUE(Bare.Cards.empty(), "an order nobody wrote a text for leaves nothing behind");
}

SIM_TEST("phone log: texts lie in the order of their minutes, and those of one minute in the order they came")
{
	FLog Log;
	for (const FMinute Minute : { 300, 100, 200, 200, 300, 50 })
	{
		FText Text = Said("Lenny", Minute);
		Text.Row = "Row_" + std::to_string(Log.Texts.size());
		AddText(Log, Text);
	}
	EXPECT_TRUE(Minutes(Log) == (std::vector<FMinute>{ 50, 100, 200, 200, 300, 300 }), "oldest first");
	EXPECT_TRUE(Log.Texts.size() == 6 && Log.Texts[2].Row == "Row_2" && Log.Texts[3].Row == "Row_3" && Log.Texts[4].Row == "Row_0" && Log.Texts[5].Row == "Row_4", "and nothing changes places");
}

SIM_TEST("phone log: numbers no save could hold are set right, and a text in nobody's thread is left out")
{
	FLog Log;
	FText Text = Said("Lenny", -5, -3);
	const float Broken = std::numeric_limits<float>::quiet_NaN();
	const float Endless = std::numeric_limits<float>::infinity();
	const std::int64_t Huge = std::numeric_limits<std::int64_t>::max();
	Text.Values = { { "Weight", EValueKind::Grams, 5, Broken, "x" }, { "Weight", EValueKind::Grams, 0, Endless, "" }, { "Rent", EValueKind::Cents, Huge, 1.f, "x" },
		{ "Time", EValueKind::Minute, -Huge, 0.f, "" }, { "Amount", EValueKind::Package, 7, Broken, "Eighth" }, { "Weight", EValueKind::Grams, 0, 3.4f, "" } };
	AddText(Log, Text);
	Text.Minute = Huge;
	Text.Order = std::numeric_limits<int>::max();
	SendLater(Log, Text);
	AddText(Log, Said("", 100));
	SendLater(Log, Said("", 100));
	EXPECT_TRUE(Log.Texts.size() == 1 && Log.OnTheWay.size() == 1, "nobody could ever read a text in no thread");
	const FText First = Log.Texts.empty() ? FText() : Log.Texts[0];
	EXPECT_TRUE(First.Minute == 0 && First.Order == 0, "nothing arrives before the run began");
	const std::vector<FValue>& Values = First.Values;
	EXPECT_TRUE(Values.size() == 6 && Values[0].Grams == 0.f && Values[1].Grams == 0.f && Values[5].Grams == 3.4f, "a weight that is no number is none, and a real one is left alone");
	EXPECT_TRUE(Values[0].Whole == 0 && Values[0].Name.empty() && Values[2].Grams == 0.f && Values[2].Name.empty() && Values[4].Whole == 0 && Values[4].Grams == 0.f && Values[4].Name == "Eighth",
		"a value holds only what its kind uses");
	std::string Problem;
	FLog Back;
	EXPECT_TRUE(SaveSim::ReadPhone(SaveSim::WritePhone(Log), Back, Problem) && Difference(Log, Back).empty(), "and all of it saves and loads: " + Problem + Difference(Log, Back));
}

// ---- Matching the log to the orders

SIM_TEST("phone log: an open order the log never heard of gets a card and an entry with no words, so it can still be answered")
{
	const EconomySim::FSetup& Setup = Play::People();
	FLog Log;
	MatchOrders(Log, With(7, EOrderStatus::Texted, 1, 2), Setup);
	const FCard* const Card = FindCard(Log, 7);
	EXPECT_TRUE(Card != nullptr && Card->Customer == "Kai" && Card->Package == "Quarter" && Card->VisitMinute == 1200 && Card->Ended == EEnding::Open && Card->Price == 0 && !Card->bOnCredit,
		"its card has everything on it");
	EXPECT_TRUE(Log.Texts.size() == 1 && Log.Texts[0].Thread == "Kai" && Log.Texts[0].Minute == 700 && Log.Texts[0].Order == 7 && Log.Texts[0].Table.empty() && Log.Texts[0].Row.empty()
		&& Log.Texts[0].Values.empty() && !Log.Texts[0].bRead, "an entry in Kai's thread from when he texted, with no words, waiting for somebody to look");
	FLog Again = Log;
	MatchOrders(Again, With(7, EOrderStatus::Texted, 1, 2), Setup);
	EXPECT_TRUE(Difference(Log, Again).empty(), "matching it again changes nothing");

	for (const EOrderStatus Answered : { EOrderStatus::Accepted, EOrderStatus::AtDoor, EOrderStatus::Haggling })
	{
		FLog One;
		MatchOrders(One, With(7, Answered), Setup);
		EXPECT_TRUE(EndingOf(One, 7) == EEnding::Open && FindCard(One, 7) != nullptr && One.Texts.size() == 1 && One.Texts[0].bRead, "one you said yes to is open too, and already read");
	}
	FLog Secret;
	MatchOrders(Secret, With(7, EOrderStatus::Planned), Setup);
	EXPECT_TRUE(Secret.Cards.empty() && Secret.Texts.empty(), "one that is still to be texted stays a secret");
	EconomySim::FEconomy Broken = With(7, EOrderStatus::Texted, 99);
	MatchOrders(Secret, Broken, Setup);
	EXPECT_TRUE(Secret.Cards.empty() && Secret.Texts.empty(), "and one from nobody is nothing");

	EconomySim::FEconomy OnCredit = With(7, EOrderStatus::Texted);
	OnCredit.Orders[0].bOnCredit = true;
	FLog Credit;
	MatchOrders(Credit, OnCredit, Setup);
	EXPECT_TRUE(CardOf(Credit, 7).bOnCredit, "it still says they asked to pay later");
}

SIM_TEST("phone log: a card whose order is gone is called off, or missed when the run is over, and one that agrees is left alone")
{
	const EconomySim::FSetup& Setup = Play::People();
	FLog Two;
	Orders(Two, 7, 600);
	Orders(Two, 8, 650, 1);

	// Lenny's order is the only one left: an arrest takes orders away without a word (CustodySim::WhileAway).
	FLog Log = Two;
	MatchOrders(Log, With(7, EOrderStatus::Accepted), Setup);
	EXPECT_TRUE(EndingOf(Log, 7) == EEnding::Open && EndingOf(Log, 8) == EEnding::CalledOff && CardOf(Log, 8).Price == 3500, "Kai's is called off, at your price for the bag");
	EXPECT_TRUE(Log.Texts.size() == 2 && !Log.Texts[0].bRead && !Log.Texts[1].bRead, "and the texts stay as they were");

	// Back to planned is as good as gone: nobody has texted you about that one.
	Log = Two;
	MatchOrders(Log, With(7, EOrderStatus::Planned), Setup);
	EXPECT_TRUE(EndingOf(Log, 7) == EEnding::CalledOff, "a card for an order that isn't texted yet");

	EconomySim::FEconomy Over;
	Over.PricePerGram = Price;
	Over.bEvicted = true;
	Log = Two;
	Hear(Log, Happens(EEventType::SaleCompleted, 8, ELine::Thanks, 1));
	MatchOrders(Log, Over, Setup);
	EXPECT_TRUE(EndingOf(Log, 7) == EEnding::Missed && EndingOf(Log, 8) == EEnding::Sold, "the run is over: what was open is missed, and what was sold stays sold");

	// The orders win: one that is open is open, whatever the log says.
	Log = Two;
	Hear(Log, Happens(EEventType::OrderDeclined, 7));
	Hear(Log, Happens(EEventType::OrderDeclined, 8));
	MatchOrders(Log, With(7, EOrderStatus::Texted), Setup);
	EXPECT_TRUE(EndingOf(Log, 7) == EEnding::Open && CardOf(Log, 7).Price == 0 && EndingOf(Log, 8) == EEnding::Declined && Log.Texts.size() == 2, "an open order gets its card back");

	// A card with no text about it gets one, or nobody could answer it.
	Log = Two;
	Log.Texts.erase(Log.Texts.begin());
	MatchOrders(Log, With(7, EOrderStatus::Texted), Setup);
	EXPECT_TRUE(Log.Texts.size() == 2 && AnyAbout(Log.Texts, 7), "there is something on the phone to answer it by");
}

SIM_TEST("phone log: a card of another order with the same number is never taken for this one")
{
	// The money side started over: its order 7 is Kai's, and the log's was Lenny's.
	const EconomySim::FSetup& Setup = Play::People();
	FLog Log;
	Orders(Log, 7, 600);
	Hear(Log, Happens(EEventType::SaleCompleted, 7, ELine::Thanks));
	MatchOrders(Log, With(7, EOrderStatus::Texted, 1), Setup);
	EXPECT_TRUE(Log.Cards.size() == 1 && CardOf(Log, 7).Customer == "Kai" && EndingOf(Log, 7) == EEnding::Open, "the card is Kai's");
	EXPECT_TRUE(Log.Texts.size() == 2 && Log.Texts[0].Thread == "Lenny" && Log.Texts[0].Order == 0 && Log.Texts[1].Thread == "Kai" && Log.Texts[1].Order == 7, "and Lenny's text has none any more");

	// The same person and the same bag, another evening.
	FLog Evening;
	Orders(Evening, 7, 600);
	EconomySim::FEconomy Next = With(7, EOrderStatus::Texted);
	Next.Orders[0].VisitMinute = 9000;
	MatchOrders(Evening, Next, Setup);
	EXPECT_TRUE(Evening.Cards.size() == 1 && CardOf(Evening, 7).VisitMinute == 9000 && Evening.Texts.size() == 2, "one for tomorrow isn't the one for today");
}

// ---- Weeks of the real thing

namespace
{
	// What is wrong with the phone beside its selling model, or nothing.
	std::string WhatIsWrong(const Play::FRun& Run, const EconomySim::FSetup& Setup, const Play::FEndings& Expected)
	{
		const FLog& Log = Run.Log;
		if (Log.Texts.size() > MostTexts)
		{
			return "there are " + std::to_string(Log.Texts.size()) + " texts";
		}
		int Waiting = 0;
		for (std::size_t Index = 0; Index < Log.Texts.size(); ++Index)
		{
			Waiting += Log.Texts[Index].bRead ? 0 : 1;
			if (Index > 0 && Log.Texts[Index].Minute < Log.Texts[Index - 1].Minute)
			{
				return "the texts are out of order";
			}
		}
		if (Waiting != Unread(Log) || Run.Light.bLit != (Waiting > 0))
		{
			return std::to_string(Waiting) + " texts are unread, the log says " + std::to_string(Unread(Log)) + " and the phone is " + (Run.Light.bLit ? "lit" : "dark");
		}
		for (const FText& Text : Log.OnTheWay)
		{
			if (Text.Minute <= Run.Economy.Minute)
			{
				return "a text should have arrived by now";
			}
		}
		for (const EconomySim::FOrder& Order : Run.Economy.Orders)
		{
			const std::string Which = "order " + std::to_string(Order.Id);
			const FCard* const Card = FindCard(Log, Order.Id);
			if (Order.Status == EOrderStatus::Planned)
			{
				if (Card != nullptr)
				{
					return Which + " has a card before anybody texted";
				}
				continue;
			}
			if (Card == nullptr || Card->Ended != EEnding::Open)
			{
				return Which + " is open, and its card isn't";
			}
			if (Card->Customer != Setup.Customers[static_cast<std::size_t>(Order.Customer)].Name || Card->Package != Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Name
				|| Card->VisitMinute != Order.VisitMinute || Card->bOnCredit != Order.bOnCredit)
			{
				return Which + " has something else on its card";
			}
			if (!AnyAbout(Log.Texts, Order.Id))
			{
				return Which + " has no text to answer it by";
			}
		}
		std::set<int> Numbers;
		for (const FCard& Card : Log.Cards)
		{
			const std::string Which = "order " + std::to_string(Card.Order);
			if (!Numbers.insert(Card.Order).second)
			{
				return Which + " has two cards";
			}
			if (Card.Ended == EEnding::Open)
			{
				if (EconomySim::FindOrder(Run.Economy, Card.Order) == nullptr)
				{
					return Which + " is gone, and its card is still open";
				}
				continue;
			}
			const auto Found = Expected.find(Card.Order);
			if (Found == Expected.end() || Found->second.Ended != Card.Ended || Found->second.Price != Card.Price)
			{
				return Which + " says " + EndingNames[static_cast<int>(Card.Ended)] + " for " + std::to_string(Card.Price) + " cents, and really was "
					+ (Found == Expected.end() ? "still open" : EndingNames[static_cast<int>(Found->second.Ended)] + std::string(" for ") + std::to_string(Found->second.Price) + " cents");
			}
			if (!AnyAbout(Log.Texts, Card.Order) && !AnyAbout(Log.OnTheWay, Card.Order))
			{
				return Which + " is over and no text is about it, and its card is still there";
			}
		}
		return "";
	}
}

SIM_TEST("phone log: through weeks of selling with every kind of answer, each open order has an open card, and each ended one says what really became of it")
{
	constexpr int Steps = 2200; // about seven weeks
	Play::FCounts Counts;
	int Played = 0;
	for (const int Version : { 1, 3, 4 })
	{
		const Play::FTables& T = Play::Tables(Version);
		for (const std::string& Problem : T.Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		for (int Seed = 1; Seed <= 7; ++Seed)
		{
			const Play::EPlayer Who = Seed <= 4 ? Play::EPlayer::Anybody : Seed == 5 ? Play::EPlayer::Broke : Play::EPlayer::Liked;
			Play::FRun Run = Play::Start(T, static_cast<std::uint64_t>(Seed), Who);
			Play::FEndings Expected;
			std::string Out;
			std::string Wrong;
			for (int Number = 1; Number <= Steps && Wrong.empty(); ++Number, ++Played)
			{
				Play::Play(Run, T, Seed * 100000 + Number, Who, Out, &Expected, &Counts);
				Wrong = WhatIsWrong(Run, T.Selling, Expected);
				EXPECT_TRUE(Wrong.empty(), "version " + std::to_string(Version) + ", seed " + std::to_string(Seed) + ", step " + std::to_string(Number) + ": " + Wrong);
			}
			EXPECT_TRUE(Run.Economy.bEvicted == (Who == Play::EPlayer::Broke), "only whoever never has the rent is thrown out");
			for (const auto& [Order, How] : Expected)
			{
				++Counts.Endings[How.Ended];
			}
		}
	}

	// The weeks were worth playing: every event and every ending was in them, and the phone filled up.
	for (int Type = 0; Type <= static_cast<int>(EEventType::OfferAnswered); ++Type)
	{
		EXPECT_TRUE(Counts.Events[static_cast<EEventType>(Type)] > 0, "event " + std::to_string(Type) + " happened");
	}
	std::string Endings;
	for (int Ending = 1; Ending <= static_cast<int>(EEnding::TheyWait); ++Ending)
	{
		const int Times = Counts.Endings[static_cast<EEnding>(Ending)];
		EXPECT_TRUE(Times > 2, std::string("an order ended as ") + EndingNames[Ending] + ": " + std::to_string(Times));
		Endings += std::string(" ") + EndingNames[Ending] + " " + std::to_string(Times) + ",";
	}
	EXPECT_TRUE(Counts.MostTexts == MostTexts && Counts.MostUnread > 30, "the phone was full, and nobody looked for a while: " + std::to_string(Counts.MostUnread) + " unread");
	std::printf("    %d steps, and orders that ended:%s at most %d unread\n", Played, Endings.c_str(), Counts.MostUnread);
}

// ---- The debug room

SIM_TEST("phone log: the debug room's lines say how full the log is, each thread with its newest text, and every card")
{
	const auto All = [](const FLog& Log)
	{
		std::string Text;
		for (const std::string& Line : LookLines(Log))
		{
			Text += Line + "\n";
		}
		return Text;
	};
	const auto Says = [&All](const FLog& Log, const std::string& What) { return All(Log).find(What) != std::string::npos; };
	EXPECT_TRUE(LookLines(FLog()).size() == 1 && Says(FLog(), "Phone log: 0 of 60 texts, 0 unread, 0 on the way."), "an empty phone: " + All(FLog()));

	FLog Log;
	Orders(Log, 7, 2 * 1440 + 14 * 60 + 5); // day 3, 14:05
	Orders(Log, 8, 1440 + 600, 1, true);
	Hear(Log, Happens(EEventType::SaleCompleted, 8, ELine::Thanks, 1));
	EconomySim::FEvent Paid = Happens(EEventType::SaleCompleted, 9, ELine::Thanks, 1);
	Paid.Amount = 2975;
	Orders(Log, 9, 1440 + 700, 1);
	Hear(Log, Paid);
	SendLater(Log, Said("Kai", 9000));
	EXPECT_TRUE(LookLines(Log).size() == 6, "one line for the log, two threads and three cards: " + All(Log));
	EXPECT_TRUE(Says(Log, "Phone log: 3 of 60 texts, 2 unread, 1 on the way."), All(Log));
	EXPECT_TRUE(Says(Log, "Lenny: 1 text, 1 unread. Newest: day 3, 14:05, DT_Barks Lenny_3725, order 7.") && Says(Log, "Kai: 2 texts, 1 unread. Newest: day 2, 11:40, DT_Barks Kai_2140, order 9."), All(Log));
	EXPECT_TRUE(Says(Log, "Order 7: Lenny, Eighth, for day 1, 20:00. Open.") && Says(Log, "Order 9: Kai, Eighth, for day 1, 20:00. Sold, $29.75."), All(Log));
	EXPECT_TRUE(All(Log).find("Lenny:") < All(Log).find("Kai:"), "the thread with the newest text comes first, as on the phone: " + All(Log));

	FLog Old;
	EconomySim::FEconomy OnCredit = With(7, EOrderStatus::Texted);
	OnCredit.Orders[0].bOnCredit = true;
	MatchOrders(Old, OnCredit, Play::People());
	EXPECT_TRUE(Says(Old, "Newest: day 1, 11:40, no words, order 7.") && Says(Old, "20:00, on credit. Open."), "an order from an older save: " + All(Old));
}
