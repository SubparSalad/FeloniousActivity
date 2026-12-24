// Pushes for a discount, and bags that are thin or fat, in plain C++. The design is
// docs/mechanics/16-the-price-at-the-door.md, and this is its step 3: the rules by
// themselves. The selling model (EconomyModel) asks them at the door from step 5 on, when a
// preset's bDiscountTries is on.
//
// In short: you agree on a price, and now and then a customer tries for less anyway, with a
// reason that is true or a bluff. And a bag that isn't what they asked for is worth more or
// less than you agreed, if they notice.
//
// Nothing here keeps anything or changes anything. Each function is handed what it needs to
// know and gives back what the customer does, so every rule can be tested on its own.
//
// The dice: every order gets one random number from the selling model's own stream when it is
// planned, and keeps it. DiceFor splits that one number into the rolls below, always in the
// same order. So a reload can't roll again, and there is no second stream to save.
//
// The numbers are in Data/Economy/DT_HaggleReasons.csv, DT_HaggleRules.csv and five columns
// of DT_Customers.csv. No Unreal headers, like the other models.

#pragma once

#include "Economy/RegularsModel.h" // FCents

#include <cstdint>
#include <string>
#include <vector>

namespace HaggleSim
{
	using EconomySim::FCents;

	// Where a reason can be given.
	enum class EWhere : std::uint8_t
	{
		Door,
		Text,
		Either
	};

	// What makes a reason true. Amount, in the same row, says how much of it.
	enum class ETrueWhen : std::uint8_t
	{
		PaydayNear,    // payday is 1 to Amount days away, or they've bought since the last one
		VisitsAtLeast, // they've come to the door Amount times
		BagLooksThin,  // the bag shows it's thin. That gets a word of its own (ThinBagWord), so as a push it's only ever a bluff
		LastBagThin,   // they remember a thin bag
		WorseBud,      // this bud scores Amount points under the last one they got, or a grade under
		OverRoundTen   // the price is Amount dollars or more over a round ten
	};

	// What they offer.
	enum class EOffer : std::uint8_t
	{
		Share,   // the price, less OfferOff of it
		RoundTen // the round ten under the price
	};

	// One row of DT_HaggleReasons.
	struct FReason
	{
		std::string Name; // the row name, such as ShortOnCash
		EWhere Where = EWhere::Either;
		ETrueWhen TrueWhen = ETrueWhen::PaydayNear;
		EOffer Offer = EOffer::Share;
		bool bCanBluff = false; // somebody who bluffs can say it when it isn't true
		float Amount = 0.f;
		float OfferOff = 0.f; // 0 to 1: how much of the price they want off
		float WalkPush = 0.f; // times their WalkAwayChanceAtLimit: the chance they leave if you hold
		float Weight = 0.f;   // how often it's picked against the others that fit
	};

	// The Demo row of DT_HaggleRules.
	struct FRules
	{
		float TextShare = 0.f;      // share of pushes that come by text, right after the yes
		float AfterThinBag = 0.f;   // added to the chance of a push while they remember a thin bag
		float BluffWalkShare = 0.f; // how much of the walk chance is left when it was a bluff
		float CaughtWalkPush = 0.f; // the WalkPush when a bag shows it's thin and you hold
		float MostWalkChance = 0.f; // the walk chance never goes above this
		float FairBagGrams = 0.f;   // on the scale's reading: this close to the size is a fair bag
		float EyeNoticeShare = 0.f; // this much short shows at the door
		float MostExtraShare = 0.f; // more extra than this, and nobody pays for it
		float FullGiftShare = 0.f;  // this much of their usual order as extra, given away, earns the whole FatBagUrge
		float ThinBagUrge = 0.f;    // added to how much they want to buy (1 is one order) when they find out
		float FatBagUrge = 0.f;     // the same, after a gift
		float KindUrge = 0.f;       // the same, after you let them have it for a true reason
		float NamesPriceUpToShare = 0.f; // asked over their most by up to this share of it, they name their price; 0 walks
		float NamedPriceShare = 1.f;     // of their usual price, what they name to someone who asked too much
	};

	// The haggling part of one row of DT_Customers.
	struct FPerson
	{
		std::string Name;
		float DiscountTryChance = 0.f;   // chance a visit that they push although the price suits them
		float BluffShare = 0.f;          // share of those pushes that are a bluff
		float TakesExtraChance = 0.f;    // chance they pay for the extra in a fat bag
		float NoticesAtHomeChance = 0.f; // chance they find out at home about a thin bag that didn't show
		bool bNeverHaggles = false;      // never pushes, never checks: something to notice about a buyer
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		FRules Rules;
		std::vector<FReason> Reasons;
		std::vector<FPerson> People; // same order as EconomySim::FSetup::Customers
		// The debug room's fa.Push: this customer's next push uses this reason, true or not. -1 is nobody.
		int ForcedCustomer = -1;
		int ForcedReason = -1;
	};

	// ---- What an order and a customer keep. Saved by Saving/HaggleSave.h.

	// Which offer is waiting for your answer at the door.
	enum class EOpenOffer : std::uint8_t
	{
		None,      // no offer, or one by the rules from before haggling
		OverUsual, // your price is more than they usually pay
		Final,     // it's more than they'd ever pay for this bud: they named theirs, and it's that or nothing
		Discount,  // a reason from the table
		ThinBag    // the bag shows it's thin: pay for what it weighs
	};

	// The push by text, right after your yes. Nothing makes one before step 9.
	enum class ETextPush : std::uint8_t
	{
		None,
		Waiting, // it wants an answer
		Settled  // it had one, so they won't push again at the door
	};

	// What haggling keeps on an order. All at their defaults: an order from before haggling, or with it switched off.
	struct FOrderHaggle
	{
		std::uint64_t Dice = 0;         // the order's one random number (DiceFor). 0: it keeps the old rules
		int Reason = -1;                // index into FData::Reasons, or -1: none from the table. Saved by the row's name
		EOpenOffer Open = EOpenOffer::None;
		ETextPush Text = ETextPush::None;
		bool bReasonTrue = false;       // FPush::bTrue
		bool bByWeight = false;         // you're charging for what the bag weighs (step 7)
		bool bTurnedDownExtra = false;  // you asked money for the extra and they said no (step 7)
	};

	// What haggling keeps on a customer.
	struct FCustomerHaggle
	{
		bool bRemembersThinBag = false; // until something makes up for it (step 8)
		int LastGrade = -1;             // of the last bud they bought from you. Below 0: not known
		float LastScore = -1.f;         // the same, 0 to 100
	};

	// The rolls of one order, each from 0 up to (not including) 1. A new one goes at the end,
	// or every roll after it would change.
	struct FDice
	{
		double Push = 0.0;   // do they try?
		double Where = 0.0;  // by text or at the door?
		double Bluff = 0.0;  // a true reason or a bluff?
		double Reason = 0.0; // which one?
		double Hold = 0.0;   // if you hold, do they leave?
		double Extra = 0.0;  // do they pay for the extra?
		double Notice = 0.0; // do they find out at home?
	};
	// An order from before haggling has no number (0), and is never asked anything here: it keeps
	// the old rules. So a new order that happens to draw 0 draws again.
	FDice DiceFor(std::uint64_t HaggleDice);

	// What is known about a customer and a price at the moment they could push.
	struct FMoment
	{
		FCents Ask = 0;   // the price you agreed
		FCents Usual = 0; // what they usually pay for as many grams of this bud, and the most they'd go to. By text, of ordinary bud.
		FCents Limit = 0; // by weight, all three go through PriceByWeight, or rounding can put an honest price over their limit
		bool bByText = false;
		bool bFirstOrder = false;
		bool bOnCredit = false;
		bool bAlreadyPushed = false; // by text, for this order
		bool bCouldPushByText = true; // false when no text could bring a push: a deal made in person, or a price that was dear by text
		bool bByWeight = false;      // you're charging for what the bag weighs: only a price that's dear gets a push
		bool bFairBag = true;        // by the scale's reading
		bool bRemembersThinBag = false;
		bool bBoughtSincePayday = false;
		int Forced = -1;      // the debug room's: push with this reason whatever the dice say
		int DaysToPayday = 7; // 0 on the day itself
		int Visits = 0;       // times they've come to the door, this one included
		// The bud in this bag and in the last one they bought. A grade below 0 is not known, and so is a score.
		int Grade = -1;
		int LastGrade = -1;
		float Score = -1.f;
		float LastScore = -1.f;
	};

	// A push, or the lack of one.
	struct FPush
	{
		bool bPushes = false;
		int Reason = -1;       // index into FData::Reasons, or -1: the price is above what they usually pay. Save the row's name, never the index
		bool bTrue = false;    // it's a reason from the table, and not a bluff
		FCents Offer = 0;      // what they'd rather pay
		double WalkPush = 0.0; // for WalkChance, with the bluff already counted
	};

	// How far a price is from their usual one to the most they'd pay: 0 at or below usual, 1 at the limit or above.
	double IntoLimit(FCents Ask, FCents Usual, FCents Limit);

	// The chance of a push at this moment, before asking whether any reason fits.
	double PushChance(const FData& Data, const FPerson& Person, const FMoment& Now);

	// Whether a reason is true right now.
	bool IsTrue(const FReason& Reason, const FMoment& Now);

	// What somebody giving this reason offers. The asking price itself when there's nothing to take off.
	FCents OfferFor(const FReason& Reason, FCents Ask);

	// Whether they push, with which reason and for how much. Asked twice for an order: right after
	// your yes (bByText) and at the door. A price over their limit is the selling model's to settle first.
	FPush PushNow(const FData& Data, const FPerson& Person, const FMoment& Now, const FDice& Dice);

	// The push for one reason, for one that is already chosen: what PushNow does last, and how a
	// loaded game or the debug room gets the same push back. No push when it asks for nothing.
	FPush PushWith(const FData& Data, int Reason, bool bTrue, FCents Ask);

	// The chance they leave if you hold your price. WalkAwayChanceAtLimit is the customer's own, trust included.
	double WalkChance(const FRules& Rules, double WalkAwayChanceAtLimit, double WalkPush);

	enum class EBag : std::uint8_t
	{
		Fair,
		Thin,
		Fat
	};

	// What the label of a bag says, by the scale's reading.
	EBag BagLooks(const FRules& Rules, float OrderedGrams, float ShownGrams);

	// The agreed price, for what the scale says is in the bag, in whole dollars.
	FCents PriceByWeight(FCents Ask, float OrderedGrams, float ShownGrams);

	// Whether a bag is so short that it shows at the door, by its true weight.
	bool ShowsThin(const FRules& Rules, const FPerson& Person, float OrderedGrams, float TrueGrams);

	// What they say to a bag that shows it's thin, when you ask for the agreed price. It isn't a
	// push: there's no reason to pick, no middle, and no roll for whether they say it.
	FPush ThinBagWord(const FRules& Rules, FCents Ask, float OrderedGrams, float ShownGrams);

	// Whether they pay for the extra in a fat bag. Price is PriceByWeight's.
	bool TakesExtra(const FRules& Rules, const FPerson& Person, float OrderedGrams, float ShownGrams, FCents Price,
		FCents BudgetLeft, bool bOnCredit, const FDice& Dice);

	// A bag that changed hands, and how.
	struct FHandover
	{
		float OrderedGrams = 0.f;
		float UsualGrams = 0.f;      // the size they usually order. 0: the same as this one
		float ChargedGrams = 0.f;    // what they paid for: the size, or your scale's reading when you charged by weight
		float TrueGrams = 0.f;
		float ToleranceGrams = 0.f;  // the customer's LightBagToleranceGrams
		bool bSawItWasThin = false;  // they said so at the door, however it ended
		bool bPaidWhatItWeighs = false; // and then paid for what's in it
		bool bLetThemHaveIt = false; // you gave them the price they pushed for
		bool bReasonWasTrue = false; // FPush::bTrue
		bool bTurnedDownExtra = false; // you asked money for the extra, they said no, and you handed it over anyway
	};

	// What happens to the thin bag they may remember.
	enum class EThinBag : std::uint8_t
	{
		Unchanged, // another short one they didn't notice makes up for nothing
		Forgiven,
		Remembered
	};

	struct FAftermath
	{
		bool bFoundOutAtHome = false; // they weighed it: they'll text you about it
		float Urge = 0.f;             // added to how much they want to buy, where 1 is one order. For runs without trust
		float ExtraWantUsed = 0.f;    // extra they paid for uses up their wanting too, on top of the order itself. In every run
		EThinBag ThinBag = EThinBag::Unchanged;
	};
	FAftermath AfterSale(const FRules& Rules, const FPerson& Person, const FHandover& Sale, const FDice& Dice);
}
