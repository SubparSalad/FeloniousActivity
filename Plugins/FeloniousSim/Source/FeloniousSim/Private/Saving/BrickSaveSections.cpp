// The jar's cash bricks in the save. See BrickSaveSections.h.
//
// The field numbers are written into save files: never change or reuse a number.

#include "Saving/BrickSaveSections.h"

#include "BrickFields.h"
#include "FieldList.h"

namespace SaveSim
{
	namespace
	{
		template <typename TFields, typename TBricks>
		void JarFields(TFields& Fields, TBricks& Bricks)
		{
			int HowMany = static_cast<int>(Bricks.size()); // so a jar whose last brick was opened isn't taken for damage
			Fields.Must(1);
			Fields.Count(1, HowMany);
			Fields.List(2, Bricks, [](auto& Inner, auto& Brick) { BrickFields(Inner, Brick); }); // the last one is on top
			Fields.Check(static_cast<int>(Bricks.size()) == HowMany && FitInPile(Bricks, Limits::HighestCents));
		}
	}

	FSection WriteBricks(const CashSim::FBricks& Bricks)
	{
		return WriteSectionWith(BricksVersion, Bricks, [](auto& Fields, auto& Model) { JarFields(Fields, Model); });
	}

	bool ReadBricks(const FSection& Section, CashSim::FBricks& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, BricksVersion, "banded cash", Out, OutProblem, [](auto& Fields, auto& Model) { JarFields(Fields, Model); });
	}
}
