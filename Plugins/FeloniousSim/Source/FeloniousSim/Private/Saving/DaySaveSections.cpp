// The day's notes and the phone in the save. See DaySaveSections.h.
//
// The field numbers are written into save files: never change or reuse a number.
//
// If a line with brackets fails to compile, a value was added to that struct: name it there,
// then save it with a new number.

#include "Saving/DaySaveSections.h"

#include "FieldList.h"

namespace SaveSim
{
	namespace
	{
		template <typename TFields, typename TDay>
		void NotesFields(TFields& Fields, TDay& Day)
		{
			auto& [WokeDay, TipBurnBefore, LegginessBefore, bWokeSoaked, bWatered, bPlantDied, bShorted, bRentPaid] = Day;
			Fields.Must(1); // read as day 1, a player up since day 5 would pass out days ago, or never
			Fields.Whole(1, WokeDay, 1, static_cast<int>(Limits::HighestDay));
			// Copies of the plant's own two numbers, so whatever the pot's section may hold, these may too.
			Fields.Number(2, TipBurnBefore);
			Fields.Number(3, LegginessBefore);
			Fields.Bool(4, bWokeSoaked);
			Fields.Bool(5, bWatered);
			Fields.Bool(6, bPlantDied);
			Fields.Bool(7, bShorted);
			Fields.Bool(8, bRentPaid);
		}

		template <typename TFields, typename TPhone>
		void PhoneFields(TFields& Fields, TPhone& Phone)
		{
			auto& [bLit, BuzzesLeft, NextBuzz] = Phone;
			Fields.Bool(1, bLit);
			Fields.Count(2, BuzzesLeft);
			Fields.Minute(3, NextBuzz);
		}

		template <typename TFields, typename TCloset>
		void ClosetFields(TFields& Fields, TCloset& Closet)
		{
			auto& [bDoorOpen, bSwitchOn, bLitThisHour, LampOnHour, LampOffHour] = Closet;
			Fields.Bool(1, bDoorOpen);
			Fields.Bool(2, bSwitchOn);
			Fields.Bool(3, bLitThisHour);
			Fields.Whole(4, LampOnHour, 0, 23);
			Fields.Whole(5, LampOffHour, 0, 23);
		}

		template <typename TFields, typename TSave>
		void DayFields(TFields& Fields, TSave& Save)
		{
			auto& [Day, Phone, Closet] = Save;
			Fields.Must(1);
			Fields.Object(1, [&Day](auto& Inner) { NotesFields(Inner, Day); });
			Fields.Object(2, [&Phone](auto& Inner) { PhoneFields(Inner, Phone); });
			const DaySim::FCloset Untouched;
			if (TFields::bReading || Closet.bDoorOpen || !Closet.bSwitchOn || Closet.bLitThisHour || Closet.LampOnHour != Untouched.LampOnHour
				|| Closet.LampOffHour != Untouched.LampOffHour) // left out while nobody has touched it, as in saves made before it
			{
				Fields.Object(3, [&Closet](auto& Inner) { ClosetFields(Inner, Closet); });
			}
		}
	}

	FSection WriteDay(const FDaySave& Day)
	{
		return WriteSectionWith(DayVersion, Day, [](auto& Fields, auto& Model) { DayFields(Fields, Model); });
	}

	bool ReadDay(const FSection& Section, FDaySave& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, DayVersion, "record of the day", Out, OutProblem, [](auto& Fields, auto& Model) { DayFields(Fields, Model); });
	}

	FDaySave DayWhenMissing(DaySim::FMinute Now)
	{
		FDaySave Save;
		Save.Day = DaySim::FirstDay(Now);
		return Save;
	}

	bool DayFitsClock(const FDaySave& Day, DaySim::FMinute Now, const DaySim::FHours& Hours)
	{
		return Day.Day.WokeDay <= EconomySim::DayOf(Now) && Now <= DaySim::PassOutMinute(Day.Day.WokeDay, Hours);
	}
}
