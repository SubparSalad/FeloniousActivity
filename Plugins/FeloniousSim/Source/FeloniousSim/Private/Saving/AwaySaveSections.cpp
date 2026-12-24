// While you're away in the save. See AwaySaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/AwaySaveSections.h"

#include "FieldList.h"

#include <set>

namespace SaveSim
{
	// Raising one of these is fine; lowering it would make saves with more in them fail to load.
	static_assert(AwaySim::MaxHeld >= 16 && AwaySim::MaxOnline >= 64 && AwaySim::MaxDays >= 3650,
		"lowering one of the away rules' sizes breaks saves that hold more");

	// What the model lets a report add up to has to fit what a save holds.
	static_assert(AwaySim::MaxCashTaken <= Limits::HighestCents && AwaySim::MaxBagsTaken <= Limits::HighestCount
		&& static_cast<double>(AwaySim::MaxGramsTaken) <= Limits::HighestNumber, "a report could add up to more than a save holds");

	namespace
	{
		using namespace AwaySim;

		// The latest a server's clock may say: the model holds every time it keeps to this.
		inline constexpr FSec HighestSecond = MaxSecond;
		inline constexpr int HighestHours = MaxDays * 24; // the model counts no hours past this
		inline constexpr int HighestInGameDay = static_cast<int>(Limits::HighestDay);

		// A time or a length of time in real seconds: never below 0.
		template <typename TFields, typename TSeconds>
		void Seconds(TFields& Fields, std::uint16_t Tag, TSeconds& Value)
		{
			Fields.CentsEitherWay(Tag, Value); // any 64-bit whole number, held to its own limits below
			Fields.Check(Value >= 0 && Value <= HighestSecond);
		}

		// Time earlier absences left unrun, kept for the next one: the model counts no more than this.
		template <typename TFields, typename TSeconds>
		void Unrun(TFields& Fields, std::uint16_t Tag, TSeconds& Value)
		{
			Seconds(Fields, Tag, Value);
			Fields.Check(Value <= static_cast<FSec>(MaxDays) * 24 * 60 * 60);
		}

		template <typename TFields, typename TPercent>
		void Percent(TFields& Fields, std::uint16_t Tag, TPercent& Value)
		{
			Fields.Amount(Tag, Value);
			Fields.Check(Value <= 100.f);
		}

		template <typename TFields, typename THeld>
		void HeldFields(TFields& Fields, THeld& Held)
		{
			auto& [Suspect, Type, ApprovedMinute, SignedAt, bSignedOnline, bWaiting, SeenAt, TimeOn, GoneAt] = Held;
			Fields.Must(1);
			Fields.Text(1, Suspect);
			Fields.Named(2, Type, CaseSim::WarrantNames);
			Fields.Minute(3, ApprovedMinute);
			Seconds(Fields, 4, SignedAt);
			Fields.Bool(5, bSignedOnline);
			Fields.Bool(6, bWaiting);
			Seconds(Fields, 7, SeenAt);
			Seconds(Fields, 8, TimeOn);
			Seconds(Fields, 9, GoneAt);
			Fields.Check(!Suspect.empty()); // every warrant is in somebody's case file
		}

		template <typename TFields, typename TReport>
		void ReportFields(TFields& Fields, TReport& Report)
		{
			auto& [bUnread, AwayHours, bVacation, BusinessHours, PoliceHours, bClosed, bDormant, RegularsDriftPercent, TurfLeftPercent, bRaided,
				bFullSearch, CashTaken, BagsTaken, GramsTaken, bGrowTaken, bStashFound] = Report;
			Fields.Bool(1, bUnread);
			Fields.Whole(2, AwayHours, 0, HighestHours);
			Fields.Bool(3, bVacation);
			Fields.Whole(4, BusinessHours, 0, HighestHours);
			Fields.Whole(5, PoliceHours, 0, HighestHours);
			Fields.Bool(6, bClosed);
			Fields.Bool(7, bDormant);
			Percent(Fields, 8, RegularsDriftPercent);
			Percent(Fields, 9, TurfLeftPercent);
			Fields.Bool(10, bRaided);
			Fields.Bool(11, bFullSearch);
			Fields.Cents(12, CashTaken);
			Fields.Count(13, BagsTaken);
			Fields.Amount(14, GramsTaken);
			Fields.Bool(15, bGrowTaken);
			Fields.Bool(16, bStashFound);
		}

		template <typename TFields, typename TAway>
		void AwayFields(TFields& Fields, TAway& Away)
		{
			auto& [Online, LeftAt, LeftDay, SeenAt, SeenDay, BusinessHoursRun, PoliceHoursRun, BusinessCarry, PoliceCarry, Unserved, VacationDays,
				VacationFrom, VacationAgainAt, bRaidedThisAbsence, Held, Report] = Away;
			Fields.Must(1);
			Fields.Must(2);
			Fields.Whole(1, Online, 0, MaxOnline);
			Seconds(Fields, 2, LeftAt);
			Fields.Whole(3, LeftDay, 0, HighestInGameDay);
			Seconds(Fields, 4, SeenAt);
			Fields.Whole(5, SeenDay, 0, HighestInGameDay);
			Fields.Whole(6, BusinessHoursRun, 0, HighestHours);
			Fields.Whole(7, PoliceHoursRun, 0, HighestHours);
			Unrun(Fields, 8, BusinessCarry);
			Unrun(Fields, 9, PoliceCarry);
			Fields.Whole(10, VacationDays, 0, MaxDays);
			Seconds(Fields, 11, VacationFrom);
			Seconds(Fields, 12, VacationAgainAt);
			Fields.Bool(13, bRaidedThisAbsence);
			Fields.List(14, Held, [](auto& Inner, auto& Warrant) { HeldFields(Inner, Warrant); });
			Fields.Object(15, [&Away](auto& Inner) { ReportFields(Inner, Away.Report); });
			Unrun(Fields, 16, Unserved); // the regulars' wait, held to the same length
			if constexpr (TFields::bReading)
			{
				Fields.Check(Held.size() <= static_cast<std::size_t>(MaxHeld));
				std::set<std::string> Suspects;
				for (const FHeld& Waiting : Held)
				{
					Fields.Check(Suspects.insert(Waiting.Suspect).second); // one warrant for each suspect
				}
			}
		}
	}

	FSection WriteAway(const AwaySim::FAway& Away)
	{
		return WriteSectionWith(AwayVersion, Away, [](auto& Fields, auto& Model) { AwayFields(Fields, Model); });
	}

	bool ReadAway(const FSection& Section, AwaySim::FAway& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, AwayVersion, "time away", Out, OutProblem, [](auto& Fields, auto& Model) { AwayFields(Fields, Model); });
	}
}
