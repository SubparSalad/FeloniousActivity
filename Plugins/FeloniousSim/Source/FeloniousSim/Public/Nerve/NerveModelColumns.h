// The number columns of DT_NerveRules, DT_NerveEvents and DT_NerveBands, in plain C++.
//
// Works like Growing/PlantModelColumns.h: each number the Nerve model reads is listed
// once with its name in the table and a sanity range. The automated tests use these
// lists to read the CSV files and fail on a missing, misspelled or out-of-range column.
// The ranges only catch typing mistakes; balance lives in the data tables.
// Tools/check-data.py checks the links between tables, and that nothing the player
// grows or sells is ever listed as calming.
//
// Adding a number column: add the field to the struct in NerveModel.h, add a line here,
// add it to the CSV, to the row struct in Data/row-structs.md and to TABLES in
// Tools/check-data.py. The tests and the repo check say which of those steps is missing.

#pragma once

#include "Growing/PlantModelColumns.h"
#include "Nerve/NerveModel.h"

namespace NerveSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "SettleMinutes", &FRules::SettleMinutes, 1.f, 1440.f },
		{ "FullNightHours", &FRules::FullNightHours, 1.f, 12.f },
	};
	inline constexpr const char* RulesTextColumns[] = { "Version", "Notes" };

	inline constexpr TNumberColumn<FEventRow> EventNumberColumns[] = {
		{ "NerveChange", &FEventRow::NerveChange, -50.f, 50.f },
		{ "Jolt", &FEventRow::Jolt, 0.f, 100.f },
	};
	inline constexpr const char* EventTextColumns[] = { "Version", "Event", "Notes" };

	inline constexpr TNumberColumn<FBandRow> BandNumberColumns[] = {
		{ "MinNerve", &FBandRow::MinNerve, 0.f, 99.f },
		{ "Steadiness", &FBandRow::Steadiness, 0.1f, 1.f },
		{ "SleepRestore", &FBandRow::SleepRestore, 1.f, 100.f },
	};
	inline constexpr const char* BandTextColumns[] = { "Version", "Notes" };

	// Checks what the tables gave the model. Report(Column, Problem) is called once per
	// problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = CheckRanges(Data.Rules, RulesNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(!Data.Events.empty(), "Event", "has no rows in this version, so nothing would ever rattle anyone");
		for (const FEventRow& Event : Data.Events)
		{
			Problems += CheckRanges(Event, EventNumberColumns, Report);
			Require(!Event.Event.empty(), "Event", "must name a game event");
			Require(Event.NerveChange != 0.f || Event.Jolt != 0.f, "NerveChange", "and Jolt are both 0, so the row does nothing");
			Require(Event.NerveChange >= 0.f || Event.Jolt == 0.f, "Jolt", "must be 0 on something calming");
		}
		Require(!Data.Bands.empty() && Data.Bands.front().MinNerve == 0.f, "MinNerve", "must start at 0, so every Nerve has a band");
		Require(!Data.Bands.empty() && Data.Bands.front().Steadiness == 1.f, "Steadiness", "must be 1 in the first band: calm hands are steady");
		for (size_t Index = 0; Index < Data.Bands.size(); ++Index)
		{
			const FBandRow& Band = Data.Bands[Index];
			Problems += CheckRanges(Band, BandNumberColumns, Report);
			if (Index > 0)
			{
				Require(Band.MinNerve > Data.Bands[Index - 1].MinNerve, "MinNerve", "must climb from row to row");
				Require(Band.Steadiness <= Data.Bands[Index - 1].Steadiness, "Steadiness", "must never rise with Nerve: a scare can't help your hands");
			}
		}
		return Problems;
	}
}
