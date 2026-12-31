// What haggling at the door adds to the save (mechanic 16, step 5).
//
// Haggling owns value numbers 200 to 219 (docs/proposals/save-plan.md). It has no section of
// its own: what it keeps belongs to an order or a customer, so it travels as one object at
// number 200 inside theirs, in section 31. Inside that object haggling numbers from 1:
//
//   On an order:
//     1  Dice              the order's one random number (HaggleSim::DiceFor)
//     2  Reason            the row name in DT_HaggleReasons, never its place in the table
//     3  Open              HaggleSim::EOpenOffer as a number: the offer waiting at the door
//     4  Text              HaggleSim::ETextPush as a number
//     5  ReasonTrue
//     6  ByWeight
//     7  TurnedDownExtra
//     8  ShownGrams        what the scale read for the bag on offer (EconomySim::FBag::ShownGrams)
//
//   On a customer:
//     1  RemembersThinBag
//     2  LastGrade         PlantSim::EGrade as a number
//     3  LastScore
//
// A value at its default is left out, and so is an object with nothing in it. So a run that
// never haggled, and every save from before haggling, is written byte for byte as before.
// The numbers are written into save files: never change or reuse one.
//
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Economy/EconomyModel.h"
#include "Saving/SaveFields.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	// Where haggling's object sits, on an order and on a customer alike.
	inline constexpr std::uint16_t HaggleObjectField = 200;

	// Writes haggling's object into an order's or a customer's, if there is anything in it.
	void WriteOrderHaggle(FFieldWriter& Out, const EconomySim::FOrder& Order, const EconomySim::FSetup& Setup);
	void WriteCustomerHaggle(FFieldWriter& Out, const HaggleSim::FCustomerHaggle& Haggle);

	// Reads them back into an order or a customer that still has the defaults. False when the
	// object is damaged, and the caller then refuses the save as it does for its own values.
	//
	// Status is the order's state, which has been checked already. Only a haggling order has an
	// offer waiting. A reason that is no longer in DT_HaggleReasons reads as none (-1), with a
	// note; an open discount without its reason becomes a price over what they usually pay, so
	// they stay at the door, can be answered, and nobody is stuck.
	bool ReadOrderHaggle(const FFieldReader& In, const EconomySim::FSetup& Setup, EconomySim::EOrderStatus Status, EconomySim::FOrder& InOut,
		std::vector<std::string>& OutNotes);
	bool ReadCustomerHaggle(const FFieldReader& In, HaggleSim::FCustomerHaggle& InOut);

	// For a game where the bag stays in the room until it is sold, as in the Unreal room: the same economy, with
	// whoever is haggling at your door back at the moment before they were offered a bag. Save this one, or the bag
	// would be on the order and in the room, and could be sold twice. Their dice and your price stay as they are, so
	// the same bag gets the same offer after a load, and the same answer. The browser game numbers its bags and saves
	// which one was offered, so it saves the haggle as it is.
	EconomySim::FEconomy BeforeTheOffer(EconomySim::FEconomy Economy);
}
