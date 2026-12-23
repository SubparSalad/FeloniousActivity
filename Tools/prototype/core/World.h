// Everything the prototype reads from the game's data tables, loaded once.
//
// The tables are read by the simulation plugin's own test loaders
// (Plugins/FeloniousSim/Tests), the same code the automated tests and the session
// replay use, so the prototype plays by the same rows they do. The lines people say
// come from Data/Story, and the few numbers the game's tables don't hold yet come from
// tuning.csv beside this folder. A number that has a column comes from its table, under
// the name the page already knows it by (see LoadWorld).

#pragma once

#include "CraftData.h"
#include "EconomyData.h"
#include "HallwayData.h"
#include "PlantData.h"
#include "Stickers.h"

#include "Core/PresetRows.h"
#include "Crafting/CraftModel.h"
#include "Day/BudStory.h"
#include "Day/DayModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"
#include "Hallway/HallwayModel.h"

#include <cmath>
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
	// The same rules at a phone's pace (Settings, Phone pace; docs/mobile-game.md, step 6).
	inline constexpr const char* PhonePreset = "Phone";
	// Every preset a save of this game may name: the ones new runs have ever played by.
	inline constexpr const char* Presets[] = { "VersionOne", "GrowersCut", "Phone" };

	// DT_Barks' situations for what people tell about themselves, never picked at random: the steps,
	// and the lines that wait for a moment, which the situation names after this start.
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

	struct FWorld
	{
		std::vector<FJob> Jobs; // the sticker book, from DT_Achievements
		std::vector<std::string> Problems;
		std::string Preset; // the DT_GameRules row all of this is for

		SimTest::FPlantData Plants;
		SimTest::FEconomyData Selling;
		SimTest::FCraftData Crafts;
		SimTest::FHallwayData Hall;
		int DemoVersion = 1;

		std::string StrainRow;
		std::string StrainDisplayName;
		std::string PlantRulesRow;
		const PlantSim::FStrain* Strain = nullptr;
		const PlantSim::FRules* PlantRules = nullptr;
		CraftSim::FRules CraftRules;
		const CraftSim::FRecipe* Trim = nullptr;
		const CraftSim::FRecipe* Bag = nullptr;
		PlantSim::FLamp Lamp;
		PlantSim::FBatch BestHarvest; // what the most careful hands would cut from this strain under this lamp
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
		std::vector<std::pair<std::string, std::string>> Captions; // DT_SoundCaptions: row, caption
		std::vector<std::string> PackageDisplayNames;              // beside Setup().PackageSizes

		std::vector<FTuningRow> Tuning;
		std::string StashName;
		std::vector<std::string> NameSuggestions;

		const EconomySim::FSetup& Setup() const { return Selling.Setup; }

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
		W.Selling = SimTest::LoadEconomyData(Data, Preset);
		W.Crafts = SimTest::LoadCraftData(Data);
		W.Hall = SimTest::LoadHallwayData(Data, Preset);
		for (const std::vector<std::string>* List : { &W.Plants.Problems, &W.Selling.Problems, &W.Crafts.Problems, &W.Hall.Problems })
		{
			W.Problems.insert(W.Problems.end(), List->begin(), List->end());
		}
		if (!W.Problems.empty())
		{
			return W;
		}
		W.DemoVersion = W.Selling.DemoVersion;

		const auto Rule = [&W](const char* Name) { return SimTest::FCraftData::Text(W.Crafts.GameRules, W.Preset, Name); };
		const auto Gear = [&W](const char* Row, const char* Name) { return SimTest::FCraftData::Number(W.Crafts.Equipment, Row, Name); };
		W.StrainRow = Rule("StarterStrain");
		W.PlantRulesRow = Rule("PlantRules");
		W.Strain = &W.Plants.Strain(W.StrainRow);
		W.PlantRules = &W.Plants.RulesRow(W.PlantRulesRow);
		const auto FoundStrain = W.Plants.Strains.find(W.StrainRow);
		W.StrainDisplayName = FoundStrain != W.Plants.Strains.end() ? FoundStrain->second.DisplayName : W.StrainRow;
		W.CraftRules = W.Crafts.RulesFor(Rule("CraftRules"), Rule("SkillRules"));
		W.Trim = &W.Crafts.Recipe("Trim_Hand");
		W.Bag = &W.Crafts.Recipe("Bag_Zip");
		W.Lamp = { Gear("Lamp_GC75", "LightOutput"), Gear("Lamp_GC75", "BestDistanceCm"), Gear("Lamp_GC75", "BurnDistanceCm") };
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
		if (!DaySim::BestHarvest(*W.Strain, *W.PlantRules, W.Lamp, CleanTrim.Finish, W.BestHarvest))
		{
			W.Problems.push_back("the starter strain never ripens under the starter lamp");
			return W;
		}

		const auto InVersion = [&W](const std::string& Version, const std::string& Slice = "")
		{
			return !Version.empty() && PresetRows::InPlay(std::atoi(Version.c_str()), Slice, W.DemoVersion, W.Selling.Slices);
		};

		const SimTest::FCsvTable Barks = Read(Data + "/Story/DT_Barks.csv", W.Problems);
		for (const std::vector<std::string>& Row : Barks.Rows)
		{
			if (InVersion(Cell(Row, Column(Barks, "Version")), Cell(Row, Column(Barks, "Slice"))))
			{
				W.Barks.push_back({ Cell(Row, Column(Barks, "Name")), Cell(Row, Column(Barks, "Speaker")), Cell(Row, Column(Barks, "Situation")),
					Cell(Row, Column(Barks, "Channel")), Cell(Row, Column(Barks, "Line")) });
			}
		}
		const SimTest::FCsvTable Scenes = Read(Data + "/Story/DT_StoryScenes.csv", W.Problems);
		for (const std::vector<std::string>& Row : Scenes.Rows)
		{
			if (InVersion(Cell(Row, Column(Scenes, "Version"))))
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
