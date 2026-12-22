// Automated tests for what crafting leaves behind (CraftTrail.h): its hazards and its waste,
// handed to the heat model. They read the real data tables, so they also check that every
// hazard and every piece of waste names the heat event it should, and that each one starts
// in its own demo version.
// Run them with: bash Tools/test-sim.sh

#include "CaseData.h"
#include "CraftData.h"
#include "HeatData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Crafting/CraftModel.h"
#include "Crafting/CraftModelColumns.h"
#include "Crafting/CraftTrail.h"
#include "Heat/HeatModel.h"
#include "Saving/HeatSaveSections.h"

#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <string>
#include <vector>

using namespace CraftSim;
using HeatSim::EHeatEvent;

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FCraftData& Crafts()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(Root() + "/Data");
		return Loaded;
	}

	// Heat as the demo has it once a version is built: 1 is the stage 1 demo, which has none.
	const SimTest::FHeatDataLoad& HeatIn(int DemoVersion)
	{
		static std::map<int, SimTest::FHeatDataLoad> Loads;
		if (Loads.count(DemoVersion) == 0)
		{
			Loads[DemoVersion] = SimTest::LoadHeatData(Root() + "/Data", "FullDemo", "Demo", DemoVersion);
			EXPECT_TRUE(Loads[DemoVersion].Problems.empty(), "the heat tables load cleanly");
		}
		return Loads[DemoVersion];
	}

	float HeatOf(const HeatSim::FData& Data, EHeatEvent Event)
	{
		return Data.Events[static_cast<int>(Event)].HeatAdded;
	}

	// Somebody with no skill yet makes a recipe with these hands, one number per step.
	FCraftResult Make(const char* Recipe, const std::vector<float>& Hands)
	{
		return Craft(Crafts().Recipe(Recipe), Crafts().RulesFor("Demo", "Demo"), FCrafter{}, Hands.data(), static_cast<int>(Hands.size()), 0.f);
	}

	FTrail TrailOf(const char* Recipe, const std::vector<float>& Hands)
	{
		FTrail Trail;
		LeaveTrail(Crafts().Recipe(Recipe), Make(Recipe, Hands), Trail);
		return Trail;
	}

	// The floorboard: how hard they lever it, then how flush it sits.
	FTrail CrackedBoard()
	{
		return TrailOf("Build_FloorStash", { 1.6f, 0.98f });
	}
	// The noodles: seconds on the heat.
	FTrail BurntNoodles()
	{
		return TrailOf("Cook_Noodles", { 45.f });
	}
	FTrail TrimInTheBin(float Amount = 1.f)
	{
		FTrail Trail;
		PutInBin(Crafts().HeatIfBinned("TrimWaste"), Amount, Trail);
		return Trail;
	}

	// The single thing behind all of a home's heat, or Count when there is none or more than one.
	EHeatEvent OnlyCause(const HeatSim::FHeat& Heat, const HeatSim::FData& Data)
	{
		EHeatEvent Top[HeatSim::EventCount] = {};
		return HeatSim::TopCauses(HeatSim::Breakdown(Heat, Data), Top, HeatSim::EventCount) == 1 ? Top[0] : EHeatEvent::Count;
	}

	void PassHours(HeatSim::FHeat& Heat, const HeatSim::FData& Data, int Hours)
	{
		for (int Hour = 0; Hour < Hours; ++Hour)
		{
			HeatSim::AdvanceGameHour(Heat, Data, HeatSim::FHourConditions{});
		}
	}
}

// ---------------------------------------------------------------------------
// What each craft sends, and the heat it raises

SIM_TEST("trail: lever the floorboard too hard and it cracks loudly: LoudWork heat the neighbor remembers for days. A careful build raises none (C7, #116)")
{
	EXPECT_TRUE(Crafts().Problems.empty(), Crafts().Problems.empty() ? "" : Crafts().Problems.front());
	const HeatSim::FData& Data = HeatIn(2).Data;
	HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);

	const FTrail Careful = TrailOf("Build_FloorStash", { 1.f, 0.98f });
	EXPECT_TRUE(Careful.empty() && ApplyHeat(Heat, Data, Careful) == 0.f && Heat.MarkCount == 0, "nobody hears a careful build");

	const FTrail Cracked = CrackedBoard();
	EXPECT_TRUE(Cracked.size() == 1 && Cracked.front().Type == ETrail::HazardSetOff, "a cracked board is one event");
	const float Added = ApplyHeat(Heat, Data, Cracked);
	EXPECT_GT(Added, 0.f, "it raises heat");
	EXPECT_NEAR(Added, HeatOf(Data, EHeatEvent::LoudWork), 1e-6, "as much as its row says, once");
	EXPECT_NEAR(HeatSim::HeatNow(Heat, Data), Added, 1e-6, "and that is the heat around the home");
	EXPECT_TRUE(OnlyCause(Heat, Data) == EHeatEvent::LoudWork, "loud work is what gave them away");
	EXPECT_TRUE(HeatSim::NoticedMask(Heat) == 1u << static_cast<int>(EHeatEvent::LoudWork), "so the story hears it was noticed");

	const float FadeDays = Data.Events[static_cast<int>(EHeatEvent::LoudWork)].FadeDays;
	PassHours(Heat, Data, static_cast<int>(FadeDays * 24.f) - 2);
	EXPECT_GT(HeatSim::HeatNow(Heat, Data), 0.f, "it is still remembered just before its days are up");
	PassHours(Heat, Data, 3);
	EXPECT_TRUE(HeatSim::HeatNow(Heat, Data) == 0.f, "and forgotten after");
}

SIM_TEST("trail: a burnt meal sets off the smoke alarm with nothing left to eat; one taken off too early only tastes bad (#168)")
{
	const HeatSim::FData& Data = HeatIn(5).Data;
	HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);
	for (const float Seconds : { 20.f, 5.f })
	{
		const FTrail Quiet = TrailOf("Cook_Noodles", { Seconds });
		EXPECT_TRUE(Quiet.empty() && ApplyHeat(Heat, Data, Quiet) == 0.f, SimTest::Num(Seconds) + " seconds: no smoke");
	}
	EXPECT_TRUE(Make("Cook_Noodles", { 45.f }).bRuined, "45 seconds ruins it");
	EXPECT_NEAR(ApplyHeat(Heat, Data, BurntNoodles()), HeatOf(Data, EHeatEvent::SmokeAlarm), 1e-6, "and a ruined craft leaves its trail all the same");
	EXPECT_TRUE(OnlyCause(Heat, Data) == EHeatEvent::SmokeAlarm && Heat.MarkCount == 1, "the smoke alarm, once");
}

SIM_TEST("trail: trim is nobody's business on the table or thrown out somewhere else. In the building's bin it raises GrowWasteInTrash, that day or a week later (#287)")
{
	const HeatSim::FData& Data = HeatIn(2).Data;
	HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);

	const FTrail Trimmed = TrailOf("Trim_Hand", { 0.95f });
	EXPECT_TRUE(Trimmed.size() == 1 && Trimmed.front().Type == ETrail::WasteLeft, "a trimmed plant leaves something to throw away");
	EXPECT_NEAR(Trimmed.empty() ? 0.f : Trimmed.front().Amount, Crafts().Recipe("Trim_Hand").ByproductAmount, 1e-6, "as much as the recipe says");
	EXPECT_TRUE(ApplyHeat(Heat, Data, Trimmed) == 0.f && Heat.MarkCount == 0, "and nobody has noticed it");
	PassHours(Heat, Data, 7 * 24);
	EXPECT_TRUE(HeatSim::HeatNow(Heat, Data) == 0.f, "a week on the table later they still haven't");

	EXPECT_NEAR(ApplyHeat(Heat, Data, TrimInTheBin(Trimmed.empty() ? 0.f : Trimmed.front().Amount)), HeatOf(Data, EHeatEvent::GrowWasteInTrash), 1e-6,
		"one plant's trim in the building's bin is one row of heat");
	EXPECT_TRUE(OnlyCause(Heat, Data) == EHeatEvent::GrowWasteInTrash, "the trash is what gave them away");
	EXPECT_NEAR(ApplyHeat(Heat, Data, TrimInTheBin(2.f)), 2.f * HeatOf(Data, EHeatEvent::GrowWasteInTrash), 1e-6, "and two plants' trim is twice as much");

	FTrail Baggies;
	PutInBin(Crafts().HeatIfBinned("Baggie"), 3.f, Baggies);
	EXPECT_TRUE(ApplyHeat(Heat, Data, Baggies) == 0.f, "nobody looks twice at a baggie");
}

SIM_TEST("trail: every step in the tables that can go wrong raises the heat event its Hazard column names, and only that one")
{
	const HeatSim::FData& Data = HeatIn(6).Data;
	int HazardSteps = 0;
	for (const std::string& Name : Crafts().RecipeOrder)
	{
		const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at(Name);
		// Every step done just right, so only the one pushed too far can make noise.
		std::vector<float> Right;
		for (int Step = 0; Step < Row.Recipe.StepCount; ++Step)
		{
			Right.push_back(Row.Recipe.Steps[Step].Target);
		}
		for (int Step = 0; Step < Row.Recipe.StepCount; ++Step)
		{
			std::vector<float> Hands = Right;
			Hands[static_cast<size_t>(Step)] += 100.f;
			FTrail Hazards;
			for (const FTrailEvent& Event : TrailOf(Name.c_str(), Hands))
			{
				if (Event.Type == ETrail::HazardSetOff)
				{
					Hazards.push_back(Event);
				}
			}
			const std::string Where = Name + " step " + std::to_string(Step + 1);
			const std::string& Hazard = Row.Hazards[Step];
			if (Hazard == "None")
			{
				EXPECT_TRUE(Hazards.empty(), Where + " has no hazard, however far it goes");
				continue;
			}
			++HazardSteps;
			HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);
			const float Added = ApplyHeat(Heat, Data, Hazards);
			const EHeatEvent Cause = OnlyCause(Heat, Data);
			EXPECT_TRUE(Hazards.size() == 1 && Added > 0.f && Cause != EHeatEvent::Count, Where + " raises one kind of heat");
			EXPECT_TRUE(Cause != EHeatEvent::Count && Hazard == HeatSim::EventNames[static_cast<int>(Cause)], Where + " raises " + Hazard);
		}
	}
	EXPECT_TRUE(HazardSteps >= 2, "the board and the noodles at least");
}

SIM_TEST("trail: one craft that goes wrong twice is heard twice, and the waste comes after the noise")
{
	FRecipe Recipe;
	Recipe.StepCount = 3;
	Recipe.ByproductAmount = 2.f;
	for (FStep& Step : Recipe.Steps)
	{
		Step.Control = EControl::Force;
		Step.Target = 1.f;
		Step.PerfectBand = 0.1f;
		Step.Window = 0.5f;
		Step.QualityWeight = 1.f;
	}
	Recipe.Steps[0].HazardBeyond = Recipe.Steps[2].HazardBeyond = 0.3f;
	Recipe.Steps[0].Hazard = static_cast<int>(EHeatEvent::LoudWork);
	Recipe.Steps[2].Hazard = static_cast<int>(EHeatEvent::SmokeAlarm);
	const float Hands[] = { 2.f, 2.f, 2.f };
	FTrail Trail{ { ETrail::WasteLeft, 5.f, -1 } }; // whatever was in the list already stays
	LeaveTrail(Recipe, Craft(Recipe, Crafts().RulesFor("Demo", "Demo"), FCrafter{}, Hands, 3, 0.f), Trail);
	EXPECT_TRUE(Trail.size() == 4 && Trail[0].Amount == 5.f, "three events after the one that was there");
	if (Trail.size() == 4)
	{
		EXPECT_TRUE(Trail[1].Type == ETrail::HazardSetOff && Trail[1].HeatEvent == static_cast<int>(EHeatEvent::LoudWork), "the first step");
		EXPECT_TRUE(Trail[2].Type == ETrail::HazardSetOff && Trail[2].HeatEvent == static_cast<int>(EHeatEvent::SmokeAlarm), "the third");
		EXPECT_TRUE(Trail[3].Type == ETrail::WasteLeft && Trail[3].Amount == 2.f && Trail[3].HeatEvent == -1, "then the waste");
	}
	const HeatSim::FData& Data = HeatIn(6).Data;
	HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);
	EXPECT_NEAR(ApplyHeat(Heat, Data, Trail), HeatOf(Data, EHeatEvent::LoudWork) + HeatOf(Data, EHeatEvent::SmokeAlarm), 1e-6, "both are heard");
}

SIM_TEST("trail: what the neighbors notice, the case against you can use: a cracked board is a neighbor's tip, binned trim a trash pull, and a smoke alarm nothing")
{
	const HeatSim::FData& Data = HeatIn(6).Data;
	const SimTest::FCaseDataLoad Police = SimTest::LoadCaseData(Root() + "/Data", "Stage2");
	EXPECT_TRUE(Police.Problems.empty(), "the case tables load cleanly");
	constexpr CaseSim::FLink Me{ CaseSim::ELinkKind::Person, 1 };
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 10 };
	const struct
	{
		FTrail Trail;
		CaseSim::EEvidence Becomes;
	} Cases[] = {
		{ CrackedBoard(), CaseSim::EEvidence::NeighborTip },
		{ TrimInTheBin(), CaseSim::EEvidence::TrashPull },
		{ BurntNoodles(), CaseSim::NoEvidence },
	};
	for (const auto& [Trail, Becomes] : Cases)
	{
		HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);
		CaseSim::FCase Case = CaseSim::NewCase(Police.Data, 5, Me, Home, Heat.Minute);
		EXPECT_GT(ApplyHeat(Heat, Data, Trail), 0.f, "somebody noticed");
		CaseSim::SyncHeat(Case, Police.Data, Heat.LifetimeAdded, Home);
		const bool bEvidence = Becomes != CaseSim::NoEvidence;
		EXPECT_TRUE(Case.ItemCount == (bEvidence ? 1 : 0) && (!bEvidence || Case.Items[0].Kind == Becomes),
			std::string("the file holds ") + (bEvidence ? CaseSim::EvidenceNames[static_cast<int>(Becomes)] : "nothing"));
	}
}

// ---------------------------------------------------------------------------
// Switched off until its demo version

SIM_TEST("trail: each one starts in its own demo version: loud work and binned trim in version 2, the smoke alarm in version 5")
{
	for (int Version = 1; Version <= 6; ++Version)
	{
		const HeatSim::FData& Data = HeatIn(Version).Data;
		const std::string In = " in version " + std::to_string(Version);
		HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);
		EXPECT_TRUE((ApplyHeat(Heat, Data, CrackedBoard()) > 0.f) == (Version >= 2), "a cracked board" + In);
		EXPECT_TRUE((ApplyHeat(Heat, Data, TrimInTheBin()) > 0.f) == (Version >= 2), "trim in the bin" + In);
		EXPECT_TRUE((ApplyHeat(Heat, Data, BurntNoodles()) > 0.f) == (Version >= 5), "burnt noodles" + In);
		EXPECT_TRUE(Heat.MarkCount == (Version >= 5 ? 3 : Version >= 2 ? 2 : 0), "and nothing else" + In);
	}
}

namespace
{
	// Two weeks around one home, every hour of it as the save would write it. Each day has
	// visitors, a sale and some smell. When Trails isn't null, the player also sets off all of
	// them, every day.
	std::vector<std::uint8_t> PlayTwoWeeks(const SimTest::FHeatDataLoad& Load, const std::vector<FTrail>* Trails)
	{
		std::vector<std::uint8_t> Saved;
		SaveSim::FHeatSave Home;
		Home.RulesRow = "Demo";
		Home.Heat = HeatSim::NewHeat(Load.Data, 7);
		for (int Hour = 0; Hour < 14 * 24; ++Hour)
		{
			HeatSim::FHourConditions Smelly;
			Smelly.SmellInHallway = 2.f;
			HeatSim::AdvanceGameHour(Home.Heat, Load.Data, Smelly);
			if (Hour % 24 == 12)
			{
				HeatSim::RecordVisitor(Home.Heat, Load.Data, Hour < 24);
				HeatSim::RecordSale(Home.Heat, Load.Data, false);
			}
			for (size_t Index = 0; Trails != nullptr && Hour % 24 == 15 && Index < Trails->size(); ++Index)
			{
				ApplyHeat(Home.Heat, Load.Data, (*Trails)[Index]);
			}
			const std::vector<std::uint8_t> Now = SaveSim::WriteHeat(Home, Load.LevelNames).Payload;
			Saved.insert(Saved.end(), Now.begin(), Now.end());
		}
		return Saved;
	}
}

SIM_TEST("trail: earlier versions play exactly the same with crafting's trail wired in: every mark, dice roll and point of heat, hour by hour for two weeks")
{
	const std::vector<FTrail> Everything{ CrackedBoard(), BurntNoodles(), TrimInTheBin() };
	const std::vector<FTrail> Smoke{ BurntNoodles() };
	const std::vector<FTrail> Loud{ CrackedBoard() };

	// Version one, both as the game's own preset for it and as the full demo played that far.
	const SimTest::FHeatDataLoad VersionOne = SimTest::LoadHeatData(Root() + "/Data", "VersionOne");
	EXPECT_TRUE(VersionOne.Problems.empty(), "the heat tables load cleanly");
	EXPECT_TRUE(PlayTwoWeeks(VersionOne, &Everything) == PlayTwoWeeks(VersionOne, nullptr), "the VersionOne preset");
	EXPECT_TRUE(PlayTwoWeeks(HeatIn(1), &Everything) == PlayTwoWeeks(HeatIn(1), nullptr), "the full demo as version 1");
	// The smoke alarm waits for version 5, with real heat around for it to change.
	for (int Version = 2; Version <= 4; ++Version)
	{
		EXPECT_TRUE(PlayTwoWeeks(HeatIn(Version), &Smoke) == PlayTwoWeeks(HeatIn(Version), nullptr), "burnt noodles in version " + std::to_string(Version));
	}
	// The comparison can fail: from their own versions on, the same trails do change the two weeks.
	EXPECT_TRUE(PlayTwoWeeks(HeatIn(2), &Loud) != PlayTwoWeeks(HeatIn(2), nullptr), "a cracked board in version 2");
	EXPECT_TRUE(PlayTwoWeeks(HeatIn(5), &Smoke) != PlayTwoWeeks(HeatIn(5), nullptr), "burnt noodles in version 5");
}

// ---------------------------------------------------------------------------
// Broken tables and numbers

SIM_TEST("trail: a hazard nobody would hear, and one that can never go off, are mistakes in the table")
{
	const auto Problems = [](const FStep& Step)
	{
		std::string Columns;
		ValidateStep(Step, [&Columns](const char* Column, const char*) { Columns += std::string(Column) + ";"; });
		return Columns;
	};
	const FStep Good = Crafts().Recipe("Build_FloorStash").Steps[0];
	EXPECT_TRUE(Problems(Good).empty(), "the floorboard's step is fine: " + Problems(Good));
	FStep Unheard = Good;
	Unheard.Hazard = -1; // what a misspelled row name turns into
	EXPECT_TRUE(Problems(Unheard) == "Hazard;", "a hazard with no heat event: " + Problems(Unheard));
	FStep Never = Good;
	Never.HazardBeyond = 0.f;
	EXPECT_TRUE(Problems(Never) == "HazardBeyond;", "a heat event with no distance to set it off: " + Problems(Never));
}

SIM_TEST("trail: broken numbers never raise heat: an amount that isn't one, an event nobody knows, or a result that says it has a hundred steps")
{
	const HeatSim::FData& Data = HeatIn(6).Data;
	HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 7);
	constexpr float NaN = std::numeric_limits<float>::quiet_NaN();
	constexpr float Infinity = std::numeric_limits<float>::infinity();
	constexpr int Trash = static_cast<int>(EHeatEvent::GrowWasteInTrash);

	for (const float Amount : { 0.f, -1.f, NaN, Infinity, -Infinity })
	{
		FTrail Trail;
		PutInBin(Trash, Amount, Trail);
		FCraftResult Odd;
		Odd.ByproductAmount = Amount;
		LeaveTrail(FRecipe{}, Odd, Trail);
		EXPECT_TRUE(Trail.empty(), SimTest::Num(Amount) + " of something is nothing to throw away");
		EXPECT_TRUE(ApplyHeat(Heat, Data, { { ETrail::WasteBinned, Amount, Trash } }) == 0.f, SimTest::Num(Amount) + " of it adds no heat either");
	}
	// The last two wrap round to a real event if they are squeezed into one byte unchecked.
	for (const int Event : { -1, -2, HeatSim::EventCount, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), 256, 256 + static_cast<int>(EHeatEvent::LoudWork) })
	{
		EXPECT_TRUE(ApplyHeat(Heat, Data, { { ETrail::HazardSetOff, 1.f, Event } }) == 0.f, "heat event " + std::to_string(Event) + " isn't one");
	}
	for (const int Steps : { -3, 0, 100 })
	{
		FCraftResult Odd;
		Odd.StepCount = Steps;
		for (FStepResult& Step : Odd.Steps)
		{
			Step.bHazard = true;
		}
		FTrail Trail;
		LeaveTrail(FRecipe{}, Odd, Trail);
		EXPECT_TRUE(Trail.size() == static_cast<size_t>(Steps > 0 ? MaxSteps : 0), std::to_string(Steps) + " steps: never more than a recipe can have");
		EXPECT_TRUE(ApplyHeat(Heat, Data, Trail) == 0.f, "and a step whose row names no heat event raises none");
	}
	EXPECT_TRUE(Heat.MarkCount == 0, "nothing was noticed at all");
}
