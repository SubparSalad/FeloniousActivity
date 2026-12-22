// The places in the save: section 65, what the players rent and own around town, what they
// owe on it, and the clean pay a bank would look at (Property/PropertyModel.h). One per save:
// everyone in the host's run shares the places. The first release with a place past the studio
// is stage 3 of the roadmap; until then the game leaves this section out, and a missing
// section loads as the studio and nothing else (PropertySim::NewProperty).
//
// Places are saved by their DT_Properties row name and rooms by the names in PropertyModel.h.
// A place whose row is gone is left out, with what was owed on it. If it was home, home is the
// studio again. Rents, prices and how long a landlord waits are tuning numbers: they come from
// the data tables when the game loads. What a loan costs a week is saved, because it was agreed.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Property/PropertyModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t PropertyVersion = 1;

	// PlaceNames: the row names of DT_Properties, in the order of PropertySim::FData::Places.
	FSection WriteProperty(const PropertySim::FProperty& Property, const std::vector<std::string>& PlaceNames);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadProperty(const FSection& Section, const std::vector<std::string>& PlaceNames, PropertySim::FProperty& Out, std::string& OutProblem);
}
