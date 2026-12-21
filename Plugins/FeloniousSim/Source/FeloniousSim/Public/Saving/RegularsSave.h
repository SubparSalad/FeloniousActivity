// Saving what the regulars remember: section 33 of the save (SaveSections.h),
// one per save. It holds every regular's trust, memories and what they owe, and
// the regulars' random stream, so a reload can't re-roll a tip or a referral.
//
// It follows the rules in SaveSections.h: state only, never tuning numbers;
// regulars by their DT_Customers row name and memories by their DT_TrustEvents
// row name, never by position, so a retuned or reordered table still loads. A
// regular or a memory the data tables no longer have is dropped on load, and
// the rest load as saved.
//
// It is written and read with the selling model's own sections (30 to 32: the
// jar, the open orders and bills), as one save action: see EconomySaveSections.h,
// whose WriteEconomy and ReadEconomy call the functions here. Section 31 carries the
// version-3 fields of each open order (on credit, when they knocked, the waiting
// text, the door answered), and section 30 the day's tips and credit.
//
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Economy/EconomyModel.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t RegularsVersion = 1;

	struct FRegularSave
	{
		std::string CustomerRow;     // the DT_Customers row, such as "Nadia"
		EconomySim::FRegular Regular;
	};

	struct FRegularsSave
	{
		std::uint64_t RandomState = 0; // FEconomy::RegularsRandomState
		std::vector<FRegularSave> Regulars;
	};

	FSection WriteRegulars(const FRegularsSave& Regulars);

	// Refuses a damaged section, and any number that would break the model (not a
	// number, trust outside 0 to 100, a negative debt). A memory of an event the model
	// doesn't know is dropped, not refused.
	bool ReadRegulars(const FSection& Section, FRegularsSave& Out, std::string& OutProblem);

	// What to save, from the running selling model.
	FRegularsSave CaptureRegulars(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup);

	// Puts saved regulars back into a selling model built from the same data tables,
	// matching them by row name. Regulars the save doesn't have keep what they have.
	// Returns how many saved regulars the data tables no longer have (they are skipped).
	int RestoreRegulars(const FRegularsSave& Saved, const EconomySim::FSetup& Setup, EconomySim::FEconomy& Economy);
}
