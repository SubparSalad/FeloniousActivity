#include "Growing/CrossBook.h"

#include "../Saving/RowNames.h"

#include <algorithm>

namespace PlantSim
{
	namespace
	{
		using SaveSim::SameRowName; // capitals don't count in the name of a strain or a seed

		// Every envelope and every kind of loose seed rolls from a row of numbers of its own.
		std::uint64_t RowOfSeeds(std::uint64_t Run, std::string Name)
		{
			for (char& Letter : Name)
			{
				Letter = Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter;
			}
			return SeedIdFor(Run ^ LineIdFor(Name.c_str()), 0);
		}

		int OneMore(int Count)
		{
			return std::min(Count, MostCounted - 1) + 1;
		}

		std::uint64_t EnvelopeSeedId(std::uint64_t Run, int Lot, int Seed)
		{
			return SeedIdFor(SeedIdFor(RowOfSeeds(Run, "Envelopes"), Lot), Seed);
		}

		std::vector<FEnvelope>::iterator EnvelopeAt(FCrossBook& Book, int Lot)
		{
			return std::find_if(Book.Envelopes.begin(), Book.Envelopes.end(), [Lot](const FEnvelope& One) { return One.Lot == Lot; });
		}

		// What the seeds of two plants are, written down when it is a cross. Two of one strain
		// give that strain a generation on, and any other two the cross of their strains.
		FBred WriteDown(FCrossBook& Book, const FBred& Mother, const FBred& Father)
		{
			const bool bOneStrain = SameRowName(Mother.Strain, Father.Strain);
			FBred Child;
			Child.Strain = Mother.Strain;
			Child.Generation = bOneStrain ? OneMore(std::max(Mother.Generation, Father.Generation)) : 1;
			for (FCross& Cross : Book.Crosses)
			{
				const bool bSameParents = (SameRowName(Cross.Mother, Mother.Strain) && SameRowName(Cross.Father, Father.Strain))
					|| (SameRowName(Cross.Mother, Father.Strain) && SameRowName(Cross.Father, Mother.Strain));
				if (bOneStrain ? SameRowName(Cross.Key, Mother.Strain) : bSameParents)
				{
					Child.Strain = Cross.Key;
					Cross.Newest = std::max(Cross.Newest, Child.Generation);
					return Child;
				}
			}
			if (!bOneStrain)
			{
				std::size_t Number = Book.Crosses.size();
				do
				{
					Child.Strain = "Cross" + std::to_string(++Number);
				}
				while (FindCross(Book, Child.Strain) != nullptr);
				Book.Crosses.push_back({ Child.Strain, Mother.Strain, Father.Strain, Child.Generation });
			}
			return Child;
		}
	}

	bool IsEmpty(const FCrossBook& Book)
	{
		return Book.Crosses.empty() && Book.Envelopes.empty() && Book.Loose.empty() && Book.Lots == 0;
	}

	const FCross* FindCross(const FCrossBook& Book, const std::string& Strain)
	{
		for (const FCross& Cross : Book.Crosses)
		{
			if (SameRowName(Cross.Key, Strain))
			{
				return &Cross;
			}
		}
		return nullptr;
	}

	const FEnvelope* FindEnvelope(const FCrossBook& Book, int Lot)
	{
		for (const FEnvelope& Envelope : Book.Envelopes)
		{
			if (Envelope.Lot == Lot)
			{
				return &Envelope;
			}
		}
		return nullptr;
	}

	FBred BredOf(const FPlantLine& Line, const std::string& StrainRow)
	{
		return Line.Own.Strain.empty() ? FBred{ StrainRow, 0 } : Line.Own;
	}

	std::string ProductOf(const FCrossBook& Book, const FPlantLine& Line)
	{
		return FindCross(Book, Line.Own.Strain) != nullptr ? Line.Own.Strain : std::string();
	}

	void PollenLanded(FCrossBook& Book, FPlantLine& Mother, const FBred& Father)
	{
		Mother.Father = Father;
		Mother.Lot = Book.Lots < MostCounted ? ++Book.Lots : 0; // with none left to give out, her seeds can't be kept
	}

	int KeepSeeds(FCrossBook& Book, FPlantLine& Mother, const std::string& StrainRow, const FPlantGenes& Genes,
		const FPlant& Plant, const FGeneticsRules& Rules, const FShelfRules& Shelf)
	{
		const int Seeds = std::min(RipeSeedCount(Genes, Plant, Rules), Shelf.SeedsPerEnvelope);
		if (Seeds <= 0 || Shelf.EnvelopesKept <= 0 || Mother.Lot <= 0 || Mother.Father.Strain.empty() || StrainRow.empty()
			|| FindEnvelope(Book, Mother.Lot) != nullptr)
		{
			return 0;
		}
		FEnvelope Envelope;
		Envelope.Lot = Mother.Lot;
		Envelope.Line = WriteDown(Book, BredOf(Mother, StrainRow), Mother.Father);
		Envelope.StrainRow = StrainRow;
		Envelope.Mother = Genes;
		Envelope.Seeds = Seeds;
		Book.Envelopes.push_back(Envelope);
		Mother.Lot = 0; // her seeds are out of her: a second cut finds none, wherever the envelope went
		return Envelope.Lot;
	}

	int EnvelopesOver(const FCrossBook& Book, const FShelfRules& Shelf)
	{
		return std::max(0, static_cast<int>(Book.Envelopes.size()) - std::max(0, Shelf.EnvelopesKept));
	}

	bool TipOut(FCrossBook& Book, int Lot)
	{
		const auto Envelope = EnvelopeAt(Book, Lot);
		if (Envelope == Book.Envelopes.end())
		{
			return false;
		}
		Book.Envelopes.erase(Envelope);
		return true;
	}

	bool TakeSeed(FCrossBook& Book, int Lot, const FStrainLine& MothersRow, const FGeneticsRules& Rules,
		const FShelfRules& Shelf, std::uint64_t Run, FSownSeed& Out)
	{
		const auto Envelope = EnvelopeAt(Book, Lot);
		if (Envelope == Book.Envelopes.end() || Envelope->Planted >= Envelope->Seeds || EnvelopesOver(Book, Shelf) > 0)
		{
			return false;
		}
		FPlantGenes Mother = Envelope->Mother;
		RestoreLine(Mother, MothersRow); // a loaded envelope has her genes and not her row's numbers
		if (FindCross(Book, Envelope->Line.Strain) == nullptr)
		{
			// Two of one bought strain are no strangers, even when one of them came in a packet.
			TakeStrainPattern(Mother.Genome, MothersRow.LineId, Rules);
			TakeStrainPattern(Mother.Father, MothersRow.LineId, Rules);
		}
		Out = FSownSeed();
		Out.StrainRow = Envelope->StrainRow;
		Out.Line.Own = Envelope->Line;
		Out.Genes = SeedFromSeededPlant(Mother, Rules, EnvelopeSeedId(Run, Lot, Envelope->Planted));
		if (++Envelope->Planted >= Envelope->Seeds)
		{
			Book.Envelopes.erase(Envelope);
		}
		return true;
	}

	FPlantGenes TakeLooseSeed(FCrossBook& Book, const std::string& SeedRow, const FStrainLine& Line,
		const FGeneticsRules& Rules, std::uint64_t Run)
	{
		auto Kind = std::find_if(Book.Loose.begin(), Book.Loose.end(), [&SeedRow](const FLooseSeeds& One) { return SameRowName(One.SeedRow, SeedRow); });
		if (Kind == Book.Loose.end())
		{
			Kind = Book.Loose.insert(Kind, FLooseSeeds{ SeedRow, 0 });
		}
		const FPlantGenes Seed = SeedFromStrain(Line, Rules, SeedIdFor(RowOfSeeds(Run, SeedRow), Kind->Planted));
		Kind->Planted = OneMore(Kind->Planted);
		return Seed;
	}
}
