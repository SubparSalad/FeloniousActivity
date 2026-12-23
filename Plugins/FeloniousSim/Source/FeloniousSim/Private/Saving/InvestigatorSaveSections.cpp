// The financial investigator's file in the save. See InvestigatorSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/InvestigatorSaveSections.h"

#include "FieldList.h"

#include <cstdint>

namespace SaveSim
{
	static_assert(InvestigatorSim::MaxTrailDays >= 182, "lowering MaxLookbackWeeks would refuse saves with a longer trail");

	namespace
	{
		using namespace InvestigatorSim;

		template <typename TFields, typename TRead>
		void ReadMarkFields(TFields& Fields, TRead& Mark)
		{
			auto& [Minute, Count] = Mark;
			Fields.Minute(1, Minute);
			Fields.Count(2, Count);
		}

		template <typename TFields, typename TFile>
		void InvestigatorFields(TFields& Fields, TFile& File)
		{
			auto& [Minute, FirstDay, UsedThroughDay, Trail, TrailCount, ShownRead, PayRead, Stage, CaseNumber, DueMinute, NotBeforeMinute,
				LetterDay, Amount, Explained, bAccountant, SettledMinute, BooksReadMinute] = File;
			Fields.Must(1);
			Fields.Must(16); // without it the last closed books would be taken off again
			Fields.Minute(1, Minute);
			Fields.Count(2, FirstDay);
			Fields.Count(3, UsedThroughDay);
			Fields.List(4, Trail, TrailCount, [](auto& Inner, auto& Line)
			{
				auto& [Day, Shown, Pay] = Line;
				Inner.Count(1, Day);
				Inner.Cents(2, Shown);
				Inner.Cents(3, Pay);
			});
			Fields.Object(5, [&File](auto& Inner) { ReadMarkFields(Inner, File.ShownRead); });
			Fields.Object(6, [&File](auto& Inner) { ReadMarkFields(Inner, File.PayRead); });
			Fields.Named(7, Stage, StageNames);
			Fields.Count(8, CaseNumber);
			Fields.Minute(9, DueMinute);
			Fields.Minute(10, NotBeforeMinute);
			Fields.Count(11, LetterDay);
			Fields.Cents(12, Amount);
			Fields.Cents(13, Explained);
			Fields.Bool(14, bAccountant);
			Fields.Minute(15, SettledMinute);
			Fields.Minute(16, BooksReadMinute);
			if constexpr (TFields::bReading)
			{
				// The trail is kept in day order, oldest first, and a letter asks about at least something.
				for (int Index = 1; Index < TrailCount; ++Index)
				{
					Fields.Check(Trail[Index].Day > Trail[Index - 1].Day);
				}
				Fields.Check(Explained <= Amount);
				Fields.Check(Stage != EStage::Asking || Amount > 0);
			}
		}
	}

	FSection WriteInvestigator(const InvestigatorSim::FFile& File)
	{
		return WriteSectionWith(InvestigatorVersion, File, [](auto& Fields, auto& Model) { InvestigatorFields(Fields, Model); });
	}

	bool ReadInvestigator(const FSection& Section, InvestigatorSim::FFile& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, InvestigatorVersion, "investigator's file", Out, OutProblem,
			[](auto& Fields, auto& Model) { InvestigatorFields(Fields, Model); });
	}
}
