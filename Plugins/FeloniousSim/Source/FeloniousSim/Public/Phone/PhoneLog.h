// The phone's log: the texts the phone still shows, which of them have been read, and how each
// order ended.
//
// The server keeps one log for the run. Selling writes to it, and later the story does. Every
// player's phone draws its threads from it, and it is saved (Saving/PhoneSaveSections.h). So a
// guest who joins late, and a game that was closed and opened again, show the same texts, the
// same read marks and the same endings.
//
// It never holds a finished sentence. A text is the row of its line and the raw values that the
// line's {Tokens} need, and each player's own PC writes the sentence when it draws the bubble, in
// that player's language (docs/translation/README.md).
//
// How the game uses it, on the server:
//   1. After every call of the selling model, hand each event to Heard, in order. It opens the
//      card of a new order and ends the card when the order ends. Then, if the event has a line on
//      the phone, pick its row and AddText it, or SendLater what a customer writes once they've
//      weighed a bag at home. For each text that arrives, call DaySim::TextArrived.
//   2. When the clock moves, call Arrive for the texts that were on their way.
//   3. When a player opens a thread, call ReadThread, and give DaySim::ThreadRead what it returns.
//   4. Call MatchOrders after loading, and after anything else that takes orders away without an
//      event, such as an arrest.
//
// Accept and Decline belong to the selling model: they are shown while its order is Texted, and
// the log only keeps what became of it. The browser prototype (Tools/prototype/core/Game.cpp) had
// these rules first.
//
// Everything here is plain C++, so the tests run without Unreal. Nothing here is random.

#pragma once

#include "Economy/EconomyModel.h"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

namespace PhoneSim
{
	using FCents = EconomySim::FCents;
	using FMinute = EconomySim::FMinute;

	// The most texts the phone keeps, all threads together. Every player is sent all of them, and
	// the save holds them, so it is a technical limit and not a balance number.
	inline constexpr std::size_t MostTexts = 60;

	// What a raw value is, so that each PC knows how to write it (docs/translation/README.md, "Filling in
	// the words"). Saved by name.
	enum class EValueKind : std::uint8_t
	{
		Cents,   // whole cents, such as {Rent}
		Minute,  // a minute of the game's clock, such as {Time}
		Day,     // a day's number, such as {RentDay}
		Count,   // any other whole number, such as {MemoryMinutes}
		Grams,   // a weight, such as {Weight}
		Package, // a DT_PackageSizes row, such as {Amount}
		Typed,   // what a player typed, such as {ProductName}
	};
	inline constexpr const char* ValueKindNames[] = { "Cents", "Minute", "Day", "Count", "Grams", "Package", "Typed" };
	static_assert(std::size(ValueKindNames) == static_cast<std::size_t>(EValueKind::Typed) + 1, "every kind needs its name");

	// What one {Token} of a line stands for. Only the value its kind uses counts.
	struct FValue
	{
		std::string Token;                    // without its brackets, such as Time
		EValueKind Kind = EValueKind::Cents;
		std::int64_t Whole = 0;               // Cents, Minute, Day and Count
		float Grams = 0.f;                    // Grams
		std::string Name;                     // Package and Typed
	};

	struct FText
	{
		std::string Thread;         // whose thread it is in: a DT_Characters row, such as Lenny
		FMinute Minute = 0;         // when it arrived
		std::string Table;          // the table its line is in, such as DT_Barks
		std::string Row;            // the line's row, such as Lenny_Order_01. Empty when nobody knows the words any more: draw only the order's card
		std::vector<FValue> Values; // one for each {Token} of the line
		int Order = 0;              // the order it is about, whose card goes under it, or 0
		bool bRead = false;
	};

	// How an order ended. Saved by name.
	enum class EEnding : std::uint8_t
	{
		Open,       // it hasn't: the selling model knows whether it still needs an answer
		Declined,   // you said no
		Missed,     // nobody answered it in time, or the run ended first
		Sold,
		WalkedAway, // they didn't like the price
		GaveUp,     // they knocked and nobody opened
		SentAway,   // you opened, and they left with nothing
		CalledOff,  // they got sick, or won't be coming for some other reason of theirs
		TheyWait,   // you offered them less, and they'd rather wait for the whole bag
	};
	inline constexpr const char* EndingNames[] = { "Open", "Declined", "Missed", "Sold", "WalkedAway", "GaveUp", "SentAway", "CalledOff", "TheyWait" };
	static_assert(std::size(EndingNames) == static_cast<std::size_t>(EEnding::TheyWait) + 1, "every ending needs its name");

	// The card under an order's text.
	struct FCard
	{
		int Order = 0;                 // FOrder::Id
		std::string Customer;          // DT_Customers row
		std::string Package;           // DT_PackageSizes row
		std::string AskedPackage;      // the bigger one they first asked for, once they've taken less. Empty on every other order
		FMinute VisitMinute = 0;       // when they come
		bool bOnCredit = false;        // they asked to pay later
		EEnding Ended = EEnding::Open;
		FCents Price = 0;              // once it ended: what they paid, or owe on credit. With no sale, the price you agreed on, or else what you charged for the bag at that moment
	};

	// Everything the phone remembers. Server only, and saved whole.
	struct FLog
	{
		std::vector<FText> Texts;    // oldest first
		std::vector<FText> OnTheWay; // written, and not there yet: nobody sees these
		std::vector<FCard> Cards;    // the open orders, and the ended ones that a text is still about
	};

	// ---- Texts

	// A text arrives. The caller picked its row and filled in its values. It goes in by its Minute,
	// after any others of that minute. bRead is true for one that arrives in the thread a player is
	// looking at.
	//
	// Above MostTexts the oldest goes, but not one that is unread or whose order is still open while
	// there is another that can. An ended card goes with the last text about it.
	//
	// A number that no save could hold, such as a weight that isn't a number, is set right first,
	// and a text in nobody's thread is left out: nobody could ever read it.
	void AddText(FLog& Log, FText Text);

	// The same for a text that arrives later, at its Minute, such as what a customer thinks of the
	// bag (BagTextDelayGameMinutes in DT_GameRules).
	void SendLater(FLog& Log, FText Text);

	// Lets in every text on its way that is due by Now. Returns how many: the phone lights up for each.
	int Arrive(FLog& Log, FMinute Now);

	// A player looked at a thread, so everything in it is read. Returns how many unread texts are
	// left in the others, for DaySim::ThreadRead.
	int ReadThread(FLog& Log, const std::string& Thread);

	int Unread(const FLog& Log);
	int UnreadIn(const FLog& Log, const std::string& Thread);

	// ---- Orders

	// Hears one event of the selling model. A new order gets a card. An order that ends gets its
	// ending and its price. Any other event changes nothing. PricePerGram is your price right now
	// (FEconomy::PricePerGram), for an order that ends before you ever agreed a price (FEvent::Asked).
	//
	// Whoever leaves the door with nothing GaveUp if nobody opened, and was SentAway if somebody
	// did, however long they were left standing there: the event says which.
	void Heard(FLog& Log, const EconomySim::FEvent& Event, const EconomySim::FSetup& Setup, FCents PricePerGram);

	// Makes the log agree with the orders the selling model has. An open order the log doesn't know
	// gets a card and an entry with no row, so it can still be answered. A card whose order is gone
	// is CalledOff, or Missed if the run is over. An order nobody has texted you about yet stays a
	// secret. Changes nothing when the two agree already.
	void MatchOrders(FLog& Log, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup);

	// The card of an order, or null when no text is about it any more.
	const FCard* FindCard(const FLog& Log, int Order);

	// ---- For the debug room

	// The phone's lines for "fa.Look" (docs/guides/debug-room.md): how full the log is, each thread
	// with its newest text, and every card.
	std::vector<std::string> LookLines(const FLog& Log);
}
