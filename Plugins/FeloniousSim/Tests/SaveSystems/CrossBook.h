// The cross book (Growing/CrossBook.h) for the save's tests: section 13. See README.md.

#pragma once

#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"

#include "Growing/ClosetPollen.h"
#include "Growing/CrossBook.h"
#include "Saving/CrossBookSave.h"

#include <cstdint>
#include <string>
#include <utility>

SAVE_FIELDS(PlantSim::FCrossBook, Crosses, Envelopes, Loose, Lots)
SAVE_FIELDS(PlantSim::FCross, Key, Mother, Father, Newest)
SAVE_FIELDS(PlantSim::FEnvelope, Lot, Line, StrainRow, Mother, Seeds, Planted)
SAVE_FIELDS(PlantSim::FLooseSeeds, SeedRow, Planted)
NOT_SAVED(PlantSim::FShelfRules, FromTables)
NOT_SAVED(PlantSim::FSownSeed, HandedOver, StrainRow, Line, Genes) // the pot it is planted in saves all three
NOT_SAVED(PlantSim::FPollinated, HandedOver, Pot, FatherPot) // PollenLanded writes it into the mother's pot

namespace SimTest::PlayCrosses
{
	using namespace PlantSim;

	inline constexpr std::uint64_t Run = 77;
	inline constexpr FShelfRules Shelf{ 10, 3 };

	// Puts a seed's plant in flower: a male who sheds, or a female who takes his pollen.
	inline FPlant InFlower(float Progress)
	{
		FPlant Plant;
		Plant.Stage = EStage::Flowering;
		Plant.FlowerProgress = Progress;
		Plant.BudGrams = 30.f * Progress;
		return Plant;
	}

	// Two plants make an envelope. Which of the two is the male is decided here, so every try gives seeds.
	inline void Breed(FCrossBook& Book, FSownSeed Mother, FSownSeed Father, std::string& Log)
	{
		const FGeneticsRules& Rules = PlayPot::Genetics().Rules;
		Mother.Genes.Genome.bMale = false;
		Father.Genes.Genome.bMale = true;
		Pollinate(Mother.Genes, InFlower(0.3f), Father.Genes, InFlower(0.6f), Rules);
		PollenLanded(Book, Mother.Line, BredOf(Father.Line, Father.StrainRow));
		const int Lot = KeepSeeds(Book, Mother.Line, Mother.StrainRow, Mother.Genes, InFlower(1.1f), Rules, Shelf);
		const FEnvelope* Envelope = FindEnvelope(Book, Lot);
		Log += "envelope " + std::to_string(Lot) + (Envelope != nullptr ? " of " + Envelope->Line.Strain + " F" + std::to_string(Envelope->Line.Generation) : "") + "; ";
	}

	// The next seed out of an envelope, with what grows out of it written down to the last digit.
	inline FSownSeed Sow(FCrossBook& Book, int Lot, std::string& Log)
	{
		const PlayPot::FGenetics& G = PlayPot::Genetics();
		FSownSeed Seed;
		const FEnvelope* Envelope = FindEnvelope(Book, Lot);
		const bool bCame = Envelope != nullptr && TakeSeed(Book, Lot, G.Genes.Line(Envelope->StrainRow), G.Rules, Shelf, Run, Seed);
		const FStrain Grows = Express(Seed.Genes, G.Rules);
		Log += bCame ? "sown " + Seed.StrainRow + " " + Seed.Line.Own.Strain + (IsMale(Seed.Genes) ? " male; " : " female; ") : std::string("nothing to sow; ");
		Put(Log, "plant", Grows.MaxDryYieldGrams, Grows.PotencyPercent, Grows.FrameGrowthPerDay, Seed.Genes.Evenness);
		return Seed;
	}

	inline FSownSeed Loose(FCrossBook& Book, const std::string& SeedRow, const std::string& StrainRow, std::string& Log)
	{
		const PlayPot::FGenetics& G = PlayPot::Genetics();
		FSownSeed Seed;
		Seed.StrainRow = StrainRow;
		Seed.Genes = TakeLooseSeed(Book, SeedRow, G.Genes.Line(SeedRow), G.Rules, Run);
		Put(Log, "loose", Express(Seed.Genes, G.Rules).MaxDryYieldGrams);
		return Seed;
	}
}

namespace SimTest::SaveSystem
{
	struct CrossBook
	{
		using FSave = PlantSim::FCrossBook;
		static constexpr const char* Name = "cross book";
		static constexpr std::uint16_t Kind = SaveSim::Section::CrossBook;
		static constexpr const char* Key = "";

		// Two crosses, the second of them with the first, an envelope of each and loose seeds of two kinds.
		static FSave Example()
		{
			FSave Book;
			Book.Lots = 7;
			Book.Crosses = { { "Cross1", "RentParty", "QuietNeighbor", 3 }, { "Cross2", "RentParty", "Cross1", 1 } };
			PlantSim::FEnvelope Old;
			Old.Lot = 4;
			Old.Line = { "Cross1", 3 };
			Old.StrainRow = "RentParty";
			Old.Mother = SaveSample::Pot().Genes;
			Old.Seeds = 10;
			Old.Planted = 6;
			PlantSim::FEnvelope New = Old;
			New.Lot = 7;
			New.Line = { "Cross2", 1 };
			New.StrainRow = "QuietNeighbor";
			New.Mother.Genome = SaveSample::Genome(0.5f, false);
			New.Seeds = 8;
			New.Planted = 2;
			Book.Envelopes = { Old, New };
			Book.Loose = { { "Bagseed", 2 }, { "QuietNeighborRegular", 5 } };
			return Book;
		}

		static FSave Start() { return FSave(); }

		// One evening with the seeds: an envelope tipped out when the shelf is too full, seeds
		// planted, or two plants crossed, bought ones or two that came out of an envelope.
		static void Step(FSave& Book, int Number, std::string& Log)
		{
			namespace Play = SimTest::PlayCrosses;
			FScriptDice Dice(Number);
			const auto AnyLot = [&Book, &Dice] { return Book.Envelopes[static_cast<std::size_t>(Dice.Below(static_cast<int>(Book.Envelopes.size())))].Lot; };
			while (PlantSim::EnvelopesOver(Book, Play::Shelf) > 0)
			{
				const int Lot = AnyLot();
				Log += "tipped out " + std::to_string(Lot) + "; ";
				PlantSim::TipOut(Book, Lot);
			}
			if (!Book.Envelopes.empty() && !Dice.OneIn(4))
			{
				PlantSim::FSownSeed One = Play::Sow(Book, AnyLot(), Log);
				if (!Book.Envelopes.empty() && Dice.OneIn(3))
				{
					PlantSim::FSownSeed Two = Play::Sow(Book, AnyLot(), Log);
					Play::Breed(Book, std::move(One), std::move(Two), Log);
				}
				else if (Dice.OneIn(3))
				{
					Play::Breed(Book, std::move(One), Play::Loose(Book, "QuietNeighborRegular", "QuietNeighbor", Log), Log);
				}
			}
			else
			{
				PlantSim::FSownSeed Mother = Dice.OneIn(2) ? Play::Loose(Book, "Bagseed", "Bagseed", Log) : Play::Loose(Book, "RentParty", "RentParty", Log);
				Play::Breed(Book, std::move(Mother), Play::Loose(Book, "QuietNeighborRegular", "QuietNeighbor", Log), Log);
			}
			Log += std::to_string(Book.Crosses.size()) + " crosses, " + std::to_string(Book.Envelopes.size()) + " envelopes";
		}

		static SaveSim::FSection Write(const FSave& In) { return SaveSim::WriteCrossBook(In); }
		static bool Read(const SaveSim::FSection& Saved, FSave& Out, std::string& Problem) { return SaveSim::ReadCrossBook(Saved, Out, Problem); }
	};
}
