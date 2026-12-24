// The cross book: what the player has bred, in plain C++ with no Unreal headers, like
// StrainGenetics.h.
//
// StrainGenetics.h makes a seed from two parents and doesn't know what either is called.
// This file does. It says which seeds are one strain and how many generations on, holds
// the envelopes on the shelf, and gives the next seed out of each. The rules are 8 to 10
// of docs/proposals/your-own-cross.md.
//
// How the game uses it:
//   - every pot keeps an FPlantLine beside its plant. A bought plant's is empty;
//   - when SpreadPollen says a plant was seeded, call PollenLanded with the father's BredOf;
//   - at the cut, before the plant is taken down, call KeepSeeds;
//   - ask EnvelopesOver after it, and TipOut the one the player picks;
//   - to plant, call TakeSeed or TakeLooseSeed.
//
// Nothing here is rolled when it is asked for: the same run, envelope and count always give
// the same plant. The book is section 13 of the save (Saving/CrossBookSave.h). The pot, the
// seed count and the book change together, so save them as one action.

#pragma once

#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"

#include <cstdint>
#include <string>
#include <vector>

namespace PlantSim
{
	// No count in the book goes past this, because a save can't hold more. No real run gets near.
	inline constexpr int MostCounted = 2000000000;

	// What a plant or a seed is: a strain, and how many generations it was bred at home.
	struct FBred
	{
		std::string Strain; // a DT_PlantStrains row, or the Key of a cross in the book
		int Generation = 0; // 0: bought. 1: the first seeds of a cross (F1). 2: F2, and so on
	};

	// What a pot keeps about its plant besides its genes.
	struct FPlantLine
	{
		FBred Own;    // no strain: bought, so its DT_PlantStrains row says what it is (BredOf)
		FBred Father; // whose pollen reached it. No strain: none has
		int Lot = 0;  // the number its seeds are rolled from, given out when the pollen lands
	};

	// A strain the player made.
	struct FCross
	{
		std::string Key;    // "Cross1": also the key of its product, where its name is
		std::string Mother; // the two strains it is of, the way round it was first made
		std::string Father;
		int Newest = 1;     // the newest generation there has been
	};

	// An envelope of seeds, all of one harvest.
	struct FEnvelope
	{
		int Lot = 0;           // its number: the mother's FPlantLine::Lot
		FBred Line;            // what the seeds in it are
		std::string StrainRow; // the mother's DT_PlantStrains row, which her seeds keep
		FPlantGenes Mother;    // the mother as she was cut, with the father's genes in her
		int Seeds = 0;         // how many went in
		int Planted = 0;       // how many of those are gone. They come out in order
	};

	// How many loose seeds of one kind the player has planted in this run.
	struct FLooseSeeds
	{
		std::string SeedRow; // the DT_Seeds row
		int Planted = 0;
	};

	struct FCrossBook
	{
		std::vector<FCross> Crosses;      // in the order they were made. None ever leaves
		std::vector<FEnvelope> Envelopes; // the shelf, oldest first
		std::vector<FLooseSeeds> Loose;
		int Lots = 0;                     // how many lot numbers were given out
	};

	// From DT_GameRules. With either at 0, seeds can't be kept.
	struct FShelfRules
	{
		int SeedsPerEnvelope = 0;
		int EnvelopesKept = 0;
	};

	// A seed ready to plant: what the pot gets besides a new plant (NewPlant).
	struct FSownSeed
	{
		std::string StrainRow;
		FPlantLine Line;
		FPlantGenes Genes;
	};

	bool IsEmpty(const FCrossBook& Book); // as at the start of a run: nothing to save

	const FCross* FindCross(const FCrossBook& Book, const std::string& Strain); // null for a bought strain
	const FEnvelope* FindEnvelope(const FCrossBook& Book, int Lot);             // null: not on the shelf

	// What a plant is, with StrainRow the DT_PlantStrains row its pot holds.
	FBred BredOf(const FPlantLine& Line, const std::string& StrainRow);

	// The product its bud belongs to: the key of its cross, or nothing for a bought strain,
	// whose bud belongs to the run's own product.
	std::string ProductOf(const FCrossBook& Book, const FPlantLine& Line);

	// Pollen just reached the plant of this line. Father is what the plant that shed it is
	// (BredOf). From here on every seed of hers is settled. Call it once for each pot that
	// SpreadPollen returns: a second call would roll her seeds again.
	void PollenLanded(FCrossBook& Book, FPlantLine& Mother, const FBred& Father);

	// Puts a plant's ripe seeds in an envelope at the end of the shelf and writes the cross
	// down. Call it before she is cut, because the pot forgets her after that. Returns the
	// envelope's number, or 0 when there is nothing to keep: no ripe seeds, no shelf, or
	// they are kept already. It takes the lot number out of her, so save her pot in the same
	// action. A full shelf still takes the envelope: ask EnvelopesOver.
	int KeepSeeds(FCrossBook& Book, FPlantLine& Mother, const std::string& StrainRow, const FPlantGenes& Genes,
		const FPlant& Plant, const FGeneticsRules& Rules, const FShelfRules& Shelf);

	// How many envelopes have to be tipped out before a seed comes out of any. 0: they all fit.
	int EnvelopesOver(const FCrossBook& Book, const FShelfRules& Shelf);

	// Tips an envelope out. Its cross stays in the book. False: there is no such envelope.
	bool TipOut(FCrossBook& Book, int Lot);

	// Takes the next seed out of an envelope, and the envelope off the shelf after its last.
	// MothersRow is the strain of the envelope's StrainRow, and Run the run's own number.
	// False, with nothing changed, when it isn't on the shelf or EnvelopesOver isn't 0.
	bool TakeSeed(FCrossBook& Book, int Lot, const FStrainLine& MothersRow, const FGeneticsRules& Rules,
		const FShelfRules& Shelf, std::uint64_t Run, FSownSeed& Out);

	// The next loose seed of a kind, bought or found: SeedRow is its DT_Seeds row and Line
	// what that row holds. How many the player has is the seed count's to keep.
	FPlantGenes TakeLooseSeed(FCrossBook& Book, const std::string& SeedRow, const FStrainLine& Line,
		const FGeneticsRules& Rules, std::uint64_t Run);
}
