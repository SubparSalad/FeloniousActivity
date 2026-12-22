// The player part of the save. See PlayerSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.

#include "Saving/PlayerSaveSections.h"

#include "FieldList.h"
#include "RowNames.h"
#include "SaveLimits.h"
#include "Saving/SaveSections.h"

#include <algorithm>

namespace SaveSim
{
	namespace
	{
		// The skill model's structs field by field, in the same order. If a size check
		// below fails to compile, a field was added to one of them: save it in the Write
		// and Read functions here with a new field number, then add it here too. A new
		// skill or a bigger DT_SkillXp needs nothing: both are saved by name.
		struct FSkillStateFields
		{
			float Xp;
			int Lessons;
			int LastPracticeDay;
		};
		struct FSkillsFields
		{
			SkillSim::FSkillState Skills[SkillSim::SkillCount];
			int Day;
			int DoneToday[SkillSim::MaxSources];
		};
	}

	static_assert(sizeof(SkillSim::FSkillState) == sizeof(FSkillStateFields), "SkillSim::FSkillState changed: save its new field in PlayerSaveSections.cpp.");
	static_assert(sizeof(SkillSim::FSkills) == sizeof(FSkillsFields), "SkillSim::FSkills changed: save its new field in PlayerSaveSections.cpp.");

	namespace
	{
		namespace PlayerField
		{
			constexpr std::uint16_t Skills = 1; // the skill model, as one object
			constexpr std::uint16_t Recipe = 2; // repeated: one object per recipe learned while playing
			constexpr std::uint16_t Nerve = 3;  // only while a scare has left something behind
			constexpr std::uint16_t Note = 4;   // repeated: one object per page of the recipe notebook
		}

		// One learned recipe. If the line with brackets fails to compile, a value was added to
		// it: name it there, then save it with a new number.
		template <typename TFields, typename TKnown>
		void KnownRecipeFields(TFields& Fields, TKnown& Known)
		{
			auto& [Recipe, Lesson, Minute] = Known;
			Fields.Text(1, Recipe);
			Fields.Text(2, Lesson);
			Fields.Minute(3, Minute);
			Fields.Check(!Recipe.empty());
		}

		// The player's Nerve. If the line with brackets fails to compile, a value was added to
		// it: name it there, then save it with a new number.
		template <typename TFields, typename TNerve>
		void NerveFields(TFields& Fields, TNerve& Nerve)
		{
			auto& [Lasting, Jolt, JoltMinute] = Nerve;
			Fields.Amount(1, Lasting);
			Fields.Amount(2, Jolt);
			Fields.Minute(3, JoltMinute);
			Fields.Check(Lasting <= NerveSim::MaxNerve && Jolt <= NerveSim::MaxNerve);
		}

		// One page of the recipe notebook, added to in the same way.
		template <typename TFields, typename TNote>
		void NoteFields(TFields& Fields, TNote& Note)
		{
			auto& [Recipe, ByHand, FromNotes, Good, Best, Usual, UsualGrip] = Note;
			Fields.Text(1, Recipe);
			Fields.Count(2, ByHand);
			Fields.Count(3, FromNotes);
			Fields.Count(4, Good);
			Fields.Share(5, Best);
			Fields.Share(6, Usual);
			Fields.Share(7, UsualGrip);
			Fields.Check(!Recipe.empty());
		}

		// Inside the skill model object.
		namespace SkillsField
		{
			constexpr std::uint16_t Skill = 1; // repeated: one object per skill
			constexpr std::uint16_t Day = 2;
			constexpr std::uint16_t Done = 3;  // repeated: one object per DT_SkillXp row counted today
		}

		// Inside one skill.
		namespace SkillField
		{
			constexpr std::uint16_t Name = 1; // DT_Skills row name
			constexpr std::uint16_t Xp = 2;
			constexpr std::uint16_t Lessons = 3;
			constexpr std::uint16_t LastPracticeDay = 4;
		}

		// Inside one of today's repeat counts.
		namespace DoneField
		{
			constexpr std::uint16_t Source = 1; // DT_SkillXp row name
			constexpr std::uint16_t Count = 2;
		}

		int SkillIndexNamed(const std::string& Name)
		{
			for (int Index = 0; Index < SkillSim::SkillCount; ++Index)
			{
				if (Name == SkillSim::SkillNames[Index])
				{
					return Index;
				}
			}
			return -1;
		}

		// The model counts only the first MaxSources rows, so only those can hold a count.
		std::size_t CountedSources(const SkillSim::FData& Data)
		{
			return std::min(Data.Sources.size(), static_cast<std::size_t>(SkillSim::MaxSources));
		}

		int SourceIndexNamed(const SkillSim::FData& Data, const std::string& Name)
		{
			for (std::size_t Index = 0; Index < CountedSources(Data); ++Index)
			{
				if (SameRowName(Data.Sources[Index].Name, Name))
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
	}

	// ---- Skill model ----

	void WriteSkillsModel(FFieldWriter& Out, const SkillSim::FSkills& Skills, const SkillSim::FData& Data)
	{
		for (int Index = 0; Index < SkillSim::SkillCount; ++Index)
		{
			const SkillSim::FSkillState& State = Skills.Skills[Index];
			FFieldWriter Entry;
			Entry.WriteString(SkillField::Name, SkillSim::SkillNames[Index]);
			Entry.WriteFloat(SkillField::Xp, State.Xp);
			Entry.WriteInt32(SkillField::Lessons, State.Lessons);
			Entry.WriteInt32(SkillField::LastPracticeDay, State.LastPracticeDay);
			Out.WriteObject(SkillsField::Skill, Entry);
		}
		Out.WriteInt32(SkillsField::Day, Skills.Day);
		for (std::size_t Index = 0; Index < CountedSources(Data); ++Index)
		{
			const int Count = Skills.DoneToday[Index];
			if (Count > 0 && !Data.Sources[Index].Name.empty())
			{
				FFieldWriter Entry;
				Entry.WriteString(DoneField::Source, Data.Sources[Index].Name);
				Entry.WriteInt32(DoneField::Count, Count);
				Out.WriteObject(SkillsField::Done, Entry);
			}
		}
	}

	bool ReadSkillsModel(const FFieldReader& In, const SkillSim::FData& Data, SkillSim::FSkills& Out, std::string& OutProblem)
	{
		SkillSim::FSkills Skills;
		bool bOk = In.IsValid();
		for (const FFieldReader& Entry : In.ReadObjects(SkillsField::Skill))
		{
			std::string Name;
			SkillSim::FSkillState State;
			std::int32_t Lessons = 0;
			std::int32_t LastPracticeDay = 0;
			Entry.ReadString(SkillField::Name, Name);
			Entry.ReadFloat(SkillField::Xp, State.Xp);
			Entry.ReadInt32(SkillField::Lessons, Lessons);
			Entry.ReadInt32(SkillField::LastPracticeDay, LastPracticeDay);
			if (!Entry.IsValid() || Name.empty() || !Limits::IsAmount(State.Xp) || !Limits::IsCount(Lessons) || !Limits::IsDay(LastPracticeDay))
			{
				bOk = false;
				break;
			}
			State.Lessons = Lessons;
			State.LastPracticeDay = LastPracticeDay;
			const int Index = SkillIndexNamed(Name);
			if (Index >= 0)
			{
				Skills.Skills[Index] = State;
			}
		}
		std::int32_t Day = 0;
		In.ReadInt32(SkillsField::Day, Day);
		bOk = bOk && Limits::IsDay(Day);
		Skills.Day = Day;
		for (const FFieldReader& Entry : In.ReadObjects(SkillsField::Done))
		{
			if (!bOk)
			{
				break;
			}
			std::string Source;
			std::int32_t Count = 0;
			Entry.ReadString(DoneField::Source, Source);
			Entry.ReadInt32(DoneField::Count, Count);
			if (!Entry.IsValid() || Source.empty() || !Limits::IsCount(Count))
			{
				bOk = false;
				break;
			}
			const int Index = SourceIndexNamed(Data, Source);
			if (Index >= 0)
			{
				Skills.DoneToday[Index] = Count;
			}
		}
		if (!bOk)
		{
			OutProblem = "The player's skills in the save are damaged.";
			return false;
		}
		Out = Skills;
		return true;
	}

	// ---- Player ----

	FSection WritePlayer(const FPlayerSave& Player, const SkillSim::FData& Skills)
	{
		FFieldWriter Out;
		FFieldWriter Model;
		WriteSkillsModel(Model, Player.Skills, Skills);
		Out.WriteObject(PlayerField::Skills, Model);
		FFieldsOut Fields(Out);
		Fields.List(PlayerField::Recipe, Player.Recipes, [](auto& Inner, auto& Known) { KnownRecipeFields(Inner, Known); });
		if (Player.Nerve != NerveSim::FNerve{})
		{
			Fields.Object(PlayerField::Nerve, [&Player](auto& Inner) { NerveFields(Inner, Player.Nerve); });
		}
		Fields.List(PlayerField::Note, Player.Notebook, [](auto& Inner, auto& Note) { NoteFields(Inner, Note); });
		return FinishSection(PlayerVersion, Out);
	}

	bool ReadPlayer(const FSection& Section, const SkillSim::FData& Skills, FPlayerSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, PlayerVersion, "player", In, OutProblem))
		{
			return false;
		}
		FPlayerSave Player;
		FFieldReader Model;
		if (In.ReadObject(PlayerField::Skills, Model) && !ReadSkillsModel(Model, Skills, Player.Skills, OutProblem))
		{
			return false;
		}
		FFieldsIn Fields(In);
		Fields.List(PlayerField::Recipe, Player.Recipes, [](auto& Inner, auto& Known) { KnownRecipeFields(Inner, Known); });
		if (!Fields.IsGood())
		{
			OutProblem = "The recipes the player learned are damaged in the save.";
			return false;
		}
		Fields.Object(PlayerField::Nerve, [&Player](auto& Inner) { NerveFields(Inner, Player.Nerve); });
		if (!Fields.IsGood())
		{
			OutProblem = "The player's Nerve is damaged in the save.";
			return false;
		}
		Fields.List(PlayerField::Note, Player.Notebook, [](auto& Inner, auto& Note) { NoteFields(Inner, Note); });
		if (!Fields.IsGood())
		{
			OutProblem = "The player's recipe notebook is damaged in the save.";
			return false;
		}
		Out = Player;
		return true;
	}
}
