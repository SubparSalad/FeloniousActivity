// The places in the save. See PropertySaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/PropertySaveSections.h"

#include "FieldList.h"

#include <set>

namespace SaveSim
{
	namespace
	{
		using namespace PropertySim;
		using FPlaceNames = std::vector<std::string>;

		constexpr int LastDay = static_cast<int>(Limits::HighestDay);

		const char* RoomNameAt(std::size_t Index) { return RoomNames[Index]; }

		template <typename TFields, typename TPlace>
		void PlaceFields(TFields& Fields, TPlace& Place, const FPlaceNames& Names)
		{
			auto& [Row, Hold, SinceDay, Deposit, bHoles, Rooms, Searches, NextBillDay, Owed, LateSinceDay, bFeeAdded, OutDay, LoanLeft, LoanPerWeek,
				bStreetMoney, NotBeforeDay] = Place;
			Fields.Row(1, Row, Names);
			Fields.Named(2, Hold, HoldNames);
			Fields.Whole(3, SinceDay, 0, LastDay);
			Fields.Cents(4, Deposit);
			Fields.Bool(5, bHoles);
			Fields.NamedBits(6, Rooms, RoomCount, &RoomNameAt);
			Fields.Whole(7, Searches, 0, Limits::HighestCount);
			Fields.Whole(8, NextBillDay, 0, LastDay);
			Fields.Cents(9, Owed);
			Fields.Whole(10, LateSinceDay, 0, LastDay);
			Fields.Bool(11, bFeeAdded);
			Fields.Whole(12, OutDay, 0, LastDay);
			Fields.Cents(13, LoanLeft);
			Fields.Cents(14, LoanPerWeek);
			Fields.Bool(15, bStreetMoney);
			Fields.Whole(16, NotBeforeDay, 0, LastDay);
			if constexpr (TFields::bReading)
			{
				Fields.Check((Owed > 0) == (LateSinceDay > 0));                             // what is owed was due on some day
				Fields.Check(LoanLeft == 0 || LoanPerWeek > 0);                             // a bank wants its loan back...
				Fields.Check(!Fields.KnowsEveryName() || Hold == EHold::Owned || LoanPerWeek == 0); // ...and lends to an owner
			}
		}

		template <typename TFields, typename TProperty>
		void PropertyFields(TFields& Fields, TProperty& Property, const FPlaceNames& Names)
		{
			auto& [Minute, Places, Home, InsideUntilDay, PayThisWeek, ProvenPay] = Property;
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.List(2, Places, [&Names](auto& Inner, auto& Place) { PlaceFields(Inner, Place, Names); });
			Fields.RowOrNone(3, Home, Names);
			Fields.Whole(4, InsideUntilDay, 0, LastDay);
			Fields.Cents(5, PayThisWeek);
			Fields.List(6, ProvenPay, [](auto& Inner, auto& Week) { Inner.Cents(1, Week); });
			if constexpr (TFields::bReading)
			{
				std::set<int> Seen;
				for (const FPlace& Place : Places)
				{
					Fields.Check(Seen.insert(Place.Row).second); // no place twice
				}
				Home = Has(Property, Home) ? Home : -1; // nobody lives in a place they don't have
			}
		}
	}

	FSection WriteProperty(const PropertySim::FProperty& Property, const std::vector<std::string>& PlaceNames)
	{
		return WriteSectionWith(PropertyVersion, Property, [&PlaceNames](auto& Fields, auto& Model) { PropertyFields(Fields, Model, PlaceNames); });
	}

	bool ReadProperty(const FSection& Section, const std::vector<std::string>& PlaceNames, PropertySim::FProperty& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, PropertyVersion, "list of your places", Out, OutProblem,
			[&PlaceNames](auto& Fields, auto& Model) { PropertyFields(Fields, Model, PlaceNames); });
	}
}
