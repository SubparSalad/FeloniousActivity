// Automated tests for Val, who buys the extra (part 2 of docs/proposals/cheap-buyer-and-offers.md):
// her Saturday text and knock, the tin, and what she pays. They read the real tables and switch
// her on themselves, since no preset has her until DT_GameRules gets bBuysExtra.
// Run them with: bash Tools/test-sim.sh

#include "BulkBuyerData.h"
#include "EconomyData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Economy/BulkBuyers.h"
#include "Heat/HeatModel.h"
#include "Economy/BulkBuyersColumns.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <random>
#include <string>
#include <vector>

using namespace BulkBuyerSim;
namespace Econ = EconomySim;

namespace
{
	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	constexpr FCents Dollars(std::int64_t Amount)
	{
		return Amount * 100;
	}

	// The minute of a clock time on a day. Day 6 is the first Saturday.
	constexpr FMinute At(int Day, int Hour, int Minute = 0)
	{
		return static_cast<FMinute>(Day - 1) * Econ::MinutesPerDay + Hour * Econ::MinutesPerHour + Minute;
	}

	// Selling as the grower's cut has it, where what a regular pays moves with the score.
	const Econ::FSetup& GrowersCut()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(DataFolder(), "GrowersCut");
		return Loaded.Setup;
	}

	// And as the full demo has it, where it moves by grade.
	const Econ::FSetup& FullDemo()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(DataFolder(), "FullDemo");
		return Loaded.Setup;
	}

	const PlantSim::FRules& Biology()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded.RulesRow("GrowersCut");
	}

	// Plant rules with wet buds: fresh-cut bud is three quarters water. The grower's cut has that step off.
	const PlantSim::FRules& WetBuds()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded.RulesRow("Demo");
	}

	// The same plant rules, but a batch's score is exactly its Consistency, so a test can ask for any score.
	const PlantSim::FRules& ScoreIsConsistency()
	{
		static const PlantSim::FRules Rules = []
		{
			PlantSim::FRules Changed = Biology();
			Changed.WeightPotency = Changed.WeightAroma = Changed.WeightLook = 0.f;
			Changed.WeightSmoothness = Changed.WeightSafety = 0.f;
			Changed.WeightConsistency = 1.f;
			return Changed;
		}();
		return Rules;
	}

	// Her, switched on, at the full demo's $4 (the price GrowersCut gets with the switch).
	const FData& Val()
	{
		static const FData Loaded = []
		{
			FData Data = SimTest::LoadBulkBuyerData(DataFolder(), "FullDemo").Data;
			Data.bEnabled = true;
			return Data;
		}();
		return Loaded;
	}

	PlantSim::FBatch Buds(float Grams, float Score = 64.f, float Moisture = 0.1f, float MoldDays = 0.f)
	{
		PlantSim::FBatch Batch;
		Batch.Stage = PlantSim::EBatchStage::Curing;
		Batch.Moisture = Moisture;
		Batch.DryGrams = Grams * (1.f - Moisture);
		Batch.PotencyPercent = 20.f;
		Batch.Care = 0.7f;
		Batch.AromaPotential = 70.f;
		Batch.Consistency = Score;
		Batch.TrimQuality = 0.7f;
		Batch.DryProgress = 1.f;
		Batch.DaysToDry = 1.f;
		Batch.DrySmoothnessScore = 70.f;
		Batch.MoldDays = MoldDays;
		return Batch;
	}

	// A room with her in it: an economy with no orders of its own, and some jars.
	struct FRoom
	{
		const Econ::FSetup* Setup = &GrowersCut();
		const PlantSim::FRules* PlantRules = &ScoreIsConsistency();
		FData Data = Val();
		Econ::FEconomy Economy;
		FBuyer Buyer;
		FEvents Events;
		FTin Tin;
		std::vector<PlantSim::FBatch> Batches;

		explicit FRoom(std::uint64_t Seed = 7, FMinute Start = At(1, 8))
		{
			Econ::FEvents Ignored;
			Economy = Econ::NewEconomy(*Setup, Start, 22, Ignored);
			Economy.Orders.clear();
			Buyer = NewBuyer(Data, Setup->Rules, Seed, Start);
		}

		std::vector<FJar> Jars()
		{
			std::vector<FJar> All;
			for (PlantSim::FBatch& Batch : Batches)
			{
				All.push_back({ &Batch, PlantRules });
			}
			return All;
		}

		void Advance(FMinute Minute, float Spare = 20.f)
		{
			Economy.Minute = Minute;
			AdvanceTo(Buyer, Economy, *Setup, Data, Spare, Events);
		}

		bool Say(bool bYes) { return Answer(Buyer, Economy, *Setup, Data, bYes); }

		// Her next text answered with yes, and the clock at her knock.
		void BringToDoor()
		{
			Advance(Buyer.TextMinute);
			EXPECT_TRUE(Buyer.Phase == EPhase::Texted && Say(true), "she texts and is told yes");
			Advance(Buyer.VisitMinute);
			EXPECT_TRUE(Buyer.Phase == EPhase::AtDoor, "she's at the door");
		}

		void Regular(FMinute VisitMinute, Econ::EOrderStatus Status = Econ::EOrderStatus::Accepted)
		{
			Econ::FOrder Order;
			Order.Id = Economy.NextOrderId++;
			Order.Customer = 0;
			Order.Package = 0;
			Order.Status = Status;
			Order.VisitMinute = VisitMinute;
			Economy.Orders.push_back(Order);
		}

		EResult In(int Jar, float Grams) { return Pour(Tin, Buyer, Economy, Data, Jars(), Jar, Grams); }
		FCents Worth() { return ValueOf(Tin, *Setup, Data, Jars()); }
		EResult Shut() { return Close(Tin, Buyer, Economy, *Setup, Data, Jars(), Events); }

		int Count(EEventType Type) const
		{
			return static_cast<int>(std::count_if(Events.begin(), Events.end(), [Type](const FEvent& Event) { return Event.Type == Type; }));
		}
	};

	double WeightOf(const std::vector<PlantSim::FBatch>& Batches)
	{
		double Grams = 0.0;
		for (const PlantSim::FBatch& Batch : Batches)
		{
			Grams += static_cast<double>(PlantSim::WeightGrams(Batch));
		}
		return Grams;
	}

	// The cheapest regular's price for a gram of this bud, in cents.
	double CheapestRegular(const Econ::FSetup& Setup, const PlantSim::FBatch& Batch, const PlantSim::FRules& Rules)
	{
		const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, Rules);
		Econ::FBag Bag;
		Bag.Grade = Quality.Grade;
		Bag.Score = Quality.Overall;
		FCents Least = 0;
		for (const Econ::FCustomer& Customer : Setup.Customers)
		{
			if (Customer.PaysPerGram > 0 && (Least == 0 || Customer.PaysPerGram < Least))
			{
				Least = Customer.PaysPerGram;
			}
		}
		return static_cast<double>(Least) * static_cast<double>(Econ::QualityPriceScale(Setup, Bag));
	}
}

// ---------------------------------------------------------------------------
// The tables

SIM_TEST("bulk buyer: her numbers load cleanly, and she is on where the game has her door")
{
	for (const char* Preset : { "VersionOne", "GrowersCut", "Phone", "FullDemo", "FullGame" })
	{
		const SimTest::FBulkBuyerDataLoad Load = SimTest::LoadBulkBuyerData(DataFolder(), Preset);
		EXPECT_TRUE(Load.Problems.empty(), Load.Problems.empty() ? "" : Load.Problems.front());
		const bool bHers = std::string(Preset) == "GrowersCut" || std::string(Preset) == "Phone";
		EXPECT_TRUE(Load.Data.bEnabled == bHers, std::string(Preset) + " has her only if it has her door");
	}
	EXPECT_TRUE(Val().PaysPerGram == Dollars(4) && Val().Weekday == Econ::EWeekday::Saturday, "$4 a gram, on Saturdays");
	EXPECT_TRUE(Val().Rules.MostGramsPerVisit == 28.f && Val().Rules.MinSpareGrams == 7.f && Val().Rules.RefuseBelowSafety == 50.f, "the design's numbers");
}

SIM_TEST("bulk buyer: the check on her numbers catches broken ones")
{
	const auto Caught = [](const std::string& Column, auto Change)
	{
		FData Data = Val();
		Change(Data);
		bool bNamed = false;
		ValidateData(Data, [&bNamed, &Column](const char* Named, const char*) { bNamed = bNamed || Column == Named; });
		return bNamed;
	};
	EXPECT_TRUE(Caught("TextLastHour", [](FData& Data) { Data.Rules.TextLastHour = 9.f; }), "texting hours backwards");
	EXPECT_TRUE(Caught("VisitLastHour", [](FData& Data) { Data.Rules.VisitLastHour = 18.f; }), "visiting hours backwards");
	EXPECT_TRUE(Caught("VisitFirstHour", [](FData& Data) { Data.Rules.VisitFirstHour = 11.f; }), "a knock before the text");
	EXPECT_TRUE(Caught("FirstDay", [](FData& Data) { Data.Rules.FirstDay = 5.5f; }), "half a day");
	EXPECT_TRUE(Caught("MostGramsPerVisit", [](FData& Data) { Data.Rules.MostGramsPerVisit = 0.f; }), "a tin that holds nothing");
	EXPECT_TRUE(Caught("TalkRisk", [](FData& Data) { Data.Rules.TalkRisk = std::numeric_limits<float>::quiet_NaN(); }), "not a number");
	EXPECT_TRUE(Caught("ContactBuysPerGramUSD", [](FData& Data) { Data.PaysPerGram = 0; }), "no price");
}

// ---------------------------------------------------------------------------
// When she shows up

SIM_TEST("bulk buyer: she texts on Saturday between 10 and noon, and knocks on a quarter hour from 7 to 9")
{
	bool bEarly = false;
	bool bLate = false;
	for (std::uint64_t Seed = 0; Seed < 500; ++Seed)
	{
		const FRoom Room(Seed);
		EXPECT_TRUE(Room.Buyer.TextMinute >= At(6, 10) && Room.Buyer.TextMinute <= At(6, 12), "seed " + std::to_string(Seed) + ": the text");
		EXPECT_TRUE(Room.Buyer.VisitMinute >= At(6, 19) && Room.Buyer.VisitMinute <= At(6, 21) && Room.Buyer.VisitMinute % 15 == 0,
			"seed " + std::to_string(Seed) + ": the knock");
		bEarly = bEarly || Room.Buyer.VisitMinute == At(6, 19);
		bLate = bLate || Room.Buyer.VisitMinute == At(6, 21);
	}
	EXPECT_TRUE(bEarly && bLate, "both ends of her hours come up");
}

SIM_TEST("bulk buyer: she only texts with 7 g or more to spare, and otherwise waits a week without a word")
{
	FRoom Short;
	Short.Advance(Short.Buyer.TextMinute, 6.9f);
	EXPECT_TRUE(Short.Events.empty() && Short.Buyer.Phase == EPhase::Idle && Short.Buyer.TextMinute >= At(13, 10), "6.9 g: no text");

	FRoom Enough;
	Enough.Advance(Enough.Buyer.TextMinute - 1);
	EXPECT_TRUE(Enough.Events.empty(), "not before her minute");
	Enough.Advance(Enough.Buyer.TextMinute, 7.f);
	EXPECT_TRUE(Enough.Buyer.Phase == EPhase::Texted && Enough.Count(EEventType::Texted) == 1, "7 g: a text");
}

SIM_TEST("bulk buyer: not this week, no answer, a door nobody opens and an empty tin all cost nothing, and she's back next Saturday")
{
	const auto NextSaturday = [](FRoom& Room, FCents Cash, const std::string& What)
	{
		EXPECT_TRUE(Room.Buyer.Phase == EPhase::Idle && Room.Buyer.TextMinute >= At(13, 10) && Room.Buyer.TextMinute <= At(13, 12), What + ": next Saturday");
		EXPECT_TRUE(Room.Economy.Cash == Cash && Room.Buyer.LastDay == 0, What + ": at no cost");
	};
	FRoom No;
	FCents Cash = No.Economy.Cash;
	EXPECT_TRUE(!No.Say(true), "nothing to answer before her text");
	No.Advance(No.Buyer.TextMinute);
	EXPECT_TRUE(No.Say(false) && !No.Say(true), "one answer");
	NextSaturday(No, Cash, "not this week");

	FRoom Silent;
	Cash = Silent.Economy.Cash;
	Silent.Advance(Silent.Buyer.TextMinute);
	Silent.Advance(At(6, 20, 59));
	EXPECT_TRUE(Silent.Buyer.Phase == EPhase::Texted, "the text waits all evening");
	Silent.Advance(At(6, 21));
	NextSaturday(Silent, Cash, "no answer");

	FRoom Shut;
	Cash = Shut.Economy.Cash;
	Shut.BringToDoor();
	Shut.Advance(Shut.Buyer.LeaveMinute - 1);
	EXPECT_TRUE(Shut.Buyer.Phase == EPhase::AtDoor, "she waits");
	Shut.Advance(Shut.Buyer.LeaveMinute);
	EXPECT_TRUE(Shut.Count(EEventType::Left) == 1, "and goes");
	NextSaturday(Shut, Cash, "a door nobody opens");

	FRoom Empty;
	Cash = Empty.Economy.Cash;
	Empty.BringToDoor();
	EXPECT_TRUE(Empty.Shut() == EResult::Done && Empty.Count(EEventType::Left) == 1 && Empty.Count(EEventType::Paid) == 0, "the lid goes on nothing");
	NextSaturday(Empty, Cash, "an empty tin");
}

SIM_TEST("bulk buyer: a late yes gets a knock that hasn't gone by yet")
{
	FRoom Room;
	Room.Advance(Room.Buyer.TextMinute);
	Room.Advance(At(6, 20, 52));
	EXPECT_TRUE(Room.Say(true) && Room.Buyer.VisitMinute >= At(6, 20, 52) && Room.Buyer.VisitMinute <= At(6, 21), "9 o'clock at the latest");
}

SIM_TEST("bulk buyer: with a regular at the door she waits on the stairs, up to the usual time at the door")
{
	for (const bool bRegularGoes : { true, false })
	{
		FRoom Room;
		Room.Batches = { Buds(20.f) };
		Room.Advance(Room.Buyer.TextMinute);
		EXPECT_TRUE(Room.Say(true), "told yes");
		const FMinute Knock = Room.Buyer.VisitMinute;
		Room.Regular(Knock - 60, Econ::EOrderStatus::AtDoor);
		Room.Advance(Knock);
		EXPECT_TRUE(Room.Buyer.Phase == EPhase::AtDoor && Room.Buyer.LeaveMinute == Knock + Room.Setup->Rules.DoorWaitMinutes, "she knocks and waits");
		EXPECT_TRUE(Room.In(0, 5.f) == EResult::RegularFirst && Room.Shut() == EResult::RegularFirst, "the regular is served first");
		if (bRegularGoes)
		{
			Room.Economy.Orders.clear();
			EXPECT_TRUE(Room.In(0, 5.f) == EResult::Done && Room.Shut() == EResult::Done, "then she is");
		}
		else
		{
			Room.Advance(Room.Buyer.LeaveMinute);
			EXPECT_TRUE(Room.Buyer.Phase == EPhase::Idle && Room.In(0, 5.f) == EResult::NotAtDoor, "too long, and she goes");
		}
	}
}

SIM_TEST("bulk buyer: her knock is never within half an hour of a regular's, whenever they were told yes")
{
	std::mt19937 Dice(1234);
	const auto Below = [&Dice](int Most) { return static_cast<int>(Dice() % static_cast<unsigned>(Most)); };
	int Moved = 0;
	int Knocks = 0;
	for (std::uint64_t Seed = 0; Seed < 2000; ++Seed)
	{
		FRoom Room(Seed);
		Room.Advance(Room.Buyer.TextMinute);
		const FMinute Planned = Room.Buyer.VisitMinute;
		// Some regulars are expected before she is told yes, and some are told yes after.
		for (int Count = Below(3); Count > 0; --Count)
		{
			Room.Regular(At(6, 18 + Below(4))); // regulars come on the hour, 6 to 9 in the evening
		}
		EXPECT_TRUE(Room.Say(true), "told yes");
		for (FMinute Now = Room.Economy.Minute + 15; Room.Buyer.Phase == EPhase::ToldYes && Now < At(7, 0); Now += 15)
		{
			const FMinute OnTheHour = (Now / 60 + 1 + Below(3)) * 60;
			if (Below(20) == 0 && OnTheHour < At(6, 22))
			{
				Room.Regular(OnTheHour);
			}
			Room.Advance(Now - Now % 15);
		}
		EXPECT_TRUE(Room.Buyer.Phase == EPhase::AtDoor, "seed " + std::to_string(Seed) + ": she knocks that day");
		++Knocks;
		Moved += Room.Buyer.VisitMinute != Planned ? 1 : 0;
		for (const Econ::FOrder& Order : Room.Economy.Orders)
		{
			EXPECT_TRUE(std::abs(Order.VisitMinute - Room.Buyer.VisitMinute) > 30, "seed " + std::to_string(Seed) + ": her knock at "
				+ std::to_string(Room.Buyer.VisitMinute) + " beside one at " + std::to_string(Order.VisitMinute));
		}
		EXPECT_TRUE(Room.Buyer.VisitMinute % 15 == 0 && Room.Buyer.VisitMinute >= At(6, 19) && Room.Buyer.VisitMinute < At(6, 22),
			"still a quarter hour of that evening, before the night");
	}
	EXPECT_TRUE(Knocks == 2000 && Moved > 200, "regulars were in her way often enough to mean something: " + std::to_string(Moved));

	// A regular who haggles is still at your door, and one you go to never is.
	FRoom Haggling(3);
	Haggling.Advance(Haggling.Buyer.TextMinute);
	const FMinute Mine = Haggling.Buyer.VisitMinute;
	Haggling.Regular(Mine, Econ::EOrderStatus::Haggling);
	Haggling.Economy.Orders.back().bBringIt = true;
	FBuyer Same = Haggling.Buyer;
	EXPECT_TRUE(Answer(Same, Haggling.Economy, *Haggling.Setup, Haggling.Data, true) && Same.VisitMinute == Mine, "an order you bring isn't in her way");
	Haggling.Economy.Orders.back().bBringIt = false;
	EXPECT_TRUE(Haggling.Say(true) && Haggling.Buyer.VisitMinute != Mine, "somebody haggling is");

	// A door with somebody at it all evening: she can't be told yes. Told yes before, she says so
	// and goes, and is back next Saturday.
	FRoom Taken(3);
	Taken.Advance(Taken.Buyer.TextMinute);
	for (int Half = 0; Half < 10; ++Half)
	{
		Taken.Regular(At(6, 18) + 30 * Half);
	}
	EXPECT_TRUE(!Taken.Say(true) && Taken.Buyer.Phase == EPhase::Texted, "no quarter hour is free, so the yes doesn't go");
	FRoom Full(3);
	Full.Advance(Full.Buyer.TextMinute);
	EXPECT_TRUE(Full.Say(true), "told yes");
	for (int Half = 0; Half < 10; ++Half)
	{
		Full.Regular(At(6, 18) + 30 * Half);
	}
	Full.Events.clear();
	Full.Advance(At(6, 17));
	EXPECT_TRUE(Full.Buyer.Phase == EPhase::Idle && Full.Events.size() == 1 && Full.Events[0].Type == EEventType::Left && Full.Buyer.TextMinute > At(13, 0),
		"no quarter hour was left for her");
}

SIM_TEST("bulk buyer: over weeks of real orders her knock keeps clear of the regulars'")
{
	const Econ::FSetup& Setup = GrowersCut();
	int Knocks = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		Econ::FEvents Orders;
		Econ::FEconomy Economy = Econ::NewEconomy(Setup, At(1, 8), Seed, Orders);
		Economy.Cash = Dollars(100000); // the rent is always paid
		FBuyer Buyer = NewBuyer(Val(), Setup.Rules, Seed, Economy.Minute);
		FEvents Events;
		for (FMinute Now = At(1, 8); Now < At(57, 0); Now += 15)
		{
			Econ::AdvanceTo(Economy, Setup, Now, Orders);
			std::vector<int> Texted;
			for (const Econ::FOrder& Order : Economy.Orders)
			{
				if (Order.Status == Econ::EOrderStatus::Texted)
				{
					Texted.push_back(Order.Id);
				}
			}
			for (const int Id : Texted)
			{
				Econ::AnswerOrder(Economy, Setup, Id, true, Orders);
			}
			Events.clear();
			AdvanceTo(Buyer, Economy, Setup, Val(), 20.f, Events);
			if (Buyer.Phase == EPhase::Texted && Now % 120 == 0)
			{
				Answer(Buyer, Economy, Setup, Val(), true);
			}
			for (const FEvent& Event : Events)
			{
				if (Event.Type != EEventType::Knocked)
				{
					continue;
				}
				++Knocks;
				for (const Econ::FOrder& Order : Economy.Orders)
				{
					const bool bComing = Order.Status == Econ::EOrderStatus::Accepted || Order.Status == Econ::EOrderStatus::AtDoor;
					EXPECT_TRUE(!bComing || std::abs(Order.VisitMinute - Event.Minute) > 30,
						"seed " + std::to_string(Seed) + " at minute " + std::to_string(Event.Minute));
				}
			}
		}
	}
	EXPECT_TRUE(Knocks > 200, "she came most Saturdays: " + std::to_string(Knocks));
}

SIM_TEST("bulk buyer: evicted, she doesn't text or knock")
{
	FRoom Room;
	Room.Economy.bEvicted = true;
	Room.Advance(Room.Buyer.TextMinute);
	Room.Advance(At(13, 20));
	EXPECT_TRUE(Room.Events.empty() && Room.Buyer.Phase == EPhase::Idle && !Room.Say(true), "no text");

	FRoom Later;
	Later.Batches = { Buds(20.f) };
	Later.BringToDoor();
	Later.Economy.bEvicted = true;
	EXPECT_TRUE(Later.In(0, 5.f) == EResult::NotAtDoor, "no tin either");
}

SIM_TEST("bulk buyer: a Saturday that went by unseen brings her once, at the next one")
{
	FRoom Room;
	Room.Advance(At(30, 9)); // a Tuesday, three of her Saturdays later
	EXPECT_TRUE(Room.Events.empty() && Room.Buyer.TextMinute >= At(34, 10) && Room.Buyer.TextMinute <= At(34, 12), "next Saturday, with no backlog");
	Room.Advance(Room.Buyer.TextMinute);
	EXPECT_TRUE(Room.Count(EEventType::Texted) == 1, "one text");

	FRoom Morning(7, At(20, 8)); // a Saturday, before her hours
	EXPECT_TRUE(Morning.Buyer.TextMinute >= At(20, 10) && Morning.Buyer.TextMinute <= At(20, 12), "still today");
	FRoom Noon(7, At(20, 11));
	EXPECT_TRUE(Noon.Buyer.TextMinute >= At(27, 10), "her hours have begun: next week");
}

SIM_TEST("bulk buyer: switched off, nothing is drawn or texted")
{
	FRoom Room;
	Room.Data.bEnabled = false;
	Room.Buyer = NewBuyer(Room.Data, Room.Setup->Rules, 7, At(1, 8));
	EXPECT_TRUE(Room.Buyer.RandomState == 0 && Room.Buyer.TextMinute == 0, "no dice");
	Room.Batches = { Buds(20.f) };
	Room.Advance(At(6, 11));
	Room.Advance(At(6, 20));
	EXPECT_TRUE(Room.Events.empty() && Room.Buyer.RandomState == 0 && Room.Buyer.Phase == EPhase::Idle && !Room.Say(true), "no text");
	EXPECT_TRUE(Room.In(0, 5.f) == EResult::Off && Room.Shut() == EResult::Off, "no tin");
}

SIM_TEST("bulk buyer: her dice are her own, so the economy's never move")
{
	FRoom Room;
	const std::uint64_t Economy = Room.Economy.RandomState;
	const std::uint64_t Hers = Room.Buyer.RandomState;
	Room.Batches = { Buds(20.f) };
	Room.BringToDoor();
	EXPECT_TRUE(Room.In(0, 10.f) == EResult::Done && Room.Shut() == EResult::Done, "a sale");
	EXPECT_TRUE(Room.Economy.RandomState == Economy && Room.Buyer.RandomState != Hers, "only hers rolled");

	// And no system's dice at the start of a run are hers a few rolls earlier or later.
	const HeatSim::FHeat Heat = HeatSim::NewHeat(HeatSim::FData{}, 7);
	EXPECT_TRUE(Heat.RandomState != 0, "heat has dice");
	for (std::uint64_t Rolls = 0; Rolls < 8; ++Rolls)
	{
		const std::uint64_t Step = Rolls * 0x9E3779B97F4A7C15ull; // what one roll adds to a stream
		EXPECT_TRUE(Hers != Heat.RandomState + Step && Hers != Economy + Step, "not heat's stream, and not the economy's");
	}
}

SIM_TEST("bulk buyer: minutes that make no sense together, as in a damaged save, never stop her coming for good")
{
	const FMinute Far = At(200000, 12);
	FBuyer Odd[5];
	for (FBuyer& Buyer : Odd)
	{
		Buyer = { EPhase::Idle, At(6, 11), At(6, 20), 0, 0.f, 0, 99 };
	}
	Odd[0].TextMinute = Far;
	Odd[1].TextMinute = Far;
	Odd[1].Phase = EPhase::Texted;
	Odd[2].VisitMinute = Far;
	Odd[2].Phase = EPhase::ToldYes;
	Odd[3].LeaveMinute = Far;
	Odd[3].Phase = EPhase::AtDoor;
	Odd[4].VisitMinute = 0;
	Odd[4].Phase = EPhase::ToldYes;
	for (const FBuyer& Start : Odd)
	{
		FRoom Room;
		Room.Buyer = Start;
		int Texts = 0;
		for (int Day = 6; Day < 41; ++Day)
		{
			for (int Hour = 0; Hour < 24; ++Hour)
			{
				Room.Advance(At(Day, Hour));
			}
		}
		for (const FEvent& Event : Room.Events)
		{
			Texts += Event.Type == EEventType::Texted ? 1 : 0;
		}
		EXPECT_TRUE(Texts >= 4 && Texts <= 5, "a text each Saturday after: " + std::to_string(Texts));
	}
}

// ---------------------------------------------------------------------------
// The tin

SIM_TEST("bulk buyer: $4 a gram for Good and better, less for poor bud, as the design's table says")
{
	const struct { float Score; std::int64_t ForTenGrams; } Table[] = { { 90.f, 40 }, { 72.f, 40 }, { 64.f, 40 }, { 50.f, 28 }, { 35.f, 16 } };
	for (const auto& Row : Table)
	{
		FRoom Room;
		Room.Batches = { Buds(10.f, Row.Score) };
		Room.BringToDoor();
		EXPECT_TRUE(Room.In(0, 10.f) == EResult::Done, "poured");
		const FCents Cash = Room.Economy.Cash;
		EXPECT_TRUE(Room.Worth() == Dollars(Row.ForTenGrams) && Room.Shut() == EResult::Done, "score " + std::to_string(Row.Score) + " on the sticker");
		EXPECT_TRUE(Room.Economy.Cash == Cash + Dollars(Row.ForTenGrams) && Room.Economy.Today.MoneyIn == Dollars(Row.ForTenGrams), "in the jar");
		EXPECT_TRUE(Room.Buyer.LastGrams == 10.f && Room.Buyer.LastDay == 6, "remembered");
		EXPECT_TRUE(Room.Events.back().Type == EEventType::Paid && Room.Events.back().Amount == Dollars(Row.ForTenGrams), "and said");
	}
}

SIM_TEST("bulk buyer: fresh wet bud earns nothing, and no bud she takes pays more than $4 a gram on the scale")
{
	FRoom Fresh;
	Fresh.PlantRules = &WetBuds();
	Fresh.Batches = { Buds(28.f, 64.f, WetBuds().WetMoisture) };
	Fresh.BringToDoor();
	const FCents Cash = Fresh.Economy.Cash;
	EXPECT_TRUE(Fresh.In(0, 28.f) == EResult::NotDry && Fresh.In(0, 0.1f) == EResult::NotDry, "it stays in the jar");
	EXPECT_TRUE(Fresh.Shut() == EResult::Done && Fresh.Economy.Cash == Cash && WeightOf(Fresh.Batches) > 27.9, "nothing paid, nothing taken");

	int Sold = 0;
	for (int Step = 0; Step <= 990; ++Step)
	{
		FRoom Room;
		Room.PlantRules = &WetBuds();
		Room.Batches = { Buds(20.f, 100.f, static_cast<float>(Step) / 1000.f) };
		Room.BringToDoor();
		const EResult Poured = Room.In(0, 20.f);
		const bool bDry = Room.Batches[0].Moisture <= WetBuds().SellableMaxMoisture;
		EXPECT_TRUE(Poured == (bDry ? EResult::Done : EResult::NotDry), "moisture " + std::to_string(Step));
		EXPECT_TRUE(Room.Worth() <= Dollars(4 * 20), "never above $4 a gram of what the scale shows");
		Sold += Poured == EResult::Done ? 1 : 0;
	}
	EXPECT_TRUE(Sold > 100 && WetBuds().SellableMaxMoisture < WetBuds().WetMoisture, "both sides of the line were tried");

	// Wet again between the pour and the lid: it isn't closed.
	FRoom Damp;
	Damp.PlantRules = &WetBuds();
	Damp.Batches = { Buds(20.f) };
	Damp.BringToDoor();
	EXPECT_TRUE(Damp.In(0, 10.f) == EResult::Done, "dry when poured");
	Damp.Batches[0].Moisture = WetBuds().WetMoisture;
	EXPECT_TRUE(Damp.Shut() == EResult::NotDry && Damp.Buyer.Phase == EPhase::AtDoor && GramsIn(Damp.Tin) == 10.0, "checked again at the lid");
}

SIM_TEST("bulk buyer: every refusal has its own name, and changes nothing")
{
	FRoom Room;
	Room.Batches = { Buds(40.f), Buds(10.f, 64.f, 0.1f, 20.f), Buds(0.1f) };
	Room.PlantRules = &Biology();
	EXPECT_TRUE(Room.In(0, 5.f) == EResult::NotAtDoor, "before she comes");
	Room.BringToDoor();
	const double Weight = WeightOf(Room.Batches);
	const FCents Cash = Room.Economy.Cash;
	EXPECT_TRUE(Room.In(-1, 1.f) == EResult::NoSuchJar && Room.In(3, 1.f) == EResult::NoSuchJar, "no such jar");
	for (const float Grams : { 0.f, -1.f, 0.0001f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
	{
		EXPECT_TRUE(Room.In(0, Grams) == EResult::NoAmount, "not an amount: " + std::to_string(Grams));
	}
	EXPECT_TRUE(PlantSim::GradeBatch(Room.Batches[1], Biology()).Safety < Room.Data.Rules.RefuseBelowSafety, "the second jar is moldy");
	EXPECT_TRUE(Room.In(1, 5.f) == EResult::Unsafe, "moldy bud stays in the jar");
	EXPECT_TRUE(Room.In(2, 0.2f) == EResult::NotEnough, "more than the jar has");
	EXPECT_TRUE(Room.In(0, 28.1f) == EResult::TinFull, "more than the tin takes");
	EXPECT_TRUE(Room.Tin.Pours.empty(), "none of it went in");
	EXPECT_TRUE(Room.In(2, 0.1f) == EResult::Done && Room.Shut() == EResult::TooLittle, "a tin worth under a dollar isn't closed");
	EXPECT_TRUE(Room.In(0, 27.9f) == EResult::Done && Room.In(0, 0.1f) == EResult::TinFull, "28 g a visit");
	TipBack(Room.Tin);
	EXPECT_TRUE(Room.In(0, 5.f) == EResult::Done, "poured from the first jar");
	std::vector<FJar> Moved = Room.Jars();
	std::swap(Moved[0], Moved[2]);
	EXPECT_TRUE(Close(Room.Tin, Room.Buyer, Room.Economy, *Room.Setup, Room.Data, Moved, Room.Events) == EResult::NoSuchJar,
		"the jars were moved about: another jar's bud isn't sold in its place");
	TipBack(Room.Tin);
	std::vector<FJar> Twice = Room.Jars();
	Twice.push_back(Twice[0]);
	Room.Batches[0].DryGrams = 9.f; // 10 g with its water
	EXPECT_TRUE(Pour(Room.Tin, Room.Buyer, Room.Economy, Room.Data, Twice, 0, 6.f) == EResult::Done
		&& Pour(Room.Tin, Room.Buyer, Room.Economy, Room.Data, Twice, 3, 6.f) == EResult::NotEnough, "one jar listed twice still holds its bud once");
	EXPECT_TRUE(Pour(Room.Tin, Room.Buyer, Room.Economy, Room.Data, Twice, 3, 4.f) == EResult::Done, "but all of it can go in");
	Room.Batches[0].DryGrams = 7.2f; // 8 g: some of it went elsewhere since
	EXPECT_TRUE(Close(Room.Tin, Room.Buyer, Room.Economy, *Room.Setup, Room.Data, Twice, Room.Events) == EResult::NotEnough, "and the lid counts it once too");
	Room.Batches[0].DryGrams = 36.f;
	TipBack(Room.Tin);
	EXPECT_TRUE(GramsIn(Room.Tin) == 0.0 && WeightOf(Room.Batches) == Weight && Room.Economy.Cash == Cash, "tipped back, nothing happened");
}

SIM_TEST("bulk buyer: pours left over from a visit that ended are forgotten")
{
	FRoom Room;
	Room.Batches = { Buds(40.f) };
	Room.BringToDoor();
	EXPECT_TRUE(Room.In(0, 10.f) == EResult::Done, "poured");
	Room.Advance(Room.Buyer.LeaveMinute);
	EXPECT_TRUE(Room.Shut() == EResult::NotAtDoor && std::fabs(WeightOf(Room.Batches) - 40.0) < 0.001, "she left, the bud stayed");
	Room.BringToDoor();
	EXPECT_TRUE(Room.In(0, 5.f) == EResult::Done && GramsIn(Room.Tin) == 5.0, "a fresh tin");
}

SIM_TEST("bulk buyer: she never pays more than the cheapest regular for the same bud, at any score, however small the pours")
{
	for (const Econ::FSetup* Setup : { &GrowersCut(), &FullDemo() })
	{
		for (int Score = 0; Score <= 100; ++Score)
		{
			const PlantSim::FBatch Sample = Buds(30.f, static_cast<float>(Score));
			const double Regular = CheapestRegular(*Setup, Sample, ScoreIsConsistency());
			FCents InOnePour = -1;
			// Sizes of a pour in grams; 0 g stands for the whole of it at once.
			for (const float Pinch : { 0.f, 0.01f, 0.1f, 0.25f, 0.7f, 1.3f, 3.5f })
			{
				FRoom Room;
				Room.Setup = Setup;
				Room.Batches = { Sample, Sample };
				Room.BringToDoor();
				const float Total = 28.f;
				double Poured = 0.0;
				for (int Number = 0; Poured < static_cast<double>(Total) - 0.0005; ++Number)
				{
					const float Grams = Pinch <= 0.f ? Total : static_cast<float>(std::min(static_cast<double>(Pinch), static_cast<double>(Total) - Poured));
					const EResult In = Room.In(Pinch <= 0.f ? 0 : Number % 2, Grams);
					EXPECT_TRUE(In == EResult::Done, "score " + std::to_string(Score) + " poured");
					if (In != EResult::Done)
					{
						break;
					}
					Poured += static_cast<double>(Grams);
				}
				const FCents Paid = Room.Worth();
				InOnePour = InOnePour < 0 ? Paid : InOnePour;
				EXPECT_TRUE(static_cast<double>(Paid) <= Regular * static_cast<double>(Total) + 0.01 && Paid <= Dollars(4 * 28) && Paid % 100 == 0,
					"score " + std::to_string(Score) + " pinch " + std::to_string(Pinch) + ": " + std::to_string(Paid));
				EXPECT_TRUE(Paid == InOnePour, "score " + std::to_string(Score) + " pinch " + std::to_string(Pinch) + " pays as one pour does");
			}
		}
	}
}

SIM_TEST("bulk buyer: several jars are each priced for their own bud, and rounded down once")
{
	FRoom Room;
	Room.Batches = { Buds(10.f, 50.f), Buds(10.f, 50.f), Buds(10.f, 90.f) };
	Room.BringToDoor();
	// 0.3 g of Mids is $0.84: three of them are $2.52, not three roundings of nothing.
	EXPECT_TRUE(Room.In(0, 0.3f) == EResult::Done && Room.In(1, 0.3f) == EResult::Done && Room.Worth() == Dollars(1), "$1.68");
	EXPECT_TRUE(Room.In(0, 0.3f) == EResult::Done && Room.Worth() == Dollars(2), "$2.52");
	EXPECT_TRUE(Room.In(2, 1.f) == EResult::Done && Room.Worth() == Dollars(6), "and $4 of Exotic: $6.52");
}

SIM_TEST("bulk buyer: no bud appears or vanishes over 1,000 random visits, and the jars, the tin and the cash agree")
{
	std::mt19937 Dice(99);
	const auto Unit = [&Dice] { return static_cast<float>(Dice() % 10000) / 10000.f; };
	FRoom Room;
	Room.PlantRules = &Biology();
	const FCents Start = Room.Economy.Cash;
	FCents Paid = 0;
	double Taken = 0.0;
	int Sales = 0;
	for (int Visit = 0; Visit < 1000; ++Visit)
	{
		Room.Batches.clear();
		for (int Jar = 0; Jar < 4; ++Jar)
		{
			Room.Batches.push_back(Buds(1.f + 20.f * Unit(), 100.f * Unit(), Dice() % 4 == 0 ? Unit() * 0.7f : 0.1f, Dice() % 5 == 0 ? 20.f * Unit() : 0.f));
		}
		const double Before = WeightOf(Room.Batches);
		Room.BringToDoor();
		Room.Economy.Today.MoneyIn = 0;
		for (int Move = 0; Move < 12; ++Move)
		{
			Room.In(static_cast<int>(Dice() % 5), Unit() * 12.f);
			if (Dice() % 15 == 0)
			{
				TipBack(Room.Tin);
			}
		}
		const double InTin = GramsIn(Room.Tin);
		const FCents Sticker = Room.Worth();
		const FCents Cash = Room.Economy.Cash;
		EXPECT_TRUE(InTin <= 28.001 && std::fabs(WeightOf(Room.Batches) - Before) < 0.0001, "nothing leaves the jars before the lid");
		const EResult Lid = Room.Shut();
		const double Gone = Before - WeightOf(Room.Batches);
		if (Lid == EResult::Done && InTin > 0.0)
		{
			EXPECT_TRUE(std::fabs(Gone - InTin) < 0.002, "visit " + std::to_string(Visit) + ": what left the jars is what was in the tin");
			EXPECT_TRUE(Room.Economy.Cash == Cash + Sticker && Room.Economy.Today.MoneyIn == Sticker, "and the sticker's price is paid");
			Paid += Sticker;
			Taken += Gone;
			++Sales;
		}
		else
		{
			EXPECT_TRUE(std::fabs(Gone) < 0.0001 && Room.Economy.Cash == Cash, "visit " + std::to_string(Visit) + ": no sale, nothing moved");
			if (Lid != EResult::Done)
			{
				Room.Advance(Room.Buyer.LeaveMinute);
			}
		}
	}
	EXPECT_TRUE(Sales > 500 && Room.Economy.Cash == Start + Paid && Paid <= static_cast<FCents>(Taken * 400.0) + 1,
		"sales " + std::to_string(Sales) + ", all of the cash from them");
}
