// The one-hour deputy test in the save. See DeputySaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/DeputySaveSections.h"

#include "Saving/CaseSaveSections.h"

#include "FieldList.h"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace SaveSim
{
	static_assert(DeputySim::FindCount <= 32, "these are kept as one bit each in 32 bits");

	namespace
	{
		using namespace DeputySim;

		// What has been done with one lead. The model keeps these side by side.
		struct FLeadLine
		{
			int Lead = -1;
			bool bWorked = false;
			bool bChecked = false;
			int Item = 0;
		};

		template <typename TFields, typename THour>
		void HourFields(TFields& Fields, THour& Hour, const FDeputyNames& Names)
		{
			// Files are written beside this, as case files: see DeputyChanges.
			[[maybe_unused]] auto& [Phase, Shift, BlocksLeft, AsksLeft, Hide, Notice, bMoved, bKnowsSpot, bWorked, bChecked, Items, bCleared, Patience, bLieCaught,
				SecondsLeft, bPartnerSent, bFound, Ending, Random, Files] = Hour;
			auto& [State] = Random;
			Fields.Must(1);
			Fields.Named(1, Phase, PhaseNames);
			Fields.Count(2, Shift);
			Fields.Count(3, BlocksLeft);
			Fields.Count(4, AsksLeft);
			Fields.RowOrNone(5, Hide, Names.Hides);
			Fields.Count(6, Notice);
			Fields.Bool(7, bMoved);
			Fields.Bool(8, bKnowsSpot);

			FLeadLine Lines[MaxLeads] = {};
			int LineCount = 0;
			for (int Lead = 0; Lead < MaxLeads; ++Lead)
			{
				if (bWorked[Lead] || bChecked[Lead] || Items[Lead] != 0)
				{
					Lines[LineCount++] = { Lead, bWorked[Lead], bChecked[Lead], Items[Lead] };
				}
			}
			Fields.List(9, Lines, LineCount, [&Names](auto& Inner, auto& Line)
			{
				Inner.Row(1, Line.Lead, Names.Leads);
				Inner.Bool(2, Line.bWorked);
				Inner.Bool(3, Line.bChecked);
				Inner.Count(4, Line.Item);
			});

			Fields.Bool(10, bCleared);
			Fields.Count(11, Patience);
			Fields.Bool(12, bLieCaught);
			Fields.Count(13, SecondsLeft);
			Fields.Bool(14, bPartnerSent);
			std::uint32_t Found = 0;
			for (int Find = 0; Find < FindCount; ++Find)
			{
				Found |= bFound[Find] ? 1u << Find : 0u;
			}
			Fields.NamedBits(15, Found, static_cast<std::size_t>(FindCount), [](std::size_t Index) { return std::string(FindNames[Index]); });
			Fields.Named(16, Ending, EndingNames);
			Fields.Bits(17, State);

			if constexpr (TFields::bReading)
			{
				for (int Line = 0; Line < LineCount; ++Line)
				{
					const int Lead = Lines[Line].Lead;
					Fields.Check(Lead < MaxLeads && !(Lead >= 0 && Lead < MaxLeads && (bWorked[Lead] || bChecked[Lead] || Items[Lead] != 0))); // no lead twice
					if (Lead >= 0 && Lead < MaxLeads)
					{
						bWorked[Lead] = Lines[Line].bWorked;
						bChecked[Lead] = Lines[Line].bChecked;
						Items[Lead] = Lines[Line].Item;
					}
				}
				for (int Find = 0; Find < FindCount; ++Find)
				{
					bFound[Find] = ((Found >> Find) & 1u) != 0;
				}
				// The talk ends with the last card 2C will look at, so there is always one left in it.
				Fields.Check(Phase != DeputySim::EPhase::Talking || Patience > 0);
			}
		}
	}

	FSection WriteDeputy(const DeputySim::FHour& Hour, const FDeputyNames& Names)
	{
		return WriteSectionWith(DeputyVersion, Hour, [&Names](auto& Fields, auto& Model) { HourFields(Fields, Model, Names); });
	}

	bool ReadDeputy(const FSection& Section, const FDeputyNames& Names, DeputySim::FHour& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, DeputyVersion, "deputy's hour", Out, OutProblem,
			[&Names](auto& Fields, auto& Model) { HourFields(Fields, Model, Names); });
	}

	std::vector<FChange> DeputyChanges(const DeputySim::FHour& Hour, const FDeputyNames& Names)
	{
		std::vector<FChange> Changes(1 + static_cast<std::size_t>(DoorCount));
		Changes[0].Id = FSectionId{ Section::Deputy, "" };
		Changes[0].Section = WriteDeputy(Hour, Names);
		for (std::size_t Door = 0; Door < static_cast<std::size_t>(DoorCount); ++Door)
		{
			Changes[1 + Door].Id = FSectionId{ Section::Case, DeputyFileSaveKeys[Door] };
			Changes[1 + Door].Section = WriteCase(Hour.Files[Door]);
		}
		return Changes;
	}

	bool LoadDeputy(const FSections& Sections, const FDeputyNames& Names, DeputySim::FHour& Out, std::string& OutProblem)
	{
		const auto Saved = Sections.find(FSectionId{ Section::Deputy, "" });
		if (Saved == Sections.end())
		{
			Out = DeputySim::FHour{};
			return true;
		}
		DeputySim::FHour Hour;
		if (!ReadDeputy(Saved->second, Names, Hour, OutProblem))
		{
			return false;
		}
		for (int Door = 0; Door < DoorCount; ++Door)
		{
			const auto File = Sections.find(FSectionId{ Section::Case, DeputyFileSaveKeys[Door] });
			if (File == Sections.end())
			{
				OutProblem = "The deputy's hour in the save is missing a case file.";
				return false;
			}
			if (!ReadCase(File->second, Hour.Files[Door], OutProblem))
			{
				return false;
			}
		}
		Out = std::move(Hour);
		return true;
	}
}
