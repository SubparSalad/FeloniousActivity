// Automated tests for regulars ordering bigger bags ("Regulars order bigger bags" in
// docs/proposals/lamps-and-gear.md): the steps up and down, what each bag is worth, their money
// for the week, and whether going up and down sizes on purpose pays.
// Run them with: bash Tools/test-sim.sh

#include "EconomyData.h"
#include "TestFramework.h"

#include "Economy/BiggerBags.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace BiggerBagSim;
using EconomySim::FPackageSize;

namespace
{
	// ---- The design's starting values. TO MOVE INTO THE TABLES ---------------------------------
	// Data/Core/DT_GameRules.csv: columns BiggerBagsFromDay, BagsToStepUp, BigBagFromGrams,
	// BigBagPriceShare and BagsAWeekCovered.
	const FRules Rules{ 15, 2, 14.f, 0.6f, 2 };
	// Data/Economy/DT_Customers.csv: column TopOrder (UsualOrder is there already).
	struct FTop
	{
		const char* Name;
		const char* TopOrder;
	};
	constexpr FTop Tops[] = { { "Lenny", "Ounce" }, { "Kai", "Ounce" }, { "Nadia", "Half" } };
	// --------------------------------------------------------------------------------------------

	constexpr int Day = 15; // the first day it all works

	struct FRegular
	{
		FPerson Person;
		FCents PaysPerGram = 0;
		FCents WeeklyBudget = 0;
	};

	// The real tables: every bag size whichever version lets it in, the three regulars of
	// version one, and the grades a price follows.
	struct FWorld
	{
		std::vector<FPackageSize> Sizes;
		std::vector<FRegular> Regulars;
		EconomySim::FSetup Setup;

		int Size(const std::string& Name) const
		{
			for (std::size_t Index = 0; Index < Sizes.size(); ++Index)
			{
				if (Sizes[Index].Name == Name)
				{
					return static_cast<int>(Index);
				}
			}
			EXPECT_TRUE(false, "there is a size called " + Name);
			return 0;
		}

		const FRegular& Regular(const std::string& Name) const
		{
			for (const FRegular& Row : Regulars)
			{
				if (Row.Person.Name == Name)
				{
					return Row;
				}
			}
			EXPECT_TRUE(false, "there is a regular called " + Name);
			return Regulars.front();
		}

		FCents Worth(const FRegular& Who, int Package, float Scale, int On = Day) const
		{
			return BagWorth(Rules, Sizes, Who.PaysPerGram, Package, Scale, On);
		}
	};

	const FWorld& World()
	{
		static const FWorld Loaded = []
		{
			const char* Root = std::getenv("SIM_REPO_ROOT");
			const std::string Folder = std::string(Root ? Root : ".") + "/Data";
			const SimTest::FEconomyData Data = SimTest::LoadEconomyData(Folder, "GrowersCut");
			std::vector<std::string> Problems = Data.Problems;
			const SimTest::FTableReader Table = SimTest::OpenTable(Folder, "Economy/DT_PackageSizes.csv", Problems);
			FWorld Load;
			Load.Setup = Data.Setup;
			for (const std::vector<std::string>& Row : Table.Table.Rows)
			{
				FPackageSize Size;
				Size.Name = Table.Text(Row, "Name");
				Size.Grams = static_cast<float>(Table.Number(Row, "Grams"));
				EconomySim::DollarsToCents(Table.Number(Row, "StreetPriceUSD"), Size.StreetPrice);
				Load.Sizes.push_back(Size);
			}
			for (const FTop& Top : Tops)
			{
				for (const EconomySim::FCustomer& Customer : Data.Setup.Customers)
				{
					if (Customer.Name == Top.Name)
					{
						const std::string& Usual = Data.Setup.PackageSizes[static_cast<std::size_t>(Customer.UsualOrder)].Name;
						const FPerson Person{ Customer.Name, Load.Size(Usual), Load.Size(Top.TopOrder) };
						Load.Regulars.push_back({ Person, Customer.PaysPerGram, Customer.WeeklyBudget });
					}
				}
			}
			EXPECT_TRUE(Problems.empty() && Load.Regulars.size() == 3, "the tables load");
			return Load;
		}();
		return Loaded;
	}

	float ScaleOf(PlantSim::EGrade Grade)
	{
		EconomySim::FBag Bag;
		Bag.Grade = Grade;
		return EconomySim::QualityPriceScale(World().Setup, Bag);
	}

	float Grams(int Package)
	{
		return World().Sizes[static_cast<std::size_t>(Package)].Grams;
	}

	FStep After(const FRegular& Who, const FState& State, EBagResult Bag, int On = Day)
	{
		return AfterBag(Rules, World().Sizes, Who.Person, State, Bag, On);
	}

	bool Same(const FState& Left, const FState& Right)
	{
		return Left.Package == Right.Package && Left.FairBags == Right.FairBags;
	}
}

SIM_TEST("Bigger bags: the design's price table comes out of the real tables")
{
	struct FRow
	{
		PlantSim::EGrade Grade;
		FCents Half, Ounce;
	};
	const FRow Rows[] = {
		{ PlantSim::EGrade::Mids, 5000, 9200 },
		{ PlantSim::EGrade::Good, 7200, 13200 },
		{ PlantSim::EGrade::Loud, 10800, 19800 },
		{ PlantSim::EGrade::Exotic, 15800, 29000 },
	};
	for (const FRow& Row : Rows)
	{
		for (const FRegular& Who : World().Regulars) // a big bag costs the same whoever takes it
		{
			EXPECT_TRUE(World().Worth(Who, World().Size("Half"), ScaleOf(Row.Grade)) == Row.Half, "a half");
			EXPECT_TRUE(World().Worth(Who, World().Size("Ounce"), ScaleOf(Row.Grade)) == Row.Ounce, "an ounce");
		}
	}
	EXPECT_TRUE(World().Worth(World().Regular("Kai"), World().Size("Eighth"), 1.f) == 3500, "Kai's eighth is as today");
	EXPECT_TRUE(World().Worth(World().Regular("Lenny"), World().Size("Quarter"), 1.f) == 6300, "Lenny's quarter is as today");
	EXPECT_TRUE(World().Worth(World().Regular("Nadia"), World().Size("Eighth"), 1.f) == 4000, "Nadia's eighth is as today");
}

SIM_TEST("Bigger bags: two fair bags in a row go up one size, and say so once")
{
	const FRegular& Kai = World().Regular("Kai");
	FState State;
	EXPECT_TRUE(SizeNow(World().Sizes, Kai.Person, State) == World().Size("Eighth"), "a new state is their usual");
	for (const char* Next : { "Quarter", "Half", "Ounce" })
	{
		const FStep First = After(Kai, State, EBagResult::Fair);
		EXPECT_TRUE(!First.bSteppedUp && First.State.FairBags == 1, "one fair bag is counted");
		const FStep Second = After(Kai, First.State, EBagResult::Fair);
		State = Second.State;
		EXPECT_TRUE(Second.bSteppedUp && State.Package == World().Size(Next) && State.FairBags == 0, std::string("up to ") + Next);
	}
	for (int Bag = 0; Bag < 10; ++Bag)
	{
		const FStep Step = After(Kai, State, EBagResult::Fair);
		State = Step.State;
		EXPECT_TRUE(!Step.bSteppedUp && State.Package == World().Size("Ounce") && State.FairBags == 0, "nothing past their top");
	}
}

SIM_TEST("Bigger bags: a noticed thin bag goes back one size, and an unnoticed one starts the row again")
{
	const FRegular& Kai = World().Regular("Kai");
	FState State{ World().Size("Ounce"), 0 };
	for (const char* Lower : { "Half", "Quarter", "Eighth", "Eighth" })
	{
		State = After(Kai, State, EBagResult::NoticedThin).State;
		EXPECT_TRUE(State.Package == World().Size(Lower) && State.FairBags == 0, std::string("back to ") + Lower);
	}
	State = After(Kai, State, EBagResult::Fair).State;
	State = After(Kai, State, EBagResult::Light).State;
	EXPECT_TRUE(State.Package == World().Size("Eighth") && State.FairBags == 0, "a light bag sets the count to nothing");
	State = After(Kai, State, EBagResult::Fair).State;
	EXPECT_TRUE(!After(Kai, State, EBagResult::NoticedThin).bSteppedUp, "a thin bag never steps up");
	EXPECT_TRUE(After(Kai, State, EBagResult::Fair).bSteppedUp, "two in a row after it do");
}

SIM_TEST("Bigger bags: nobody passes their top size or falls under their usual")
{
	std::uint32_t Random = 12345;
	for (const FRegular& Who : World().Regulars)
	{
		FState State;
		for (int Bag = 0; Bag < 20000; ++Bag)
		{
			Random = Random * 1664525u + 1013904223u;
			State = After(Who, State, static_cast<EBagResult>((Random >> 16) % 3)).State;
			const float Now = Grams(SizeNow(World().Sizes, Who.Person, State));
			EXPECT_TRUE(Now >= Grams(Who.Person.UsualOrder) && Now <= Grams(Who.Person.TopOrder), Who.Person.Name + " stays in range");
		}
	}
	EXPECT_TRUE(World().Regular("Nadia").Person.TopOrder == World().Size("Half"), "Nadia stops at a half");
}

SIM_TEST("Bigger bags: before day 15 nothing changes at all")
{
	for (const FRegular& Who : World().Regulars)
	{
		for (int On = 0; On < Rules.BiggerBagsFromDay; ++On)
		{
			const FState States[] = { FState{}, FState{ -1, 1 }, FState{ World().Size("Half"), 1 } };
			for (const FState& State : States)
			{
				for (const EBagResult Bag : { EBagResult::Fair, EBagResult::Light, EBagResult::NoticedThin })
				{
					const FStep Step = After(Who, State, Bag, On);
					EXPECT_TRUE(!Step.bSteppedUp && Same(Step.State, State), "the state is left alone");
				}
			}
			EXPECT_TRUE(WeekMoney(Rules, World().Sizes, Who.Person, FState{}, Who.PaysPerGram, Who.WeeklyBudget, 2.2f, On) == Who.WeeklyBudget,
				"their money is their budget");
			// Somebody whose usual is already a half pays their own price for it, as today.
			const int Half = World().Size("Half");
			EXPECT_TRUE(World().Worth(Who, Half, 1.f, On) == EconomySim::BagPrice(Who.PaysPerGram, 14.f), "no big-bag price yet");
		}
	}
}

SIM_TEST("Bigger bags: better bud never pays less, and a bigger bag never pays more a gram")
{
	const int From = World().Size("Eighth");
	const int Half = World().Size("Half");
	for (const FRegular& Who : World().Regulars)
	{
		std::vector<FCents> Last(World().Sizes.size(), 0);
		for (int Step = 0; Step <= 300; ++Step)
		{
			const float Scale = static_cast<float>(Step) / 100.f;
			for (int Package = 0; Package < static_cast<int>(World().Sizes.size()); ++Package)
			{
				const FCents Worth = World().Worth(Who, Package, Scale);
				EXPECT_TRUE(Worth >= Last[static_cast<std::size_t>(Package)], Who.Person.Name + ": better bud never pays less");
				Last[static_cast<std::size_t>(Package)] = Worth;
			}
			// Under Shake, the worst bud there is, a whole dollar is most of the price.
			for (int Small = From; Step >= 40 && Small + 1 < static_cast<int>(World().Sizes.size()); ++Small)
			{
				const double Lower = static_cast<double>(World().Worth(Who, Small, Scale)) / Grams(Small);
				const double Upper = static_cast<double>(World().Worth(Who, Small + 1, Scale)) / Grams(Small + 1);
				// Two small bags are priced by the gram and rounded to a dollar each, so one
				// dollar on the bigger of them is all they can be apart. Big bags get no slack.
				const double Slack = Small + 1 < Half ? 100.0 / Grams(Small + 1) : 0.0;
				EXPECT_LE(Upper, Lower + Slack + 1e-9, Who.Person.Name + ": the bigger bag, a gram, at " + SimTest::Num(Scale));
			}
		}
	}
}

SIM_TEST("Bigger bags: the week's money always covers two bags of the size they're on")
{
	for (const FRegular& Who : World().Regulars)
	{
		for (int Package = 0; Package < static_cast<int>(World().Sizes.size()); ++Package)
		{
			const FState State{ Package, 0 };
			const int Now = SizeNow(World().Sizes, Who.Person, State);
			for (int Step = -1; Step <= 300; ++Step)
			{
				const float Scale = static_cast<float>(Step) / 100.f;
				const FCents Money = WeekMoney(Rules, World().Sizes, Who.Person, State, Who.PaysPerGram, Who.WeeklyBudget, Scale, Day);
				EXPECT_TRUE(Money >= 2 * World().Worth(Who, Now, std::max(0.f, Scale)), "two bags at what the bud last fetched");
				EXPECT_TRUE(Money >= 2 * World().Worth(Who, Now, 1.f), "never less than two bags of Good bud");
				EXPECT_TRUE(Money >= Who.WeeklyBudget, "never less than their own budget");
			}
		}
	}
	const FRegular& Lenny = World().Regular("Lenny");
	const FState OnOunces{ World().Size("Ounce"), 0 };
	EXPECT_TRUE(WeekMoney(Rules, World().Sizes, Lenny.Person, OnOunces, Lenny.PaysPerGram, Lenny.WeeklyBudget, 1.5f, Day) == 39600,
		"two ounces of Loud bud");
}

SIM_TEST("Bigger bags: broken numbers give the safe answer")
{
	const FRegular& Kai = World().Regular("Kai");
	const int Ounce = World().Size("Ounce");
	for (const float Bad : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -1.f })
	{
		EXPECT_TRUE(World().Worth(Kai, Ounce, Bad) == 0 && World().Worth(Kai, Kai.Person.UsualOrder, Bad) == 0, "no price");
		EXPECT_TRUE(WeekMoney(Rules, World().Sizes, Kai.Person, FState{}, Kai.PaysPerGram, Kai.WeeklyBudget, Bad, Day) == 7000,
			"an unknown last price counts as Good: two eighths");
		FRules Broken = Rules;
		Broken.BigBagPriceShare = Bad;
		EXPECT_TRUE(BagWorth(Broken, World().Sizes, Kai.PaysPerGram, Ounce, 1.f, Day) == 0, "a broken share is no price");
		Broken = Rules;
		Broken.BigBagFromGrams = Bad < 0.f ? Bad : std::numeric_limits<float>::quiet_NaN();
		EXPECT_TRUE(BagWorth(Broken, World().Sizes, Kai.PaysPerGram, Ounce, 1.f, Day) == 28000, "no big bags: their own price a gram");
	}
	EXPECT_TRUE(World().Worth(Kai, -1, 1.f) == 0 && World().Worth(Kai, 99, 1.f) == 0, "no such size");
	const FState Strange{ 99, -5 };
	EXPECT_TRUE(SizeNow(World().Sizes, Kai.Person, Strange) == Kai.Person.UsualOrder, "a size that isn't there is their usual");
	EXPECT_TRUE(After(Kai, Strange, EBagResult::Fair).State.FairBags == 1, "a negative count is none");
	EXPECT_TRUE(After(Kai, FState{ -1, std::numeric_limits<int>::max() }, EBagResult::Fair).bSteppedUp, "a huge count is one short");
	const FPerson NoTop{ "NoTop", Kai.Person.UsualOrder, -1 };
	EXPECT_TRUE(!AfterBag(Rules, World().Sizes, NoTop, FState{ -1, 1 }, EBagResult::Fair, Day).bSteppedUp, "no top size, no step");
	const FPerson NoUsual{ "NoUsual", -1, Ounce };
	EXPECT_TRUE(!AfterBag(Rules, World().Sizes, NoUsual, FState{}, EBagResult::Fair, Day).bSteppedUp, "no usual size, no step");
	FRules Never = Rules;
	Never.BagsToStepUp = 0;
	EXPECT_TRUE(!AfterBag(Never, World().Sizes, Kai.Person, FState{ -1, 1 }, EBagResult::Fair, Day).bSteppedUp, "0 bags never steps");
}

SIM_TEST("Bigger bags, exploit: going up and down on purpose only pays where a half is cheaper than a quarter")
{
	// Every way to hand over 12 bags, each fair, light or noticed thin. A short bag is paid in
	// full here, which is the most it could ever fetch.
	constexpr int Bags = 12;
	int Ways = 1;
	for (int Bag = 0; Bag < Bags; ++Bag)
	{
		Ways *= 3;
	}
	for (const FRegular& Who : World().Regulars)
	{
		FCents Price[8] = {};
		for (std::size_t Package = 0; Package < World().Sizes.size() && Package < 8; ++Package)
		{
			Price[Package] = World().Worth(Who, static_cast<int>(Package), 1.f);
		}
		FCents Honest = 0;
		FCents Best = 0;
		for (int Way = 0; Way < Ways; ++Way)
		{
			FState State;
			FCents Money = 0;
			for (int Bag = 0, Left = Way; Bag < Bags; ++Bag, Left /= 3)
			{
				Money += Price[SizeNow(World().Sizes, Who.Person, State)];
				State = After(Who, State, static_cast<EBagResult>(Left % 3)).State;
			}
			Honest = Way == 0 ? Money : Honest; // way 0 is every bag fair
			Best = std::max(Best, Money);
		}
		if (Who.Person.Name == "Nadia")
		{
			// A KNOWN HOLE: her quarter is $81 (her $11.50 a gram) and a half of the same bud
			// $72, so holding her at a quarter earns more, for half the grams.
			EXPECT_TRUE(Price[World().Size("Quarter")] == 8100 && Price[World().Size("Half")] == 7200, "her half costs less");
			EXPECT_TRUE(Honest == 81800 && Best == 89000, "$890 by holding her back, $818 by being fair: " + SimTest::Num(Best));
		}
		else
		{
			EXPECT_TRUE(Best == Honest, Who.Person.Name + ": nothing beats every bag fair, " + SimTest::Num(Best - Honest));
		}
	}
}
