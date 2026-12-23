// The crew in the save. See CrewSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/CrewSaveSections.h"

#include "FieldList.h"

#include <algorithm>
#include <set>

namespace SaveSim
{
	// Raising one of these is fine; lowering it would make saves with more in them fail to load.
	static_assert(CrewSim::MaxWorkers >= 32 && CrewSim::MaxPlaces >= 64, "lowering one of the crew's sizes breaks saves that hold more");
	static_assert(CrewSim::MaxHires <= 64, "HiredOnce keeps one bit per DT_CrewHires row in 64 bits");

	namespace
	{
		using namespace CrewSim;

		// A crew's wages for a week are added up, so one wage stops well short of the most cash there can be.
		inline constexpr std::int64_t HighestWage = Limits::HighestCents / 1000;

		template <typename TFields, typename TWorker>
		void WorkerFields(TFields& Fields, TWorker& Worker, const std::vector<std::string>& HireNames)
		{
			auto& [Id, Hire, Role, Status, Left, RandomState, Post, AvailableFrom, ShiftStartHour, WorkDays, WorkWaiting, ShiftsThisWeek, Wage,
				Asking, Earned, Due, DaysLate, bOnPayroll,
				bCashForDue, bCashForWeek, Xp, MaxSkill, Loyalty, BaseLoyalty, Nerve, Reliability, Honesty, Knows, Met,
				bUndercover, bInformant, NextReportAt, HeldUntil, bLawyer, LeftAt, bAngry, Handled, Short, Skimmed] = Worker;
			Fields.Count(1, Id);
			Fields.Row(2, Hire, HireNames);
			Fields.Named(3, Role, RoleNames);
			Fields.Named(4, Status, StatusNames);
			Fields.Named(5, Left, LeftNames);
			Fields.Bits(6, RandomState);
			Fields.Bits(7, Post);
			Fields.Minute(8, AvailableFrom);
			Fields.Whole(9, ShiftStartHour, 0, HeatSim::HoursPerDay - 1);
			Fields.Bits(10, WorkDays);
			Fields.Number(11, WorkWaiting); // below 0 for as much as they can do
			Fields.Count(12, ShiftsThisWeek);
			Fields.Cents(13, Wage);
			Fields.Cents(14, Asking);
			Fields.Cents(15, Earned);
			Fields.Cents(16, Due);
			Fields.Count(17, DaysLate);
			Fields.Bool(18, bOnPayroll);
			Fields.Amount(19, Xp);
			Fields.Count(20, MaxSkill);
			Fields.Amount(21, Loyalty);
			Fields.Amount(22, BaseLoyalty);
			Fields.Amount(23, Nerve);
			Fields.Amount(24, Reliability);
			Fields.Amount(25, Honesty);
			Fields.Share(26, Knows);
			Fields.Bits(27, Met);
			Fields.Bool(28, bUndercover);
			Fields.Bool(29, bInformant);
			Fields.Minute(30, NextReportAt);
			Fields.Minute(31, HeldUntil);
			Fields.Bool(32, bLawyer);
			Fields.Minute(33, LeftAt);
			Fields.Bool(34, bAngry);
			Fields.Amount(35, Handled);
			Fields.Amount(36, Short);
			Fields.Amount(37, Skimmed);
			if (TFields::bReading || Worker.bCashForDue) // left out while no cash, as in saves made before it
			{
				Fields.Bool(38, Worker.bCashForDue);
			}
			if (TFields::bReading || Worker.bCashForWeek)
			{
				Fields.Bool(39, Worker.bCashForWeek);
			}
			Fields.Check(Id > 0 && Wage <= HighestWage && Asking <= HighestWage);
		}

		template <typename TFields, typename TPlace>
		void PlaceFields(TFields& Fields, TPlace& Place)
		{
			auto& [Post, QuietWorkers] = Place;
			Fields.Bits(1, Post);
			Fields.Count(2, QuietWorkers);
		}

		template <typename TFields, typename TCrew>
		void CrewFields(TFields& Fields, TCrew& Crew, const std::vector<std::string>& HireNames)
		{
			auto& [Minute, Seed, Workers, NextId, HiredOnce, Places, bBossAway, PolicePressure] = Crew;
			Fields.Must(1);
			Fields.Minute(1, Minute);
			Fields.Bits(2, Seed);
			Fields.Slots(3, Workers, [](const FWorker& Worker) { return Worker.Status != EStatus::None; },
				[&HireNames](auto& Inner, auto& Worker) { WorkerFields(Inner, Worker, HireNames); });
			Fields.Count(4, NextId);
			Fields.NamedBits(5, HiredOnce, std::min(HireNames.size(), static_cast<std::size_t>(MaxHires)),
				[&HireNames](std::size_t Index) { return HireNames[Index]; });
			Fields.Slots(6, Places, [](const FPlace& Place) { return Place.QuietWorkers >= 0; },
				[](auto& Inner, auto& Place) { PlaceFields(Inner, Place); });
			Fields.Bool(7, bBossAway);
			Fields.Share(8, PolicePressure);
			if constexpr (TFields::bReading)
			{
				std::set<int> Seen;
				for (const FWorker& Worker : Workers)
				{
					Fields.Check(Worker.Id == 0 || Seen.insert(Worker.Id).second); // nobody twice
					NextId = std::max(NextId, Worker.Id + 1); // and a new hire never takes the number of someone still here
				}
			}
		}
	}

	FSection WriteCrew(const CrewSim::FCrew& Crew, const std::vector<std::string>& HireNames)
	{
		return WriteSectionWith(CrewVersion, Crew, [&HireNames](auto& Fields, auto& Model) { CrewFields(Fields, Model, HireNames); });
	}

	bool ReadCrew(const FSection& Section, const std::vector<std::string>& HireNames, CrewSim::FCrew& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, CrewVersion, "crew", Out, OutProblem,
			[&HireNames](auto& Fields, auto& Model) { CrewFields(Fields, Model, HireNames); });
	}
}
