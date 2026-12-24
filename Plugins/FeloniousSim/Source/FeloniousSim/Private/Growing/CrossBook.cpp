#include "Growing/CrossBook.h"

#include <algorithm>

namespace PlantSim
{
	namespace
	{
		// Every envelope and every kind of loose seed rolls from a row of numbers of its own.
		std::uint64_t RowOfSeeds(std::uint64_t Run, const std::string& Name)
		{
			return SeedIdFor(Run ^ LineIdFor(Name.c_str()), 0);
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
			const bool bOneStrain = Mother.Strain == Father.Strain;
			FBred Child;
			Child.Strain = Mother.Strain;
			Child.Generation = bOneStrain ? std::max(Mother.Generation, Father.Generation) + 1 : 1;
			for (FCross& Cross : Book.Crosses)
			{
				const bool bSameParents = (Cross.Mother == Mother.Strain && Cross.Father == Father.Strain)
					|| (Cross.Mother == Father.Strain && Cross.Father == Mother.Strain);
				if (bOneStrain ? Cross.Key == Mother.Strain : bSameParents)
				{
					Child.Strain = Cross.Key;
					Cross.Newest = std::max(Cross.Newest, Child.Generation);
					return Child;
				}
			}
			if (!bOneStrain)
			{
				// None ever leaves the book, so counting them never gives a key twice.
				Child.Strain = "Cross" + std::to_string(Book.Crosses.size() + 1);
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
			if (Cross.Key == Strain)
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
		Mother.Lot = ++Book.Lots;
	}

	int KeepSeeds(FCrossBook& Book, const FPlantLine& Mother, const std::string& StrainRow, const FPlantGenes& Genes,
		const FPlant& Plant, const FGeneticsRules& Rules, const FShelfRules& Shelf)
	{
		const int Seeds = std::min(RipeSeedCount(Genes, Plant, Rules), Shelf.SeedsPerEnvelope);
		if (Seeds <= 0 || Shelf.EnvelopesKept <= 0 || Mother.Lot <= 0 || Mother.Father.Strain.empty()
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
			const std::uint64_t Strain = LineIdFor(Envelope->Line.Strain.c_str());
			TakeStrainPattern(Mother.Genome, Strain, Rules);
			TakeStrainPattern(Mother.Father, Strain, Rules);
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
		auto Kind = std::find_if(Book.Loose.begin(), Book.Loose.end(), [&SeedRow](const FLooseSeeds& One) { return One.SeedRow == SeedRow; });
		if (Kind == Book.Loose.end())
		{
			Kind = Book.Loose.insert(Kind, FLooseSeeds{ SeedRow, 0 });
		}
		return SeedFromStrain(Line, Rules, SeedIdFor(RowOfSeeds(Run, SeedRow), Kind->Planted++));
	}
}
