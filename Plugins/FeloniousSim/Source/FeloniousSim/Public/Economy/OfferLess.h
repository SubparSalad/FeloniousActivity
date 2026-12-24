// Offering less by text, in plain C++. The design is Part 1 of
// docs/proposals/cheap-buyer-and-offers.md, and this is its step 1a's rule by itself. The selling
// model asks it (EconomySim::OfferLess), where a preset has bCanOfferLess on. The browser game's
// presets have it (the "Offer less" button on its phone); the PC game's phone has no button yet.
//
// In short: somebody asks for more than you've got, and you offer them a smaller bag. They take
// it, or they wait for the whole one. Nobody buys elsewhere because you offered: that would make
// the button a mistake, since saying no costs nothing (docs/research/exploit-hunt.md).
//
// Nothing here keeps anything or changes anything. Each function is handed what it needs to
// know and gives back what the customer does, as the haggling rules do (Haggle.h).
//
// The dice: one roll decides one offer's answer. The caller takes it from a stream of the
// simulation's own that it saves, so closing the game can't change an answer.
//
// What this leaves to the caller: whether the button is on for this preset, and one offer an
// order. No Unreal headers, like the other models.

#pragma once

#include "Economy/EconomyModel.h"

#include <cstdint>
#include <string>
#include <vector>

namespace OfferLessSim
{
	using EconomySim::FCents;
	using EconomySim::FMinute;

	// The offering part of one row of DT_Customers.
	struct FPerson
	{
		std::string Name;
		float TakesHalfChance = 0.f; // chance they accept half of what they asked
	};

	enum class EAnswer : std::uint8_t
	{
		Takes, // "That'll do": the order becomes the smaller bag
		Waits  // "I'll wait": the order is off, and nothing is lost
	};

	// The chance of a yes to this much of what they asked for: TakesHalfChance for half, in a
	// straight line with the size, and never more than 1. 0 when a number is broken: not real,
	// not above 0, or more offered than asked.
	double TakeChance(const FPerson& Person, float AskedGrams, float OfferedGrams);

	// Their answer. Roll is one number from 0 up to (not including) 1: under the chance of a yes
	// they take it. A broken roll or broken grams give Waits, which costs nobody anything.
	EAnswer Answer(const FPerson& Person, float AskedGrams, float OfferedGrams, double Roll);

	// The sizes there is a button for: those smaller than the one asked for that SpareGrams (bud
	// that isn't promised to anybody) can fill now, the largest first, as indexes into Sizes.
	// Empty when SpareGrams can fill what they asked for, since then you aren't short.
	std::vector<int> SizesToOffer(const std::vector<EconomySim::FPackageSize>& Sizes, int AskedPackage, float SpareGrams);

	// When their answer comes: ReplyMinutes (DT_PhoneContacts) after Now, or right away when
	// that would be after VisitMinute, the time they said they'd knock.
	FMinute AnswerMinute(FMinute Now, int ReplyMinutes, FMinute VisitMinute);

	// What the smaller bag costs, from the price of the one they asked for: the same a gram, to
	// whole dollars like any price. So a small bag out of an ounce goes at the ounce's price a
	// gram. At the dearer small-bag price, offering less on every big order would earn twice as
	// much for the same bud. 0 when a number is broken.
	FCents OfferPrice(FCents AskedPrice, float AskedGrams, float OfferedGrams);

	// How much of their want this answer uses up, where FCustomerState::Urge counts a sale as 1.
	// A smaller bag uses the share of it they got, and waiting uses none. The caller takes it off
	// when it happens: for a yes, at the handover.
	double UrgeUsed(EAnswer Answer, float AskedGrams, float OfferedGrams);
}
