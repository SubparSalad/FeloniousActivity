// Automated tests for saving and loading what the player has bred: the cross book (section 13),
// and beside it what the pot and the tray keep of a cross.
// Run them with: bash Tools/test-sim.sh
//
// That every value comes back, and that cut-off and flipped copies are refused, is checked for
// every section at once in SaveCoverageTests.cpp. Here:
//   - months of breeding end the same with the game closed and opened again all along;
//   - whole grows do too, from the pollen to the next plant, with the pots and the tray saved beside the book;
//   - a harvest and its seeds are one action, and a crash never leaves half of it;
//   - an envelope gives the same ten plants whenever the game was closed;
//   - a save from before the book opens as an empty one, and is written as it was;
//   - numbers that would break it are refused;
//   - the frozen save in Fixtures/CrossBookVersion1 loads with the values it was made with.

#include "SaveSystems/CrossBook.h"
#include "SaveFixtureMaker.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Growing/ClosetPollen.h"
#include "Growing/CrossBook.h"
#include "Growing/PlantModel.h"
#include "Saving/CrossBookSave.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <vector>

using namespace PlantSim;
using namespace SaveSim;
using System = SimTest::SaveSystem::CrossBook;
namespace Play = SimTest::PlayCrosses;
namespace Pots = SimTest::PlayPot;

namespace
{
	bool ReloadBook(const FCrossBook& In, FCrossBook& Out)
	{
		std::string Problem;
		return ReadCrossBook(WriteCrossBook(In), Out, Problem);
	}

	// A closet with two pots, the tray the last harvest hangs on, and the book.
	struct FCloset
	{
		FPlantSave Her;
		FPlantSave Him;
		FBatchSave Tray;
		FCrossBook Book;
	};

	// Closes and opens the game, with the book left out while there is nothing in it.
	bool ReloadCloset(const FCloset& In, FCloset& Out)
	{
		std::string Problem;
		if (!Pots::Reload(In.Her, Out.Her) || !Pots::Reload(In.Him, Out.Him) || !ReadBatch(WriteBatch(In.Tray), Out.Tray, Problem))
		{
			return false;
		}
		Out.Book = FCrossBook();
		return IsEmpty(In.Book) || ReloadBook(In.Book, Out.Book);
	}

	// What CrossBookVersion1 was frozen from: the book, a pot whose plant is a cross that pollen
	// reached, and a tray of a cross. Numbers side by side differ, so a swap would be noticed.
	FSections SectionsToFreeze()
	{
		FCrossBook Book = System::Example();
		Book.Lots = 9;
		FSections Sections;
		Sections[{ Section::Plant, "Pot1" }] = WritePlant(SimTest::SaveSample::Pot());
		Sections[{ Section::Batch, "Tray1" }] = WriteBatch(SimTest::SaveSample::Tray());
		Sections[{ Section::CrossBook, "" }] = WriteCrossBook(Book);
		return Sections;
	}

	void Plant(FPlantSave& Pot, const FSownSeed& Seed, bool bMale)
	{
		Pot = Pots::NewPot(Seed.StrainRow);
		Pot.Line = Seed.Line;
		Pot.Genes = Seed.Genes;
		Pot.Genes.Genome.bMale = bMale; // so that every grow gives seeds
	}

	FCloset Moved()
	{
		FCloset Closet;
		std::string Log;
		Plant(Closet.Her, Play::Loose(Closet.Book, "RentParty", "RentParty", Log), false);
		Plant(Closet.Him, Play::Loose(Closet.Book, "QuietNeighborRegular", "QuietNeighbor", Log), true);
		return Closet;
	}

	// The two pots' plants at the cut: her ripe seeds go in an envelope, her buds on the tray,
	// and her two newest seeds in the pots. All of it is one action.
	void CutAndSow(FCloset& Closet, std::string& Log)
	{
		const Pots::FGenetics& G = Pots::Genetics();
		const int Lot = KeepSeeds(Closet.Book, Closet.Her.Line, Closet.Her.StrainRow, Closet.Her.Genes, Closet.Her.Plant, G.Rules, Play::Shelf);
		Closet.Tray.bHasBatch = Harvest(Closet.Her.Plant, Express(Closet.Her.Genes, G.Rules), G.PlantRules, 1.f, Closet.Tray.Batch);
		Closet.Tray.RulesRow = Closet.Her.RulesRow;
		Closet.Tray.ProductKey = ProductOf(Closet.Book, Closet.Her.Line);
		Log += " cut " + Closet.Tray.ProductKey + ", kept " + std::to_string(Lot);
		while (EnvelopesOver(Closet.Book, Play::Shelf) > 0)
		{
			TipOut(Closet.Book, Closet.Book.Envelopes[0].Lot);
		}
		Plant(Closet.Her, Play::Sow(Closet.Book, Lot, Log), false);
		Plant(Closet.Him, Play::Sow(Closet.Book, Lot, Log), true);
	}

	void GrowHour(FCloset& Closet, int Hour, std::string& Log)
	{
		const Pots::FGenetics& G = Pots::Genetics();
		for (FPlantSave* Pot : { &Closet.Her, &Closet.Him })
		{
			if (Pot->Plant.Water < 0.35f)
			{
				Water(Pot->Plant, G.PlantRules, 0.8f);
			}
			if (Pot->Plant.Stage != EStage::Seed && Pot->Plant.Feed < 0.35f)
			{
				Feed(Pot->Plant, 0.3f);
			}
			const FLight Light = LightAtCanopy(FLamp{ 1.f, 45.f, 30.f }, Hour % 24 < 12, 45.f);
			Log += std::to_string(AdvancePlantHour(Pot->Plant, Pot->Genes, G.Rules, G.PlantRules, Light)) + " ";
		}
		const std::vector<FPotInAir> Air = { { 1, 0, &Closet.Her.Plant, &Closet.Her.Genes }, { 2, 0, &Closet.Him.Plant, &Closet.Him.Genes } };
		for (const FPollinated& Seeded : SpreadPollen(Air, G.Rules))
		{
			const FPlantSave& Father = Seeded.FatherPot == 1 ? Closet.Her : Closet.Him;
			PollenLanded(Closet.Book, Closet.Her.Line, BredOf(Father.Line, Father.StrainRow));
			Log += "pollen, lot " + std::to_string(Closet.Her.Line.Lot);
		}
		if (RipeSeedCount(Closet.Her.Genes, Closet.Her.Plant, G.Rules) > 0 && Closet.Her.Plant.Stage == EStage::Ripe)
		{
			CutAndSow(Closet, Log);
		}
	}
}

SIM_TEST("cross book save: months of breeding end the same with the game closed after every 1, 3 or 20 evenings")
{
	const int Steps = 400;
	for (const int Every : { 1, 3, 20 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(System::Start(), Steps, Every, &System::Step, &ReloadBook);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " evenings: " + Different);
	}

	// The months were worth comparing: crosses of crosses, later generations and a shelf that was too full.
	FCrossBook Book = System::Start();
	std::string All;
	int Newest = 0;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		System::Step(Book, Number, All);
	}
	for (const FCross& Cross : Book.Crosses)
	{
		Newest = Cross.Newest > Newest ? Cross.Newest : Newest;
	}
	EXPECT_TRUE(Book.Crosses.size() >= 10 && Newest >= 3 && All.find("tipped out") != std::string::npos && All.find("nothing to sow") == std::string::npos,
		"the script breeds on: " + std::to_string(Book.Crosses.size()) + " crosses, the oldest line at F" + std::to_string(Newest));

	// And the check can tell: a save that forgot how many seeds were planted would hand the same plant out again.
	const std::string Forgetful = SimTest::DiffersAfterReloads(System::Start(), Steps, 3, &System::Step, [](const FCrossBook& In, FCrossBook& Out)
	{
		Out = In;
		for (FEnvelope& Envelope : Out.Envelopes)
		{
			Envelope.Planted = 0;
		}
		return true;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that refilled the envelopes would be noticed");
}

SIM_TEST("cross book save: grow after grow, from the pollen to the next plant, ends the same with the game closed after every 1, 7 or 50 hours")
{
	const FCloset Start = Moved();
	const int Hours = 2400;
	FCloset Straight = Start;
	std::string All;
	for (int Hour = 1; Hour <= Hours; ++Hour)
	{
		GrowHour(Straight, Hour, All);
	}
	EXPECT_TRUE(Straight.Book.Lots >= 3 && Straight.Book.Crosses.size() == 1 && Straight.Book.Crosses[0].Newest >= 2,
		"at least three grows, the last ones of the cross: " + std::to_string(Straight.Book.Lots));
	EXPECT_TRUE(All.find("cut Cross1") != std::string::npos && Straight.Tray.ProductKey == "Cross1", "and its bud is on the tray as what it is");

	for (const int Every : { 1, 7, 50 })
	{
		FCloset Reloaded = Start;
		std::string Log;
		std::string Expected;
		FCloset Again = Start;
		bool bSame = true;
		for (int Hour = 1; Hour <= Hours && bSame; ++Hour)
		{
			Log.clear();
			Expected.clear();
			GrowHour(Again, Hour, Expected);
			GrowHour(Reloaded, Hour, Log);
			bSame = Log == Expected;
			EXPECT_TRUE(bSame, "closed after every " + std::to_string(Every) + " hours, hour " + std::to_string(Hour) + ": \"" + Expected + "\" became \"" + Log + "\"");
			if (Hour % Every == 0)
			{
				FCloset Back;
				const bool bLoads = ReloadCloset(Reloaded, Back);
				EXPECT_TRUE(bLoads, "it loads at hour " + std::to_string(Hour));
				bSame = bSame && bLoads;
				Reloaded = Back;
			}
		}
		EXPECT_TRUE(WriteCrossBook(Reloaded.Book) == WriteCrossBook(Again.Book) && WritePlant(Reloaded.Her) == WritePlant(Again.Her)
			&& WritePlant(Reloaded.Him) == WritePlant(Again.Him) && WriteBatch(Reloaded.Tray) == WriteBatch(Again.Tray), "the same book, pots and tray at the end");
	}
}

SIM_TEST("cross book save: a full envelope closed at any seed gives the same ten plants")
{
	FCrossBook Book;
	std::string Log;
	Play::Breed(Book, Play::Loose(Book, "RentParty", "RentParty", Log), Play::Loose(Book, "QuietNeighborRegular", "QuietNeighbor", Log), Log);
	EXPECT_TRUE(Book.Envelopes.size() == 1 && Book.Envelopes[0].Seeds == 10, "ten seeds");
	const int Lot = Book.Lots;
	std::string Straight;
	FCrossBook Whole = Book;
	for (int Seed = 0; Seed < 10; ++Seed)
	{
		Play::Sow(Whole, Lot, Straight);
	}
	for (int ClosedAt = 0; ClosedAt < 10; ++ClosedAt)
	{
		FCrossBook Closed = Book;
		std::string Plants;
		for (int Seed = 0; Seed < 10; ++Seed)
		{
			if (Seed == ClosedAt)
			{
				FCrossBook Back;
				EXPECT_TRUE(ReloadBook(Closed, Back), "it loads");
				Closed = Back;
			}
			Play::Sow(Closed, Lot, Plants);
		}
		EXPECT_TRUE(Plants == Straight && Closed.Envelopes.empty(), "closed before seed " + std::to_string(ClosedAt + 1));
	}
}

SIM_TEST("cross book save: where packets come true to type, an envelope closed after every seed gives the same plants, a strain's own seeds too")
{
	const Pots::FGenetics& G = Pots::Genetics();
	const FGeneticsRules& Cut = G.Genes.RulesRow("GrowersCut");
	EXPECT_TRUE(Cut.bTrueToType, "the grower's cut, whose packets do");
	for (const char* const MotherRow : { "RentParty", "QuietNeighbor", "ShortNotice" })
	{
		FPlantGenes Mother = SeedFromStrain(G.Genes.Line(MotherRow), Cut, SeedIdFor(8, 1));
		FPlantGenes Father = SeedFromStrain(G.Genes.Line("QuietNeighborRegular"), Cut, SeedIdFor(8, 2));
		Father.Genome.bMale = true;
		FCrossBook Book;
		FPlantLine Line;
		EXPECT_TRUE(Pollinate(Mother, Play::InFlower(0.3f), Father, Play::InFlower(0.6f), Cut), "seeded");
		PollenLanded(Book, Line, FBred{ "QuietNeighbor", 0 });
		const int Lot = KeepSeeds(Book, Line, MotherRow, Mother, Play::InFlower(1.1f), Cut, Play::Shelf);
		FCrossBook Closed = Book;
		int Same = 0;
		for (int Seed = 0; Seed < 10; ++Seed)
		{
			FCrossBook Back;
			EXPECT_TRUE(ReloadBook(Closed, Back), "it loads");
			Closed = Back;
			FSownSeed One;
			FSownSeed Two;
			const bool bBoth = TakeSeed(Book, Lot, G.Genes.Line(MotherRow), Cut, Play::Shelf, Play::Run, One)
				&& TakeSeed(Closed, Lot, G.Genes.Line(MotherRow), Cut, Play::Shelf, Play::Run, Two);
			std::string Straight;
			std::string Reloaded;
			const FStrain A = Express(One.Genes, Cut);
			const FStrain B = Express(Two.Genes, Cut);
			SimTest::Put(Straight, "grows", A.MaxDryYieldGrams, A.PotencyPercent, A.FrameGrowthPerDay, A.FloweringDays, A.HeightAtFullFrameCm, A.Stability);
			SimTest::Put(Reloaded, "grows", B.MaxDryYieldGrams, B.PotencyPercent, B.FrameGrowthPerDay, B.FloweringDays, B.HeightAtFullFrameCm, B.Stability);
			Same += bBoth && Straight == Reloaded && SimTest::Difference(One.Genes, Two.Genes).empty() ? 1 : 0;
		}
		EXPECT_TRUE(Same == 10 && Book.Envelopes.empty() && Closed.Envelopes.empty(), std::string(MotherRow) + ": " + std::to_string(Same) + " of ten");
	}
}

SIM_TEST("cross book save: a harvest and its seeds are one action, and a crash in the middle never leaves half of it")
{
	FCloset Before = Moved();
	std::string Log;
	for (int Hour = 1; Before.Her.Line.Lot == 0 || RipeSeedCount(Before.Her.Genes, Before.Her.Plant, Pots::Genetics().Rules) == 0; ++Hour)
	{
		GrowHour(Before, Hour, Log);
		EXPECT_TRUE(Hour < 2000, "her seeds ripen");
		if (Hour >= 2000)
		{
			return;
		}
	}
	FCloset After = Before;
	CutAndSow(After, Log);

	const auto Changes = [](const FCloset& Closet)
	{
		return std::vector<FChange>{ { { Section::Plant, "Pot1" }, false, WritePlant(Closet.Her) }, { { Section::Plant, "Pot2" }, false, WritePlant(Closet.Him) },
			{ { Section::Batch, "Tray" }, false, WriteBatch(Closet.Tray) }, { { Section::CrossBook, "" }, false, WriteCrossBook(Closet.Book) } };
	};
	SimTest::FMemoryStorage Disk;
	FSaveStore First(Disk, "Run");
	EXPECT_TRUE(First.Load(&CheckVersions).bCanWrite && First.Apply(Changes(Before)), "saved before the cut");
	const FSections Uncut = SimTest::Reopen(Disk);
	FSections Cut;
	for (const FChange& Change : Changes(After))
	{
		Cut[Change.Id] = Change.Section;
	}
	EXPECT_TRUE(Uncut.size() == 4 && Cut.size() == 4 && Uncut != Cut, "the cut changes the save");
	int Old = 0;
	int New = 0;
	int Half = 0;
	bool bDone = false;
	for (long long Budget = 0; !bDone; Budget += 61)
	{
		SimTest::FMemoryStorage Crash;
		Crash.Files = Disk.Files;
		FSaveStore Store(Crash, "Run");
		Store.Load(&CheckVersions);
		Crash.CrashBudget = Budget;
		bDone = Store.Apply(Changes(After)); // the power goes after Budget bytes, until that is enough for all of it
		const FSections Loaded = SimTest::Reopen(Crash);
		Old += Loaded == Uncut ? 1 : 0;
		New += Loaded == Cut ? 1 : 0;
		Half += Loaded != Uncut && Loaded != Cut ? 1 : 0;
	}
	EXPECT_TRUE(Half == 0 && Old > 10 && New >= 1, "it is all there or not at all: " + std::to_string(Old) + " times not, " + std::to_string(New) + " times all of it, "
		+ std::to_string(Half) + " times half");
}

SIM_TEST("cross book save: a run from before the book opens with an empty one, and its pot and tray are written as they were")
{
	// What a run holds that never bred anything: a plant of its strain row, with genes or without, and a named harvest.
	FPlantSave Pot = Pots::NewPot("ShortNotice");
	Pot.Line = FPlantLine();
	FBatchSave Tray = SimTest::SaveSample::Tray();
	Tray.ProductKey.clear();
	const auto Has = [](const FSection& Saved, std::uint16_t Tag)
	{
		FFieldReader In(Saved.Payload.data(), Saved.Payload.size());
		return In.Has(Tag);
	};
	EXPECT_TRUE(!Has(WritePlant(Pot), 300) && !Has(WriteBatch(Tray), 300), "nothing new is written for a plant nobody bred");
	FPlantSave PotBack = SimTest::SaveSample::Pot();
	FBatchSave TrayBack = SimTest::SaveSample::Tray();
	std::string Problem;
	EXPECT_TRUE(ReadPlant(WritePlant(Pot), PotBack, Problem) && PotBack.Line.Own.Strain.empty() && PotBack.Line.Father.Strain.empty() && PotBack.Line.Lot == 0,
		"a pot without it holds a bought plant");
	EXPECT_TRUE(ReadBatch(WriteBatch(Tray), TrayBack, Problem) && TrayBack.ProductKey.empty(), "a tray without it holds the run's own product");
	EXPECT_TRUE(BredOf(PotBack.Line, PotBack.StrainRow).Strain == "ShortNotice" && ProductOf(FCrossBook(), PotBack.Line).empty(), "so a name typed then stays Northern Lights Auto's");

	// With pollen on it, or grown from an envelope, it is.
	Pot.Line.Lot = 1;
	EXPECT_TRUE(Has(WritePlant(Pot), 300), "a plant with a lot number of its own");
	Pot.Line = FPlantLine();
	Pot.Line.Own = { "Cross1", 2 };
	EXPECT_TRUE(Has(WritePlant(Pot), 300), "a plant of a cross");
	Pot.bHasPlant = false;
	EXPECT_TRUE(!Has(WritePlant(Pot), 300), "an empty pot has forgotten both");

	FCrossBook Empty;
	EXPECT_TRUE(ReloadBook(Empty, Empty) && IsEmpty(Empty), "an empty book is one, saved or not");
}

SIM_TEST("cross book save: a book at the very top of what a save can hold goes on, and never becomes one that can't be loaded")
{
	FCrossBook Book = System::Example();
	Book.Lots = MostCounted;
	Book.Crosses[0].Newest = MostCounted;
	Book.Envelopes[0].Line.Generation = MostCounted;
	Book.Loose[0].Planted = MostCounted;
	std::string Log;
	EXPECT_TRUE(ReloadBook(Book, Book), "it loads");
	Play::Loose(Book, Book.Loose[0].SeedRow, "Bagseed", Log);
	FSownSeed Mother = Play::Loose(Book, "RentParty", "RentParty", Log);
	FSownSeed Father = Play::Loose(Book, "QuietNeighborRegular", "QuietNeighbor", Log);
	Mother.Line.Own = Father.Line.Own = Book.Envelopes[0].Line;
	Play::Breed(Book, Mother, Father, Log);
	EXPECT_TRUE(Book.Envelopes.size() == 2, "with no number left for her seeds, none are kept");
	EXPECT_TRUE(ReloadBook(Book, Book), "and it loads again");
	Book.Lots = 7;
	Play::Breed(Book, Mother, Father, Log);
	EXPECT_TRUE(Book.Envelopes.size() == 3 && Book.Envelopes[2].Line.Generation == MostCounted && ReloadBook(Book, Book), "the oldest line there can be still gives seeds");
}

SIM_TEST("cross book save: three full envelopes add no more than 12 KB to the save")
{
	FCrossBook Book;
	std::string Log;
	for (int Made = 0; Made < 3; ++Made)
	{
		Play::Breed(Book, Play::Loose(Book, "Bagseed", "Bagseed", Log), Play::Loose(Book, "QuietNeighborRegular", "QuietNeighbor", Log), Log);
	}
	const std::size_t Bytes = WriteCrossBook(Book).Payload.size();
	EXPECT_TRUE(Book.Envelopes.size() == 3 && Bytes <= 12 * 1024, std::to_string(Bytes) + " bytes");
}

SIM_TEST("cross book save: a book that would break the shelf is refused, and the one in the game stays")
{
	const auto Refused = [](const std::string& What, const std::function<void(FCrossBook&)>& Break)
	{
		FCrossBook Book = System::Example();
		Break(Book);
		FCrossBook Out = System::Example();
		std::string Problem;
		EXPECT_TRUE(!ReadCrossBook(WriteCrossBook(Book), Out, Problem) && !Problem.empty(), What + " is refused");
		EXPECT_TRUE(WriteCrossBook(Out) == WriteCrossBook(System::Example()), What + " leaves the book in the game alone");
	};
	Refused("a cross without a key", [](FCrossBook& Book) { Book.Crosses[0].Key.clear(); });
	Refused("a cross without a parent", [](FCrossBook& Book) { Book.Crosses[1].Father.clear(); });
	Refused("two crosses with one key", [](FCrossBook& Book) { Book.Crosses[1].Key = Book.Crosses[0].Key; });
	Refused("a cross before its first generation", [](FCrossBook& Book) { Book.Crosses[0].Newest = 0; });
	Refused("an envelope of nothing", [](FCrossBook& Book) { Book.Envelopes[0].Line.Strain.clear(); });
	Refused("an envelope whose mother has no row", [](FCrossBook& Book) { Book.Envelopes[0].StrainRow.clear(); });
	Refused("an empty envelope", [](FCrossBook& Book) { Book.Envelopes[0].Planted = Book.Envelopes[0].Seeds; });
	Refused("fewer than no seeds planted", [](FCrossBook& Book) { Book.Envelopes[0].Planted = -1; });
	Refused("two envelopes with one number", [](FCrossBook& Book) { Book.Envelopes[1].Lot = Book.Envelopes[0].Lot; });
	Refused("an envelope with a number not given out yet", [](FCrossBook& Book) { Book.Lots = 6; });
	Refused("an envelope without a number", [](FCrossBook& Book) { Book.Envelopes[0].Lot = 0; });
	Refused("loose seeds of no kind", [](FCrossBook& Book) { Book.Loose[0].SeedRow.clear(); });
	Refused("fewer than no loose seeds planted", [](FCrossBook& Book) { Book.Loose[1].Planted = -2; });

	FSection Newer = WriteCrossBook(System::Example());
	++Newer.Version;
	FCrossBook Out;
	std::string Problem;
	EXPECT_TRUE(!ReadCrossBook(Newer, Out, Problem) && !Problem.empty() && CurrentVersionOf(Section::CrossBook) == CrossBookVersion, "a newer game's book is refused");
}

SIM_TEST("cross book save: the save in CrossBookVersion1 loads with the values it was made with")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const std::string Folder = std::string(Root != nullptr ? Root : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/CrossBookVersion1/";
	SimTest::MakeFrozenSave(Folder, &SectionsToFreeze); // only with SAVE_FIXTURE=add and no file there yet

	SimTest::FMemoryStorage Disk;
	bool bFound = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bFound);
	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(bFound && Report.bLoaded && Report.Problem.empty() && Report.Notes.empty() && Loaded.size() == 3, "it loads cleanly: " + Report.Problem);
	if (Loaded.size() != 3)
	{
		return;
	}

	FCrossBook Book;
	FPlantSave Pot;
	FBatchSave Tray;
	std::string Problem;
	EXPECT_TRUE(ReadCrossBook(Loaded.at({ Section::CrossBook, "" }), Book, Problem) && ReadPlant(Loaded.at({ Section::Plant, "Pot1" }), Pot, Problem)
		&& ReadBatch(Loaded.at({ Section::Batch, "Tray1" }), Tray, Problem), "its three sections load: " + Problem);
	EXPECT_TRUE(Book.Lots == 9 && Book.Crosses.size() == 2 && Book.Envelopes.size() == 2 && Book.Loose.size() == 2, "two crosses, two envelopes and two kinds of loose seed");
	EXPECT_TRUE(Pot.Line.Own.Strain == "Cross1" && Pot.Line.Own.Generation == 2 && Pot.Line.Father.Strain == "QuietNeighbor" && Pot.Line.Father.Generation == 1
		&& Pot.Line.Lot == 5 && Tray.ProductKey == "Cross1", "the pot's plant and the tray's bud are the cross they were");

	// And every value, against the list frozen with the save. A value added later has no line there.
	const std::map<std::string, std::vector<std::string>> Got = { { "Book", SimTest::InWords(Book) }, { "Pot", SimTest::InWords(Pot) }, { "Tray", SimTest::InWords(Tray) } };
	SimTest::MakeFrozenValues(Folder, Got);
	std::ifstream Frozen(Folder + "Values.txt");
	int Checked = 0;
	for (std::string Line; std::getline(Frozen, Line); ++Checked)
	{
		const std::size_t Colon = Line.find(": ");
		const auto Now = Got.find(Line.substr(0, Colon));
		EXPECT_TRUE(Colon != std::string::npos && Now != Got.end() && std::find(Now->second.begin(), Now->second.end(), Line.substr(Colon + 2)) != Now->second.end(),
			"it was saved with " + Line + ", and loads differently now");
	}
	EXPECT_TRUE(Checked == 1390, "Values.txt still has all of its 1390 lines (the list is frozen with the save): " + std::to_string(Checked));
}
