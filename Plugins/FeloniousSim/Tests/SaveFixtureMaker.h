// Makes a frozen save for Tests/Fixtures, once. A frozen save stands for every player's save
// made with those sections, so it is written one time and never again: MakeFrozenSave does
// nothing unless SAVE_FIXTURE=add is set AND the file isn't there yet. To freeze a new one, write
// a function that gives its sections in the system's own test file (not here, where two jobs
// would add at the same spot), call MakeFrozenSave from the test that loads it, and run once:
//   SAVE_FIXTURE=add bash Tools/test-sim.sh

#pragma once

#include "SaveExamples.h" // the examples, the real writers and the tables' names

#include "Saving/RegularsSave.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace SimTest
{
	// LaterSystemsVersion1: one save with the eight kinds of section that had no frozen save,
	// each from the same made-up state the save tests use (SaveSamples.h), with one of everything.
	inline SaveSim::FSections LaterSystemsSections()
	{
		using namespace SaveSim;
		const FSaveTables& Tables = SaveTables();
		FSections Sections;
		Sections[{ Section::PreRolls, "Drawer" }] = WritePreRolls(SaveSample::PreRolls());
		Sections[{ Section::Regulars, "" }] = WriteRegulars(CaptureRegulars(SaveSample::Selling(Tables), Tables.Economy.Setup));
		Sections[{ Section::Custody, "Player1" }] = WriteCustody(SaveSample::Custody(), Tables.CustodyNames);
		Sections[{ Section::Rivals, "" }] = WriteRivals(SaveSample::Rivals(), Tables.RivalNames);
		Sections[{ Section::Property, "" }] = WriteProperty(SaveSample::Property(), Tables.Property.PlaceNames);
		Sections[{ Section::Fronts, "Player1" }] = WriteFronts(SaveSample::Fronts(), Tables.FrontNames);
		Sections[{ Section::Investigator, "Player1" }] = WriteInvestigator(SaveSample::Investigator());
		Sections[{ Section::Deputy, "" }] = WriteDeputy(SaveSample::Deputy(), Tables.DeputyNames);
		return Sections;
	}

	// Writes Folder/Run.fasave.hex, as hex text, 32 bytes to a line. Only when it was asked for
	// and the file isn't there: a save that is already frozen is never touched.
	template <typename TSections>
	void MakeFrozenSave(const std::string& Folder, TSections&& Sections)
	{
		const char* Asked = std::getenv("SAVE_FIXTURE");
		if (Asked == nullptr || std::string(Asked) != "add")
		{
			return;
		}
		const std::string Path = Folder + "Run.fasave.hex";
		if (std::filesystem::exists(Path))
		{
			return;
		}
		std::filesystem::create_directories(Folder);
		const SaveSim::FBytes Bytes = SaveSim::EncodeSnapshot(Sections(), 1); // the writer the game's own save goes through
		std::FILE* File = std::fopen(Path.c_str(), "wx"); // "x": fails rather than writing over a file
		if (File == nullptr)
		{
			return;
		}
		for (std::size_t Index = 0; Index < Bytes.size(); ++Index)
		{
			std::fprintf(File, "%02X%c", static_cast<unsigned>(Bytes[Index]), Index % 32 == 31 || Index + 1 == Bytes.size() ? '\n' : ' ');
		}
		std::fclose(File);
		std::printf("    Froze a new save: %s\n", Path.c_str());
	}
}
