// The heat part of the save. See HeatSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.

#include "Saving/HeatSaveSections.h"

#include "RowNames.h"
#include "SaveLimits.h"
#include "Saving/SaveSections.h"

namespace SaveSim
{
	namespace
	{
		// The heat model's structs field by field, in the same order. If a size check
		// below fails to compile, a field was added to the heat model: save it in
		// WriteHeatModel and ReadHeatModel with a new field number, then add it here too.
		struct FMarkFields
		{
			HeatSim::EHeatEvent Event;
			float Heat;
			std::int64_t AddedAtMinute;
		};
		struct FDayLogFields
		{
			int Day;
			float StartHeat;
			float Added[HeatSim::EventCount];
			int Visitors;
			HeatSim::EResponse Responses[HeatSim::MaxResponsesPerDay];
			int ResponseCount;
		};
		struct FHeatFields
		{
			std::int64_t Minute;
			HeatSim::FMark Marks[HeatSim::MaxMarks];
			int MarkCount;
			std::uint64_t RandomState;
			std::uint32_t OnceFired;
			int HighestLevel;
			int LastLevel;
			HeatSim::FDayLog Today;
			float LifetimeAdded[HeatSim::EventCount];
			std::int64_t InspectionAtMinute;
		};
	}

	static_assert(sizeof(HeatSim::FMark) == sizeof(FMarkFields), "HeatSim::FMark changed: save its new field in HeatSaveSections.cpp.");
	static_assert(sizeof(HeatSim::FDayLog) == sizeof(FDayLogFields), "HeatSim::FDayLog changed: save its new field in HeatSaveSections.cpp.");
	static_assert(sizeof(HeatSim::FHeat) == sizeof(FHeatFields), "HeatSim::FHeat changed: save its new field in HeatSaveSections.cpp.");
	// A save can hold up to MaxMarks marks. Raising it is fine; lowering it would make
	// saves with more marks than the new limit fail to load.
	static_assert(HeatSim::MaxMarks >= 512, "lowering HeatSim::MaxMarks breaks saves that hold more marks");
	static_assert(HeatSim::MaxLevels <= 32, "OnceFired keeps one bit per level in 32 bits");

	namespace
	{
		namespace HeatField
		{
			constexpr std::uint16_t RulesRow = 1;
			constexpr std::uint16_t Model = 2;
		}

		// Inside the heat model object.
		namespace HeatModelField
		{
			constexpr std::uint16_t Minute = 1;
			constexpr std::uint16_t Mark = 2;              // repeated: one object per mark, oldest first
			constexpr std::uint16_t RandomState = 3;
			constexpr std::uint16_t OnceFiredLevel = 4;    // repeated: DT_HeatLevels row names
			constexpr std::uint16_t HighestLevel = 5;      // DT_HeatLevels row name; missing for none
			constexpr std::uint16_t Today = 6;
			constexpr std::uint16_t LifetimeAdded = 7;     // repeated: one event amount per event that ever added heat
			constexpr std::uint16_t InspectionAtMinute = 8; // 0 for none
			constexpr std::uint16_t LastLevel = 9;         // DT_HeatLevels row name; missing for none, and in older saves
		}

		// Inside one mark.
		namespace MarkField
		{
			constexpr std::uint16_t Event = 1; // DT_HeatEvents row name
			constexpr std::uint16_t Heat = 2;
			constexpr std::uint16_t AddedAtMinute = 3;
		}

		// Inside today's log.
		namespace DayLogField
		{
			constexpr std::uint16_t Day = 1;
			constexpr std::uint16_t StartHeat = 2;
			constexpr std::uint16_t Added = 3;    // repeated: one event amount per event that added heat today
			constexpr std::uint16_t Visitors = 4;
			constexpr std::uint16_t Response = 5; // repeated: response names, in the order they happened
		}

		// An amount of heat for one event, for today's log and the case file.
		namespace EventAmountField
		{
			constexpr std::uint16_t Event = 1; // DT_HeatEvents row name
			constexpr std::uint16_t Heat = 2;
		}

		const char* const DamagedHeat = "The heat in the save is damaged.";

		// Finds a name in one of the heat model's name lists; -1 when it isn't there.
		int IndexOf(const char* const* Names, int Count, const std::string& Name)
		{
			for (int Index = 0; Index < Count; ++Index)
			{
				if (Name == Names[Index])
				{
					return Index;
				}
			}
			return -1;
		}

		// How many of LevelNames the heat model can use.
		int UsableLevels(const std::vector<std::string>& LevelNames)
		{
			return LevelNames.size() < static_cast<std::size_t>(HeatSim::MaxLevels) ? static_cast<int>(LevelNames.size()) : HeatSim::MaxLevels;
		}

		int LevelIndexOf(const std::vector<std::string>& LevelNames, const std::string& Name)
		{
			const int Count = UsableLevels(LevelNames);
			for (int Index = 0; Index < Count; ++Index)
			{
				if (SameRowName(LevelNames[static_cast<std::size_t>(Index)], Name))
				{
					return Index;
				}
			}
			return -1;
		}

		bool IsHeatAmount(float Value)
		{
			return Limits::IsAmount(Value);
		}

		// Only events with heat are written, so a quiet day takes almost no room.
		void WriteEventAmounts(FFieldWriter& Out, std::uint16_t Tag, const float (&Amounts)[HeatSim::EventCount])
		{
			for (int Index = 0; Index < HeatSim::EventCount; ++Index)
			{
				if (Amounts[Index] != 0.f)
				{
					Out.WriteObjectWith(Tag, [&Amounts, Index](FFieldWriter& Entry)
					{
						Entry.WriteString(EventAmountField::Event, HeatSim::EventNames[Index]);
						Entry.WriteFloat(EventAmountField::Heat, Amounts[Index]);
					});
				}
			}
		}

		bool ReadEventAmounts(const FFieldReader& In, std::uint16_t Tag, float (&Out)[HeatSim::EventCount])
		{
			for (const FFieldReader& Entry : In.ReadObjects(Tag))
			{
				std::string Name;
				float Amount = 0.f;
				Entry.ReadString(EventAmountField::Event, Name);
				Entry.ReadFloat(EventAmountField::Heat, Amount);
				if (!Entry.IsValid() || !IsHeatAmount(Amount))
				{
					return false;
				}
				const int Index = IndexOf(HeatSim::EventNames, HeatSim::EventCount, Name);
				if (Index >= 0)
				{
					Out[Index] = Amount;
				}
			}
			return true;
		}

		void WriteDayLog(FFieldWriter& Out, const HeatSim::FDayLog& Day)
		{
			Out.WriteInt32(DayLogField::Day, Day.Day);
			Out.WriteFloat(DayLogField::StartHeat, Day.StartHeat);
			WriteEventAmounts(Out, DayLogField::Added, Day.Added);
			Out.WriteInt32(DayLogField::Visitors, Day.Visitors);
			const int Responses = Day.ResponseCount < 0 ? 0 : (Day.ResponseCount > HeatSim::MaxResponsesPerDay ? HeatSim::MaxResponsesPerDay : Day.ResponseCount);
			for (int Index = 0; Index < Responses; ++Index)
			{
				const int Response = static_cast<int>(Day.Responses[Index]);
				if (Response >= 0 && Response < HeatSim::ResponseCount)
				{
					Out.WriteString(DayLogField::Response, HeatSim::ResponseNames[Response]);
				}
			}
		}

		bool ReadDayLog(const FFieldReader& In, HeatSim::FDayLog& Out)
		{
			HeatSim::FDayLog Day;
			In.ReadInt32(DayLogField::Day, Day.Day);
			In.ReadFloat(DayLogField::StartHeat, Day.StartHeat);
			In.ReadInt32(DayLogField::Visitors, Day.Visitors);
			if (!In.IsValid() || !Limits::IsDay(Day.Day) || !Limits::IsCount(Day.Visitors) || !IsHeatAmount(Day.StartHeat)
				|| !ReadEventAmounts(In, DayLogField::Added, Day.Added))
			{
				return false;
			}
			for (const std::string& Name : In.ReadStrings(DayLogField::Response))
			{
				const int Response = IndexOf(HeatSim::ResponseNames, HeatSim::ResponseCount, Name);
				if (Response > 0 && Day.ResponseCount < HeatSim::MaxResponsesPerDay) // 0 is None
				{
					Day.Responses[Day.ResponseCount++] = static_cast<HeatSim::EResponse>(Response);
				}
			}
			Out = Day;
			return true;
		}
	}

	// ---- Heat model ----

	void WriteHeatModel(FFieldWriter& Out, const HeatSim::FHeat& Heat, const std::vector<std::string>& LevelNames)
	{
		using namespace HeatModelField;
		Out.WriteInt64(Minute, Heat.Minute);

		const int Marks = Heat.MarkCount < 0 ? 0 : (Heat.MarkCount > HeatSim::MaxMarks ? HeatSim::MaxMarks : Heat.MarkCount);
		for (int Index = 0; Index < Marks; ++Index)
		{
			const HeatSim::FMark& Each = Heat.Marks[Index];
			const int Event = static_cast<int>(Each.Event);
			if (Event < 0 || Event >= HeatSim::EventCount)
			{
				continue;
			}
			Out.WriteObjectWith(Mark, [&Each, Event](FFieldWriter& Entry)
			{
				Entry.WriteString(MarkField::Event, HeatSim::EventNames[Event]);
				Entry.WriteFloat(MarkField::Heat, Each.Heat);
				Entry.WriteInt64(MarkField::AddedAtMinute, Each.AddedAtMinute);
			});
		}

		Out.WriteUInt64(RandomState, Heat.RandomState);

		const int Levels = UsableLevels(LevelNames);
		for (int Index = 0; Index < Levels; ++Index)
		{
			if ((Heat.OnceFired & (1u << Index)) != 0)
			{
				Out.WriteString(OnceFiredLevel, LevelNames[static_cast<std::size_t>(Index)]);
			}
		}
		if (Heat.HighestLevel >= 0 && Heat.HighestLevel < Levels)
		{
			Out.WriteString(HighestLevel, LevelNames[static_cast<std::size_t>(Heat.HighestLevel)]);
		}
		if (Heat.LastLevel >= 0 && Heat.LastLevel < Levels)
		{
			Out.WriteString(LastLevel, LevelNames[static_cast<std::size_t>(Heat.LastLevel)]);
		}

		Out.WriteObjectWith(Today, [&Heat](FFieldWriter& Day) { WriteDayLog(Day, Heat.Today); });

		WriteEventAmounts(Out, LifetimeAdded, Heat.LifetimeAdded);
		Out.WriteInt64(InspectionAtMinute, Heat.InspectionAtMinute);
	}

	bool ReadHeatModel(const FFieldReader& In, const std::vector<std::string>& LevelNames, HeatSim::FHeat& Out, std::string& OutProblem)
	{
		using namespace HeatModelField;
		if (!In.IsValid())
		{
			OutProblem = DamagedHeat;
			return false;
		}

		// Built here and copied out only once it all checks out.
		HeatSim::FHeat Heat;
		if (!In.ReadInt64(Minute, Heat.Minute) || !Limits::IsMinute(Heat.Minute))
		{
			OutProblem = DamagedHeat;
			return false;
		}

		const std::vector<FFieldReader> SavedMarks = In.ReadObjects(Mark);
		if (SavedMarks.size() > static_cast<std::size_t>(HeatSim::MaxMarks))
		{
			OutProblem = DamagedHeat;
			return false;
		}
		for (const FFieldReader& Entry : SavedMarks)
		{
			std::string Event;
			HeatSim::FMark Each;
			Entry.ReadString(MarkField::Event, Event);
			Entry.ReadFloat(MarkField::Heat, Each.Heat);
			Entry.ReadInt64(MarkField::AddedAtMinute, Each.AddedAtMinute);
			// A mark can't come from before the run or after the time the model reached.
			if (!Entry.IsValid() || !IsHeatAmount(Each.Heat) || Each.AddedAtMinute < 0 || Each.AddedAtMinute > Heat.Minute)
			{
				OutProblem = DamagedHeat;
				return false;
			}
			const int EventIndex = IndexOf(HeatSim::EventNames, HeatSim::EventCount, Event);
			if (EventIndex < 0)
			{
				continue; // an event the game no longer has: nothing can fade or show it
			}
			Each.Event = static_cast<HeatSim::EHeatEvent>(EventIndex);
			Heat.Marks[Heat.MarkCount++] = Each;
		}

		In.ReadUInt64(RandomState, Heat.RandomState);

		for (const std::string& Name : In.ReadStrings(OnceFiredLevel))
		{
			const int Level = LevelIndexOf(LevelNames, Name);
			if (Level >= 0)
			{
				Heat.OnceFired |= 1u << Level;
			}
		}
		std::string Highest;
		if (In.ReadString(HighestLevel, Highest))
		{
			Heat.HighestLevel = LevelIndexOf(LevelNames, Highest);
		}
		std::string Last;
		if (In.ReadString(LastLevel, Last))
		{
			Heat.LastLevel = LevelIndexOf(LevelNames, Last);
		}

		FFieldReader Day;
		if (In.ReadObject(Today, Day) && !ReadDayLog(Day, Heat.Today))
		{
			OutProblem = DamagedHeat;
			return false;
		}

		In.ReadInt64(InspectionAtMinute, Heat.InspectionAtMinute);
		if (!ReadEventAmounts(In, LifetimeAdded, Heat.LifetimeAdded) || !Limits::IsMinute(Heat.InspectionAtMinute))
		{
			OutProblem = DamagedHeat;
			return false;
		}

		Out = Heat;
		return true;
	}

	// ---- Heat section ----

	HeatSim::FHeat HeatWhenMissing(const HeatSim::FData& Data, std::uint64_t Seed, std::int64_t Now)
	{
		return HeatSim::NewHeat(Data, Seed, Now);
	}

	FSection WriteHeat(const FHeatSave& Home, const std::vector<std::string>& LevelNames)
	{
		FFieldWriter Out;
		Out.WriteString(HeatField::RulesRow, Home.RulesRow);
		Out.WriteObjectWith(HeatField::Model, [&](FFieldWriter& Model) { WriteHeatModel(Model, Home.Heat, LevelNames); });
		return FinishSection(HeatVersion, Out);
	}

	bool ReadHeat(const FSection& Section, const std::vector<std::string>& LevelNames, FHeatSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, HeatVersion, "heat", In, OutProblem))
		{
			return false;
		}
		FHeatSave Home;
		In.ReadString(HeatField::RulesRow, Home.RulesRow);
		FFieldReader Model;
		if (!In.ReadObject(HeatField::Model, Model))
		{
			OutProblem = DamagedHeat;
			return false;
		}
		if (!ReadHeatModel(Model, LevelNames, Home.Heat, OutProblem))
		{
			return false;
		}
		Out = Home;
		return true;
	}
}
