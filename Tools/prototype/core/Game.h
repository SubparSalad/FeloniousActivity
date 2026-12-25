// The prototype's game: a one-player server around the real simulation.
//
// The rules are all in the plugin's models (PlantSim, CraftSim, EconomySim, HallwaySim, DaySim).
// This class only does what the server does around them: it keeps the clock, turns a
// player's line of text into the right model calls in the right order, turns what the
// models say happened into texts, knocks and spoken lines, saves, and writes the same
// session log the game will write. Tools/prototype/interface.md is the contract it keeps.
//
//   Game.cpp      the player's commands, the clock, the phone, the door and the night
//   GameView.cpp  what the screens are told
//   GameSave.cpp  saving, loading and the start of a session log
//   BudTalk.cpp   what a harvest is like, what it's worth, and what customers say about it
//   Val.cpp       Val, who buys the extra: her text, her tin at the door
//   Drying.cpp    buds cut wet: the line, the basket, the tray they come down into and the jars
//   Stickers.cpp  the sticker book: the version-one achievements and the product names

#pragma once

#include "Json.h"
#include "Stickers.h"
#include "World.h"

#include "Day/BudStory.h"
#include "Economy/BulkBuyers.h"
#include "Day/DayModel.h"
#include "Growing/CrossBook.h"
#include "Hallway/HallwayEconomy.h"
#include "Playtest/SessionLog.h"
#include "Room/SeatModel.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Proto
{
	inline constexpr const char* BuildName = "prototype"; // in the rules, the save and the session log

	// The save ids of the few things version one has, as the session log and the save name them.
	inline constexpr const char* PotKey = "Pot1";
	inline constexpr const char* StashKey = "Tray1"; // the jar's own tray
	inline constexpr const char* ShelfKey = "Shelf";
	inline constexpr const char* ScaleKey = "Scale";
	inline constexpr const char* BaggieRow = "Baggies_100";
	// The lamp there is, and the DT_GrowSpots rows a pair of them hangs at, left first.
	inline constexpr const char* LampRow = "Lamp_GC75";
	inline constexpr const char* LampHooks[] = { "ClosetHook_PairLeft", "ClosetHook_PairRight" };
	inline constexpr const char* LandlordRow = "Pruitt"; // MGMT on the phone

	enum class EPhase : std::uint8_t
	{
		Title,   // nothing started
		Awake,
		Summary, // asleep: the morning waits for 'wake'
		Evicted  // the run is over
	};

	// A raw value for one {Token} in a line. The page turns it into words.
	struct FValue
	{
		enum class EKind : std::uint8_t
		{
			Cents,
			Minute,
			Weekday,
			Package, // Text holds the DT_PackageSizes row
			Grams,
			Text
		};
		EKind Kind = EKind::Text;
		std::int64_t Whole = 0;
		float Grams = 0.f;
		std::string Text;
	};

	// A line somebody says: the story table's row, and what its tokens need.
	struct FSpoken
	{
		std::string Row;
		std::vector<std::pair<std::string, FValue>> Values;
	};

	// What a line may mention. Only the tokens the line really has are filled from it.
	struct FMention
	{
		int Package = -1;
		FMinute Visit = 0;
		FCents Offer = 0;
		FCents Middle = 0;
		FCents Price = 0;
		float Grams = 0.f;
		std::string Product;
		float HarvestGrams = 0.f;
		FCents PerGram = 0;
	};

	// One text on the phone.
	struct FMessage
	{
		std::string Contact;  // whose thread: a DT_Characters row
		FMinute Minute = 0;   // when it arrives
		FSpoken Said;
		int Order = 0;        // the order card under it, or 0
		bool bRead = false;
		std::string About;    // a text about a bag: the key of the tray it was filled from, for its label
	};

	// An order as the phone remembers it, also after the selling model has let it go.
	struct FOrderCard
	{
		int Id = 0;
		int Customer = -1;    // index into Setup().Customers
		int Package = -1;     // index into Setup().PackageSizes
		FMinute VisitMinute = 0;
		bool bFirstVisit = false;
		FCents Price = 0;     // what you asked for the bag, then what they paid
		std::string Ended;    // how it ended; empty while it's open
	};

	// A tray of loose buds.
	struct FTray
	{
		std::string Key;
		bool bStash = false;   // the jar that was in the closet on day 1
		bool bOnTable = false; // false: still on the closet shelf
		std::string Strain;    // DT_PlantStrains row of what grew it. Empty: the starter's, or the jar
		PlantSim::FBatch Batch;

		FMinute Cut = 0; // when it came off the plant, for its label. 0: not known, or the jar

		// How selling it went, for the harvest's last line. Of it the jar only has what was heard.
		float HarvestGrams = 0.f; // what came off the plant. 0: not known
		float SoldGrams = 0.f;
		FCents Made = 0;
		std::vector<std::string> Heard; // "Kai BudLeafy": who said what about it. Nobody says the same thing twice
		bool bToldLast = false;         // its last line has been in a summary, and read
		bool bTelling = false;          // it has been in one that nobody has read yet: closing the page there doesn't lose it
	};

	// Where one branch of a harvest is, on the drying screen.
	enum class ESpot : std::uint8_t
	{
		Basket,
		Line,
		Lamp,
		Tray
	};

	// One of the branches a harvest shows as. They share their harvest's batch.
	struct FSprig
	{
		ESpot Spot = ESpot::Basket;
		int At = 0; // along the rail, 0 to 1000
		bool bTagged = false;
		float TagGrams = 0.f;
		std::int64_t TagHour = 0; // the game hour it was weighed, counted from the start of the run
	};

	// What only this sitting keeps about a harvest that was cut wet. None of it is saved: after a
	// load the branches are laid out again from what the batch remembers (bOnRail and Touching).
	struct FHarvestLook
	{
		std::vector<FSprig> Sprigs;
		float Poured = 0.f; // grams poured into its jar so far
	};

	// A sealed bag on the table.
	struct FShelfBag
	{
		int Number = 0;        // as this sitting's session log counts them
		bool bStash = false;
		std::string From;      // the key of the tray it was filled from. Empty: from a save that didn't say
		std::string Strain;    // as the tray's
		CraftSim::FBag Bag;
	};

	// What the summary and the nudges need to know since the last summary. The summary's
	// part is the plugin's (DaySim::FDay); the nudges' part is here.
	struct FToday : DaySim::FDay
	{
		bool bNudgedCloset = false;
		bool bNudgedSoil = false;
		bool bNudgedSeed = false;
		bool bNudgedWater = false;
		bool bNudgedBed = false;

		// The nudges that play once a day, by the names the session log uses.
		std::vector<std::pair<const char*, bool*>> Nudges()
		{
			return { { "OpenCloset", &bNudgedCloset }, { "FillPot", &bNudgedSoil }, { "PlantSeed", &bNudgedSeed }, { "FirstWatering", &bNudgedWater },
				{ "GoToBed", &bNudgedBed } };
		}
	};

	// The night's two lines. A line with no row isn't said.
	struct FSummary
	{
		bool bPassedOut = false;
		bool bNoPlant = false; // the plant line is about a dead plant or an empty pot
		FSpoken Money;
		FSpoken Plant;
		std::vector<std::vector<FSpoken>> Harvests; // the last lines of each harvest that sold out today
		FSpoken Pollen; // for the pots of FRun::SeededNews
	};

	// A lesson the goal strip gives once in a run (Lessons.cpp; docs/browser/mobile-game.md, "The strip in the grower's cut").
	enum class ELesson
	{
		Look,  // what they're used to: look closely at the stash jar
		Price, // look at your own bud, then name a price
	};
	constexpr int LessonCount = 2;

	// Where a run stands with one of them.
	struct FLessonMark
	{
		bool bDone = false;   // the step was taken while the line was up. It never comes back
		bool bUp = false;     // its moment has come: the strip says it as soon as nothing goes before it
		bool bHalfway = false; // Price: they have looked at their own bud since the line was read
		FMinute Up = 0;       // when the moment came
		FMinute Shown = -1;   // when the strip first said it. -1: it hasn't
		int Bag = 0;          // Price: the number of the bag it is about
	};

	// One pot, and everything the run holds for it alone. What is not a pot's:
	//   the lamp's height is a lamp's (FRun::LampCm), and the seeds are the closet's supplies;
	//   a hand on the can or the scissors is a player's (FRun::Holds, FRun::TrimStartedMs);
	//   what a harvest remembers goes with its tray (FTray), which outlasts the plant;
	//   the day's notes (FRun::Today) and the sticker book are the run's. Where the notes say "the
	//   plant" they still mean one: step 5 of docs/proposals/lamps-and-gear.md teaches the day more.
	struct FRunPot
	{
		// No pot without a name: two of one name would be saved over each other.
		explicit FRunPot(const char* Name) : Key(Name) {}

		std::string Key; // its save id, as the session log and the save name it
		bool bSoil = false;
		bool bPlanted = false;
		bool bWatered = false; // this plant has had the can at least once
		std::string Strain; // DT_PlantStrains row of the plant in it
		PlantSim::FPlant Plant;
		// Only a plant that flowers by its nights has any, where the rules have them: broken nights
		// can make it seed itself. A plant that flowers by age is its strain's row and nothing more.
		PlantSim::FPlantGenes Genes;
		PlantSim::FPlantLine Line; // what it was bred from and whose pollen reached it. Nothing for a bought plant
		bool bJointSeen = false;   // somebody has had the close look at this plant's joints ('joint')

		// Male flowers that can still be picked: once they have opened it is too late (PickMaleFlowers).
		bool HasFlowersToPick() const { return bPlanted && Plant.bMaleFlowers && Plant.MaleFlowersOpen < 1.f; }

		// The pour in progress into this pot. Whose hand holds the can, and since when it has been
		// still, is the can's: FRun::Holds and FRun::SincePourMs.
		float PouredShare = 0.f;
	};

	// Everything that belongs to one run and one sitting.
	struct FRun
	{
		EPhase Phase = EPhase::Title;
		std::uint64_t Seed = 0;
		int Saves = 0;

		EconomySim::FEconomy Economy; // its Minute is the game's clock

		// The closet
		bool bClosetOpened = false; // the first time. Whether the door is open now is Closet's
		DaySim::FCloset Closet;     // the door, the room's switch and the lamp's dial
		std::map<std::string, std::int32_t> Seeds; // left, by DT_Seeds row. The second packet's row is only here once it has been taken in
		std::map<std::string, std::int32_t> Gear;  // what else they own, by DT_Equipment row: the lamp's timer. The baggies are counted apart
		// Pot1 stands in the middle; Pot2 and on beside it, as many as are owned (FGame::FitCloset).
		std::vector<FRunPot> Pots = { FRunPot(PotKey) };
		int PourPot = 0;  // which pot the can is over, as an index into Pots
		int TrimPot = 0;  // which plant is being cut
		int HeldLamp = 0; // which lamp the hand is on, 0 or 1
		std::int64_t SincePourMs = 0; // how long the can has been still. There is one can, so it isn't a pot's
		bool bCapfulInCan = false; // plant food tipped into the can, to go in with the next pour. Not saved: it costs nothing
		float LampCm = 0.f; // the lamp's height, not a pot's; of two, the left one's
		float Lamp2Cm = 0.f; // the right one's, where there are two

		// The first pot: the one a command means when it names none, and the one the lessons are about.
		FRunPot& ThePot() { return Pots.front(); }
		const FRunPot& ThePot() const { return Pots.front(); }

		// The table
		std::vector<FTray> Trays;
		std::string Tray; // the one being weighed from, or empty
		int Size = 0;     // index into Setup().PackageSizes
		int Baggies = 0;
		CraftSim::FPan Pan;
		CraftSim::FRandom Hands;
		std::vector<FShelfBag> Bags;
		// Names the player has typed. Only a cross they bred takes one; a strain they bought sells under its own.
		std::map<std::string, std::string> CrossNames; // by the cross's key in the book
		std::string ProductName; // the one a run from before breeding typed: it stays with the starter's strain
		PlantSim::FCrossBook Book; // loose seeds planted so far; later the crosses and envelopes (CrossBook.h)
		std::string WantedSex;     // the Sandbox's 'loose male|female', for the next loose seed. Not saved
		std::vector<std::string> SeededNews; // pots pollen reached since the last morning card somebody read
		bool bNaming = false;
		bool bNameRefused = false;
		std::int64_t TrimStartedMs = 0;

		// The phone
		std::vector<FMessage> Texts;    // oldest first
		std::vector<FMessage> OnTheWay; // texts that arrive a little later
		std::vector<FOrderCard> Cards;
		DaySim::FPhone Phone;           // lit, and when it buzzes again
		std::string LastContact;
		CraftSim::FRandom Story;                   // which of a character's lines comes next
		std::map<std::string, std::string> LastRow; // by speaker and situation, so a line doesn't repeat at once

		// What the regulars have told about themselves (docs/story/characters.md, "How you find things out")
		std::vector<std::string> Told; // DT_Barks rows, as they were said: none is said twice
		int ToldDay = 0;               // the game day of the last one: one a day, over everybody

		// What the goal strip has taught
		std::array<FLessonMark, LessonCount> Lessons;
		bool bOwnBudSeen = false; // they have looked closely at a harvest of their own

		// The door
		bool bDoorOpen = false;
		int Caller = 0;                     // the order at the front of the hallway, or 0
		int OfferedBag = 0;                 // the bag on offer while they haggle
		std::vector<HallwaySim::FCue> Knocks;
		std::size_t NextKnock = 0;

		// Val, who buys the extra (Val.cpp). Only Val is saved: the rest is this sitting's.
		BulkBuyerSim::FBuyer Val;
		std::map<std::string, float> ValTin; // grams from each tray's jar, not sold until the tin closes
		EconomySim::FCents ValCents = 0;     // what she'd pay for the tin as it is
		EconomySim::FMinute ValGreeted = 0;  // the visit whose hello has been said

		FToday Today;
		FSummary Summary;
		FStickers Stickers; // the book, and what this run has counted towards it
		SaveSim::FSections Carried; // what the save held that this page doesn't read: every save gives it back as it came (GameSave.cpp)

		// This sitting
		std::string Tester;
		std::string Log;
		std::int64_t SittingMs = 0;
		std::int64_t CarryMs = 0; // real time not yet a whole game minute
		bool bAsleep = false;
		int AwayDay = 0;                       // the last day a text was waiting for a player who had been away
		int BagsNumbered = 0;
		std::map<std::string, FHarvestLook> Drying; // by tray key (Drying.cpp)
		bool bPourLidOff = false;                    // the lid of the jar being poured into

		// Hands still on something: one watering or one lamp move is logged when they let go.
		// Who holds what is nobody's to keep in a save: it is this sitting's.
		SeatSim::FHolds Holds; // the can while it pours, the chain, the trim, the scale, the door

		// The nudges' timers, in real time awake
		int TeachingStep = -1;
		std::int64_t StepMs = 0;
		std::int64_t QuietMs = 0;
		bool bQuietNudged = false;
		std::int64_t StillMs = 0; // how long nothing has happened, for a thought
	};

	class FGame
	{
	public:
		explicit FGame(const FWorld& InWorld);

		// One line of text in, one line of JSON out.
		std::string Call(const std::string& Line);

		// Whether a run is on. A game that was asked to resume a save it can't read has none.
		bool Playing() const { return R.Phase != EPhase::Title; }

		// Says why another game couldn't open a save, and that nothing changed in this one.
		std::string StaysOn(const FGame& Tried);

		// The DT_GameRules row the run in this save plays by, or nothing if the save can't be read.
		static std::string PresetOf(const std::string& SaveText);

	private:
		const FWorld& W;
		FRun R;

		// Who is playing. A game alone is seat 1, and none of this changes anything for it.
		SeatSim::FRoster Roster;
		bool bShared = false; // somebody has joined, so the view says who is here
		int Seat = 1;         // whose command is being answered
		int PriceBy = 0;      // who set the price that stands

		bool Mine(SeatSim::EThing Thing) const { return SeatSim::HasIt(R.Holds, Thing, Seat); }
		bool Held(SeatSim::EThing Thing) const { return SeatSim::Holder(R.Holds, Thing) != 0; }
		std::int64_t CountsAsleepMs() const;
		void Comings(const std::string& Verb, const std::vector<std::string>& Words); // join and leave
		void LetGoOfSeat(int Who); // everything a seat holds, as if they had let go of it
		void SleepIfAllAre();
		std::string RoomJson() const; // who is here, who sleeps and who holds what

		// The answer being put together
		std::string Why;
		FCents HaggledFrom = 0; // what you asked in the haggle being answered, or 0
		FCents WouldPay = 0;    // what they'd pay without a word for the bag being held out, or 0
		std::vector<std::string> Cues;
		std::map<std::string, std::string> Shown; // each part of the view as the page last got it

		const EconomySim::FSetup& Setup() const { return W.Setup(); }
		FMinute Now() const { return R.Economy.Minute; }

		// ---- Game.cpp: what the player does
		void Play(const std::string& Verb, const std::vector<std::string>& Words, const std::string& Rest);
		void PlayAwake(const std::string& Verb, const std::vector<std::string>& Words, const std::string& Rest);
		bool PlayCloset(const std::string& Verb, const std::vector<std::string>& Words);
		bool PlayTable(const std::string& Verb, const std::vector<std::string>& Words, const std::string& Rest);
		bool PlayPhone(const std::string& Verb, const std::vector<std::string>& Words);
		bool PlayDoor(const std::string& Verb, const std::vector<std::string>& Words);

		// Val (Val.cpp)
		bool PlayVal(const std::string& Verb, const std::vector<std::string>& Words);
		void AdvanceVal();
		void ValEvents(const BulkBuyerSim::FEvents& Events);
		void ValSays(const std::string& Situation, bool bAsText);
		void GreetVal();
		void SettleVal();
		bool MakeTin(BulkBuyerSim::FTin& Tin, std::vector<BulkBuyerSim::FJar>& Jars);
		void ValPut(const std::string& Key, const std::string& Amount);
		void ValClose();
		bool ValCanBuy(const FTray& Tray) const;
		bool ValAtDoor() const;
		bool ValExpected() const; // she has been told yes, or is here
		bool ValWaiting() const; // on the stairs, and no regular ahead of her
		float ValSpareGrams() const;
		std::string ValJson() const;
		void Refuse(const std::string& Reason);

		void NewRun(std::uint64_t Seed, const std::string& Tester);
		void Pour(const std::vector<std::string>& Words);
		void MoveLamp(const std::vector<std::string>& Words);
		void StopPouring();    // the pour becomes one watering
		void LetGoOfLamp();    // and the drag one lamp move
		void LetGo()
		{
			StopPouring();
			LetGoOfLamp();
		}
		void Trim(const std::vector<std::string>& Words);
		void Seal();
		void Name(const std::string& Text);
		bool NameIsTaken(const std::string& Name) const;
		void PlantIn(std::size_t Pot, const std::string& Strain, const PlantSim::FPlantGenes& Genes, const PlantSim::FPlantLine& Line);
		void Offer(std::int64_t Number, bool bWeighed = false); // bWeighed: ask for what the bag weighs
		void Answer(EconomySim::EHaggleAnswer How);
		void SettleBag(EconomySim::EOfferResult Result); // sold bags leave the table
		void AnswerText(int OrderId, EconomySim::EHaggleAnswer How); // your answer to a push by text
		void OpenDoor();
		void CloseDoor();

		// ---- Game.cpp: the clock
		void Tick(std::int64_t Ms);
		void StepMinute();
		void Advance(FMinute Minute);
		void HourPassed();
		void Sleep(bool bPassedOut);
		void Wake();
		void CameBack();                       // Away.cpp
		void EndRun();

		// ---- Game.cpp: what the models say happened
		void Handle(const EconomySim::FEvents& Events);
		void HandleOne(const EconomySim::FEvent& Event);
		void UpdateDoor();
		void Greet(int OrderId);
		void Deliver(FMessage Message, bool bQuietly);
		void Buzz(bool bAgain); // the cue: a text nobody has picked the phone up for, or the same text an hour later
		void Nudge(std::int64_t Ms);
		void PlayNudge(const char* Step);
		void ThinkAloud(std::int64_t Ms);
		std::int64_t TunedMs(const char* Row) const { return static_cast<std::int64_t>(W.Tune(Row) * 1000.0); }
		const FBarkRow* NextThought(const std::string& Situation);
		void WritePlantLine();                 // at bedtime
		void WriteMoneyLine(bool bPassedOut); // in the morning

		// ---- Lines
		const FBarkRow* PickBark(const std::string& Speaker, const std::string& Situation);
		FSpoken Fill(const std::string& Row, const std::string& Text, const FMention& Mention) const;
		// Says a character's next line for a situation, wherever its row says it is said.
		void Say(const std::string& Speaker, const std::string& Situation, const FMention& Mention, int OrderId = 0);
		// What a tray or a bag of it is called. A bought strain sells under its own name, and a cross
		// under the one the player gave it, or its parents' until then (rule 11 of your-own-cross.md).
		template <typename TBuds>
		std::string Product(const TBuds& Buds) const { return DaySim::NameOnBag(GivenName(Buds.Strain), StrainTitle(Buds.Strain), W.StashName, Buds.bStash); }
		std::string ProductOnSale() const // the newest harvest's
		{
			const auto Newest = std::find_if(R.Trays.rbegin(), R.Trays.rend(), [](const FTray& Tray) { return !Tray.bStash; });
			const std::string Strain = Newest == R.Trays.rend() ? "" : Newest->Strain;
			return DaySim::NameOnSale(GivenName(Strain), StrainTitle(Strain), W.StashName, Newest != R.Trays.rend());
		}
		// The name a player typed for this product, or nothing. A product is empty for the starter's
		// strain, a DT_PlantStrains row for another bought one, or a cross's key.
		const std::string& GivenName(const std::string& Strain) const
		{
			static const std::string None;
			const auto Named = R.CrossNames.find(Strain);
			return Strain.empty() ? R.ProductName : Named == R.CrossNames.end() ? None : Named->second;
		}
		// The DT_PlantStrains row behind a product: a cross keeps the row of the plant its mother line started with.
		std::string RowOf(const std::string& Strain) const
		{
			std::string Row = Strain;
			// A cross is made of strains that were there before it, so this ends; a damaged book can't make it go round.
			for (std::size_t Steps = 0; Steps <= R.Book.Crosses.size(); ++Steps)
			{
				const PlantSim::FCross* Cross = PlantSim::FindCross(R.Book, Row);
				if (Cross == nullptr)
				{
					break;
				}
				Row = Cross->Mother;
			}
			return Row;
		}

		// ---- Seeds
		const FSeedKind& SeedKind(const std::string& Strain) const
		{
			const FSeedKind* Kind = W.KindOfStrain(RowOf(Strain));
			return Kind == nullptr ? W.Starter() : *Kind; // empty: the starter's. A save with a strain this game doesn't know is refused
		}
		int SeedsOf(const std::string& Row) const
		{
			const auto Found = R.Seeds.find(Row);
			return Found == R.Seeds.end() ? 0 : Found->second;
		}
		int SeedsLeft() const // of every kind
		{
			int Left = 0;
			for (const auto& [Row, Count] : R.Seeds)
			{
				Left += W.KindOfSeed(Row) != nullptr ? Count : 0;
			}
			for (const PlantSim::FEnvelope& Envelope : R.Book.Envelopes)
			{
				Left += Envelope.Seeds - Envelope.Planted;
			}
			return Left;
		}
		bool PacketAtDoor() const { return DaySim::SecondPacketIsHere(W.SecondPacket, Now()) && R.Seeds.count(W.SecondPacket.Strain) == 0; }

		// ---- What people tell you
		// After a sale: perhaps one more line at the door, about the person who bought the bag.
		bool OpenUp(const std::string& Speaker, const FMention& Mention); // whether anything was said
		// The line they would say now: a PersonalRare_ whose moment it is and whose steps above are told, or their next step. Null when all is said.
		const FBarkRow* NextPersonal(const std::string& Speaker);
		bool IsTheMoment(const std::string& When); // what follows PersonalRare_
		bool WasTold(const std::string& Row) const { return std::find(R.Told.begin(), R.Told.end(), Row) != R.Told.end(); }

		// ---- BudTalk.cpp
		bool TellsBuds() const { return Setup().Rules.bPriceFollowsScore; } // in older rules a bud's story moves no price, so none is told
		const FTray* TrayOf(const FShelfBag& Bag) const;
		FTray* TrayOf(const FShelfBag& Bag);
		bool IsNamed(const DaySim::FBudStory& Story, DaySim::EBudCause Cause) const; // it cost enough to be worth a word
		bool NothingToFault(const DaySim::FBudStory& Story, std::initializer_list<DaySim::EBudCause> Causes) const;
		std::string BudJson(const FTray& Tray, int Package, bool bLines) const;
		DaySim::FBudStory StoryOf(const FTray& Tray) const; // wet buds as they will be once dried with care
		bool IsSpoiled(const FTray& Tray) const; // molded, or dried until the smell went
		bool Remark(const std::string& Speaker, FTray& Tray, const std::string& Situation, const FMention& Mention);
		bool RemarkAtDoor(const std::string& Speaker, const FMention& Mention); // whether anything was said
		bool RemarkUnderpriced(const std::string& Speaker, const FMention& Mention, FCents Paid); // whether it was said
		void RemarkLater(const std::string& Speaker, const FMention& Mention, bool bLightBag);
		void BudSold(float Grams, FCents Price);
		void PricedCue(const std::string& Speaker, const char* Result, int Package, FCents Asked, FCents Paid);
		void WriteHarvestLines(); // at bedtime
		std::string LabelJson(const FTray& Tray) const; // the label on a jar: what was done, in the hand of whoever did it

		// ---- Drying.cpp: cut wet, hung, taken down and jarred (DT_PlantRules says whether buds come off wet)
		bool CutsWet() const { return W.PlantRules->WetMoisture > W.PlantRules->SellableMaxMoisture; }
		static bool IsGift(const FTray& Tray);   // the branch the Plumber left: somebody else grew it
		bool IsDamp(const FTray& Tray) const;    // too wet to bag
		bool IsBranchy(const FTray& Tray) const; // shows as branches: in the basket, on the line or damp or dry in the tray
		bool IsHanging(const FTray& Tray) const { return IsBranchy(Tray) && !Tray.bOnTable; }
		float DryWeight(const PlantSim::FBatch& Batch) const; // what it weighs once dry, which is what it is sold by
		bool PlayDrying(const std::string& Verb, const std::vector<std::string>& Words);
		void Clip(const std::vector<std::string>& Words);
		void WeighBranch(const std::vector<std::string>& Words);
		void TakeDown(const std::vector<std::string>& Words);
		void FillJar(const std::vector<std::string>& Words);
		void Lid(const std::vector<std::string>& Words);
		void DryHour();                              // an hour on the line and in the jars
		void GiveBranch();                           // the Plumber's branch arrives
		FMinute BranchMinute() const;                // when it does
		void AddBranches(const FTray& Tray);         // a fresh harvest, all in the basket
		void RebuildBranches();                      // after a load
		void HangAll(const std::string& Clipped);    // tells each hanging batch its rail and how much of it touches
		void JarHarvest(FTray& Tray);                // the whole of it is in: it moves to its jar
		void ClampPour(FTray& Tray);                 // after a bag came out of a half poured tray
		void SettlePanNow();                         // the scale never shows buds that dried away
		bool Touches(const std::string& Key, std::size_t Index) const;
		ESpot SpotOf(const FTray& Tray, const FSprig& Sprig) const; // where the page shows it
		std::pair<FTray*, FSprig*> FindBranch(const std::string& Word);
		int HarvestNumber(const FTray& Tray) const;  // 1 for the run's first harvest: its jar's id
		int BranchesOf(const FTray& Tray) const;
		FTray* PourTray();                           // the harvest in the tray that the next jar takes
		const FTray* PourTray() const;
		int EmptyJar() const;                        // the id of the jar to pour into
		const FTray* JarredHarvest(int Jar) const;
		std::string DryingJson() const;

		// ---- Lessons.cpp
		void UpdateLessons();
		void Saw(const std::string& What, const std::string& Which); // the page says what the player has just been shown
		void LessonUp(ELesson Lesson, int Bag);
		void BagTextRead();
		void OwnBagSealed(int Number);
		bool JarHasBud() const; // the stash jar is on the table with something in it to look at
		void LessonDone(ELesson Lesson);
		FLessonMark& Mark(ELesson Lesson) { return R.Lessons[static_cast<std::size_t>(Lesson)]; }
		const FLessonMark& Mark(ELesson Lesson) const { return R.Lessons[static_cast<std::size_t>(Lesson)]; }
		static const char* LessonName(ELesson Lesson);
		std::string LessonsJson() const;

		// ---- What is true right now
		float PlantHeight() const;                 // the tallest plant's, which is where a lamp stops
		float PlantHeight(std::size_t Pot) const;
		DaySim::FPot Pot(std::size_t Index = 0) const; // a pot as the summary looks at it

		// ---- The closet's pots and lamps (Closet.cpp)
		int LampCount() const { return LampCountOf(R); } // 1, or 2 once a second lamp is owned
		int LampCountOf(const FRun& Run) const;
		std::size_t PotsOwned(const FRun& Run) const;
		float LampHeight(int Lamp) const { return Lamp == 0 ? R.LampCm : R.Lamp2Cm; }
		float LampSide(int Lamp) const;          // where it hangs, to the side of the middle
		float PotSide(std::size_t Pot) const;
		PlantSim::FLight LightOn(std::size_t Pot, bool bLampsOn) const; // what every lamp together gives that pot
		void FitCloset(FRun& Run) const;         // as many pots and lamps as are owned
		void Own(const std::vector<std::string>& Words); // the Sandbox hands out a pot or a lamp
		// Which pot or lamp a command names ("Pot2", "Lamp2"), as an index: 0 when it names none, -1 when there is no such one.
		static int Numbered(const std::vector<std::string>& Words, const char* Prefix, std::size_t Count);
		DaySim::FHours Hours() const; // when it is night, and when nobody stays up any longer
		DaySim::FPhoneRules PhoneRules() const;
		bool RootsSoaked() const; // wetter than the plant likes, for longer than one pour lasts
		PlantSim::FLight LightNow() const; // the first pot's
		float WaterWithPour(std::size_t Pot) const; // a pot's water with the pour in progress; above 1 it runs out of the bottom
		float WaterWithPour() const { return WaterWithPour(static_cast<std::size_t>(R.PourPot)); }
		const FTray* TrayInUse() const;
		FTray* FindTray(const std::string& Key);
		float LooseGrams(const FTray& Tray) const; // without what is on the pan
		const FShelfBag* FindBag(int Number) const;
		FShelfBag* FindBag(int Number);
		FOrderCard* FindCard(int OrderId);
		const FOrderCard* FindCard(int OrderId) const;
		std::string StatusOf(const FOrderCard& Card) const;
		std::string KnockOf(int OrderId) const; // a DT_SoundCaptions row
		FCents PriceOf(int Customer, int Package) const;
		FCents AskOf(const FOrderCard& Card) const;
		int Unread() const;
		bool NothingPending() const;
		// The stage a plant looks to be at, which is all the player is told (GameView.cpp).
		PlantSim::EStage LooksOf(const FRunPot& InPot) const;
		bool HasEnoughForAnOrder() const;
		bool IsNight() const;
		const EconomySim::FOrder* NextVisitor() const;
		bool MattressLit() const;
		// Why each action wouldn't work right now, or nothing if it would.
		// The room's light, and what can't be done without it or behind the closet's shut door.
		bool RoomIsLit() const;
		bool LampIsOn() const { return DaySim::DialHasLampOn(R.Closet, EconomySim::HourOf(Now())); }
		bool OwnsTimer() const;
		std::string WhyNotSee(const std::string& Verb, const std::string& What = "") const;
		std::string Can(const std::string& Verb, const std::string& Why, const std::string& What = "") const { return Why.empty() ? WhyNotSee(Verb, What) : Why; }
		void TurnDial(const std::vector<std::string>& Words);

		// The strain as this one plant has it: its own genes, or its strain's row.
		PlantSim::FStrain StrainOf(const FRunPot& InPot) const;
		PlantSim::FPlantGenes GenesFor(const std::string& Strain, FMinute PlantedAt) const;
		// Breeding (Breeding.cpp, docs/proposals/your-own-cross.md, steps P1 to P4)
		bool HasLooseSeeds() const;              // the run has been given bag seed or regular seed
		bool JointShows(std::size_t Pot) const;  // the pot's plant has started to flower in such a run
		bool IsMalePlant(std::size_t Pot) const; // and it is a male
		PlantSim::FPlantGenes LooseSeed(const FSeedKind& Kind); // the next one out of that packet
		void GiveLooseSeeds();                   // the Sandbox's 'breeding'
		void LookAtJoint(std::size_t Pot);
		void PullMale(std::size_t Pot);
		void MaleAfterHour(std::size_t Pot);     // Plumber's word about a male left in
		void PollenHour();                       // rules 3 and 4: the closet is one air
		bool Texted(const char* Row) const;
		void TextScene(const std::string& Row);  // a scene's lines, as texts, from that row on
		void KeepSeeds(FRunPot& InPot);          // her ripe seeds go in an envelope: call it before the pot forgets her
		void TipEnvelope(const std::string& Lot); // one of too many envelopes is thrown out
		// What a strain is called: its own name, a cross's typed one, or a cross's parents, mother first.
		std::string StrainTitle(const std::string& Strain) const;
		std::string ParentsOf(const std::string& Strain) const; // a cross's parents, also once it has a name
		void BookFamily(const std::string& Product);             // writes them beside its name in the sticker book
		std::vector<FNamedProduct> BredHere() const;             // a Sandbox run's named crosses, which no book keeps
		void SowEnvelope(const std::string& Lot, std::size_t Pot); // Breeding.cpp

		std::string WhyNotSoil(std::size_t Pot = 0) const;
		std::string WhyNotSeed(const std::string& Row, std::size_t Pot = 0) const;
		std::string WhyNotPour(std::size_t Pot = 0) const;
		DaySim::FBudStory TellBudHere(const PlantSim::FBatch& Batch, const std::string& Strain) const;
		std::string WhyNotFeed() const;
		std::string WhyNotCut(std::size_t Pot = 0) const;
		std::string WhyNotClear(std::size_t Pot = 0) const;
		std::string WhyNotStash() const;
		std::string WhyNotWeigh() const;
		std::string WhyNotAdd() const;
		std::string WhyNotSeal() const;
		std::string WhyNotAccept() const;
		std::vector<int> LessSizes(const EconomySim::FOrder& Order) const; // the smaller bags there is an "Offer less" button for

		// ---- The session log
		void Log(SessionSim::FLine Line, FMinute Minute, int Player);
		void Log(const SessionSim::FLine& Line) { Log(Line, Now(), 1); }

		// ---- Cues for the page
		void Cue(const std::string& Json)
		{
			R.StillMs = 0;
			Cues.push_back(Json);
		}
		void SayCue(const FSpoken& Said, const char* Where);

		// ---- GameView.cpp
		std::string Reply();
		std::vector<std::pair<std::string, std::string>> ViewParts() const;
		std::string WholeView() const;
		std::string RulesJson() const;
		std::string TruthJson() const;
		std::string SpokenJson(const FSpoken& Said) const;
		static const char* StageRow(PlantSim::EStage Stage);
		static const char* GradeWord(PlantSim::EGrade Grade); // the DT_GradePrices row

		// ---- GameSave.cpp
		void Saved() { ++R.Saves; }
		SaveSim::FSections Sections() const; // what the game's own save would hold
		std::string SaveText() const;
		std::string StateJson() const;
		FRun Load(const std::string& Text, std::string& OutWhy) const; // the run a save holds, or why it can't be opened
		bool Resume(const std::string& Text, std::string& OutWhy);
		static std::string BookText(const FStickers& Book);          // a sticker book alone, for the page to keep
		std::string BookOf(const std::string& Save) const;           // the one a save holds, "" if it can't be opened
		std::string KeepBook(const std::string& Text, bool bNewRun); // puts a book into the run that is on: "" or why not
		void StartLog();
	};
}
