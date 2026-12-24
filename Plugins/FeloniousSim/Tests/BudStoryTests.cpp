// What a bud tells about its grow (Day/BudStory.h): the steps from the best bud this lamp can
// grow down to the one in the player's hand, and what each cost. Played on the GrowersCut
// preset, where the price follows the bud, with real plants grown badly in one way each.

#include "CraftData.h"
#include "EconomyData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Day/BudStory.h"
#include "Day/DayModel.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
	using DaySim::EBudCause;
	using DaySim::ECutTime;
	using PlantSim::ETrouble;

	constexpr const char* RulesRow = "GrowersCut";

	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	struct FWorld
	{
		SimTest::FEconomyData Selling;
		PlantSim::FStrain Strain;
		PlantSim::FRules Rules;
		PlantSim::FLamp Lamp;
		PlantSim::FBatch Best;
	};

	const FWorld& World()
	{
		static const FWorld Loaded = []
		{
			FWorld W;
			const std::string Data = RepoRoot() + "/Data";
			const SimTest::FPlantData Plants = SimTest::LoadPlantData(Data + "/Growing");
			const SimTest::FCraftData Crafts = SimTest::LoadCraftData(Data);
			W.Selling = SimTest::LoadEconomyData(Data, RulesRow);
			const auto Rule = [&Crafts](const char* Name) { return SimTest::FCraftData::Text(Crafts.GameRules, RulesRow, Name); };
			const auto Gear = [&Crafts](const char* Name) { return SimTest::FCraftData::Number(Crafts.Equipment, "Lamp_GC75", Name); };
			W.Strain = Plants.Strain(Rule("StarterStrain"));
			W.Rules = Plants.RulesRow(Rule("PlantRules"));
			W.Lamp = { Gear("LightOutput"), Gear("BestDistanceCm"), Gear("BurnDistanceCm") };
			DaySim::BestHarvest(W.Strain, W.Rules, W.Lamp, 1.f, W.Best);
			return W;
		}();
		return Loaded;
	}

	// One grow, with one thing done badly or none.
	struct FGrower
	{
		float WaterAt = -1.f;   // pours when the pot is this dry; below 0: as it should be
		float GapCm = -1.f;     // how far the lamp hangs; below 0: at its best
		float CutAt = 1.f;      // how far along it is cut (1 is ripe)
		float Trim = 1.f;
		float WaterAtBeforeBuds = -1.f; // the same two until it flowers; below 0: no different
		float GapCmBeforeBuds = -1.f;
	};

	PlantSim::FBatch Grow(const FGrower& Grower)
	{
		const FWorld& W = World();
		PlantSim::FPlant Plant = PlantSim::NewPlant(W.Rules);
		const auto LightAt = [&W](float GapCm) { return PlantSim::LightAtCanopy(W.Lamp, true, GapCm < 0.f ? W.Lamp.BestDistanceCm : GapCm); };
		const PlantSim::FLight Light = LightAt(Grower.GapCm);
		const PlantSim::FLight LightBeforeBuds = LightAt(Grower.GapCmBeforeBuds < 0.f ? Grower.GapCm : Grower.GapCmBeforeBuds);
		for (int Hour = 0; Hour < 60 * PlantSim::HoursPerDay && Plant.Stage != PlantSim::EStage::Dead; ++Hour)
		{
			if (PlantSim::CanHarvest(Plant) && Plant.FlowerProgress >= Grower.CutAt)
			{
				break;
			}
			const bool bBuds = Plant.Stage >= PlantSim::EStage::Flowering;
			const float WaterAt = !bBuds && Grower.WaterAtBeforeBuds >= 0.f ? Grower.WaterAtBeforeBuds : Grower.WaterAt;
			if (Plant.Water < (WaterAt < 0.f ? W.Rules.WaterComfortMin + 0.05f : WaterAt))
			{
				PlantSim::Water(Plant, W.Rules, 0.8f);
			}
			// Plants eat on these rules, so a careful grower gives a capful when the soil runs short.
			if (W.Rules.FeedUseMultiplier > 0.f && Plant.Feed < W.Rules.FeedComfortMin)
			{
				PlantSim::FeedCapfuls(Plant, W.Rules, 1.f);
			}
			PlantSim::AdvanceGameHour(Plant, W.Strain, W.Rules, bBuds ? Light : LightBeforeBuds);
		}
		PlantSim::FBatch Batch;
		EXPECT_TRUE(PlantSim::Harvest(Plant, W.Strain, W.Rules, Grower.Trim, Batch), "the plant can be cut");
		// The buds come off wet: hung with care, so the story is the grow's, the cut's and the trim's.
		if (Batch.Moisture > W.Rules.SellableMaxMoisture)
		{
			EXPECT_TRUE(DaySim::HangUntilDry(Batch, W.Rules), "and it dries");
		}
		return Batch;
	}

	DaySim::FBudStory Tell(const PlantSim::FBatch& Batch)
	{
		return DaySim::TellBud(Batch, World().Best, World().Strain, World().Rules);
	}

	int Eighth()
	{
		const auto& Sizes = World().Selling.Setup.PackageSizes;
		for (std::size_t Index = 0; Index < Sizes.size(); ++Index)
		{
			if (Sizes[Index].Name == "Eighth")
			{
				return static_cast<int>(Index);
			}
		}
		return -1;
	}

	DaySim::FBudPrice Price(const DaySim::FBudStory& Story)
	{
		return DaySim::PriceBud(Story, World().Selling.Setup, World().Rules, Eighth());
	}

	void Print(const char* Who, const DaySim::FBudStory& Story)
	{
		const DaySim::FBudPrice Cost = Price(Story);
		std::printf("  %-28s best %.1f, grow -%.1f, cut -%.1f, trim -%.1f = %.1f; $%lld -%lld -%lld -%lld = $%lld\n", Who, static_cast<double>(Story.BestScore),
			static_cast<double>(Story.Lost(EBudCause::Grow)), static_cast<double>(Story.Lost(EBudCause::Cut)), static_cast<double>(Story.Lost(EBudCause::Trim)),
			static_cast<double>(Story.Score()), static_cast<long long>(Cost.Best / 100), static_cast<long long>(Cost.Lost[0] / 100),
			static_cast<long long>(Cost.Lost[1] / 100), static_cast<long long>(Cost.Lost[2] / 100), static_cast<long long>(Cost.Worth / 100));
	}

	// What has to hold for every bud there is.
	void CheckAddsUp(const DaySim::FBudStory& Story, const PlantSim::FBatch& Batch)
	{
		EXPECT_NEAR(Story.Score(), PlantSim::GradeBatch(Batch, World().Rules).Overall, 0.0001f, "the story ends at the harvest's own score");
		const DaySim::FBudPrice Cost = Price(Story);
		EconomySim::FCents Left = Cost.Best;
		for (int Index = 0; Index < DaySim::BudCauseCount; ++Index)
		{
			EXPECT_GE(Story.Lost(static_cast<EBudCause>(Index)), 0.f, "the points a cause took");
			EXPECT_TRUE(Cost.Lost[Index] >= 0, "a cause never pays");
			EXPECT_TRUE(Cost.Lost[Index] % 100 == 0, "a cost is whole dollars");
			Left -= Cost.Lost[Index];
		}
		EXPECT_TRUE(Left == Cost.Worth, "the best price less every cost is what the bud is worth");
	}
}

SIM_TEST("a careful grow, cut ripe and trimmed clean, is told as the best this lamp can grow")
{
	EXPECT_TRUE(World().Selling.Problems.empty(), "the GrowersCut tables load");
	const PlantSim::FBatch Batch = Grow({});
	const DaySim::FBudStory Story = Tell(Batch);
	Print("careful", Story);
	CheckAddsUp(Story, Batch);
	EXPECT_LT(Story.BestScore - Story.Score(), 0.5f, "what a careful grow leaves on the table");
	EXPECT_TRUE(Story.Cut == ECutTime::Right, "it was cut in the ripe window");
	EXPECT_GT(Story.CareShare, 0.99f, "how well it was kept");
	EXPECT_TRUE(Price(Story).Worth == Price(Story).Best, "it is worth the best price");
	EXPECT_TRUE(Price(Story).Worth > Price(Story).Usual, "and more than ordinary bud");
}

SIM_TEST("the best harvest is the heaviest one that is still cut on time")
{
	const FWorld& W = World();
	PlantSim::FBatch AtFirst;
	PlantSim::FBatch Cut;
	EXPECT_TRUE(DaySim::CarefulHarvest(W.Strain, W.Rules, W.Lamp, 1.f, AtFirst), "a careful grow gives a harvest");
	EXPECT_GT(PlantSim::WeightGrams(W.Best), PlantSim::WeightGrams(AtFirst), "it gains weight after the first ripe hour");
	for (int Hours = 0; Hours <= 3 * PlantSim::HoursPerDay; ++Hours)
	{
		EXPECT_TRUE(DaySim::CarefulHarvest(W.Strain, W.Rules, W.Lamp, 1.f, Cut, Hours), "a ripe plant can be cut");
		const DaySim::FBudStory Story = Tell(Cut);
		EXPECT_TRUE(Story.Cut != ECutTime::Early, "ripe is never early");
		if (Story.Cut == ECutTime::Right)
		{
			EXPECT_LE(PlantSim::WeightGrams(Cut), PlantSim::WeightGrams(W.Best), "nothing on time is heavier");
			EXPECT_NEAR(Story.Score(), Story.BestScore, 0.01f, "and it is as good");
		}
	}
	EXPECT_TRUE(Tell(W.Best).Cut == ECutTime::Right && Tell(Cut).Cut == ECutTime::Late, "the best one is on time, and three days on is late");
	PlantSim::FStrain Never = W.Strain;
	Never.PotencyPercent = 0.f;
	EXPECT_TRUE(DaySim::BestHarvest(Never, W.Rules, W.Lamp, 1.f, Cut), "a strain without strength still has a best harvest");
}

SIM_TEST("each thing done badly is the thing the bud blames, and it costs money")
{
	const FWorld& W = World();
	struct FCase
	{
		const char* Who;
		FGrower Grower;
		EBudCause Blamed;
	};
	for (const FCase& Case : {
			 FCase{ "rough trim", { -1.f, -1.f, 1.f, 0.3f }, EBudCause::Trim },
			 FCase{ "cut early", { -1.f, -1.f, 0.6f, 1.f }, EBudCause::Cut },
			 FCase{ "cut late", { -1.f, -1.f, 1.9f, 1.f }, EBudCause::Cut },
			 FCase{ "left to dry out", { W.Rules.WaterComfortMin * 0.3f, -1.f, 1.f, 1.f }, EBudCause::Grow },
			 FCase{ "lamp too close", { -1.f, W.Lamp.BurnDistanceCm * 0.3f, 1.f, 1.f }, EBudCause::Grow },
			 FCase{ "lamp too far", { -1.f, W.Lamp.BestDistanceCm * 2.f, 1.f, 1.f }, EBudCause::Grow } })
	{
		const PlantSim::FBatch Batch = Grow(Case.Grower);
		const DaySim::FBudStory Story = Tell(Batch);
		Print(Case.Who, Story);
		CheckAddsUp(Story, Batch);
		for (int Index = 0; Index < DaySim::BudCauseCount; ++Index)
		{
			const EBudCause Cause = static_cast<EBudCause>(Index);
			EXPECT_TRUE(Cause == Case.Blamed || Story.Lost(Cause) < Story.Lost(Case.Blamed) / 4.f, "the blame goes to what was done badly");
		}
		EXPECT_TRUE(Price(Story).Lost[static_cast<int>(Case.Blamed)] > 0, "and it costs money");
	}
	EXPECT_TRUE(Tell(Grow({ -1.f, -1.f, 0.6f, 1.f })).Cut == ECutTime::Early, "cut before it was ripe");
	EXPECT_TRUE(Tell(Grow({ -1.f, -1.f, 1.9f, 1.f })).Cut == ECutTime::Late, "cut after the ripe window");
	EXPECT_TRUE(Tell(Grow({ W.Rules.WaterComfortMin * 0.3f, -1.f, 1.f, 1.f })).Trouble == ETrouble::Dry, "a dry pot is remembered as dry");
	EXPECT_TRUE(Tell(Grow({ -1.f, W.Lamp.BurnDistanceCm * 0.3f, 1.f, 1.f })).Trouble == ETrouble::Burnt, "a lamp too close is remembered as burnt");
	EXPECT_TRUE(Tell(Grow({ -1.f, W.Lamp.BestDistanceCm * 1.6f, 1.f, 1.f })).Trouble == ETrouble::Dim, "a lamp too far is told as weak light, though it stressed nothing");
	PlantSim::FBatch Far = Grow({ -1.f, W.Lamp.BestDistanceCm * 1.6f, 1.f, 1.f });
	Far.WorstTrouble = ETrouble::Dry;
	Far.WorstTroubleStress = 0.02f;
	EXPECT_TRUE(Tell(Far).Trouble == ETrouble::Dim, "one dry hour doesn't take the blame for weeks of weak light");
	EXPECT_TRUE(Tell(Grow({})).Trouble == ETrouble::None, "a careful grow had no trouble");
}

SIM_TEST("weak light is only blamed when the lamp was too far, whenever it is cut")
{
	const FWorld& W = World();
	const float Best = W.Lamp.BestDistanceCm;
	const float Waters[] = { W.Rules.WaterComfortMin * 0.3f, -1.f, 0.97f }; // dried out, as it should be, never let dry
	int Hurt = 0;
	for (const float CutAt : { 0.02f, 0.1f, 0.3f, 0.6f, 1.f, 1.8f })
	{
		for (const float Water : Waters)
		{
			for (const float WaterBefore : Waters)
			{
				for (const float GapBefore : { W.Lamp.BurnDistanceCm * 0.3f, Best })
				{
					const PlantSim::FBatch Batch = Grow({ Water, Best, CutAt, 1.f, WaterBefore, GapBefore });
					const DaySim::FBudStory Story = Tell(Batch);
					CheckAddsUp(Story, Batch);
					Hurt += Story.Lost(EBudCause::Grow) > 1.5f ? 1 : 0;
					EXPECT_TRUE(Story.Trouble != ETrouble::Dim, "the lamp was never too far");
				}
			}
		}
		const DaySim::FBudStory Far = Tell(Grow({ -1.f, Best * 1.6f, CutAt, 1.f }));
		EXPECT_TRUE(Far.Trouble == ETrouble::Dim, "the lamp was too far, and nothing else was wrong");
	}
	EXPECT_GT(Hurt, 20, "grows that were hurt by something else");
	PlantSim::FBatch Old = Grow({ -1.f, Best * 1.6f, 1.f, 1.f });
	Old.Light = -1.f;
	EXPECT_TRUE(Tell(Old).Trouble == Old.WorstTrouble, "a harvest that doesn't know its light goes by its worst trouble");
}

SIM_TEST("everything done badly at once still adds up, step by step")
{
	const PlantSim::FBatch Batch = Grow({ World().Rules.WaterComfortMin * 0.5f, World().Lamp.BestDistanceCm * 1.5f, 0.8f, 0.4f });
	const DaySim::FBudStory Story = Tell(Batch);
	Print("everything", Story);
	CheckAddsUp(Story, Batch);
	for (int Index = 0; Index < DaySim::BudCauseCount; ++Index)
	{
		EXPECT_GT(Story.Lost(static_cast<EBudCause>(Index)), 0.f, "the points a cause took");
	}
	EXPECT_TRUE(Price(Story).Worth < Price(Story).Usual, "it is worth less than ordinary bud");
}

SIM_TEST("a bud better than the best one is its own best, and a harvest from before the game remembered blames no hour")
{
	PlantSim::FBatch Batch = World().Best;
	Batch.Care = 1.f;
	Batch.PotencyPercent += 5.f;
	const DaySim::FBudStory Better = Tell(Batch);
	CheckAddsUp(Better, Batch);
	EXPECT_NEAR(Better.BestScore, Better.Score(), 0.0001f, "its own best");

	Batch = Grow({ -1.f, -1.f, 0.6f, 1.f });
	Batch.CutRipeness = -1.f;
	const DaySim::FBudStory Unknown = Tell(Batch);
	CheckAddsUp(Unknown, Batch);
	EXPECT_TRUE(Unknown.Cut == ECutTime::Unknown, "nobody knows when it was cut");
	EXPECT_TRUE(Unknown.Lost(EBudCause::Cut) == 0.f, "so the hour takes no blame");
}

SIM_TEST("a bag size that isn't there has no price")
{
	const DaySim::FBudStory Story = Tell(World().Best);
	for (const int Package : { -1, 99 })
	{
		const DaySim::FBudPrice Price = DaySim::PriceBud(Story, World().Selling.Setup, World().Rules, Package);
		EXPECT_TRUE(Price.Best == 0 && Price.Worth == 0 && Price.Usual == 0 && Price.WorthPerGram == 0, "all of it is 0");
	}
}
