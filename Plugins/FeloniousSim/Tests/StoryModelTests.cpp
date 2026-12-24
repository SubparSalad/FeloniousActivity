// The line picker (Story/LinePicker.h): made-up lines for each rule, then the shipped
// DT_Barks.csv, to see that version one never has to show a brace or say a line twice running.

#include "PlantData.h"
#include "TestFramework.h"

#include "Story/LinePicker.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

using StorySim::ETrustLevel;
using StorySim::EValueKind;
using StorySim::FFacts;
using StorySim::FLine;
using StorySim::FLineBook;
using StorySim::FMoment;
using StorySim::FSaid;
using StorySim::FSlot;

namespace
{
	FLine Row(const char* Name, const char* Situation, const char* Text, const char* Channel = "Text", int Version = 1, const char* Slice = "")
	{
		return { Name, "Kai", Situation, Channel, Text, Version, Slice };
	}

	FMoment About(const char* Situation)
	{
		FMoment Moment;
		Moment.Speaker = "Kai";
		Moment.Situation = Situation;
		return Moment;
	}

	// Which rows come out over a spread of rolls, each from a book that has said nothing yet.
	std::set<std::string> Heard(const std::vector<FLine>& Lines, const FMoment& Moment)
	{
		std::set<std::string> Rows;
		for (int Step = 0; Step < 100; ++Step)
		{
			FLineBook Book(Lines, 6, "");
			Rows.insert(Book.Say(Moment, Step / 100.0).Row);
		}
		return Rows;
	}

	std::vector<FLine> ShippedLines()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		const SimTest::FCsvTable Table = SimTest::ReadCsv(std::string(Root ? Root : ".") + "/Data/Story/DT_Barks.csv");
		std::vector<FLine> Lines;
		const int Name = SimTest::ColumnIndex(Table, "Name");
		const int Speaker = SimTest::ColumnIndex(Table, "Speaker");
		const int Situation = SimTest::ColumnIndex(Table, "Situation");
		const int Channel = SimTest::ColumnIndex(Table, "Channel");
		const int Text = SimTest::ColumnIndex(Table, "Line");
		const int Version = SimTest::ColumnIndex(Table, "Version");
		const int Slice = SimTest::ColumnIndex(Table, "Slice");
		if (std::min({ Name, Speaker, Situation, Channel, Text, Version, Slice }) < 0)
		{
			return Lines;
		}
		const auto Cell = [](const std::vector<std::string>& Cells, int Index)
		{
			return static_cast<std::size_t>(Index) < Cells.size() ? Cells[static_cast<std::size_t>(Index)] : std::string();
		};
		for (const std::vector<std::string>& Cells : Table.Rows)
		{
			Lines.push_back({ Cell(Cells, Name), Cell(Cells, Speaker), Cell(Cells, Situation), Cell(Cells, Channel), Cell(Cells, Text),
				std::atoi(Cell(Cells, Version).c_str()), Cell(Cells, Slice) });
		}
		return Lines;
	}

	// Every fact the picker knows how to hand on.
	FFacts Everything()
	{
		FFacts Facts;
		Facts.Package = "Quarter";
		Facts.Visit = 600;
		Facts.WindowStart = 630;
		Facts.WindowEnd = 660;
		Facts.Day = 2;
		Facts.RentDay = 7;
		Facts.Offer = 3000;
		Facts.Middle = 3500;
		Facts.Price = 4000;
		Facts.Rent = 16000;
		Facts.PerGram = 900;
		Facts.Grams = 6.5f;
		Facts.RememberedGrams = 6.f;
		Facts.RememberedMinutes = 40;
		Facts.ProductName = "Kevin";
		return Facts;
	}

	// The situation a moment asks for: the row's, without the ending the picker adds by itself.
	std::string Plain(std::string Situation)
	{
		for (const char* Ending : { "_Wary", "_Loyal", "_Again", "_First" })
		{
			const std::string Suffix = Ending;
			if (Situation.size() > Suffix.size() && Situation.compare(Situation.size() - Suffix.size(), Suffix.size(), Suffix) == 0)
			{
				Situation.erase(Situation.size() - Suffix.size());
			}
		}
		return Situation;
	}
}

SIM_TEST("Story lines: the same line is never said twice running, unless it is the only one")
{
	const std::vector<FLine> Lines = { Row("A", "Order", "a"), Row("B", "Order", "b"), Row("C", "Order", "c") };
	FLineBook Book(Lines, 1, "");
	for (const double Roll : { 0.0, 0.5, 0.999999 })
	{
		Book.Forget();
		std::string Last;
		for (int Time = 0; Time < 20; ++Time)
		{
			const std::string Said = Book.Say(About("Order"), Roll).Row;
			EXPECT_TRUE(!Said.empty() && Said != Last, "a new line each time, at roll " + SimTest::Num(Roll));
			Last = Said;
		}
	}
	EXPECT_TRUE(Heard(Lines, About("Order")) == (std::set<std::string>{ "A", "B", "C" }), "every line can come up");

	// With one line there is nothing else to say, so it's said again. Forgetting starts over.
	FLineBook One({ Row("A", "Order", "a") }, 1, "");
	EXPECT_TRUE(One.Say(About("Order"), 0.5).Row == "A" && One.Say(About("Order"), 0.5).Row == "A", "an only line repeats");
	Book.Forget();
	EXPECT_TRUE(Book.Say(About("Order"), 0.0).Row == "A", "nothing said yet, so the first row can come first again");
}

SIM_TEST("Story lines: each moment remembers its own last line")
{
	FLineBook Book({ Row("A", "Order", "a"), Row("B", "Order", "b"), Row("C", "Thanks", "c"), Row("D", "Thanks", "d") }, 1, "");
	const std::string First = Book.Say(About("Order"), 0.0).Row;
	Book.Say(About("Thanks"), 0.0);
	EXPECT_TRUE(Book.Say(About("Order"), 0.0).Row != First, "a thank-you in between doesn't make an order line repeat");

	// Nor does somebody else's order, or the same one asked for on another channel.
	FLineBook Two({ Row("A", "Order", "a"), Row("B", "Order", "b"), Row("C", "Order", "c", "Door"), Row("D", "Order", "d", "Door"),
		{ "E", "Lenny", "Order", "Text", "e", 1, "" }, { "F", "Lenny", "Order", "Text", "f", 1, "" } }, 1, "");
	FMoment Texted = About("Order");
	Texted.Channel = "Text";
	FMoment AtTheDoor = About("Order");
	AtTheDoor.Channel = "Door";
	FMoment Other = Texted;
	Other.Speaker = "Lenny";
	EXPECT_TRUE(Two.Say(Texted, 0.0).Row == "A", "the first text");
	Two.Say(AtTheDoor, 0.0);
	Two.Say(Other, 0.0);
	EXPECT_TRUE(Two.Say(Texted, 0.0).Row == "B", "the next text is still another one");
}

SIM_TEST("Story lines: a broken roll still picks, and still does not repeat")
{
	FLineBook Book({ Row("A", "Order", "a"), Row("B", "Order", "b") }, 1, "");
	for (const double Roll : { -1.0, 1.0, 7.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity() })
	{
		Book.Forget();
		EXPECT_TRUE(Book.Say(About("Order"), Roll).Row == "A", "a broken roll takes the first row");
		EXPECT_TRUE(Book.Say(About("Order"), Roll).Row == "B", "and still doesn't repeat it");
	}
}

SIM_TEST("Story lines: wary, loyal, come-again and first-time lines go to the moment that fits")
{
	const std::vector<FLine> Lines = { Row("Plain", "Order", "a"), Row("Wary", "Order_Wary", "b"), Row("Loyal", "Order_Loyal", "c"),
		Row("Again", "Order_Again", "d"), Row("Met", "BudLoose", "e"), Row("Met1", "BudLoose_First", "f"), Row("Hi", "Thanks", "g") };

	EXPECT_TRUE(Heard(Lines, About("Order")) == (std::set<std::string>{ "Plain" }), "a first visit hears the plain line");
	FMoment Moment = About("Order");
	Moment.bBeenBefore = true;
	EXPECT_TRUE(Heard(Lines, Moment) == (std::set<std::string>{ "Plain", "Again" }), "an _Again line joins from the second visit");
	Moment.Feeling = ETrustLevel::Wary;
	EXPECT_TRUE(Heard(Lines, Moment) == (std::set<std::string>{ "Wary" }), "a wary regular is wary");
	Moment.Feeling = ETrustLevel::Loyal;
	EXPECT_TRUE(Heard(Lines, Moment) == (std::set<std::string>{ "Loyal" }), "a loyal one is loyal");

	const std::vector<FLine> Few = { Row("Plain", "Order", "a"), Row("Again", "Order_Again", "b"), Row("Wary", "Order_Wary", "{Debt}"),
		Row("First", "Order_First", "c"), Row("Loyal", "Order_Loyal", "d") };
	FMoment First = About("Order");
	First.bFirstTime = true;
	First.Feeling = ETrustLevel::Loyal;
	EXPECT_TRUE(Heard(Few, First) == (std::set<std::string>{ "First" }), "the first time comes before how they feel");
	FMoment NoNumber = About("Order");
	NoNumber.Feeling = ETrustLevel::Wary;
	EXPECT_TRUE(Heard(Few, NoNumber) == (std::set<std::string>{ "Plain" }), "a wary line nobody can fill leaves the plain one");
	FMoment Regular = About("Order");
	Regular.bBeenBefore = true;
	Regular.Feeling = ETrustLevel::Loyal;
	EXPECT_TRUE(Heard({ Few[0], Few[1] }, Regular) == (std::set<std::string>{ "Plain", "Again" }), "no loyal lines: the plain ones, old friends' too");

	FMoment Thanks = About("Thanks");
	Thanks.Feeling = ETrustLevel::Loyal;
	EXPECT_TRUE(Heard(Lines, Thanks) == (std::set<std::string>{ "Hi" }), "with no loyal line, the plain one");

	FMoment Bud = About("BudLoose");
	EXPECT_TRUE(Heard(Lines, Bud) == (std::set<std::string>{ "Met" }), "seen before: their own way of putting it");
	Bud.bFirstTime = true;
	EXPECT_TRUE(Heard(Lines, Bud) == (std::set<std::string>{ "Met1" }), "the first time: said plainly");
}

SIM_TEST("Story lines: only the preset's rows, on the channel asked for, and never what people tell once")
{
	const std::vector<FLine> Lines = { Row("One", "Order", "a"), Row("Three", "Order", "b", "Text", 3), Row("Cut", "Order", "c", "Text", 4, "GrowersCut"),
		Row("Door", "Order", "d", "Door"), { "Other", "Lenny", "Order", "Text", "e", 1, "" }, Row("Told", "Personal", "f"),
		Row("Rare", "PersonalRare_RentDay", "g"), Row("Quiet", "Quiet_Morning", "h"), Row("Share", "Sharing_Half", "i") };
	const auto Names = [](const FLineBook& Book, const FMoment& Moment)
	{
		std::vector<std::string> Found;
		for (const FLine* Line : Book.Candidates(Moment))
		{
			Found.push_back(Line->Row);
		}
		return Found;
	};
	const FLineBook One(Lines, 1, "");
	EXPECT_TRUE(Names(One, About("Order")) == (std::vector<std::string>{ "One", "Door" }), "version one hears version one");
	EXPECT_TRUE(Names(FLineBook(Lines, 3, ""), About("Order")) == (std::vector<std::string>{ "One", "Three", "Door" }), "version three hears its own too");
	EXPECT_TRUE(Names(FLineBook(Lines, 1, "GrowersCut"), About("Order")) == (std::vector<std::string>{ "One", "Cut", "Door" }), "a listed slice comes early");

	FMoment AtTheDoor = About("Order");
	AtTheDoor.Channel = "Door";
	EXPECT_TRUE(Names(One, AtTheDoor) == (std::vector<std::string>{ "Door" }), "a channel can be asked for");

	FLineBook Book(Lines, 6, "");
	EXPECT_TRUE(Book.Say(About("Personal"), 0.5).Row.empty(), "what people tell you is never drawn at random");
	EXPECT_TRUE(Book.Say(About("PersonalRare_RentDay"), 0.5).Row.empty(), "nor the rare ones");
	EXPECT_TRUE(Book.Say(About("Quiet_Morning"), 0.5).Row.empty() && Book.Say(About("Sharing_Half"), 0.5).Row.empty(), "nor the others told in order");
	EXPECT_TRUE(Book.Say(About("Nothing"), 0.5).Row.empty(), "nobody has a line for this");
	EXPECT_TRUE(One.Find("Told") != nullptr && One.Find("Three") == nullptr, "rows are found by name, if in play");
}

SIM_TEST("Story lines: a line with a token nobody can fill is not picked")
{
	const std::vector<FLine> Lines = { Row("Bare", "Order", "hey"), Row("Full", "Order", "{Amount} at {Time}. {Amount}!"),
		Row("Memory", "Order", "last one was {MemoryWeight}") };
	FMoment Moment = About("Order");
	EXPECT_TRUE(Heard(Lines, Moment) == (std::set<std::string>{ "Bare" }), "with no facts, only a line without tokens");

	FFacts Facts;
	Facts.Visit = 1234;
	Facts.Package = "Quarter";
	Moment.Values = StorySim::ValuesOf(Facts);
	EXPECT_TRUE(Heard(Lines, Moment) == (std::set<std::string>{ "Bare", "Full" }), "a line about a bag nobody remembers stays unsaid");

	FLineBook Book({ Lines[1] }, 1, "");
	const FSaid Said = Book.Say(Moment, 0.0);
	EXPECT_TRUE(Said.Values.size() == 2, "one value for each token, however often the line uses it");
	if (Said.Values.size() == 2)
	{
		EXPECT_TRUE(Said.Values[0].Token == "Amount" && Said.Values[0].Kind == EValueKind::Package && Said.Values[0].Name == "Quarter", "the bag");
		EXPECT_TRUE(Said.Values[1].Token == "Time" && Said.Values[1].Kind == EValueKind::Minute && Said.Values[1].Whole == 1234, "the time");
	}

	// A system that knows a token the facts don't adds it itself.
	FLineBook Owed({ Row("Debt", "Order", "you owe {Debt}") }, 1, "");
	EXPECT_TRUE(Owed.Say(Moment, 0.0).Row.empty(), "not without the debt");
	Moment.Values.push_back({ "Debt", EValueKind::Cents, 50000, 0.f, {} });
	EXPECT_TRUE(Owed.Say(Moment, 0.0).Row == "Debt", "with it");
}

SIM_TEST("Story lines: each fact is handed on as its own kind of value")
{
	const std::vector<StorySim::FValue> Values = StorySim::ValuesOf(Everything());
	const std::map<std::string, std::tuple<EValueKind, std::int64_t, float, std::string>> Expected = {
		{ "Amount", { EValueKind::Package, 0, 0.f, "Quarter" } }, { "BagWeight", { EValueKind::Package, 0, 0.f, "Quarter" } },
		{ "ProductName", { EValueKind::Typed, 0, 0.f, "Kevin" } }, { "Time", { EValueKind::Minute, 600, 0.f, "" } },
		{ "WindowStart", { EValueKind::Minute, 630, 0.f, "" } }, { "WindowEnd", { EValueKind::Minute, 660, 0.f, "" } },
		{ "OnDay", { EValueKind::Count, 2, 0.f, "" } }, { "RentDay", { EValueKind::Day, 7, 0.f, "" } },
		{ "OfferPrice", { EValueKind::Cents, 3000, 0.f, "" } }, { "MiddlePrice", { EValueKind::Cents, 3500, 0.f, "" } },
		{ "Price", { EValueKind::Cents, 4000, 0.f, "" } }, { "Rent", { EValueKind::Cents, 16000, 0.f, "" } },
		{ "PerGram", { EValueKind::Cents, 900, 0.f, "" } }, { "MemoryMinutes", { EValueKind::Count, 40, 0.f, "" } },
		{ "Weight", { EValueKind::Grams, 0, 6.5f, "" } }, { "MemoryWeight", { EValueKind::Grams, 0, 6.f, "" } } };
	EXPECT_TRUE(Values.size() == Expected.size(), "one value for each token the facts know");
	for (const StorySim::FValue& Value : Values)
	{
		const auto Found = Expected.find(Value.Token);
		EXPECT_TRUE(Found != Expected.end() && Found->second == std::make_tuple(Value.Kind, Value.Whole, Value.Grams, Value.Name), "the value of " + Value.Token);
	}
	EXPECT_TRUE(StorySim::ValuesOf(FFacts()).empty(), "no facts, no values");
}

SIM_TEST("Story lines: a filled-in word takes a capital only where the speaker would write one")
{
	const auto Capitals = [](const char* Line)
	{
		std::string Marks;
		for (const FSlot& Slot : StorySim::SlotsOf(Line))
		{
			Marks += Slot.bCapital ? '1' : '0';
		}
		return Marks;
	};
	EXPECT_TRUE(Capitals("{Amount} please. {Amount}! And {Amount}") == "110", "at the start and after a full stop, not mid-sentence");
	EXPECT_TRUE(Capitals("u left me on read. ME. {Amount} {Time}?") == "00", "Kai never uses one, even when shouting");
	EXPECT_TRUE(Capitals("{Amount} {Time}") == "00", "a line with no capitals of its own takes none");
	EXPECT_TRUE(Capitals("MGMT. {RentDay}.") == "1", "a shouting landlord does");
	EXPECT_TRUE(Capitals("Ready? {Amount}! {Time}") == "11", "a question mark and a shout end a sentence too");
	EXPECT_TRUE(Capitals("Sure... {Amount}\n{Time} then") == "10", "a new line alone doesn't start a sentence");
	EXPECT_TRUE(Capitals("Broken {Amount") == "", "a token that never closes isn't one");
}

SIM_TEST("Story lines: every version one moment in DT_Barks has a line with all its values, and no repeats")
{
	const std::vector<FLine> Lines = ShippedLines();
	FLineBook Book(Lines, 1, "");
	const std::vector<StorySim::FValue> Values = StorySim::ValuesOf(Everything());

	std::set<std::tuple<std::string, std::string, std::string>> Moments;
	for (const FLine& Line : Lines)
	{
		const bool bToldInOrder = Line.Situation == "Personal" || Line.Situation.rfind("PersonalRare_", 0) == 0
			|| Line.Situation.rfind("Quiet_", 0) == 0 || Line.Situation.rfind("Sharing_", 0) == 0;
		if (Line.Version == 1 && !bToldInOrder)
		{
			Moments.insert({ Line.Speaker, Plain(Line.Situation), Line.Channel });
		}
	}
	EXPECT_GT(Moments.size(), 50u, "version one's moments were read from DT_Barks");

	int Draws = 0;
	for (const auto& [Speaker, Situation, Channel] : Moments)
	{
		FMoment Moment;
		Moment.Speaker = Speaker;
		Moment.Situation = Situation;
		Moment.Channel = Channel;
		Moment.Values = Values;
		Moment.bBeenBefore = true;
		const std::size_t Choices = Book.Candidates(Moment).size();
		std::string Last;
		for (int Time = 0; Time < 30; ++Time)
		{
			const FSaid Said = Book.Say(Moment, (Time * 37 % 100) / 100.0);
			const FLine* Line = Book.Find(Said.Row);
			const std::string What = Speaker + " " + Situation + " " + Channel;
			EXPECT_TRUE(Line != nullptr, "a line for " + What);
			if (Line == nullptr)
			{
				break;
			}
			EXPECT_TRUE(Choices < 2 || Said.Row != Last, "a new line for " + What);
			std::set<std::string> Tokens;
			for (const FSlot& Slot : StorySim::SlotsOf(Line->Text))
			{
				Tokens.insert(Slot.Token);
			}
			EXPECT_TRUE(Said.Values.size() == Tokens.size(), "every token of " + Said.Row + " has its value");
			Last = Said.Row;
			++Draws;
		}
	}
	EXPECT_GT(Draws, 1500, "lines drawn");
}
