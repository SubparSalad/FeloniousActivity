// A pile of pre-rolls in the save. See PreRollSaveSections.h.
//
// The field numbers are written into save files: never change or reuse a number.
//
// If the line with brackets fails to compile, a value was added to the pile: name it there, then
// save it with a new number.

#include "Saving/PreRollSaveSections.h"

#include "FieldList.h"

namespace SaveSim
{
	namespace
	{
		template <typename TFields, typename TPile>
		void PileFields(TFields& Fields, TPile& Pile)
		{
			auto& [Count, Safety] = Pile;
			Fields.Must(1);
			Fields.Must(2); // read as clean, a moldy pile would never make anyone sick
			Fields.Count(1, Count);
			Fields.Amount(2, Safety);
			Fields.Check(Safety >= 0.f && Safety <= 100.f);
		}
	}

	FSection WritePreRolls(const PreRollSim::FPile& Pile)
	{
		return WriteSectionWith(PreRollsVersion, Pile, [](auto& Fields, auto& Model) { PileFields(Fields, Model); });
	}

	bool ReadPreRolls(const FSection& Section, PreRollSim::FPile& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, PreRollsVersion, "pile of pre-rolls", Out, OutProblem, [](auto& Fields, auto& Model) { PileFields(Fields, Model); });
	}
}
