// Automated tests for saving and loading what the player has made: the product's
// name, the sealed bags, the seeds and supplies left, and the scale (sections 20 to 23).
// Run them with: bash Tools/test-sim.sh
//
// What they check:
//   - every value comes back exactly as it was saved, bit for bit;
//   - bagging saved and reloaded after every grab makes the very same bags as
//     bagging that never was, so a reload can't re-roll a pinch;
//   - sealing a bag is saved as one action: after a crash at any byte, the buds are
//     either still in the jar or in the bag, never lost and never in both;
//   - damaged sections never load broken numbers, and newer ones are refused;
//   - the save in Tests/Fixtures/ProductVersion1 still loads (saves must never break).

#include "CraftData.h"
#include "PlantData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Gear/GearModel.h"
#include "Growing/PlantModel.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace SaveSim;
using SimTest::FMemoryStorage;
using SimTest::SameBits;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FCraftData& Craft()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(RepoRoot() + "/Data");
		return Loaded;
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const CraftSim::FRules& CraftRules()
	{
		return Craft().RulesRow("VersionOne");
	}

	const PlantSim::FRules& PlantRules()
	{
		return Plants().RulesRow("VersionOne");
	}

	const CraftSim::FStep& WeighStep()
	{
		return Craft().Recipe("Bag_Zip").Steps[0];
	}

	float PocketScaleStep()
	{
		return SimTest::FCraftData::Number(Craft().Equipment, "Scale_Pocket", "EffectAmount");
	}

	float BaggieSmellCut()
	{
		return SimTest::FCraftData::Number(Craft().Equipment, "Baggies_100", "SmellReductionPercent");
	}

	// A jar of cured buds, as feature 8 leaves it.
	PlantSim::FBatch CuredJar()
	{
		PlantSim::FBatch Batch;
		Batch.Stage = PlantSim::EBatchStage::Curing;
		Batch.DryGrams = 21.3f;
		Batch.Moisture = 0.11f;
		Batch.PotencyPercent = 12.7f;
		Batch.Care = 0.83f;
		Batch.AromaPotential = 0.71f;
		Batch.Consistency = 0.64f;
		Batch.TrimQuality = 0.9f;
		Batch.DryingHours = 80.f;
		Batch.DryProgress = 1.f;
		Batch.DaysToDry = 3.3f;
		Batch.DrySmoothnessScore = 0.8f;
		Batch.AromaKeep = 0.93f;
		Batch.CureHours = 40.f;
		return Batch;
	}

	bool SameQuality(const PlantSim::FQuality& A, const PlantSim::FQuality& B)
	{
		return SameBits(A.PotencyPercent, B.PotencyPercent) && SameBits(A.Potency, B.Potency) && SameBits(A.Aroma, B.Aroma)
			&& SameBits(A.Look, B.Look) && SameBits(A.Smoothness, B.Smoothness) && SameBits(A.Safety, B.Safety)
			&& SameBits(A.Consistency, B.Consistency) && SameBits(A.Overall, B.Overall) && A.Grade == B.Grade
			&& A.bReadyToSell == B.bReadyToSell && SameBits(A.WeightGrams, B.WeightGrams) && SameBits(A.CutRipeness, B.CutRipeness)
			&& A.WorstTrouble == B.WorstTrouble && SameBits(A.WorstTroubleStress, B.WorstTroubleStress);
	}

	bool SameBag(const CraftSim::FBag& A, const CraftSim::FBag& B)
	{
		return SameBits(A.TrueGrams, B.TrueGrams) && SameBits(A.ShownGrams, B.ShownGrams) && SameBits(A.TargetGrams, B.TargetGrams)
			&& A.Verdict == B.Verdict && SameBits(A.SmellReductionPercent, B.SmellReductionPercent) && SameQuality(A.Quality, B.Quality);
	}

	bool SameBags(const FBagsSave& A, const FBagsSave& B)
	{
		bool bSame = A.Bags.size() == B.Bags.size();
		for (std::size_t Index = 0; bSame && Index < A.Bags.size(); ++Index)
		{
			bSame = A.Bags[Index].ProductKey == B.Bags[Index].ProductKey && A.Bags[Index].PackagingRow == B.Bags[Index].PackagingRow
				&& SameBag(A.Bags[Index].Bag, B.Bags[Index].Bag);
		}
		return bSame;
	}

	bool SameBatch(const PlantSim::FBatch& A, const PlantSim::FBatch& B)
	{
		return A.Stage == B.Stage && SameBits(A.DryGrams, B.DryGrams) && SameBits(A.Moisture, B.Moisture)
			&& SameBits(A.PotencyPercent, B.PotencyPercent) && SameBits(A.CureHours, B.CureHours) && SameBits(A.AromaKeep, B.AromaKeep);
	}

	// A bag with something unusual in every field.
	CraftSim::FBag OddBag(int Seed)
	{
		CraftSim::FBag Bag;
		Bag.TrueGrams = 3.41f + 0.0001f * static_cast<float>(Seed);
		Bag.ShownGrams = 3.4f;
		Bag.TargetGrams = 3.5f;
		Bag.Verdict = static_cast<CraftSim::EBagVerdict>(Seed % 3);
		Bag.SmellReductionPercent = Seed == 0 ? std::numeric_limits<float>::denorm_min() : 20.f;
		Bag.Quality.PotencyPercent = 12.6999998f;
		Bag.Quality.Potency = 1.f / 3.f;
		Bag.Quality.Aroma = 0.25f + 0.01f * static_cast<float>(Seed);
		Bag.Quality.Look = 0.5f;
		Bag.Quality.Smoothness = 0.75f;
		Bag.Quality.Safety = 1.f;
		Bag.Quality.Consistency = 0.125f;
		Bag.Quality.Overall = 0.6f;
		Bag.Quality.Grade = static_cast<PlantSim::EGrade>(Seed % 5);
		Bag.Quality.bReadyToSell = Seed % 2 == 0;
		Bag.Quality.WeightGrams = Bag.TrueGrams;
		if (Seed % 4 != 0) // the others are from before harvests remembered their grow
		{
			Bag.Quality.CutRipeness = 0.7f + 0.03f * static_cast<float>(Seed);
			Bag.Quality.WorstTrouble = static_cast<PlantSim::ETrouble>(Seed % PlantSim::TroubleCount);
			Bag.Quality.WorstTroubleStress = 0.05f * static_cast<float>(Seed);
		}
		return Bag;
	}

	// The game's shelf and scale for one bagging session, saved together.
	struct FBench
	{
		PlantSim::FBatch Jar;
		CraftSim::FPan Pan;
		CraftSim::FRandom Random;
		FBagsSave Shelf;
	};

	// The bench's three sections, as one action.
	std::vector<FChange> BenchChanges(const FBench& Bench)
	{
		FBatchSave Container;
		Container.bHasBatch = true;
		Container.RulesRow = "VersionOne";
		Container.Batch = Bench.Jar;
		FScaleSave Scale;
		Scale.Pan = Bench.Pan;
		Scale.Random = Bench.Random;
		return {
			FChange{ FSectionId{ Section::Batch, "Jar" }, false, WriteBatch(Container) },
			FChange{ FSectionId{ Section::Scale, "Scale" }, false, WriteScale(Scale) },
			FChange{ FSectionId{ Section::Bags, "Shelf" }, false, WriteBags(Bench.Shelf) },
		};
	}

	// Reads the bench back from a loaded save. False if a section is missing or refused.
	bool ReadBench(const FSections& Loaded, FBench& Out)
	{
		const auto Jar = Loaded.find(FSectionId{ Section::Batch, "Jar" });
		const auto Scale = Loaded.find(FSectionId{ Section::Scale, "Scale" });
		const auto Shelf = Loaded.find(FSectionId{ Section::Bags, "Shelf" });
		if (Jar == Loaded.end() || Scale == Loaded.end() || Shelf == Loaded.end())
		{
			return false;
		}
		FBatchSave Container;
		FScaleSave ScaleSave;
		std::string Problem;
		if (!ReadBatch(Jar->second, Container, Problem) || !ReadScale(Scale->second, ScaleSave, Problem) || !ReadBags(Shelf->second, Out.Shelf, Problem))
		{
			return false;
		}
		Out.Jar = Container.Batch;
		Out.Pan = ScaleSave.Pan;
		Out.Random = ScaleSave.Random;
		return true;
	}

	// One tap of a careful player weighing to Target: a handful while far off, a pinch
	// when nearer, a crumb at the end, and a crumb back off when over. Returns true
	// once the scale shows the target.
	bool WeighTap(FBench& Bench, float Target)
	{
		const CraftSim::FRules& Rules = CraftRules();
		const float Step = PocketScaleStep();
		const float Reading = CraftSim::ScaleReading(Bench.Pan.TrueGrams, Step);
		if (std::fabs(Reading - Target) < 0.5f * Step)
		{
			return true;
		}
		if (Reading < Target - 1.5f * Rules.HandfulGrams)
		{
			CraftSim::AddToPan(Bench.Pan, Bench.Jar, Rules, CraftSim::EGrab::Handful, Bench.Random);
		}
		else if (Reading < Target - 1.5f * Rules.PinchGrams)
		{
			CraftSim::AddToPan(Bench.Pan, Bench.Jar, Rules, CraftSim::EGrab::Pinch, Bench.Random);
		}
		else if (Reading < Target)
		{
			CraftSim::AddToPan(Bench.Pan, Bench.Jar, Rules, CraftSim::EGrab::Crumb, Bench.Random);
		}
		else
		{
			CraftSim::TakeFromPan(Bench.Pan, Bench.Jar, Rules, CraftSim::EGrab::Crumb, Bench.Random);
		}
		return false;
	}

	bool Seal(FBench& Bench, float Target)
	{
		FBagSave Sealed;
		Sealed.ProductKey = FirstProductSaveKey;
		Sealed.PackagingRow = "Baggies_100";
		if (!CraftSim::SealBag(Bench.Pan, Bench.Jar, PlantRules(), WeighStep(), Target, PocketScaleStep(), BaggieSmellCut(), Sealed.Bag))
		{
			return false;
		}
		Bench.Shelf.Bags.push_back(Sealed);
		return true;
	}

	FBench NewBench(std::uint32_t Seed)
	{
		FBench Bench;
		Bench.Jar = CuredJar();
		Bench.Random = CraftSim::SeededRandom(Seed);
		return Bench;
	}

	// The order sizes of a busy evening: an eighth, a gram, a quarter, then eighths.
	float TargetOf(int Bag)
	{
		const float Sizes[] = { 3.5f, 1.f, 7.f, 3.5f, 3.5f };
		return Sizes[Bag % 5];
	}
}

// ---------------------------------------------------------------------------
// Round trips
// ---------------------------------------------------------------------------

SIM_TEST("the product's name, every bag, the supplies and the scale come back exactly as they were saved")
{
	EXPECT_TRUE(Craft().Problems.empty() && Plants().Problems.empty(), "the craft and plant data load");
	std::string Problem;

	FProductSave Product;
	Product.Name = "Gr\xC3\xBCne Nacht \xE2\x80\x94 Kitchen Batch"; // UTF-8 letters and a dash, as the player may type
	Product.StrainRow = "ShortNotice";
	FProductSave ProductBack;
	EXPECT_TRUE(ReadProduct(WriteProduct(Product), ProductBack, Problem) && ProductBack.Name == Product.Name && ProductBack.StrainRow == "ShortNotice",
		"the product's name: " + Problem);
	FProductSave Unnamed;
	EXPECT_TRUE(ReadProduct(WriteProduct(FProductSave{}), Unnamed, Problem) && Unnamed.Name.empty(), "a product not named yet stays unnamed");

	FSuppliesSave Supplies;
	Supplies.Seeds["ShortNotice"] = 1;
	Supplies.Seeds["RentParty"] = 0;
	Supplies.Items["Baggies_100"] = 97;
	Supplies.Items["MylarBags_25"] = 2'000'000'000; // the most a save may hold
	FSuppliesSave SuppliesBack;
	EXPECT_TRUE(ReadSupplies(WriteSupplies(Supplies), SuppliesBack, Problem) && SuppliesBack.Seeds == Supplies.Seeds && SuppliesBack.Items == Supplies.Items,
		"seeds and baggies left: " + Problem);

	FBagsSave Shelf;
	for (int Seed = 0; Seed < 15; ++Seed)
	{
		Shelf.Bags.push_back(FBagSave{ Seed % 2 == 0 ? FirstProductSaveKey : "Product2", Seed % 3 == 0 ? "MylarBags_25" : "Baggies_100", OddBag(Seed) });
	}
	FBagsSave ShelfBack;
	EXPECT_TRUE(ReadBags(WriteBags(Shelf), ShelfBack, Problem) && SameBags(Shelf, ShelfBack), "fifteen bags, every field, in order: " + Problem);
	FBagsSave Newer;
	Newer.Bags.push_back(FBagSave{ FirstProductSaveKey, "Baggies_100", OddBag(2) });
	Newer.Bags[0].Bag.Quality.WorstTrouble = static_cast<PlantSim::ETrouble>(PlantSim::TroubleCount);
	FBagsSave NewerBack;
	EXPECT_TRUE(ReadBags(WriteBags(Newer), NewerBack, Problem) && NewerBack.Bags.size() == 1 && NewerBack.Bags[0].Bag.Quality.WorstTrouble == PlantSim::ETrouble::None,
		"a trouble from a later game loads as none: " + Problem);
	FBagsSave Empty;
	EXPECT_TRUE(ReadBags(WriteBags(FBagsSave{}), Empty, Problem) && Empty.Bags.empty(), "an empty shelf");

	FScaleSave Scale;
	Scale.Pan.TrueGrams = 2.71828f;
	Scale.Random.State = 0xFFFFFFFFu;
	FScaleSave ScaleBack;
	EXPECT_TRUE(ReadScale(WriteScale(Scale), ScaleBack, Problem) && SameBits(ScaleBack.Pan.TrueGrams, Scale.Pan.TrueGrams) && ScaleBack.Random.State == 0xFFFFFFFFu,
		"the pan and the scale's random stream: " + Problem);
}

SIM_TEST("how far a scale has drifted comes back exactly as it was saved, and one that reads true adds nothing to the save")
{
	std::string Problem;
	FScaleSave Scale;
	Scale.Pan.TrueGrams = 0.75f;
	Scale.Random.State = 0xC0DE5EEDu;
	FFieldWriter TwoNumbers; // all a scale ever saved before any of them drifted
	TwoNumbers.WriteFloat(1, 0.75f);
	TwoNumbers.WriteUInt64(2, 0xC0DE5EEDu);
	const FSection True = WriteScale(Scale);
	EXPECT_TRUE(True.Version == 1 && True.Payload == TwoNumbers.TakeBytes(), "a scale that reads true saves the same bytes as ever");
	FScaleSave Back;
	Back.Gear.Condition = 0.5f;
	EXPECT_TRUE(ReadScale(True, Back, Problem) && Back.Gear == GearSim::FGear{}, "and those bytes load as a scale that reads true: " + Problem);

	// Each number on its own, so one left out of the save can't hide behind the others.
	GearSim::FGear All;
	All.Condition = 0.6180339f;
	All.LifeScale = 1.0700001f;
	All.bStuckOn = true;
	All.Finish = 0.8100001f;
	All.LastUsedDay = 13;
	GearSim::FGear Condition, LifeScale, StuckOn, Finish, LastUsedDay, WornOut;
	Condition.Condition = All.Condition;
	LifeScale.LifeScale = All.LifeScale;
	StuckOn.bStuckOn = true;
	Finish.Finish = All.Finish;
	LastUsedDay.LastUsedDay = 13;
	WornOut.Condition = 0.f;
	for (const auto& [Gear, What] : { std::pair{ Condition, "how worn it is" }, { LifeScale, "its luck" }, { StuckOn, "what it stuck on" }, { Finish, "how well it was built" },
			{ LastUsedDay, "the last day it was used" }, { WornOut, "a scale at its worst" }, { All, "all of it at once" } })
	{
		Scale.Gear = Gear;
		EXPECT_TRUE(ReadScale(WriteScale(Scale), Back, Problem) && Back.Gear == Gear, std::string(What) + ": " + Problem);
		EXPECT_TRUE(SameBits(Back.Pan.TrueGrams, 0.75f) && Back.Random.State == 0xC0DE5EEDu, std::string(What) + ": and the pan and the random stream beside it");
	}
}

SIM_TEST("bagging saved and reloaded after every tap makes the very same bags as bagging that never was")
{
	for (const std::uint32_t Seed : { 1u, 2u, 3u, 4u })
	{
		FBench Straight = NewBench(Seed);
		FBench Reloaded = Straight;
		FMemoryStorage Disk;
		bool bLoaded = true;
		for (int Bag = 0; Bag < 5; ++Bag)
		{
			const float Target = TargetOf(Bag);
			for (int Tap = 0; Tap < 200 && !WeighTap(Straight, Target); ++Tap)
			{
			}
			Seal(Straight, Target);
			for (int Tap = 0; Tap < 200; ++Tap)
			{
				const bool bReady = WeighTap(Reloaded, Target);
				// Save the bench after every tap, quit, start again and load it.
				{
					FSaveStore Store(Disk, "Run");
					Store.Load(&CheckVersions);
					Store.Apply(BenchChanges(Reloaded));
				}
				FBench Back;
				bLoaded = bLoaded && ReadBench(SimTest::Reopen(Disk), Back);
				Reloaded = Back;
				if (bReady)
				{
					break;
				}
			}
			Seal(Reloaded, Target);
		}
		EXPECT_TRUE(bLoaded, "the bench loaded back every time (seed " + std::to_string(Seed) + ")");
		EXPECT_TRUE(Straight.Shelf.Bags.size() == 5 && SameBags(Straight.Shelf, Reloaded.Shelf), "the same five bags, bit for bit (seed " + std::to_string(Seed) + ")");
		EXPECT_TRUE(SameBatch(Straight.Jar, Reloaded.Jar) && Straight.Random.State == Reloaded.Random.State, "and the same buds left in the jar");
	}
}

SIM_TEST("sealing a bag is saved as one action: after a crash at any byte, the buds are in the jar or in the bag, never lost or in both")
{
	FBench Before = NewBench(11);
	for (int Tap = 0; Tap < 200 && !WeighTap(Before, 3.5f); ++Tap)
	{
	}
	FBench After = Before;
	EXPECT_TRUE(Seal(After, 3.5f), "the bag seals");

	FMemoryStorage Saved;
	{
		FSaveStore Store(Saved, "Run");
		Store.Load(&CheckVersions);
		EXPECT_TRUE(Store.Apply(BenchChanges(Before)), "the bench before sealing is saved");
	}

	int Crashes = 0;
	int OldKept = 0;
	int NewKept = 0;
	bool bAlwaysWhole = true;
	for (long long Budget = 0; Budget < 100000; ++Budget)
	{
		FMemoryStorage Disk;
		Disk.Files = Saved.Files;
		{
			FSaveStore Store(Disk, "Run");
			Store.Load(&CheckVersions);
			Disk.CrashBudget = Budget;
			Store.Apply(BenchChanges(After));
		}
		const bool bCrashed = Disk.bCrashed;
		Disk.bCrashed = false;
		Disk.CrashBudget = -1;
		FBench Back;
		const bool bRead = ReadBench(SimTest::Reopen(Disk), Back);
		const bool bIsOld = bRead && Back.Shelf.Bags.empty() && SameBatch(Back.Jar, Before.Jar) && SameBits(Back.Pan.TrueGrams, Before.Pan.TrueGrams);
		const bool bIsNew = bRead && SameBags(Back.Shelf, After.Shelf) && SameBatch(Back.Jar, After.Jar) && Back.Pan.TrueGrams == 0.f;
		bAlwaysWhole = bAlwaysWhole && (bIsOld || bIsNew);
		OldKept += bIsOld ? 1 : 0;
		NewKept += bIsNew ? 1 : 0;
		if (!bCrashed)
		{
			break;
		}
		++Crashes;
	}
	EXPECT_TRUE(Crashes > 50, "the seal was crashed at every one of its bytes (" + std::to_string(Crashes) + ")");
	EXPECT_TRUE(bAlwaysWhole, "every crash left the bench exactly before or exactly after the seal (" + std::to_string(OldKept) + " before, "
		+ std::to_string(NewKept) + " after)");
}

// ---------------------------------------------------------------------------
// Damage and versions
// ---------------------------------------------------------------------------

SIM_TEST("bags, supplies and a scale with broken numbers are refused, and what was loaded stays as it was")
{
	std::string Problem;
	const auto RefusedBag = [&Problem](CraftSim::FBag Broken, const std::string& What)
	{
		FBagsSave Shelf;
		Shelf.Bags.push_back(FBagSave{ FirstProductSaveKey, "Baggies_100", OddBag(1) });
		Shelf.Bags.push_back(FBagSave{ FirstProductSaveKey, "Baggies_100", Broken });
		FBagsSave Out;
		Out.Bags.push_back(FBagSave{ "untouched", "", OddBag(4) });
		Problem.clear();
		EXPECT_TRUE(!ReadBags(WriteBags(Shelf), Out, Problem) && !Problem.empty(), What + " is refused");
		EXPECT_TRUE(Out.Bags.size() == 1 && Out.Bags[0].ProductKey == "untouched", What + ": nothing was changed");
	};
	CraftSim::FBag Bag = OddBag(2);
	Bag.TrueGrams = std::numeric_limits<float>::quiet_NaN();
	RefusedBag(Bag, "a bag whose weight isn't a number");
	Bag = OddBag(2);
	Bag.ShownGrams = -3.5f;
	RefusedBag(Bag, "a negative reading");
	Bag = OddBag(2);
	Bag.Verdict = static_cast<CraftSim::EBagVerdict>(7);
	RefusedBag(Bag, "an unknown verdict");
	Bag = OddBag(2);
	Bag.SmellReductionPercent = 150.f;
	RefusedBag(Bag, "a bag that cuts more than all its smell");
	Bag = OddBag(2);
	Bag.Quality.Grade = static_cast<PlantSim::EGrade>(9);
	RefusedBag(Bag, "an unknown grade");
	Bag = OddBag(2);
	Bag.Quality.Aroma = std::numeric_limits<float>::infinity();
	RefusedBag(Bag, "an endless aroma");
	Bag = OddBag(2);
	Bag.TrueGrams = 3.4e38f;
	RefusedBag(Bag, "a bag heavier than the world");
	Bag = OddBag(2);
	Bag.Quality.WeightGrams = 3.4e38f;
	RefusedBag(Bag, "a report card heavier than the world");
	Bag = OddBag(2);
	Bag.Quality.CutRipeness = std::numeric_limits<float>::infinity();
	RefusedBag(Bag, "a bud cut endlessly late");
	Bag = OddBag(2);
	Bag.Quality.WorstTroubleStress = std::numeric_limits<float>::quiet_NaN();
	RefusedBag(Bag, "a stress that isn't a number");

	FSuppliesSave Supplies;
	Supplies.Seeds["ShortNotice"] = -1;
	FSuppliesSave SuppliesOut;
	SuppliesOut.Items["kept"] = 5;
	EXPECT_TRUE(!ReadSupplies(WriteSupplies(Supplies), SuppliesOut, Problem) && SuppliesOut.Items.count("kept") == 1, "a negative seed count is refused");
	Supplies = FSuppliesSave{};
	Supplies.Items[""] = 3;
	EXPECT_TRUE(!ReadSupplies(WriteSupplies(Supplies), SuppliesOut, Problem), "a supply with no row name is refused");
	Supplies = FSuppliesSave{};
	Supplies.Items["Baggies_100"] = std::numeric_limits<std::int32_t>::max();
	EXPECT_TRUE(!ReadSupplies(WriteSupplies(Supplies), SuppliesOut, Problem), "a count that would overflow on the next purchase is refused");

	FScaleSave Scale;
	Scale.Pan.TrueGrams = -1.f;
	FScaleSave ScaleOut;
	ScaleOut.Pan.TrueGrams = 9.f;
	EXPECT_TRUE(!ReadScale(WriteScale(Scale), ScaleOut, Problem) && ScaleOut.Pan.TrueGrams == 9.f, "a pan with negative buds is refused");
	FFieldWriter TooBig;
	TooBig.WriteFloat(1, 0.f); // the buds on the pan
	TooBig.WriteUInt64(2, 0x100000000ull); // the scale's RandomState field, one past 32 bits
	FSection BadRandom;
	BadRandom.Version = ScaleVersion;
	BadRandom.Payload = TooBig.TakeBytes();
	EXPECT_TRUE(!ReadScale(BadRandom, ScaleOut, Problem), "a random stream too big for the scale is refused");
	Scale.Pan.TrueGrams = 3.4e38f;
	EXPECT_TRUE(!ReadScale(WriteScale(Scale), ScaleOut, Problem), "a pan heavier than the world is refused");
	EXPECT_TRUE(!ReadScale(WriteClock({ 600 }), ScaleOut, Problem) && ScaleOut.Pan.TrueGrams == 9.f, "the clock's bytes are refused, not loaded as an empty pan with fresh dice");

	const float Nan = std::numeric_limits<float>::quiet_NaN();
	GearSim::FGear NoCondition, TooWorn, BetterThanNew, NoLuck, EndlessLuck, TooWellBuilt, BeforeDayOne, NoSuchDay;
	NoCondition.Condition = Nan;
	TooWorn.Condition = -0.1f;
	BetterThanNew.Condition = 1.1f;
	NoLuck.LifeScale = 0.f;
	EndlessLuck.LifeScale = std::numeric_limits<float>::infinity();
	TooWellBuilt.Finish = 1.1f;
	BeforeDayOne.LastUsedDay = -1;
	NoSuchDay.LastUsedDay = std::numeric_limits<int>::max();
	for (const auto& [Gear, What] : { std::pair{ NoCondition, "a wear that isn't a number" }, { TooWorn, "a scale worn past its end" }, { BetterThanNew, "a scale better than new" },
			{ NoLuck, "a scale with no life at all" }, { EndlessLuck, "a scale that lasts forever" }, { TooWellBuilt, "a scale built better than perfect" },
			{ BeforeDayOne, "a scale used before the first day" }, { NoSuchDay, "a day that would overflow" } })
	{
		FScaleSave Broken;
		Broken.Gear = Gear;
		Problem.clear();
		EXPECT_TRUE(!ReadScale(WriteScale(Broken), ScaleOut, Problem) && !Problem.empty(), std::string(What) + " is refused");
		EXPECT_TRUE(ScaleOut.Pan.TrueGrams == 9.f && ScaleOut.Gear == GearSim::FGear{}, std::string(What) + ": nothing was changed");
	}
}

SIM_TEST("damaged bag bytes never crash the game or load broken numbers")
{
	FBench Bench = NewBench(5);
	for (int Bag = 0; Bag < 4; ++Bag)
	{
		for (int Tap = 0; Tap < 200 && !WeighTap(Bench, TargetOf(Bag)); ++Tap)
		{
		}
		Seal(Bench, TargetOf(Bag));
	}
	const FSection Saved = WriteBags(Bench.Shelf);
	int Tries = 0;
	int Loaded = 0;
	bool bAllSane = true;
	const auto Check = [&](const FSection& Damaged)
	{
		++Tries;
		FBagsSave Out;
		std::string Problem;
		if (ReadBags(Damaged, Out, Problem))
		{
			++Loaded;
			for (const FBagSave& Each : Out.Bags)
			{
				const CraftSim::FBag& Bag = Each.Bag;
				bAllSane = bAllSane && std::isfinite(Bag.TrueGrams) && Bag.TrueGrams >= 0.f && std::isfinite(Bag.Quality.Overall)
					&& static_cast<int>(Bag.Verdict) <= 2 && static_cast<int>(Bag.Quality.Grade) <= 4;
			}
		}
	};
	for (std::size_t Length = 0; Length < Saved.Payload.size(); ++Length)
	{
		FSection Cut = Saved;
		Cut.Payload.resize(Length);
		Check(Cut);
	}
	std::uint64_t State = 0xBA65ull;
	for (int Round = 0; Round < 3000; ++Round)
	{
		FSection Flipped = Saved;
		for (int Change = 0; Change < 2; ++Change)
		{
			State = State * 6364136223846793005ull + 1442695040888963407ull;
			Flipped.Payload[static_cast<std::size_t>((State >> 33) % Flipped.Payload.size())] = static_cast<std::uint8_t>(State >> 24);
		}
		Check(Flipped);
	}
	EXPECT_TRUE(bAllSane, "every damaged copy that loaded holds real weights and grades (" + std::to_string(Loaded) + " of " + std::to_string(Tries) + " loaded)");
}

SIM_TEST("a product, supplies, bags or scale saved by a newer version of the game is refused, and so is the whole save")
{
	const std::uint16_t Types[] = { Section::Product, Section::Supplies, Section::Bags, Section::Scale };
	const std::uint16_t Versions[] = { ProductVersion, SuppliesVersion, BagsVersion, ScaleVersion };
	for (int Index = 0; Index < 4; ++Index)
	{
		EXPECT_TRUE(CurrentVersionOf(Types[Index]) == Versions[Index], "the version check knows section " + std::to_string(Types[Index]));
		FSection Newer;
		Newer.Version = static_cast<std::uint16_t>(Versions[Index] + 1);
		FSections Save;
		Save[FSectionId{ Types[Index], "" }] = Newer;
		std::string Problem;
		EXPECT_TRUE(!CheckVersions(Save, Problem), "a newer section " + std::to_string(Types[Index]) + " stops the whole save loading");
	}
	FSection Newer;
	Newer.Version = BagsVersion + 1;
	FBagsSave Out;
	std::string Problem;
	EXPECT_TRUE(!ReadBags(Newer, Out, Problem) && Problem.find("newer") != std::string::npos, "and the bags say why: " + Problem);
}

// ---------------------------------------------------------------------------
// Saves must never break
// ---------------------------------------------------------------------------

SIM_TEST("the product save in Tests/Fixtures/ProductVersion1 still loads (saves must never break)")
{
	// Made by the first version of the product save code. It must keep loading, with
	// these exact values, in every later version of the game. Never change or
	// regenerate it: when one of these sections' versions goes up, add a new fixture
	// beside it and keep this test.
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/ProductVersion1/";
	FMemoryStorage Disk;
	bool bRead = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bRead);
	EXPECT_TRUE(bRead, "the fixture file was found in " + Folder);

	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), "the save loads cleanly: " + Report.Problem);
	std::string Problem;

	FProductSave Product;
	const auto ProductIt = Loaded.find(FSectionId{ Section::Product, "Product1" });
	EXPECT_TRUE(ProductIt != Loaded.end() && ReadProduct(ProductIt->second, Product, Problem), "the product: " + Problem);
	EXPECT_TRUE(Product.Name == "Hallway Haze" && Product.StrainRow == "ShortNotice", "its name and strain");

	FSuppliesSave Supplies;
	const auto SuppliesIt = Loaded.find(FSectionId{ Section::Supplies, "" });
	EXPECT_TRUE(SuppliesIt != Loaded.end() && ReadSupplies(SuppliesIt->second, Supplies, Problem), "the supplies: " + Problem);
	EXPECT_TRUE(Supplies.Seeds.size() == 1 && Supplies.Seeds.at("ShortNotice") == 1, "one seed left");
	EXPECT_TRUE(Supplies.Items.size() == 1 && Supplies.Items.at("Baggies_100") == 97, "97 empty baggies left");

	FBagsSave Shelf;
	const auto ShelfIt = Loaded.find(FSectionId{ Section::Bags, "Shelf" });
	EXPECT_TRUE(ShelfIt != Loaded.end() && ReadBags(ShelfIt->second, Shelf, Problem), "the shelf: " + Problem);
	EXPECT_TRUE(Shelf.Bags.size() == 2, "two bags on the shelf");
	if (Shelf.Bags.size() == 2)
	{
		const CraftSim::FBag& Light = Shelf.Bags[0].Bag;
		EXPECT_TRUE(Shelf.Bags[0].ProductKey == "Product1" && Shelf.Bags[0].PackagingRow == "Baggies_100", "the first bag's product and packaging");
		EXPECT_TRUE(Light.TrueGrams == 3.31f && Light.ShownGrams == 3.3f && Light.TargetGrams == 3.5f && Light.Verdict == CraftSim::EBagVerdict::Light,
			"the first bag is a light eighth");
		EXPECT_TRUE(Light.SmellReductionPercent == 20.f && Light.Quality.Grade == PlantSim::EGrade::Good && Light.Quality.bReadyToSell
			&& Light.Quality.PotencyPercent == 12.7f && Light.Quality.Overall == 0.615f && Light.Quality.WeightGrams == 3.31f, "and its report card");
		const CraftSim::FBag& Exact = Shelf.Bags[1].Bag;
		EXPECT_TRUE(Exact.TrueGrams == 1.02f && Exact.ShownGrams == 1.f && Exact.TargetGrams == 1.f && Exact.Verdict == CraftSim::EBagVerdict::Exact,
			"the second bag is an exact gram");
		for (const FBagSave& Old : Shelf.Bags)
		{
			const PlantSim::FQuality& Card = Old.Bag.Quality;
			EXPECT_TRUE(Card.CutRipeness < 0.f && Card.WorstTrouble == PlantSim::ETrouble::None && Card.WorstTroubleStress == 0.f,
				"a bag from before harvests remembered their grow has nothing remembered");
		}
	}

	FScaleSave Scale;
	const auto ScaleIt = Loaded.find(FSectionId{ Section::Scale, "Scale" });
	EXPECT_TRUE(ScaleIt != Loaded.end() && ReadScale(ScaleIt->second, Scale, Problem), "the scale: " + Problem);
	EXPECT_TRUE(Scale.Pan.TrueGrams == 0.75f && Scale.Random.State == 0xC0DE5EEDu, "the buds on the pan and the scale's random stream");
	EXPECT_TRUE(Scale.Gear == GearSim::FGear{}, "a scale from before any of them drifted reads true");
}

SIM_TEST("an early seed keeps its hour through a save, and the new save fields keep their numbers")
{
	FPlantSave Pot;
	Pot.bHasPlant = true;
	Pot.StrainRow = "ShortNotice";
	Pot.RulesRow = "GrowersCut";
	Pot.Plant.RipenShift = -0.5f; // below 0: an early seed
	const FSection Section = WritePlant(Pot);
	FPlantSave Back;
	std::string Problem;
	EXPECT_TRUE(ReadPlant(Section, Back, Problem) && Back.Plant.RipenShift == -0.5f, "it is still early after a load: " + Problem);

	// These numbers are in players' save files (Saving.md: never change or reuse one).
	FFieldReader Model;
	float Value = 0.f;
	EXPECT_TRUE(FFieldReader(Section.Payload).ReadObject(4, Model) && Model.ReadFloat(30, Value) && Value == -0.5f,
		"the seed's hour is field 30 of the pot's plant");

	FBatchSave Tray;
	Tray.bHasBatch = true;
	Tray.RulesRow = "GrowersCut";
	Tray.Batch.CutRipeness = 1.25f;
	Tray.Batch.AmberLoss = 0.125f;
	EXPECT_TRUE(FFieldReader(WriteBatch(Tray).Payload).ReadObject(3, Model) && Model.ReadFloat(17, Value) && Value == 1.25f,
		"the cut's ripeness is field 17 of the tray's batch");
	EXPECT_TRUE(Model.ReadFloat(49, Value) && Value == 0.125f, "and what amber took is field 49");

	PlantSim::FQuality Quality;
	Quality.CutRipeness = 0.75f;
	FFieldWriter Card;
	WriteQuality(Card, Quality);
	EXPECT_TRUE(FFieldReader(Card.Bytes()).ReadFloat(12, Value) && Value == 0.75f, "and field 12 of a bag's report card");
}
