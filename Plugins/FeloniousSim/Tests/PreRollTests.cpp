// Automated tests for pre-rolls (demo version 4): rolled from Shake, sold at the door for a
// fixed price. Rules that hold whatever the tables say are checked with round numbers. The
// rest read the real tables, so they also check that the tuned numbers keep the design's
// promises: a harvest that went wrong is still worth something, and nobody has a reason to
// grow one on purpose.
// Run them with: bash Tools/test-sim.sh

#include "CraftData.h"
#include "EconomyData.h"
#include "PlantData.h"
#include "PreRollData.h"
#include "RecipeLearningData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeLearning.h"
#include "Economy/EconomyModel.h"
#include "Economy/PreRolls.h"
#include "Economy/PreRollsColumns.h"
#include "Growing/PlantModel.h"
#include "Saving/EconomySaveSections.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace PreRollSim;
namespace Econ = EconomySim;

namespace
{
	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	// Pre-rolls as demo version 4 has them.
	const FData& Version4()
	{
		static const SimTest::FPreRollDataLoad Loaded = SimTest::LoadPreRollData(DataFolder(), "FullDemo", 4);
		return Loaded.Data;
	}

	// Selling as this demo version has it: version one's rules, with the customers, grades and memories of the later one.
	const SimTest::FEconomyData& SellingIn(int Version)
	{
		static const std::vector<SimTest::FEconomyData> Loaded = []
		{
			std::vector<SimTest::FEconomyData> All(1);
			for (int Demo = 1; Demo <= 4; ++Demo)
			{
				All.push_back(SimTest::LoadEconomyData(DataFolder(), "VersionOne", Demo));
			}
			return All;
		}();
		return Loaded[static_cast<std::size_t>(Version)];
	}

	const SimTest::FCraftData& Crafting()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(DataFolder());
		return Loaded;
	}

	const PlantSim::FRules& Biology()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded.RulesRow("Demo");
	}

	constexpr FCents Dollars(std::int64_t Amount)
	{
		return Amount * 100;
	}

	// Made-up rules with round numbers: $2 each, four a visit, 10 g of buds a craft.
	FData RoundNumbers()
	{
		FData Data;
		Data.bEnabled = true;
		Data.Rules = { 2.f, 4.f };
		Data.ShakeGrams = 10.f;
		return Data;
	}

	// A finished craft that makes this many when it comes out perfectly.
	CraftSim::FCraftResult Work(float Finish, float Makes = 5.f)
	{
		CraftSim::FCraftResult Result;
		Result.OutputAmount = Makes;
		Result.Finish = Finish;
		return Result;
	}

	// The Roll_PreRolls craft, rolled this evenly (0 to 1).
	CraftSim::FCraftResult Hands(float Even)
	{
		return CraftSim::Craft(Crafting().Recipe("Roll_PreRolls"), Crafting().RulesFor("Demo", "Demo"), CraftSim::FCrafter{}, &Even, 1, 0.f);
	}

	// Dry buds of about this weight. Care runs from 0, a plant nobody looked after, to 1.
	PlantSim::FBatch Buds(float Grams, float Care, float MoldDays = 0.f)
	{
		PlantSim::FBatch Batch;
		Batch.Stage = PlantSim::EBatchStage::Curing;
		Batch.Moisture = 0.1f;
		Batch.DryGrams = Grams * (1.f - Batch.Moisture);
		Batch.PotencyPercent = 25.f * Care;
		Batch.Care = Care;
		Batch.AromaPotential = 100.f * Care;
		Batch.Consistency = 100.f * Care;
		Batch.TrimQuality = Care;
		Batch.DryProgress = 1.f;
		Batch.DaysToDry = 1.f;
		Batch.DrySmoothnessScore = 100.f * Care;
		Batch.MoldDays = MoldDays;
		return Batch;
	}

	PlantSim::EGrade GradeOf(const PlantSim::FBatch& Batch)
	{
		return PlantSim::GradeBatch(Batch, Biology()).Grade;
	}

	// Somebody at the door for their usual bag, with this much money to spend.
	struct FVisit
	{
		const Econ::FSetup* Setup = nullptr;
		Econ::FEconomy Economy;
		Econ::FEvents Events;
		int Customer = -1;

		Econ::FOrder& Order() { return Economy.Orders.front(); }
		FCents& Budget() { return Economy.Customers[static_cast<std::size_t>(Customer)].BudgetLeft; }
		int Take(const FData& Data) const { return WillBuy(Economy, *Setup, 1, Data); }
		int Sell(FPile& Pile, int Offered, const FData& Data) { return SellAtDoor(Economy, *Setup, 1, Pile, Offered, Data, Events); }
	};

	FVisit Knock(const std::string& Name, FCents Budget, int Version = 4)
	{
		const SimTest::FEconomyData& Selling = SellingIn(Version);
		FVisit Visit;
		Visit.Setup = &Selling.Setup;
		Visit.Customer = Selling.CustomerIndex(Name);
		Visit.Economy = Econ::NewEconomy(Selling.Setup, Econ::StartOfDay(3) + 18 * Econ::MinutesPerHour, 22, Visit.Events);
		Visit.Events.clear();
		Econ::FOrder Order;
		Order.Id = 1;
		Order.Customer = Visit.Customer;
		Order.Package = Selling.Setup.Customers[static_cast<std::size_t>(Visit.Customer)].UsualOrder;
		Order.Status = Econ::EOrderStatus::AtDoor;
		Order.VisitMinute = Order.KnockMinute = Visit.Economy.Minute;
		Order.LeaveMinute = Visit.Economy.Minute + 60;
		Visit.Economy.Orders.assign(1, Order);
		Visit.Economy.NextOrderId = 2;
		Visit.Budget() = Budget;
		return Visit;
	}

	// What a regular pays for their usual bag of Good product.
	FCents UsualBag(const FVisit& Visit)
	{
		const Econ::FCustomer& Row = Visit.Setup->Customers[static_cast<std::size_t>(Visit.Customer)];
		return Econ::BagPrice(Row.PaysPerGram, Visit.Setup->PackageSizes[static_cast<std::size_t>(Row.UsualOrder)].Grams);
	}

	int CountOf(const Econ::FEvents& Events, Econ::EEventType Type)
	{
		return static_cast<int>(std::count_if(Events.begin(), Events.end(), [Type](const Econ::FEvent& Event) { return Event.Type == Type; }));
	}
}

// ---------------------------------------------------------------------------
// The tables

SIM_TEST("the numbers for pre-rolls load cleanly, and they arrive with demo version 4: versions 1 to 3 have none")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FPreRollDataLoad Load = SimTest::LoadPreRollData(DataFolder(), Preset);
		EXPECT_TRUE(Load.Problems.empty(), Load.Problems.empty() ? "" : Load.Problems.front());
	}
	for (int Version = 1; Version <= 6; ++Version)
	{
		const bool bOn = SimTest::LoadPreRollData(DataFolder(), "FullDemo", Version).Data.bEnabled;
		EXPECT_TRUE(bOn == (Version >= 4), "demo version " + std::to_string(Version) + (bOn ? " has" : " doesn't have") + " pre-rolls");
	}
}

SIM_TEST("the check on the pre-roll numbers catches free ones, half ones and ones made of nothing")
{
	const auto Named = [](auto Change)
	{
		FData Data = RoundNumbers();
		Change(Data);
		std::string Columns;
		ValidateData(Data, [&Columns](const char* Column, const char*) { Columns += std::string(Columns.empty() ? "" : ", ") + Column; });
		return Columns;
	};
	EXPECT_TRUE(Named([](FData&) {}).empty(), "the round numbers are fine");
	EXPECT_TRUE(Named([](FData& D) { D.Rules.PriceUSD = 0.f; }) == "PriceUSD", "a price of nothing");
	EXPECT_TRUE(Named([](FData& D) { D.Rules.MostPerVisit = 2.5f; }) == "MostPerVisit", "half a pre-roll");
	EXPECT_TRUE(Named([](FData& D) { D.Rules.MostPerVisit = 0.f; }) == "MostPerVisit", "a customer who never takes one");
	EXPECT_TRUE(Named([](FData& D) { D.ShakeGrams = 0.f; }) == "Input1Amount", "a recipe that takes no buds");
	EXPECT_TRUE(!Named([](FData& D) { D.Rules.PriceUSD = std::numeric_limits<float>::quiet_NaN(); }).empty(), "a price that isn't a number");
}

// ---------------------------------------------------------------------------
// Rolling

SIM_TEST("rolling takes the recipe's grams of Shake out of the batch and adds what held together to the pile")
{
	PlantSim::FBatch Batch = Buds(25.f, 0.f);
	EXPECT_TRUE(GradeOf(Batch) == PlantSim::EGrade::Shake, "a plant nobody looked after is Shake");
	FPile Pile;
	EXPECT_TRUE(CanRoll(RoundNumbers(), Batch, Biology()) == EResult::Done, "it can be rolled");
	EXPECT_TRUE(Roll(Pile, RoundNumbers(), Batch, Biology(), Work(1.f)) == EResult::Done && Pile.Count == 5, "five from a perfect craft");
	EXPECT_NEAR(PlantSim::WeightGrams(Batch), 15.f, 1e-3, "10 g are gone from the batch");
	EXPECT_TRUE(Roll(Pile, RoundNumbers(), Batch, Biology(), Work(0.6f)) == EResult::Done && Pile.Count == 8, "three more from a middling one, for the same buds");
	EXPECT_NEAR(PlantSim::WeightGrams(Batch), 5.f, 1e-3, "10 g again");
	EXPECT_TRUE(Roll(Pile, RoundNumbers(), Batch, Biology(), Work(1.f)) == EResult::NotEnough && Pile.Count == 8, "5 g aren't enough");
	EXPECT_NEAR(PlantSim::WeightGrams(Batch), 5.f, 1e-3, "and they stay in the batch");
}

SIM_TEST("only Shake can be rolled: anything better is refused and stays in its batch")
{
	int Refused = 0;
	for (int Step = 0; Step <= 20; ++Step)
	{
		PlantSim::FBatch Batch = Buds(25.f, static_cast<float>(Step) / 20.f);
		const bool bShake = GradeOf(Batch) == PlantSim::EGrade::Shake;
		FPile Pile;
		const EResult Result = Roll(Pile, RoundNumbers(), Batch, Biology(), Work(1.f));
		EXPECT_TRUE(Result == (bShake ? EResult::Done : EResult::NotShake), "a batch with care " + SimTest::Num(static_cast<double>(Step) / 20.0));
		EXPECT_TRUE(bShake || (Pile.Count == 0 && std::fabs(PlantSim::WeightGrams(Batch) - 25.f) < 1e-3f), "nothing left the better batch");
		Refused += bShake ? 0 : 1;
	}
	EXPECT_TRUE(Refused > 5 && Refused < 21, "with batches on both sides of the line");
}

SIM_TEST("damp buds, an empty batch and a craft that made nothing roll nothing, and use nothing up")
{
	PlantSim::FBatch Damp = Buds(25.f, 0.f);
	Damp.Moisture = 0.6f;
	const float Before = PlantSim::WeightGrams(Damp);
	FPile Pile;
	EXPECT_TRUE(Roll(Pile, RoundNumbers(), Damp, Biology(), Work(1.f)) == EResult::NotDry && PlantSim::WeightGrams(Damp) == Before, "they have to dry first, like buds for a bag");
	PlantSim::FBatch Empty;
	EXPECT_TRUE(Roll(Pile, RoundNumbers(), Empty, Biology(), Work(1.f)) == EResult::NotEnough, "there's nothing in it");
	PlantSim::FBatch Batch = Buds(25.f, 0.f);
	EXPECT_TRUE(Roll(Pile, RoundNumbers(), Batch, Biology(), CraftSim::FCraftResult{}) == EResult::NothingMade, "no work at all");
	CraftSim::FCraftResult Ruined = Work(1.f);
	Ruined.bRuined = true;
	EXPECT_TRUE(Roll(Pile, RoundNumbers(), Batch, Biology(), Ruined) == EResult::NothingMade, "nor a ruined one");
	EXPECT_TRUE(Pile.Count == 0 && std::fabs(PlantSim::WeightGrams(Batch) - 25.f) < 1e-3f, "and the buds are all still there");
}

SIM_TEST("one moldy batch spoils the pile it goes in, and an empty pile starts clean again")
{
	PlantSim::FBatch Clean = Buds(50.f, 0.f);
	PlantSim::FBatch Moldy = Buds(50.f, 0.f, 3.f);
	const float Bad = PlantSim::GradeBatch(Moldy, Biology()).Safety;
	FPile Pile;
	Roll(Pile, RoundNumbers(), Clean, Biology(), Work(1.f));
	EXPECT_NEAR(Pile.Safety, 100.f, 1e-3, "clean buds");
	Roll(Pile, RoundNumbers(), Moldy, Biology(), Work(1.f));
	EXPECT_TRUE(Bad < 100.f && Pile.Safety == Bad, "nobody can tell which ones they were");
	Roll(Pile, RoundNumbers(), Clean, Biology(), Work(1.f));
	EXPECT_TRUE(Pile.Safety == Bad, "and clean ones on top don't help");
	Pile.Count = 0;
	Roll(Pile, RoundNumbers(), Clean, Biology(), Work(1.f));
	EXPECT_NEAR(Pile.Safety, 100.f, 1e-3, "once they're all gone, the next lot is as clean as its buds");
}

// ---------------------------------------------------------------------------
// The recipe

SIM_TEST("the recipe takes buds and papers at the table, everybody knows it from version 4, and a pack of papers lasts a few crafts")
{
	const SimTest::FCraftRecipeRow& Row = Crafting().Recipes.at("Roll_PreRolls");
	EXPECT_TRUE(Row.Version == 4 && Row.Station == "Table" && Row.Inputs[0] == "Buds" && Row.Inputs[1] == "RollingPaper" && Row.Output == "PreRoll", "what it needs and makes");
	EXPECT_TRUE(CraftSim::InputNeeded(Row.Recipe, 0, 0.f) == Version4().ShakeGrams, "the model takes the grams the recipe asks for");
	EXPECT_TRUE(CraftSim::InputNeeded(Row.Recipe, 1, 0.f) == Row.Recipe.OutputAmount, "a paper each");
	const SimTest::FLearningData Learning = SimTest::LoadLearningData(DataFolder());
	EXPECT_TRUE(CraftSim::Knows({}, Learning.In(4), "Roll_PreRolls") && !CraftSim::Knows({}, Learning.In(3), "Roll_PreRolls"), "known from version 4, and not before it");
	CraftSim::FCraftContext Context;
	Context.bKnowsRecipe = Context.bAtStation = Context.bHasTool = true;
	Context.InputsOnHand[0] = Version4().ShakeGrams;
	Context.InputsOnHand[1] = Row.Recipe.OutputAmount;
	EXPECT_TRUE(CraftSim::CheckCanCraft(Row.Recipe, Context) == CraftSim::ECraftCheck::Ok, "enough of both");
	Context.InputsOnHand[1] -= 1.f;
	EXPECT_TRUE(CraftSim::CheckCanCraft(Row.Recipe, Context) == CraftSim::ECraftCheck::MissingInput, "one paper short");
	const std::string Pack = SimTest::FCraftData::Text(Crafting().Items, "RollingPaper", "BoughtAs");
	EXPECT_GT(SimTest::FCraftData::Number(Crafting().Equipment, Pack, "Uses"), 3.f * Row.Recipe.OutputAmount, "a pack lasts");
}

SIM_TEST("care makes all of them hold together and a rush loses some, but there's always something to sell")
{
	const int Perfect = static_cast<int>(Crafting().Recipe("Roll_PreRolls").OutputAmount);
	const int Careful = HowMany(Hands(0.95f));
	const int Rushed = HowMany(Hands(0.6f));
	const int Careless = HowMany(Hands(0.f));
	EXPECT_TRUE(Careful == Perfect, "close to even is perfect");
	EXPECT_TRUE(Rushed < Careful && Careless < Rushed && Careless > 0, "a rush shows, and not trying shows more");
	std::printf("    %d hold together out of %d with care, %d in a rush and %d without trying\n", Careful, Perfect, Rushed, Careless);
}

// ---------------------------------------------------------------------------
// Selling

SIM_TEST("a customer at the door buys pre-rolls at the fixed price, and still buys the bag they came for")
{
	FVisit Lenny = Knock("Lenny", Dollars(170));
	FPile Pile{ 10, 100.f };
	const FCents Jar = Lenny.Economy.Cash;
	EXPECT_TRUE(Lenny.Sell(Pile, 2, RoundNumbers()) == 2, "two at $2");
	EXPECT_TRUE(Pile.Count == 8 && Lenny.Economy.Cash == Jar + Dollars(4) && Lenny.Budget() == Dollars(166), "they leave the pile, and his money is in the jar");
	EXPECT_TRUE(Lenny.Economy.Today.MoneyIn == Dollars(4) && Lenny.Economy.Today.PreRollsSold == 2, "the day's summary has them");
	EXPECT_TRUE(Lenny.Economy.Today.BagsSold == 0 && Lenny.Economy.Today.GramsSold == 0.f, "and doesn't call them bags");
	EXPECT_TRUE(CountOf(Lenny.Events, Econ::EEventType::PreRollsSold) == 1, "one event for the two");
	const Econ::FEvent& Event = Lenny.Events.back();
	EXPECT_TRUE(Event.Type == Econ::EEventType::PreRollsSold && Event.Count == 2 && Event.Amount == Dollars(4) && Event.Customer == Lenny.Customer && Event.OrderId == 1, "with who, how many and how much");
	EXPECT_TRUE(Lenny.Economy.Orders.size() == 1 && Lenny.Order().Status == Econ::EOrderStatus::AtDoor && Lenny.Order().bDoorAnswered, "he's still there, and knows you're in");

	Econ::FBag Bag;
	Bag.Grams = 7.f;
	Econ::SetPricePerGram(Lenny.Economy, *Lenny.Setup, Dollars(9));
	EXPECT_TRUE(Econ::OfferBag(Lenny.Economy, *Lenny.Setup, 1, Bag, Lenny.Events) == Econ::EOfferResult::Sold, "for his bag");
	EXPECT_TRUE(Lenny.Economy.Today.BagsSold == 1 && Lenny.Economy.Orders.empty(), "and then he goes home");
}

SIM_TEST("they take a few per visit, however you offer them, and no more than you have")
{
	FVisit Lenny = Knock("Lenny", UsualBag(Knock("Lenny", 0)) + Dollars(60));
	FPile Pile{ 10, 100.f };
	EXPECT_TRUE(Lenny.Take(RoundNumbers()) == 4, "four is the most the round rules allow");
	EXPECT_TRUE(Lenny.Sell(Pile, 0, RoundNumbers()) == 0 && Lenny.Sell(Pile, -3, RoundNumbers()) == 0 && Lenny.Events.empty(), "offering none sells none, and says nothing");
	EXPECT_TRUE(!Lenny.Order().bDoorAnswered, "nor opens the door");
	EXPECT_TRUE(Lenny.Sell(Pile, 3, RoundNumbers()) == 3 && Lenny.Take(RoundNumbers()) == 1, "three, and he'd take one more");
	EXPECT_TRUE(Lenny.Sell(Pile, 10, RoundNumbers()) == 1 && Pile.Count == 6, "so one more it is");
	EXPECT_TRUE(Lenny.Sell(Pile, 10, RoundNumbers()) == 0 && Pile.Count == 6, "asking again doesn't change his mind");
	FVisit Next = Knock("Lenny", UsualBag(Lenny) + Dollars(60));
	FPile Two{ 2, 100.f };
	EXPECT_TRUE(Next.Sell(Two, 4, RoundNumbers()) == 2 && Two.Count == 0 && Next.Take(RoundNumbers()) == 2, "next time he takes the two you have, and would take two more");
}

SIM_TEST("they pay with change: money that could buy another of their usual bags stays in their pocket")
{
	const FCents Bag = UsualBag(Knock("Kai", 0));
	EXPECT_TRUE(Bag > Dollars(10), "a bag costs more than a few pre-rolls");
	for (const FCents Bags : { 1, 2, 3 })
	{
		EXPECT_TRUE(Knock("Kai", Bags * Bag).Take(RoundNumbers()) == 0, "exactly " + std::to_string(Bags) + " bags' worth leaves no change");
		EXPECT_TRUE(Knock("Kai", Bags * Bag + Dollars(5)).Take(RoundNumbers()) == 2, "$5 more is two at $2");
		EXPECT_TRUE(Knock("Kai", Bags * Bag - 1).Take(RoundNumbers()) == 4, "a cent short of the next bag is all change");
	}
}

SIM_TEST("what they owe you comes before extras, and somebody buying on credit has no change")
{
	const FCents Bag = UsualBag(Knock("Lenny", 0));
	FVisit Owes = Knock("Lenny", Bag + Dollars(20));
	Owes.Economy.Regulars[static_cast<std::size_t>(Owes.Customer)].Owed = Dollars(15);
	EXPECT_TRUE(Owes.Take(RoundNumbers()) == 2, "$20 of change, $15 of it already yours");
	Owes.Economy.Regulars[static_cast<std::size_t>(Owes.Customer)].Owed = Dollars(63);
	EXPECT_TRUE(Owes.Take(RoundNumbers()) == 0, "and a bigger debt takes all of it");
	FVisit Later = Knock("Lenny", Dollars(20));
	EXPECT_TRUE(Later.Take(RoundNumbers()) == 4, "$20 is change when he pays for the bag");
	Later.Order().bOnCredit = true;
	EXPECT_TRUE(Later.Take(RoundNumbers()) == 0, "but not when he has just asked to pay later");
}

SIM_TEST("the price is fixed: your price per gram, the buyer and their trust don't move it")
{
	for (const char* Name : { "Lenny", "Kai", "Nadia", "Stranger", "Undercover" })
	{
		for (const FCents PerGram : { Dollars(4), Dollars(10), Dollars(30) })
		{
			for (const double Trust : { 0.0, 50.0, 100.0 })
			{
				FVisit Visit = Knock(Name, UsualBag(Knock(Name, 0)) + Dollars(9));
				Econ::SetPricePerGram(Visit.Economy, *Visit.Setup, PerGram);
				Visit.Economy.Regulars[static_cast<std::size_t>(Visit.Customer)].Trust = Trust;
				FPile Pile{ 10, 100.f };
				const FCents Jar = Visit.Economy.Cash;
				EXPECT_TRUE(Visit.Sell(Pile, 1, Version4()) == 1 && Visit.Economy.Cash - Jar == std::llround(static_cast<double>(Version4().Rules.PriceUSD) * 100.0),
					std::string(Name) + " pays the price in the table");
			}
		}
	}
}

SIM_TEST("nobody buys one unless they're standing at the door")
{
	const FCents Money = UsualBag(Knock("Lenny", 0)) + Dollars(20);
	FPile Pile{ 10, 100.f };
	for (const Econ::EOrderStatus Status : { Econ::EOrderStatus::Planned, Econ::EOrderStatus::Texted, Econ::EOrderStatus::Accepted, Econ::EOrderStatus::Haggling })
	{
		FVisit Visit = Knock("Lenny", Money);
		Visit.Order().Status = Status;
		EXPECT_TRUE(Visit.Take(RoundNumbers()) == 0 && Visit.Sell(Pile, 4, RoundNumbers()) == 0, "not while the order is at step " + std::to_string(static_cast<int>(Status)));
	}
	FVisit Visit = Knock("Lenny", Money);
	EXPECT_TRUE(SellAtDoor(Visit.Economy, *Visit.Setup, 7, Pile, 4, RoundNumbers(), Visit.Events) == 0, "nor for an order that doesn't exist");
	FData Off = RoundNumbers();
	Off.bEnabled = false;
	EXPECT_TRUE(Visit.Take(Off) == 0 && Visit.Sell(Pile, 4, Off) == 0, "nor while pre-rolls are switched off, even with a pile to hand");
	Visit.Economy.bEvicted = true;
	EXPECT_TRUE(Visit.Sell(Pile, 4, RoundNumbers()) == 0, "nor once you've been evicted");
	EXPECT_TRUE(Pile.Count == 10 && Visit.Events.empty(), "and nothing left the pile");
}

SIM_TEST("moldy pre-rolls make the buyer sick like a moldy bag does, so they're no way around a bad batch")
{
	const auto SickAfter = [](const char* Name, float Safety)
	{
		FVisit Visit = Knock(Name, UsualBag(Knock(Name, 0)) + Dollars(9));
		FPile Pile{ 3, Safety };
		EXPECT_TRUE(Visit.Sell(Pile, 1, Version4()) == 1, "sold");
		Econ::SendAway(Visit.Economy, *Visit.Setup, 1, Visit.Events);
		Visit.Economy.Orders.clear();
		Econ::AdvanceTo(Visit.Economy, *Visit.Setup, Visit.Economy.Minute + 2 * Econ::MinutesPerDay, Visit.Events);
		return std::count_if(Visit.Events.begin(), Visit.Events.end(), [&Visit](const Econ::FEvent& Event)
		{
			return Event.Type == Econ::EEventType::GotSick && Event.Customer == Visit.Customer;
		});
	};
	EXPECT_TRUE(SickAfter("Lenny", 0.f) == 1, "Lenny is sick, once");
	EXPECT_TRUE(SickAfter("Lenny", 100.f) == 0, "clean ones hurt nobody");
	EXPECT_TRUE(SickAfter("Undercover", 0.f) == 0, "and his go in an evidence bag");
}

SIM_TEST("saving with somebody at the door doesn't get you a second helping")
{
	FVisit Lenny = Knock("Lenny", UsualBag(Knock("Lenny", 0)) + Dollars(40));
	FPile Pile{ 10, 100.f };
	Lenny.Sell(Pile, 3, RoundNumbers());
	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Lenny.Economy, *Lenny.Setup);
	Econ::FEvents Ignored;
	Econ::FEconomy Loaded = Econ::NewEconomy(*Lenny.Setup, 0, 1, Ignored);
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, *Lenny.Setup, Loaded, Notes, Problem), Problem);
	EXPECT_TRUE(WillBuy(Loaded, *Lenny.Setup, 1, RoundNumbers()) == 1, "he had three, so he'd take one more");
	EXPECT_TRUE(Loaded.Today.PreRollsSold == 3, "and the day still counts them");
}

// ---------------------------------------------------------------------------
// What they're for

SIM_TEST("Shake sells: at the phone's usual price nobody takes a bag of it, and pre-rolls bring more than bags would at any price")
{
	const SimTest::FEconomyData& Selling = SellingIn(4);
	const double PerGram = static_cast<double>(Version4().Rules.PriceUSD) * static_cast<double>(HowMany(Hands(0.95f))) / static_cast<double>(Version4().ShakeGrams);
	const auto InABag = [&Selling](const Econ::FCustomer& Customer, PlantSim::EGrade Grade)
	{
		return static_cast<double>(Customer.PaysPerGram) / 100.0 * static_cast<double>(Selling.Setup.GradeMultiplier[static_cast<int>(Grade)]);
	};
	for (const char* Name : { "Lenny", "Kai", "Nadia", "Stranger", "Referral" })
	{
		FVisit Visit = Knock(Name, UsualBag(Knock(Name, 0)) + Dollars(20));
		Econ::FBag Bag;
		Bag.Grams = Visit.Setup->PackageSizes[static_cast<std::size_t>(Visit.Order().Package)].Grams;
		Bag.Grade = PlantSim::EGrade::Shake;
		EXPECT_TRUE(Visit.Take(Version4()) > 0, std::string(Name) + " takes a pre-roll");
		EXPECT_TRUE(Econ::OfferBag(Visit.Economy, *Visit.Setup, 1, Bag, Visit.Events) == Econ::EOfferResult::WalkedAway, std::string(Name) + " walks away from a bag of Shake at $10 a gram");
		const Econ::FCustomer& Customer = Selling.Setup.Customers[static_cast<std::size_t>(Visit.Customer)];
		EXPECT_GT(PerGram, InABag(Customer, PlantSim::EGrade::Shake), "a careful roll is worth more than Shake in a bag");
		EXPECT_LT(PerGram, InABag(Customer, PlantSim::EGrade::Mids), "but less than the next grade up, so nobody grows Shake on purpose");
	}
	std::printf("    a gram of Shake brings $%.2f rolled with care, and $%.2f in a bag to Lenny\n", PerGram,
		InABag(Selling.Setup.Customers[static_cast<std::size_t>(Selling.CustomerIndex("Lenny"))], PlantSim::EGrade::Shake));
}

// ---------------------------------------------------------------------------
// Earlier versions, and the rest of the game

namespace
{
	// Two weeks of selling Good bags to everyone who texts, by a player who also rolls whatever
	// Shake they have every morning and offers pre-rolls to everybody who knocks.
	struct FTwoWeeks
	{
		std::string Log; // every event, and the cash after every hour
		int Bags = 0;
		int PreRolls = 0;
		FCents BagMoney = 0;
		FCents PreRollMoney = 0;
		float ShakeLeft = 0.f;
		std::uint64_t Dice = 0;
	};

	FTwoWeeks PlayTwoWeeks(const Econ::FSetup& Selling, const FData* PreRolls, std::uint64_t Seed, float ShakeGrams = 30.f)
	{
		FTwoWeeks Out;
		Econ::FEvents First;
		Econ::FEconomy Economy = Econ::NewEconomy(Selling, Selling.Rules.WakeUpHour * Econ::MinutesPerHour, Seed, First);
		PlantSim::FBatch Shake = Buds(ShakeGrams, 0.f);
		FPile Pile;
		while (Economy.Minute < Econ::StartOfDay(15))
		{
			Econ::FEvents Events;
			Econ::AdvanceTo(Economy, Selling, Economy.Minute + Econ::MinutesPerHour, Events);
			if (PreRolls != nullptr && Econ::HourOf(Economy.Minute) == 9)
			{
				Roll(Pile, *PreRolls, Shake, Biology(), Hands(0.95f));
			}
			for (std::size_t Index = 0; Index < Events.size(); ++Index)
			{
				const Econ::FEvent Event = Events[Index];
				Out.Log += std::to_string(static_cast<int>(Event.Type)) + "@" + std::to_string(Event.Minute) + "=" + std::to_string(Event.Amount) + ";";
				if (Event.Type == Econ::EEventType::SaleCompleted)
				{
					Out.Bags += 1;
					Out.BagMoney += Event.Amount;
				}
				else if (Event.Type == Econ::EEventType::PreRollsSold)
				{
					Out.PreRolls += Event.Count;
					Out.PreRollMoney += Event.Amount;
				}
				Econ::FEvents More;
				if (Event.Type == Econ::EEventType::OrderTexted)
				{
					Econ::AnswerOrder(Economy, Selling, Event.OrderId, true, More);
				}
				else if (Event.Type == Econ::EEventType::VisitorArrived)
				{
					if (PreRolls != nullptr)
					{
						SellAtDoor(Economy, Selling, Event.OrderId, Pile, 100, *PreRolls, More);
					}
					if (const Econ::FOrder* Order = Econ::FindOrder(Economy, Event.OrderId))
					{
						Econ::FBag Bag;
						Bag.Grams = Selling.PackageSizes[static_cast<std::size_t>(Order->Package)].Grams;
						if (Econ::OfferBag(Economy, Selling, Event.OrderId, Bag, More) == Econ::EOfferResult::Haggling)
						{
							Econ::AnswerHaggle(Economy, Selling, Event.OrderId, Econ::EHaggleAnswer::MeetInMiddle, More);
						}
					}
				}
				Events.insert(Events.end(), More.begin(), More.end());
			}
			Out.Log += "cash " + std::to_string(Economy.Cash) + "\n";
		}
		Out.ShakeLeft = PlantSim::WeightGrams(Shake);
		Out.Dice = Economy.RandomState;
		return Out;
	}
}

SIM_TEST("two weeks of demo versions 1 to 3, with and without pre-rolls wired in, are the same to the minute and the cent")
{
	for (int Version = 1; Version <= 4; ++Version)
	{
		const std::string Name = "version " + std::to_string(Version);
		const SimTest::FEconomyData& Selling = SellingIn(Version);
		const FData Data = SimTest::LoadPreRollData(DataFolder(), "FullDemo", Version).Data;
		EXPECT_TRUE(Selling.Problems.empty(), Selling.Problems.empty() ? "" : Selling.Problems.front());
		for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
		{
			const FTwoWeeks Plain = PlayTwoWeeks(Selling.Setup, nullptr, Seed);
			const FTwoWeeks Wired = PlayTwoWeeks(Selling.Setup, &Data, Seed);
			EXPECT_TRUE(Plain.Bags >= 5, Name + ": plenty of sales to compare");
			if (Version < 4)
			{
				EXPECT_TRUE(Wired.Log == Plain.Log && Wired.Dice == Plain.Dice, Name + ": the same texts, sales, rent and dice, and the same cash after every hour");
				EXPECT_TRUE(Wired.PreRolls == 0 && Wired.ShakeLeft == Plain.ShakeLeft, Name + ": nothing was rolled, and nothing was sold");
			}
			else
			{
				// The comparison can fail: in version 4 the same player sells some.
				EXPECT_TRUE(Wired.Log != Plain.Log && Wired.PreRolls > 0, Name + " has pre-rolls to sell");
			}
		}
	}
}

SIM_TEST("pre-rolls are a small extra: they don't cost you bags, and bags stay the business")
{
	const Econ::FSetup& Selling = SellingIn(4).Setup;
	const int Runs = 200;
	double Bags = 0.0;
	double BagsWith = 0.0;
	double BagMoney = 0.0;
	double BagMoneyWith = 0.0;
	double Extra = 0.0;
	double Sold = 0.0;
	for (std::uint64_t Seed = 1; Seed <= Runs; ++Seed)
	{
		const FTwoWeeks Plain = PlayTwoWeeks(Selling, nullptr, Seed);
		const FTwoWeeks With = PlayTwoWeeks(Selling, &Version4(), Seed, 300.f); // more Shake than anyone will buy
		Bags += Plain.Bags / static_cast<double>(Runs);
		BagsWith += With.Bags / static_cast<double>(Runs);
		BagMoney += static_cast<double>(Plain.BagMoney) / 100.0 / Runs;
		BagMoneyWith += static_cast<double>(With.BagMoney) / 100.0 / Runs;
		Extra += static_cast<double>(With.PreRollMoney) / 100.0 / Runs;
		Sold += With.PreRolls / static_cast<double>(Runs);
	}
	std::printf("    two weeks sell %.1f bags for $%.0f without pre-rolls, and %.1f for $%.0f plus %.1f pre-rolls for $%.0f with them\n",
		Bags, BagMoney, BagsWith, BagMoneyWith, Sold, Extra);
	EXPECT_GT(BagsWith, 0.98 * Bags, "as many bags, near enough");
	EXPECT_GT(BagMoneyWith, 0.98 * BagMoney, "for as much money");
	EXPECT_GT(Extra, 30.0, "a harvest that went wrong is worth the trouble");
	EXPECT_LT(Extra, 0.25 * BagMoney, "and it never becomes the business");
}

// ---------------------------------------------------------------------------
// Broken numbers

SIM_TEST("broken numbers can't make pre-rolls or cash out of nothing")
{
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const float Infinity = std::numeric_limits<float>::infinity();
	for (const float Bad : { NaN, Infinity, -Infinity, -1.f, 0.f })
	{
		const std::string What = "with " + SimTest::Num(static_cast<double>(Bad));
		FData Broken = RoundNumbers();
		Broken.Rules.PriceUSD = Bad;
		FPile Pile{ 10, 100.f };
		FVisit Lenny = Knock("Lenny", Dollars(170));
		const FCents Jar = Lenny.Economy.Cash;
		EXPECT_TRUE(Lenny.Sell(Pile, 4, Broken) == 0 && Lenny.Economy.Cash == Jar && Pile.Count == 10, What + " as the price, none are sold");
		Broken = RoundNumbers();
		Broken.Rules.MostPerVisit = Bad;
		EXPECT_TRUE(Lenny.Sell(Pile, 4, Broken) == 0, What + " as the most per visit, none are sold");
		Broken = RoundNumbers();
		Broken.ShakeGrams = Bad;
		PlantSim::FBatch Batch = Buds(25.f, 0.f);
		EXPECT_TRUE(Roll(Pile, Broken, Batch, Biology(), Work(1.f)) == EResult::NotEnough && Pile.Count == 10, What + " as the grams, none are rolled");
		EXPECT_TRUE(HowMany(Work(Bad)) <= 0 || Bad > 0.f, What + " as the finish, none hold together");
		EXPECT_TRUE(HowMany(Work(1.f, Bad)) == 0, What + " as the output, none are made");
	}
	EXPECT_TRUE(HowMany(Work(50.f)) == 5, "a finish past perfect makes no more than the recipe does");
	FVisit Lost = Knock("Lenny", Dollars(170));
	Lost.Order().Customer = 99;
	EXPECT_TRUE(Lost.Take(RoundNumbers()) == 0, "nor does a customer who isn't in the tables buy any");
	Lost.Order().Customer = Lost.Customer;
	Lost.Order().Package = -1;
	EXPECT_TRUE(Lost.Take(RoundNumbers()) == 0, "nor an order for no size at all");
}
