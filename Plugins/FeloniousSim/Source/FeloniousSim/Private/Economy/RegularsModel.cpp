// Regulars who remember. See RegularsModel.h for the memory itself, and
// RegularsHooks.h for where the selling model asks it what to do.

#include "Economy/RegularsModel.h"

#include "Economy/BiggerBags.h"
#include "Economy/EconomyModel.h"
#include "RegularsHooks.h"

#include <algorithm>
#include <cmath>

namespace EconomySim
{
	namespace
	{
		// Row names in DT_TrustEvents, in ETrustEvent order.
		const char* const TrustEventNames[TrustEventCount] = {
			"FairWeight", "LightBag", "HeavyBag", "OnTime", "Late", "MissedMeeting", "BetterThanUsual",
			"WorseThanUsual", "PriceBelowUsual", "PriceAboveUsual", "GaveCredit", "RefusedCredit",
			"SoldBadBatch", "SlowReply", "NoReply", "SentAway",
			"LikedSample", "DislikedSample",
			"BroughtLate", "NeverBrought", "LeftTheirDoor"
		};

		// Trust runs from 0 to 100. A unit, not a balance number.
		constexpr double MaxTrust = 100.0;

		// Two prices per gram closer than this are the same price: rounding slack, not a balance number.
		constexpr double SamePriceCentsPerGram = 0.01;
		constexpr double RoundingCents = 50.0; // the most that rounding to whole dollars moves a bag's price

		// The same small random stream as the selling model's (SplitMix64), for the regulars' own dice.
		double RandomUnit(std::uint64_t& State)
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			Mixed ^= Mixed >> 31;
			return static_cast<double>(Mixed >> 11) * (1.0 / 9007199254740992.0);
		}

		// Like DollarsToCents: an amount that isn't a real number, or is past MaxDollars, counts as nothing.
		FCents RoundToDollar(double Cents)
		{
			const double Dollars = Cents / static_cast<double>(CentsPerDollar);
			if (!std::isfinite(Dollars) || std::fabs(Dollars) > MaxDollars)
			{
				return 0;
			}
			return static_cast<FCents>(std::llround(Dollars)) * CentsPerDollar;
		}

		bool HasLine(const std::string& Line)
		{
			return !Line.empty() && Line != "None";
		}

		bool IsCustomer(const FSetup& Setup, int Customer)
		{
			return Customer >= 0 && Customer < static_cast<int>(Setup.Customers.size());
		}

		FRegular& RegularOf(FEconomy& Economy, int Customer)
		{
			return Economy.Regulars[static_cast<size_t>(Customer)];
		}

		const FRegular& RegularOf(const FEconomy& Economy, int Customer)
		{
			return Economy.Regulars[static_cast<size_t>(Customer)];
		}

		double StartingTrust(const FSetup& Setup, int Customer)
		{
			return std::clamp(static_cast<double>(Setup.Customers[static_cast<size_t>(Customer)].StartingTrust), 0.0, MaxTrust);
		}

		// Remembers it, and tells everyone through the event list.
		void Record(FEconomy& Economy, const FSetup& Setup, int Customer, ETrustEvent Event, float Detail, FEvents& OutEvents)
		{
			if (!Setup.Trust.Rule(Event).bLoaded)
			{
				return;
			}
			FRegular& Regular = RegularOf(Economy, Customer);
			const double Before = Regular.Trust;
			const double Change = Remember(Regular, Setup.Trust, Event, Economy.Minute, Detail);
			FEvent Out;
			Out.Type = EEventType::Remembered;
			Out.Minute = Economy.Minute;
			Out.Customer = Customer;
			Out.TrustEvent = Event;
			Out.TrustChange = Change;
			OutEvents.push_back(Out);

			// That was the last straw: a goodbye text, once each time trust falls past the point
			// where they stop texting (WillText), instead of going quiet without a word.
			const double Stops = static_cast<double>(Setup.Trust.Rules.StopsOrderingBelowTrust);
			if (Regular.bIntroduced && Before >= Stops && Regular.Trust < Stops)
			{
				FEvent Goodbye;
				Goodbye.Type = EEventType::StoppedTexting;
				Goodbye.Minute = Economy.Minute;
				Goodbye.Customer = Customer;
				Goodbye.Line = ELine::StopsTexting;
				Regulars::StampLevel(Economy, Setup, Goodbye);
				OutEvents.push_back(Goodbye);
			}
		}

		// Puts a memory's line on the event, with what it is about and its number.
		void SayMemory(const FSetup& Setup, const FMemory& Memory, bool bAtDoor, FEvent& Event)
		{
			const FTrustEventRule& Rule = Setup.Trust.Rule(Memory.Event);
			Event.MemoryLine = bAtDoor ? Rule.DoorLine : Rule.OrderLine;
			Event.TrustEvent = Memory.Event;
			Event.MemoryDetail = Memory.Detail;
		}

		// Puts the line of the memory that colors this moment, if any, on the event.
		void ColorLine(FEconomy& Economy, const FSetup& Setup, int Customer, bool bAtDoor, FEvent& Event)
		{
			FMemory* Memory = LineMemory(RegularOf(Economy, Customer), Setup.Trust, Economy.Minute, bAtDoor);
			if (Memory == nullptr)
			{
				return;
			}
			SayMemory(Setup, *Memory, bAtDoor, Event);
			Regulars::StampLevel(Economy, Setup, Event);
			const int Day = DayOf(Economy.Minute);
			(bAtDoor ? Memory->LastSaidAtDoorDay : Memory->LastSaidInTextDay) = Day;
		}

		// How this regular feels about you at this much trust.
		ETrustLevel LevelAt(const FSetup& Setup, int Customer, double Trust)
		{
			const double Starting = StartingTrust(Setup, Customer);
			if (Trust < Starting - static_cast<double>(Setup.Trust.Rules.WaryBelowStart))
			{
				return ETrustLevel::Wary;
			}
			if (Trust > Starting + static_cast<double>(Setup.Trust.Rules.LoyalAboveStart))
			{
				return ETrustLevel::Loyal;
			}
			return ETrustLevel::None;
		}

		// The friend this regular can send: a customer whose ReferredBy is them and who hasn't been sent yet.
		int FriendToSend(const FEconomy& Economy, const FSetup& Setup, int Customer)
		{
			for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				if (Setup.Customers[static_cast<size_t>(Index)].ReferredBy == Customer && !RegularOf(Economy, Index).bIntroduced)
				{
					return Index;
				}
			}
			return -1;
		}

		// The referrer sends their friend: from a later day the friend may text, starting
		// warmer if the referrer is happy with you, colder if not.
		void Introduce(FEconomy& Economy, const FSetup& Setup, int Referrer, int Friend, int OrderId, ELine Line, FEvents& OutEvents)
		{
			const double ReferrerTrust = RegularOf(Economy, Referrer).Trust;
			FRegular& Sent = RegularOf(Economy, Friend);
			Sent.bIntroduced = true;
			Sent.IntroducedDay = std::max(DayOf(Economy.Minute) + 1, Setup.Customers[static_cast<size_t>(Friend)].FirstDay);
			Sent.Trust = std::clamp(StartingTrust(Setup, Friend)
				+ static_cast<double>(Setup.Trust.Rules.ReferralTrustShare) * (ReferrerTrust - StartingTrust(Setup, Referrer)), 0.0, MaxTrust);
			FEvent Event;
			Event.Type = EEventType::Referred;
			Event.Minute = Economy.Minute;
			Event.OrderId = OrderId;
			Event.Customer = Referrer;
			Event.Friend = Friend;
			Event.Line = Line;
			Regulars::StampLevel(Economy, Setup, Event);
			OutEvents.push_back(Event);
		}
	}

	// -----------------------------------------------------------------------
	// The memory itself

	const char* TrustLevelName(ETrustLevel Level)
	{
		switch (Level)
		{
		case ETrustLevel::Wary:  return "Wary";
		case ETrustLevel::Loyal: return "Loyal";
		case ETrustLevel::None:
		default:                 return "";
		}
	}

	double MemoryDetailInPlainUnits(ETrustEvent Event, float Detail)
	{
		if (!std::isfinite(Detail))
		{
			return 0.0;
		}
		switch (Event)
		{
		case ETrustEvent::FairWeight:
		case ETrustEvent::LightBag:
		case ETrustEvent::HeavyBag:        // grams
		case ETrustEvent::OnTime:
		case ETrustEvent::Late:
		case ETrustEvent::MissedMeeting:
		case ETrustEvent::BroughtLate:
		case ETrustEvent::NeverBrought:
		case ETrustEvent::SlowReply:       // minutes
		case ETrustEvent::BetterThanUsual:
		case ETrustEvent::WorseThanUsual:
		case ETrustEvent::LikedSample:
		case ETrustEvent::DislikedSample:  // the grade's number
			return static_cast<double>(Detail);
		case ETrustEvent::PriceBelowUsual:
		case ETrustEvent::PriceAboveUsual: // cents per gram, as dollars
		case ETrustEvent::GaveCredit:      // cents, as dollars
			return static_cast<double>(Detail) / static_cast<double>(CentsPerDollar);
		default:
			return 0.0;
		}
	}

	const char* TrustEventName(ETrustEvent Event)
	{
		const int Index = static_cast<int>(Event);
		return Index >= 0 && Index < TrustEventCount ? TrustEventNames[Index] : "None";
	}

	bool FindTrustEvent(const std::string& Name, ETrustEvent& OutEvent)
	{
		for (int Index = 0; Index < TrustEventCount; ++Index)
		{
			if (Name == TrustEventNames[Index])
			{
				OutEvent = static_cast<ETrustEvent>(Index);
				return true;
			}
		}
		return false;
	}

	const FTrustEventRule& FTrust::Rule(ETrustEvent Event) const
	{
		static const FTrustEventRule NotLoaded;
		const int Index = static_cast<int>(Event);
		return Index >= 0 && Index < TrustEventCount ? Events[Index] : NotLoaded;
	}

	double MemoryStrength(const FTrust& Trust, const FMemory& Memory, FMinute Now)
	{
		const double HalfLifeMinutes = std::max(1.0, static_cast<double>(Trust.Rule(Memory.Event).HalfLifeDays) * static_cast<double>(MinutesPerDay));
		const double Age = static_cast<double>(std::max<FMinute>(0, Now - Memory.Minute));
		return Memory.Strength * std::exp2(-Age / HalfLifeMinutes);
	}

	double Remember(FRegular& Regular, const FTrust& Trust, ETrustEvent Event, FMinute Now, float Detail)
	{
		const FTrustEventRule& Rule = Trust.Rule(Event);
		if (!Rule.bLoaded)
		{
			return 0.0;
		}
		const double Before = Regular.Trust;
		Regular.Trust = std::clamp(Regular.Trust + static_cast<double>(Rule.TrustChange), 0.0, MaxTrust);

		FMemory Memory;
		Memory.Event = Event;
		Memory.Minute = Now;
		Memory.Strength = std::fabs(static_cast<double>(Rule.TrustChange));
		Memory.Detail = std::isfinite(Detail) ? Detail : 0.f; // a broken number never gets into a memory
		const size_t Capacity = static_cast<size_t>(std::max(0, Trust.Rules.MaxMemories));
		if (Capacity > 0 && Memory.Strength >= static_cast<double>(Trust.Rules.ForgetBelow) && Memory.Strength > 0.0)
		{
			if (Regular.Memories.size() >= Capacity)
			{
				// The faintest goes; between two equally faint, the older.
				size_t Faintest = 0;
				double FaintestStrength = MemoryStrength(Trust, Regular.Memories[0], Now);
				for (size_t Index = 1; Index < Regular.Memories.size(); ++Index)
				{
					const double Strength = MemoryStrength(Trust, Regular.Memories[Index], Now);
					if (Strength < FaintestStrength)
					{
						Faintest = Index;
						FaintestStrength = Strength;
					}
				}
				Regular.Memories.erase(Regular.Memories.begin() + static_cast<std::ptrdiff_t>(Faintest));
			}
			while (Regular.Memories.size() >= Capacity)
			{
				Regular.Memories.erase(Regular.Memories.begin()); // MaxMemories was lowered since: oldest first
			}
			Regular.Memories.push_back(Memory);
		}
		return Regular.Trust - Before;
	}

	void ForgetFaded(FRegular& Regular, const FTrust& Trust, FMinute Now)
	{
		const double Floor = static_cast<double>(Trust.Rules.ForgetBelow);
		Regular.Memories.erase(std::remove_if(Regular.Memories.begin(), Regular.Memories.end(),
			[&Trust, Now, Floor](const FMemory& Memory) { return MemoryStrength(Trust, Memory, Now) < Floor; }),
			Regular.Memories.end());
	}

	FMemory* LineMemory(FRegular& Regular, const FTrust& Trust, FMinute Now, bool bAtDoor)
	{
		const int Day = DayOf(Now);
		FMemory* Best = nullptr;
		double BestStrength = 0.0;
		for (FMemory& Memory : Regular.Memories)
		{
			const FTrustEventRule& Rule = Trust.Rule(Memory.Event);
			if (!HasLine(bAtDoor ? Rule.DoorLine : Rule.OrderLine))
			{
				continue;
			}
			if (Memory.Event == ETrustEvent::GaveCredit && Regular.Owed <= 0)
			{
				continue; // "I'm bringing what I owe you" only while they owe it
			}
			const int LastSaid = bAtDoor ? Memory.LastSaidAtDoorDay : Memory.LastSaidInTextDay;
			if (LastSaid > 0 && Day - LastSaid < std::max(1, Trust.Rules.LineCooldownDays))
			{
				continue;
			}
			const double Strength = MemoryStrength(Trust, Memory, Now);
			if (Strength >= static_cast<double>(Trust.Rules.LineMinStrength) && Strength >= BestStrength)
			{
				Best = &Memory; // later memories win ties: the newest is on their mind
				BestStrength = Strength;
			}
		}
		return Best;
	}

	const FMemory* StrongestMemory(const FRegular& Regular, const FTrust& Trust, FMinute Now)
	{
		const FMemory* Best = nullptr;
		double BestStrength = -1.0;
		for (const FMemory& Memory : Regular.Memories)
		{
			const double Strength = MemoryStrength(Trust, Memory, Now);
			if (Strength >= BestStrength)
			{
				Best = &Memory;
				BestStrength = Strength;
			}
		}
		return Best;
	}

	double WordOfMouth(const FRegular& Regular, const FTrust& Trust, FMinute Now)
	{
		double Sum = 0.0;
		for (const FMemory& Memory : Regular.Memories)
		{
			if (Memory.Strength > 0.0)
			{
				Sum += static_cast<double>(Trust.Rule(Memory.Event).WordOfMouth) * MemoryStrength(Trust, Memory, Now) / Memory.Strength;
			}
		}
		return Sum;
	}

	double TrustScale(double Trust, double Starting, double AtZero, double AtFull)
	{
		const double Value = std::clamp(Trust, 0.0, MaxTrust);
		const double Start = std::clamp(Starting, 0.0, MaxTrust);
		if (Value <= Start)
		{
			return Start > 0.0 ? AtZero + (1.0 - AtZero) * Value / Start : 1.0;
		}
		return Start < MaxTrust ? 1.0 + (AtFull - 1.0) * (Value - Start) / (MaxTrust - Start) : 1.0;
	}

	std::vector<std::string> ValidateTrust(const FTrust& Trust)
	{
		std::vector<std::string> Problems;
		if (!Trust.bEnabled)
		{
			return Problems;
		}
		const FTrustRules& Rules = Trust.Rules;
		const std::string Where = "DT_TrustRules: ";
		const auto AtLeast = [&Problems, &Where](const char* Column, double Value, double Low)
		{
			if (!(Value >= Low))
			{
				Problems.push_back(Where + Column + " must be at least " + std::to_string(static_cast<int>(Low)));
			}
		};
		const auto TrustLevel = [&Problems, &Where](const char* Column, float Value)
		{
			if (!(Value >= 0.f && Value <= 100.f))
			{
				Problems.push_back(Where + Column + " is a trust level, from 0 to 100");
			}
		};
		AtLeast("MaxMemories", Rules.MaxMemories, 1);
		AtLeast("ForgetBelow", static_cast<double>(Rules.ForgetBelow), 0);
		AtLeast("LineMinStrength", static_cast<double>(Rules.LineMinStrength), 0);
		AtLeast("LineCooldownDays", Rules.LineCooldownDays, 1);
		AtLeast("OnTimeMinutes", Rules.OnTimeMinutes, 0);
		AtLeast("WaitingTextMinutes", Rules.WaitingTextMinutes, 0);
		AtLeast("ReplyWithinMinutes", Rules.ReplyWithinMinutes, 0);
		AtLeast("OrdersAtZeroTrust", static_cast<double>(Rules.OrdersAtZeroTrust), 0);
		AtLeast("OrdersAtFullTrust", static_cast<double>(Rules.OrdersAtFullTrust), 0);
		AtLeast("PayAtZeroTrust", static_cast<double>(Rules.PayAtZeroTrust), 0);
		AtLeast("PayAtFullTrust", static_cast<double>(Rules.PayAtFullTrust), 0);
		AtLeast("WalkAwayAtZeroTrust", static_cast<double>(Rules.WalkAwayAtZeroTrust), 0);
		AtLeast("WalkAwayAtFullTrust", static_cast<double>(Rules.WalkAwayAtFullTrust), 0);
		AtLeast("ReferralAtFullTrust", static_cast<double>(Rules.ReferralAtFullTrust), 0);
		TrustLevel("StopsOrderingBelowTrust", Rules.StopsOrderingBelowTrust);
		TrustLevel("TipFromTrust", Rules.TipFromTrust);
		TrustLevel("ReferralFromTrust", Rules.ReferralFromTrust);
		TrustLevel("CreditFromTrust", Rules.CreditFromTrust);
		if (!(Rules.WaryBelowStart >= 0.f && Rules.WaryBelowStart <= 100.f))
		{
			Problems.push_back(Where + "WaryBelowStart is trust points below a regular's StartingTrust, from 0 to 100");
		}
		if (!(Rules.LoyalAboveStart >= 0.f && Rules.LoyalAboveStart <= 100.f))
		{
			Problems.push_back(Where + "LoyalAboveStart is trust points above a regular's StartingTrust, from 0 to 100");
		}
		if (!(Rules.TipChanceAtFullTrust >= 0.f && Rules.TipChanceAtFullTrust <= 1.f))
		{
			Problems.push_back(Where + "TipChanceAtFullTrust is a chance, from 0 to 1");
		}
		if (!(Rules.SickBelowSafety >= 0.f && Rules.SickBelowSafety <= 100.f))
		{
			Problems.push_back(Where + "SickBelowSafety is a Safety score, from 0 to 100 (0: nobody gets sick)");
		}
		AtLeast("SickAfterHours", Rules.SickAfterHours, 0);
		AtLeast("SickDays", Rules.SickDays, 0);
		AtLeast("SampleMinGrams", static_cast<double>(Rules.SampleMinGrams), 0);
		AtLeast("SampleAfterHours", Rules.SampleAfterHours, 0);
		if (!(Rules.ReferralTrustShare >= 0.f && Rules.ReferralTrustShare <= 1.f))
		{
			Problems.push_back(Where + "ReferralTrustShare is a share, from 0 to 1");
		}
		if (!(Rules.TipPercent >= 0.f && Rules.TipPercent <= 100.f))
		{
			Problems.push_back(Where + "TipPercent must be from 0 to 100");
		}
		for (int Index = 0; Index < TrustEventCount; ++Index)
		{
			const FTrustEventRule& Rule = Trust.Events[Index];
			if (!Rule.bLoaded)
			{
				continue;
			}
			const std::string Row = std::string("DT_TrustEvents row ") + TrustEventNames[Index] + ": ";
			if (!(Rule.HalfLifeDays > 0.f))
			{
				Problems.push_back(Row + "HalfLifeDays must be above 0");
			}
			if (!(Rule.TrustChange >= -100.f && Rule.TrustChange <= 100.f))
			{
				Problems.push_back(Row + "TrustChange must be from -100 to 100");
			}
			if (!(Rule.WordOfMouth >= -1.f && Rule.WordOfMouth <= 1.f))
			{
				Problems.push_back(Row + "WordOfMouth must be from -1 to 1");
			}
		}
		return Problems;
	}

	// -----------------------------------------------------------------------
	// Where the selling model asks

	namespace Regulars
	{
		void Start(FEconomy& Economy, const FSetup& Setup, std::uint64_t Seed)
		{
			// A different stream from the economy's, from the same seed.
			Economy.RegularsRandomState = Seed ^ 0xA0761D6478BD642Full;
			Economy.Regulars.assign(Setup.Customers.size(), FRegular());
			for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				FRegular& Regular = RegularOf(Economy, Index);
				Regular = FRegular();
				Regular.Trust = StartingTrust(Setup, Index);
				Regular.bIntroduced = !IsCustomer(Setup, Setup.Customers[static_cast<size_t>(Index)].ReferredBy);
			}
		}

		double OrderRateScale(const FEconomy& Economy, const FSetup& Setup, int Customer)
		{
			if (!Setup.Trust.bEnabled)
			{
				return 1.0;
			}
			const FTrustRules& Rules = Setup.Trust.Rules;
			return std::max(0.0, TrustScale(RegularOf(Economy, Customer).Trust, StartingTrust(Setup, Customer),
				static_cast<double>(Rules.OrdersAtZeroTrust), static_cast<double>(Rules.OrdersAtFullTrust)));
		}

		bool WillText(const FEconomy& Economy, const FSetup& Setup, int Customer, int Day)
		{
			if (!Setup.Trust.bEnabled)
			{
				return true;
			}
			const FRegular& Regular = RegularOf(Economy, Customer);
			if (!Regular.bIntroduced || Regular.bElsewhere || Day < Regular.IntroducedDay || Day < Regular.WellDay)
			{
				return false;
			}
			return Regular.Trust >= static_cast<double>(Setup.Trust.Rules.StopsOrderingBelowTrust);
		}

		bool AsksForCredit(FEconomy& Economy, const FSetup& Setup, int Customer)
		{
			if (!Setup.Trust.bEnabled)
			{
				return false;
			}
			const FCustomer& Row = Setup.Customers[static_cast<size_t>(Customer)];
			FRegular& Regular = RegularOf(Economy, Customer);
			if (Row.AsksForCreditChance <= 0.f || Regular.Owed > 0 || Regular.bAskedCreditThisWeek
				|| Regular.Trust < static_cast<double>(Setup.Trust.Rules.CreditFromTrust))
			{
				return false;
			}
			if (RandomUnit(Economy.RegularsRandomState) >= static_cast<double>(Row.AsksForCreditChance))
			{
				return false;
			}
			Regular.bAskedCreditThisWeek = true;
			return true;
		}

		void PriceScales(const FEconomy& Economy, const FSetup& Setup, int Customer, double& OutPay, double& OutWalkAway)
		{
			OutPay = 1.0;
			OutWalkAway = 1.0;
			if (!Setup.Trust.bEnabled)
			{
				return;
			}
			const FTrustRules& Rules = Setup.Trust.Rules;
			const double Trust = RegularOf(Economy, Customer).Trust;
			const double Start = StartingTrust(Setup, Customer);
			OutPay = std::max(0.0, TrustScale(Trust, Start, static_cast<double>(Rules.PayAtZeroTrust), static_cast<double>(Rules.PayAtFullTrust)));
			OutWalkAway = std::max(0.0, TrustScale(Trust, Start, static_cast<double>(Rules.WalkAwayAtZeroTrust), static_cast<double>(Rules.WalkAwayAtFullTrust)));
		}

		FMinute NextDoorMinute(const FSetup& Setup, const FOrder& Order)
		{
			const int Wait = Setup.Trust.Rules.WaitingTextMinutes;
			if (!Setup.Trust.bEnabled || Order.bWaitingSent || Order.bDoorAnswered || Wait <= 0)
			{
				return Order.LeaveMinute;
			}
			return std::min(Order.LeaveMinute, Order.KnockMinute + Wait);
		}

		bool WaitingTextDue(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order)
		{
			if (!Setup.Trust.bEnabled || Order.bWaitingSent || Order.Status != EOrderStatus::AtDoor)
			{
				return false;
			}
			const FMinute TextAt = NextDoorMinute(Setup, Order);
			return TextAt < Order.LeaveMinute && TextAt <= Economy.Minute;
		}

		void OnOrderTexted(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents)
		{
			if (!Setup.Trust.bEnabled || OutEvents.empty())
			{
				return;
			}
			FEvent& Event = OutEvents.back();
			Event.bOnCredit = Order.bOnCredit;
			if (Order.bOnCredit)
			{
				Event.Line = ELine::AsksCredit;
				return; // the ask is what the text is about
			}
			if (!Order.bFirstOrder && Event.MemoryLine.empty()) // a first text for a bigger bag has its line already
			{
				ColorLine(Economy, Setup, Order.Customer, false, Event);
			}
		}

		void OnKnock(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FEvents& OutEvents)
		{
			Order.KnockMinute = Economy.Minute;
			if (!Setup.Trust.bEnabled || OutEvents.empty())
			{
				return;
			}
			ColorLine(Economy, Setup, Order.Customer, true, OutEvents.back());
		}

		void RecallKnock(const FEconomy& Economy, const FSetup& Setup, FEvent& Knock)
		{
			if (!Setup.Trust.bEnabled || !IsCustomer(Setup, Knock.Customer) || Knock.Customer >= static_cast<int>(Economy.Regulars.size()))
			{
				return;
			}
			const FRegular& Regular = RegularOf(Economy, Knock.Customer);
			double Trust = Regular.Trust;
			for (const FMemory& Memory : Regular.Memories)
			{
				const FTrustEventRule& Rule = Setup.Trust.Rule(Memory.Event);
				if (Memory.Minute >= Knock.Minute)
				{
					// Since the knock, such as how long you took to open the door: take it off again.
					// (In the knock's own minute the knock comes first.)
					Trust -= static_cast<double>(Rule.TrustChange);
				}
				if (Memory.LastSaidAtDoorDay == DayOf(Knock.Minute) && HasLine(Rule.DoorLine))
				{
					SayMemory(Setup, Memory, true, Knock); // nobody comes to the door twice in a day, so it was at this knock
				}
			}
			Knock.TrustLevel = LevelAt(Setup, Knock.Customer, Trust);
		}

		void SendWaitingText(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FEvents& OutEvents)
		{
			Order.bWaitingSent = true;
			FEvent Event;
			Event.Type = EEventType::WaitingAtDoor;
			Event.Minute = Economy.Minute;
			Event.OrderId = Order.Id;
			Event.Customer = Order.Customer;
			Event.Package = Order.Package;
			Event.VisitMinute = Order.VisitMinute;
			Event.Line = ELine::Waiting;
			StampLevel(Economy, Setup, Event);
			OutEvents.push_back(Event);
		}

		void OnNoReply(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents)
		{
			if (Setup.Trust.bEnabled)
			{
				Record(Economy, Setup, Order.Customer, ETrustEvent::NoReply, 0.f, OutEvents);
			}
		}

		void OnGaveUp(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents)
		{
			if (!Setup.Trust.bEnabled || OutEvents.empty())
			{
				return;
			}
			OutEvents.back().Line = ELine::GaveUp;
			StampLevel(Economy, Setup, OutEvents.back());
			const float Waited = static_cast<float>(Economy.Minute - Order.KnockMinute);
			Record(Economy, Setup, Order.Customer, ETrustEvent::MissedMeeting, Waited, OutEvents);
		}

		void OnBroughtIt(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FMinute MinutesLate, FEvents& OutEvents)
		{
			if (Setup.Trust.bEnabled)
			{
				const bool bLate = MinutesLate > 0;
				Record(Economy, Setup, Order.Customer, bLate ? ETrustEvent::BroughtLate : ETrustEvent::OnTime, bLate ? static_cast<float>(MinutesLate) : 0.f, OutEvents);
			}
		}

		void OnNeverBrought(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents)
		{
			if (Setup.Trust.bEnabled)
			{
				const float Waited = static_cast<float>(std::max<FMinute>(0, Economy.Minute - Order.VisitMinute));
				Record(Economy, Setup, Order.Customer, ETrustEvent::NeverBrought, Waited, OutEvents);
			}
		}

		void OnAnswered(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, bool bAccept, FEvents& OutEvents)
		{
			if (!Setup.Trust.bEnabled)
			{
				return;
			}
			if (!bAccept && Order.bOnCredit && !OutEvents.empty())
			{
				OutEvents.back().Line = ELine::CreditRefused;
				OutEvents.back().bOnCredit = true;
			}
			const FMinute Took = Economy.Minute - Order.TextMinute;
			if (Took > static_cast<FMinute>(std::max(0, Setup.Trust.Rules.ReplyWithinMinutes)))
			{
				Record(Economy, Setup, Order.Customer, ETrustEvent::SlowReply, static_cast<float>(Took), OutEvents);
			}
			if (!bAccept && Order.bOnCredit)
			{
				Record(Economy, Setup, Order.Customer, ETrustEvent::RefusedCredit, 0.f, OutEvents);
			}
		}

		void OnDoorAnswered(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents)
		{
			if (!Setup.Trust.bEnabled)
			{
				return;
			}
			const FMinute Waited = Economy.Minute - Order.KnockMinute;
			const bool bOnTime = Waited <= static_cast<FMinute>(std::max(0, Setup.Trust.Rules.OnTimeMinutes));
			Record(Economy, Setup, Order.Customer, bOnTime ? ETrustEvent::OnTime : ETrustEvent::Late, static_cast<float>(Waited), OutEvents);
		}

		void OnSentAway(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents)
		{
			if (Setup.Trust.bEnabled)
			{
				Record(Economy, Setup, Order.Customer, Order.bBringIt ? ETrustEvent::LeftTheirDoor : ETrustEvent::SentAway, 0.f, OutEvents);
			}
		}

		void OnProductSold(FEconomy& Economy, const FSetup& Setup, int Customer, float Safety)
		{
			if (!Setup.Trust.bEnabled || !IsCustomer(Setup, Customer))
			{
				return;
			}
			const FTrustRules& Rules = Setup.Trust.Rules;
			FRegular& Regular = RegularOf(Economy, Customer);
			if (Safety < Rules.SickBelowSafety && !Setup.Customers[static_cast<size_t>(Customer)].bUndercover && Regular.SickMinute <= 0)
			{
				Regular.SickMinute = Economy.Minute + std::max(1, Rules.SickAfterHours) * MinutesPerHour;
			}
		}

		void OnSale(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FCents Price, double WantUsed, float ReferralBonus, FEvents& OutEvents)
		{
			if (!Setup.Trust.bEnabled || !IsCustomer(Setup, Order.Customer))
			{
				return;
			}
			const int Customer = Order.Customer;
			const FCustomer& Row = Setup.Customers[static_cast<size_t>(Customer)];
			FCustomerState& State = Economy.Customers[static_cast<size_t>(Customer)];
			FRegular& Regular = RegularOf(Economy, Customer);
			const FTrustRules& Rules = Setup.Trust.Rules;
			const float OrderedGrams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;

			// The bag: light or heavy exactly when the sale's grumble or thank-you says so.
			const ELine BagLine = !OutEvents.empty() && OutEvents.back().Type == EEventType::SaleCompleted ? OutEvents.back().BagLine : ELine::None;
			ETrustEvent Weight = ETrustEvent::FairWeight;
			if (BagLine == ELine::LightBag)
			{
				Weight = ETrustEvent::LightBag;
			}
			else if (BagLine == ELine::HeavyBag)
			{
				Weight = ETrustEvent::HeavyBag;
			}
			Record(Economy, Setup, Customer, Weight, Order.Bag.Grams, OutEvents);

			// The grade and the price, against last time.
			double PaidPerGram = OrderedGrams > 0.f ? static_cast<double>(Price) / static_cast<double>(OrderedGrams) : 0.0;
			// A bigger bag goes at a share of the price. That is the size's, not a better price from you.
			const int Day = DayOf(Economy.Minute);
			const double Share = static_cast<double>(PriceShareFor(Setup, Customer, Order.Offer.Asked >= 0 ? Order.Offer.Asked : Order.Package, Day));
			if (Share > 0.0 && Share < 1.0)
			{
				PaidPerGram /= Share;
			}
			// Where the size of their bag changes, whole dollars move the price a gram a little. Half a dollar on
			// this bag, and on the last one where bigger bags are on, is the rounding, not a new price, so it is
			// still what they paid last time.
			const bool bBiggerBags = BiggerBagSim::IsOn(BiggerBagSim::RulesOf(Setup.Rules), Day);
			const bool bSizesChange = Order.Offer.Asked >= 0 || bBiggerBags;
			const float UsualGrams = Row.UsualOrder >= 0 && Row.UsualOrder < static_cast<int>(Setup.PackageSizes.size())
				? Setup.PackageSizes[static_cast<size_t>(Row.UsualOrder)].Grams : 0.f;
			if (bSizesChange && Regular.bHasBought && OrderedGrams > 0.f && UsualGrams > 0.f && Share > 0.0
				&& std::abs(PaidPerGram - Regular.LastPaidPerGram) <= RoundingCents / (static_cast<double>(OrderedGrams) * Share)
					+ (bBiggerBags ? RoundingCents / static_cast<double>(UsualGrams) : 0.0) + SamePriceCentsPerGram)
			{
				PaidPerGram = Regular.LastPaidPerGram;
			}
			if (Regular.bHasBought)
			{
				if (Order.Bag.Grade > Regular.LastGrade)
				{
					Record(Economy, Setup, Customer, ETrustEvent::BetterThanUsual, static_cast<float>(Order.Bag.Grade), OutEvents);
				}
				else if (Order.Bag.Grade < Regular.LastGrade)
				{
					Record(Economy, Setup, Customer, ETrustEvent::WorseThanUsual, static_cast<float>(Order.Bag.Grade), OutEvents);
				}
				if (PaidPerGram < Regular.LastPaidPerGram - SamePriceCentsPerGram)
				{
					Record(Economy, Setup, Customer, ETrustEvent::PriceBelowUsual, static_cast<float>(PaidPerGram), OutEvents);
				}
				else if (PaidPerGram > Regular.LastPaidPerGram + SamePriceCentsPerGram)
				{
					Record(Economy, Setup, Customer, ETrustEvent::PriceAboveUsual, static_cast<float>(PaidPerGram), OutEvents);
				}
			}
			Regular.bHasBought = true;
			Regular.LastGrade = Order.Bag.Grade;
			Regular.LastPaidPerGram = PaidPerGram;

			OnProductSold(Economy, Setup, Customer, Order.Bag.Safety);

			if (Order.bOnCredit)
			{
				Record(Economy, Setup, Customer, ETrustEvent::GaveCredit, static_cast<float>(Price), OutEvents);
			}
			else
			{
				// Paid in cash: first what they owe, as far as their money goes...
				const FCents Repaid = std::min(Regular.Owed, std::max<FCents>(0, State.BudgetLeft));
				if (Repaid > 0)
				{
					Regular.Owed -= Repaid;
					State.BudgetLeft -= Repaid;
					Economy.Cash += Repaid;
					Economy.Today.MoneyIn += Repaid;
					Economy.Today.CreditRepaid += Repaid;
					FEvent Event;
					Event.Type = EEventType::CreditRepaid;
					Event.Minute = Economy.Minute;
					Event.OrderId = Order.Id;
					Event.Customer = Customer;
					Event.Amount = Repaid;
					OutEvents.push_back(Event);
				}
				// ...then maybe a tip, once they owe nothing, from money they still have.
				const double TipFrom = static_cast<double>(Rules.TipFromTrust);
				if (Regular.Owed == 0 && Regular.Trust >= TipFrom && Rules.TipChanceAtFullTrust > 0.f)
				{
					const double Into = TipFrom < MaxTrust ? (Regular.Trust - TipFrom) / (MaxTrust - TipFrom) : 1.0;
					const double Chance = static_cast<double>(Rules.TipChanceAtFullTrust) * std::clamp(Into, 0.0, 1.0);
					if (RandomUnit(Economy.RegularsRandomState) < Chance)
					{
						const FCents Tip = std::min(std::max<FCents>(CentsPerDollar,
							RoundToDollar(static_cast<double>(Price) * static_cast<double>(Rules.TipPercent) / 100.0)),
							State.BudgetLeft / CentsPerDollar * CentsPerDollar);
						if (Tip > 0)
						{
							State.BudgetLeft -= Tip;
							Economy.Cash += Tip;
							Economy.Today.MoneyIn += Tip;
							Economy.Today.Tips += Tip;
							FEvent Event;
							Event.Type = EEventType::Tipped;
							Event.Minute = Economy.Minute;
							Event.OrderId = Order.Id;
							Event.Customer = Customer;
							Event.Amount = Tip;
							Event.Line = ELine::Tip;
							StampLevel(Economy, Setup, Event);
							OutEvents.push_back(Event);
						}
					}
				}
			}

			// A friend. ReferralChancePerWeek is spread over the sales of a week, so a regular
			// who buys twice a week gets half the chance each time. Half a bag is half a sale.
			const int Friend = FriendToSend(Economy, Setup, Customer);
			if (Friend >= 0 && Regular.Trust >= static_cast<double>(Rules.ReferralFromTrust))
			{
				const double Weekly = static_cast<double>(Row.ReferralChancePerWeek)
					* std::max(0.0, TrustScale(Regular.Trust, StartingTrust(Setup, Customer), 0.0, static_cast<double>(Rules.ReferralAtFullTrust)))
					+ WordOfMouth(Regular, Setup.Trust, Economy.Minute);
				const double Charm = std::isfinite(ReferralBonus) && ReferralBonus > 0.f ? 1.0 + static_cast<double>(ReferralBonus) : 1.0;
				const double PerSale = std::clamp(WantUsed * Weekly * Charm / std::max(1.0, static_cast<double>(Row.OrdersPerWeek)), 0.0, 1.0);
				if (RandomUnit(Economy.RegularsRandomState) < PerSale)
				{
					Introduce(Economy, Setup, Customer, Friend, Order.Id, ELine::Referral, OutEvents);
				}
			}
		}

		bool TakeSample(FEconomy& Economy, const FSetup& Setup, int Customer, const FBag& Sample)
		{
			if (Setup.Customers[static_cast<size_t>(Customer)].bUndercover)
			{
				return true; // his goes into an evidence bag
			}
			FRegular& Regular = RegularOf(Economy, Customer);
			// A bad sample never becomes a pending one, so a sickness on its way, or one they remember, counts too.
			const bool bRemembersOne = std::any_of(Regular.Memories.begin(), Regular.Memories.end(), [](const FMemory& Memory)
				{ return Memory.Event == ETrustEvent::LikedSample || Memory.Event == ETrustEvent::DislikedSample || Memory.Event == ETrustEvent::SoldBadBatch; });
			if (Regular.SampleMinute > 0 || Regular.SickMinute > 0 || bRemembersOne)
			{
				return false;
			}
			if (Sample.Safety < Setup.Trust.Rules.SickBelowSafety)
			{
				OnProductSold(Economy, Setup, Customer, Sample.Safety);
				return true;
			}
			Regular.SampleMinute = Economy.Minute + std::max(1, Setup.Trust.Rules.SampleAfterHours) * MinutesPerHour;
			Regular.SampleGrade = Sample.Grade;
			return true;
		}

		void TrySamples(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents)
		{
			if (!Setup.Trust.bEnabled)
			{
				return;
			}
			for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				FRegular& Regular = RegularOf(Economy, Index);
				if (Regular.SampleMinute <= 0 || Regular.SampleMinute > Economy.Minute)
				{
					continue;
				}
				Regular.SampleMinute = 0;
				const bool bLiked = !Regular.bHasBought || Regular.SampleGrade >= Regular.LastGrade;
				Record(Economy, Setup, Index, bLiked ? ETrustEvent::LikedSample : ETrustEvent::DislikedSample,
					static_cast<float>(Regular.SampleGrade), OutEvents);
			}
		}

		FMinute NextHomeMinute(const FEconomy& Economy, FMinute Otherwise)
		{
			FMinute Next = Otherwise;
			for (const FRegular& Regular : Economy.Regulars)
			{
				if (Regular.SickMinute > Economy.Minute)
				{
					Next = std::min(Next, Regular.SickMinute);
				}
				if (Regular.SampleMinute > Economy.Minute)
				{
					Next = std::min(Next, Regular.SampleMinute);
				}
			}
			return Next;
		}

		void GetSick(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents)
		{
			if (!Setup.Trust.bEnabled)
			{
				return;
			}
			for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				FRegular& Regular = RegularOf(Economy, Index);
				if (Regular.SickMinute <= 0 || Regular.SickMinute > Economy.Minute)
				{
					continue;
				}
				const auto Order = std::find_if(Economy.Orders.begin(), Economy.Orders.end(),
					[Index](const FOrder& Open) { return Open.Customer == Index; });
				const bool bHasOrder = Order != Economy.Orders.end();
				if (bHasOrder && (Order->Status == EOrderStatus::AtDoor || Order->Status == EOrderStatus::Haggling))
				{
					continue;
				}

				FEvent Event;
				Event.Type = EEventType::GotSick;
				Event.Minute = Economy.Minute;
				Event.Customer = Index;
				Event.Line = ELine::BadBatch;
				StampLevel(Economy, Setup, Event);
				if (bHasOrder)
				{
					if (Order->Status != EOrderStatus::Planned) // you never heard of a planned one
					{
						Event.OrderId = Order->Id;
						Event.Package = Order->Package;
						Event.VisitMinute = Order->VisitMinute;
						Event.Asked = Order->AskPrice;
					}
					Economy.Orders.erase(Order);
				}
				OutEvents.push_back(Event);

				Regular.SickMinute = 0;
				Regular.WellDay = DayOf(Economy.Minute) + std::max(0, Setup.Trust.Rules.SickDays);
				Economy.Today.CustomersSick += 1;
				Record(Economy, Setup, Index, ETrustEvent::SoldBadBatch, 0.f, OutEvents);
			}
		}

		void OnNewDay(FEconomy& Economy, const FSetup& Setup, int NewDay)
		{
			if (!Setup.Trust.bEnabled)
			{
				return;
			}
			const EWeekday Weekday = WeekdayOf(Setup.Rules, NewDay);
			for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				FRegular& Regular = RegularOf(Economy, Index);
				if (Setup.Customers[static_cast<size_t>(Index)].PayDay == Weekday)
				{
					Regular.bAskedCreditThisWeek = false;
				}
				ForgetFaded(Regular, Setup.Trust, Economy.Minute);
			}
		}

		void StampLevel(const FEconomy& Economy, const FSetup& Setup, FEvent& Event)
		{
			if (Event.Line != ELine::None || !Event.MemoryLine.empty())
			{
				Event.TrustLevel = TrustLevelOf(Economy, Setup, Event.Customer);
			}
		}

		std::vector<std::string> Validate(const FSetup& Setup)
		{
			std::vector<std::string> Problems = ValidateTrust(Setup.Trust);
			if (!Setup.Trust.bEnabled)
			{
				return Problems;
			}
			for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Index)];
				const std::string Where = "DT_Customers row " + Customer.Name + ": ";
				if (!(Customer.StartingTrust >= 0.f && Customer.StartingTrust <= 100.f))
				{
					Problems.push_back(Where + "StartingTrust must be from 0 to 100");
				}
				if (!(Customer.ReferralChancePerWeek >= 0.f && Customer.ReferralChancePerWeek <= 1.f))
				{
					Problems.push_back(Where + "ReferralChancePerWeek must be from 0 to 1");
				}
				if (!(Customer.AsksForCreditChance >= 0.f && Customer.AsksForCreditChance <= 1.f))
				{
					Problems.push_back(Where + "AsksForCreditChance must be from 0 to 1");
				}
				if (Customer.ReferredBy == Index)
				{
					Problems.push_back(Where + "ReferredBy can't be themselves");
				}
			}
			return Problems;
		}
	}

	double RecordTrustEvent(FEconomy& Economy, const FSetup& Setup, int Customer, ETrustEvent Event, float Detail, FEvents& OutEvents)
	{
		if (Economy.bEvicted || !Setup.Trust.bEnabled || !IsCustomer(Setup, Customer) || Customer >= static_cast<int>(Economy.Customers.size()))
		{
			return 0.0;
		}
		const size_t Before = OutEvents.size();
		Record(Economy, Setup, Customer, Event, Detail, OutEvents);
		return OutEvents.size() > Before ? OutEvents[Before].TrustChange : 0.0; // the Remembered event (a goodbye may follow it)
	}

	ETrustLevel TrustLevelOf(const FEconomy& Economy, const FSetup& Setup, int Customer)
	{
		if (!Setup.Trust.bEnabled || !IsCustomer(Setup, Customer) || Customer >= static_cast<int>(Economy.Regulars.size()))
		{
			return ETrustLevel::None;
		}
		return LevelAt(Setup, Customer, RegularOf(Economy, Customer).Trust);
	}

	bool IntroduceFriend(FEconomy& Economy, const FSetup& Setup, int Friend, FEvents& OutEvents)
	{
		if (Economy.bEvicted || !Setup.Trust.bEnabled || !IsCustomer(Setup, Friend) || Friend >= static_cast<int>(Economy.Regulars.size()))
		{
			return false;
		}
		const int Referrer = Setup.Customers[static_cast<size_t>(Friend)].ReferredBy;
		if (!IsCustomer(Setup, Referrer) || Referrer >= static_cast<int>(Economy.Regulars.size()) || RegularOf(Economy, Friend).bIntroduced)
		{
			return false;
		}
		Introduce(Economy, Setup, Referrer, Friend, 0, ELine::None, OutEvents);
		return true;
	}

	bool SetElsewhere(FEconomy& Economy, const FSetup& Setup, int Customer, bool bElsewhere)
	{
		if (Economy.bEvicted || !Setup.Trust.bEnabled || !IsCustomer(Setup, Customer) || Customer >= static_cast<int>(Economy.Regulars.size())
			|| RegularOf(Economy, Customer).bElsewhere == bElsewhere)
		{
			return false;
		}
		RegularOf(Economy, Customer).bElsewhere = bElsewhere;
		return true;
	}
}
