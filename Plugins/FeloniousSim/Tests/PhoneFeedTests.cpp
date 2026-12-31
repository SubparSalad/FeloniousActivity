// The phone's feed (Phone/PhoneFeed.h): weeks of the real selling model with the real tables and
// the real lines. Every order that reaches the player is a text in its customer's thread with a
// card under it, and no text is ever short of a value its words need.

#include "PhonePlays.h"
#include "StoryLines.h"
#include "TestFramework.h"

#include "Phone/PhoneFeed.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

using namespace PhoneSim;
using EconomySim::EEventType;
using EconomySim::FEconomy;
using EconomySim::FEvents;
using EconomySim::FMinute;
using EconomySim::FOrder;
using EconomySim::FSetup;

namespace
{
	// The selling model and the phone beside it, as the game runs them.
	struct FRoom
	{
		SimTest::FEconomyData Data;
		std::vector<StorySim::FLine> Shipped = SimTest::ShippedLines();
		StorySim::FLineBook Lines;
		FEconomy Economy;
		FLog Log;
		int Arrived = 0;
		double Roll = 0.0;

		explicit FRoom(int Version)
			: Data(SimTest::LoadEconomyData(SimTest::DataFolder(), "VersionOne", Version))
			, Lines(Shipped, Version, Data.Slices)
		{
			FEvents Events;
			Economy = EconomySim::NewEconomy(Data.Setup, Data.Setup.Rules.WakeUpHour * EconomySim::MinutesPerHour, 7, Events);
			Hear(Events);
		}

		void Hear(const FEvents& Events)
		{
			const FFeed Feed{ Economy, Data.Setup, Lines, "Northern Lights Auto", 20, [this] { return Roll = Roll < 0.9 ? Roll + 0.07 : 0.0; } };
			Arrived += PhoneSim::Hear(Log, Events, Feed);
		}

		void Pass(FMinute Minutes)
		{
			FEvents Events;
			EconomySim::AdvanceTo(Economy, Data.Setup, Economy.Minute + Minutes, Events);
			Hear(Events);
			Arrive(Log, Economy.Minute);
		}

		// The first order waiting for an answer, or null.
		const FOrder* Waiting() const
		{
			for (const FOrder& Order : Economy.Orders)
			{
				if (Order.Status == EconomySim::EOrderStatus::Texted)
				{
					return &Order;
				}
			}
			return nullptr;
		}

		// Opens the door to whoever knocks and hands over a bag, two in three of them light. True
		// when somebody was there.
		bool Sell(int& Bags)
		{
			for (const FOrder& Order : Economy.Orders)
			{
				if (Order.Status != EconomySim::EOrderStatus::AtDoor)
				{
					continue;
				}
				const int Id = Order.Id;
				const float Asked = Data.Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams;
				EconomySim::FBag Bag;
				Bag.Grams = ++Bags % 3 == 0 ? Asked : Asked * 0.7f;
				Bag.ShownGrams = Asked; // they trust the label until they weigh it
				FEvents Events;
				EconomySim::AnswerDoor(Economy, Data.Setup, Id, Events);
				EconomySim::OfferBag(Economy, Data.Setup, Id, Bag, Events);
				Hear(Events);
				return true;
			}
			return false;
		}

		// Waits for an order, for up to a week.
		int NextOrder()
		{
			for (int Step = 0; Step < 7 * 24 * 6 && Waiting() == nullptr; ++Step)
			{
				Pass(10);
			}
			return Waiting() == nullptr ? 0 : Waiting()->Id;
		}

		bool Answer(int Order, bool bAccept)
		{
			FEvents Events;
			const bool bAnswered = EconomySim::AnswerOrder(Economy, Data.Setup, Order, bAccept, Events);
			Hear(Events);
			return bAnswered;
		}

		const FText* TextAbout(int Order) const
		{
			const auto Found = std::find_if(Log.Texts.begin(), Log.Texts.end(), [Order](const FText& Text) { return Text.Order == Order; });
			return Found == Log.Texts.end() ? nullptr : &*Found;
		}

		// The tokens of the text's line that it has no value for. Empty is right.
		std::string Missing(const FText& Text) const
		{
			const StorySim::FLine* Line = Lines.Find(Text.Row);
			if (Line == nullptr)
			{
				return "no line " + Text.Row;
			}
			std::string Out;
			for (const StorySim::FSlot& Slot : StorySim::SlotsOf(Line->Text))
			{
				if (std::none_of(Text.Values.begin(), Text.Values.end(), [&Slot](const FValue& Value) { return Value.Token == Slot.Token; }))
				{
					Out += Text.Row + " {" + Slot.Token + "} ";
				}
			}
			return Out;
		}
	};
}

SIM_TEST("Phone feed: an order arrives as its customer's text, with its card under it")
{
	FRoom Room(1);
	const int Order = Room.NextOrder();
	EXPECT_TRUE(Order > 0, "an order came within a week");
	if (!(Order > 0))
	{
		return;
	}
	const FText* Text = Room.TextAbout(Order);
	EXPECT_TRUE(Text != nullptr, "a text is about the order");
	if (!(Text != nullptr))
	{
		return;
	}
	const FCard* Card = FindCard(Room.Log, Order);
	EXPECT_TRUE(Card != nullptr, "the order has a card");
	if (!(Card != nullptr))
	{
		return;
	}
	EXPECT_TRUE(Text->Thread == Card->Customer, "in its customer's thread");
	EXPECT_TRUE(Text->Table == "DT_Barks", "the line's table");
	EXPECT_TRUE(Text->Row.rfind(Card->Customer + "_", 0) == 0, "one of their own lines");
	EXPECT_TRUE(Room.Missing(*Text).empty(), "a value for every token");
	EXPECT_TRUE(!Text->bRead, "it arrives unread");
	EXPECT_TRUE(Card->Ended == EEnding::Open, "the card waits for an answer");
	EXPECT_TRUE(Room.Arrived >= 1, "the phone has something to buzz for");
}

SIM_TEST("Phone feed: your no is kept on the card, and their answer to it arrives already read")
{
	FRoom Room(1);
	const int Order = Room.NextOrder();
	EXPECT_TRUE(Order > 0, "an order came within a week");
	if (!(Order > 0))
	{
		return;
	}
	const std::string Customer = FindCard(Room.Log, Order)->Customer;
	const int Unread = PhoneSim::Unread(Room.Log);
	const std::size_t Texts = Room.Log.Texts.size();
	const int Arrived = Room.Arrived;
	EXPECT_TRUE(Room.Answer(Order, false), "the model takes the no");
	EXPECT_TRUE(FindCard(Room.Log, Order)->Ended == EEnding::Declined, "the card says declined");
	EXPECT_TRUE(Room.Log.Texts.size() == Texts + 1, "one answer");
	if (Room.Log.Texts.size() != Texts + 1)
	{
		return;
	}
	EXPECT_TRUE(Room.Log.Texts.back().Thread == Customer, "from them");
	EXPECT_TRUE(Room.Log.Texts.back().bRead, "their answer is read already");
	EXPECT_TRUE(Room.Missing(Room.Log.Texts.back()).empty(), "a value for every token");
	EXPECT_TRUE(PhoneSim::Unread(Room.Log) == Unread, "nothing new to read");
	EXPECT_TRUE(Room.Arrived == Arrived, "and no buzz");
}

SIM_TEST("Phone feed: after your yes, with nobody at the door, the card says they gave up and they text")
{
	FRoom Room(1);
	const int Order = Room.NextOrder();
	EXPECT_TRUE(Order > 0, "an order came within a week");
	if (!(Order > 0))
	{
		return;
	}
	EXPECT_TRUE(Room.Answer(Order, true), "the model takes the yes");
	EXPECT_TRUE(FindCard(Room.Log, Order)->Ended == EEnding::Open, "still open after your yes");
	const std::string Customer = FindCard(Room.Log, Order)->Customer;
	const std::size_t Texts = Room.Log.Texts.size();
	for (int Step = 0; Step < 2 * 24 * 6 && FindCard(Room.Log, Order)->Ended == EEnding::Open; ++Step)
	{
		Room.Pass(10);
	}
	EXPECT_TRUE(FindCard(Room.Log, Order)->Ended == EEnding::GaveUp, "the card says they gave up");
	EXPECT_TRUE(std::any_of(Room.Log.Texts.begin() + static_cast<std::ptrdiff_t>(Texts), Room.Log.Texts.end(),
		[&](const FText& Text) { return Text.Thread == Customer && Text.Row.find("NoAnswer") != std::string::npos; }),
		"they say nobody opened");
}

SIM_TEST("Phone feed: weeks of answering, in versions one and three, keep every card and every value")
{
	for (const int Version : { 1, 3 })
	{
		FRoom Room(Version);
		int Answered = 0;
		int Bags = 0;
		bool bRemarkedLater = false;
		std::map<std::string, int> Seen;
		for (int Step = 0; Step < 21 * 24 * 6; ++Step)
		{
			Room.Pass(10);
			Room.Sell(Bags);
			bRemarkedLater = bRemarkedLater || !Room.Log.OnTheWay.empty();
			if (const FOrder* Order = Room.Waiting(); Order != nullptr && Step % 5 == 0)
			{
				const int Id = Order->Id;
				const bool bAccept = ++Answered % 3 != 0;
				EXPECT_TRUE(Room.Answer(Id, bAccept), "the model takes the answer");
			}
			for (const FOrder& Order : Room.Economy.Orders)
			{
				if (Order.Status == EconomySim::EOrderStatus::Texted)
				{
					const FCard* Card = FindCard(Room.Log, Order.Id);
					EXPECT_TRUE(Card != nullptr && Card->Ended == EEnding::Open, "every waiting order has an open card");
				}
			}
			for (const FText& Text : Room.Log.Texts)
			{
				EXPECT_TRUE(Room.Missing(Text).empty(), Room.Missing(Text));
				++Seen[Text.Row];
			}
		}
		EXPECT_TRUE(Answered > 10, "there was plenty to answer");
		EXPECT_TRUE(Seen.size() > 10, "many different lines came up");
		EXPECT_TRUE(Bags > 5, "people were let in");
		EXPECT_TRUE(bRemarkedLater, "somebody said what they thought of a bag once they got home");
	}
}

SIM_TEST("Phone feed: every line kind has its DT_Barks situation")
{
	using EconomySim::ELine;
	EXPECT_TRUE(std::string(SituationOf(ELine::None)).empty(), "no line, no situation");
	for (int Line = 1; Line <= static_cast<int>(ELine::NoExtra); ++Line)
	{
		EXPECT_TRUE(*SituationOf(static_cast<ELine>(Line)) != '\0', "a line kind with no situation");
	}
}
