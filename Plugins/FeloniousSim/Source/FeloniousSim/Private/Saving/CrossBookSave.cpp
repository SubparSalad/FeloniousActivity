// The cross book in the save. See CrossBookSave.h.
//
// The field numbers are listed once, here and in CrossBookFields.h. They are written into
// save files: never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/CrossBookSave.h"

#include "CrossBookFields.h"
#include "FieldList.h"
#include "SaveLimits.h"

#include <cstddef>

namespace SaveSim
{
	static_assert(PlantSim::MostCounted <= Limits::HighestCount, "the book would count past what its save can hold");

	namespace
	{
		template <typename TFields, typename TCross>
		void CrossFields(TFields& Fields, TCross& Cross)
		{
			auto& [Key, Mother, Father, Newest] = Cross;
			Fields.Text(1, Key);
			Fields.Text(2, Mother);
			Fields.Text(3, Father);
			Fields.Count(4, Newest);
			Fields.Check(!Key.empty() && !Mother.empty() && !Father.empty() && Newest >= 1);
		}

		template <typename TFields, typename TEnvelope>
		void EnvelopeFields(TFields& Fields, TEnvelope& Envelope)
		{
			auto& [Lot, Line, StrainRow, Mother, Seeds, Planted] = Envelope;
			Fields.Count(1, Lot);
			Fields.Object(2, [&Envelope](auto& Inner) { BredFields(Inner, Envelope.Line); });
			Fields.Text(3, StrainRow);
			Fields.Model(4, Mother, &WriteGenesModel, &ReadGenesModel);
			Fields.Count(5, Seeds);
			Fields.Count(6, Planted);
			Fields.Check(Lot >= 1 && !Line.Strain.empty() && !StrainRow.empty() && Planted < Seeds);
		}

		template <typename TFields, typename TLoose>
		void LooseFields(TFields& Fields, TLoose& Loose)
		{
			auto& [SeedRow, Planted] = Loose;
			Fields.Text(1, SeedRow);
			Fields.Count(2, Planted);
			Fields.Check(!SeedRow.empty());
		}

		template <typename TFields, typename TBook>
		void CrossBookFields(TFields& Fields, TBook& Book)
		{
			auto& [Crosses, Envelopes, Loose, Lots] = Book;
			Fields.Must(4); // without it an envelope to come could get the number of one there is
			Fields.List(1, Crosses, [](auto& Inner, auto& Cross) { CrossFields(Inner, Cross); });
			Fields.List(2, Envelopes, [](auto& Inner, auto& Envelope) { EnvelopeFields(Inner, Envelope); });
			Fields.List(3, Loose, [](auto& Inner, auto& Kind) { LooseFields(Inner, Kind); });
			Fields.Count(4, Lots);
			if constexpr (TFields::bReading)
			{
				// Each cross has a key of its own and each envelope a number that was given out.
				for (std::size_t Index = 0; Index < Crosses.size(); ++Index)
				{
					Fields.Check(PlantSim::FindCross(Book, Crosses[Index].Key) == &Crosses[Index]);
				}
				for (std::size_t Index = 0; Index < Envelopes.size(); ++Index)
				{
					Fields.Check(PlantSim::FindEnvelope(Book, Envelopes[Index].Lot) == &Envelopes[Index] && Envelopes[Index].Lot <= Lots);
				}
			}
		}
	}

	FSection WriteCrossBook(const PlantSim::FCrossBook& Book)
	{
		return WriteSectionWith(CrossBookVersion, Book, [](auto& Fields, auto& Model) { CrossBookFields(Fields, Model); });
	}

	bool ReadCrossBook(const FSection& Section, PlantSim::FCrossBook& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, CrossBookVersion, "cross book", Out, OutProblem,
			[](auto& Fields, auto& Model) { CrossBookFields(Fields, Model); });
	}
}
