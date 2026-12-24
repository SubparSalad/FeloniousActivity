// Tests for the session log's text: every line reads back exactly, and a crash or a
// damaged line costs that line, never the session. Replaying a whole log is tested
// in WeekPlaythroughTests.cpp, with weeks played by the simulated players.
// Run them with: bash Tools/test-sim.sh

#include "EconomyData.h"
#include "HaggleData.h"
#include "SessionReplay.h"
#include "TestFramework.h"

#include "Playtest/SessionLog.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveSections.h"

#include <clocale>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
	using namespace SessionSim;

	FLine At(FLine Line, std::int64_t RealMs, std::int64_t GameMinute, int Player = 1)
	{
		Line.RealMs = RealMs;
		Line.GameMinute = GameMinute;
		Line.Player = Player;
		return Line;
	}

	bool SameLine(const FLine& A, const FLine& B)
	{
		return A.RealMs == B.RealMs && A.GameMinute == B.GameMinute && A.Player == B.Player && A.Kind == B.Kind && A.Details == B.Details;
	}

	bool SameBits(float A, float B)
	{
		return std::memcmp(&A, &B, sizeof(float)) == 0;
	}

	std::string SmallLog()
	{
		return Format(At(Started("test build", "VersionOne", "T1"), 0, 420))
			+ Format(At(SeedPlanted("Pot1", "ShortNotice", "VersionOne"), 81250, 555))
			+ Format(At(Watered("Pot1", 0.35f), 120000, 612));
	}

	const EconomySim::FSetup& Setup()
	{
		static const SimTest::FEconomyData Loaded = []
		{
			const char* Root = std::getenv("SIM_REPO_ROOT");
			return SimTest::LoadEconomyData(std::string(Root ? Root : ".") + "/Data", "VersionOne");
		}();
		return Loaded.Setup;
	}
}

SIM_TEST("session log: a line is plain text a person can read, and reads back exactly")
{
	const FLine Line = At(SeedPlanted("Pot1", "ShortNotice", "VersionOne"), 81250, 555);
	const std::string Text = Format(Line);
	EXPECT_TRUE(Text == "81250 555 1 Grow.Seed.Planted pot=Pot1 strain=ShortNotice rules=VersionOne\n", "the line reads: " + Text);
	FLine Back;
	std::string Problem;
	EXPECT_TRUE(Parse(Text, Back, Problem), Problem);
	EXPECT_TRUE(SameLine(Line, Back), "the line came back the same");
}

SIM_TEST("session log: every line the game writes keeps its wording, so old logs stay readable")
{
	CraftSim::FBag Bag;
	Bag.TargetGrams = 3.5f;
	Bag.ShownGrams = 3.5f;
	Bag.TrueGrams = 3.465f;
	const std::pair<FLine, const char*> Lines[] = {
		{ Started("a1b2c3d", "VersionOne", "T1"), "Session.Started format=1 build=a1b2c3d rules=VersionOne tester=T1" },
		{ State({ 2, "" }, { 1, { 0x00, 0xAB } }), "Session.State section=2 key= version=1 data=00ab" },
		{ SeedPlanted("Pot1", "ShortNotice", "VersionOne"), "Grow.Seed.Planted pot=Pot1 strain=ShortNotice rules=VersionOne" },
		{ PotCleared("Pot1"), "Grow.Pot.Cleared pot=Pot1" },
		{ Watered("Pot1", 0.35f), "Grow.Plant.Watered pot=Pot1 amount=0.35" },
		{ LampSet("Pot1", { 0.35f, 40.f, 25.f }, 52.5f, true), "Grow.Lamp.Set pot=Pot1 height=52.5 on=yes light=0.35 best=40 burn=25" },
		{ PlantHours("Pot1", 9), "Grow.Hours.Passed pot=Pot1 hours=9" },
		{ PlantHours("Pot1", 1, false, true), "Grow.Hours.Passed pot=Pot1 hours=1 lamp=no lit=yes" },
		{ MaleFlowersPicked("Pot1"), "Grow.MaleFlowers.Picked pot=Pot1" },
		{ Harvested("Pot1", "Tray1", 0.9f, 0.95f, 23.4f), "Grow.Plant.Harvested pot=Pot1 tray=Tray1 clean=0.9 trim=0.95 grams=23.4" },
		{ TrayHours("Tray1", 1, 1.f), "Craft.Hours.Passed tray=Tray1 hours=1 drying=1" },
		{ TrayHung("Tray2", true, 0.5f), "Craft.Tray.Hung tray=Tray2 rail=yes touching=0.5" },
		{ TrayJarred("Tray2"), "Craft.Tray.Jarred tray=Tray2" },
		{ JarLid("Tray2", false), "Craft.Jar.Lid tray=Tray2 off=no" },
		{ BranchGiven("Branch1", "ShortNotice", "GrowersCut", 3.5f, 0.75f), "Craft.Branch.Given tray=Branch1 strain=ShortNotice rules=GrowersCut grams=3.5 quality=0.75" },
		{ Grabbed("Scale1", "Tray1", CraftSim::EGrab::Pinch, true, 0.5f), "Craft.Scale.Added scale=Scale1 tray=Tray1 grab=pinch grams=0.5" },
		{ Grabbed("Scale1", "Tray1", CraftSim::EGrab::Crumb, false, 0.1f), "Craft.Scale.Taken scale=Scale1 tray=Tray1 grab=crumb grams=0.1" },
		{ BagSealed("Scale1", "Tray1", 2, Bag), "Craft.Bag.Sealed scale=Scale1 tray=Tray1 bag=2 target=3.5 shown=3.5 grams=3.465" },
		{ PriceSet(1100), "Sale.Price.Set cents=1100" },
		{ OrderAnswered(4, true), "Order.Answered order=4 accept=yes" },
		{ BagOffered(4, 2), "Sale.Bag.Offered order=4 bag=2" },
		{ LessOffered(4, "Eighth", 2), "Order.Answered.Less order=4 size=Eighth reply=2" },
		{ HaggleAnswered(4, true), "Sale.Haggle.Answered order=4 answer=hold" },
		{ HaggleAnswered(4, false), "Sale.Haggle.Answered order=4 answer=middle" },
		{ HaggleAnswered(4, EconomySim::EHaggleAnswer::LetThemHaveIt), "Sale.Haggle.Answered order=4 answer=theirs" },
		{ DoorAnswered(4), "Visitor.Answered order=4" },
		{ SentAway(4), "Visitor.SentAway order=4" },
		{ BulkSold("Tray1", 12.5f, 5000), "Sale.Extra.Sold tray=Tray1 grams=12.5 cents=5000" },
		{ SleepStarted(), "Time.Sleep.Started" },
		{ Woke(), "Time.Sleep.Ended" },
		{ CameBack(), "Time.CameBack" },
		{ StageChanged("Pot1", PlantSim::EStage::Flowering), "Grow.Plant.StageChanged pot=Pot1 stage=flowering" },
		{ PlantChecked("Pot1"), "Grow.Plant.Checked pot=Pot1" },
		{ ClosetOpened(), "Room.Closet.Opened" },
		{ Nudged("thirsty"), "Teach.Nudge.Played nudge=thirsty" },
	};
	for (const auto& [Line, Expected] : Lines)
	{
		const std::string Text = Format(Line);
		EXPECT_TRUE(Text == std::string("0 0 0 ") + Expected + "\n", "the line reads: " + Text);
	}
}

SIM_TEST("session log: spaces, equals signs, new lines, percent signs and accents in a detail survive")
{
	FLine Line = At(FLine(), 5, 6);
	Line.Kind = "Room.Note.Read";
	const std::string Awkward = "a b=c%20\nd\te\r \xC3\xA9";
	Line.Text("text", Awkward).Text("empty", "");
	const std::string Text = Format(Line);
	EXPECT_TRUE(Text.find('\n') == Text.size() - 1, "still one line");
	FLine Back;
	std::string Problem;
	EXPECT_TRUE(Parse(Text, Back, Problem), Problem);
	std::string Read;
	EXPECT_TRUE(Back.GetText("text", Read) && Read == Awkward, "the awkward text came back");
	EXPECT_TRUE(Back.GetText("empty", Read) && Read.empty(), "an empty detail came back empty");
}

SIM_TEST("session log: every float reads back bit for bit, so a replay pours exactly what the player poured")
{
	std::uint32_t Bits = 0x12345678u;
	int Wrong = 0;
	for (int Index = 0; Index < 300000; ++Index)
	{
		Bits = Bits * 1664525u + 1013904223u;
		float Value = 0.f;
		std::memcpy(&Value, &Bits, sizeof(Value));
		if (!std::isfinite(Value))
		{
			continue;
		}
		float Back = -1.f;
		Wrong += TextToReal(RealToText(Value), Back) && SameBits(Value, Back) ? 0 : 1;
	}
	EXPECT_TRUE(Wrong == 0, std::to_string(Wrong) + " floats changed on the way");
	for (const float Value : { 0.f, 0.1f, 0.35f, 80.f, 1.f / 3.f, 16777216.f, std::numeric_limits<float>::max(), std::numeric_limits<float>::min(),
			std::numeric_limits<float>::denorm_min() })
	{
		float Back = -1.f;
		EXPECT_TRUE(TextToReal(RealToText(Value), Back) && SameBits(Value, Back), "came back different: " + RealToText(Value));
	}
	float Kept = 7.f;
	for (const char* NotANumber : { "", "-", ".", "nan", "inf", "1,5", "1.5x", "1e", "0x10", " 1", "1e999" })
	{
		EXPECT_TRUE(!TextToReal(NotANumber, Kept) && Kept == 7.f, std::string("not a number: '") + NotANumber + "'");
	}
	FLine Line;
	Line.Kind = Kind::Watered;
	Line.Real("amount", std::numeric_limits<float>::quiet_NaN());
	EXPECT_TRUE(!Line.GetReal("amount", Kept) && Kept == 7.f, "a pour that isn't a real number is written down but never read as a number");
}

SIM_TEST("session log: a PC set to a language with decimal commas writes the same log")
{
	const std::string Before = std::setlocale(LC_NUMERIC, nullptr);
	const char* Changed = nullptr;
	for (const char* Name : { "de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "fr_FR.utf8" })
	{
		Changed = Changed ? Changed : std::setlocale(LC_NUMERIC, Name);
	}
	EXPECT_TRUE(RealToText(0.5f) == "0.5", "one half is written " + RealToText(0.5f));
	float Back = 0.f;
	EXPECT_TRUE(TextToReal("0.5", Back) && Back == 0.5f, "one half reads back");
	std::setlocale(LC_NUMERIC, Before.c_str());
	std::printf("    %s\n", Changed ? "checked with decimal commas switched on" : "no such language on this PC, so checked with decimal points only");
}

SIM_TEST("session log: a detail that is missing or of the wrong sort is refused and leaves the caller's value alone")
{
	const FLine Line = Watered("Pot1", 0.35f);
	std::int64_t Whole = 9;
	float Real = 9.f;
	bool bFlag = true;
	std::string Text = "kept";
	SaveSim::FBytes Bytes = { 1 };
	EXPECT_TRUE(!Line.GetWhole("amount", Whole) && Whole == 9, "0.35 isn't a whole number");
	EXPECT_TRUE(!Line.GetReal("nothing", Real) && Real == 9.f, "a missing number");
	EXPECT_TRUE(!Line.GetFlag("pot", bFlag) && bFlag, "Pot1 isn't yes or no");
	EXPECT_TRUE(!Line.GetText("nothing", Text) && Text == "kept", "a missing text");
	EXPECT_TRUE(!Line.GetBytes("pot", Bytes) && Bytes.size() == 1, "Pot1 isn't bytes");
	FLine Big;
	Big.Whole("low", std::numeric_limits<std::int64_t>::min()).Whole("high", std::numeric_limits<std::int64_t>::max()).Text("over", "9223372036854775808");
	EXPECT_TRUE(Big.GetWhole("low", Whole) && Whole == std::numeric_limits<std::int64_t>::min(), "the smallest whole number");
	EXPECT_TRUE(Big.GetWhole("high", Whole) && Whole == std::numeric_limits<std::int64_t>::max(), "the biggest whole number");
	EXPECT_TRUE(!Big.GetWhole("over", Whole), "one past the biggest is refused, not wrapped around");
}

SIM_TEST("session log: a crash mid-line loses that line and nothing before it, wherever it lands")
{
	const std::string Whole = SmallLog();
	const std::size_t FirstLine = Whole.find('\n') + 1;
	for (std::size_t Length = FirstLine; Length <= Whole.size(); ++Length)
	{
		const std::string Cut = Whole.substr(0, Length);
		const FLog Log = ParseLog(Cut);
		std::size_t WholeLines = 0;
		for (const char Character : Cut)
		{
			WholeLines += Character == '\n' ? 1 : 0;
		}
		EXPECT_TRUE(Log.bReadable && Log.Problems.empty(), "a cut at byte " + std::to_string(Length) + " still reads");
		EXPECT_TRUE(Log.Lines.size() == WholeLines, "a cut at byte " + std::to_string(Length) + " keeps every whole line");
		EXPECT_TRUE(Log.bCutOff == (Cut.back() != '\n'), "a cut at byte " + std::to_string(Length) + " is noticed");
	}
}

SIM_TEST("session log: a damaged line in the middle is named, and the rest is kept")
{
	const std::string Whole = SmallLog();
	const std::size_t Second = Whole.find('\n') + 1;
	const std::string Damaged = Whole.substr(0, Second) + "81250 oops 1 Grow.Seed.Planted\n" + "# a note to self\n\n" + Whole.substr(Second);
	const FLog Log = ParseLog(Damaged);
	EXPECT_TRUE(Log.bReadable, "still a log");
	EXPECT_TRUE(Log.Lines.size() == 3, "every good line is kept");
	EXPECT_TRUE(Log.Problems.size() == 1 && Log.Problems[0].find("line 2") != std::string::npos, "the bad line is named");
	EXPECT_TRUE(Log.LineNumbers.size() == 3 && Log.LineNumbers[1] == 5, "line numbers count notes and blank lines, as a text editor does");
}

SIM_TEST("session log: a line whose clock can't be from this sitting is named and left out, so nothing plays for a thousand years")
{
	const std::string Whole = SmallLog();
	const std::size_t Second = Whole.find('\n') + 1;
	const std::string Biggest = std::to_string(std::numeric_limits<std::int64_t>::max());
	// The real time, then the game minute: at the top of their range, and just too far.
	for (const std::string& Clock : { Biggest + " 555", "81250 " + Biggest, std::string("81250 100000000000000"), std::string("81250 2880000000"),
			std::to_string(MostRealMs + 1) + " 555", "81250 " + std::to_string(420 + MostGameMinutes + 1) })
	{
		const FLog Log = ParseLog(Whole.substr(0, Second) + Clock + " 1 Room.Closet.Opened\n" + Whole.substr(Second));
		EXPECT_TRUE(Log.bReadable && Log.Lines.size() == 3, "the rest is kept when a line says " + Clock);
		EXPECT_TRUE(Log.Problems.size() == 1 && Log.Problems[0].find("line 2") != std::string::npos, "and that line is named: " + Clock);
	}
	// A very long sitting is still a sitting.
	const FLog Long = ParseLog(Whole + std::to_string(MostRealMs) + " " + std::to_string(420 + MostGameMinutes) + " 1 Room.Closet.Opened\n");
	EXPECT_TRUE(Long.Lines.size() == 4 && Long.Problems.empty(), "a month of real time and a year in the game are let through");

	// A late sitting in a long run is fine, but the first line sets what the others are held to, so it has a limit too.
	const auto StartingAt = [&Whole, Second](const std::string& Clock) { return Clock + Whole.substr(Whole.find(" 1 Session.Started"), Second - Whole.find(" 1 Session.Started")); };
	EXPECT_TRUE(ParseLog(StartingAt("0 14400000")).bReadable, "ten thousand days in");
	for (const std::string& Clock : { "0 " + Biggest, Biggest + " 0", std::string("0 100000000000000") })
	{
		const FLog Log = ParseLog(StartingAt(Clock));
		EXPECT_TRUE(!Log.bReadable && Log.Lines.empty() && Log.Problems.size() == 1, "a log can't begin at " + Clock);
	}
	// And a line from years before the start is no better than one from years after it.
	const FLog Early = ParseLog(StartingAt("0 14400000") + "5 0 1 Room.Closet.Opened\n");
	EXPECT_TRUE(Early.Lines.size() == 1 && Early.Problems.size() == 1, "a line from ten thousand days before the start is left out");
}

SIM_TEST("session log: something that isn't a session log, or comes from a newer game, is refused with a reason")
{
	EXPECT_TRUE(!ParseLog("").bReadable, "an empty file");
	EXPECT_TRUE(!ParseLog("hello\nthere\n").bReadable, "some other file");
	const FLog Headless = ParseLog(Format(At(Watered("Pot1", 0.35f), 0, 420)));
	EXPECT_TRUE(!Headless.bReadable && !Headless.Problems.empty(), "a log without its first line");
	FLine Newer = Started("later build", "VersionOne", "T1");
	for (auto& [Key, Value] : Newer.Details)
	{
		Value = Key == "format" ? std::to_string(FormatVersion + 1) : Value;
	}
	const FLog Refused = ParseLog(Format(Newer));
	EXPECT_TRUE(!Refused.bReadable && !Refused.Problems.empty() && Refused.Problems[0].find("newer") != std::string::npos, "a newer log says so");
}

SIM_TEST("session log: two sittings joined in one file are told apart, not played as one")
{
	const std::string One = SmallLog();
	const FLog Log = ParseLog(One + One);
	EXPECT_TRUE(Log.bReadable && Log.Lines.size() == 3, "the first sitting is read whole");
	EXPECT_TRUE(Log.Problems.size() == 1 && Log.Problems[0].find("line 4") != std::string::npos, "and the line where the second begins is named");
}

SIM_TEST("session log: a save section goes into the log and comes out the same")
{
	SaveSim::FClockSave Clock;
	Clock.GameMinutes = 4321;
	const SaveSim::FSectionId Id{ SaveSim::Section::Clock, "a key with spaces" };
	const SaveSim::FSection Section = SaveSim::WriteClock(Clock);
	FLine Back;
	std::string Problem;
	EXPECT_TRUE(Parse(Format(State(Id, Section)), Back, Problem), Problem);
	SaveSim::FSectionId IdBack;
	SaveSim::FSection SectionBack;
	EXPECT_TRUE(ReadState(Back, IdBack, SectionBack) && IdBack == Id && SectionBack == Section, "the section came back");
	EXPECT_TRUE(!ReadState(Watered("Pot1", 1.f), IdBack, SectionBack), "a watering isn't a section");
	FLine Odd = Back;
	for (auto& [Key, Value] : Odd.Details)
	{
		Value = Key == "data" ? Value.substr(1) : Value;
	}
	EXPECT_TRUE(!ReadState(Odd, IdBack, SectionBack), "half a byte is refused");
}

namespace
{
	// The newest kind of selling event. A kind added to EconomySim::EEventType stops this
	// from compiling until it is listed here, so the test below can't miss it.
	EconomySim::EEventType LastSellingEvent()
	{
		using EType = EconomySim::EEventType;
		EType Last = EType::OrderTexted;
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wswitch"
		for (int Type = 0; Type <= 255; ++Type)
		{
			switch (static_cast<EType>(Type))
			{
			case EType::OrderTexted: case EType::OrderDeclined: case EType::OrderExpired: case EType::VisitorArrived:
			case EType::VisitorLeft: case EType::HaggleStarted: case EType::SaleCompleted: case EType::WalkedAway:
			case EType::RentReminder: case EType::BillPaid: case EType::BillMissed: case EType::Evicted: case EType::DayEnded:
			case EType::WaitingAtDoor: case EType::Tipped: case EType::CreditRepaid: case EType::Referred:
			case EType::Remembered: case EType::StoppedTexting: case EType::GotSick:
			case EType::PreRollsSold: case EType::OfferedLess: case EType::OfferAnswered:
			case EType::ExtraTurnedDown: case EType::PushSettled:
				Last = static_cast<EType>(Type);
				break;
			}
		}
#pragma GCC diagnostic pop
		return Last;
	}
}

SIM_TEST("session log: every selling event has a name of its own, and a new one is never lost")
{
	std::set<std::string> Names;
	const int Known = static_cast<int>(LastSellingEvent()) + 1;
	for (int Type = 0; Type < Known; ++Type)
	{
		EconomySim::FEvent Event;
		Event.Type = static_cast<EconomySim::EEventType>(Type);
		Event.Minute = 1234;
		const FLine Line = Happened(Event, Setup());
		EXPECT_TRUE(Line.Kind.find("Selling.Event") == std::string::npos, "event " + std::to_string(Type) + " has a name");
		EXPECT_TRUE(Line.GameMinute == 1234, "the line happened when the event did");
		EXPECT_TRUE(IsSellingOutcome(Line) && Line.Is(OutcomeName(Event.Type)), "the line is known as something that came of selling");
		Names.insert(Line.Kind);
	}
	EXPECT_TRUE(static_cast<int>(Names.size()) == Known, "no two events share a name");
	EXPECT_TRUE(!IsSellingOutcome(OrderAnswered(4, true)) && !IsSellingOutcome(ClosetOpened()), "what a player did isn't something that came of it");
	EconomySim::FEvent Later;
	Later.Type = static_cast<EconomySim::EEventType>(200);
	std::int64_t Number = 0;
	const FLine Line = Happened(Later, Setup());
	EXPECT_TRUE(Line.Is("Selling.Event") && Line.GetWhole("number", Number) && Number == 200, "an event from a later version keeps its number");

	EconomySim::FEvent Sale;
	Sale.Type = EconomySim::EEventType::SaleCompleted;
	Sale.OrderId = 4;
	Sale.Customer = 0;
	Sale.Amount = 3500;
	Sale.Grams = 3.46f;
	const FLine Sold = Happened(Sale, Setup());
	std::int64_t Cents = 0;
	float Grams = 0.f;
	std::string Who;
	EXPECT_TRUE(Sold.GetText("customer", Who) && Who == Setup().Customers[0].Name, "a sale names the regular by row");
	EXPECT_TRUE(Sold.GetWhole("cents", Cents) && Cents == 3500 && Sold.GetReal("grams", Grams) && Grams == 3.46f, "and says what was paid for how much");

	// Version 3: a bag handed over on credit isn't cash, and a memory says what it was.
	Sale.bOnCredit = true;
	bool bCredit = false;
	EXPECT_TRUE(Happened(Sale, Setup()).GetFlag("credit", bCredit) && bCredit, "a sale on credit says so");
	EconomySim::FEvent Memory;
	Memory.Type = EconomySim::EEventType::Remembered;
	Memory.Customer = 0;
	Memory.TrustEvent = EconomySim::ETrustEvent::LightBag;
	Memory.TrustChange = -0.1;
	std::string What;
	float Trust = 0.f;
	const FLine Remembered = Happened(Memory, Setup());
	EXPECT_TRUE(Remembered.GetText("memory", What) && What == EconomySim::TrustEventName(Memory.TrustEvent), "a memory says what it was");
	EXPECT_TRUE(Remembered.GetReal("trust", Trust) && Trust == -0.1f, "and what it did to their trust");
}

// Haggling is off in every table, so this sitting turns it on for itself. It starts late on day 1:
// the orders after that are planned while it plays, and draw their haggling numbers then.
SIM_TEST("session log: letting them have it, and a silence that holds your price, play back the same")
{
	namespace Econ = EconomySim;
	const char* Root = std::getenv("SIM_REPO_ROOT");
	SessionReplay::FTables Tables = SessionReplay::LoadTables(Root ? Root : ".", "VersionOne");
	Econ::FSetup& Selling = Tables.Selling.Setup;
	Selling.Rules.bDiscountTries = true;
	Selling.Haggle = SimTest::LoadHaggleData(std::string(Root ? Root : ".") + "/Data", 1).Data;
	for (const std::string& Problem : Econ::ValidateSetup(Selling))
	{
		EXPECT_TRUE(false, Problem);
	}

	Econ::FEvents Events;
	Econ::FEconomy Economy = Econ::NewEconomy(Selling, Selling.Rules.WakeUpHour * Econ::MinutesPerHour, 1, Events);
	Econ::AdvanceTo(Economy, Selling, 23 * Econ::MinutesPerHour, Events);
	Econ::SetPricePerGram(Economy, Selling, 1050); // more than some usually pay, so they push

	std::int64_t RealMs = 0;
	std::string Text;
	const auto Write = [&](FLine Line, int Player)
	{
		Text += Format(At(std::move(Line), RealMs += 1000, Economy.Minute, Player));
	};
	Write(Started("test build", "VersionOne", "T1"), 0);
	for (const SaveSim::FChange& Change : SaveSim::EconomyChanges(SaveSim::WriteEconomy(Economy, Selling)))
	{
		Write(State(Change.Id, Change.Section), 0);
	}
	// A shelf of bags, two of every size, again and again.
	SaveSim::FBagsSave Shelf;
	for (int Number = 0; Number < 60; ++Number)
	{
		SaveSim::FBagSave Bag;
		Bag.Bag.TargetGrams = Selling.PackageSizes[static_cast<std::size_t>(Number) % Selling.PackageSizes.size()].Grams;
		Bag.Bag.TrueGrams = Bag.Bag.TargetGrams;
		Bag.Bag.ShownGrams = Bag.Bag.TargetGrams;
		Shelf.Bags.push_back(Bag);
	}
	Write(State({ SaveSim::Section::Bags, "" }, SaveSim::WriteBags(Shelf)), 0);

	std::vector<bool> Sold(Shelf.Bags.size(), false);
	std::map<int, std::size_t> Shown; // the bag each haggle is over
	int LetThem = 0;
	int Silent = 0; // haggles nobody answered
	int SilentSales = 0;
	const auto Heard = [&](const Econ::FEvents& New)
	{
		for (const Econ::FEvent& Event : New)
		{
			Write(Happened(Event, Selling), 0);
			if (Event.Type == Econ::EEventType::SaleCompleted && Shown.count(Event.OrderId) == 1)
			{
				Sold[Shown[Event.OrderId]] = true;
				SilentSales += Event.Line == Econ::ELine::HeldPays ? 1 : 0;
			}
		}
	};
	for (int Step = 0; Step < 24 * 30 && !Economy.bEvicted; ++Step)
	{
		Economy.Cash = std::max<Econ::FCents>(Economy.Cash, 0);
		Events.clear();
		Econ::AdvanceTo(Economy, Selling, Economy.Minute + 30, Events);
		Heard(Events);
		const std::vector<Econ::FOrder> Open = Economy.Orders;
		for (const Econ::FOrder& Order : Open)
		{
			Events.clear();
			if (Order.Status == Econ::EOrderStatus::Texted)
			{
				Write(OrderAnswered(Order.Id, true), 1);
				Econ::AnswerOrder(Economy, Selling, Order.Id, true, Events);
				Heard(Events);
			}
			else if (Order.Status == Econ::EOrderStatus::AtDoor)
			{
				std::size_t Bag = 0;
				while (Bag < Shelf.Bags.size() && (Sold[Bag] || Shelf.Bags[Bag].Bag.TrueGrams != Selling.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams))
				{
					++Bag;
				}
				if (Bag == Shelf.Bags.size())
				{
					continue;
				}
				Write(BagOffered(Order.Id, static_cast<int>(Bag) + 1), 1);
				Shown[Order.Id] = Bag;
				const Econ::EOfferResult Result = Econ::OfferBag(Economy, Selling, Order.Id, Econ::BagForSale(Shelf.Bags[Bag].Bag), Events);
				Heard(Events);
				// Every other haggle: their price at once. The rest: nobody says a word.
				if (Result == Econ::EOfferResult::Haggling && (LetThem + Silent) % 2 == 0)
				{
					Events.clear();
					Write(HaggleAnswered(Order.Id, Econ::EHaggleAnswer::LetThemHaveIt), 1);
					Econ::AnswerHaggle(Economy, Selling, Order.Id, Econ::EHaggleAnswer::LetThemHaveIt, Events);
					Heard(Events);
					++LetThem;
				}
				else if (Result == Econ::EOfferResult::Haggling)
				{
					++Silent;
				}
			}
		}
	}
	EXPECT_TRUE(LetThem > 0 && SilentSales > 0, "both happened: " + std::to_string(LetThem) + " let have it, " + std::to_string(SilentSales) + " of "
		+ std::to_string(Silent) + " silences paid");

	const SessionReplay::FReplay Again = SessionReplay::Play(ParseLog(Text), Tables);
	EXPECT_TRUE(Again.bPlayed && Again.Problems.empty(), Again.Problems.empty() ? "it played" : Again.Problems.front());
	EXPECT_TRUE(Again.DifferenceCount == 0, Again.Differences.empty() ? "no differences" : Again.Differences.front());
	EXPECT_TRUE(Again.Economy.Cash == Economy.Cash, "the same money in the jar");
	EXPECT_TRUE(Again.Facts.LetThemHaveIt == LetThem && Again.Facts.MetInMiddle == 0 && Again.Facts.HeldPrice == 0,
		"the third answer is counted as itself, and a silence as no answer");
	EXPECT_TRUE(Again.Bags.size() == Sold.size(), "every bag is there");
	for (std::size_t Bag = 0; Bag < std::min(Sold.size(), Again.Bags.size()); ++Bag)
	{
		EXPECT_TRUE(Again.Bags[Bag].bSold == Sold[Bag], "bag " + std::to_string(Bag + 1) + " is sold in one and not the other");
	}
}
