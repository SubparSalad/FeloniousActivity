#include "Phone/PhoneFeed.h"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace PhoneSim
{
	const char* SituationOf(EconomySim::ELine Line)
	{
		using EconomySim::ELine;
		switch (Line)
		{
		case ELine::None:          return "";
		case ELine::FirstOrder:    return "FirstOrder";
		case ELine::Order:         return "Order";
		case ELine::Declined:      return "Declined";
		case ELine::DoorHello:     return "DoorHello";
		case ELine::Haggle:        return "Haggle";
		case ELine::MetInMiddle:   return "MetInMiddle";
		case ELine::HeldPays:      return "HeldPays";
		case ELine::HeldLeaves:    return "HeldLeaves";
		case ELine::TooExpensive:  return "TooExpensive";
		case ELine::Thanks:        return "Thanks";
		case ELine::LightBag:      return "LightBag";
		case ELine::HeavyBag:      return "HeavyBag";
		case ELine::RentReminder:  return "RentReminder";
		case ELine::RentTaken:     return "RentTaken";
		case ELine::EvictedPlain:  return "EvictedPlain";
		case ELine::Waiting:       return "Waiting";
		case ELine::GaveUp:        return "GaveUp";
		case ELine::AsksCredit:    return "AsksCredit";
		case ELine::CreditRefused: return "CreditRefused";
		case ELine::Referral:      return "Referral";
		case ELine::Tip:           return "Tip";
		case ELine::StopsTexting:  return "StopsTexting";
		case ELine::NoAnswer:      return "NoAnswer";
		case ELine::BadBatch:      return "BadBatch";
		case ELine::ThinBag:       return "ThinBag";
		case ELine::GotDiscount:   return "GotDiscount";
		case ELine::OfferTakes:    return "OfferTakes";
		case ELine::OfferWaits:    return "OfferWaits";
		case ELine::NoExtra:       return "NoExtra";
		}
		return "";
	}

	namespace
	{
		bool IsCustomer(const FFeed& Feed, int Index)
		{
			return Index >= 0 && static_cast<std::size_t>(Index) < Feed.Setup.Customers.size();
		}

		// The numbers and names that are true as this event happens.
		StorySim::FFacts FactsOf(const EconomySim::FEvent& Event, const FFeed& Feed)
		{
			using EconomySim::ELine;
			using EconomySim::ETrustEvent;
			StorySim::FFacts Facts;
			if (Event.Package >= 0 && static_cast<std::size_t>(Event.Package) < Feed.Setup.PackageSizes.size())
			{
				Facts.Package = Feed.Setup.PackageSizes[static_cast<std::size_t>(Event.Package)].Name;
			}
			FMinute Visit = Event.VisitMinute;
			if (Visit <= 0)
			{
				if (const EconomySim::FOrder* Order = EconomySim::FindOrder(Feed.Economy, Event.OrderId))
				{
					Visit = Order->VisitMinute;
				}
			}
			if (Visit > 0)
			{
				Facts.Visit = Visit;
			}
			if (Event.Bill >= 0)
			{
				Facts.Rent = Event.Amount;
				Facts.RentDay = EconomySim::DayOf(Event.Minute) + 1; // the reminder comes the day before
			}
			else if (Event.Amount > 0)
			{
				Facts.Price = Facts.Offer = Facts.Middle = Event.Amount;
			}
			Facts.PerGram = Feed.Economy.PricePerGram;
			if (Event.Grams > 0.f)
			{
				Facts.Grams = Event.Grams;
			}
			if (Event.TrustEvent == ETrustEvent::LightBag || Event.TrustEvent == ETrustEvent::HeavyBag)
			{
				Facts.RememberedGrams = Event.MemoryDetail;
			}
			else if (Event.TrustEvent == ETrustEvent::Late || Event.TrustEvent == ETrustEvent::SlowReply)
			{
				Facts.RememberedMinutes = static_cast<int>(Event.MemoryDetail);
			}
			if (!Feed.ProductName.empty())
			{
				Facts.ProductName = Feed.ProductName;
			}
			return Facts;
		}

		// A line for the moment, from the rows of this channel. The one the memory asks for comes first.
		StorySim::FSaid Pick(const EconomySim::FEvent& Event, EconomySim::ELine Line, const std::string& Speaker, const FFeed& Feed,
			const std::string& Instead, const char* Channel = "Text")
		{
			StorySim::FMoment Moment;
			Moment.Speaker = Speaker;
			Moment.Channel = Channel;
			Moment.Feeling = Event.TrustLevel;
			Moment.bBeenBefore = IsCustomer(Feed, Event.Customer)
				&& static_cast<std::size_t>(Event.Customer) < Feed.Economy.Customers.size()
				&& Feed.Economy.Customers[static_cast<std::size_t>(Event.Customer)].Visits > 1;
			Moment.Values = StorySim::ValuesOf(FactsOf(Event, Feed));
			// Someone with no words for a first order says what they'd say for any other.
			const std::string Plainly = Line == EconomySim::ELine::FirstOrder ? "Order" : "";
			for (const std::string& Situation : { Instead, std::string(SituationOf(Line)), Plainly })
			{
				if (Situation.empty())
				{
					continue;
				}
				Moment.Situation = Situation;
				if (!Feed.Lines.Candidates(Moment).empty())
				{
					return Feed.Lines.Say(Moment, Feed.Roll ? Feed.Roll() : 0.0);
				}
			}
			return {};
		}

		FText TextOf(StorySim::FSaid Said, const std::string& Thread, FMinute Minute, int Order)
		{
			FText Text;
			Text.Thread = Thread;
			Text.Minute = Minute;
			Text.Table = "DT_Barks";
			Text.Row = std::move(Said.Row);
			Text.Values = std::move(Said.Values);
			Text.Order = Order;
			return Text;
		}
	}

	StorySim::FSaid SayAtDoor(const EconomySim::FEvent& Event, EconomySim::ELine Line, const FFeed& Feed)
	{
		if (!IsCustomer(Feed, Event.Customer))
		{
			return {};
		}
		return Pick(Event, Line, Feed.Setup.Customers[static_cast<std::size_t>(Event.Customer)].Name, Feed,
			Line == Event.Line ? Event.MemoryLine : std::string(), "Door");
	}

	int Hear(FLog& Log, const EconomySim::FEvents& Events, const FFeed& Feed)
	{
		using EconomySim::EEventType;
		using EconomySim::ELine;
		int Arrived = 0;
		for (const EconomySim::FEvent& Event : Events)
		{
			Heard(Log, Event, Feed.Setup, Feed.Economy.PricePerGram);
			const std::string Thread = IsCustomer(Feed, Event.Customer)
				? Feed.Setup.Customers[static_cast<std::size_t>(Event.Customer)].Name
				: std::string(LandlordThread);
			const bool bOrderText = Event.Type == EEventType::OrderTexted;
			const bool bAboutOrder = bOrderText || Event.bByText || Event.Type == EEventType::WaitingAtDoor;

			if (Event.Line != ELine::None || !Event.MemoryLine.empty())
			{
				StorySim::FSaid Said = Pick(Event, Event.Line, Thread, Feed, Event.MemoryLine);
				// An order with no words for it still needs its card, so that it can be answered.
				if (!Said.Row.empty() || bOrderText)
				{
					FText Text = TextOf(std::move(Said), Thread, Event.Minute, bAboutOrder ? Event.OrderId : 0);
					// Their answer to your no comes while you're looking at the thread.
					Text.bRead = Event.Type == EEventType::OrderDeclined;
					Arrived += Text.bRead ? 0 : 1;
					AddText(Log, std::move(Text));
				}
			}

			// What they think of the bag once they've weighed it at home, a little later. Not when
			// they already paid for what the scale said, at the door.
			const bool bPaidByWeight = Event.Offer == HaggleSim::EOpenOffer::ThinBag && Event.Line != ELine::HeldPays;
			if (Event.BagLine != ELine::None && !bPaidByWeight)
			{
				const std::string AtHome = Event.bFoundAtHome ? "LightBagHome" : "";
				StorySim::FSaid Said = Pick(Event, Event.BagLine, Thread, Feed, AtHome);
				if (!Said.Row.empty())
				{
					SendLater(Log, TextOf(std::move(Said), Thread, Event.Minute + Feed.BagTextDelay, 0));
				}
			}
		}
		return Arrived;
	}
}
