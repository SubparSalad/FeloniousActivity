// The session log: a text file of what happened in one sitting, one line per
// thing, so a playtest can be read afterwards, timed, and played again through the
// real simulation (Tools/replay-session.sh). Design: docs/playtest/session-log.md.
//
// A line is the real milliseconds since the sitting began, the in-game minute, the
// player (1 is the host, 0 the game itself), what happened, and its details:
//
//   81250 555 1 Grow.Seed.Planted pot=Pot1 strain=ShortNotice rules=VersionOne
//
// There are three sorts of line:
//   - The start: Session.Started, then a copy of every save section as it was at that
//     moment (Session.State), random streams included. The replay begins from those.
//   - What was done to the simulation: a player watered, moved the lamp, put a pinch on
//     the scale or answered a text, or the clock ran the plant an hour on. Every such
//     call into a model gets a line with the exact numbers the server used, because the
//     replay makes the same calls again, in the same order.
//   - What came of it, and what only the game can see. The replay works out the first
//     sort itself and checks it against the log. The second sort (a look at the plant,
//     the closet opening, a nudge) is kept for the report, and any kind the replay
//     doesn't know is kept too, so the shared event list can be logged as it is.
//
// The log is written on the server, stays on the PC that ran the game and holds no
// names: testers go by a label such as F1, and the product name they type is left out.
//
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace SessionSim
{
	// The layout of a line and the meaning of its details. Raise it when either changes,
	// so an old tool says "newer log" instead of misreading one.
	inline constexpr int FormatVersion = 1;

	// The longest a sitting can be, far past any real one. A line whose clock says more is
	// damaged: the replay would play every day up to it. Not balance numbers.
	inline constexpr std::int64_t MostRealMs = 30LL * 24 * 60 * 60 * 1000;  // a month of real time
	inline constexpr std::int64_t MostGameMinutes = 365LL * 24 * 60;        // a year in the game, before or after the first line

	// What happened. These names are written into logs: never change or reuse one.
	namespace Kind
	{
		// The start
		inline constexpr const char* Started = "Session.Started";
		inline constexpr const char* State = "Session.State";

		// What was done to the simulation: replayed
		inline constexpr const char* SeedPlanted = "Grow.Seed.Planted";
		inline constexpr const char* PotCleared = "Grow.Pot.Cleared";
		inline constexpr const char* Watered = "Grow.Plant.Watered";
		inline constexpr const char* LampSet = "Grow.Lamp.Set";
		inline constexpr const char* PlantHours = "Grow.Hours.Passed";
		inline constexpr const char* MaleFlowersPicked = "Grow.MaleFlowers.Picked";
		inline constexpr const char* Harvested = "Grow.Plant.Harvested";
		inline constexpr const char* TrayHours = "Craft.Hours.Passed";
		inline constexpr const char* TrayHung = "Craft.Tray.Hung";         // hung on the line or the lamp's rail, or moved
		inline constexpr const char* TrayJarred = "Craft.Tray.Jarred";     // into its curing jar
		inline constexpr const char* JarLid = "Craft.Jar.Lid";             // lifted or put back
		inline constexpr const char* BranchGiven = "Craft.Branch.Given";   // the Plumber's branch arrived
		inline constexpr const char* GrabAdded = "Craft.Scale.Added";
		inline constexpr const char* GrabTaken = "Craft.Scale.Taken";
		inline constexpr const char* BagSealed = "Craft.Bag.Sealed";
		inline constexpr const char* PriceSet = "Sale.Price.Set";
		inline constexpr const char* OrderAnswered = "Order.Answered";
		inline constexpr const char* LessOffered = "Order.Answered.Less";
		inline constexpr const char* BagOffered = "Sale.Bag.Offered";
		inline constexpr const char* HaggleAnswered = "Sale.Haggle.Answered";
		inline constexpr const char* DoorAnswered = "Visitor.Answered";
		inline constexpr const char* SentAway = "Visitor.SentAway";
		inline constexpr const char* BulkSold = "Sale.Extra.Sold";         // Val closed her tin: what came out of one jar, and the cash for it
		inline constexpr const char* SleepStarted = "Time.Sleep.Started";
		inline constexpr const char* Woke = "Time.Sleep.Ended";
		inline constexpr const char* CameBack = "Time.CameBack"; // away a real day: a planned text is sent ahead

		// What came of it: checked against the replay
		inline constexpr const char* StageChanged = "Grow.Plant.StageChanged";

		// What only the game can see: kept for the report
		inline constexpr const char* PlantChecked = "Grow.Plant.Checked";
		inline constexpr const char* ClosetOpened = "Room.Closet.Opened";
		inline constexpr const char* Nudged = "Teach.Nudge.Played";
	}

	// One line of the log.
	struct FLine
	{
		std::int64_t RealMs = 0;
		// From midnight at the start of day 1, like every other clock. For anything done to the
		// selling model (a price, an answer, a bag) this is that model's own minute, because the
		// replay runs it up to exactly there first.
		std::int64_t GameMinute = 0;
		int Player = 0;              // 1 is the host, 2 and up are guests, 0 is the game itself
		std::string Kind;
		std::vector<std::pair<std::string, std::string>> Details;

		bool Is(const char* InKind) const { return Kind == InKind; }

		FLine& Text(const char* Key, const std::string& Value);
		FLine& Whole(const char* Key, std::int64_t Value);
		FLine& Real(const char* Key, float Value);
		FLine& Flag(const char* Key, bool bValue);
		FLine& Bytes(const char* Key, const SaveSim::FBytes& Value);

		// Each getter returns false, and leaves Out alone, when the detail is missing or
		// isn't that sort of value.
		bool GetText(const char* Key, std::string& Out) const;
		bool GetWhole(const char* Key, std::int64_t& Out) const;
		bool GetReal(const char* Key, float& Out) const;
		bool GetFlag(const char* Key, bool& Out) const;
		bool GetBytes(const char* Key, SaveSim::FBytes& Out) const;
	};

	// ---- Reading and writing ----

	// The line as text, ending in a new line. Append it to the file as it happens.
	std::string Format(const FLine& Line);

	// Reads one line of text back. False, with a problem in plain words, if it isn't one.
	bool Parse(const std::string& Text, FLine& Out, std::string& OutProblem);

	// A whole log, read back.
	struct FLog
	{
		std::vector<FLine> Lines;
		std::vector<int> LineNumbers;      // each line's place in the file, from 1, for messages
		std::vector<std::string> Problems; // lines that couldn't be read; everything else is still there
		bool bCutOff = false;              // the last line was only half written (the game crashed) and was dropped
		bool bReadable = false;            // false: not a session log, or made by a newer game
	};

	FLog ParseLog(const std::string& Text);

	// Numbers with a decimal point, whatever the PC's language, exact enough that reading
	// one back gives the very same float.
	std::string RealToText(float Value);
	bool TextToReal(const std::string& Text, float& Out);

	// ---- The lines, one function per kind, so the game and the replay agree on every detail ----

	// Tester is a label such as F1, never a name.
	FLine Started(const std::string& Build, const std::string& GameRulesRow, const std::string& Tester);
	FLine State(const SaveSim::FSectionId& Id, const SaveSim::FSection& Section);
	bool ReadState(const FLine& Line, SaveSim::FSectionId& OutId, SaveSim::FSection& OutSection);

	// RipenShift is the seed's own roll (PlantSim::RollRipening), so a replay ripens it at the same hour.
	// 0, where the rules have no spread, leaves the line as it always was.
	FLine SeedPlanted(const std::string& Pot, const std::string& StrainRow, const std::string& RulesRow, float RipenShift = 0.f);
	FLine PotCleared(const std::string& Pot);
	// Capfuls is the plant food that was in the can, poured in before the water. None leaves the line as it always was.
	FLine Watered(const std::string& Pot, float PotShare, float Capfuls = 0.f);
	FLine LampSet(const std::string& Pot, const PlantSim::FLamp& Lamp, float HeightAboveSoilCm, bool bOn);
	// The clock ran the plant on: one line per call, with the hours it was given (a night is one line).
	// bLampOn false: a timer had the lamp off. bRoomLight: the room's light reached a plant in a way that counts.
	// Each is only written when it is so, and a line without them means the lamp was on and nothing got in.
	FLine PlantHours(const std::string& Pot, int Hours, bool bLampOn = true, bool bRoomLight = false);
	// Added to an hours line where the pot's light isn't that of one lamp right above it: where the
	// pot stands, where the first lamp hangs and how high, and how wide the lamps spread
	// (Growing/GrowLights.h). Then SecondLamp where two hang. The kind of light is the pot's lamp's.
	void PlacedHours(FLine& Line, float PotSideCm, float SpreadPercent, float LampSideCm, float HeightAboveSoilCm);
	void SecondLamp(FLine& Line, float LampSideCm, float HeightAboveSoilCm);
	FLine MaleFlowersPicked(const std::string& Pot);
	// CleanShare is what the trim mini-game measured; TrimQuality is what the harvest was given.
	FLine Harvested(const std::string& Pot, const std::string& Tray, float CleanShare, float TrimQuality, float GramsCut);
	// The same for a tray of buds. Only if the game runs trays on; buds left alone keep their weight.
	FLine TrayHours(const std::string& Tray, int Hours, float DryingSpeed);
	// Where a tray of buds hangs (PlantSim::HangBatch), its move into a jar and the jar's lid.
	FLine TrayHung(const std::string& Tray, bool bOnRail, float TouchingShare);
	FLine TrayJarred(const std::string& Tray);
	FLine JarLid(const std::string& Tray, bool bOff);
	// A tray with a branch somebody else grew (PlantSim::GiftBranch), in the strain and rules named.
	FLine BranchGiven(const std::string& Tray, const std::string& StrainRow, const std::string& RulesRow, float GramsOnceDry, float Quality);
	// Grams is what the grab really moved.
	FLine Grabbed(const std::string& Scale, const std::string& Tray, CraftSim::EGrab Grab, bool bAdded, float Grams);
	// BagNumber counts the sitting's bags from 1: any already on the shelf at the start come first, in order.
	FLine BagSealed(const std::string& Scale, const std::string& Tray, int BagNumber, const CraftSim::FBag& Bag);
	FLine PriceSet(EconomySim::FCents PricePerGram);
	FLine OrderAnswered(int OrderId, bool bAccept);
	// You texted back a smaller bag than they asked for. Size is its row in DT_PackageSizes, ReplyMinutes how long they take.
	FLine LessOffered(int OrderId, const std::string& Size, int ReplyMinutes);
	FLine BagOffered(int OrderId, int BagNumber, bool bByWeight = false); // bByWeight: asking for what it weighs
	FLine HaggleAnswered(int OrderId, bool bHold);
	// The same for any of the three answers. The third, letting them have it, is written "theirs".
	FLine HaggleAnswered(int OrderId, EconomySim::EHaggleAnswer Answer);
	// The door opened to a knock, for the first time for this order.
	FLine DoorAnswered(int OrderId);
	FLine SentAway(int OrderId);
	FLine BulkSold(const std::string& Tray, float Grams, EconomySim::FCents Paid);
	FLine SleepStarted();
	FLine Woke();
	FLine CameBack();

	FLine StageChanged(const std::string& Pot, PlantSim::EStage Stage);

	// A player looked at the plant for a moment. The game decides what counts as a look.
	FLine PlantChecked(const std::string& Pot);
	FLine ClosetOpened();
	// Nudge is the row or line that played, such as the ones in docs/demo/first-ten-minutes.md.
	FLine Nudged(const std::string& Nudge);

	// The line for something the selling model says happened: a text, a knock, a sale, rent.
	// An event this file has no name for yet becomes Selling.Event with its number, so
	// nothing is lost when the model grows. The line's game minute is the event's own.
	FLine Happened(const EconomySim::FEvent& Event, const EconomySim::FSetup& Setup);

	// The name Happened gives a kind of event, and whether a line is one of those.
	const char* OutcomeName(EconomySim::EEventType Type);
	bool IsSellingOutcome(const FLine& Line);

	const char* GrabName(CraftSim::EGrab Grab);
	bool FindGrab(const std::string& Name, CraftSim::EGrab& Out);
	const char* StageName(PlantSim::EStage Stage);
}
