// Everything the prototype reads from the game's data tables, loaded once.
//
// The tables are read by the simulation plugin's own test loaders
// (Plugins/FeloniousSim/Tests), the same code the automated tests and the session
// replay use, so the prototype plays by the same rows they do. The lines people say
// come from Data/Story, and the few numbers the game's tables don't hold yet come from
// tuning.csv beside this folder. A number that has a column comes from its table, under
// the name the page already knows it by (see LoadWorld).

#pragma once

#include "BulkBuyerData.h"
#include "CraftData.h"
#include "EconomyData.h"
#include "GeneticsData.h"
#include "HallwayData.h"
#include "PlantData.h"
#include "Stickers.h"

#include "Core/PresetRows.h"
#include "Crafting/CraftModel.h"
#include "Day/BudStory.h"
#include "Day/DayModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"
#include "Growing/CrossBook.h"
#include "Growing/StrainGenetics.h"
#include "Hallway/HallwayModel.h"
#include "Naming/ProductName.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace Proto
{
	using EconomySim::FCents;
	using EconomySim::FMinute;

	// The DT_GameRules row a new run plays by. A save names its own, and goes on by that one.
	inline constexpr const char* NewRunPreset = "GrowersCut";
	// The same rules at a phone's pace (Settings, Phone pace; docs/browser/mobile-game.md, step 6).
	inline constexpr const char* PhonePreset = "Phone";
	// Every preset a save of this game may name: the ones new runs have ever played by.
	inline constexpr const char* Presets[] = { "VersionOne", "GrowersCut", "Phone" };

	// DT_Barks' situations for what people tell about themselves, never picked at random: the steps,
	// and the lines that wait for a moment, which the situation names after this start.
	// DT_StoryScenes' scenes about the loose seeds. Their rows wait for version 4 in the game; the page
	// plays them from the Sandbox's 'breeding' on (page-tables.py keeps them by the same names).
	inline constexpr const char* BreedingScenes[] = { "Plumber_JarSeeds", "Plumber_Seeds", "Plumber_Male" };
	// And the morning card's line for a plant pollen reached, a row of DT_Barks that waits the same way.
	inline constexpr const char* SeededSituation = "Summary_Seeded";

	inline constexpr const char* PersonalSituation = "Personal";
	inline constexpr const char* RareSituation = "PersonalRare_";

	// One row of DT_Barks: a line somebody says when something comes up.
	struct FBarkRow
	{
		std::string Name;
		std::string Speaker;
		std::string Situation;
		std::string Channel;
		std::string Line;
	};

	// One row of DT_StoryScenes: a line of a scene that plays in order.
	struct FSceneRow
	{
		std::string Name;
		std::string Scene;
		std::string Channel;
		std::string Speaker;
		std::string Line;
		std::string Next;
	};

	// One row of DT_Characters.
	struct FCharacterRow
	{
		std::string Name;
		std::string DisplayName;
		std::string ContactName;
	};

	struct FTuningRow
	{
		std::string Name;
		double Value = 0.0;
	};

	// A kind of seed this preset gives the player: its row in DT_Seeds, and the plant that grows from it.
	struct FSeedKind
	{
		std::string Row;
		std::string StrainRow;
		std::string DisplayName;
		const PlantSim::FStrain* Strain = nullptr;
		PlantSim::FBatch BestHarvest; // what the most careful hands would cut from it under this lamp
		bool bMixed = false; // bag seed or regular seed: every seed takes its chances (your-own-cross.md)
		std::string Lineage; // what the packet says: DT_Seeds' own words
		std::string PeopleReport;
		std::string Blurb;
	};

	struct FWorld
	{
		std::vector<FJob> Jobs; // the sticker book, from DT_Achievements
		std::vector<std::string> Problems;
		std::string Preset; // the DT_GameRules row all of this is for

		SimTest::FPlantData Plants;
		SimTest::FGeneticsData Genetics;
		SimTest::FEconomyData Selling;
		SimTest::FCraftData Crafts;
		SimTest::FHallwayData Hall;
		BulkBuyerSim::FData Val; // Val, who buys the extra
		int DemoVersion = 1;

		std::vector<FSeedKind> SeedKinds; // the starter kit's first, then the second packet's, then the loose seeds
		DaySim::FSecondPacket SecondPacket; // left on the door handle later in the run. No strain: this preset has none
		std::string PlantRulesRow;
		const PlantSim::FRules* PlantRules = nullptr;
		const PlantSim::FGeneticsRules* GeneticsRules = nullptr; // the DT_GeneticsRules row named as the plant rules
		PlantSim::FShelfRules Shelf; // the seed envelopes: how many seeds in each and how many are kept
		DaySim::FWindow Window; // sunrise and sunset
		CraftSim::FRules CraftRules;
		const CraftSim::FRecipe* Trim = nullptr;
		const CraftSim::FRecipe* Bag = nullptr;
		PlantSim::FLamp Lamp;
		// The closet's places, from DT_GrowSpots, in the order they are filled: the middle first. A
		// second pot and a second lamp are in play only where their rows are (docs/proposals/lamps-and-gear.md).
		std::vector<float> PotSideCm;      // where each pot stands, to the side of the middle
		std::vector<float> LampPairSideCm; // where two lamps hang; one lamp hangs in the middle
		float LampSpreadPercent = 100.f;
		float ScaleStepGrams = 0.f;
		float BaggieSmellCut = 0.f;
		int Seeds = 0;
		int Baggies = 0;
		float StashGrams = 0.f;
		double RealMinutesPerGameDay = 0.0;
		std::int64_t MsPerGameMinute = 0;

		std::vector<FBarkRow> Barks;
		std::vector<FSceneRow> Scenes;
		std::vector<FCharacterRow> Characters;
		std::vector<std::pair<std::string, int>> ReplyTimes; // DT_PhoneContacts: who, and the game minutes they take to text back
		int ReplyMinutes(const std::string& Name) const
		{
			for (const auto& [Who, Minutes] : ReplyTimes)
			{
				if (Who == Name)
				{
					return Minutes;
				}
			}
			return 1;
		}
		std::vector<std::pair<std::string, std::string>> Captions; // DT_SoundCaptions: row, caption
		std::vector<std::string> PackageDisplayNames;              // beside Setup().PackageSizes

		std::vector<FTuningRow> Tuning;
		std::string StashName;
		std::vector<std::string> NameSuggestions;
		NameSim::FRefusedList RefusedNames; // DT_RefusedNames: real brands, and the jar's own name

		const EconomySim::FSetup& Setup() const { return Selling.Setup; }

		const FSeedKind& Starter() const { return SeedKinds.front(); }
		const FSeedKind* KindOfSeed(const std::string& Row) const { return FindKind(&FSeedKind::Row, Row); }
		const FSeedKind* KindOfStrain(const std::string& Row) const { return FindKind(&FSeedKind::StrainRow, Row); }
		const FSeedKind* FindKind(std::string FSeedKind::*Column, const std::string& Row) const
		{
			for (const FSeedKind& Kind : SeedKinds)
			{
				if (Kind.*Column == Row)
				{
					return &Kind;
				}
			}
			return nullptr;
		}

		double Tune(const char* Name) const
		{
			for (const FTuningRow& Row : Tuning)
			{
				if (Row.Name == Name)
				{
					return Row.Value;
				}
			}
			return 0.0;
		}

		const FBarkRow* Bark(const std::string& Name) const
		{
			for (const FBarkRow& Row : Barks)
			{
				if (Row.Name == Name)
				{
					return &Row;
				}
			}
			return nullptr;
		}

		const FSceneRow* SceneRow(const std::string& Name) const
		{
			for (const FSceneRow& Row : Scenes)
			{
				if (Row.Name == Name)
				{
					return &Row;
				}
			}
			return nullptr;
		}

		const FCharacterRow* Character(const std::string& Name) const
		{
			for (const FCharacterRow& Row : Characters)
			{
				if (Row.Name == Name)
				{
					return &Row;
				}
			}
			return nullptr;
		}

		int PackageByGrams(float Grams) const
		{
			for (size_t Index = 0; Index < Setup().PackageSizes.size(); ++Index)
			{
				if (std::fabs(Setup().PackageSizes[Index].Grams - Grams) < 0.001f)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
	};

	namespace WorldDetail
	{
		inline int Column(const SimTest::FCsvTable& Table, const char* Name)
		{
			for (size_t Index = 0; Index < Table.Header.size(); ++Index)
			{
				if (Table.Header[Index] == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}

		inline std::string Cell(const std::vector<std::string>& Row, int Index)
		{
			return Index >= 0 && Index < static_cast<int>(Row.size()) ? Row[static_cast<size_t>(Index)] : std::string();
		}

		inline SimTest::FCsvTable Read(const std::string& Path, std::vector<std::string>& Problems)
		{
			SimTest::FCsvTable Table = SimTest::ReadCsv(Path);
			Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
			return Table;
		}
	}

	// Root is the folder that holds Data/ and Tools/.
	inline FWorld LoadWorld(const std::string& Root, const std::string& Preset)
	{
		using namespace WorldDetail;
		FWorld W;
		W.Preset = Preset;
		const std::string Data = Root + "/Data";
		W.Plants = SimTest::LoadPlantData(Data + "/Growing");
		W.Genetics = SimTest::LoadGeneticsData(Data, W.Plants);
		W.Selling = SimTest::LoadEconomyData(Data, Preset);
		W.Crafts = SimTest::LoadCraftData(Data);
		W.Hall = SimTest::LoadHallwayData(Data, Preset);
		for (const std::vector<std::string>* List : { &W.Plants.Problems, &W.Genetics.Problems, &W.Selling.Problems, &W.Crafts.Problems, &W.Hall.Problems })
		{
			W.Problems.insert(W.Problems.end(), List->begin(), List->end());
		}
		if (!W.Problems.empty())
		{
			return W;
		}
		W.DemoVersion = W.Selling.DemoVersion;
		SimTest::FBulkBuyerDataLoad Buyer = SimTest::LoadBulkBuyerData(Data, Preset);
		W.Val = Buyer.Data;
		if (!Buyer.Problems.empty())
		{
			W.Problems = Buyer.Problems;
			return W;
		}

		const auto Rule = [&W](const char* Name) { return SimTest::FCraftData::Text(W.Crafts.GameRules, W.Preset, Name); };
		const auto Gear = [&W](const char* Row, const char* Name) { return SimTest::FCraftData::Number(W.Crafts.Equipment, Row, Name); };
		W.PlantRulesRow = Rule("PlantRules");
		W.PlantRules = &W.Plants.RulesRow(W.PlantRulesRow);
		W.GeneticsRules = &W.Genetics.RulesRow(W.PlantRulesRow);
		W.Window = { std::atoi(Rule("SunriseHour").c_str()), std::atoi(Rule("SunsetHour").c_str()) };
		W.Shelf = { std::atoi(Rule("SeedsPerEnvelope").c_str()), std::atoi(Rule("EnvelopesKept").c_str()) };
		const std::string Second = Rule("SecondStrain");
		if (!Second.empty() && Second != "None")
		{
			const std::string Comes = Rule("SecondSeedsGear");
			W.SecondPacket = { Second, std::atoi(Rule("SecondSeedCount").c_str()), std::atoi(Rule("SecondSeedsDay").c_str()),
				std::atoi(Rule("SecondSeedsHour").c_str()), Comes == "None" ? "" : Comes };
		}
		W.CraftRules = W.Crafts.RulesFor(Rule("CraftRules"), Rule("SkillRules"));
		W.Trim = &W.Crafts.Recipe("Trim_Hand");
		W.Bag = &W.Crafts.Recipe("Bag_Zip");
		W.Lamp = { Gear("Lamp_GC75", "LightOutput"), Gear("Lamp_GC75", "BestDistanceCm"), Gear("Lamp_GC75", "BurnDistanceCm") };
		W.LampSpreadPercent = static_cast<float>(Gear("Lamp_GC75", "LightSpreadPercent"));
		W.ScaleStepGrams = Gear("Scale_Pocket", "EffectAmount");
		W.BaggieSmellCut = Gear("Baggies_100", "SmellReductionPercent");
		W.Seeds = std::atoi(Rule("StarterSeedCount").c_str());
		W.Baggies = static_cast<int>(Gear("Baggies_100", "Uses"));
		W.StashGrams = static_cast<float>(std::atof(Rule("FrontedProductGrams").c_str()));
		W.RealMinutesPerGameDay = std::atof(Rule("RealMinutesPerGameDay").c_str());
		W.MsPerGameMinute = std::llround(W.RealMinutesPerGameDay * 60000.0 / static_cast<double>(EconomySim::MinutesPerDay));
		if (W.MsPerGameMinute <= 0 || W.Trim->StepCount < 1 || W.Bag->StepCount < 1 || W.ScaleStepGrams <= 0.f)
		{
			W.Problems.push_back("the " + W.Preset + " rules, the trim and bag recipes or the pocket scale are missing from the tables");
			return W;
		}
		for (const EconomySim::FPackageSize& Size : W.Setup().PackageSizes)
		{
			const std::string Shown = SimTest::FCraftData::Text(W.Crafts.PackageSizes, Size.Name, "DisplayName");
			W.PackageDisplayNames.push_back(Shown.empty() ? Size.Name : Shown);
		}

		const float CleanCut = 1.f;
		const CraftSim::FCraftResult CleanTrim = CraftSim::Craft(*W.Trim, W.CraftRules, CraftSim::FCrafter(), &CleanCut, 1, 0.f);
		const SimTest::FCsvTable Seeds = Read(Data + "/Economy/DT_Seeds.csv", W.Problems);
		std::vector<std::string> KindRows = { Rule("StarterStrain"), W.SecondPacket.Strain };
		// Bag seed and regular seed, where the plants have genes (step P1 of your-own-cross.md). Only
		// the Sandbox's command 'breeding' gives any out, so a real run never holds one yet.
		if (W.GeneticsRules != nullptr && W.GeneticsRules->bStrainGenetics)
		{
			const std::string Slices = "Breeding"; // the loose seeds' own slice, whatever the preset lists
			for (const std::vector<std::string>& Cells : Seeds.Rows)
			{
				const std::string Row = Cell(Cells, Column(Seeds, "Name"));
				if (Cell(Cells, Column(Seeds, "bMixed")) == "True"
					&& PresetRows::InPlay(std::atoi(Cell(Cells, Column(Seeds, "Version")).c_str()), Cell(Cells, Column(Seeds, "Slice")), W.DemoVersion, Slices))
				{
					KindRows.push_back(Row);
				}
			}
		}
		for (const std::string& Row : KindRows)
		{
			if (Row.empty())
			{
				continue; // no second packet
			}
			FSeedKind Kind;
			Kind.Row = Row;
			for (const std::vector<std::string>& Cells : Seeds.Rows)
			{
				if (Cell(Cells, Column(Seeds, "Name")) == Row)
				{
					Kind.StrainRow = Cell(Cells, Column(Seeds, "Strain"));
					Kind.Lineage = Cell(Cells, Column(Seeds, "Lineage"));
					Kind.PeopleReport = Cell(Cells, Column(Seeds, "PeopleReport"));
					Kind.Blurb = Cell(Cells, Column(Seeds, "ShopBlurb"));
					Kind.bMixed = Cell(Cells, Column(Seeds, "bMixed")) == "True";
				}
			}
			const auto Strain = W.Plants.Strains.find(Kind.StrainRow);
			if (Strain == W.Plants.Strains.end())
			{
				W.Problems.push_back("the " + Row + " seeds have no strain in the tables");
				return W;
			}
			Kind.DisplayName = Strain->second.DisplayName;
			Kind.Strain = &W.Plants.Strain(Kind.StrainRow);
			if (!DaySim::BestHarvest(*Kind.Strain, *W.PlantRules, W.Lamp, CleanTrim.Finish, Kind.BestHarvest))
			{
				W.Problems.push_back("a plant from the " + Row + " seeds never ripens under the starter lamp");
				return W;
			}
			W.SeedKinds.push_back(Kind);
		}

		const auto InVersion = [&W](const std::string& Version, const std::string& Slice = "")
		{
			return !Version.empty() && PresetRows::InPlay(std::atoi(Version.c_str()), Slice, W.DemoVersion, W.Selling.Slices);
		};

		const SimTest::FCsvTable Spots = Read(Data + "/Growing/DT_GrowSpots.csv", W.Problems);
		for (const std::vector<std::string>& Row : Spots.Rows)
		{
			if (Cell(Row, Column(Spots, "Space")) != "ClosetSpot" || !InVersion(Cell(Row, Column(Spots, "Version")), Cell(Row, Column(Spots, "Slice"))))
			{
				continue;
			}
			const float Side = static_cast<float>(std::atof(Cell(Row, Column(Spots, "SideCm")).c_str()));
			if (Cell(Row, Column(Spots, "Kind")) == "Pot")
			{
				W.PotSideCm.push_back(Side);
			}
			else if (Cell(Row, Column(Spots, "LampsHung")) == "2")
			{
				W.LampPairSideCm.push_back(Side);
			}
		}
		if (W.PotSideCm.empty())
		{
			W.Problems.push_back("DT_GrowSpots has no place for a pot in the closet");
			return W;
		}

		const SimTest::FCsvTable Barks = Read(Data + "/Story/DT_Barks.csv", W.Problems);
		for (const std::vector<std::string>& Row : Barks.Rows)
		{
			if (InVersion(Cell(Row, Column(Barks, "Version")), Cell(Row, Column(Barks, "Slice")))
				|| (W.GeneticsRules->bStrainGenetics && Cell(Row, Column(Barks, "Situation")) == SeededSituation))
			{
				W.Barks.push_back({ Cell(Row, Column(Barks, "Name")), Cell(Row, Column(Barks, "Speaker")), Cell(Row, Column(Barks, "Situation")),
					Cell(Row, Column(Barks, "Channel")), Cell(Row, Column(Barks, "Line")) });
			}
		}
		const SimTest::FCsvTable Contacts = Read(Data + "/Phone/DT_PhoneContacts.csv", W.Problems);
		for (const std::vector<std::string>& Row : Contacts.Rows)
		{
			W.ReplyTimes.push_back({ Cell(Row, Column(Contacts, "Name")), std::atoi(Cell(Row, Column(Contacts, "ReplyMinutes")).c_str()) });
		}
		const SimTest::FCsvTable Scenes = Read(Data + "/Story/DT_StoryScenes.csv", W.Problems);
		for (const std::vector<std::string>& Row : Scenes.Rows)
		{
			const std::string Scene = Cell(Row, Column(Scenes, "Scene"));
			if (InVersion(Cell(Row, Column(Scenes, "Version")))
				|| std::any_of(std::begin(BreedingScenes), std::end(BreedingScenes), [&Scene](const char* Each) { return Scene == Each; }))
			{
				W.Scenes.push_back({ Cell(Row, Column(Scenes, "Name")), Cell(Row, Column(Scenes, "Scene")), Cell(Row, Column(Scenes, "Channel")),
					Cell(Row, Column(Scenes, "Speaker")), Cell(Row, Column(Scenes, "Line")), Cell(Row, Column(Scenes, "Next")) });
			}
		}
		const SimTest::FCsvTable Characters = Read(Data + "/Story/DT_Characters.csv", W.Problems);
		for (const std::vector<std::string>& Row : Characters.Rows)
		{
			if (InVersion(Cell(Row, Column(Characters, "Version"))))
			{
				W.Characters.push_back({ Cell(Row, Column(Characters, "Name")), Cell(Row, Column(Characters, "DisplayName")),
					Cell(Row, Column(Characters, "ContactName")) });
			}
		}
		const SimTest::FCsvTable Captions = Read(Data + "/UI/DT_SoundCaptions.csv", W.Problems);
		for (const std::vector<std::string>& Row : Captions.Rows)
		{
			if (InVersion(Cell(Row, Column(Captions, "Version"))))
			{
				W.Captions.push_back({ Cell(Row, Column(Captions, "Name")), Cell(Row, Column(Captions, "Caption")) });
			}
		}

		W.Jobs = LoadJobs(Read(Data + "/Progression/DT_Achievements.csv", W.Problems), Read(Data + "/Progression/DT_TrackedStats.csv", W.Problems), W.DemoVersion);

		// The numbers the game's own tables hold, under the names the commands and the page know them by.
		// A row of tuning.csv with one of these names is refused below.
		const auto FromRules = [&W, &Rule](const char* As, const char* Column) { W.Tuning.push_back({ As, std::atof(Rule(Column).c_str()) }); };
		const auto FromGear = [&W, &Gear](const char* As, const char* Row, const char* Column) { W.Tuning.push_back({ As, Gear(Row, Column) }); };
		FromGear("PourPotSharePerSecond", "WateringCan", "PourPotSharePerSecond");
		FromGear("LampStartCm", "Lamp_GC75", "HangStartCm");
		FromGear("LampMinCm", "Lamp_GC75", "HangMinCm");
		FromGear("LampMaxCm", "Lamp_GC75", "HangMaxCm");
		FromGear("LampStepCm", "Lamp_GC75", "HangStepCm");
		FromRules("PassOutHour", "PassOutHour");
		FromRules("WindowDarkHour", "SunsetHour");
		FromRules("PriceStepCents", "PriceStepCents");
		FromRules("NameMaxLength", "ProductNameMaxLength");
		W.Tuning.push_back({ "TrimCuts", W.Trim->Steps[0].Repeats });
		FromRules("PhoneRebuzzGameMinutes", "PhoneRebuzzGameMinutes");
		FromRules("PhoneRebuzzTimes", "PhoneRebuzzTimes");
		FromRules("BagTextDelayGameMinutes", "BagTextDelayGameMinutes");
		const size_t FromTables = W.Tuning.size();
		for (size_t Index = 0; Index < FromTables; ++Index)
		{
			// Three may be 0: a phone that buzzes once, passing out at midnight, a text straight after the sale.
			// Every other one has to be there and above 0.
			const std::string& Name = W.Tuning[Index].Name;
			if (W.Tuning[Index].Value <= 0.0 && Name != "PhoneRebuzzTimes" && Name != "PassOutHour" && Name != "BagTextDelayGameMinutes")
			{
				W.Problems.push_back(W.Tuning[Index].Name + " is missing from DT_GameRules, DT_Equipment or DT_RecipeSteps, or is 0");
			}
		}
		const SimTest::FCsvTable Tuning = Read(Root + "/Tools/prototype/tuning.csv", W.Problems);
		for (const std::vector<std::string>& Row : Tuning.Rows)
		{
			const std::string Name = Cell(Row, Column(Tuning, "Name"));
			bool bInTables = false;
			for (size_t Index = 0; Index < FromTables; ++Index)
			{
				bInTables = bInTables || W.Tuning[Index].Name == Name;
			}
			if (bInTables)
			{
				W.Problems.push_back("Tools/prototype/tuning.csv has a row " + Name + ", but that number lives in the game's tables now. Take the row out.");
				continue;
			}
			W.Tuning.push_back({ Name, std::atof(Cell(Row, Column(Tuning, "Value")).c_str()) });
		}
		const SimTest::FCsvTable Refused = Read(Data + "/Core/DT_RefusedNames.csv", W.Problems);
		std::vector<NameSim::FRefused> RefusedRows;
		for (const std::vector<std::string>& Row : Refused.Rows)
		{
			RefusedRows.push_back({ Cell(Row, Column(Refused, "Name")), Cell(Row, Column(Refused, "Refused")),
				Cell(Row, Column(Refused, "Match")) == "Contains" ? NameSim::EMatch::Contains : NameSim::EMatch::Whole, "" });
		}
		W.RefusedNames = NameSim::MakeList(std::move(RefusedRows));
		const SimTest::FCsvTable Names = Read(Root + "/Tools/prototype/names.csv", W.Problems);
		for (const std::vector<std::string>& Row : Names.Rows)
		{
			const std::string Use = Cell(Row, Column(Names, "Use"));
			if (Use == "Stash")
			{
				W.StashName = Cell(Row, Column(Names, "Name"));
			}
			else if (Use == "Suggestion")
			{
				W.NameSuggestions.push_back(Cell(Row, Column(Names, "Name")));
			}
		}
		if (W.Tune("PourSliceMaxMs") <= 0.0 || W.Tune("TickMaxMs") <= 0.0 || W.Tune("AwayCountsAsleepMinutes") <= 0.0 || W.Tune("WeekNobodyLostMinBags") <= 0.0 || W.StashName.empty())
		{
			W.Problems.push_back("Tools/prototype/tuning.csv or names.csv is missing rows the prototype needs");
		}
		return W;
	}
}
