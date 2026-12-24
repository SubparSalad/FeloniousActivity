// The full demo's fourteen days, played end to end by simulated players: the starter
// seed, Plumber's fronted ounce, the regulars, both rents, his debt, and a second grow
// in a strain they chose. Everything comes from the FullDemo row of DT_GameRules and
// the tables it names.
//
// Each model has its own tests, and WeekPlaythroughTests.cpp plays version one. This
// file asks what only the whole fortnight can answer: is there time to use what the
// first grow taught? Version 4 of docs/demo/one-room-demo.md is done when "a careful second
// grow sells for clearly more than a careless first", so a second grow has to be cut,
// dried and sold before the last night. If a change to the plant speed (BiologySpeed),
// a strain's length or DemoLengthDays breaks that, these tests fail.
//
// The selling model doesn't have the electric bill, Plumber's debt or shopping yet, so
// the players here pay those from the jar themselves.

#include "CraftData.h"
#include "EconomyData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeNotebook.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace
{
	using EconomySim::FCents;
	using EconomySim::FMinute;

	constexpr FMinute MinutesPerHour = EconomySim::MinutesPerHour;
	constexpr FMinute StepMinutes = 10; // how often a player looks up from what they're doing
	constexpr int RunsPerCase = 10;     // different weeks of customers for each kind of player

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(Root() + "/Data/Growing");
		return Loaded;
	}

	const SimTest::FCraftData& Tables()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(Root() + "/Data");
		return Loaded;
	}

	// A table the selling loader doesn't keep as text.
	float Cell(const char* File, const std::string& Row, const char* Column)
	{
		static std::map<std::string, SimTest::FTextRows> Loaded;
		static std::vector<std::string> Problems;
		if (Loaded.count(File) == 0)
		{
			Loaded[File] = SimTest::ReadTextRows(Root() + "/Data/" + File, Problems);
		}
		const std::string Text = SimTest::FCraftData::Text(Loaded[File], Row, Column);
		EXPECT_TRUE(!Text.empty(), std::string(File) + " has " + Row + " " + Column);
		return SimTest::FCraftData::Number(Loaded[File], Row, Column);
	}

	std::string RuleText(const char* Column)
	{
		return SimTest::FCraftData::Text(Tables().GameRules, "FullDemo", Column);
	}

	int Rule(const char* Column)
	{
		return static_cast<int>(SimTest::FCraftData::Number(Tables().GameRules, "FullDemo", Column));
	}

	FCents Dollars(float Amount)
	{
		return static_cast<FCents>(std::llround(static_cast<double>(Amount) * 100.0));
	}

	FCents Price(const char* Gear)
	{
		return Dollars(SimTest::FCraftData::Number(Tables().Equipment, Gear, "PriceUSD"));
	}

	PlantSim::FLamp Lamp(const char* Gear)
	{
		const auto Number = [Gear](const char* Column) { return SimTest::FCraftData::Number(Tables().Equipment, Gear, Column); };
		return { Number("LightOutput"), Number("BestDistanceCm"), Number("BurnDistanceCm") };
	}

	// The demo's regulars, prices and rent. Bills by the unit aren't in the selling model
	// yet, so the players below pay the electric bill themselves.
	const EconomySim::FSetup& Selling()
	{
		static const EconomySim::FSetup Setup = []
		{
			EconomySim::FSetup Out = SimTest::LoadEconomyData(Root() + "/Data", "FullDemo").Setup;
			Out.Bills.erase(std::remove_if(Out.Bills.begin(), Out.Bills.end(),
				[](const EconomySim::FBill& Bill) { return Bill.Amount == 0; }), Out.Bills.end());
			return Out;
		}();
		return Setup;
	}

	// How many rents fall due by the last day: day 7's and day 14's.
	int RentsDue()
	{
		const int FirstDay = static_cast<int>(Cell("Economy/DT_Bills.csv", "Rent", "FirstDueDay"));
		const int EveryDays = static_cast<int>(Cell("Economy/DT_Bills.csv", "Rent", "IntervalDays"));
		return 1 + (Rule("DemoLengthDays") - FirstDay) / EveryDays;
	}

	double DayAndHour(FMinute Minute)
	{
		return 1.0 + static_cast<double>(Minute) / static_cast<double>(EconomySim::MinutesPerDay);
	}

	// -----------------------------------------------------------------------
	// The players

	enum class ELampHabit
	{
		FollowsPlant,   // at its best distance at every look
		FixesWhenWrong, // moved only when it's clearly too close or too far
		LeavesIt        // hung once and forgotten
	};

	struct FHabits
	{
		int CheckEveryHours;  // looks at the plant this often while awake
		float WaterBelow;     // waters if the pot is drier than this
		float FeedBelow;      // feeds if the soil has less food than this; 0 never feeds
		ELampHabit Lamp;
		float TrimQuality;
		float DryingSpeed;    // 1 is a good spot; higher is a hot one that dries too fast
	};

	const FHabits Careful{ 1, 0.35f, 0.35f, ELampHabit::FollowsPlant, 0.95f, 1.f };
	const FHabits Normal{ 3, 0.3f, 0.3f, ELampHabit::FixesWhenWrong, 0.75f, 1.f };
	const FHabits Careless{ 8, 0.15f, 0.f, ELampHabit::LeavesIt, 0.5f, 1.8f };

	struct FPlan
	{
		std::string SecondStrain;
		const FHabits* First = &Normal;
		const FHabits* Second = &Normal;
		int FirstPlantedHour = 8;     // day 1; an in-game hour is a real minute, so a slow start is a late hour
		int SeedArrivesDays = 0;      // 0: the second seed is in hand the morning after the first harvest
		bool bBuysBetterLamp = false; // the SP-100, once the first harvest is in and the jar covers it
		bool bSellsLeftovers = false; // what's left on the last night goes to Plumber
		std::uint64_t Seed = 1;
	};

	struct FGrow
	{
		FMinute CutMinute = 0; // 0: not cut before the demo ended
		FMinute DryMinute = 0; // 0: not dry before the demo ended
		float Grams = 0.f;
		float GramsSold = 0.f;
		FCents Money = 0;      // paid for it at the door
	};

	struct FResult
	{
		FGrow Grows[2]; // the starter seed, then the strain they chose
		FCents Cash = 0;   // in the jar once the last day is over, its rent taken
		int RentsPaid = 0; // by then
		bool bEvicted = false;
		bool bPaidPlumber = false;
		std::vector<FMinute> Sales; // when each bag was handed over
	};

	class FDemo
	{
	public:
		explicit FDemo(const FPlan& InPlan) : Plan(InPlan), Rules(Plants().RulesRow(RuleText("PlantRules"))) {}

		FResult Play()
		{
			const int Days = Rule("DemoLengthDays");
			const int WakeUpHour = Selling().Rules.WakeUpHour;
			Economy = EconomySim::NewEconomy(Selling(), WakeUpHour * MinutesPerHour, Plan.Seed, Events);
			PlantAt = Plan.FirstPlantedHour * MinutesPerHour;
			AddFrontedOunce();
			for (Now = WakeUpHour * MinutesPerHour; EconomySim::DayOf(Now) <= Days && !Economy.bEvicted; Now += StepMinutes)
			{
				LetTimePass();
				Hour = EconomySim::HourOf(Now);
				bAwake = Hour >= WakeUpHour && Hour < Selling().Rules.NightStartHour + 1;
				if (Now % MinutesPerHour == 0)
				{
					Grow();
					DryAndCure();
					PayWhatIsDue();
				}
				if (bAwake)
				{
					Sell();
				}
			}
			if (Plan.bSellsLeftovers)
			{
				for (const FJar& Jar : Jars)
				{
					Economy.Cash += Jar.bReady ? Dollars(static_cast<float>(Rule("ContactBuysPerGramUSD")) * PlantSim::WeightGrams(Jar.Buds)) : 0;
				}
			}
			// The midnight that ends the last day takes its rent, and the moving-up ending counts
			// what is left after it (Data/Story/README.md, "Which ending").
			if (!Economy.bEvicted)
			{
				Now = EconomySim::StartOfDay(Days + 1);
				LetTimePass();
			}
			Result.Cash = Economy.Cash;
			Result.bEvicted = Economy.bEvicted;
			return Result;
		}

	private:
		struct FJar
		{
			PlantSim::FBatch Buds;
			int Grow = -1; // index into FResult::Grows, or -1 for Plumber's ounce
			bool bReady = false;
			float Promised = 0.f; // grams set aside for accepted orders
		};
		struct FPromise
		{
			int OrderId = 0;
			int Jar = 0;
			float Grams = 0.f;
		};

		FPlan Plan;
		PlantSim::FRules Rules;
		EconomySim::FEconomy Economy;
		EconomySim::FEvents Events;
		FResult Result;
		FMinute Now = 0;
		int Hour = 0;
		bool bAwake = true;

		PlantSim::FPlant Plant;
		int GrowNumber = 0;   // which of FResult::Grows is in the pot, or next into it
		bool bPlanted = false;
		bool bShortDays = false;
		bool bBetterLamp = false;
		FMinute PlantAt = 0;
		float LampCm = 0.f;   // above the soil
		std::vector<FJar> Jars;
		std::vector<FPromise> Promises;
		double KilowattHours = 0.0;

		const FHabits& Habits(int Grow) const
		{
			return Grow == 1 ? *Plan.Second : *Plan.First;
		}

		const PlantSim::FStrain& Strain() const
		{
			return Plants().Strain(GrowNumber == 0 ? RuleText("StarterStrain") : Plan.SecondStrain);
		}

		bool Buy(FCents Cost)
		{
			if (Economy.Cash < Cost)
			{
				return false;
			}
			Economy.Cash -= Cost;
			return true;
		}

		// Plumber's ounce: ordinary dry buds, the same as a tended starter plant gives.
		void AddFrontedOunce()
		{
			const PlantSim::FStrain& Ordinary = Plants().Strain(RuleText("StarterStrain"));
			const PlantSim::FLamp Starter = Lamp("Lamp_GC75");
			PlantSim::FPlant Grown = PlantSim::NewPlant(Rules);
			for (int Tended = 0; Tended < 60 * PlantSim::HoursPerDay && Grown.Stage != PlantSim::EStage::Ripe; ++Tended)
			{
				Tend(Grown, Normal);
				PlantSim::AdvanceGameHour(Grown, Ordinary, Rules, PlantSim::LightAtCanopy(Starter, true, Starter.BestDistanceCm));
			}
			FJar Jar;
			PlantSim::Harvest(Grown, Ordinary, Rules, Rules.DefaultTrimQuality, Jar.Buds);
			while (Jar.Buds.DryProgress < 1.f && Jar.Buds.DryingHours < 1000.f)
			{
				PlantSim::AdvanceBatchGameHour(Jar.Buds, Rules, 1.f);
			}
			PlantSim::MoveToJar(Jar.Buds, Rules);
			Jar.Buds.DryGrams *= static_cast<float>(Rule("FrontedProductGrams")) / PlantSim::WeightGrams(Jar.Buds);
			Jar.bReady = true;
			Jars.push_back(Jar);
		}

		void Tend(PlantSim::FPlant& Which, const FHabits& Habit) const
		{
			if (Which.Water < Habit.WaterBelow)
			{
				PlantSim::Water(Which, Rules, 0.8f);
			}
			if (Which.Stage != PlantSim::EStage::Seed && Which.Feed < Habit.FeedBelow)
			{
				PlantSim::Feed(Which, 0.3f);
			}
		}

		void Grow()
		{
			const PlantSim::FLamp Light = Lamp(bBetterLamp ? "Lamp_SP100" : "Lamp_GC75");
			if (!bPlanted && GrowNumber < 2 && bAwake && Now >= PlantAt)
			{
				if (GrowNumber == 1 && !Buy(Dollars(Cell("Economy/DT_Seeds.csv", Plan.SecondStrain, "PriceUSD"))))
				{
					return;
				}
				Plant = PlantSim::NewPlant(Rules);
				bPlanted = true;
				bShortDays = false;
				LampCm = 70.f;
			}
			const bool bLampOn = bPlanted && (Hour + 24 - 6) % 24 < (bShortDays ? 12 : 18);
			KilowattHours += static_cast<double>(Cell("Economy/DT_Bills.csv", "Electricity", "BaselineUnitsPerDay")) / 24.0
				+ (bLampOn ? static_cast<double>(SimTest::FCraftData::Number(Tables().Equipment, bBetterLamp ? "Lamp_SP100" : "Lamp_GC75", "PowerWatts")) / 1000.0 : 0.0);
			if (!bPlanted)
			{
				return;
			}
			const FHabits& Habit = Habits(GrowNumber);
			const float Height = PlantSim::HeightCm(Plant, Strain(), Rules);
			if (bAwake && (Hour - Selling().Rules.WakeUpHour) % Habit.CheckEveryHours == 0)
			{
				if (Plant.Stage == PlantSim::EStage::Ripe || Plant.Stage == PlantSim::EStage::Overripe)
				{
					Cut(Habit);
					return;
				}
				Tend(Plant, Habit);
				const float Gap = LampCm - Height;
				const bool bWrong = Gap < Light.BurnDistanceCm + 3.f || Gap > Light.BestDistanceCm * 1.6f;
				if (Habit.Lamp == ELampHabit::FollowsPlant || (Habit.Lamp == ELampHabit::FixesWhenWrong && bWrong))
				{
					LampCm = Height + Light.BestDistanceCm;
				}
				// The outlet timer: 12 hours of light once the plant is big enough to flower.
				bShortDays = bShortDays || (Strain().FloweringType == PlantSim::EFloweringType::Photoperiod
					&& Plant.Stage == PlantSim::EStage::Vegetative && Plant.StageHours >= Strain().VegDays * PlantSim::HoursPerDay);
			}
			PlantSim::AdvanceGameHour(Plant, Strain(), Rules, PlantSim::LightAtCanopy(Light, bLampOn, LampCm - Height));
			if (Plant.Stage == PlantSim::EStage::Dead)
			{
				bPlanted = false;
				++GrowNumber;
				PlantAt = NextMorning();
			}
		}

		FMinute NextMorning() const
		{
			return EconomySim::StartOfDay(EconomySim::DayOf(Now) + 1 + Plan.SeedArrivesDays) + 9 * MinutesPerHour;
		}

		void Cut(const FHabits& Habit)
		{
			FJar Jar;
			if (!PlantSim::Harvest(Plant, Strain(), Rules, Habit.TrimQuality, Jar.Buds))
			{
				return;
			}
			Jar.Grow = GrowNumber;
			Jars.push_back(Jar);
			Result.Grows[GrowNumber].CutMinute = Now;
			bPlanted = false;
			++GrowNumber;
			PlantAt = NextMorning(); // Plumber offers the strains then
			if (GrowNumber == 1)
			{
				const bool bTimer = Strain().FloweringType == PlantSim::EFloweringType::Photoperiod;
				EXPECT_TRUE(Buy(Price("DryingLine") + Price("Jars_Cure") + (bTimer ? Price("Timer_Outlet") : 0)),
					"the jar covers a drying line, glass jars and the lamp timer after the first harvest");
			}
		}

		void DryAndCure()
		{
			for (FJar& Jar : Jars)
			{
				PlantSim::AdvanceBatchGameHour(Jar.Buds, Rules, Jar.Grow < 0 ? 1.f : Habits(Jar.Grow).DryingSpeed);
				if (!Jar.bReady && bAwake && Jar.Buds.DryProgress >= 1.f)
				{
					PlantSim::MoveToJar(Jar.Buds, Rules);
					Jar.bReady = true;
					Result.Grows[Jar.Grow].DryMinute = Now;
					Result.Grows[Jar.Grow].Grams = PlantSim::WeightGrams(Jar.Buds);
				}
			}
			if (Plan.bBuysBetterLamp && !bBetterLamp && GrowNumber >= 1 && bAwake)
			{
				bBetterLamp = Buy(Price("Lamp_SP100"));
			}
		}

		// The customers and the rent, up to Now.
		void LetTimePass()
		{
			Events.clear();
			EconomySim::AdvanceTo(Economy, Selling(), Now, Events);
			for (const EconomySim::FEvent& Event : Events)
			{
				Result.RentsPaid += Event.Type == EconomySim::EEventType::BillPaid ? 1 : 0; // rent is the only bill in Selling()
			}
		}

		// Plumber's debt and the electric bill, in the evening. Rent is the selling model's.
		void PayWhatIsDue()
		{
			if (Hour != 21)
			{
				return;
			}
			const int Day = EconomySim::DayOf(Now);
			if (!Result.bPaidPlumber && Day >= Rule("FrontDueDay"))
			{
				Result.bPaidPlumber = Buy(Dollars(static_cast<float>(Rule("FrontedDebtUSD"))));
			}
			if (Day % static_cast<int>(Cell("Economy/DT_Bills.csv", "Electricity", "IntervalDays")) == 0)
			{
				const double PerUnit = static_cast<double>(Cell("Economy/DT_Bills.csv", "Electricity", "PricePerUnitUSD"));
				Economy.Cash -= std::min(Economy.Cash, Dollars(static_cast<float>(KilowattHours * PerUnit)));
				KilowattHours = 0.0;
			}
		}

		// The best jar with this much left that isn't promised to somebody, or -1.
		int BestJar(float Grams) const
		{
			int Best = -1;
			float BestScore = -1.f;
			for (size_t Index = 0; Index < Jars.size(); ++Index)
			{
				const FJar& Jar = Jars[Index];
				const float Score = PlantSim::GradeBatch(Jar.Buds, Rules).Overall;
				if (Jar.bReady && PlantSim::WeightGrams(Jar.Buds) - Jar.Promised >= Grams && Score > BestScore)
				{
					Best = static_cast<int>(Index);
					BestScore = Score;
				}
			}
			return Best;
		}

		void Sell()
		{
			const std::vector<EconomySim::FOrder> Orders = Economy.Orders;
			for (const EconomySim::FOrder& Order : Orders)
			{
				if (Order.Status == EconomySim::EOrderStatus::Texted)
				{
					Answer(Order);
				}
				else if (Order.Status == EconomySim::EOrderStatus::AtDoor)
				{
					HandOver(Order);
				}
			}
			for (size_t Index = 0; Index < Promises.size();)
			{
				if (EconomySim::FindOrder(Economy, Promises[Index].OrderId) == nullptr)
				{
					Release(Index); // they gave up before the bag was ready
				}
				else
				{
					++Index;
				}
			}
		}

		void Answer(const EconomySim::FOrder& Order)
		{
			// Everybody turns Mitch, the undercover buyer, down, so no number here leans on a risky sale.
			const float Grams = Selling().PackageSizes[static_cast<size_t>(Order.Package)].Grams;
			const bool bMitch = Selling().Customers[static_cast<size_t>(Order.Customer)].Name == "Undercover";
			const int Jar = bMitch ? -1 : BestJar(Grams);
			if (Jar >= 0)
			{
				// They ask the starting price times what the grade is worth. The yes fixes it.
				const PlantSim::EGrade Grade = PlantSim::GradeBatch(Jars[static_cast<size_t>(Jar)].Buds, Rules).Grade;
				EconomySim::SetPricePerGram(Economy, Selling(), static_cast<FCents>(std::llround(
					static_cast<double>(Selling().Rules.StartingPricePerGram) * static_cast<double>(Selling().GradeMultiplier[static_cast<int>(Grade)]))));
				EconomySim::AnswerOrder(Economy, Selling(), Order.Id, true, Events);
				Jars[static_cast<size_t>(Jar)].Promised += Grams;
				Promises.push_back({ Order.Id, Jar, Grams });
			}
			else if (bMitch || Order.VisitMinute - Now <= 30)
			{
				EconomySim::AnswerOrder(Economy, Selling(), Order.Id, false, Events);
			}
		}

		void HandOver(const EconomySim::FOrder& Order)
		{
			const auto Found = std::find_if(Promises.begin(), Promises.end(), [&Order](const FPromise& Promise) { return Promise.OrderId == Order.Id; });
			if (Found == Promises.end())
			{
				return;
			}
			const size_t Index = static_cast<size_t>(Found - Promises.begin());
			FJar& Jar = Jars[static_cast<size_t>(Found->Jar)];
			const PlantSim::EGrade Grade = PlantSim::GradeBatch(Jar.Buds, Rules).Grade;
			const FCents Before = Economy.Cash;
			EconomySim::EOfferResult Offer = EconomySim::OfferBag(Economy, Selling(), Order.Id, { Found->Grams, Grade }, Events);
			if (Offer == EconomySim::EOfferResult::Haggling)
			{
				Offer = EconomySim::AnswerHaggle(Economy, Selling(), Order.Id, EconomySim::EHaggleAnswer::MeetInMiddle, Events);
			}
			if (Offer == EconomySim::EOfferResult::Sold)
			{
				Result.Sales.push_back(Now);
				PlantSim::TakeGrams(Jar.Buds, Found->Grams);
				if (Jar.Grow >= 0)
				{
					Result.Grows[Jar.Grow].GramsSold += Found->Grams;
					Result.Grows[Jar.Grow].Money += Economy.Cash - Before;
				}
			}
			Release(Index);
		}

		void Release(size_t Index)
		{
			Jars[static_cast<size_t>(Promises[Index].Jar)].Promised -= Promises[Index].Grams;
			Promises.erase(Promises.begin() + static_cast<std::ptrdiff_t>(Index));
		}
	};

	// The seeds Plumber sells in the demo. Bagseed is free, half of it is male, and it's a gamble on purpose.
	const char* const SecondStrains[] = { "ShortNotice", "QuietNeighbor", "RentParty" };
}

SIM_TEST("full demo: a normal player finishes a second grow and sells from it before the last night, whichever strain they choose")
{
	for (const std::string& Problem : Tables().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	const float Quarter = SimTest::FCraftData::Number(Tables().PackageSizes, "Quarter", "Grams");
	for (const char* Strain : SecondStrains)
	{
		int Runs = 0;
		double Cut = 0.0;
		double Dry = 0.0;
		double LatestDry = 0.0;
		double Sold = 0.0;
		double Money = 0.0;
		// The first seed goes in right away or up to ten real minutes later (an in-game hour
		// is a real minute), and the second is in hand the morning after the first harvest
		// or a day later.
		for (int PlantedHour = 7; PlantedHour <= 17; PlantedHour += 2)
		{
			for (int SeedArrivesDays : { 0, 1 })
			{
				for (std::uint64_t Seed = 1; Seed <= RunsPerCase; ++Seed)
				{
					FPlan Plan;
					Plan.SecondStrain = Strain;
					Plan.FirstPlantedHour = PlantedHour;
					Plan.SeedArrivesDays = SeedArrivesDays;
					Plan.Seed = Seed;
					const FResult Result = FDemo(Plan).Play();
					const FGrow& Second = Result.Grows[1];
					const std::string Who = std::string(Strain) + ", first planted at " + std::to_string(PlantedHour) + ":00, seed "
						+ std::to_string(SeedArrivesDays) + " days later, run " + std::to_string(Seed);
					EXPECT_TRUE(!Result.bEvicted, Who + ": not evicted while the second grow grows");
					EXPECT_TRUE(Second.DryMinute > 0, Who + ": the second grow is cut and dry before the demo ends");
					EXPECT_GE(Second.GramsSold, Quarter, Who + ": grams of it sold, at least Lenny's quarter");
					++Runs;
					Cut += DayAndHour(Second.CutMinute);
					Dry += DayAndHour(Second.DryMinute);
					LatestDry = std::max(LatestDry, DayAndHour(Second.DryMinute));
					Sold += static_cast<double>(Second.GramsSold);
					Money += static_cast<double>(Second.Money) / 100.0;
				}
			}
		}
		std::printf("    %-13s second grow cut on day %.1f, dry on day %.1f (%.1f at the latest), %.1f g of it sold for $%.0f\n",
			Strain, Cut / Runs, Dry / Runs, LatestDry, Sold / Runs, Money / Runs);
	}
}

SIM_TEST("full demo: a careful second grow sells for clearly more than a careless first (version 4's test)")
{
	for (const char* Strain : SecondStrains)
	{
		double First = 0.0;
		double Second = 0.0;
		float FirstGrams = 0.f;
		float SecondGrams = 0.f;
		for (std::uint64_t Seed = 1; Seed <= 5 * RunsPerCase; ++Seed)
		{
			FPlan Plan;
			Plan.SecondStrain = Strain;
			Plan.First = &Careless;
			Plan.Second = &Careful;
			Plan.Seed = Seed;
			const FResult Result = FDemo(Plan).Play();
			First += static_cast<double>(Result.Grows[0].Money) / 100.0;
			Second += static_cast<double>(Result.Grows[1].Money) / 100.0;
			FirstGrams = Result.Grows[0].Grams;
			SecondGrams = Result.Grows[1].Grams;
		}
		std::printf("    careless Short Notice first: %.1f g, sold for $%.0f; careful %s second: %.1f g, sold for $%.0f by the last night\n",
			FirstGrams, First / (5 * RunsPerCase), Strain, SecondGrams, Second / (5 * RunsPerCase));
		EXPECT_GT(Second, First * 1.5, std::string("money from a careful ") + Strain + " second grow against one and a half times the careless first");
	}
}

SIM_TEST("full demo: the good ending takes effort: a plain second grow falls short of it, a better lamp and a stronger strain get there")
{
	const FCents Savings = Dollars(static_cast<float>(Rule("MovingUpSavingsUSD")));
	constexpr int Runs = 5 * RunsPerCase;
	struct FShare
	{
		int Reached = 0;   // every rent paid, Plumber paid back, and the savings in the jar
		int PaidRents = 0; // both rents paid when the last day was over
	};
	const auto Play = [Savings](const FPlan& Base, const char* Name)
	{
		FShare Share;
		double Cash = 0.0;
		for (std::uint64_t Seed = 1; Seed <= static_cast<std::uint64_t>(Runs); ++Seed)
		{
			FPlan Plan = Base;
			Plan.Seed = Seed;
			const FResult Result = FDemo(Plan).Play();
			EXPECT_TRUE(!Result.bEvicted && Result.bPaidPlumber, std::string(Name) + ": the first rent and Plumber's debt are paid, run " + std::to_string(Seed));
			const bool bPaidRents = Result.RentsPaid == RentsDue();
			Share.PaidRents += bPaidRents ? 1 : 0;
			Share.Reached += bPaidRents && Result.bPaidPlumber && Result.Cash >= Savings ? 1 : 0;
			Cash += static_cast<double>(Result.Cash) / 100.0;
		}
		std::printf("    %s: $%.0f left once the last day is over, %d%% paid both rents, %d%% reach the good ending\n",
			Name, Cash / Runs, Share.PaidRents * 100 / Runs, Share.Reached * 100 / Runs);
		return Share;
	};
	FPlan Plain;
	Plain.SecondStrain = "ShortNotice";
	const FShare PlainShare = Play(Plain, "normal play, Short Notice twice, no upgrades");
	FPlan Effort;
	Effort.SecondStrain = "RentParty";
	Effort.First = &Careful;
	Effort.Second = &Careful;
	Effort.bBuysBetterLamp = true;
	Effort.bSellsLeftovers = true;
	const FShare EffortShare = Play(Effort, "careful play, the SP-100, Rent Party, leftovers to Plumber");
	EXPECT_TRUE(PlainShare.Reached <= Runs / 10, "at most one plain run in ten reaches the good ending");
	EXPECT_TRUE(EffortShare.Reached >= Runs * 9 / 10, "at least nine careful runs in ten with the upgrades do");
	EXPECT_TRUE(EffortShare.PaidRents == Runs, "a careful player with the upgrades always pays both rents");
	// A plain player should too, and doesn't yet: docs/bug-hunt/bugs/plain-player-short-on-day-14.md.
	// Until that's balanced, this only stops it getting worse.
	EXPECT_TRUE(PlainShare.PaidRents >= Runs * 6 / 10, "at least six plain runs in ten pay both rents");
}

SIM_TEST("full demo: a player who weighs well knows bagging by heart about halfway, and still has bags to do from their notes")
{
	// The notebook (C11) is a version 4 feature, so the demo has to be long enough to use it, and the
	// first days still have to be weighed by hand: that's what the demo is about.
	const CraftSim::FRules Rules = CraftSim::NotebookInVersion(Tables().RulesFor("Demo", "Demo"), 4);
	const size_t ByHand = static_cast<size_t>(CraftSim::GoodOnesToGo({}, Rules, "Bag_Zip", Tables().Recipe("Bag_Zip")));
	double Mastered = 0.0;
	double FromNotes = 0.0;
	int Runs = 0;
	for (const char* Strain : SecondStrains)
	{
		for (std::uint64_t Seed = 1; Seed <= RunsPerCase; ++Seed)
		{
			FPlan Plan;
			Plan.SecondStrain = Strain;
			Plan.Seed = Seed;
			const std::vector<FMinute> Sales = FDemo(Plan).Play().Sales;
			const std::string Who = std::string(Strain) + ", run " + std::to_string(Seed);
			EXPECT_GE(Sales.size(), ByHand + 3, Who + ": at least three bags from the notes");
			if (Sales.size() < ByHand)
			{
				continue;
			}
			const double Day = DayAndHour(Sales[ByHand - 1]);
			EXPECT_TRUE(Day >= 5.0 && Day <= 9.0, Who + ": bagging is mastered on day " + std::to_string(Day));
			Mastered += Day;
			FromNotes += static_cast<double>(Sales.size() - ByHand);
			++Runs;
		}
	}
	std::printf("    the first %d bags by hand, mastered on day %.1f, then %.1f more from the notes\n",
		static_cast<int>(ByHand), Mastered / std::max(Runs, 1), FromNotes / std::max(Runs, 1));
}
