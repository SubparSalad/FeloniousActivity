// The lamps in the save (section 15): what is written is read back, and a damaged one is refused.

#include "SaveSystems/Lamps.h"
#include "SaveCoverage.h"
#include "SaveFixtureMaker.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Growing/PlantModel.h"
#include "Saving/LampSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cstdlib>
#include <fstream>
#include <string>

using namespace SaveSim;

namespace
{
	FLampsSave TwoLamps()
	{
		return SimTest::SaveSystem::Lamps::Example();
	}

	FPlantSave PotUnder(float LampCm, const char* Strain)
	{
		FPlantSave Pot;
		Pot.bHasPlant = true;
		Pot.StrainRow = Strain;
		Pot.RulesRow = "GrowersCut";
		Pot.Plant.AgeHours = LampCm; // any value that differs from the other pot's
		Pot.LampHeightAboveSoilCm = LampCm;
		return Pot;
	}

	FSections SectionsToFreeze()
	{
		FSections Out;
		Out[{ Section::Lamps, "" }] = WriteLamps(TwoLamps());
		Out[{ Section::Plant, "Pot1" }] = WritePlant(PotUnder(45.f, "RentParty"));
		Out[{ Section::Plant, "Pot2" }] = WritePlant(PotUnder(52.f, "Overtime"));
		return Out;
	}
}

SIM_TEST("lamp save: two lamps come back as they were, and a damaged one is refused")
{
	std::string Problem;
	FLampsSave Out;
	EXPECT_TRUE(ReadLamps(WriteLamps(TwoLamps()), Out, Problem) && SimTest::InWords(Out) == SimTest::InWords(TwoLamps()), "read back the same: " + Problem);
	EXPECT_TRUE(WriteLamps(Out) == WriteLamps(TwoLamps()), "and written the same again");

	const auto Refused = [](const std::string& What, FLampsSave Damaged)
	{
		FLampsSave Kept = TwoLamps();
		std::string Why;
		EXPECT_TRUE(!ReadLamps(WriteLamps(Damaged), Kept, Why) && !Why.empty() && Kept.Lamps.size() == 2, What + " is refused");
	};
	FLampsSave Damaged = TwoLamps();
	Damaged.Lamps[0].GearRow.clear();
	Refused("a lamp without a name", Damaged);
	Damaged = TwoLamps();
	Damaged.Lamps[1].SpotRow.clear();
	Refused("a lamp that hangs nowhere", Damaged);
	Damaged = TwoLamps();
	Damaged.Lamps[1].HeightCm = -1.f;
	Refused("a lamp under the soil", Damaged);

	FSection Newer = WriteLamps(TwoLamps());
	++Newer.Version;
	EXPECT_TRUE(!ReadLamps(Newer, Out, Problem) && CurrentVersionOf(Section::Lamps) == LampsVersion, "a newer game's lamps are refused");
}

SIM_TEST("lamp save: the save in LampsVersion1 loads with the values it was made with")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const std::string Folder = std::string(Root != nullptr ? Root : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/LampsVersion1/";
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

	FLampsSave Lamps;
	FPlantSave First;
	FPlantSave Second;
	std::string Problem;
	EXPECT_TRUE(ReadLamps(Loaded.at({ Section::Lamps, "" }), Lamps, Problem) && ReadPlant(Loaded.at({ Section::Plant, "Pot1" }), First, Problem)
		&& ReadPlant(Loaded.at({ Section::Plant, "Pot2" }), Second, Problem), "its three sections load: " + Problem);

	// And every value, against the list frozen with the save. A value added later has no line there.
	const std::map<std::string, std::vector<std::string>> Got = { { "Lamps", SimTest::InWords(Lamps) }, { "Pot1", SimTest::InWords(First) }, { "Pot2", SimTest::InWords(Second) } };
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
	EXPECT_TRUE(Checked > 10, "the frozen values were read");
}

SIM_TEST("lamp save: a game closed and opened all along ends the same")
{
	using System = SimTest::SaveSystem::Lamps;
	const auto Reload = [](const System::FSave& In, System::FSave& Out)
	{
		std::string Problem;
		return ReadLamps(WriteLamps(In), Out, Problem);
	};
	for (const int Every : { 1, 3, 20 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(System::Start(), 200, Every, &System::Step, Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " steps: " + Different);
	}
}
