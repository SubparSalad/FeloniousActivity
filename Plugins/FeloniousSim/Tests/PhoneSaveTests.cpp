// The phone's log in the save (Saving/PhoneSaveSections.h): section 4.
//
// That each value of it comes back, changed one at a time, is checked for every section at once in
// SaveCoverageTests.cpp. Here:
//   - weeks of the real selling model, and of the phone alone, end the same with the game closed
//     and opened again all along;
//   - a damaged section, or one cut off anywhere, is refused with a message and changes nothing;
//   - an answer is saved with the order it is about, so a crash never leaves the two out of step;
//   - a save from before the phone was kept opens, and its open orders can still be answered.

#include "EconomyData.h"
#include "PhonePlays.h"
#include "SaveCoverageLists.h"
#include "SaveSamples.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Phone/PhoneLog.h"
#include "Saving/DaySaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <tuple>
#include <vector>

using namespace SaveSim;
using EconomySim::EOrderStatus;
using PhoneSim::EEnding;
using PhoneSim::FCard;
using PhoneSim::FLog;
using PhoneSim::FText;
using SimTest::Difference;
namespace Play = SimTest::PlayPhone;

// A whole run, so that two of them can be compared.
template <>
struct SimTest::TSavedStruct<SimTest::PlayPhone::FRun>
{
	static constexpr bool bListed = true;
	static constexpr const char* Name = "FRun";
	static constexpr const char* ValueNames = "Economy, Light, Log";
	template <typename TStruct>
	static auto Values(TStruct& Struct)
	{
		return std::tie(Struct.Economy, Struct.Light, Struct.Log);
	}
};

namespace
{
	std::string Fixtures()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/";
	}

	// Opens a save in Tests/Fixtures as the game would.
	FSections Open(const std::string& Name)
	{
		SimTest::FMemoryStorage Disk;
		bool bRead = false;
		Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Fixtures() + Name + "/Run.fasave.hex", bRead);
		FLoadReport Report;
		const FSections Loaded = SimTest::Reopen(Disk, &Report);
		EXPECT_TRUE(bRead && Report.bLoaded && Report.Problem.empty(), Name + " opens: " + Report.Problem);
		return Loaded;
	}

	const FSection* Find(const FSections& Loaded, std::uint16_t Type)
	{
		const auto Found = Loaded.find(FSectionId{ Type, "" });
		return Found != Loaded.end() ? &Found->second : nullptr;
	}

	// The money side of a loaded save. False if it is refused or somebody is left out.
	bool ReadMoneySide(const FSections& Loaded, const EconomySim::FSetup& Setup, EconomySim::FEconomy& Out)
	{
		EconomySim::FEvents Ignored;
		Out = EconomySim::NewEconomy(Setup, 0, 1, Ignored);
		std::vector<std::string> Notes;
		std::string Problem;
		return ReadEconomy(Find(Loaded, Section::Money), Find(Loaded, Section::Orders), Find(Loaded, Section::Bills), Find(Loaded, Section::Regulars), Setup, Out, Notes, Problem) && Notes.empty();
	}

	// Everything that hears one call of the selling model.
	void Tell(Play::FRun& Run, const Play::FTables& T, const EconomySim::FEvents& Events)
	{
		for (const EconomySim::FEvent& Event : Events)
		{
			PhoneSim::Heard(Run.Log, Event, T.Selling, Run.Economy.PricePerGram);
			Play::Write(Run, T, Event, Event.Line, false);
		}
	}

	// An order's card, or an empty one for an order that isn't on the phone.
	FCard CardOf(const FLog& Log, int Order)
	{
		const FCard* const Card = PhoneSim::FindCard(Log, Order);
		return Card != nullptr ? *Card : FCard();
	}

	// It can still be answered: its card is open, and there is a text to find it by.
	bool IsOpen(const FLog& Log, int Order)
	{
		return CardOf(Log, Order).Order == Order && CardOf(Log, Order).Ended == EEnding::Open
			&& std::any_of(Log.Texts.begin(), Log.Texts.end(), [Order](const FText& Text) { return Text.Order == Order; });
	}
}

// ---- Weeks of it

SIM_TEST("phone save: weeks of selling end the same with the game closed after every 1, 7 or 45 things, in demo versions 1, 3 and 4")
{
	constexpr int Steps = 1500;
	const auto Weeks = [](const Play::FTables& T, Play::EPlayer Who, int Every, auto&& Reload)
	{
		const auto Step = [&T, Who](Play::FRun& Run, int Number, std::string& Out) { Play::Play(Run, T, 700000 + Number, Who, Out); };
		return SimTest::DiffersAfterReloads(Play::Start(T, 21, Who), Steps, Every, Step, Reload);
	};
	for (const int Version : { 1, 3, 4 })
	{
		const Play::FTables& T = Play::Tables(Version);
		EXPECT_TRUE(T.Problems.empty(), "the tables of version " + std::to_string(Version) + " load");
		for (const Play::EPlayer Who : { Play::EPlayer::Anybody, Play::EPlayer::Broke, Play::EPlayer::Liked })
		{
			for (const int Every : { 1, 7, 45 })
			{
				const std::string Different = Weeks(T, Who, Every, [&T](const Play::FRun& In, Play::FRun& Out) { return Play::Reload(In, Out, T.Selling); });
				EXPECT_TRUE(Different.empty(), "version " + std::to_string(Version) + ", player " + std::to_string(static_cast<int>(Who)) + ", closed after every " + std::to_string(Every) + " things: " + Different);
			}
		}
	}

	// What every save did before section 4: only the open orders came back.
	const Play::FTables& T = Play::Tables(4);
	const std::string Forgetful = Weeks(T, Play::EPlayer::Anybody, 45, [&T](const Play::FRun& In, Play::FRun& Out)
	{
		const bool bLoaded = Play::Reload(In, Out, T.Selling);
		Out.Log = PhoneWhenMissing(Out.Economy, T.Selling);
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save without the phone's log would be noticed");
}

SIM_TEST("phone save: thousands of texts and orders end the same with the game closed after every 1, 7 or 45 of them, and a forgotten value would show")
{
	constexpr int Steps = 6000;
	for (const int Every : { 1, 7, 45 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(FLog(), Steps, Every, &Play::Step, &Play::ReloadLog);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	const auto Forgets = [](const char* What, void (*Lose)(FLog&))
	{
		const std::string Different = SimTest::DiffersAfterReloads(FLog(), Steps, 7, &Play::Step, [Lose](const FLog& In, FLog& Out)
		{
			Out = In;
			Lose(Out);
			return true;
		});
		EXPECT_TRUE(!Different.empty(), std::string("a save that forgot ") + What + " would be noticed");
	};
	Forgets("what was read", [](FLog& Out) { for (FText& Text : Out.Texts) { Text.bRead = false; } });
	Forgets("the texts on their way", [](FLog& Out) { Out.OnTheWay.clear(); });
	Forgets("which order a text is about", [](FLog& Out) { for (FText& Text : Out.Texts) { Text.Order = 0; } });
	Forgets("the cards", [](FLog& Out) { Out.Cards.clear(); });
	Forgets("how an order ended", [](FLog& Out) { for (FCard& Card : Out.Cards) { Card.Ended = EEnding::Open; } });
	Forgets("which bag an order was for", [](FLog& Out) { for (FCard& Card : Out.Cards) { Card.Package = "Gram"; } });
	Forgets("whose thread a text is in", [](FLog& Out) { for (FText& Text : Out.Texts) { Text.Thread = "Kai"; } });
}

// ---- Damaged ones

SIM_TEST("phone save: every value comes back, and a log no phone could have is refused with a message and changes nothing")
{
	const FLog Sample = SimTest::SaveSample::Phone();
	FLog Back;
	std::string Problem;
	EXPECT_TRUE(ReadPhone(WritePhone(Sample), Back, Problem), "the sample loads: " + Problem);
	const std::string Different = Difference(Sample, Back);
	EXPECT_TRUE(Different.empty() && Back.Texts.size() == 4 && Back.OnTheWay.size() == 1 && Back.Cards.size() == 2, "four texts, one on its way and two cards, all the same: " + Different);
	EXPECT_TRUE(ReadPhone(WritePhone(FLog()), Back, Problem) && Back.Texts.empty() && Back.OnTheWay.empty() && Back.Cards.empty(),
		"a new run's empty phone loads as one, not as what was there before: " + Problem);

	const auto Refused = [](const std::string& What, const FSection& Broken)
	{
		FLog Out;
		Out.Texts = { { "Nadia", 77, "DT_Barks", "Nadia_Order_02", {}, 3, true } };
		const FLog Before = Out;
		std::string Why;
		EXPECT_TRUE(!ReadPhone(Broken, Out, Why) && !Why.empty() && Difference(Before, Out).empty(), What + " is refused, and changes nothing");
	};
	const auto With = [&Sample](auto&& Change)
	{
		FLog Changed = Sample;
		Change(Changed);
		return WritePhone(Changed);
	};
	constexpr float NoNumber = std::numeric_limits<float>::quiet_NaN();
	constexpr std::int64_t Highest = std::numeric_limits<std::int64_t>::max();
	Refused("a text in nobody's thread", With([](FLog& L) { L.Texts[1].Thread.clear(); }));
	Refused("a text on its way to nobody", With([](FLog& L) { L.OnTheWay[0].Thread.clear(); }));
	Refused("a text from before the run began", With([](FLog& L) { L.Texts[0].Minute = -1; }));
	Refused("a text past the last minute there can be", With([](FLog& L) { L.Texts[3].Minute = Highest; }));
	Refused("a text about order -1", With([](FLog& L) { L.Texts[0].Order = -1; }));
	Refused("a rent past what any jar can hold", With([](FLog& L) { L.Texts[1].Values[0].Whole = Highest; }));
	Refused("a weight that is no number", With([](FLog& L) { L.OnTheWay[0].Values[0].Grams = NoNumber; }));
	Refused("a card for no order", With([](FLog& L) { L.Cards[0].Order = 0; }));
	Refused("a card for order -4", With([](FLog& L) { L.Cards[0].Order = -4; }));
	Refused("two cards for one order", With([](FLog& L) { L.Cards[1].Order = 14; }));
	Refused("a price below nothing", With([](FLog& L) { L.Cards[0].Price = -1; }));
	Refused("a visit before the run began", With([](FLog& L) { L.Cards[1].VisitMinute = -30; }));

	const auto Without = [&Sample](const std::vector<std::uint16_t>& Path)
	{
		FSection Lost = WritePhone(Sample);
		Lost.Payload = SimTest::WithoutField(Lost.Payload, Path);
		return Lost;
	};
	Refused("a text that lost whose it is", Without({ 1, 1 }));
	Refused("a text whose value lost what it is", Without({ 1, 5, 2 }));
	Refused("a card that lost its order", Without({ 2, 1 }));
	Refused("a card that lost how it ended", Without({ 2, 6 }));
	FFieldWriter Odd;
	Odd.WriteObjectWith(2, [](FFieldWriter& Card)
	{
		Card.WriteString(1, "14"); // words where the order's number should be: read as order 0, the next save would be refused
		Card.WriteString(6, "Sold");
	});
	Odd.WriteInt32(4, 1);
	Refused("a card whose order isn't a number", FSection{ PhoneVersion, Odd.TakeBytes() });
	FFieldWriter Uncounted;
	Uncounted.WriteString(4, "0");
	Refused("a log that says how much it holds in words", FSection{ PhoneVersion, Uncounted.TakeBytes() });
	Refused("a log that lost a text", Without({ 1 }));
	Refused("a log that lost a card", Without({ 2 }));
	Refused("a log that lost the text on its way", Without({ 3 }));
	Refused("a log that lost how much it held", Without({ 4 }));

	FSection Newer = WritePhone(Sample);
	Newer.Version = PhoneVersion + 1;
	Refused("a phone from a newer version of the game", Newer);
	EXPECT_TRUE(CurrentVersionOf(Section::Phone) == PhoneVersion && Section::Phone == 4, "and the whole save is held back for it: its version is on the list");
}

SIM_TEST("phone save: a file made by hand with a hundred thousand texts keeps its newest, and doesn't freeze the game")
{
	FLog Huge;
	for (int Number = 1; Number <= 100'000; ++Number)
	{
		FText Text;
		Text.Thread = "Lenny";
		Text.Minute = Number;
		Huge.Texts.push_back(Text);
		Huge.OnTheWay.push_back(Text);
	}
	FLog Back;
	std::string Problem;
	EXPECT_TRUE(ReadPhone(WritePhone(Huge), Back, Problem), "it loads: " + Problem);
	EXPECT_TRUE(Back.Texts.size() == 1'000 && Back.Texts.back().Minute == 100'000, "only the newest texts are kept");
	EXPECT_TRUE(Back.OnTheWay.size() == 1'000 && Back.OnTheWay.back().Minute == 100'000, "and of those on their way");
	PhoneSim::Arrive(Back, 100'000);
	EXPECT_TRUE(Back.Texts.size() == PhoneSim::MostTexts && Back.OnTheWay.empty(), "and the next text brings the phone back to its usual size");
}

SIM_TEST("phone save: a section cut off anywhere is refused, so a shorter log is never taken for the whole one")
{
	// The last bytes of a list are whole texts, so without a count one that ends between two would load.
	const FSection Whole = WritePhone(SimTest::SaveSample::Phone());
	const FSection Empty = WritePhone(FLog());
	int Loaded = 0;
	int Silent = 0;
	int Changed = 0;
	for (const FSection* const Of : { &Whole, &Empty })
	{
		for (std::size_t Length = 0; Length < Of->Payload.size(); ++Length)
		{
			FSection Cut = *Of;
			Cut.Payload.resize(Length);
			FLog Out;
			Out.Cards = { { 3, "Nadia", "Gram", "", 90, false, EEnding::Declined, 1000 } };
			const FLog Before = Out;
			std::string Why;
			Loaded += ReadPhone(Cut, Out, Why) ? 1 : 0;
			Silent += Why.empty() ? 1 : 0;
			Changed += Difference(Before, Out).empty() ? 0 : 1;
		}
	}
	EXPECT_TRUE(Whole.Payload.size() > 400 && !Empty.Payload.empty(), "there is something to cut: " + std::to_string(Whole.Payload.size()) + " bytes");
	EXPECT_TRUE(Loaded == 0 && Silent == 0 && Changed == 0, std::to_string(Loaded) + " cut sections loaded, " + std::to_string(Silent) + " said nothing, and " + std::to_string(Changed) + " changed the phone");
}

SIM_TEST("phone save: saying no is saved with the order it is about in one action, so a crash at any byte leaves the two in step")
{
	const Play::FTables& T = Play::Tables(1);
	Play::FRun Before = Play::Start(T, 4);
	std::string Ignored;
	const auto Waiting = [&Before]
	{
		const auto& Orders = Before.Economy.Orders;
		const auto Found = std::find_if(Orders.begin(), Orders.end(), [](const EconomySim::FOrder& Order) { return Order.Status == EOrderStatus::Texted; });
		return Found != Orders.end() ? Found->Id : 0;
	};
	for (int Number = 1; Number <= 400 && (Number < 200 || Waiting() == 0); ++Number)
	{
		Play::Play(Before, T, Number, Play::EPlayer::Anybody, Ignored);
	}
	const int Order = Waiting();
	Play::FRun After = Before;
	EconomySim::FEvents Events;
	EXPECT_TRUE(EconomySim::AnswerOrder(After.Economy, T.Selling, Order, false, Events), "somebody is waiting for an answer, and gets a no");
	Tell(After, T, Events);
	EXPECT_TRUE(IsOpen(Before.Log, Order) && CardOf(After.Log, Order).Ended == EEnding::Declined, "their card was open, and says no now");

	// Both as a save gives them back: it leaves out what version one doesn't use yet, such as the regulars' own dice.
	Play::FRun OldRun;
	Play::FRun NewRun;
	EXPECT_TRUE(Play::Reload(Before, OldRun, T.Selling) && Play::Reload(After, NewRun, T.Selling), "both evenings can be saved");

	const auto Changes = [&T](const Play::FRun& Run)
	{
		std::vector<FChange> Out = EconomyChanges(WriteEconomy(Run.Economy, T.Selling));
		Out.push_back(FChange{ FSectionId{ Section::Day, "" }, false, WriteDay({ DaySim::FDay(), Run.Light }) });
		Out.push_back(FChange{ FSectionId{ Section::Phone, "" }, false, WritePhone(Run.Log) });
		return Out;
	};
	SimTest::FMemoryStorage Saved;
	{
		FSaveStore Store(Saved, "Run");
		Store.Load(&CheckVersions);
		EXPECT_TRUE(Store.Apply(Changes(Before)), "the evening before the answer is saved");
	}
	int Crashes = 0;
	int Old = 0;
	int New = 0;
	int Torn = 0;
	for (long long Budget = 0; Budget < 200000; Budget += 3)
	{
		SimTest::FMemoryStorage Disk;
		Disk.Files = Saved.Files;
		{
			FSaveStore Store(Disk, "Run");
			Store.Load(&CheckVersions);
			Disk.CrashBudget = Budget;
			Store.Apply(Changes(After));
		}
		const bool bCrashed = Disk.bCrashed;
		Disk.bCrashed = false;
		Disk.CrashBudget = -1;
		const FSections Loaded = SimTest::Reopen(Disk);
		Play::FRun Back;
		FDaySave Day;
		std::string Problem;
		const FSection* const Phone = Find(Loaded, Section::Phone);
		const FSection* const Light = Find(Loaded, Section::Day);
		const bool bRead = ReadMoneySide(Loaded, T.Selling, Back.Economy) && Phone != nullptr && ReadPhone(*Phone, Back.Log, Problem) && Light != nullptr && ReadDay(*Light, Day, Problem);
		Back.Light = Day.Phone;
		PhoneSim::MatchOrders(Back.Log, Back.Economy, T.Selling);
		const bool bOld = bRead && Difference(OldRun, Back).empty();
		const bool bNew = bRead && Difference(NewRun, Back).empty();
		Old += bOld ? 1 : 0;
		New += bNew ? 1 : 0;
		Torn += bOld || bNew ? 0 : 1;
		if (!bCrashed)
		{
			break;
		}
		++Crashes;
	}
	EXPECT_TRUE(Crashes > 200 && Old > 0 && New > 0 && Torn == 0, std::to_string(Crashes) + " crashes: " + std::to_string(Old) + " came back from before the answer, " + std::to_string(New)
		+ " from after it, and " + std::to_string(Torn) + " with the two out of step");
}

// ---- Saves from before the phone was kept

SIM_TEST("phone save: a save from before the phone was kept opens, and its open orders can still be answered")
{
	for (const char* Name : { "SaveVersion1", "HeatVersion1", "ProductVersion1", "PlayerVersion1", "GrowRoomVersion1", "LaterVersion1" })
	{
		EXPECT_TRUE(Find(Open(Name), Section::Phone) == nullptr, std::string(Name) + " is from before the phone was kept");
	}

	// A real week of version one, by the tables of that day: day 5, three orders open.
	const FSections Week = Open("WeekVersion1");
	Play::FTables Then;
	Then.Selling = SimTest::LoadEconomyData(Fixtures() + "EconomyVersion1", "VersionOne").Setup;
	Then.Light = { 3, 60 };
	Then.BagTextDelay = 20;
	Play::FRun Run;
	EXPECT_TRUE(Find(Week, Section::Phone) == nullptr && ReadMoneySide(Week, Then.Selling, Run.Economy) && Run.Economy.Orders.size() == 3, "the week opens, with three orders and no phone");
	Run.Log = PhoneWhenMissing(Run.Economy, Then.Selling);
	EXPECT_TRUE(Run.Log.Cards.size() == 3 && Run.Log.Texts.size() == 3 && Run.Log.OnTheWay.empty(), "each order is on the phone, and nothing else");
	for (const EconomySim::FOrder& Order : Run.Economy.Orders)
	{
		const std::string Which = "order " + std::to_string(Order.Id);
		const FCard Card = CardOf(Run.Log, Order.Id);
		EXPECT_TRUE(IsOpen(Run.Log, Order.Id) && Card.Customer == Then.Selling.Customers[static_cast<std::size_t>(Order.Customer)].Name
			&& Card.Package == Then.Selling.PackageSizes[static_cast<std::size_t>(Order.Package)].Name && Card.VisitMinute == Order.VisitMinute, Which + " has its card, open");
	}
	Play::FRun Again;
	EXPECT_TRUE(Play::Reload(Run, Again, Then.Selling) && Difference(Run, Again).empty(), "saved with a phone from now on, it comes back the same: " + Difference(Run, Again));

	// It goes on: whatever is texted is answered, every other one with a no, and each card ends.
	int Yes = 0;
	int No = 0;
	int Missing = 0;
	const std::vector<EconomySim::FOrder> Old = Run.Economy.Orders;
	for (int Hours = 0; Hours < 72; ++Hours)
	{
		EconomySim::FEvents Events;
		EconomySim::AdvanceTo(Run.Economy, Then.Selling, Run.Economy.Minute + 60, Events);
		Tell(Run, Then, Events);
		const std::vector<EconomySim::FOrder> Now = Run.Economy.Orders;
		for (const EconomySim::FOrder& Order : Now)
		{
			if (Order.Status == EOrderStatus::Texted)
			{
				Missing += IsOpen(Run.Log, Order.Id) ? 0 : 1;
				const bool bYes = Order.Id % 2 == 0;
				Events.clear();
				EconomySim::AnswerOrder(Run.Economy, Then.Selling, Order.Id, bYes, Events);
				Tell(Run, Then, Events);
				(bYes ? Yes : No) += 1;
				Missing += bYes == IsOpen(Run.Log, Order.Id) ? 0 : 1;
			}
		}
	}
	EXPECT_TRUE(Yes > 2 && No > 2 && Missing == 0, "three more days: " + std::to_string(Yes) + " times yes, " + std::to_string(No) + " times no, and " + std::to_string(Missing) + " orders not on the phone");
	for (const EconomySim::FOrder& Order : Old)
	{
		const FCard Card = CardOf(Run.Log, Order.Id);
		EXPECT_TRUE(Card.Ended != EEnding::Open && Card.Price > 0, "order " + std::to_string(Order.Id) + " from the old save has ended by now, and its card says how");
	}

	// And one that still waits for its answer, which that week had none of.
	Play::FRun Texted;
	EconomySim::FEvents Events;
	Texted.Economy = EconomySim::NewEconomy(Play::People(), 1000, 1, Events);
	Texted.Economy.PricePerGram = 1000;
	EconomySim::FOrder Unanswered;
	Unanswered.Id = 9;
	Unanswered.Customer = 0;
	Unanswered.Package = 1;
	Unanswered.Status = EOrderStatus::Texted;
	Unanswered.TextMinute = 900;
	Unanswered.VisitMinute = 1140;
	Texted.Economy.Orders = { Unanswered };
	Texted.Log = PhoneWhenMissing(Texted.Economy, Play::People());
	EXPECT_TRUE(IsOpen(Texted.Log, 9) && PhoneSim::Unread(Texted.Log) == 1, "it is on the phone, and nobody has looked at it");
	Events.clear();
	EXPECT_TRUE(EconomySim::AnswerOrder(Texted.Economy, Play::People(), 9, false, Events), "you can say no to it");
	for (const EconomySim::FEvent& Event : Events)
	{
		PhoneSim::Heard(Texted.Log, Event, Play::People(), 1000);
	}
	EXPECT_TRUE(CardOf(Texted.Log, 9).Ended == EEnding::Declined && CardOf(Texted.Log, 9).Price == 3500, "and its card says so");
	EXPECT_TRUE(Difference(PhoneWhenMissing(EconomySim::FEconomy(), Play::People()), FLog()).empty(), "a save with no orders gets an empty phone");
}

SIM_TEST("phone save: the phone in Tests/Fixtures/PhoneVersion1 still loads with every value it was made with, and is written again byte for byte the same")
{
	using PhoneSim::EValueKind;
	const FSections Loaded = Open("PhoneVersion1");
	FLog Made;
	Made.Texts = {
		{ "Pruitt", 10080, "DT_Barks", "Pruitt_RentTaken_01", { { "RentDay", EValueKind::Day, 14, 0.f, "" } }, 0, true },
		{ "Lenny", 16440, "DT_Barks", "Lenny_Order_01", { { "Amount", EValueKind::Package, 0, 0.f, "Eighth" }, { "ProductName", EValueKind::Typed, 0, 0.f, "Hallway Haze" }, { "Time", EValueKind::Minute, 16740, 0.f, "" } }, 20, true },
		{ "Lenny", 16450, "DT_Barks", "Lenny_Declined_01", {}, 0, true },
		{ "Kai", 16500, "DT_Barks", "Kai_Order_01", { { "Amount", EValueKind::Package, 0, 0.f, "Quarter" }, { "Time", EValueKind::Minute, 16980, 0.f, "" } }, 21, true },
		{ "Nadia", 17820, "DT_Barks", "Nadia_Order_01", { { "Amount", EValueKind::Package, 0, 0.f, "Eighth" }, { "Time", EValueKind::Minute, 18165, 0.f, "" } }, 22, true },
		{ "Pruitt", 18000, "DT_Barks", "Pruitt_RentReminder_01", { { "Rent", EValueKind::Cents, 16000, 0.f, "" } }, 0, false },
		{ "Lenny", 18140, "DT_Barks", "Lenny_AsksCredit_01", { { "Amount", EValueKind::Package, 0, 0.f, "Eighth" }, { "Time", EValueKind::Minute, 18440, 0.f, "" } }, 23, false },
		{ "Stranger", 18150, "", "", {}, 24, false }, // an order from before the phone was kept
		{ "Kai", 18168, "DT_Barks", "Kai_OrderAfterLate_02", { { "Amount", EValueKind::Package, 0, 0.f, "Gram" }, { "Time", EValueKind::Minute, 18660, 0.f, "" }, { "MemoryMinutes", EValueKind::Count, 45, 0.f, "" } }, 25, false },
	};
	Made.OnTheWay = { { "Nadia", 18185, "DT_Barks", "Nadia_LightBag_01", { { "Weight", EValueKind::Grams, 0, 3.0625f, "" }, { "BagWeight", EValueKind::Package, 0, 0.f, "Eighth" } }, 22, false } };
	Made.Cards = {
		{ 20, "Lenny", "Eighth", "", 16740, false, EEnding::Declined, 3500 },
		{ 21, "Kai", "Quarter", "", 16980, false, EEnding::WalkedAway, 7000 },
		{ 22, "Nadia", "Eighth", "", 18165, false, EEnding::Sold, 4000 },
		{ 23, "Lenny", "Eighth", "", 18440, true, EEnding::Open, 0 },
		{ 24, "Stranger", "Gram", "", 18540, false, EEnding::Open, 0 },
		{ 25, "Kai", "Gram", "", 18660, false, EEnding::Open, 0 },
	};
	const FSection* const Phone = Find(Loaded, Section::Phone);
	FLog Log;
	std::string Problem;
	EXPECT_TRUE(Phone != nullptr && ReadPhone(*Phone, Log, Problem), "it loads: " + Problem);
	const std::string Different = Difference(Made, Log);
	EXPECT_TRUE(Different.empty(), "as it was made: " + Different);
	EXPECT_TRUE(PhoneSim::Unread(Log) == 4 && PhoneSim::UnreadIn(Log, "Kai") == 1, "with four unread texts, one of them Kai's");
	EXPECT_TRUE(Phone != nullptr && WritePhone(Log) == *Phone, "and version one's save hasn't changed");
}
