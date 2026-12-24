// The grower's cut's drying and jar numbers against their targets in
// docs/proposals/perfect-weed-simulator.md ("Every step has a good way", "How the clocks fit" and
// the jobs "How it was hung" and "The sweat"). The numbers are the GrowersCut row of
// Data/Growing/DT_PlantRules.csv, and every result is played hour by hour on the real model, so a
// retune that breaks a target fails here. The harvests are Short Notice grown under version one's
// starter lamp, left on. Run with: bash Tools/test-sim.sh

#include "PlantData.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPlantData& Data()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	// The row, with the switch the browser page's half turns on: until the page can dry
	// buds, the row itself hands a harvest over dry (WetMoisture the same as DryMoisture).
	const FRules& Cut()
	{
		static const FRules Wet = []
		{
			FRules Rules = Data().RulesRow("GrowersCut");
			Rules.WetMoisture = 0.75f;
			return Rules;
		}();
		return Wet;
	}

	// One number out of any other table, by row and column.
	float Number(const char* File, const char* Row, const char* Column)
	{
		const SimTest::FCsvTable Table = SimTest::ReadCsv(RepoRoot() + "/Data/" + File);
		const int Index = SimTest::ColumnIndex(Table, Column);
		for (const std::vector<std::string>& Cells : Table.Rows)
		{
			float Value = 0.f;
			if (Index >= 0 && Index < static_cast<int>(Cells.size()) && Cells[0] == Row
				&& SimTest::ParseNumber(Cells[static_cast<size_t>(Index)], Value))
			{
				return Value;
			}
		}
		EXPECT_TRUE(false, std::string(File) + " has no number for " + Row + ", " + Column);
		return 0.f;
	}

	int GameHour(const char* Column)
	{
		return static_cast<int>(Number("Core/DT_GameRules.csv", "GrowersCut", Column));
	}

	// Below this safety the door turns a bag away, once the page half sets RefuseBelowSafety.
	float RefusedBelow()
	{
		return 70.f;
	}

	struct FPlants
	{
		FPlant Evening; // the hour it's first ripe, in the evening
		FPlant Morning; // the next morning at wake-up
	};

	// Watered when the pot gets light and fed when pale, the lamp kept at its best height and never switched off.
	const FPlants& Grown()
	{
		static const FPlants Plants = []()
		{
			const FStrain& Strain = Data().Strain("ShortNotice");
			const char* Gear = "Growing/DT_Equipment.csv";
			const FLamp Lamp{ Number(Gear, "Lamp_GC75", "LightOutput"), Number(Gear, "Lamp_GC75", "BestDistanceCm"),
				Number(Gear, "Lamp_GC75", "BurnDistanceCm") };
			const int Wake = GameHour("WakeUpHour");
			FPlants Out;
			FPlant Plant = NewPlant(Cut());
			bool bRipe = false;
			for (int Hour = 1; Hour < 14 * HoursPerDay; ++Hour)
			{
				if (Plant.Water < 0.35f)
				{
					// The usual harvest is a fed plant's: a capful when its lower leaves pale, never a seedling's.
					if (Plant.Stage != EStage::Seed && Plant.Stage != EStage::Seedling && Plant.Feed < Cut().FeedComfortMin)
					{
						FeedCapfuls(Plant, Cut(), 1.f);
					}
					Water(Plant, Cut(), 0.8f);
				}
				AdvanceGameHour(Plant, Strain, Cut(), LightAtCanopy(Lamp, true, Lamp.BestDistanceCm));
				if (!bRipe && Plant.Stage == EStage::Ripe)
				{
					bRipe = true;
					Out.Evening = Plant;
				}
				if (bRipe && (Wake + Hour) % HoursPerDay == Wake)
				{
					Out.Morning = Plant;
					break;
				}
			}
			return Out;
		}();
		return Plants;
	}

	// The buds of a plant, or of one that grew Scale times as much of the same bud.
	FBatch Harvested(FPlant Plant, float Scale = 1.f)
	{
		Plant.BudGrams *= Scale;
		FBatch Batch;
		EXPECT_TRUE(Harvest(Plant, Data().Strain("ShortNotice"), Cut(), Cut().DefaultTrimQuality, Batch), "there is something to cut");
		return Batch;
	}

	struct FSize
	{
		const char* Name;
		FBatch Batch;
	};

	// Harvests from a poor one to one twice the usual size.
	std::vector<FSize> Sizes()
	{
		return { { "a thin harvest", Harvested(Grown().Evening, 0.6f) }, { "an evening cut", Harvested(Grown().Evening) },
			{ "a morning cut", Harvested(Grown().Morning) }, { "a fat harvest", Harvested(Grown().Evening, 1.5f) },
			{ "a double harvest", Harvested(Grown().Evening, 2.f) } };
	}

	struct FHung
	{
		float DryHours = 0.f;  // game hours until a stem first snaps
		float SnapHours = 0.f; // game hours it goes on snapping before the buds crumble
		int CheckHour = 0;     // the first whole game hour at which it snaps
	};

	// Drying runs on biological time alone, so a rules row with BiologySpeed 1 steps a hanging
	// branch one biological hour at a time, BiologySpeed of which make a game hour.
	FHung Hung(FBatch Batch, bool bOnRail = false)
	{
		FRules Fine = Cut();
		Fine.BiologySpeed = 1.f;
		HangBatch(Batch, Cut(), bOnRail, 0.f);
		int Dry = 0;
		int Snapping = 0;
		for (int Hour = 1; Hour < 100 * HoursPerDay && StemSign(Batch, Cut()) != EStemSign::Crumbles; ++Hour)
		{
			AdvanceBatchGameHour(Batch, Fine, 1.f);
			if (StemSign(Batch, Cut()) == EStemSign::Snaps)
			{
				Dry = Dry == 0 ? Hour : Dry;
				++Snapping;
			}
		}
		FHung Out;
		Out.DryHours = static_cast<float>(Dry) / Cut().BiologySpeed;
		Out.SnapHours = static_cast<float>(Snapping) / Cut().BiologySpeed;
		Out.CheckHour = static_cast<int>(std::ceil(Out.DryHours - 1e-3f));
		return Out;
	}

	// Hangs a batch on the line and leaves it there for a number of game hours.
	FBatch OnTheLine(FBatch Batch, int Hours, float Touching = 0.f)
	{
		HangBatch(Batch, Cut(), false, Touching);
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			AdvanceBatchGameHour(Batch, Cut(), 1.f);
		}
		return Batch;
	}

	// The good way with a jar: when the buds feel soft, leave the lid off for an hour. True when lifted.
	bool TendJar(FBatch& Batch)
	{
		if (Batch.bLidOff)
		{
			SetLid(Batch, Cut(), false);
			return false;
		}
		return JarSign(Batch, Cut()) == EJarSign::Soft && SetLid(Batch, Cut(), true);
	}

	enum class EFinish
	{
		LeftHanging,
		JarredAndAired, // jarred at the snap, the lid lifted when the buds feel soft
		JarredAndShut   // jarred at the snap and never looked at again
	};

	// Hangs a batch, finishes it one way and returns its report card after each game hour.
	std::vector<FQuality> Finish(FBatch Batch, bool bOnRail, float Touching, EFinish How, int Hours)
	{
		HangBatch(Batch, Cut(), bOnRail, Touching);
		std::vector<FQuality> Cards;
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			AdvanceBatchGameHour(Batch, Cut(), 1.f);
			if (How != EFinish::LeftHanging && Batch.Stage == EBatchStage::Drying && StemSign(Batch, Cut()) != EStemSign::Bends)
			{
				MoveToJar(Batch, Cut());
			}
			else if (How == EFinish::JarredAndAired && Batch.Stage == EBatchStage::Curing)
			{
				TendJar(Batch);
			}
			Cards.push_back(GradeBatch(Batch, Cut()));
		}
		return Cards;
	}

	// What a regular pays for this bud, as a share of their usual: the grower's cut's prices.
	float PriceShare(const FQuality& Quality)
	{
		static const EconomySim::FSetup Prices = []()
		{
			EconomySim::FSetup Setup;
			Setup.Rules.bPriceFollowsScore = true;
			const char* Grades[] = { "Shake", "Mids", "Good", "Loud", "Exotic" };
			for (int Grade = 0; Grade < EconomySim::GradeCount; ++Grade)
			{
				Setup.GradeAtScore[Grade] = Number("Economy/DT_GradePrices.csv", Grades[Grade], "AtScore");
				Setup.GradeMultiplier[Grade] = Number("Economy/DT_GradePrices.csv", Grades[Grade], "PriceMultiplier");
			}
			return Setup;
		}();
		EconomySim::FBag Bag;
		Bag.Grams = 3.5f;
		Bag.Grade = Quality.Grade;
		Bag.Safety = Quality.Safety;
		Bag.Score = Quality.Overall;
		return EconomySim::QualityPriceScale(Prices, Bag);
	}
}

SIM_TEST("the grower's cut's usual harvest is what Short Notice gives under version one's lamp, cut the night it ripens")
{
	for (const std::string& Problem : Data().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_NEAR(Cut().UsualHarvestGrams, Grown().Evening.BudGrams, 0.25f, "UsualHarvestGrams against the dry weight on the plant");
	EXPECT_GT(Grown().Morning.BudGrams, Grown().Evening.BudGrams, "the morning cut is the heavier one");
}

SIM_TEST("on the line a usual branch snaps 12 to 13 game hours after it's cut, whether that was at night or next morning")
{
	for (const FBatch& Batch : { Harvested(Grown().Evening), Harvested(Grown().Morning) })
	{
		const FHung Line = Hung(Batch);
		EXPECT_GE(Line.DryHours, 11.95f, "game hours until it snaps");
		EXPECT_LE(Line.DryHours, 13.05f, "game hours until it snaps");
		EXPECT_TRUE(StemSign(OnTheLine(Batch, Line.CheckHour - 1), Cut()) == EStemSign::Bends, "it still bends the hour before");
		EXPECT_TRUE(StemSign(OnTheLine(Batch, Line.CheckHour), Cut()) == EStemSign::Snaps, "and snaps when looked at then");
	}
}

SIM_TEST("fat buds dry slower than thin ones, so the clock can't stand in for bending a stem")
{
	float Before = 0.f;
	for (const FSize& Size : Sizes())
	{
		const float Hours = Hung(Size.Batch).DryHours;
		EXPECT_GT(Hours, Before, std::string(Size.Name) + " takes longer than a smaller one");
		Before = Hours;
	}
	const float Usual = Hung(Harvested(Grown().Evening)).DryHours;
	EXPECT_LE(Hung(Harvested(Grown().Evening, 0.6f)).DryHours, Usual - 1.f, "a thin harvest is dry an hour sooner or more");
	EXPECT_GE(Hung(Harvested(Grown().Evening, 1.5f)).DryHours, Usual + 2.f, "a fat one takes two hours longer or more");
}

SIM_TEST("the snap lasts about two game hours, and missing it costs smell and never the batch")
{
	for (const FSize& Size : Sizes())
	{
		const FHung Line = Hung(Size.Batch);
		EXPECT_GE(Line.SnapHours, 1.5f, std::string(Size.Name) + ": game hours it snaps");
		EXPECT_LE(Line.SnapHours, 2.5f, std::string(Size.Name) + ": game hours it snaps");
	}
	const FBatch Wet = Harvested(Grown().Evening);
	const int Snap = Hung(Wet).CheckHour;
	const FBatch Dry = OnTheLine(Wet, Snap);
	const FBatch Forgotten = OnTheLine(Wet, Snap + 9);
	EXPECT_GE(WeightGrams(Dry) / WeightGrams(Wet), 0.25f, "a dry branch weighs a little over a quarter of what it did wet");
	EXPECT_LE(WeightGrams(Dry) / WeightGrams(Wet), 0.3f, "a dry branch weighs a little over a quarter of what it did wet");

	const FQuality Good = GradeBatch(Dry, Cut());
	const FQuality Late = GradeBatch(Forgotten, Cut());
	EXPECT_GE(1.f - Late.Aroma / Good.Aroma, 0.2f, "share of the smell lost 9 hours past the snap (about a quarter)");
	EXPECT_LE(1.f - Late.Aroma / Good.Aroma, 0.3f, "share of the smell lost 9 hours past the snap (about a quarter)");
	EXPECT_LE(Good.Overall - Late.Overall, 3.f, "points of 100 that costs");
	EXPECT_NEAR(Late.Safety, 100.f, 0.01f, "nothing spoils");
	EXPECT_NEAR(Forgotten.DryGrams, Wet.DryGrams, 1e-3f, "and no bud is lost");
}

SIM_TEST("the rail by the lamp is ready before tonight's knocks when the line isn't")
{
	const int Wake = GameHour("WakeUpHour");
	const int Knocks = GameHour("VisitFirstHour");
	const FBatch Morning = Harvested(Grown().Morning);
	EXPECT_LT(static_cast<float>(Wake) + Hung(Morning, true).DryHours, static_cast<float>(Knocks), "on the rail, the hour it's dry");
	EXPECT_GE(static_cast<float>(Wake) + Hung(Morning).DryHours, static_cast<float>(Knocks), "on the line, the hour it's dry");
}

SIM_TEST("over two weeks the rail by the lamp is never better than the line, however the branches are finished")
{
	const int TwoWeeks = 14 * HoursPerDay;
	for (const FSize& Size : Sizes())
	{
		// Compared from the hour the line's branches are dry: before that only the rail's can be sold.
		const int First = Hung(Size.Batch).CheckHour;
		for (const EFinish How : { EFinish::LeftHanging, EFinish::JarredAndAired, EFinish::JarredAndShut })
		{
			for (const float Touching : { 0.f, 0.5f, 1.f })
			{
				const std::vector<FQuality> Line = Finish(Size.Batch, false, Touching, How, TwoWeeks);
				const std::vector<FQuality> Rail = Finish(Size.Batch, true, Touching, How, TwoWeeks);
				const std::string Where = std::string(Size.Name) + ", touching " + SimTest::Num(Touching)
					+ ", finish " + SimTest::Num(static_cast<int>(How));
				for (int Index = First - 1; Index < TwoWeeks; ++Index)
				{
					const FQuality& L = Line[static_cast<size_t>(Index)];
					const FQuality& R = Rail[static_cast<size_t>(Index)];
					if (R.Overall > L.Overall || R.Smoothness > L.Smoothness || R.Aroma > L.Aroma)
					{
						EXPECT_TRUE(false, Where + ": the rail is better " + SimTest::Num(Index + 1) + " hours after the cut");
						break;
					}
				}
			}
			// Even a whole line of touching branches beats the lamp.
			if (Size.Batch.Thickness < 1.1f)
			{
				const std::vector<FQuality> Crowded = Finish(Size.Batch, false, 1.f, How, TwoWeeks);
				const std::vector<FQuality> Rail = Finish(Size.Batch, true, 0.f, How, TwoWeeks);
				for (int Index = First - 1; Index < TwoWeeks; ++Index)
				{
					if (Rail[static_cast<size_t>(Index)].Overall > Crowded[static_cast<size_t>(Index)].Overall)
					{
						EXPECT_TRUE(false, std::string(Size.Name) + ": the rail beats a crowded line " + SimTest::Num(Index + 1) + " hours after the cut");
						break;
					}
				}
			}
		}
	}
	// What hurrying costs shows as soon as the buds are dry.
	const FBatch Usual = Harvested(Grown().Evening);
	const FQuality Line = Finish(Usual, false, 0.f, EFinish::LeftHanging, Hung(Usual).CheckHour).back();
	const FQuality Rail = Finish(Usual, true, 0.f, EFinish::LeftHanging, Hung(Usual, true).CheckHour).back();
	EXPECT_NEAR(Rail.Smoothness, Line.Smoothness / Cut().RailDryingSpeed, 0.1f * Line.Smoothness,
		"quicker costs smoothness in proportion");
	EXPECT_LT(Rail.Aroma, Line.Aroma, "and smell");
	EXPECT_LT(PriceShare(Rail), PriceShare(Line) - 0.05f, "and money");
}

SIM_TEST("a jar filled at the snap needs its lid lifted two or three times in two days, and it's worth doing")
{
	for (const FSize& Size : Sizes())
	{
		const FHung Line = Hung(Size.Batch);
		// Filled at each hourly look at which the stem still snaps.
		for (int Fill = Line.CheckHour; StemSign(OnTheLine(Size.Batch, Fill), Cut()) == EStemSign::Snaps; ++Fill)
		{
			const std::string Where = std::string(Size.Name) + " jarred " + SimTest::Num(Fill) + " hours after the cut";
			FBatch Jar = OnTheLine(Size.Batch, Fill);
			MoveToJar(Jar, Cut());
			FBatch Shut = Jar;
			const float Start = GradeBatch(Jar, Cut()).Overall;
			float FirstDay = 0.f;
			int Lifts = 0;
			for (int Hour = 1; Hour <= 7 * HoursPerDay; ++Hour)
			{
				AdvanceBatchGameHour(Jar, Cut(), 1.f);
				const bool bWasOff = Jar.bLidOff;
				const bool bLifted = TendJar(Jar);
				Lifts += bLifted && Hour <= 2 * HoursPerDay ? 1 : 0;
				EXPECT_TRUE(!bWasOff || JarSign(Jar, Cut()) == EJarSign::Crisp, Where + ": an hour with the lid off and they're crisp");
				EXPECT_TRUE(JarSign(Jar, Cut()) != EJarSign::Fog, Where + ": no fog on the glass");
				if (Hour <= 2 * HoursPerDay)
				{
					AdvanceBatchGameHour(Shut, Cut(), 1.f);
				}
				if (Hour == 2 * HoursPerDay)
				{
					EXPECT_GT(GradeBatch(Jar, Cut()).Aroma, GradeBatch(Shut, Cut()).Aroma + 1.f, Where + ": a jar never aired loses smell");
				}
				FirstDay = Hour == HoursPerDay ? GradeBatch(Jar, Cut()).Overall : FirstDay;
			}
			EXPECT_GE(Lifts, 2, Where + ": lids lifted in two days");
			EXPECT_LE(Lifts, 3, Where + ": lids lifted in two days");
			EXPECT_GE(FirstDay - Start, 0.75f * (GradeBatch(Jar, Cut()).Overall - Start), Where + ": most of a week's cure comes in the first day");
		}
	}
}

SIM_TEST("a night slept on a damp jar that was never aired costs smell, not the jar")
{
	const int Night = (GameHour("WakeUpHour") - GameHour("NightStartHour") + HoursPerDay) % HoursPerDay;
	const auto Sleep = [](FBatch& Batch, int Hours)
	{
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			AdvanceBatchGameHour(Batch, Cut(), 1.f);
		}
		return GradeBatch(Batch, Cut());
	};
	for (const FSize& Size : Sizes())
	{
		const int Snap = Hung(Size.Batch).CheckHour;
		FBatch Ready = OnTheLine(Size.Batch, Snap);
		MoveToJar(Ready, Cut());
		const FQuality Well = Sleep(Ready, Night);
		EXPECT_NEAR(Well.Safety, 100.f, 0.01f, std::string(Size.Name) + ": a jar filled at the snap is safe overnight");

		// Jarred at any hour while the stems still bend, from the moment it's cut.
		for (int Fill = 0; Fill < Snap; ++Fill)
		{
			const std::string Where = std::string(Size.Name) + " jarred " + SimTest::Num(Fill) + " hours after the cut";
			FBatch Jar = OnTheLine(Size.Batch, Fill);
			MoveToJar(Jar, Cut());
			const bool bFog = JarSign(Jar, Cut()) == EJarSign::Fog;
			EXPECT_TRUE(bFog || Fill >= Snap - 1, Where + ": the glass fogs");
			const FQuality Before = GradeBatch(Jar, Cut());
			const FQuality Morning = Sleep(Jar, Night);
			EXPECT_GE(Morning.Safety, RefusedBelow(), Where + ": safety after one night, against what the door refuses");
			EXPECT_GE(Morning.Aroma, 0.25f * Before.Aroma, Where + ": at least a quarter of the smell is left");
			if (bFog)
			{
				EXPECT_LT(Morning.Aroma, Before.Aroma, Where + ": it costs smell");
				EXPECT_LT(Morning.Aroma, Well.Aroma, Where + ": more than a jar filled at the snap");
				EXPECT_LT(Sleep(Jar, 2 * HoursPerDay - Night).Safety, RefusedBelow(), Where + ": left shut for two days it molds past selling");
			}
		}
	}
}

SIM_TEST("a jar opened over and over no longer dries buds as fast as the line")
{
	const FBatch Usual = Harvested(Grown().Evening);
	const int Snap = Hung(Usual).CheckHour;
	FBatch Line = OnTheLine(Usual, Snap / 2);
	FBatch Jar = Line;
	MoveToJar(Jar, Cut());
	for (int Hour = Snap / 2; Hour < Snap; ++Hour)
	{
		AdvanceBatchGameHour(Line, Cut(), 1.f);
		AdvanceBatchGameHour(Jar, Cut(), 1.f);
		for (int Time = 0; Time < 20; ++Time)
		{
			Burp(Jar, Cut());
		}
	}
	EXPECT_LE(Line.Moisture, Cut().DryMoisture, "the line has it dry");
	EXPECT_GT(Jar.Moisture, 1.5f * Line.Moisture, "the jar's buds are still damp");
}

SIM_TEST("crowding a whole line costs money, and only heavy buds crowded that way are turned away at the door")
{
	const auto Sold = [](const FBatch& Batch, float Touching)
	{
		return GradeBatch(OnTheLine(Batch, Hung(Batch).CheckHour, Touching), Cut());
	};
	for (const FBatch& Usual : { Harvested(Grown().Evening), Harvested(Grown().Morning) })
	{
		const FQuality Clean = Sold(Usual, 0.f);
		const FQuality Half = Sold(Usual, 0.5f);
		const FQuality Full = Sold(Usual, 1.f);
		EXPECT_GE(Full.Safety, RefusedBelow(), "a usual harvest on a crowded line still sells");
		EXPECT_LT(PriceShare(Full), PriceShare(Clean) - 0.02f, "for less money");
		EXPECT_LT(PriceShare(Half), PriceShare(Clean), "and half as crowded costs something too");
	}
	EXPECT_GE(Sold(Harvested(Grown().Evening, 0.6f), 1.f).Safety, RefusedBelow(), "thin buds crowded still sell");
	const FBatch Fat = Harvested(Grown().Evening, 1.5f);
	EXPECT_LT(Sold(Fat, 1.f).Safety, RefusedBelow(), "a fat harvest crowded whole is the worst case: refused");
	EXPECT_GE(Sold(Fat, 0.5f).Safety, RefusedBelow(), "half of it crowded still sells");
}
