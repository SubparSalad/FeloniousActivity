// The number columns of DT_AwayRules, in plain C++.
//
// Works like Growing/PlantModelColumns.h: each number the away rules read is listed once
// with its name in the table and a sanity range. The automated tests use this list to read
// the CSV file and fail on a missing, misspelled or out-of-range column. The ranges only
// catch typing mistakes; balance lives in the data table. Tools/check-data.py has them too.
//
// Adding a number column: add the field to FRules in AwayModel.h, add a line here, add it
// to the CSV, to Data/row-structs.md and to TABLES in Tools/check-data.py.

#pragma once

#include "Away/AwayModel.h"
#include "Growing/PlantModelColumns.h"

namespace AwaySim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "PaperRaids", &FRules::PaperRaids, 0.f, 1.f },
		{ "FullSearchIfSignedOnline", &FRules::FullSearchIfSignedOnline, 0.f, 1.f },
		{ "OfflineAfterMinutes", &FRules::OfflineAfterMinutes, 1.f, 59.f },
		{ "RunWindowDays", &FRules::RunWindowDays, 1.f, 60.f },
		{ "RegularsWaitDays", &FRules::RegularsWaitDays, 0.f, 60.f },
		{ "RegularsDriftPercentPerDay", &FRules::RegularsDriftPercentPerDay, 0.f, 100.f },
		{ "RegularsDriftMostPercent", &FRules::RegularsDriftMostPercent, 0.f, 99.f },
		{ "WinBackTimes", &FRules::WinBackTimes, 1.f, 10.f },
		{ "TurfHalfLifeDays", &FRules::TurfHalfLifeDays, 1.f, 365.f },
		{ "VacationMostDays", &FRules::VacationMostDays, 1.f, 365.f },
		{ "VacationCooldownDays", &FRules::VacationCooldownDays, 0.f, 365.f },
		{ "DormantAfterDays", &FRules::DormantAfterDays, 1.f, 365.f },
		{ "WarrantWaitHours", &FRules::WarrantWaitHours, 1.f, 168.f },
		{ "LoginGraceMinutes", &FRules::LoginGraceMinutes, 0.f, 120.f },
		{ "LogOffArrestSeconds", &FRules::LogOffArrestSeconds, 0.f, 3600.f },
		{ "SecureCashUSD", &FRules::SecureCashUSD, 0.f, 100000.f },
		{ "SecureBags", &FRules::SecureBags, 0.f, 100.f },
	};
	inline constexpr const char* RulesTextColumns[] = { "Release", "Notes" };

	// Checks what the table gave the model. Report(Column, Problem) is called once per
	// problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FRules& Rules, TReport&& Report)
	{
		int Problems = CheckRanges(Rules, RulesNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		const auto IsWhole = [](float Value) { return Value == static_cast<float>(static_cast<int>(Value)); };
		Require(IsWhole(Rules.PaperRaids) && IsWhole(Rules.FullSearchIfSignedOnline), "PaperRaids", "and FullSearchIfSignedOnline must be 0 or 1");
		Require(IsWhole(Rules.VacationMostDays) && IsWhole(Rules.SecureBags), "VacationMostDays", "and SecureBags must be whole numbers");
		// The 15 minutes a crew still counts as on has to cover the login grace, so leaving just
		// after logging in can't turn a waiting search into an easier one.
		Require(Rules.OfflineAfterMinutes > Rules.LoginGraceMinutes, "OfflineAfterMinutes", "must be longer than LoginGraceMinutes");
		Require(Rules.WarrantWaitHours * 60.f > Rules.LoginGraceMinutes, "WarrantWaitHours", "must be longer than LoginGraceMinutes");
		Require(Rules.DormantAfterDays >= Rules.RunWindowDays, "DormantAfterDays", "must be at least RunWindowDays");
		return Problems;
	}
}
