// The number columns of DT_SoundRules, in plain C++. Works like
// Growing/PlantModelColumns.h: each number is listed once with a range that catches
// typing mistakes, and the automated tests read the CSV file with this list.
//
// Adding a number column: add the field to FRules in SoundscapeModel.h, a line here, the
// column in the CSV, the property in SoundscapeRow.h and the entry in TABLES in
// Tools/check-data.py.

#pragma once

#include "Audio/SoundscapeModel.h"
#include "Growing/PlantModelColumns.h"

namespace AudioSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_SoundRules: the row name is Demo, then the word columns below, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "LampHumOpenTimes", &FRules::LampHumOpenTimes, 1.f, 10.f },
		{ "HallwayOpenTimes", &FRules::HallwayOpenTimes, 1.f, 10.f },
		{ "HushFadeSeconds", &FRules::HushFadeSeconds, 0.f, 0.5f },
		{ "PoliceRadioDelaySeconds", &FRules::PoliceRadioDelaySeconds, 0.f, 10.f },
		{ "KnockLouderAfterSeconds", &FRules::KnockLouderAfterSeconds, 1.f, 300.f },
		{ "KnockLastSeconds", &FRules::KnockLastSeconds, 1.f, 300.f },
		{ "CaptionSeconds", &FRules::CaptionSeconds, 0.5f, 30.f },
		{ "CaptionLines", &FRules::CaptionLines, 1.f, 6.f },
		{ "DuckTo", &FRules::DuckTo, 0.f, 1.f },
		{ "DuckInSeconds", &FRules::DuckInSeconds, 0.f, 2.f },
		{ "DuckOutSeconds", &FRules::DuckOutSeconds, 0.f, 10.f },
		{ "BackgroundNearCm", &FRules::BackgroundNearCm, 0.f, 2000.f },
		{ "BackgroundFadeCm", &FRules::BackgroundFadeCm, 1.f, 5000.f },
		{ "HandNearCm", &FRules::HandNearCm, 0.f, 2000.f },
		{ "HandFadeCm", &FRules::HandFadeCm, 1.f, 5000.f },
	};

	inline constexpr const char* RulesTextColumns[] = { "Version", "Notes" };

	// Checks what the tables gave the model. Report(Column, Problem) is called once per
	// problem. Returns how many there were.
	template <typename TReport>
	int ValidateRules(const FRules& Rules, TReport&& Report)
	{
		int Problems = CheckRanges(Rules, RulesNumberColumns, Report);
		if (!(Rules.KnockLouderAfterSeconds + Rules.KnockLastSeconds <= Rules.KnockHideSeconds))
		{
			Report("KnockLastSeconds", "with KnockLouderAfterSeconds, must fit inside DT_HeatRules' KnockHideSeconds");
			++Problems;
		}
		return Problems;
	}
}
