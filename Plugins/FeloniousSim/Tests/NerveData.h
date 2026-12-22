// Reads the player's Nerve numbers for the tests: the Demo row of Data/Nerve/DT_NerveRules.csv,
// and every row of DT_NerveEvents and DT_NerveBands that is in the demo version, the same files
// Unreal will import. Nerve is on when the Version of the Demo row is at or below the preset's
// DemoVersion, as the game will do it, so version one loads it switched off.

#pragma once

#include "EconomyData.h" // the table reader
#include "PlantData.h"

#include "Nerve/NerveModel.h"
#include "Nerve/NerveModelColumns.h"

#include <iterator>
#include <string>
#include <vector>

namespace SimTest
{
	struct FNerveDataLoad
	{
		NerveSim::FData Data;
		int DemoVersion = 0;
		std::vector<std::string> Problems;
	};

	// Preset is a row of DT_GameRules. PlayAsVersion, when above 0, plays it as that demo
	// version instead of its own.
	inline FNerveDataLoad LoadNerveData(const std::string& DataFolder, const std::string& Preset, int PlayAsVersion = 0)
	{
		FNerveDataLoad Load;
		std::vector<std::string>& Problems = Load.Problems;

		Load.DemoVersion = PlayAsVersion;
		const FTableReader Game = OpenTable(DataFolder, "Core/DT_GameRules.csv", Problems);
		for (const std::vector<std::string>& Row : Game.Table.Rows)
		{
			if (PlayAsVersion <= 0 && Row[0] == Preset)
			{
				Load.DemoVersion = Game.Whole(Row, "DemoVersion");
			}
		}
		if (Load.DemoVersion <= 0)
		{
			Problems.push_back("Core/DT_GameRules.csv has no row " + Preset);
			return Load;
		}

		const FTableReader Rules = OpenTable(DataFolder, "Nerve/DT_NerveRules.csv", Problems);
		CheckHeader(Rules.Table, { std::begin(NerveSim::RulesTextColumns), std::end(NerveSim::RulesTextColumns) },
			NerveSim::RulesNumberColumns, Rules.FileName, Problems);
		bool bFoundRules = false;
		for (const std::vector<std::string>& Row : Rules.Table.Rows)
		{
			if (Row[0] == "Demo")
			{
				bFoundRules = true;
				Load.Data.bEnabled = Rules.Whole(Row, "Version") <= Load.DemoVersion;
				ReadNumbers(Rules.Table, Row, NerveSim::RulesNumberColumns, Load.Data.Rules, Rules.FileName + " row Demo", Problems);
			}
		}
		if (!bFoundRules)
		{
			Problems.push_back(Rules.FileName + " has no row Demo");
		}

		const FTableReader Events = OpenTable(DataFolder, "Nerve/DT_NerveEvents.csv", Problems);
		CheckHeader(Events.Table, { std::begin(NerveSim::EventTextColumns), std::end(NerveSim::EventTextColumns) },
			NerveSim::EventNumberColumns, Events.FileName, Problems);
		for (const std::vector<std::string>& Row : Events.Table.Rows)
		{
			NerveSim::FEventRow Event;
			Event.Event = Events.Text(Row, "Event");
			ReadNumbers(Events.Table, Row, NerveSim::EventNumberColumns, Event, Events.FileName + " row " + Row[0], Problems);
			if (Events.Whole(Row, "Version") <= Load.DemoVersion)
			{
				Load.Data.Events.push_back(Event);
			}
		}

		const FTableReader Bands = OpenTable(DataFolder, "Nerve/DT_NerveBands.csv", Problems);
		CheckHeader(Bands.Table, { std::begin(NerveSim::BandTextColumns), std::end(NerveSim::BandTextColumns) },
			NerveSim::BandNumberColumns, Bands.FileName, Problems);
		for (const std::vector<std::string>& Row : Bands.Table.Rows)
		{
			NerveSim::FBandRow Band;
			ReadNumbers(Bands.Table, Row, NerveSim::BandNumberColumns, Band, Bands.FileName + " row " + Row[0], Problems);
			if (Bands.Whole(Row, "Version") <= Load.DemoVersion)
			{
				Load.Data.Bands.push_back(Band);
			}
		}

		if (Load.Data.bEnabled)
		{
			NerveSim::ValidateData(Load.Data, [&Problems](const char* Column, const char* Problem)
			{
				Problems.push_back(std::string("the Nerve tables' ") + Column + " " + Problem);
			});
		}
		return Load;
	}
}
