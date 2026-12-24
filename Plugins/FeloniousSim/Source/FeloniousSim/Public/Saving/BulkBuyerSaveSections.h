// Val, who buys the extra, in the save: section 36, one per save (Economy/BulkBuyers.h). Her next
// text and knock, whether she has texted, been told yes or is at the door and until when she
// waits, what she took last time and when, and her own random stream, so closing the game never
// moves her. The open tin is not saved: close the game mid-pour and the bud is still in the jars.
//
// Closing the tin takes bud out of the jars and puts cash in the jar, so write her section in the
// same action as those: a crash can then never leave the bud and the cash both.
//
// Switched off, the game leaves the section out, so the save of a run without her is the same as
// before. A missing section loads as her being due the next time her day comes, with her stream
// started from the run's own seed: the same old save opened twice gives the same game.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Economy/BulkBuyers.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t BulkBuyerVersion = 1;

	FSection WriteBulkBuyer(const BulkBuyerSim::FBuyer& Buyer);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadBulkBuyer(const FSection& Section, BulkBuyerSim::FBuyer& Out, std::string& OutProblem);

	// Her out of a whole save: her section, or a new one of her if it has none. Seed is the run's
	// seed (FRunInfoSave) and Now the clock's minute. False, with Out as it was, if it's damaged.
	bool LoadBulkBuyer(const FSections& Sections, const BulkBuyerSim::FData& Data, const EconomySim::FRules& GameRules, std::uint64_t Seed,
		std::int64_t Now, BulkBuyerSim::FBuyer& Out, std::string& OutProblem);

	// Puts her section into a save. Switched off, it writes nothing.
	void KeepBulkBuyer(FSections& Sections, const BulkBuyerSim::FData& Data, const BulkBuyerSim::FBuyer& Buyer);
}
