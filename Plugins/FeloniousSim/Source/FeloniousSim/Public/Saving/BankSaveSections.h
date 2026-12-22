// The clean side of the money in the save: section 34, one player's bank balance, front
// businesses and paper trail (Laundering/LaunderingModel.h), keyed by the player's save id.
// The first release with money washing is stage 3 of the roadmap; until then the game leaves
// this section out, and a missing section means there is nothing to load.
//
// It holds the whole model: the bank, each front with this week's and last week's books, the
// cash deposits and payments a bank or a seller has written down, what people have seen spent
// and the clean pay of the last 30 days, and when the books close next. The laws, prices and
// what a front could believably sell are tuning numbers: they come from the data tables when
// the game loads.
//
// A front is saved by its DT_FrontTypes row name. If the table no longer has that row, the
// front keeps its place in the list with no type, which the model treats as closed: the case
// file knows fronts by their place, so none may move up.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Laundering/LaunderingModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t BankVersion = 1;

	// Setup: the data the model plays by. Only its DT_FrontTypes row names are read.
	FSection WriteBank(const LaunderingSim::FMoney& Money, const LaunderingSim::FSetup& Setup);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadBank(const FSection& Section, const LaunderingSim::FSetup& Setup, LaunderingSim::FMoney& Out, std::string& OutProblem);
}
