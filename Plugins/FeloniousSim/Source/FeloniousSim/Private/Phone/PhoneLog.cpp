// The phone's log, in plain C++. See PhoneLog.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Phone/PhoneLog.h"

#include "../Saving/RowNames.h"
#include "../Saving/SaveLimits.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <iterator>
#include <utility>

namespace PhoneSim
{
	namespace
	{
		using SaveSim::SameRowName;
		namespace Limits = SaveSim::Limits;

		// Every number as the save can hold it, so a run never writes a save that it then refuses
		// to load, and only the value that each kind uses.
		void SetRight(FText& Text)
		{
			Text.Minute = std::clamp<FMinute>(Text.Minute, 0, Limits::HighestMinute);
			Text.Order = std::clamp<int>(Text.Order, 0, Limits::HighestCount);
			for (FValue& Value : Text.Values)
			{
				FValue Right;
				Right.Token = Value.Token;
				Right.Kind = Value.Kind;
				switch (Value.Kind)
				{
				case EValueKind::Cents:
				case EValueKind::Minute:
				case EValueKind::Day:
				case EValueKind::Count:
					Right.Whole = std::clamp(Value.Whole, -Limits::HighestCents, Limits::HighestCents);
					break;
				case EValueKind::Grams:
				{
					constexpr float Most = static_cast<float>(Limits::HighestNumber);
					Right.Grams = std::isfinite(Value.Grams) ? std::clamp(Value.Grams, -Most, Most) : 0.f;
					break;
				}
				case EValueKind::Package:
				case EValueKind::Typed:
					Right.Name = Value.Name;
					break;
				}
				Value = Right;
			}
		}

		// Puts a text behind every one that is as old or older.
		void PutIn(std::vector<FText>& Texts, FText&& Text)
		{
			auto At = Texts.end();
			while (At != Texts.begin() && std::prev(At)->Minute > Text.Minute)
			{
				--At;
			}
			Texts.insert(At, std::move(Text));
		}

		bool AnyAbout(const std::vector<FText>& Texts, int Order)
		{
			return std::any_of(Texts.begin(), Texts.end(), [Order](const FText& Text) { return Text.Order == Order; });
		}

		bool IsOpen(const FLog& Log, int Order)
		{
			const FCard* const Card = FindCard(Log, Order);
			return Card != nullptr && Card->Ended == EEnding::Open;
		}

		// Which text makes room for another: the oldest one that was read and isn't about an open
		// order. With none of those, the oldest that isn't about an open order, and then the oldest.
		std::size_t FirstToGo(const FLog& Log)
		{
			std::size_t OldestUnread = Log.Texts.size();
			for (std::size_t Index = 0; Index < Log.Texts.size(); ++Index)
			{
				if (IsOpen(Log, Log.Texts[Index].Order))
				{
					continue;
				}
				if (Log.Texts[Index].bRead)
				{
					return Index;
				}
				OldestUnread = std::min(OldestUnread, Index);
			}
			return OldestUnread < Log.Texts.size() ? OldestUnread : 0;
		}

		void DropLooseCards(FLog& Log)
		{
			std::erase_if(Log.Cards, [&Log](const FCard& Card)
			{
				return Card.Ended != EEnding::Open && !AnyAbout(Log.Texts, Card.Order) && !AnyAbout(Log.OnTheWay, Card.Order);
			});
		}

		// False for an order nobody could show: it has no number, no customer or no bag size.
		bool MakeCard(const EconomySim::FSetup& Setup, int Order, int Customer, int Package, FMinute VisitMinute, bool bOnCredit, FCard& Out)
		{
			if (Order <= 0 || Customer < 0 || static_cast<std::size_t>(Customer) >= Setup.Customers.size()
				|| Package < 0 || static_cast<std::size_t>(Package) >= Setup.PackageSizes.size())
			{
				return false;
			}
			Out = FCard();
			Out.Order = Order;
			Out.Customer = Setup.Customers[static_cast<std::size_t>(Customer)].Name;
			Out.Package = Setup.PackageSizes[static_cast<std::size_t>(Package)].Name;
			Out.VisitMinute = std::clamp<FMinute>(VisitMinute, 0, Limits::HighestMinute);
			Out.bOnCredit = bOnCredit;
			return true;
		}

		// A bag size's row name, or empty when there is no such size.
		std::string SizeName(const EconomySim::FSetup& Setup, int Package)
		{
			return Package >= 0 && static_cast<std::size_t>(Package) < Setup.PackageSizes.size() ? Setup.PackageSizes[static_cast<std::size_t>(Package)].Name : std::string();
		}

		// An order's card. If an older order had this number, from before the money side started
		// over, its texts keep their words and lose their card.
		void Open(FLog& Log, const FCard& Card)
		{
			if (std::erase_if(Log.Cards, [&Card](const FCard& Old) { return Old.Order == Card.Order; }) > 0)
			{
				for (std::vector<FText>* const Texts : { &Log.Texts, &Log.OnTheWay })
				{
					for (FText& Text : *Texts)
					{
						Text.Order = Text.Order == Card.Order ? 0 : Text.Order;
					}
				}
			}
			Log.Cards.push_back(Card);
		}

		// The first ending counts.
		void End(FCard& Card, EEnding How, FCents Price)
		{
			if (Card.Ended == EEnding::Open)
			{
				Card.Ended = How;
				Card.Price = std::clamp<FCents>(Price, 0, Limits::HighestCents);
			}
		}

		// Your price for the bag right now, or nothing if the tables no longer have its size.
		FCents AskingPrice(const FCard& Card, const EconomySim::FSetup& Setup, FCents PricePerGram)
		{
			const auto IndexIn = [](const auto& Rows, const std::string& Name)
			{
				const auto Found = std::find_if(Rows.begin(), Rows.end(), [&Name](const auto& Row) { return SameRowName(Row.Name, Name); });
				return Found == Rows.end() ? -1 : static_cast<int>(Found - Rows.begin());
			};
			const int Package = IndexIn(Setup.PackageSizes, Card.Package);
			if (Package < 0)
			{
				return 0;
			}
			// A smaller bag than they asked for goes at the price a gram of the one they asked for.
			const int Asked = Card.AskedPackage.empty() ? Package : IndexIn(Setup.PackageSizes, Card.AskedPackage);
			const double Share = static_cast<double>(EconomySim::PriceShareFor(Setup, IndexIn(Setup.Customers, Card.Customer), Asked, EconomySim::DayOf(Card.VisitMinute)));
			return EconomySim::BagPrice(static_cast<FCents>(std::llround(static_cast<double>(PricePerGram) * Share)), Setup.PackageSizes[static_cast<std::size_t>(Package)].Grams);
		}

		int CountUnread(const std::vector<FText>& Texts, const std::string* Thread)
		{
			return static_cast<int>(std::count_if(Texts.begin(), Texts.end(), [Thread](const FText& Text)
			{
				return !Text.bRead && (Thread == nullptr || SameRowName(Text.Thread, *Thread));
			}));
		}
	}

	// ---- Texts

	void AddText(FLog& Log, FText Text)
	{
		if (Text.Thread.empty())
		{
			return;
		}
		SetRight(Text);
		PutIn(Log.Texts, std::move(Text));
		while (Log.Texts.size() > MostTexts)
		{
			Log.Texts.erase(Log.Texts.begin() + static_cast<std::ptrdiff_t>(FirstToGo(Log)));
		}
		DropLooseCards(Log);
	}

	void SendLater(FLog& Log, FText Text)
	{
		if (!Text.Thread.empty())
		{
			SetRight(Text);
			PutIn(Log.OnTheWay, std::move(Text));
		}
	}

	int Arrive(FLog& Log, FMinute Now)
	{
		std::vector<FText> Due;
		for (const FText& Text : Log.OnTheWay)
		{
			if (Text.Minute <= Now)
			{
				Due.push_back(Text);
			}
		}
		for (const FText& Text : Due)
		{
			// It goes in before it leaves the others, or an ended card that only it is about would be dropped in between.
			AddText(Log, Text);
		}
		std::erase_if(Log.OnTheWay, [Now](const FText& Text) { return Text.Minute <= Now; });
		DropLooseCards(Log);
		return static_cast<int>(Due.size());
	}

	int ReadThread(FLog& Log, const std::string& Thread)
	{
		for (FText& Text : Log.Texts)
		{
			Text.bRead = Text.bRead || SameRowName(Text.Thread, Thread);
		}
		return Unread(Log);
	}

	int Unread(const FLog& Log)
	{
		return CountUnread(Log.Texts, nullptr);
	}

	int UnreadIn(const FLog& Log, const std::string& Thread)
	{
		return CountUnread(Log.Texts, &Thread);
	}

	// ---- Orders

	void Heard(FLog& Log, const EconomySim::FEvent& Event, const EconomySim::FSetup& Setup, FCents PricePerGram)
	{
		using EconomySim::EEventType;
		EEnding How = EEnding::Open;
		switch (Event.Type)
		{
		case EEventType::OrderTexted:
		{
			FCard Card;
			if (MakeCard(Setup, Event.OrderId, Event.Customer, Event.Package, Event.VisitMinute, Event.bOnCredit, Card))
			{
				Open(Log, Card);
			}
			return;
		}
		case EEventType::OrderDeclined:
			How = EEnding::Declined;
			break;
		case EEventType::OrderExpired:
		case EEventType::Evicted: // the run is over, for every order at once
			How = EEnding::Missed;
			break;
		case EEventType::VisitorLeft:
			// Whoever nobody opened to texts you about it. Whoever saw you and got nothing just goes.
			How = Event.Line != EconomySim::ELine::None ? EEnding::GaveUp : EEnding::SentAway;
			break;
		case EEventType::SaleCompleted:
			How = EEnding::Sold;
			break;
		case EEventType::WalkedAway:
			How = EEnding::WalkedAway;
			break;
		case EEventType::GotSick: // too sick to come tonight. With no order in it, nothing was on
			How = EEnding::CalledOff;
			break;

		case EEventType::OfferAnswered:
			if (Event.Line == EconomySim::ELine::OfferTakes) // the order goes on, with the smaller bag
			{
				const auto Mine = std::find_if(Log.Cards.begin(), Log.Cards.end(), [&Event](const FCard& Card) { return Card.Order == Event.OrderId; });
				FCard Smaller;
				if (Mine != Log.Cards.end() && MakeCard(Setup, Event.OrderId, Event.Customer, Event.Package, Event.VisitMinute, Event.bOnCredit, Smaller))
				{
					Smaller.AskedPackage = SizeName(Setup, Event.AskedPackage);
					*Mine = Smaller;
				}
				return;
			}
			How = EEnding::TheyWait;
			break;

		// None of these ends an order. There is no default on purpose: a new kind of event stops the build here until somebody has said what it does to a card.
		case EEventType::VisitorArrived:
		case EEventType::HaggleStarted:
		case EEventType::RentReminder:
		case EEventType::BillPaid:
		case EEventType::BillMissed:
		case EEventType::DayEnded:
		case EEventType::WaitingAtDoor:
		case EEventType::Tipped:
		case EEventType::CreditRepaid:
		case EEventType::Referred:
		case EEventType::Remembered:
		case EEventType::StoppedTexting: // an order they already texted goes on
		case EEventType::PreRollsSold:   // so does the visit
		case EEventType::OfferedLess:    // and they're still thinking about it
		case EEventType::ExtraTurnedDown: // the bag is still yours, and they're still at the door
		case EEventType::PushSettled:    // they're still coming
			return;
		}

		const bool bTheirPrice = How == EEnding::Sold || How == EEnding::WalkedAway;
		for (FCard& Card : Log.Cards)
		{
			if (Event.Type == EEventType::Evicted || Card.Order == Event.OrderId)
			{
				// Event.Asked is the price you agreed on. It is 0 before your yes, and on an eviction,
				// which isn't any one order's: then it is what the bag costs today.
				const FCents Asked = Event.Asked > 0 ? Event.Asked : AskingPrice(Card, Setup, PricePerGram);
				End(Card, How, bTheirPrice ? Event.Amount : Asked);
			}
		}
		DropLooseCards(Log);
	}

	void MatchOrders(FLog& Log, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup)
	{
		using EconomySim::EOrderStatus;
		for (const EconomySim::FOrder& Order : Economy.Orders)
		{
			FCard Theirs;
			if (Order.Status == EOrderStatus::Planned || !MakeCard(Setup, Order.Id, Order.Customer, Order.Package, Order.VisitMinute, Order.bOnCredit, Theirs))
			{
				continue;
			}
			if (Order.Status != EOrderStatus::Offered) // while they think, it is still the size they asked for
			{
				Theirs.AskedPackage = SizeName(Setup, Order.Offer.Asked);
			}
			const auto Mine = std::find_if(Log.Cards.begin(), Log.Cards.end(), [&Order](const FCard& Card) { return Card.Order == Order.Id; });
			if (Mine == Log.Cards.end())
			{
				Log.Cards.push_back(Theirs);
			}
			else if (!SameRowName(Mine->Customer, Theirs.Customer) || !SameRowName(Mine->Package, Theirs.Package)
				|| (!Theirs.AskedPackage.empty() && !SameRowName(Mine->AskedPackage, Theirs.AskedPackage)) || Mine->VisitMinute != Theirs.VisitMinute)
			{
				Open(Log, Theirs);
			}
			else if (Mine->Ended != EEnding::Open || !SameRowName(Mine->AskedPackage, Theirs.AskedPackage)) // the size they first asked for has left the tables
			{
				*Mine = Theirs;
			}
			if (!AnyAbout(Log.Texts, Order.Id))
			{
				FText Entry;
				Entry.Thread = Theirs.Customer;
				Entry.Minute = Order.TextMinute;
				Entry.Order = Order.Id;
				Entry.bRead = Order.Status != EOrderStatus::Texted; // whoever said yes has seen it
				AddText(Log, Entry);
			}
		}
		for (FCard& Card : Log.Cards)
		{
			const EconomySim::FOrder* const Order = EconomySim::FindOrder(Economy, Card.Order);
			if (Order == nullptr || Order->Status == EOrderStatus::Planned)
			{
				End(Card, Economy.bEvicted ? EEnding::Missed : EEnding::CalledOff, AskingPrice(Card, Setup, Economy.PricePerGram));
			}
		}
		DropLooseCards(Log);
	}

	const FCard* FindCard(const FLog& Log, int Order)
	{
		const auto Found = std::find_if(Log.Cards.begin(), Log.Cards.end(), [Order](const FCard& Card) { return Card.Order == Order; });
		return Found != Log.Cards.end() ? &*Found : nullptr;
	}

	// ---- For the debug room

	namespace
	{
		std::string Clock(FMinute Minute)
		{
			char Text[48];
			std::snprintf(Text, sizeof(Text), "day %d, %02d:%02d", EconomySim::DayOf(Minute), EconomySim::HourOf(Minute),
				static_cast<int>(Minute % EconomySim::MinutesPerHour));
			return Text;
		}

		std::string Dollars(FCents Cents)
		{
			char Text[48];
			std::snprintf(Text, sizeof(Text), "$%lld.%02d", static_cast<long long>(Cents / EconomySim::CentsPerDollar), static_cast<int>(Cents % EconomySim::CentsPerDollar));
			return Text;
		}
	}

	std::vector<std::string> LookLines(const FLog& Log)
	{
		std::vector<std::string> Lines;
		Lines.push_back("Phone log: " + std::to_string(Log.Texts.size()) + " of " + std::to_string(MostTexts) + " texts, " + std::to_string(Unread(Log)) + " unread, "
			+ std::to_string(Log.OnTheWay.size()) + " on the way.");
		for (auto Text = Log.Texts.rbegin(); Text != Log.Texts.rend(); ++Text)
		{
			const auto InThread = [&Text](const FText& Other) { return SameRowName(Other.Thread, Text->Thread); };
			if (std::none_of(Log.Texts.rbegin(), Text, InThread)) // the newest of its thread
			{
				const int HowMany = static_cast<int>(std::count_if(Log.Texts.begin(), Log.Texts.end(), InThread));
				Lines.push_back(Text->Thread + ": " + std::to_string(HowMany) + (HowMany == 1 ? " text, " : " texts, ") + std::to_string(UnreadIn(Log, Text->Thread)) + " unread. Newest: "
					+ Clock(Text->Minute) + ", " + (Text->Row.empty() ? std::string("no words") : Text->Table + " " + Text->Row)
					+ (Text->Order != 0 ? ", order " + std::to_string(Text->Order) : std::string()) + ".");
			}
		}
		for (const FCard& Card : Log.Cards)
		{
			Lines.push_back("Order " + std::to_string(Card.Order) + ": " + Card.Customer + ", " + Card.Package
				+ (Card.AskedPackage.empty() ? std::string() : " instead of " + Card.AskedPackage) + ", for " + Clock(Card.VisitMinute) + (Card.bOnCredit ? ", on credit. " : ". ")
				+ EndingNames[static_cast<std::size_t>(Card.Ended)] + (Card.Ended != EEnding::Open ? ", " + Dollars(Card.Price) : std::string()) + ".");
		}
		return Lines;
	}
}
