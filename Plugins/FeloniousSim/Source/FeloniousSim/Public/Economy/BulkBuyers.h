// Val, who buys the extra, in plain C++: somebody who takes the bud nobody ordered, at one low
// price, on Saturdays. Demo version 2, part 2 of docs/proposals/cheap-buyer-and-offers.md.
//
// Why she exists: a careful grower ends a fortnight with bud no order asks for. She turns it into
// a little money, and the cost is that it's gone before you know what next week's texts want. She
// only buys product, and she is an adult like everybody who buys (content rules 3 and 5).
//
// A week with her:
//   - Saturday, between TextFirstHour and TextLastHour, she texts, but only with MinSpareGrams of
//     dry bud to spare. Say yes and she knocks that evening, on a quarter hour between
//     VisitFirstHour and VisitLastHour, never within half an hour of a regular's visit.
//   - At the door she holds up a biscuit tin. Pour from any jar, as often as you like, up to
//     MostGramsPerVisit. Nothing is sold until the tin closes: tip it back and nothing happened.
//   - Closing it pays each jar's grams at her price for that jar's bud, added up and rounded
//     down to whole dollars once. So pouring a pinch at a time never earns more.
//   - No answer, "not this week", a door nobody opens or an empty tin: she comes back next
//     Saturday, and it costs nothing.
// The only dice are the minute of her text and of her knock, from a random stream of her own
// that is saved (Saving/BulkBuyerSaveSections.h). Her price is never a roll.
//
// Her price per gram is DT_GameRules' ContactBuysPerGramUSD, times what the bud's score or grade is
// worth to a regular (EconomySim::QualityPriceScale) and never more than 1. So good care is wasted
// on her, and she never beats a regular. Her tin takes only dry bud: fresh bud weighs several
// times what it dries to, and would be paid for by the gram of water.
//
// How the game uses it, on the server:
//   1. NewBuyer when a run starts (or Saving/'s LoadBulkBuyer when one loads).
//   2. After the economy's AdvanceTo, AdvanceTo here with the grams of dry bud nobody has asked
//      for. Her events become a text, a knock, or nothing.
//   3. Answer for her text. At the door, Pour, TipBack and Close on a tin the server holds. The
//      open tin is never saved: close the game mid-pour and the bud is still in the jars.
// With FData::bEnabled off, every call here changes nothing and rolls no dice.
//
// The numbers are in Data/Economy/DT_BulkBuyers.csv. No Unreal headers, like the other models.

#pragma once

#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

#include <cstdint>
#include <vector>

namespace BulkBuyerSim
{
	using EconomySim::FCents;
	using EconomySim::FMinute;

	// The clock's part of the rules, not tuning: she knocks on a quarter hour, as a clock is
	// read, and more than half an hour from any regular's visit.
	inline constexpr FMinute KnockStepMinutes = 15;
	inline constexpr FMinute RegularGapMinutes = 30;

	// One row of DT_BulkBuyers.
	struct FRules
	{
		float FirstDay = 0.f;          // the first day of the run she can come
		float TextFirstHour = 0.f;     // her text comes between these hours
		float TextLastHour = 0.f;
		float VisitFirstHour = 0.f;    // and her knock between these, the last one included
		float VisitLastHour = 0.f;
		float MinSpareGrams = 0.f;     // she only texts with this much to spare
		float MostGramsPerVisit = 0.f; // what the tin holds
		float RefuseBelowSafety = 0.f; // moldy or sprayed bud under this stays in the jar
		float CheapTalkGrams = 0.f;    // used once haggling is built
		float CheapTalkDays = 0.f;     // the same
		float TalkRisk = 0.f;          // used from stage 2
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		bool bEnabled = false;    // DT_GameRules' bBuysExtra, once step 5 adds that column: off in every preset until then
		FCents PaysPerGram = 0;   // DT_GameRules' ContactBuysPerGramUSD: her price for bud worth a regular's full price
		EconomySim::EWeekday Weekday = EconomySim::EWeekday::Saturday; // her day
		FRules Rules;
	};

	enum class EPhase : std::uint8_t
	{
		Idle,    // waiting for her next text
		Texted,  // she asked about tonight
		ToldYes, // she'll knock at VisitMinute
		AtDoor   // on the stairs with her tin, until LeaveMinute
	};

	// Where she is. This is all that is saved of her.
	struct FBuyer
	{
		EPhase Phase = EPhase::Idle;
		FMinute TextMinute = 0;   // her next text, or this week's once it's sent. 0: not planned yet
		FMinute VisitMinute = 0;  // her next knock
		FMinute LeaveMinute = 0;  // at the door: when she gives up
		float LastGrams = 0.f;    // what she took last time
		int LastDay = 0;          // and on which day. 0: she has bought nothing yet
		std::uint64_t RandomState = 0; // her own stream, so she never moves the economy's dice
	};

	enum class EEventType : std::uint8_t
	{
		Texted,  // her Saturday text
		Knocked, // the trolley bumps the door
		Paid,    // the tin closed: Amount for Grams
		Left     // she went with nothing, or never got past the regulars at your door
	};

	struct FEvent
	{
		EEventType Type = EEventType::Texted;
		FMinute Minute = 0;
		FCents Amount = 0;
		float Grams = 0.f;
	};

	using FEvents = std::vector<FEvent>;

	// One container of bud as the server holds it.
	struct FJar
	{
		PlantSim::FBatch* Batch = nullptr;
		const PlantSim::FRules* PlantRules = nullptr; // of the plant it came from
	};

	// What has been poured from one jar, by its place in the list of jars.
	struct FPour
	{
		int Jar = -1;
		double Grams = 0.0;
		const PlantSim::FBatch* Batch = nullptr; // the bud itself, so a list of jars that changed can't sell another jar's
	};

	// The open tin. Never saved.
	struct FTin
	{
		FMinute VisitMinute = 0; // the visit these pours belong to: one from an earlier visit holds nothing
		std::vector<FPour> Pours;
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,          // nobody buys the extra here
		NotAtDoor,    // she isn't at the door
		RegularFirst, // a regular is at the door, and they're served first: she waits on the stairs
		NoSuchJar,
		NoAmount,     // not an amount of bud
		NotEnough,    // the jar hasn't got that much
		NotDry,       // still too damp to sell in any form
		Unsafe,       // moldy, or otherwise under her RefuseBelowSafety
		TinFull,      // it would be more than she takes in a visit
		TooLittle     // the whole tin isn't worth a dollar, so it isn't closed
	};

	// Her at the start of a run, or of a save from before her: due the next time her day comes.
	// Seed is the run's own seed. With her switched off, a blank one, and no dice.
	FBuyer NewBuyer(const FData& Data, const EconomySim::FRules& GameRules, std::uint64_t Seed, FMinute Now);

	// Moves her to the economy's minute: texts, knocks, gives up. Call it after the economy's own
	// AdvanceTo. SpareGrams is the dry bud you hold that no accepted order is waiting for.
	void AdvanceTo(FBuyer& Buyer, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FData& Data, float SpareGrams,
		FEvents& OutEvents);

	// "Come by" (bYes) or "Not this week". False, changing nothing, unless her text is waiting, or
	// when regulars have your door for the whole evening and there's no quarter hour left for her.
	bool Answer(FBuyer& Buyer, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FData& Data, bool bYes);

	// Pours this many grams from a jar into the tin. Nothing leaves the jar until the tin closes,
	// and nothing changes unless it returns Done.
	EResult Pour(FTin& Tin, const FBuyer& Buyer, const EconomySim::FEconomy& Economy, const FData& Data, const std::vector<FJar>& Jars, int Jar,
		float Grams);

	// All of it back in the jars: empties the tin.
	void TipBack(FTin& Tin);

	// The grams in the tin, and what she'd pay for them now: the number on her sticker.
	double GramsIn(const FTin& Tin);
	FCents ValueOf(const FTin& Tin, const EconomySim::FSetup& Setup, const FData& Data, const std::vector<FJar>& Jars);

	// Closes the tin: the grams leave the jars, the cash goes in the jar and the day's money, and
	// she goes until next week. With an empty tin she says so and goes, at no cost. All or
	// nothing: unless it returns Done, the tin, the jars, the cash and she are as they were.
	EResult Close(FTin& Tin, FBuyer& Buyer, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FData& Data,
		const std::vector<FJar>& Jars, FEvents& OutEvents);
}
