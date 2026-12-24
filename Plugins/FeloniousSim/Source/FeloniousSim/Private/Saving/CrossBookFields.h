// What the cross book, a pot and an envelope save alike: which strain something is and how
// many generations on. The field numbers are written into save files: never change or reuse
// one. Private to the saving code, and only templates, so SaveSections.cpp can use it alone.

#pragma once

#include "FieldList.h"
#include "Growing/CrossBook.h"

#include <cstdint>

namespace SaveSim
{
	template <typename TFields, typename TBred>
	void BredFields(TFields& Fields, TBred& Bred)
	{
		auto& [Strain, Generation] = Bred;
		Fields.Text(1, Strain);
		Fields.Count(2, Generation);
	}

	template <typename TFields, typename TLine>
	void PlantLineFields(TFields& Fields, TLine& Line)
	{
		auto& [Own, Father, Lot] = Line;
		Fields.Object(1, [&Line](auto& Inner) { BredFields(Inner, Line.Own); });
		Fields.Object(2, [&Line](auto& Inner) { BredFields(Inner, Line.Father); });
		Fields.Count(3, Lot);
	}

	// A pot's part of the cross book, as one object. A bought plant without seeds has nothing
	// to say, and then nothing is written, so its pot is saved as it was before crosses.
	inline void WritePlantLine(FFieldWriter& Out, std::uint16_t Tag, const PlantSim::FPlantLine& Line)
	{
		const bool bBought = Line.Own.Strain.empty() && Line.Own.Generation == 0;
		const bool bNoPollen = Line.Father.Strain.empty() && Line.Father.Generation == 0 && Line.Lot == 0;
		if (!bBought || !bNoPollen)
		{
			FFieldsOut Fields(Out);
			Fields.Object(Tag, [&Line](auto& Inner) { PlantLineFields(Inner, Line); });
		}
	}

	inline bool ReadPlantLine(const FFieldReader& In, std::uint16_t Tag, PlantSim::FPlantLine& Line)
	{
		FFieldsIn Fields(In);
		Fields.Object(Tag, [&Line](auto& Inner) { PlantLineFields(Inner, Line); });
		return Fields.IsGood();
	}
}
