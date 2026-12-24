// Automated tests for the cross book (step R4 of docs/proposals/your-own-cross.md): which
// seeds are one strain and how many generations on, the envelopes on the shelf, and that
// the next seed out of each is always the same plant.
// Run them with: bash Tools/test-sim.sh

#include "GeneticsData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Growing/ClosetPollen.h"
#include "Growing/CrossBook.h"
#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	const std::string Maui = "RentParty";
	const std::string Kush = "QuietNeighbor";
	constexpr std::uint64_t Run = 20261224;
	constexpr FShelfRules Shelf{ 10, 3 };

	const SimTest::FGeneticsData& Genetics()
	{
		static const SimTest::FGeneticsData Loaded = []
		{
			const char* Root = std::getenv("SIM_REPO_ROOT");
			const std::string Folder = std::string(Root ? Root : ".") + "/Data";
			return SimTest::LoadGeneticsData(Folder, SimTest::LoadPlantData(Folder + "/Growing"));
		}();
		return Loaded;
	}

	const FGeneticsRules& Rules()
	{
		EXPECT_TRUE(Genetics().Rules.count("GrowersCut") == 1, "genetics row missing: GrowersCut");
		return Genetics().RulesRow("GrowersCut");
	}

	const FStrainLine& RowOf(const std::string& SeedRow)
	{
		EXPECT_TRUE(Genetics().Lines.count(SeedRow) == 1, "seed row missing: " + SeedRow);
		return Genetics().Line(SeedRow);
	}

	// A plant in a pot: what grows there, and what the cross book keeps with it.
	struct FPot
	{
		std::string StrainRow;
		FPlantLine Line;
		FPlantGenes Genes;
		FPlant Plant;

		FBred Bred() const { return BredOf(Line, StrainRow); }
	};

	void InFlower(FPot& Pot, float Progress)
	{
		Pot.Plant.Stage = EStage::Flowering;
		Pot.Plant.FlowerProgress = Progress;
		Pot.Plant.BudGrams = 40.f * Progress;
	}

	// A bought plant of the sex asked for, in flower. No packet of Maui Wowie holds a male, so
	// that one stands for a son of hers bred back until nothing else is left.
	FPot Bought(const std::string& SeedRow, bool bMale, int Number = 0)
	{
		FPot Pot;
		Pot.StrainRow = SeedRow == "QuietNeighborRegular" ? Kush : SeedRow;
		Pot.Genes = SeedFromStrain(RowOf(SeedRow), Rules(), SeedIdFor(500, Number));
		Pot.Genes.Genome.bMale = bMale;
		InFlower(Pot, bMale ? 0.6f : 0.3f);
		return Pot;
	}

	FPot BoughtMale(const std::string& Strain, int Number = 0)
	{
		return Bought(Strain == Kush ? "QuietNeighborRegular" : Strain, true, Number);
	}

	// His pollen reaches her, and she grows on until the seeds are ripe.
	void Cross(FCrossBook& Book, FPot& Mother, const FPot& Father)
	{
		EXPECT_TRUE(Pollinate(Mother.Genes, Mother.Plant, Father.Genes, Father.Plant, Rules()), "his pollen reaches her");
		PollenLanded(Book, Mother.Line, Father.Bred());
		InFlower(Mother, 1.1f);
	}

	int Keep(FCrossBook& Book, FPot& Mother, const FShelfRules& Rule = Shelf)
	{
		return KeepSeeds(Book, Mother.Line, Mother.StrainRow, Mother.Genes, Mother.Plant, Rules(), Rule);
	}

	// Makes an envelope of the cross and gives its number.
	int Envelope(FCrossBook& Book, FPot Mother, const FPot& Father)
	{
		Cross(Book, Mother, Father);
		const int Lot = Keep(Book, Mother);
		EXPECT_TRUE(Lot > 0, "her ripe seeds fill an envelope");
		return Lot;
	}

	FPot Sow(FCrossBook& Book, int Lot, std::uint64_t InRun = Run)
	{
		FPot Pot;
		const FEnvelope* Found = FindEnvelope(Book, Lot);
		EXPECT_TRUE(Found != nullptr, "the envelope is on the shelf");
		if (Found == nullptr)
		{
			return Pot;
		}
		FSownSeed Seed;
		EXPECT_TRUE(TakeSeed(Book, Lot, RowOf(Found->StrainRow), Rules(), Shelf, InRun, Seed), "a seed comes out of the envelope");
		Pot.StrainRow = Seed.StrainRow;
		Pot.Line = Seed.Line;
		Pot.Genes = Seed.Genes;
		return Pot;
	}

	// The next plant of that sex out of the envelope, in flower.
	FPot SowUntil(FCrossBook& Book, int Lot, bool bMale)
	{
		while (FindEnvelope(Book, Lot) != nullptr)
		{
			FPot Pot = Sow(Book, Lot);
			if (IsMale(Pot.Genes) == bMale)
			{
				InFlower(Pot, bMale ? 0.6f : 0.3f);
				return Pot;
			}
		}
		EXPECT_TRUE(false, bMale ? "no son in the whole envelope" : "no daughter in the whole envelope");
		return FPot();
	}

	bool SamePlant(const FPlantGenes& A, const FPlantGenes& B)
	{
		bool bSame = A.bHasGenome == B.bHasGenome && A.Genome.bMale == B.Genome.bMale && A.Evenness == B.Evenness && A.Scent == B.Scent
			&& A.Genome.FounderStability == B.Genome.FounderStability;
		for (int Trait = 0; Trait < TraitCount; ++Trait)
		{
			bSame = bSame && A.Luck[Trait] == B.Luck[Trait];
			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				bSame = bSame && A.Genome.Copies[Trait][Slot][0] == B.Genome.Copies[Trait][Slot][0]
					&& A.Genome.Copies[Trait][Slot][1] == B.Genome.Copies[Trait][Slot][1];
			}
		}
		for (int Copy = 0; Copy < 2; ++Copy)
		{
			bSame = bSame && A.Genome.AutoflowerCopies[Copy] == B.Genome.AutoflowerCopies[Copy]
				&& A.Genome.ScentCopies[Copy] == B.Genome.ScentCopies[Copy];
		}
		return bSame && Express(A, Rules()).MaxDryYieldGrams == Express(B, Rules()).MaxDryYieldGrams;
	}

	std::string Said(const FBred& Bred)
	{
		return Bred.Strain + " " + std::to_string(Bred.Generation);
	}
}

// ---- Which seeds are one strain ----

SIM_TEST("cross book: the same two strains are the same cross, whichever was the mother")
{
	FCrossBook Book;
	const int First = Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	EXPECT_TRUE(Book.Crosses.size() == 1 && FindEnvelope(Book, First)->Line.Strain == Book.Crosses[0].Key, "one cross");
	const std::string Key = Book.Crosses[0].Key;
	EXPECT_TRUE(Book.Crosses[0].Mother == Maui && Book.Crosses[0].Father == Kush && Book.Crosses[0].Newest == 1, "it knows its parents, mother first");
	EXPECT_TRUE(FindEnvelope(Book, First)->StrainRow == Maui, "seeds of a Maui Wowie mother fall back on her row");

	const int Other = Envelope(Book, Bought(Kush, false), BoughtMale(Maui));
	EXPECT_TRUE(Book.Crosses.size() == 1, "still one cross the other way round");
	EXPECT_TRUE(Book.Crosses[0].Mother == Maui && Book.Crosses[0].Father == Kush, "it keeps the parents in the order it was first made");
	EXPECT_TRUE(FindEnvelope(Book, Other)->Line.Strain == Key && FindEnvelope(Book, Other)->Line.Generation == 1, "the same strain, a first generation again");
	EXPECT_TRUE(FindEnvelope(Book, Other)->StrainRow == Kush, "and these fall back on the Kush's row");
	EXPECT_TRUE(Said(Sow(Book, Other).Bred()) == Key + " 1", "a plant from it is that cross");
}

SIM_TEST("cross book: two plants of one cross give the same cross a generation on")
{
	FCrossBook Book;
	const int F1 = Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	const std::string Key = Book.Crosses[0].Key;
	const FPot Son = SowUntil(Book, F1, true);
	const FPot Daughter = SowUntil(Book, F1, false);
	EXPECT_TRUE(Said(Daughter.Bred()) == Key + " 1" && Son.Line.Lot == 0 && Son.Line.Father.Strain.empty(), "F1, with no seeds of its own yet");

	const int F2 = Envelope(Book, Daughter, Son);
	EXPECT_TRUE(Book.Crosses.size() == 1 && Said(FindEnvelope(Book, F2)->Line) == Key + " 2", "F1 on F1 is F2");
	EXPECT_TRUE(Book.Crosses[0].Newest == 2, "the book keeps the newest generation");

	const FPot SonOfTwo = SowUntil(Book, F2, true);
	const int F3 = Envelope(Book, Daughter, SonOfTwo);
	EXPECT_TRUE(Said(FindEnvelope(Book, F3)->Line) == Key + " 3" && Book.Crosses[0].Newest == 3, "it counts from the older of the two");

	Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	EXPECT_TRUE(Book.Crosses.size() == 1 && Book.Crosses[0].Newest == 3, "a new F1 beside it takes nothing back");
}

SIM_TEST("cross book: a son of the cross on a new Maui Wowie is a new cross")
{
	FCrossBook Book;
	const int F1 = Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	const std::string First = Book.Crosses[0].Key;
	const FPot Son = SowUntil(Book, F1, true);
	const int Back = Envelope(Book, Bought(Maui, false, 7), Son);
	EXPECT_TRUE(Book.Crosses.size() == 2 && Book.Crosses[1].Key != First, "a second cross");
	EXPECT_TRUE(Book.Crosses[1].Mother == Maui && Book.Crosses[1].Father == First && Book.Crosses[1].Newest == 1, "Maui Wowie by the first cross");
	EXPECT_TRUE(Said(FindEnvelope(Book, Back)->Line) == Book.Crosses[1].Key + " 1", "and its seeds are the first of that");
	EXPECT_TRUE(Book.Crosses[0].Mother == Maui && Book.Crosses[0].Father == Kush && Book.Crosses[0].Newest == 1, "the first cross is as it was");
	EXPECT_TRUE(FindCross(Book, First) == &Book.Crosses[0] && FindCross(Book, Book.Crosses[1].Key) == &Book.Crosses[1] && FindCross(Book, Maui) == nullptr,
		"the book finds each by its key, and a bought strain is no cross");
}

SIM_TEST("cross book: a bought strain bred with itself stays that strain")
{
	FCrossBook Book;
	const int Lot = Envelope(Book, Bought(Kush, false), BoughtMale(Kush));
	EXPECT_TRUE(Book.Crosses.empty() && Said(FindEnvelope(Book, Lot)->Line) == Kush + " 1", "Afghan Kush, one generation on, and nothing to name");
	const FPot Daughter = SowUntil(Book, Lot, false);
	EXPECT_TRUE(ProductOf(Book, Daughter.Line).empty(), "its bud is the strain's own");
	const int Next = Envelope(Book, Daughter, BoughtMale(Kush, 3));
	EXPECT_TRUE(Book.Crosses.empty() && Said(FindEnvelope(Book, Next)->Line) == Kush + " 2", "and on");

	const int Mixed = Envelope(Book, Bought(Maui, false), SowUntil(Book, Next, true));
	EXPECT_TRUE(Book.Crosses.size() == 1 && Book.Crosses[0].Father == Kush, "crossed with a Maui Wowie it is an Afghan Kush like any other");
	const FPot First = Sow(Book, Mixed);
	EXPECT_TRUE(ProductOf(Book, First.Line) == Book.Crosses[0].Key, "and the bud of a cross is a product of its own");
}

// ---- Vigor ----

SIM_TEST("cross book: a father of the mother's own strain gives no vigor of a cross")
{
	// The average growth of an envelope's daughters, against a bought mother's.
	const auto Growth = [](const std::string& Father)
	{
		double Sum = 0.0;
		int Count = 0;
		for (int Number = 0; Number < 30; ++Number)
		{
			FCrossBook Book;
			const int Lot = Envelope(Book, Bought(Kush, false, Number), BoughtMale(Father, Number));
			while (FindEnvelope(Book, Lot) != nullptr)
			{
				Sum += static_cast<double>(Express(Sow(Book, Lot).Genes, Rules()).FrameGrowthPerDay);
				++Count;
			}
		}
		return Sum / Count;
	};
	const double OwnKind = Growth(Kush) / static_cast<double>(RowOf(Kush).Strain.FrameGrowthPerDay);
	EXPECT_TRUE(OwnKind > 0.97 && OwnKind < 1.05, "an Afghan Kush father leaves an Afghan Kush: " + std::to_string(OwnKind));
	const double Halfway = 0.5 * static_cast<double>(RowOf(Kush).Strain.FrameGrowthPerDay + RowOf(Maui).Strain.FrameGrowthPerDay);
	const double Stranger = Growth(Maui) / Halfway;
	EXPECT_TRUE(Stranger > 1.1, "a stranger gives the vigor of a cross: " + std::to_string(Stranger));
}

// ---- The shelf ----

SIM_TEST("cross book: an envelope holds ten seeds of one harvest and the rest go in the trash")
{
	FCrossBook Book;
	FPot Mother = Bought(Maui, false);
	Cross(Book, Mother, BoughtMale(Kush));
	const int All = RipeSeedCount(Mother.Genes, Mother.Plant, Rules());
	EXPECT_TRUE(All > 10, "she has more than an envelope holds");
	const int Lot = Keep(Book, Mother);
	EXPECT_TRUE(Book.Envelopes.size() == 1 && Lot > 0 && FindEnvelope(Book, Lot)->Seeds == 10 && FindEnvelope(Book, Lot)->Planted == 0, "ten of them are kept");
	EXPECT_TRUE(Keep(Book, Mother) == 0 && Book.Envelopes.size() == 1, "one harvest never fills a second envelope");
	while (FindEnvelope(Book, Lot) != nullptr)
	{
		Sow(Book, Lot);
	}
	EXPECT_TRUE(Keep(Book, Mother) == 0 && Book.Envelopes.empty(), "nor the same one again once it is empty");
	Mother = Bought(Maui, false);
	Cross(Book, Mother, BoughtMale(Kush));
	EXPECT_TRUE(TipOut(Book, Keep(Book, Mother)) && Keep(Book, Mother) == 0 && Book.Envelopes.empty(), "nor once it is tipped out");

	Mother = Bought(Maui, false);
	Cross(Book, Mother, BoughtMale(Kush));
	Mother.Plant.BudGrams = 3.f;
	const int Few = RipeSeedCount(Mother.Genes, Mother.Plant, Rules());
	const int Small = Keep(Book, Mother);
	EXPECT_TRUE(Few > 0 && Few < 10 && Small > 0 && FindEnvelope(Book, Small)->Seeds == Few, "a poor harvest fills it with what she has");
}

SIM_TEST("cross book: no seeds are kept from a plant that has none to plant, and the book stays as it was")
{
	FCrossBook Book;
	FPot Unseeded = Bought(Maui, false);
	InFlower(Unseeded, 1.1f);
	EXPECT_TRUE(Keep(Book, Unseeded) == 0, "a plant without seeds");

	FPot Pale = Bought(Maui, false);
	Cross(Book, Pale, BoughtMale(Kush));
	InFlower(Pale, 0.4f);
	EXPECT_TRUE(Keep(Book, Pale) == 0, "pale seeds never sprout");

	InFlower(Pale, 1.1f);
	EXPECT_TRUE(Keep(Book, Pale, FShelfRules{ 10, 0 }) == 0 && Keep(Book, Pale, FShelfRules{ 0, 3 }) == 0 && Keep(Book, Pale, FShelfRules{}) == 0,
		"rules without a shelf keep nothing");
	FPot Forgotten = Bought(Maui, false);
	EXPECT_TRUE(Pollinate(Forgotten.Genes, Forgotten.Plant, BoughtMale(Kush).Genes, BoughtMale(Kush).Plant, Rules()), "seeded");
	InFlower(Forgotten, 1.1f);
	EXPECT_TRUE(Keep(Book, Forgotten) == 0, "seeds of a father nobody noted, as in a plant from an older save");
	FPot Rowless = Pale;
	Rowless.StrainRow.clear();
	EXPECT_TRUE(Keep(Book, Rowless) == 0, "a mother with no strain row, whose seeds nothing could be grown from");
	EXPECT_TRUE(Book.Envelopes.empty() && Book.Crosses.empty(), "nothing is written down");
	EXPECT_TRUE(Keep(Book, Pale) > 0, "the same plant with a shelf");
}

SIM_TEST("cross book: a fourth envelope asks which one to tip out, and nothing is planted until it has its answer")
{
	for (int Tipped = 0; Tipped < 4; ++Tipped)
	{
		FCrossBook Book;
		std::vector<int> Lots;
		for (int Number = 0; Number < 3; ++Number)
		{
			Lots.push_back(Envelope(Book, Bought(Maui, false, Number), BoughtMale(Kush, Number)));
		}
		EXPECT_TRUE(EnvelopesOver(Book, Shelf) == 0, "three fit on the shelf");
		Lots.push_back(Envelope(Book, Bought(Maui, false, 9), BoughtMale(Kush, 9)));
		EXPECT_TRUE(EnvelopesOver(Book, Shelf) == 1 && Book.Envelopes.size() == 4, "a fourth asks");

		FSownSeed Seed;
		EXPECT_TRUE(!TakeSeed(Book, Lots[0], RowOf(Maui), Rules(), Shelf, Run, Seed) && FindEnvelope(Book, Lots[0])->Planted == 0, "no seed comes out before the answer");
		EXPECT_TRUE(!TipOut(Book, 99) && Book.Envelopes.size() == 4, "an envelope that isn't there can't be tipped out");
		EXPECT_TRUE(TipOut(Book, Lots[static_cast<std::size_t>(Tipped)]) && EnvelopesOver(Book, Shelf) == 0, "any of the four can go");
		EXPECT_TRUE(FindEnvelope(Book, Lots[static_cast<std::size_t>(Tipped)]) == nullptr && Book.Envelopes.size() == 3, "that one, and no other");
		EXPECT_TRUE(Book.Crosses.size() == 1, "the cross and its name stay");
		EXPECT_TRUE(!IsEmpty(Book), "and so does the book");
		Sow(Book, Lots[Tipped == 0 ? 1 : 0]);
	}
}

// ---- The next seed ----

SIM_TEST("cross book: an envelope gives the same ten plants in the same order, whenever they are planted")
{
	FCrossBook Book;
	const int A = Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	const int B = Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	FCrossBook Mixed = Book;
	std::vector<FPot> FromA;
	std::vector<FPot> FromB;
	for (int Seed = 0; Seed < 10; ++Seed)
	{
		EXPECT_TRUE(FindEnvelope(Book, A) != nullptr && FindEnvelope(Book, A)->Planted == Seed, "it counts what is gone");
		FromA.push_back(Sow(Book, A));
	}
	EXPECT_TRUE(FindEnvelope(Book, A) == nullptr && FindEnvelope(Book, B) != nullptr && Book.Crosses.size() == 1, "an empty envelope is gone, and its cross isn't");
	for (int Seed = 0; Seed < 10; ++Seed)
	{
		FromB.push_back(Sow(Book, B));
	}
	// Again, with the two envelopes in turn and another made in between.
	for (std::size_t Seed = 0; Seed < 10; ++Seed)
	{
		if (Seed == 5)
		{
			Envelope(Mixed, Bought(Kush, false), BoughtMale(Kush));
		}
		EXPECT_TRUE(SamePlant(Sow(Mixed, B).Genes, FromB[Seed].Genes) && SamePlant(Sow(Mixed, A).Genes, FromA[Seed].Genes),
			"seed " + std::to_string(Seed) + " is the same plant");
	}
	int Alike = 0;
	for (std::size_t One = 0; One < 10; ++One)
	{
		for (std::size_t Two = 0; Two < 10; ++Two)
		{
			Alike += SamePlant(FromA[One].Genes, FromB[Two].Genes) ? 1 : 0;
			Alike += One != Two && SamePlant(FromA[One].Genes, FromA[Two].Genes) ? 1 : 0;
		}
	}
	EXPECT_TRUE(Alike == 0, "no two seeds are the same plant, not even from the same two parents");
}

SIM_TEST("cross book: every seed is settled when the pollen lands, whichever plant is cut first and however late")
{
	FCrossBook Book;
	FPot One = Bought(Maui, false, 1);
	FPot Two = Bought(Maui, false, 2);
	Cross(Book, One, BoughtMale(Kush));
	Cross(Book, Two, BoughtMale(Kush));
	const int First = One.Line.Lot;
	const int Second = Two.Line.Lot;
	EXPECT_TRUE(First > 0 && Second > 0 && First != Second, "each plant's seeds have a number of their own");
	FCrossBook Later = Book;
	FPot LateOne = One;
	FPot LateTwo = Two;
	Keep(Book, One);
	Keep(Book, Two);
	InFlower(LateOne, 1.3f);
	Keep(Later, LateTwo);
	Keep(Later, LateOne);
	for (int Seed = 0; Seed < 10; ++Seed)
	{
		EXPECT_TRUE(SamePlant(Sow(Book, First).Genes, Sow(Later, First).Genes), "the first plant's seeds");
		EXPECT_TRUE(SamePlant(Sow(Book, Second).Genes, Sow(Later, Second).Genes), "the second plant's seeds");
	}
}

SIM_TEST("cross book: another run rolls other seeds")
{
	FCrossBook Book;
	const int Lot = Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	FCrossBook Other = Book;
	EXPECT_TRUE(!SamePlant(Sow(Book, Lot, Run).Genes, Sow(Other, Lot, Run + 1).Genes), "the same envelope in the next run");
}

SIM_TEST("cross book: the next loose seed of a kind is always the same plant")
{
	FCrossBook Book;
	std::vector<FPlantGenes> Bag;
	for (int Seed = 0; Seed < 5; ++Seed)
	{
		Bag.push_back(TakeLooseSeed(Book, "Bagseed", RowOf("Bagseed"), Rules(), Run));
	}
	EXPECT_TRUE(!IsEmpty(Book), "the book remembers how many are gone");
	FCrossBook Mixed;
	for (std::size_t Seed = 0; Seed < 5; ++Seed)
	{
		TakeLooseSeed(Mixed, "QuietNeighborRegular", RowOf("QuietNeighborRegular"), Rules(), Run);
		EXPECT_TRUE(SamePlant(TakeLooseSeed(Mixed, "Bagseed", RowOf("Bagseed"), Rules(), Run), Bag[Seed]), "whatever else is planted in between");
		for (std::size_t Earlier = 0; Earlier < Seed; ++Earlier)
		{
			EXPECT_TRUE(!SamePlant(Bag[Earlier], Bag[Seed]), "each is a plant of its own");
		}
	}
	FCrossBook NextRun;
	EXPECT_TRUE(!SamePlant(TakeLooseSeed(NextRun, "Bagseed", RowOf("Bagseed"), Rules(), Run + 1), Bag[0]), "and another run finds others");
	EXPECT_TRUE(Bag[0].Line.PotencyPercent == RowOf("Bagseed").Strain.PotencyPercent, "on its strain's row");
}

SIM_TEST("cross book: capitals in a row's name change nothing, since a packaged game may spell it another way")
{
	FCrossBook Book;
	Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	FPot Mother = Bought(Maui, false);
	Mother.StrainRow = "rentParty";
	FPot Father = BoughtMale(Kush);
	Father.StrainRow = "Quietneighbor";
	Cross(Book, Mother, Father);
	EXPECT_TRUE(Keep(Book, Mother) > 0 && Book.Crosses.size() == 1, "the same two parents are the same cross");
	const FPot Own = Bought(Kush, false);
	Envelope(Book, Own, Father);
	EXPECT_TRUE(Book.Crosses.size() == 1, "and two Afghan Kush are no cross");

	FCrossBook Loose;
	const FPlantGenes First = TakeLooseSeed(Loose, "Bagseed", RowOf("Bagseed"), Rules(), Run);
	const FPlantGenes Second = TakeLooseSeed(Loose, "Bagseed", RowOf("Bagseed"), Rules(), Run);
	FCrossBook Spelled;
	EXPECT_TRUE(SamePlant(TakeLooseSeed(Spelled, "BagSeed", RowOf("Bagseed"), Rules(), Run), First)
		&& SamePlant(TakeLooseSeed(Spelled, "bagseed", RowOf("Bagseed"), Rules(), Run), Second) && Spelled.Loose.size() == 1, "one kind of loose seed is counted once");
}

SIM_TEST("cross book: a new cross never gets the key of one there is")
{
	FCrossBook Book;
	Book.Crosses = { { "Cross2", "Bagseed", Kush, 1 } };
	Envelope(Book, Bought(Maui, false), BoughtMale(Kush));
	EXPECT_TRUE(Book.Crosses.size() == 2 && Book.Crosses[1].Key == "Cross3", "even in a book with a gap in it: " + Book.Crosses[1].Key);
}

SIM_TEST("cross book: the grower's cut keeps three envelopes of ten, and version one none")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const SimTest::FCsvTable Presets = SimTest::ReadCsv(std::string(Root ? Root : ".") + "/Data/Core/DT_GameRules.csv");
	const int Seeds = SimTest::ColumnIndex(Presets, "SeedsPerEnvelope");
	const int Kept = SimTest::ColumnIndex(Presets, "EnvelopesKept");
	EXPECT_TRUE(Seeds > 0 && Kept > 0, "the two columns are there");
	int Found = 0;
	for (const std::vector<std::string>& Row : Presets.Rows)
	{
		const std::string Shelves = Seeds > 0 && Kept > 0 ? Row[static_cast<std::size_t>(Seeds)] + " " + Row[static_cast<std::size_t>(Kept)] : "";
		Found += (Row[0] == "GrowersCut" || Row[0] == "Phone") && Shelves == "10 3" ? 1 : 0;
		Found += Row[0] == "VersionOne" && Shelves == "0 0" ? 1 : 0;
	}
	EXPECT_TRUE(Found == 3, "as the plan says");
}

SIM_TEST("cross book: a new book is empty")
{
	FCrossBook Book;
	EXPECT_TRUE(IsEmpty(Book) && EnvelopesOver(Book, Shelf) == 0 && FindEnvelope(Book, 0) == nullptr && FindEnvelope(Book, 1) == nullptr, "nothing in it");
	FSownSeed Seed;
	EXPECT_TRUE(!TakeSeed(Book, 1, RowOf(Maui), Rules(), Shelf, Run, Seed) && !TipOut(Book, 1), "and nothing to take or tip out");
	FPlantLine Line;
	EXPECT_TRUE(Said(BredOf(Line, Maui)) == Maui + " 0" && ProductOf(Book, Line).empty(), "a plant from before it is its strain row's, bought");
	PollenLanded(Book, Line, FBred{ Kush, 0 });
	EXPECT_TRUE(!IsEmpty(Book) && Line.Lot == 1, "the numbers given out are part of it");
}
