// The road in the save. See RoadSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/RoadSaveSections.h"

#include "FieldList.h"

#include <algorithm>
#include <set>

namespace SaveSim
{
	// Raising one of these is fine; lowering it would make saves with more in them fail to load.
	static_assert(RoadSim::MaxVehicles >= 8 && RoadSim::MaxDeliveries >= 48 && RoadSim::MaxPlayers >= 4,
		"lowering one of the road's sizes breaks saves that hold more");

	namespace
	{
		using namespace RoadSim;

		const char* ReasonNameAt(std::size_t Index) { return ReasonNames[Index]; }

		template <typename TFields, typename TVehicle>
		void VehicleFields(TFields& Fields, TVehicle& Vehicle, const FRoadNames& Names)
		{
			auto& [Id, Row, Broken, Meters, BreaksAt, TagUntil, InNameOf] = Vehicle;
			Fields.Count(1, Id);
			Fields.Row(2, Row, Names.Vehicles);
			Fields.NamedBits(3, Broken, ReasonCount, &ReasonNameAt);
			Fields.Amount(4, Meters);
			Fields.NamedAmounts(5, BreaksAt, ReasonNames, -1.0); // below 0 for a part that never goes, as one newer than the save does
			Fields.Minute(6, TagUntil);
			Fields.Whole(7, InNameOf, -1, MaxPlayers - 1);
		}

		template <typename TFields, typename TDelivery>
		void DeliveryFields(TFields& Fields, TDelivery& Delivery, const FRoadNames& Names)
		{
			auto& [Order, Customer, Place, From, Until, State] = Delivery;
			Fields.Count(1, Order);
			Fields.Row(2, Customer, Names.Customers);
			Fields.Bits(3, Place);
			Fields.MinuteEitherWay(4, From); // a window can have opened before the run began
			Fields.MinuteEitherWay(5, Until);
			Fields.Named(6, State, DeliveryNames);
		}

		template <typename TFields, typename THeld>
		void HeldFields(TFields& Fields, THeld& Held)
		{
			auto& [Grams, ProofGrams, Cash, bTools] = Held;
			Fields.Amount(1, Grams);
			Fields.Amount(2, ProofGrams);
			Fields.Cents(3, Cash);
			Fields.Bool(4, bTools);
		}

		template <typename TFields, typename TLoad>
		void LoadFields(TFields& Fields, TLoad& Load)
		{
			auto& [At] = Load;
			Fields.Slots(1, At, [](const FHeld& Held) { return Held.Grams > 0.f || Held.ProofGrams > 0.f || Held.Cash > 0 || Held.bTools; },
				[](auto& Inner, auto& Held) { HeldFields(Inner, Held); });
		}

		template <typename TFields, typename TStop>
		void StopFields(TFields& Fields, TStop& Stop)
		{
			auto& [Step, Reason, Reasons, OnTicket, Vehicle, Minutes, Suspicion, bSuspect, bNamedIt, bPattedDown, Load] = Stop;
			Fields.Named(1, Step, StepNames);
			Fields.Named(2, Reason, ReasonNames); // missing for none
			Fields.NamedBits(3, Reasons, ReasonCount, &ReasonNameAt);
			Fields.NamedBits(4, OnTicket, ReasonCount, &ReasonNameAt);
			Fields.Count(5, Vehicle);
			Fields.Minute(6, Minutes);
			Fields.Number(7, Suspicion);
			Fields.Bool(8, bSuspect);
			Fields.Bool(9, bNamedIt);
			Fields.Bool(10, bPattedDown);
			// A save from before the stop kept its load would read as carrying nothing. No build has written one.
			Fields.Object(11, [&Load](auto& Inner) { LoadFields(Inner, Load); });
			Fields.CheckNames(Step == EStep::None || Reason != EReason::Count); // there is no stop without a reason: ending it looks that up
		}

		template <typename TFields, typename TTraveler>
		void TravelerFields(TFields& Fields, TTraveler& Traveler)
		{
			auto& [bOut, LeftAt, Handed, Late, Stops, bDrove, Stop, NoStopBefore, NoKnownStopBefore, Ticketed] = Traveler;
			Fields.Bool(1, bOut);
			Fields.Minute(2, LeftAt);
			Fields.Count(3, Handed);
			Fields.Count(4, Late);
			Fields.Count(5, Stops);
			Fields.Bool(6, bDrove);
			Fields.ObjectOrNone(7, Stop, [](auto& Inner, auto& One) { StopFields(Inner, One); }); // a reason the game no longer has ends the stop
			Fields.Minute(8, NoStopBefore);
			Fields.Minute(9, NoKnownStopBefore);
			// Of its own, so a reason the game no longer has is forgotten and the player stays.
			Fields.ObjectOrNone(10, Ticketed, [](auto& Inner, auto& Bits) { Inner.NamedBits(1, Bits, ReasonCount, &ReasonNameAt); });
		}

		template <typename TFields, typename TRoad>
		void RoadFields(TFields& Fields, TRoad& Road, const FRoadNames& Names)
		{
			auto& [Minute, RandomState, Vehicles, NextVehicle, Deliveries, Travelers] = Road;
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.Bits(2, RandomState);
			Fields.Slots(3, Vehicles, [](const FVehicle& Vehicle) { return Vehicle.Id > 0; },
				[&Names](auto& Inner, auto& Vehicle) { VehicleFields(Inner, Vehicle, Names); });
			Fields.Count(4, NextVehicle);
			Fields.Slots(5, Deliveries, [](const FDelivery& Delivery) { return Delivery.State != EDelivery::None; },
				[&Names](auto& Inner, auto& Delivery) { DeliveryFields(Inner, Delivery, Names); });
			Fields.Slots(6, Travelers, [](const FTraveler&) { return true; }, [](auto& Inner, auto& Traveler) { TravelerFields(Inner, Traveler); });
			if constexpr (TFields::bReading)
			{
				std::set<int> Seen;
				for (const FVehicle& Vehicle : Vehicles)
				{
					Fields.Check(Vehicle.Id == 0 || Seen.insert(Vehicle.Id).second); // no car twice
					NextVehicle = std::max(NextVehicle, Vehicle.Id + 1); // and a new one never takes the number of one still here
				}
			}
		}
	}

	FSection WriteRoad(const RoadSim::FRoad& Road, const FRoadNames& Names)
	{
		return WriteSectionWith(RoadVersion, Road, [&Names](auto& Fields, auto& Model) { RoadFields(Fields, Model, Names); });
	}

	bool ReadRoad(const FSection& Section, const FRoadNames& Names, RoadSim::FRoad& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, RoadVersion, "road", Out, OutProblem,
			[&Names](auto& Fields, auto& Model) { RoadFields(Fields, Model, Names); });
	}
}
