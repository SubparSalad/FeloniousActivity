// The road. See RoadModel.h for how it works.

#include "Road/RoadModel.h"

#include <cmath>

namespace RoadSim
{
	namespace
	{
		inline constexpr double MetersPerKm = 1000.0;
		inline constexpr float MaxMeters = 1.0e7f;  // the most one Drive call can add
		inline constexpr float MaxGrams = 1.0e6f;   // the most any one place can hold
		inline constexpr FCents MostCash = 100'000'000'000'000'000; // far past any player: only keeps the cash in a car from adding up past the end of the numbers
		inline constexpr float MaxWindowHours = 168.f;
		inline constexpr FMinute MaxMinute = 1000000000000; // past any clock: keeps sums from overflowing

		float Clamp(float Value, float Low, float High)
		{
			if (!std::isfinite(Value))
			{
				return Low;
			}
			return Value < Low ? Low : (Value > High ? High : Value);
		}

		int ClampInt(int Value, int Low, int High)
		{
			return Value < Low ? Low : (Value > High ? High : Value);
		}

		FMinute Days(int Count)
		{
			return static_cast<FMinute>(Count) * MinutesPerDay;
		}

		// splitmix64, as in the heat model, the case file and the crew: a save stores
		// one number, and a reload can't re-roll a stop.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		// 0 up to (not including) 1.
		float RandomShare(FRoad& Road)
		{
			return static_cast<float>(NextRandom(Road.RandomState) >> 40) / 16777216.f;
		}

		bool Roll(FRoad& Road, float Chance)
		{
			return RandomShare(Road) < Chance;
		}

		FTraveler* TravelerAt(FRoad& Road, int Player)
		{
			return Player >= 0 && Player < MaxPlayers ? &Road.Travelers[Player] : nullptr;
		}

		FVehicle* Find(FRoad& Road, int Id)
		{
			for (FVehicle& Vehicle : Road.Vehicles)
			{
				if (Id > 0 && Vehicle.Id == Id)
				{
					return &Vehicle;
				}
			}
			return nullptr;
		}

		bool BeingStopped(const FTraveler& Traveler)
		{
			return Traveler.Stop.Step != EStep::None;
		}

		// True while an officer has this car pulled over, whoever is driving it.
		bool HeldAtStop(const FRoad& Road, int Vehicle)
		{
			for (const FTraveler& Traveler : Road.Travelers)
			{
				if (BeingStopped(Traveler) && Traveler.Stop.Vehicle == Vehicle)
				{
					return true;
				}
			}
			return false;
		}

		// The row for something the player rides. On foot it's an empty one: no plates, no room.
		const FVehicleRow& RowAt(const FData& Data, int Row)
		{
			static const FVehicleRow OnFoot{};
			return Row >= 0 && Row < ClampInt(Data.VehicleCount, 0, MaxVehicleRows) ? Data.Vehicles[Row] : OnFoot;
		}

		const FVehicleRow& RowOf(const FRoad& Road, const FData& Data, int Vehicle)
		{
			const FVehicle* Found = FindVehicle(Road, Vehicle);
			return RowAt(Data, Found != nullptr ? Found->Row : -1);
		}

		// How far a new part lasts: most go somewhere around their average, a few on
		// the way home from the garage. Below 0 if this part never goes.
		double NewPart(FRoad& Road, const FData& Data, const FVehicle& Vehicle, int Reason)
		{
			const FReasonRow& Row = Data.Reasons[Reason];
			const double PerKm = static_cast<double>(Clamp(Row.ChancePerKm, 0.f, 1.f)) * static_cast<double>(Clamp(RowAt(Data, Vehicle.Row).WearTimes, 0.f, 100.f));
			if (!Row.bActive || Row.Kind != EKind::Fault || !(PerKm > 0.0))
			{
				return -1.0;
			}
			return Vehicle.Meters - std::log(1.0 - static_cast<double>(RandomShare(Road))) / PerKm * MetersPerKm;
		}

		// Product as police weigh it, whatever it's wrapped in.
		float Weight(const FHeld& Held)
		{
			return Clamp(Held.Grams, 0.f, MaxGrams) + Clamp(Held.ProofGrams, 0.f, MaxGrams);
		}

		// Something that isn't just money.
		bool Incriminating(const FHeld& Held)
		{
			return Weight(Held) > 0.f || Held.bTools;
		}

		// A place that is there right now: in this release, and in a car if it needs one.
		bool Exists(const FPlaceRow& Row, bool bInCar)
		{
			return Row.bActive && (bInCar || !Row.bNeedsCar);
		}

		bool AnythingInSight(const FData& Data, const FLoad& Load, bool bInCar)
		{
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				if (Exists(Data.Places[Place], bInCar) && Data.Places[Place].bInSight && Incriminating(Load.At[Place]))
				{
					return true;
				}
			}
			return false;
		}

		bool AnythingOnThem(const FData& Data, const FLoad& Load, bool bInCar)
		{
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				const FPlaceRow& Row = Data.Places[Place];
				if (Exists(Row, bInCar) && (bInCar ? Row.bPatDownInCar : Row.bPatDown) && Incriminating(Load.At[Place]))
				{
					return true;
				}
			}
			return false;
		}

		// Police go through everything they can find and take what isn't allowed. Money
		// beside product goes with it; money on its own only when there is a lot of it.
		void TakeEverything(FRoad& Road, const FData& Data, const FLoad& Load, bool bInCar, FStopEnd& End)
		{
			FCents Cash = 0;
			int CashIn = 0;
			int FoundIn = 0;
			int CostsCar = 0;
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				const FPlaceRow& Row = Data.Places[Place];
				const FHeld& Held = Load.At[Place];
				if (!Exists(Row, bInCar) || (!Incriminating(Held) && Held.Cash <= 0)
					|| (Row.FindChance < 1.f && !Roll(Road, Row.FindChance)))
				{
					continue;
				}
				const int PlaceBit = 1 << Place;
				CostsCar |= Row.bCostsCar ? PlaceBit : 0;
				if (Incriminating(Held))
				{
					FoundIn |= PlaceBit;
					End.Grams += Weight(Held);
					End.bTools = End.bTools || Held.bTools;
				}
				if (Held.Cash > 0)
				{
					CashIn |= PlaceBit;
					Cash = std::min(MostCash, Cash + std::min(MostCash, Held.Cash));
				}
			}
			if (FoundIn != 0 || Cash > Data.Rules.CashQuestion)
			{
				End.Cash = Cash;
				FoundIn |= CashIn;
			}
			End.FoundIn = static_cast<std::uint8_t>(FoundIn);
			End.bLosesCar = (FoundIn & CostsCar) != 0;
		}

		// The stop is over, with or without a search: works out what it cost, and lets
		// the player drive on.
		void FinishStop(FRoad& Road, const FData& Data, FTraveler& Traveler, ESearch Search, const FLoad& Load, FStopEnd& OutEnd)
		{
			FStop& Stop = Traveler.Stop;
			const bool bInCar = RowOf(Road, Data, Stop.Vehicle).bHasPlates;
			OutEnd.bOver = true;
			OutEnd.Reason = Stop.Reason;
			OutEnd.Vehicle = Stop.Vehicle;
			OutEnd.bPlateRun = bInCar;
			OutEnd.bPattedDown = Stop.bPattedDown;
			OutEnd.Search = Search;
			if (Search != ESearch::None)
			{
				Stop.Minutes += Data.Rules.SearchMinutes;
				TakeEverything(Road, Data, Load, bInCar, OutEnd);
			}
			OutEnd.bPassed = OutEnd.FoundIn == 0;
			OutEnd.Minutes = Stop.Minutes;
			if (OutEnd.bPassed)
			{
				// Nothing worse than the ticket. Knowing why you were stopped can save you that too.
				if (Stop.bNamedIt && Data.Reasons[static_cast<int>(Stop.Reason)].Ticket > 0 && Roll(Road, Data.Rules.WarningChance))
				{
					OutEnd.bWarning = true;
					Stop.OnTicket &= ~Bit(Stop.Reason);
				}
				for (int Reason = 0; Reason < ReasonCount; ++Reason)
				{
					const std::uint32_t ReasonBit = Bit(static_cast<EReason>(Reason));
					if ((Stop.OnTicket & ReasonBit) != 0 && Data.Reasons[Reason].Ticket > 0)
					{
						OutEnd.Ticket += Data.Reasons[Reason].Ticket;
						OutEnd.OnTicket |= ReasonBit;
					}
				}
				// On foot and on a bike a pat-down goes through everything they have. In a car it
				// leaves the car, and a dog that smells nothing hasn't looked anywhere.
				if (Stop.bSuspect && (Search != ESearch::None || (Stop.bPattedDown && !bInCar)))
				{
					OutEnd.bClears = true;
					Traveler.NoKnownStopBefore = Road.Minute + Days(Data.Rules.KnownStopAgainDays);
				}
			}
			Stop = FStop{};
		}
	}

	const char* TrustEventName(EArrival Arrival)
	{
		switch (Arrival)
		{
		case EArrival::OnTime:
			return "OnTime";
		case EArrival::Late:
			return "BroughtLate";
		case EArrival::Missed:
			return "NeverBrought";
		default:
			return "None";
		}
	}

	bool IsNight(const FRules& Rules, FMinute Minute)
	{
		const int Hour = HeatSim::HourOfDay(Minute);
		return Rules.NightStartHour > Rules.NightEndHour ? Hour >= Rules.NightStartHour || Hour < Rules.NightEndHour
			: Hour >= Rules.NightStartHour && Hour < Rules.NightEndHour;
	}

	FRoad NewRoad(const FData& Data, std::uint64_t Seed, FMinute Minute)
	{
		// The game hands the run's one seed to every system. The road starts its stream from
		// a number of its own, as heat, the case file and the regulars' memory do, or the
		// officers would follow the selling model's dice roll for roll.
		constexpr std::uint64_t RoadStream = 0x589965CC75374CC3ull;
		FRoad Road;
		if (Data.Rules.bEnabled)
		{
			Road.Minute = Minute;
			Road.RandomState = Seed ^ RoadStream;
		}
		return Road;
	}

	// -----------------------------------------------------------------------
	// Vehicles

	const FVehicle* FindVehicle(const FRoad& Road, int Vehicle)
	{
		for (const FVehicle& Each : Road.Vehicles)
		{
			if (Vehicle > 0 && Each.Id == Vehicle)
			{
				return &Each;
			}
		}
		return nullptr;
	}

	EResult AddVehicle(FRoad& Road, const FData& Data, int Player, int Row, int& OutVehicle)
	{
		OutVehicle = 0;
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		const FVehicleRow& Kind = RowAt(Data, Row);
		if (!Kind.bActive)
		{
			return EResult::NoSuchVehicle;
		}
		if (TravelerAt(Road, Player) == nullptr)
		{
			return EResult::NotNow;
		}
		for (FVehicle& Vehicle : Road.Vehicles)
		{
			if (Vehicle.Id != 0)
			{
				continue;
			}
			Vehicle = FVehicle{};
			Vehicle.Id = Road.NextVehicle++;
			Vehicle.Row = Row;
			Vehicle.TagUntil = Road.Minute + Days(Kind.TagDays);
			Vehicle.InNameOf = Kind.bInYourName ? Player : -1;
			for (int Reason = 0; Reason < ReasonCount; ++Reason)
			{
				const bool bBroken = Reason == Kind.StartsWith;
				Vehicle.Broken |= bBroken ? Bit(static_cast<EReason>(Reason)) : 0u;
				Vehicle.BreaksAt[Reason] = bBroken ? -1.0 : NewPart(Road, Data, Vehicle, Reason);
			}
			OutVehicle = Vehicle.Id;
			return EResult::Done;
		}
		return EResult::Full;
	}

	EResult RemoveVehicle(FRoad& Road, const FData& Data, int Vehicle)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		FVehicle* Found = Find(Road, Vehicle);
		if (Found == nullptr)
		{
			return EResult::NoSuchVehicle;
		}
		if (HeldAtStop(Road, Vehicle))
		{
			return EResult::NotNow;
		}
		*Found = FVehicle{};
		return EResult::Done;
	}

	EResult Drive(FRoad& Road, const FData& Data, int Player, int Vehicle, float Meters, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		FVehicle* Found = Find(Road, Vehicle);
		if (Found == nullptr)
		{
			return EResult::NoSuchVehicle;
		}
		FTraveler* Traveler = TravelerAt(Road, Player);
		if (HeldAtStop(Road, Vehicle) || (Traveler != nullptr && BeingStopped(*Traveler)))
		{
			return EResult::NotNow;
		}
		const float Distance = Clamp(Meters, 0.f, MaxMeters);
		if (Traveler != nullptr)
		{
			Traveler->bDrove = Traveler->bDrove || (Traveler->bOut && Distance > 0.f);
		}
		Found->Meters += static_cast<double>(Distance);
		for (int Reason = 0; Reason < ReasonCount; ++Reason)
		{
			double& BreaksAt = Found->BreaksAt[Reason];
			if (BreaksAt < 0.0 || Found->Meters < BreaksAt)
			{
				continue;
			}
			BreaksAt = -1.0; // broken until it's fixed
			Found->Broken |= Bit(static_cast<EReason>(Reason));
			FEvent Event;
			Event.Type = EEvent::PartBroke;
			Event.Minute = Road.Minute;
			Event.Vehicle = Vehicle;
			Event.Reason = static_cast<EReason>(Reason);
			OutEvents.push_back(Event);
		}
		return EResult::Done;
	}

	EResult Fix(FRoad& Road, const FData& Data, int Player, int Vehicle, EReason What, FCents& OutCost, int& OutMinutes)
	{
		OutCost = 0;
		OutMinutes = 0;
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		FVehicle* Found = Find(Road, Vehicle);
		if (Found == nullptr)
		{
			return EResult::NoSuchVehicle;
		}
		if (TravelerAt(Road, Player) == nullptr)
		{
			return EResult::NotNow;
		}
		const int Reason = static_cast<int>(What);
		if (Reason >= ReasonCount || !Data.Reasons[Reason].bActive)
		{
			return EResult::NothingToFix;
		}
		const FReasonRow& Row = Data.Reasons[Reason];
		// A tag can be renewed once it's close to running out. One that still comes
		// back to a last owner can be put in the player's name any day.
		const bool bTagDue = RowAt(Data, Found->Row).bHasPlates
			&& (Found->InNameOf < 0 || Found->TagUntil <= Road.Minute + Days(Data.Rules.TagWarnDays));
		if (Row.Kind == EKind::Fault && (Found->Broken & Bit(What)) != 0)
		{
			Found->Broken &= ~Bit(What);
			Found->BreaksAt[Reason] = NewPart(Road, Data, *Found, Reason);
		}
		else if (Row.Kind == EKind::Paper && bTagDue)
		{
			const FMinute From = Found->TagUntil > Road.Minute ? Found->TagUntil : Road.Minute;
			Found->TagUntil = From + Days(Data.Rules.TagRenewDays);
			Found->InNameOf = Player;
		}
		else
		{
			return EResult::NothingToFix;
		}
		OutCost = Row.Fix;
		OutMinutes = Row.FixMinutes;
		return EResult::Done;
	}

	std::uint32_t WrongWith(const FRoad& Road, const FData& Data, int Vehicle)
	{
		const FVehicle* Found = FindVehicle(Road, Vehicle);
		std::uint32_t Wrong = 0;
		if (!Data.Rules.bEnabled || Found == nullptr)
		{
			return Wrong;
		}
		for (int Reason = 0; Reason < ReasonCount; ++Reason)
		{
			const FReasonRow& Row = Data.Reasons[Reason];
			const std::uint32_t ReasonBit = Bit(static_cast<EReason>(Reason));
			const bool bWrong = Row.Kind == EKind::Fault ? (Found->Broken & ReasonBit) != 0
				: Row.Kind == EKind::Paper && RowAt(Data, Found->Row).bHasPlates && Found->TagUntil <= Road.Minute;
			Wrong |= Row.bActive && bWrong ? ReasonBit : 0u;
		}
		return Wrong;
	}

	float RoomGrams(const FData& Data, EPlace Place, int VehicleRow)
	{
		const int Index = static_cast<int>(Place);
		const FVehicleRow& Ride = RowAt(Data, VehicleRow);
		if (!Data.Rules.bEnabled || Index >= PlaceCount || !Exists(Data.Places[Index], Ride.bHasPlates) || !(Data.Rules.LitersPer100Grams > 0.f))
		{
			return 0.f;
		}
		const FPlaceRow& Row = Data.Places[Index];
		// 0 liters is as much as the way they travel carries: a car's trunk, a bike's
		// rack and the backpack over it, or the backpack alone.
		const bool bRide = Row.bNeedsCar || (Ride.bActive && !Ride.bHasPlates);
		const float Liters = Row.Liters > 0.f ? Row.Liters : (bRide ? Ride.Liters : Data.WalkLiters);
		return Clamp(Liters, 0.f, MaxGrams) / Data.Rules.LitersPer100Grams * 100.f;
	}

	// -----------------------------------------------------------------------
	// Deliveries

	const FDelivery* FindDelivery(const FRoad& Road, int Order)
	{
		for (const FDelivery& Delivery : Road.Deliveries)
		{
			if (Order > 0 && Delivery.State != EDelivery::None && Delivery.Order == Order)
			{
				return &Delivery;
			}
		}
		return nullptr;
	}

	namespace
	{
		// The delivery for this order, if someone is still waiting for it.
		FDelivery* FindWaiting(FRoad& Road, int Order)
		{
			for (FDelivery& Delivery : Road.Deliveries)
			{
				if (Delivery.State == EDelivery::Waiting && Delivery.Order == Order)
				{
					return &Delivery;
				}
			}
			return nullptr;
		}
	}

	int WaitingCount(const FRoad& Road)
	{
		int Count = 0;
		for (const FDelivery& Delivery : Road.Deliveries)
		{
			Count += Delivery.State == EDelivery::Waiting ? 1 : 0;
		}
		return Count;
	}

	EResult AddDelivery(FRoad& Road, const FData& Data, int Order, int Customer, std::uint32_t Place, FMinute From, float WindowHours)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (Order <= 0)
		{
			return EResult::NoSuchOrder;
		}
		const FMinute Window = std::llround(Clamp(WindowHours, 0.f, MaxWindowHours) * static_cast<float>(MinutesPerHour));
		if (Window <= 0 || From < -MaxMinute || From > MaxMinute || From + Window <= Road.Minute || FindWaiting(Road, Order) != nullptr)
		{
			return EResult::NotNow;
		}
		for (FDelivery& Delivery : Road.Deliveries)
		{
			if (Delivery.State == EDelivery::Waiting)
			{
				continue;
			}
			Delivery.Order = Order;
			Delivery.Customer = Customer;
			Delivery.Place = Place;
			Delivery.From = From;
			Delivery.Until = From + Window;
			Delivery.State = EDelivery::Waiting;
			return EResult::Done;
		}
		return EResult::Full;
	}

	EArrival HandOver(FRoad& Road, const FData& Data, int Player, int Order, int BroughtBy)
	{
		FDelivery* Delivery = Data.Rules.bEnabled ? FindWaiting(Road, Order) : nullptr;
		if (Delivery == nullptr)
		{
			return EArrival::NotExpected;
		}
		FTraveler* const Seller = TravelerAt(Road, Player);
		if (Seller != nullptr && BeingStopped(*Seller))
		{
			return EArrival::NotNow;
		}
		if (Road.Minute < Delivery->From - Data.Rules.EarlyMinutes)
		{
			return EArrival::TooEarly;
		}
		const bool bLate = Road.Minute > Delivery->Until;
		Delivery->State = EDelivery::Done;
		FTraveler* const AtTheWheel = BroughtBy != Player ? TravelerAt(Road, BroughtBy) : nullptr;
		for (FTraveler* Traveler : { Seller, AtTheWheel })
		{
			if (Traveler != nullptr && Traveler->bOut)
			{
				++Traveler->Handed;
				Traveler->Late += bLate ? 1 : 0;
			}
		}
		return bLate ? EArrival::Late : EArrival::OnTime;
	}

	EResult CallOff(FRoad& Road, const FData& Data, int Order, EArrival& OutArrival)
	{
		OutArrival = EArrival::NotExpected;
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		FDelivery* Delivery = FindWaiting(Road, Order);
		if (Delivery == nullptr)
		{
			return EResult::NoSuchOrder;
		}
		Delivery->State = EDelivery::CalledOff;
		OutArrival = Road.Minute >= Delivery->From ? EArrival::Missed : EArrival::NotExpected;
		return EResult::Done;
	}

	EResult LeaveHome(FRoad& Road, const FData& Data, int Player)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		FTraveler* Traveler = TravelerAt(Road, Player);
		if (Traveler == nullptr || Traveler->bOut || BeingStopped(*Traveler))
		{
			return EResult::NotNow;
		}
		Traveler->bOut = true;
		Traveler->LeftAt = Road.Minute;
		Traveler->Handed = 0;
		Traveler->Late = 0;
		Traveler->Stops = 0;
		Traveler->bDrove = false;
		return EResult::Done;
	}

	FRunEnd ComeHome(FRoad& Road, const FData& Data, int Player, bool bScraped)
	{
		FRunEnd End;
		FTraveler* Traveler = TravelerAt(Road, Player);
		if (!Data.Rules.bEnabled || Traveler == nullptr || !Traveler->bOut || BeingStopped(*Traveler))
		{
			End.Result = Data.Rules.bEnabled ? EResult::NotNow : EResult::Off;
			return End;
		}
		Traveler->bOut = false;
		End.Minutes = Road.Minute - Traveler->LeftAt;
		End.Handed = Traveler->Handed;
		End.Late = Traveler->Late;
		End.Stops = Traveler->Stops;
		End.bDrove = Traveler->bDrove;
		End.bClean = End.Handed > 0 && End.Late == 0 && End.Stops == 0 && !bScraped;
		return End;
	}

	void AdvanceTo(FRoad& Road, const FData& Data, FMinute Minute, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		// From one thing that happens to the next, so a week in one call gives the same
		// events, in the same order, as a call a minute.
		while (Road.Minute < Minute)
		{
			FMinute Next = Minute;
			const auto Sooner = [&Next, &Road](FMinute When)
			{
				Next = When > Road.Minute && When < Next ? When : Next;
			};
			for (const FDelivery& Delivery : Road.Deliveries)
			{
				if (Delivery.State == EDelivery::Waiting)
				{
					Sooner(Delivery.From);
					Sooner(Delivery.Until);
					Sooner(Delivery.Until + Data.Rules.LateMinutes + 1);
				}
			}
			for (const FVehicle& Vehicle : Road.Vehicles)
			{
				if (RowAt(Data, Vehicle.Row).bHasPlates)
				{
					Sooner(Vehicle.TagUntil - Days(Data.Rules.TagWarnDays));
					Sooner(Vehicle.TagUntil);
				}
			}
			Road.Minute = Next;

			FEvent Event;
			Event.Minute = Next;
			for (FDelivery& Delivery : Road.Deliveries)
			{
				if (Delivery.State != EDelivery::Waiting)
				{
					continue;
				}
				const bool bGaveUp = Next >= Delivery.Until + Data.Rules.LateMinutes + 1;
				if (Next == Delivery.From || Next == Delivery.Until || bGaveUp)
				{
					Event.Type = bGaveUp ? EEvent::GaveUp : (Next == Delivery.From ? EEvent::WindowOpens : EEvent::RunningLate);
					Event.Order = Delivery.Order;
					Event.Customer = Delivery.Customer;
					Delivery.State = bGaveUp ? EDelivery::Missed : EDelivery::Waiting;
					OutEvents.push_back(Event);
				}
			}
			Event = FEvent{};
			Event.Minute = Next;
			for (const FVehicle& Vehicle : Road.Vehicles)
			{
				if (!RowAt(Data, Vehicle.Row).bHasPlates || (Next != Vehicle.TagUntil && Next != Vehicle.TagUntil - Days(Data.Rules.TagWarnDays)))
				{
					continue;
				}
				Event.Type = Next == Vehicle.TagUntil ? EEvent::TagExpired : EEvent::TagWarning;
				Event.Vehicle = Vehicle.Id;
				OutEvents.push_back(Event);
			}
		}
	}

	// -----------------------------------------------------------------------
	// Stops

	std::uint32_t ReasonsNow(const FRoad& Road, const FData& Data, int Player, const FSeen& Seen)
	{
		if (!Data.Rules.bEnabled || Player < 0 || Player >= MaxPlayers)
		{
			return 0;
		}
		const bool bRiding = FindVehicle(Road, Seen.Vehicle) != nullptr;
		const FVehicleRow& Ride = RowOf(Road, Data, Seen.Vehicle);
		const bool bNight = IsNight(Data.Rules, Road.Minute);
		const std::uint32_t Wrong = WrongWith(Road, Data, Seen.Vehicle);
		std::uint32_t Reasons = 0;
		for (int Index = 0; Index < ReasonCount; ++Index)
		{
			const FReasonRow& Row = Data.Reasons[Index];
			const EReason Reason = static_cast<EReason>(Index);
			if (!Row.bActive || (Row.Applies == EApplies::Ride && !bRiding) || (Row.Applies == EApplies::Car && !Ride.bHasPlates))
			{
				continue;
			}
			bool bTrue = false;
			switch (Reason)
			{
			case EReason::KnownToPolice:
				// On foot and on a bike they know the face; in a car, the plate.
				bTrue = Seen.bSuspect && (Seen.bCarKnown || !Ride.bHasPlates) && Road.Minute >= Road.Travelers[Player].NoKnownStopBefore;
				break;
			case EReason::ExpiredTag:
			case EReason::BrokenTailLight:
			case EReason::BrokenHeadlight:
				bTrue = (Wrong & Bit(Reason)) != 0;
				break;
			case EReason::NoLightsAtNight:
				bTrue = bNight && !Seen.bLightsOn;
				break;
			case EReason::PhoneAtWheel:
				bTrue = Seen.bPhoneInHand;
				break;
			case EReason::Speeding:
				bTrue = Seen.bSpeeding;
				break;
			case EReason::LateNight:
				bTrue = bNight;
				break;
			case EReason::Checkpoint:
				bTrue = Seen.bCheckpoint && Ride.bStoppedAtCheckpoints;
				break;
			case EReason::Count:
				break;
			}
			Reasons |= bTrue ? Bit(Reason) : 0u;
		}
		return Reasons;
	}

	bool MeetPatrol(FRoad& Road, const FData& Data, int Player, const FSeen& Seen)
	{
		FTraveler* Traveler = TravelerAt(Road, Player);
		if (!Data.Rules.bEnabled || Traveler == nullptr || BeingStopped(*Traveler))
		{
			return false;
		}
		const FRules& Rules = Data.Rules;
		const std::uint32_t Reasons = ReasonsNow(Road, Data, Player, Seen);
		const std::uint32_t Covered = Road.Minute < Traveler->NoStopBefore ? Traveler->Ticketed : 0u;
		const bool bNight = IsNight(Rules, Road.Minute);
		for (int Index = 0; Index < ReasonCount; ++Index)
		{
			const FReasonRow& Row = Data.Reasons[Index];
			const EReason Reason = static_cast<EReason>(Index);
			if ((Reasons & ~Covered & Bit(Reason)) == 0 || !Roll(Road, bNight ? Row.ChanceNight : Row.ChanceDay))
			{
				continue;
			}
			FStop& Stop = Traveler->Stop;
			Stop = FStop{};
			Stop.Step = EStep::Window;
			Stop.Reason = Reason;
			Stop.Reasons = Reasons;
			Stop.OnTicket = Bit(Reason);
			Stop.Vehicle = FindVehicle(Road, Seen.Vehicle) != nullptr ? Seen.Vehicle : 0;
			Stop.Minutes = Rules.StopMinutes;
			Stop.Suspicion = Rules.SuspicionStart + (bNight ? Rules.NightSuspicion : 0.f) + (Seen.bSuspect ? Rules.KnownSuspicion : 0.f);
			Stop.bSuspect = Seen.bSuspect;
			++Traveler->Stops;
			Traveler->Ticketed = Covered | Bit(Reason);
			Traveler->NoStopBefore = Road.Minute + static_cast<FMinute>(Rules.StopAgainHours) * MinutesPerHour;
			return true;
		}
		return false;
	}

	float RunSeconds(const FData& Data, int VehicleRow, float Meters, int Legs, int Doors, EPlace Place, float ShareFaster)
	{
		const FVehicleRow* Ride = VehicleRow >= 0 && VehicleRow < ClampInt(Data.VehicleCount, 0, MaxVehicleRows) ? &Data.Vehicles[VehicleRow] : nullptr;
		const float Speed = Ride != nullptr ? Ride->SpeedMps : Data.WalkSpeedMps;
		if (!Data.Rules.bEnabled || !(Speed > 0.f) || Place >= EPlace::Count)
		{
			return 0.f;
		}
		const float Seconds = Clamp(Meters, 0.f, 1.0e7f) / Speed + static_cast<float>(std::max(0, Legs)) * (Ride != nullptr ? Ride->ParkSeconds : 0.f)
			+ static_cast<float>(std::max(0, Doors)) * (Data.Places[static_cast<int>(Place)].HandOverSeconds + Data.Rules.TalkSeconds);
		return Seconds * (1.f - Clamp(ShareFaster, 0.f, 1.f));
	}

	float SmellAtWindow(const FData& Data, const FLoad& Load, bool bInCar)
	{
		float Smell = 0.f;
		for (int Place = 0; Place < PlaceCount; ++Place)
		{
			const FPlaceRow& Row = Data.Places[Place];
			if (!Data.Rules.bEnabled || !Exists(Row, bInCar))
			{
				continue;
			}
			const FHeld& Held = Load.At[Place];
			Smell += (Clamp(Held.Grams, 0.f, MaxGrams) + Clamp(Held.ProofGrams, 0.f, MaxGrams) * Data.Rules.SmellProofShare) * Row.SmellShare;
		}
		return Smell;
	}

	EResult OfficerArrives(FRoad& Road, const FData& Data, int Player, const FLoad& Load, bool bFumbled, FStopEnd& OutEnd)
	{
		OutEnd = FStopEnd{};
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		FTraveler* Traveler = TravelerAt(Road, Player);
		if (Traveler == nullptr || Traveler->Stop.Step != EStep::Window)
		{
			return EResult::NotNow;
		}
		FStop& Stop = Traveler->Stop;
		Stop.Suspicion += bFumbled ? Data.Rules.FumbleSuspicion : 0.f;
		const bool bInCar = RowOf(Road, Data, Stop.Vehicle).bHasPlates;
		if (AnythingInSight(Data, Load, bInCar))
		{
			FinishStop(Road, Data, *Traveler, ESearch::InSight, Load, OutEnd);
		}
		else if (SmellAtWindow(Data, Load, bInCar) >= Data.Rules.SmellLimitGrams)
		{
			FinishStop(Road, Data, *Traveler, ESearch::Smell, Load, OutEnd);
		}
		else
		{
			Stop.Step = EStep::Why;
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				const FHeld& Held = Load.At[Place];
				Stop.Load.At[Place] = { Clamp(Held.Grams, 0.f, MaxGrams), Clamp(Held.ProofGrams, 0.f, MaxGrams),
					std::max<FCents>(0, std::min(MostCash, Held.Cash)), Held.bTools };
			}
		}
		return EResult::Done;
	}

	EResult Answer(FRoad& Road, const FData& Data, int Player, int Row, EReason Named, int Level, FStopEnd& OutEnd)
	{
		OutEnd = FStopEnd{};
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		FTraveler* Traveler = TravelerAt(Road, Player);
		if (Traveler == nullptr || Traveler->Stop.Step < EStep::Why)
		{
			return EResult::NotNow;
		}
		if (Row < 0 || Row >= ClampInt(Data.AnswerCount, 0, MaxAnswers))
		{
			return EResult::NoSuchAnswer;
		}
		FStop& Stop = Traveler->Stop;
		const FLoad Load = Stop.Load; // a copy: ending the stop clears it
		const FRules& Rules = Data.Rules;
		const FAnswerRow& Said = Data.Answers[Row];
		const int Question = static_cast<int>(Stop.Step) - static_cast<int>(EStep::Why);
		const bool bNames = Said.Effect == EEffect::NamesReason;
		if (!Said.bActive || static_cast<int>(Said.Question) != Question || Level < Said.NeedsLevel
			|| (bNames && (Named >= EReason::Count || !Data.Reasons[static_cast<int>(Named)].bActive)))
		{
			return EResult::NoSuchAnswer;
		}
		if (bNames && Named != Stop.Reason)
		{
			// Not that. If it's also true, the officer hadn't noticed it until now.
			Stop.Suspicion += Rules.WrongNameSuspicion;
			// Owning up to something they already had a ticket for adds nothing, and only a ticket
			// keeps a reason from stopping them again: some, such as the hour, cost nothing to name.
			const std::uint32_t Owned = Stop.Reasons & Bit(Named) & ~Traveler->Ticketed;
			Stop.OnTicket |= Owned;
			Traveler->Ticketed |= Data.Reasons[static_cast<int>(Named)].Ticket > 0 ? Owned : 0u;
		}
		else
		{
			Stop.Suspicion += Said.Suspicion;
			Stop.bNamedIt = Stop.bNamedIt || bNames;
		}

		const bool bInCar = RowOf(Road, Data, Stop.Vehicle).bHasPlates;
		if (Stop.Step == EStep::Why)
		{
			Stop.Step = EStep::Where;
		}
		else if (Stop.Step == EStep::Where)
		{
			// Only someone police already suspect is patted down.
			Stop.bPattedDown = Stop.bSuspect;
			if (Stop.bPattedDown && AnythingOnThem(Data, Load, bInCar))
			{
				FinishStop(Road, Data, *Traveler, ESearch::PatDown, Load, OutEnd);
			}
			else if (Roll(Road, Clamp(Stop.Suspicion, 0.f, 100.f) / 100.f))
			{
				Stop.Step = EStep::Look;
			}
			else
			{
				FinishStop(Road, Data, *Traveler, ESearch::None, Load, OutEnd);
			}
		}
		else if (Said.Effect == EEffect::Consents)
		{
			FinishStop(Road, Data, *Traveler, ESearch::Consent, Load, OutEnd);
		}
		else
		{
			// "No" costs time and nothing else, unless they had another reason to send
			// for a dog, or this is the one officer in ten who looks anyway.
			Stop.Minutes += Rules.RefusedMinutes;
			ESearch Search = ESearch::None;
			if (Stop.bSuspect && Rules.DogLimitGrams > 0.f && Roll(Road, Rules.DogChance))
			{
				Stop.Minutes += Rules.DogMinutes;
				Search = SmellAtWindow(Data, Load, bInCar) >= Rules.DogLimitGrams ? ESearch::Dog : ESearch::None;
			}
			else if (Roll(Road, Rules.OverstepChance))
			{
				Search = ESearch::Overstep;
			}
			FinishStop(Road, Data, *Traveler, Search, Load, OutEnd);
		}
		return EResult::Done;
	}

	// -----------------------------------------------------------------------
	// Trips nobody watches

	float PatrolsMet(const FData& Data, float PatrolsPerDay, float BlockMeters, float SpeedMps)
	{
		const FRules& Rules = Data.Rules;
		if (!Rules.bEnabled || !(SpeedMps > 0.f) || !(Rules.PatrolSpeedMps > 0.f))
		{
			return 0.f;
		}
		// A patrol car has its look if it comes within sight of the block while the trip
		// is in it, so the time that counts is the trip's own plus the car's.
		const float Length = Clamp(BlockMeters, 0.f, MaxMeters);
		const float InSight = Length > 0.f ? Length + 2.f * Clamp(Rules.SightMeters, 0.f, MaxMeters) : 0.f;
		const float Minutes = (Length / SpeedMps + InSight / Rules.PatrolSpeedMps) * Rules.MinutesPerRealSecond;
		return Clamp(PatrolsPerDay, 0.f, 1000.f) * Clamp(Minutes, 0.f, static_cast<float>(MinutesPerDay)) / static_cast<float>(MinutesPerDay);
	}

	float StopChance(const FData& Data, std::uint32_t Reasons, float Looks, bool bNight)
	{
		if (!Data.Rules.bEnabled)
		{
			return 0.f;
		}
		float NotStopped = 1.f; // by one officer who has a clear look
		for (int Index = 0; Index < ReasonCount; ++Index)
		{
			const FReasonRow& Row = Data.Reasons[Index];
			if (Row.bActive && (Reasons & Bit(static_cast<EReason>(Index))) != 0)
			{
				NotStopped *= 1.f - Clamp(bNight ? Row.ChanceNight : Row.ChanceDay, 0.f, 1.f);
			}
		}
		return 1.f - std::exp(-Clamp(Looks, 0.f, 1000.f) * (1.f - NotStopped));
	}
}
