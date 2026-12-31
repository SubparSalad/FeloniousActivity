// Tests for what haggling adds to the save (Saving/HaggleSave.h): every offer comes back and
// is answered the same after a load, a save from before haggling is read and written as it
// was, a reason that is gone leaves nobody stuck, and damaged values are refused.
//
// The demo's tables don't switch haggling on yet, so these tests do: bDiscountTries, and the
// haggling tables read by HaggleData.h.

#include "EconomyData.h"
#include "HaggleData.h"
#include "SaveCoverageLists.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/HaggleSave.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace EconomySim;
using HaggleSim::EOpenOffer;
using HaggleSim::ETextPush;
using SaveSim::FEconomySave;
using SaveSim::FFieldReader;
using SaveSim::FFieldWriter;
using SaveSim::FSection;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	// Version three, so what the regulars remember is in play too, with haggling switched on.
	const FSetup& Haggling()
	{
		static const FSetup Loaded = []
		{
			SimTest::FEconomyData Data = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 3);
			const SimTest::FHaggleDataLoad Haggle = SimTest::LoadHaggleData(RepoRoot() + "/Data", 3);
			Data.Setup.Haggle = Haggle.Data;
			Data.Setup.Rules.bDiscountTries = true;
			// So a mids bud is worth less, and a price that suits the usual one gets their final offer.
			Data.Setup.Rules.bPriceFollowsScore = true;
			Data.Setup.GradeMultiplier[static_cast<int>(PlantSim::EGrade::Mids)] = 0.7f;
			return Data.Setup;
		}();
		return Loaded;
	}

	FEconomy Fresh(const FSetup& Setup, std::uint64_t Seed)
	{
		FEvents Ignored;
		return NewEconomy(Setup, 3 * MinutesPerDay + 10 * MinutesPerHour, Seed, Ignored);
	}

	bool Load(const FEconomySave& Saved, const FSetup& Setup, FEconomy& Out, std::vector<std::string>& Notes, std::string& Problem)
	{
		Out = Fresh(Setup, 12345);
		return SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, Saved.bHasRegulars ? &Saved.Regulars : nullptr, Setup, Out, Notes, Problem);
	}

	// Saves the economy and loads it into a fresh one, as quitting and starting again does.
	FEconomy Reload(const FEconomy& Economy, const FSetup& Setup)
	{
		FEconomy Out;
		std::vector<std::string> Notes;
		std::string Problem;
		EXPECT_TRUE(Load(SaveSim::WriteEconomy(Economy, Setup), Setup, Out, Notes, Problem) && Notes.empty(),
			"it loads: " + Problem + (Notes.empty() ? "" : Notes[0]));
		return Out;
	}

	// A customer at the door with your price said, and things to hold against you.
	FEconomy AtDoor(const FSetup& Setup, int Customer, FCents Ask, std::uint64_t Dice)
	{
		FEconomy Economy = Fresh(Setup, 7);
		Economy.Orders.clear();
		FOrder Order;
		Order.Id = 1;
		Order.Customer = Customer;
		Order.Package = Setup.Customers[static_cast<size_t>(Customer)].UsualOrder;
		Order.Status = EOrderStatus::AtDoor;
		Order.TextMinute = Economy.Minute - 100;
		Order.VisitMinute = Economy.Minute;
		Order.KnockMinute = Economy.Minute;
		Order.LeaveMinute = Economy.Minute + Setup.Rules.DoorWaitMinutes;
		Order.AskPrice = Ask;
		Order.Haggle.Dice = Dice;
		Economy.Orders.push_back(Order);
		Economy.NextOrderId = 2;
		FCustomerState& State = Economy.Customers[static_cast<size_t>(Customer)];
		State.Visits = 5;
		State.bHasTexted = true;
		State.BudgetLeft = Setup.Customers[static_cast<size_t>(Customer)].WeeklyBudget - 100;
		State.Haggle = { true, static_cast<int>(PlantSim::EGrade::Loud), 95.f };
		return Economy;
	}

	// Everywhere an offer can be left open: some of each kind, and of each reason.
	struct FOpenCase
	{
		std::string What;
		FEconomy Economy;
	};

	const std::vector<FOpenCase>& OpenCases()
	{
		static const std::vector<FOpenCase> Cases = []
		{
			const FSetup& Setup = Haggling();
			std::vector<FOpenCase> Found;
			std::map<std::string, int> Count;
			for (int Customer = 0; Customer < static_cast<int>(Setup.Customers.size()); ++Customer)
			{
				const FCustomer& Who = Setup.Customers[static_cast<size_t>(Customer)];
				const float Grams = Setup.PackageSizes[static_cast<size_t>(Who.UsualOrder)].Grams;
				const FCents Low = static_cast<FCents>(static_cast<float>(Who.PaysPerGram) * Grams * 0.6f) / 100 * 100;
				const FCents High = static_cast<FCents>(static_cast<float>(Who.HaggleLimitPerGram) * Grams * 1.3f);
				FBag Bags[4];
				for (FBag& Bag : Bags)
				{
					Bag.Grams = Grams;
				}
				Bags[1].ShownGrams = Grams * 0.9f; // looks thin, weighs right
				Bags[2].Grams = Grams * 0.8f;      // is thin
				Bags[3].Grade = PlantSim::EGrade::Mids;
				for (const FBag& Bag : Bags)
				{
					for (FCents Ask = Low + 500; Ask <= High; Ask += 300)
					{
						for (std::uint64_t Dice = 1; Dice <= 60; ++Dice)
						{
							FEconomy Economy = AtDoor(Setup, Customer, Ask, Dice * 0x9E3779B97F4A7C15ull);
							FEvents Events;
							if (OfferBag(Economy, Setup, 1, Bag, Events) != EOfferResult::Haggling)
							{
								continue;
							}
							const HaggleSim::FOrderHaggle& Open = Economy.Orders[0].Haggle;
							const std::string What = Open.Open == EOpenOffer::Discount ? "discount " + Setup.Haggle.Reasons[static_cast<size_t>(Open.Reason)].Name
								: Open.Open == EOpenOffer::OverUsual ? "over usual"
								: Open.Open == EOpenOffer::Final ? "final"
								: Open.Open == EOpenOffer::ThinBag ? "thin bag"
								: "old rules";
							if (Count[What] < 12)
							{
								++Count[What];
								Found.push_back({ What, Economy });
							}
						}
					}
				}
			}
			return Found;
		}();
		return Cases;
	}

	enum class EAnswer
	{
		Hold,
		Meet,
		Let,
		SendAway,
		Silence
	};
	constexpr EAnswer Answers[] = { EAnswer::Hold, EAnswer::Meet, EAnswer::Let, EAnswer::SendAway, EAnswer::Silence };

	// Answers order 1, and says everything that happened in words.
	std::string Answer(FEconomy& Economy, const FSetup& Setup, EAnswer What)
	{
		FEvents Events;
		int Result = 0;
		switch (What)
		{
		case EAnswer::Hold: Result = static_cast<int>(AnswerHaggle(Economy, Setup, 1, EHaggleAnswer::Hold, Events)); break;
		case EAnswer::Meet: Result = static_cast<int>(AnswerHaggle(Economy, Setup, 1, EHaggleAnswer::MeetInMiddle, Events)); break;
		case EAnswer::Let: Result = static_cast<int>(AnswerHaggle(Economy, Setup, 1, EHaggleAnswer::LetThemHaveIt, Events)); break;
		case EAnswer::SendAway: Result = SendAway(Economy, Setup, 1, Events) ? 1 : 0; break;
		case EAnswer::Silence:
		{
			const FOrder* Order = FindOrder(Economy, 1);
			AdvanceTo(Economy, Setup, Order != nullptr ? Order->LeaveMinute : Economy.Minute, Events);
			break;
		}
		}
		std::string Words = std::to_string(Result);
		for (const FEvent& Event : Events)
		{
			Words += " | " + std::to_string(static_cast<int>(Event.Type)) + " " + std::to_string(Event.OrderId) + " " + std::to_string(Event.Amount) + " "
				+ std::to_string(static_cast<int>(Event.Line)) + " " + std::to_string(static_cast<int>(Event.BagLine)) + " " + std::to_string(Event.Grams);
		}
		return Words;
	}

	// An orders section written by hand: one customer and one order, with whatever a test
	// puts at number 200 of each.
	FEconomySave ByHand(const FSetup& Setup, EOrderStatus Status, const FFieldWriter* OnOrder, const FFieldWriter* OnCustomer, double Urge = 0.5)
	{
		FEconomySave Save = SaveSim::WriteEconomy(Fresh(Setup, 7), Setup);
		FFieldWriter Orders;
		FFieldWriter Customer;
		Customer.WriteString(1, Setup.Customers[0].Name);
		Customer.WriteDouble(2, Urge);
		if (OnCustomer != nullptr)
		{
			Customer.WriteObject(SaveSim::HaggleObjectField, *OnCustomer);
		}
		Orders.WriteObject(1, Customer);
		FFieldWriter Order;
		Order.WriteInt32(1, 1);
		Order.WriteString(2, Setup.Customers[0].Name);
		Order.WriteString(3, Setup.PackageSizes[0].Name);
		Order.WriteInt32(4, static_cast<std::int32_t>(Status));
		if (OnOrder != nullptr)
		{
			Order.WriteObject(SaveSim::HaggleObjectField, *OnOrder);
		}
		Orders.WriteObject(2, Order);
		Orders.WriteInt32(3, 2);
		Orders.WriteUInt64(4, 99);
		Save.Orders.Payload = Orders.Bytes();
		return Save;
	}
}

SIM_TEST("haggle save: every kind of open offer comes back, and every answer after a load does what it does without one")
{
	const FSetup& Setup = Haggling();
	std::set<std::string> Kinds;
	std::set<std::string> Outcomes;
	for (const FOpenCase& Case : OpenCases())
	{
		Kinds.insert(Case.What);
		const FEconomy Loaded = Reload(Case.Economy, Setup);
		const std::string Different = SimTest::Difference(Case.Economy, Loaded);
		EXPECT_TRUE(Different.empty(), Case.What + " comes back, but " + Different);
		EXPECT_TRUE(IsFinalOffer(Loaded, Setup, 1) == IsFinalOffer(Case.Economy, Setup, 1), Case.What + " is as final as it was");
		for (const EAnswer What : Answers)
		{
			FEconomy Straight = Case.Economy;
			FEconomy After = Loaded;
			const std::string Without = Answer(Straight, Setup, What);
			const std::string With = Answer(After, Setup, What);
			EXPECT_TRUE(Without == With, Case.What + ", answer " + std::to_string(static_cast<int>(What)) + ": " + With + " after a load, " + Without + " without");
			const std::string Then = SimTest::Difference(Straight, After);
			EXPECT_TRUE(Then.empty(), Case.What + ", answer " + std::to_string(static_cast<int>(What)) + ", both end the same, but " + Then);
			EXPECT_TRUE(After.Orders.empty(), Case.What + ": the answer ends the order");
			if (What == EAnswer::Hold)
			{
				Outcomes.insert(Without.substr(0, Without.find(' ')));
			}
		}
	}
	std::set<std::string> Expected{ "over usual", "final", "thin bag" };
	for (const HaggleSim::FReason& Reason : Setup.Haggle.Reasons)
	{
		Expected.insert("discount " + Reason.Name);
	}
	for (const std::string& Kind : Expected)
	{
		EXPECT_TRUE(Kinds.count(Kind) == 1, "there was an offer of this kind to try: " + Kind);
	}
	EXPECT_TRUE(Outcomes.size() == 2, "holding your price sometimes sold and sometimes didn't");
}

SIM_TEST("haggle save: in the room a haggle is saved as before the offer, and the same bag gets the same offer and the same answer after a load")
{
	// By the new rules, and by the ones the room plays by, where holding your price rolls the run's own dice.
	struct FTry
	{
		const FSetup* Setup;
		FOpenCase Case;
	};
	std::vector<FTry> Tries;
	for (FOpenCase Case : OpenCases())
	{
		if (Case.What == "final") // with a reason they gave by text, which isn't part of this offer
		{
			Case.Economy.Orders[0].Haggle.Text = ETextPush::Settled;
			Case.Economy.Orders[0].Haggle.Reason = 1;
			Case.Economy.Orders[0].Haggle.bReasonTrue = true;
		}
		Tries.push_back({ &Haggling(), Case });
	}
	static const FSetup Room = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 1).Setup;
	const FCustomer& Who = Room.Customers[0];
	const float Grams = Room.PackageSizes[static_cast<size_t>(Who.UsualOrder)].Grams;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FEconomy Economy = AtDoor(Room, 0, static_cast<FCents>(static_cast<float>(Who.HaggleLimitPerGram) * Grams), 0);
		Economy.RandomState = Seed * 0x9E3779B97F4A7C15ull;
		FBag Bag;
		Bag.Grams = Grams;
		FEvents Events;
		EXPECT_TRUE(OfferBag(Economy, Room, 1, Bag, Events) == EOfferResult::Haggling, "the room's own rules haggle at their limit");
		Tries.push_back({ &Room, { "the room's rules", Economy } });
	}

	std::set<std::string> RoomHolds;
	for (const FTry& Try : Tries)
	{
		const FSetup& Setup = *Try.Setup;
		const FEconomy& Before = Try.Case.Economy;
		const FOrder& Was = Before.Orders[0];
		FEconomy Loaded = Reload(SaveSim::BeforeTheOffer(Before), Setup);
		EXPECT_TRUE(Loaded.Orders.size() == 1, Try.Case.What + ": the order is still there");
		const FOrder Now = Loaded.Orders.empty() ? FOrder() : Loaded.Orders[0];
		EXPECT_TRUE(Now.Status == EOrderStatus::AtDoor && Now.Haggle.Open == EOpenOffer::None && Now.OfferPrice == 0 && Now.MiddlePrice == 0,
			Try.Case.What + ": they stand at the door with no offer made");
		EXPECT_TRUE(Now.Bag.Grams == 0.f && Now.Bag.ShownGrams == 0.f, Try.Case.What + ": and no bag, which is still in the room");
		EXPECT_TRUE(Now.Haggle.Dice == Was.Haggle.Dice && Loaded.RandomState == Before.RandomState && Now.AskPrice == Was.AskPrice
			&& Now.LeaveMinute == Was.LeaveMinute, Try.Case.What + ": with their dice, your price and their patience as they were");
		FEconomy NoBag = Loaded;
		FEvents Events;
		EXPECT_TRUE(AnswerHaggle(NoBag, Setup, 1, EHaggleAnswer::MeetInMiddle, Events) == EOfferResult::NotAtDoor && NoBag.Cash == Before.Cash,
			Try.Case.What + ": nothing is sold until they are handed a bag again");

		if (!Setup.Trust.bEnabled)
		{
			Loaded.RegularsRandomState = Before.RegularsRandomState; // trust's own dice: not saved and never rolled without it
		}
		EXPECT_TRUE(OfferBag(Loaded, Setup, 1, Was.Bag, Events) == EOfferResult::Haggling, Try.Case.What + ": the same bag starts the haggle again");
		const std::string Different = SimTest::Difference(Before, Loaded);
		EXPECT_TRUE(Different.empty(), Try.Case.What + ": over the same offer, but " + Different);
		for (const EAnswer What : Answers)
		{
			FEconomy Straight = Before;
			FEconomy After = Loaded;
			const std::string Without = Answer(Straight, Setup, What);
			const std::string With = Answer(After, Setup, What);
			EXPECT_TRUE(Without == With && SimTest::Difference(Straight, After).empty(),
				Try.Case.What + ", answer " + std::to_string(static_cast<int>(What)) + ": " + With + " after a load, " + Without + " without");
			if (What == EAnswer::Hold && &Setup == &Room)
			{
				RoomHolds.insert(Without.substr(0, Without.find(' ')));
			}
		}
	}
	EXPECT_TRUE(RoomHolds.size() == 2, "holding your price by the room's rules sometimes sold and sometimes didn't");

	// Nobody else is touched: not somebody you haven't offered anything, nor a haggle at their own door, where you have the bag with you.
	FEconomy Others = AtDoor(Haggling(), 0, 4000, 5);
	EXPECT_TRUE(SimTest::Difference(Others, SaveSim::BeforeTheOffer(Others)).empty(), "a customer at the door stays as they are");
	Others = OpenCases().front().Economy;
	Others.Orders[0].bBringIt = true;
	EXPECT_TRUE(SimTest::Difference(Others, SaveSim::BeforeTheOffer(Others)).empty(), "and so does a haggle at their own door");
}

SIM_TEST("haggle save: an order saved while its text push waits comes back waiting, and a customer's urge may be -1")
{
	const FSetup& Setup = Haggling();
	FEconomy Economy = AtDoor(Setup, 0, 4000, 0x1234);
	FOrder& Order = Economy.Orders[0];
	Order.Status = EOrderStatus::PushedByText;
	Order.VisitMinute = Economy.Minute + 120;
	Order.Haggle.Text = ETextPush::Waiting;
	Order.Haggle.Reason = 1;
	Order.Haggle.bReasonTrue = true;
	Order.OfferPrice = 3500;
	Economy.Customers[0].Urge = -1.0;
	const FEconomy Loaded = Reload(Economy, Setup);
	const std::string Different = SimTest::Difference(Economy, Loaded);
	EXPECT_TRUE(Different.empty(), "it comes back waiting, but " + Different);
	EXPECT_TRUE(Loaded.Orders.size() == 1 && Loaded.Orders[0].Status == EOrderStatus::PushedByText && Loaded.Orders[0].Haggle.Text == ETextPush::Waiting,
		"the order still waits for an answer");

	FEconomy Out;
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(Load(ByHand(Setup, EOrderStatus::Accepted, nullptr, nullptr, -1.0), Setup, Out, Notes, Problem) && Out.Customers[0].Urge == -1.0, "-1 loads: " + Problem);
	for (const double Wrong : { -1.001, -2.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity() })
	{
		EXPECT_TRUE(!Load(ByHand(Setup, EOrderStatus::Accepted, nullptr, nullptr, Wrong), Setup, Out, Notes, Problem), "an urge of " + std::to_string(Wrong) + " is refused");
	}
}

SIM_TEST("haggle save: an order without dice never pushes after a load, and a yes without a price is still fixed at the knock")
{
	const FSetup& Setup = Haggling();
	int Tried = 0;
	for (int Customer = 0; Customer < static_cast<int>(Setup.Customers.size()); ++Customer)
	{
		const FCustomer& Who = Setup.Customers[static_cast<size_t>(Customer)];
		const float Grams = Setup.PackageSizes[static_cast<size_t>(Who.UsualOrder)].Grams;
		for (FCents Ask = 1000; Ask <= static_cast<FCents>(static_cast<float>(Who.HaggleLimitPerGram) * Grams * 1.3f); Ask += 300)
		{
			FEconomy Economy = Reload(AtDoor(Setup, Customer, Ask, 0), Setup);
			FBag Bag;
			Bag.Grams = Grams * 0.8f; // thin, which by the new rules would get a word
			FEvents Events;
			OfferBag(Economy, Setup, 1, Bag, Events);
			++Tried;
			EXPECT_TRUE(Economy.Orders.empty() || Economy.Orders[0].Haggle.Open == EOpenOffer::None, "no offer by the new rules at " + std::to_string(Ask));
		}
	}
	EXPECT_TRUE(Tried > 20, "several prices were tried");

	FEconomy Older = AtDoor(Setup, 0, 0, 0);
	Older.Orders[0].Status = EOrderStatus::Accepted;
	Older.Orders[0].VisitMinute = Older.Minute + 30;
	FEconomy Loaded = Reload(Older, Setup);
	EXPECT_TRUE(Loaded.Orders.size() == 1 && Loaded.Orders[0].AskPrice == 0, "it loads with no price");
	FEvents Events;
	AdvanceTo(Loaded, Setup, Loaded.Orders[0].VisitMinute, Events);
	EXPECT_TRUE(Loaded.Orders.size() == 1 && Loaded.Orders[0].Status == EOrderStatus::AtDoor && Loaded.Orders[0].AskPrice > 0, "and gets one at the knock");
}

SIM_TEST("haggle save: a reason that is gone from the table leaves them at the door with an offer you can answer")
{
	const FSetup& Setup = Haggling();
	FSetup Reordered = Setup;
	std::reverse(Reordered.Haggle.Reasons.begin(), Reordered.Haggle.Reasons.end());
	int Tried = 0;
	for (const FOpenCase& Case : OpenCases())
	{
		const HaggleSim::FOrderHaggle& Before = Case.Economy.Orders[0].Haggle;
		if (Before.Open != EOpenOffer::Discount)
		{
			continue;
		}
		++Tried;
		const std::string Name = Setup.Haggle.Reasons[static_cast<size_t>(Before.Reason)].Name;
		const FEconomySave Saved = SaveSim::WriteEconomy(Case.Economy, Setup);

		// Rows that moved are found by name.
		FEconomy Moved;
		std::vector<std::string> Notes;
		std::string Problem;
		EXPECT_TRUE(Load(Saved, Reordered, Moved, Notes, Problem) && Notes.empty(), "it loads with the rows in another order: " + Problem);
		EXPECT_TRUE(Moved.Orders.size() == 1 && Moved.Orders[0].Haggle.Open == EOpenOffer::Discount
			&& Reordered.Haggle.Reasons[static_cast<size_t>(Moved.Orders[0].Haggle.Reason)].Name == Name, "and it is still " + Name);

		FSetup Without = Setup;
		Without.Haggle.Reasons.erase(Without.Haggle.Reasons.begin() + Before.Reason);
		for (const EAnswer What : Answers)
		{
			FEconomy Loaded;
			Notes.clear();
			EXPECT_TRUE(Load(Saved, Without, Loaded, Notes, Problem), "it loads without the row: " + Problem);
			EXPECT_TRUE(Notes.size() == 1 && Notes[0].find(Name) != std::string::npos, "with a note that names " + Name);
			EXPECT_TRUE(Loaded.Orders.size() == 1 && Loaded.Orders[0].Status == EOrderStatus::Haggling && Loaded.Orders[0].Haggle.Reason == -1
				&& Loaded.Orders[0].Haggle.Open == EOpenOffer::OverUsual && Loaded.Orders[0].Haggle.Dice == Before.Dice
				&& Loaded.Orders[0].OfferPrice == Case.Economy.Orders[0].OfferPrice, "the offer stands, without " + Name);
			Answer(Loaded, Without, What);
			EXPECT_TRUE(Loaded.Orders.empty(), "and answering it ends the order");
		}
	}
	EXPECT_TRUE(Tried > 0, "there was a discount to try");
}

SIM_TEST("haggle save: a save from before haggling is read and written again byte for byte, and its haggle goes on by the old rules")
{
	const std::string Fixtures = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/";
	bool bRead = false;
	SimTest::FMemoryStorage Disk;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Fixtures + "HaggleVersion1/Run.fasave.hex", bRead);
	SaveSim::FLoadReport Report;
	const SaveSim::FSections All = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(bRead && Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), "the save loads cleanly: " + Report.Problem);
	const auto Section = [&All](std::uint16_t Type)
	{
		const auto Found = All.find(SaveSim::FSectionId{ Type, "" });
		return Found != All.end() ? Found->second : FSection{};
	};

	const SimTest::FEconomyData Then = SimTest::LoadEconomyData(Fixtures + "EconomyVersion1", "VersionOne");
	FSetup SwitchedOn = Then.Setup;
	SwitchedOn.Haggle = SimTest::LoadHaggleData(RepoRoot() + "/Data", 1).Data;
	SwitchedOn.Rules.bDiscountTries = true;
	const FSetup* const Setups[] = { &Then.Setup, &SwitchedOn };
	for (const FSetup* Setup : Setups)
	{
		FEvents Ignored;
		FEconomy Economy = NewEconomy(*Setup, 0, 1, Ignored);
		std::vector<std::string> Notes;
		std::string Problem;
		const FSection Money = Section(SaveSim::Section::Money);
		const FSection Orders = Section(SaveSim::Section::Orders);
		const FSection Bills = Section(SaveSim::Section::Bills);
		EXPECT_TRUE(SaveSim::ReadEconomy(&Money, &Orders, &Bills, *Setup, Economy, Notes, Problem) && Notes.empty(), "the money side loads: " + Problem);
		const FEconomySave Again = SaveSim::WriteEconomy(Economy, *Setup);
		EXPECT_TRUE(Again.Money.Payload == Money.Payload && Again.Orders.Payload == Orders.Payload && Again.Bills.Payload == Bills.Payload,
			"and is written byte for byte as it was");

		EXPECT_TRUE(Economy.Cash == 6000 && Economy.Orders.size() == 1 && Economy.Orders[0].Status == EOrderStatus::Haggling
			&& Economy.Orders[0].AskPrice == 7000 && Economy.Orders[0].OfferPrice == 6300 && Economy.Orders[0].MiddlePrice == 6700
			&& Economy.Orders[0].Haggle.Dice == 0 && Economy.Orders[0].Haggle.Open == EOpenOffer::None && Economy.Orders[0].Haggle.Reason == -1,
			"Lenny's counter-offer is as it was left");
		EXPECT_TRUE(Answer(Economy, *Setup, EAnswer::Meet).substr(0, 2) == std::to_string(static_cast<int>(EOfferResult::Sold)) + " " && Economy.Cash == 12700,
			"and meeting in the middle sells");
	}
}

SIM_TEST("haggle save: a run that never haggled writes nothing at number 200")
{
	const FSetup& Setup = Haggling();
	const auto Count = [](const FEconomySave& Saved)
	{
		const FFieldReader Orders(Saved.Orders.Payload);
		int Found = 0;
		for (const std::uint16_t List : { 1, 2 }) // customers, then orders
		{
			for (const FFieldReader& Object : Orders.ReadObjects(List))
			{
				Found += Object.Has(SaveSim::HaggleObjectField) ? 1 : 0;
			}
		}
		return Found;
	};
	FSetup Off = Setup;
	Off.Rules.bDiscountTries = false; // as the demo's tables have it
	EXPECT_TRUE(Count(SaveSim::WriteEconomy(Fresh(Off, 7), Off)) == 0, "a new run");
	FEconomy Plain = AtDoor(Setup, 0, 4000, 0);
	Plain.Customers[0].Haggle = HaggleSim::FCustomerHaggle{};
	EXPECT_TRUE(Count(SaveSim::WriteEconomy(Plain, Setup)) == 0, "an order and a customer with everything at its default");
	EXPECT_TRUE(Count(SaveSim::WriteEconomy(AtDoor(Setup, 0, 4000, 5), Setup)) == 2, "and one of each once there is something to keep");
}

SIM_TEST("haggle save: a damaged value at number 200 refuses the save and changes nothing")
{
	const FSetup& Setup = Haggling();
	FEconomy Out;
	std::vector<std::string> Notes;
	std::string Problem;
	const auto Refused = [&](const FEconomySave& Saved, const std::string& What)
	{
		Problem.clear();
		const bool bLoads = Load(Saved, Setup, Out, Notes, Problem);
		EXPECT_TRUE(!bLoads && !Problem.empty(), What + " is refused, with a reason");
		EXPECT_TRUE(SimTest::Difference(Fresh(Setup, 12345), Out).empty(), What + " leaves the fresh economy as it was");
	};
	const auto Order = [&](std::uint16_t Field, std::int32_t Value)
	{
		FFieldWriter Object;
		Object.WriteInt32(Field, Value);
		return ByHand(Setup, EOrderStatus::Haggling, &Object, nullptr);
	};
	Refused(Order(3, -1), "an offer below none");
	Refused(Order(3, 5), "an offer past the last kind");
	Refused(Order(4, -1), "a text push below none");
	Refused(Order(4, 3), "a text push past the last kind");
	for (const float Wrong : { -1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
	{
		FFieldWriter Object;
		Object.WriteFloat(8, Wrong);
		Refused(ByHand(Setup, EOrderStatus::Haggling, &Object, nullptr), "a bag that shows " + std::to_string(Wrong) + " grams");
		FFieldWriter Customer;
		Customer.WriteFloat(3, Wrong < 0.f ? std::numeric_limits<float>::lowest() : Wrong);
		Refused(ByHand(Setup, EOrderStatus::Accepted, nullptr, &Customer), "a last score of " + std::to_string(Wrong));
	}
	for (const std::int32_t Wrong : { -2, GradeCount })
	{
		FFieldWriter Customer;
		Customer.WriteInt32(2, Wrong);
		Refused(ByHand(Setup, EOrderStatus::Accepted, nullptr, &Customer), "a last grade of " + std::to_string(Wrong));
	}

	// Something else at 200, or an object whose bytes don't hold whole fields.
	FFieldWriter Number;
	Number.WriteInt32(SaveSim::HaggleObjectField, 3);
	SaveSim::FBytes Cut = { static_cast<std::uint8_t>(SaveSim::HaggleObjectField), 0, static_cast<std::uint8_t>(SaveSim::EFieldType::Object), 3, 0, 0, 0, 1, 2, 3 };
	for (const bool bOnCustomer : { false, true })
	{
		for (const SaveSim::FBytes& Odd : { Number.Bytes(), Cut })
		{
			FFieldWriter Thing;
			if (bOnCustomer)
			{
				Thing.WriteString(1, Setup.Customers[0].Name);
			}
			else
			{
				Thing.WriteInt32(1, 1);
				Thing.WriteString(2, Setup.Customers[0].Name);
				Thing.WriteString(3, Setup.PackageSizes[0].Name);
				Thing.WriteInt32(4, static_cast<std::int32_t>(EOrderStatus::Haggling));
			}
			// The object in its list, with the odd field on its end.
			SaveSim::FBytes Inside = Thing.Bytes();
			Inside.insert(Inside.end(), Odd.begin(), Odd.end());
			SaveSim::FBytes Payload = { static_cast<std::uint8_t>(bOnCustomer ? 1 : 2), 0, static_cast<std::uint8_t>(SaveSim::EFieldType::Object) };
			for (int Byte = 0; Byte < 4; ++Byte)
			{
				Payload.push_back(static_cast<std::uint8_t>(Inside.size() >> (8 * Byte)));
			}
			Payload.insert(Payload.end(), Inside.begin(), Inside.end());
			FFieldWriter Rest;
			Rest.WriteInt32(3, 2);
			Rest.WriteUInt64(4, 99);
			Payload.insert(Payload.end(), Rest.Bytes().begin(), Rest.Bytes().end());
			FEconomySave Saved = ByHand(Setup, EOrderStatus::Haggling, nullptr, nullptr);
			Saved.Orders.Payload = Payload;
			Refused(Saved, std::string("something else at 200 on ") + (bOnCustomer ? "a customer" : "an order"));
		}
	}

	// A number haggling doesn't know yet is stepped over.
	FFieldWriter Later;
	Later.WriteInt32(30, 7);
	EXPECT_TRUE(Load(ByHand(Setup, EOrderStatus::Haggling, &Later, &Later), Setup, Out, Notes, Problem), "an unknown number loads: " + Problem);

	// Only a haggling order has an offer waiting, and a discount needs its reason.
	FFieldWriter Discount;
	Discount.WriteInt32(3, static_cast<std::int32_t>(EOpenOffer::Discount));
	EXPECT_TRUE(Load(ByHand(Setup, EOrderStatus::Accepted, &Discount, nullptr), Setup, Out, Notes, Problem) && Out.Orders[0].Haggle.Open == EOpenOffer::None,
		"an accepted order has no offer: " + Problem);
	EXPECT_TRUE(Load(ByHand(Setup, EOrderStatus::Haggling, &Discount, nullptr), Setup, Out, Notes, Problem) && Out.Orders[0].Haggle.Open == EOpenOffer::OverUsual,
		"a discount with no reason is a price over their usual one: " + Problem);

	// And damage anywhere in a section full of haggling.
	FEconomy Full = OpenCases().front().Economy;
	Full.Orders[0].Haggle.Text = ETextPush::Settled;
	Full.Orders[0].Bag.ShownGrams = 3.45f;
	const FEconomySave Good = SaveSim::WriteEconomy(Full, Setup);
	const std::string Wrong = SimTest::TryDamagedCopies(Good.Orders, 2000, [&](const FSection& Damaged) -> std::string
	{
		FEconomySave Copy = Good;
		Copy.Orders = Damaged;
		std::string Why;
		if (!Load(Copy, Setup, Out, Notes, Why))
		{
			return Why.empty() ? "it was refused without a reason" : "";
		}
		const FEconomySave Again = SaveSim::WriteEconomy(Out, Setup);
		FEconomy Back;
		return Load(Again, Setup, Back, Notes, Why) && SaveSim::WriteEconomy(Back, Setup).Orders == Again.Orders
			? "" : "it loads, but what it loads as can't be saved and loaded again: " + Why;
	});
	EXPECT_TRUE(Wrong.empty(), Wrong);
}
