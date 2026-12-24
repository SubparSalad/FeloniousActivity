// Plays the grower's cut (the preset GrowersCut) for every kind of simulated player, over the preset's
// two weeks, and prints a report in Markdown, for Tools/cut-sweep.sh.
//
// It works as Tools/balance/WeekSweep.cpp does: this file includes the week playthrough test's source,
// so the simulated players, the clock and every system are the test's own. Each scenario is a folder
// with its own copy of Data/ (the script makes them), so the real tables are never changed. Nothing
// here is a tuning value: the players' numbers are habits, and the two targets are the design's
// (docs/proposals/perfect-weed-simulator.md, "The price follows the bud").
//
// Usage (the script does this for you):
//   SIM_REPO_ROOT=/path/to/repo ./cut-sweep <weeks> <folder as the slice ships> <folder with all eight on>

#include "WeekPlaythroughTests.cpp"

namespace
{
	constexpr int ShortcutExtraPercent = 25; // the careful player takes at least this much more money than the shortcut one
	constexpr int CarelessRentWeeks = 95;    // of every 100 careless first weeks, this many pay the rent

	const char* const CutPreset = "GrowersCut";

	// The tables of one scenario. Its world points into them, so they stay where they are.
	struct FTables
	{
		explicit FTables(const std::string& Folder)
			: Plant(SimTest::LoadPlantData(Folder + "/Data/Growing"))
			, Craft(SimTest::LoadCraftData(Folder + "/Data"))
			, Economy(SimTest::LoadEconomyData(Folder + "/Data", CutPreset))
		{
		}

		SimTest::FPlantData Plant;
		SimTest::FCraftData Craft;
		SimTest::FEconomyData Economy;
	};

	// -----------------------------------------------------------------------
	// The players are CutPlayers(), from the playthrough test.

	// The same two, but the buds stop changing at the first look after they're dry.
	std::vector<FStyle> TakingDown()
	{
		std::vector<FStyle> Out;
		for (const FStyle& Player : CutPlayers())
		{
			if (Player.Jarring == EJarring::Never)
			{
				FStyle Style = Player;
				Style.bTakesDownWhenDry = true;
				Out.push_back(Style);
			}
		}
		Out[0].Name = "careless, takes them down";
		Out[1].Name = "shortcut, takes them down";
		return Out;
	}

	// The careful and careless players with one habit changed at the door, for what haggling pays.
	std::vector<FStyle> AtTheDoor()
	{
		const std::vector<FStyle> Base = CutPlayers();
		const FStyle& Good = Base[0];
		const FStyle& Sloppy = Base[2];
		std::vector<FStyle> Out = { Good, Good, Good, Good, Sloppy, Sloppy };
		Out[0].Name = "careful, meets in the middle";
		Out[1].Name = "careful, holds every push";
		Out[1].Haggle = EHaggleAnswer::Hold;
		Out[2].Name = "careful, every bag 11% short";
		Out[2].BagShare = 0.89f;
		Out[3].Name = "careful, a new price before every yes";
		Out[3].bAsksTheirLimit = true;
		// A careless grower's small harvests, weighed exactly, so the short bag is the only difference.
		Out[4].Name = "short of bud, meets in the middle";
		Out[4].Weigh = EWeighHabit::Exact;
		Out[5].Name = "short of bud, every bag 11% short";
		Out[5].Weigh = EWeighHabit::Exact;
		Out[5].BagShare = 0.89f;
		return Out;
	}

	// -----------------------------------------------------------------------
	// Playing them

	struct FPlayed
	{
		std::string Name;
		int Runs = 0;
		int PaidRent1 = 0;
		int PaidRent2 = 0;
		std::vector<FCents> Left;  // in the jar after the first rent, in the runs that paid it
		std::vector<FCents> Week1; // money from sales
		std::vector<FCents> Week2;
		std::vector<FCents> Both;
		std::vector<int> Harvests;
		std::vector<float> Cut;    // grams of dry bud from the room's own plants
		std::vector<float> Scores; // of every bag sold from them
		std::vector<float> Unsold;
		FCents OwnTakings = 0;
		double OwnGrams = 0.0;
		int Haggles = 0;    // over every run
		int Walked = 0;     // over every run
		int Sales = 0;      // over every run
	};

	FPlayed Play(const FStyle& Style, const FWorld& Scenario, int Days, int Runs, std::vector<std::string>& Problems)
	{
		FRunOptions Options;
		Options.LastDay = Days;
		Options.bDryBudsKeepDrying = true; // the game's clock ticks every tray, whether the buds came off wet or dry
		FPlayed Out;
		Out.Name = Style.Name;
		Out.Runs = Runs;
		for (int Run = 1; Run <= Runs; ++Run)
		{
			const FWeekResult Week = PlayWeek(Style, static_cast<std::uint64_t>(Run), Options, Scenario);
			Problems.insert(Problems.end(), Week.Problems.begin(), Week.Problems.end());
			Out.PaidRent1 += Week.bPaidFirstRent ? 1 : 0;
			Out.PaidRent2 += Week.bPaidRent ? 1 : 0;
			if (Week.bPaidFirstRent)
			{
				Out.Left.push_back(Week.CashAfterFirstRent);
			}
			Out.Week1.push_back(Week.Takings[0]);
			Out.Week2.push_back(Week.Takings[1]);
			Out.Both.push_back(Week.Takings[0] + Week.Takings[1]);
			Out.Harvests.push_back(Week.Harvests);
			Out.Cut.push_back(Week.OwnDryGrams);
			Out.Scores.insert(Out.Scores.end(), Week.OwnScores.begin(), Week.OwnScores.end());
			Out.Unsold.push_back(Week.OwnUnsoldGrams);
			Out.OwnTakings += Week.OwnTakings;
			Out.Haggles += Week.Haggles;
			Out.Walked += Week.WalkedAway;
			Out.Sales += Week.Sales;
			Out.OwnGrams += static_cast<double>(Week.OwnGramsSold);
		}
		return Out;
	}

	struct FScenario
	{
		const char* Name;
		FWorld World;
		std::vector<FPlayed> Players;    // CutPlayers(), in their order
		std::vector<FPlayed> TakenDown;  // TakingDown()
		std::vector<FPlayed> Door;       // AtTheDoor()
	};

	const FPlayed& Named(const std::vector<FPlayed>& List, const std::string& Name)
	{
		for (const FPlayed& Player : List)
		{
			if (Player.Name == Name)
			{
				return Player;
			}
		}
		std::fprintf(stderr, "cut-sweep: no player called %s\n", Name.c_str());
		std::exit(1);
	}

	// -----------------------------------------------------------------------
	// The report

	std::string Tenths(double Value)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "%.1f", Value);
		return Buffer;
	}

	std::string Dollars(FCents Cents)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "$%.2f", static_cast<double>(Cents) / 100.0);
		return Buffer;
	}

	std::string Extra(const FPlayed& Careful, const FPlayed& Shortcut)
	{
		const long long More = Median(Careful.Both);
		const long long Less = Median(Shortcut.Both);
		if (Less <= 0)
		{
			return "the shortcut player took no money";
		}
		const long long Percent = More * 100 / Less - 100;
		const bool bMet = More * 100 >= Less * (100 + ShortcutExtraPercent);
		return std::string(bMet ? "**met:** " : "**missed:** ") + (Percent < 0 ? "" : "+") + std::to_string(Percent) + "% ("
			+ Money(Median(Careful.Both)) + " against " + Money(Median(Shortcut.Both)) + ")";
	}

	std::string Rent(const FPlayed& Careless)
	{
		const bool bMet = Careless.PaidRent1 * 100 >= CarelessRentWeeks * Careless.Runs;
		return std::string(bMet ? "**met:** " : "**missed:** ") + std::to_string(Careless.PaidRent1) + " of " + std::to_string(Careless.Runs);
	}

	std::string Habits(const FStyle& Style)
	{
		std::string Looks = Style.CheckEveryHours == 1 ? "every hour" : "every " + std::to_string(Style.CheckEveryHours) + " hours";
		if (Style.ChoreTime > 1.f)
		{
			Looks += ", chores take " + SimTest::Num(Style.ChoreTime) + " times as long";
		}
		const char* const Jars = Style.Jarring == EJarring::Never ? "never"
			: Style.Jarring == EJarring::AirsWhenDamp ? "once dry, airs when damp" : "once dry, airs at every look";
		const char* const From = Style.bSellsFromJarOnly ? "jars only" : Style.Jarring == EJarring::Never ? "the line" : "line or jar";
		return std::string("| ") + Style.Name + " | " + Looks + " | " + (Style.DryingSpeed > 1.f ? "by the lamp" : "on the line") + " | " + Jars
			+ " | " + (Style.bFeeds ? "yes" : "no") + " | " + From + " | "
			+ (Style.bPricesByBud ? "the phone's price, moved for the bud" : "the phone's price as it is") + " |";
	}

	// What one habit at the door is worth, on the grower's cut's own pushes.
	void PrintAtTheDoor(const FScenario& First, const FScenario& Second)
	{
		std::printf("## Haggling at the door\n\nThe same two weeks with one habit changed (docs/mechanics/16-the-price-at-the-door.md). "
			"An 11%% short bag is weighed short on purpose and charged at the agreed price. A new price before every yes sets "
			"each regular's own limit. Haggles and walks are counted over every run, and shown for one.\n\n");
		for (const FScenario* Scenario : { &First, &Second })
		{
			std::printf("**%s**\n\n| Player | Rent 1 paid | Money from sales, both weeks | Sales | Haggles | Walked off | Rent 2 paid |\n"
				"|---|---|---|---|---|---|---|\n", Scenario->Name);
			for (const FPlayed& Player : Scenario->Door)
			{
				const double Runs = static_cast<double>(Player.Runs);
				std::printf("| %s | %d of %d | %s | %.1f | %.1f | %.2f | %d of %d |\n", Player.Name.c_str(), Player.PaidRent1, Player.Runs,
					Money(Median(Player.Both)).c_str(), Player.Sales / Runs, Player.Haggles / Runs, Player.Walked / Runs, Player.PaidRent2, Player.Runs);
			}
			std::printf("\n");
		}
	}

	void PrintPlayers(const FScenario& Scenario)
	{
		std::printf("## %s\n\n", Scenario.Name);
		std::printf("| Player | Rent 1 paid | In the jar after rent 1: typical / lowest | Money from sales: week 1 | week 2 | both | Rent 2 paid |\n");
		std::printf("|---|---|---|---|---|---|---|\n");
		std::vector<const FPlayed*> Rows;
		for (const FPlayed& Player : Scenario.Players)
		{
			Rows.push_back(&Player);
		}
		for (const FPlayed& Player : Scenario.TakenDown)
		{
			Rows.push_back(&Player);
		}
		for (const FPlayed* Player : Rows)
		{
			const std::string Left = Player->Left.empty() ? std::string("-")
				: Money(Median(Player->Left)) + " / " + Money(*std::min_element(Player->Left.begin(), Player->Left.end()));
			std::printf("| %s | %d of %d | %s | %s | %s | %s | %d of %d |\n", Player->Name.c_str(), Player->PaidRent1, Player->Runs, Left.c_str(),
				Money(Median(Player->Week1)).c_str(), Money(Median(Player->Week2)).c_str(), Money(Median(Player->Both)).c_str(),
				Player->PaidRent2, Player->Runs);
		}
		std::printf("\n| Player | Harvests | Bud cut, dry (g) | Typical score of bud sold | Money per gram sold | Left over (g) |\n");
		std::printf("|---|---|---|---|---|---|\n");
		for (const FPlayed* Player : Rows)
		{
			const FCents PerGram = Player->OwnGrams > 0.0
				? static_cast<FCents>(std::llround(static_cast<double>(Player->OwnTakings) / Player->OwnGrams)) : 0;
			std::printf("| %s | %d | %s | %s | %s | %s |\n", Player->Name.c_str(), Median(Player->Harvests),
				Tenths(Median(Player->Cut)).c_str(), Player->Scores.empty() ? "-" : Tenths(Median(Player->Scores)).c_str(),
				Player->OwnGrams > 0.0 ? Dollars(PerGram).c_str() : "-", Tenths(Median(Player->Unsold)).c_str());
		}
		std::printf("\n");
	}

	void PrintPricePoints(const FWorld& Scenario)
	{
		const EconomySim::FSetup& Sales = *Scenario.Selling;
		const PlantSim::FRules& Rules = *Scenario.PlantRules;
		const float Stash = PlantSim::GradeBatch(StashBatch(Scenario, Scenario.StashGramsAtStart), Rules).Overall;
		std::printf("## The price points\n\n");
		std::printf("A regular pays their own price for bud at Good's point, the usual, and the stash jar's bud scores %s. For other bud "
			"the price moves in a straight line between these points (`AtScore` and `PriceMultiplier` in `Data/Economy/DT_GradePrices.csv`), "
			"and stays level past the ends. The grade is only the name: it comes from the cut-offs in the GrowersCut row of "
			"`Data/Growing/DT_PlantRules.csv`.\n\n", Tenths(Stash).c_str());
		std::printf("| Grade | Score where this price is paid | Times the usual price | Called this from score |\n|---|---|---|---|\n");
		const char* const Names[] = { "Shake", "Mids", "Good", "Loud", "Exotic" };
		const float From[] = { 0.f, Rules.GradeMidsMin, Rules.GradeGoodMin, Rules.GradeLoudMin, Rules.GradeExoticMin };
		for (int Grade = EconomySim::GradeCount - 1; Grade >= 0; --Grade)
		{
			std::printf("| %s | %s | %s | %s |\n", Names[Grade], SimTest::Num(Sales.GradeAtScore[Grade]).c_str(),
				SimTest::Num(Sales.GradeMultiplier[Grade]).c_str(),
				SimTest::Num(From[Grade]).c_str());
		}
		std::printf("\n");
	}

	void PrintReport(const std::vector<FScenario>& Scenarios, int Days)
	{
		const FWorld& Ships = Scenarios.front().World;
		const EconomySim::FSetup& Sales = *Ships.Selling;
		std::printf("# The grower's cut over two weeks\n\n");
		std::printf("Made by `bash Tools/cut-sweep.sh`, which plays the preset **%s** for %d days, %d times for each kind of simulated "
			"player, with the week playthrough test's own code (`Tools/balance/CutSweep.cpp`). Every player meets hagglers half way. "
			"They start with %s and %d seeds, so there are %d harvests at most, and rent is %s", CutPreset, Days,
			Scenarios.front().Players.front().Runs, Money(Sales.Rules.StartingCash).c_str(), Ships.Seeds, Ships.Seeds,
			Sales.Bills.empty() ? "nothing" : Money(Sales.Bills[0].Amount).c_str());
		if (!Sales.Bills.empty())
		{
			std::printf(" on day %d and every %d days after", Sales.Bills[0].FirstDueDay, Sales.Bills[0].IntervalDays);
		}
		std::printf(". To try other numbers without saving anything: `bash Tools/cut-sweep.sh --try Loud=70`.\n\n"
			"Two scenarios, each on its own copy of `Data/`, so the real tables are never changed:\n\n");
		std::printf("- **%s:** the grower's cut as the tables are today. Buds come off the plant %s.\n", Scenarios[0].Name,
			CutsWet(*Ships.PlantRules) ? "wet" : "already dry");
		const PlantSim::FRules& AllOn = *Scenarios[1].World.PlantRules;
		std::printf("- **%s:** the grower's cut with every rule that waits for its screen switched on: buds come off wet "
			"(`WetMoisture` %s) and the door turns away a bag that isn't safe (`RefuseBelowSafety` %s), the plant gets hungry "
			"(`FeedUseMultiplier` %s), each seed ripens at its own hour and goes amber past its peak (`RipeningSpreadGameHours` %s, "
			"`AmberPotencyLoss` %s), and the night rules are the `Demo` row's. [Week two's balance](week-two.md) has the same "
			"two weeks with the second seed packet planted.\n\n",
			Scenarios[1].Name, SimTest::Num(AllOn.WetMoisture).c_str(),
			SimTest::Num(Scenarios[1].World.Selling->Rules.RefuseBelowSafety).c_str(), SimTest::Num(AllOn.FeedUseMultiplier).c_str(),
			SimTest::Num(AllOn.RipeningSpreadGameHours).c_str(), SimTest::Num(AllOn.AmberPotencyLoss).c_str());

		std::printf("## The two targets\n\nFrom [the perfect weed simulator](../proposals/perfect-weed-simulator.md), "
			"\"The price follows the bud\". \"Money\" is what the sales brought in over both weeks, in the typical (middle) run.\n\n");
		std::printf("| Target | %s | %s |\n|---|---|---|\n", Scenarios[0].Name, Scenarios[1].Name);
		std::printf("| The careful player takes at least %d%% more money than the shortcut player | %s | %s |\n", ShortcutExtraPercent,
			Extra(Named(Scenarios[0].Players, "careful"), Named(Scenarios[0].Players, "shortcut")).c_str(),
			Extra(Named(Scenarios[1].Players, "careful"), Named(Scenarios[1].Players, "shortcut")).c_str());
		std::printf("| The same, if the shortcut player takes the buds down once dry | %s | %s |\n",
			Extra(Named(Scenarios[0].Players, "careful"), Named(Scenarios[0].TakenDown, "shortcut, takes them down")).c_str(),
			Extra(Named(Scenarios[1].Players, "careful"), Named(Scenarios[1].TakenDown, "shortcut, takes them down")).c_str());
		std::printf("| A careless first week, at the phone's own price, pays the rent in at least %d of 100 | %s | %s |\n\n", CarelessRentWeeks,
			Rent(Named(Scenarios[0].Players, "careless")).c_str(), Rent(Named(Scenarios[1].Players, "careless")).c_str());

		std::printf("## The players\n\n| Player | Checks the room | Dries | Jars | Feeds | Sells from | Asks |\n|---|---|---|---|---|---|---|\n");
		for (const FStyle& Style : CutPlayers())
		{
			std::printf("%s\n", Habits(Style).c_str());
		}
		std::printf("\nAll of them plant the next seed on the same visit as the cut. Buds left on the line keep changing every hour "
			"(past dry, they lose smell) until they're jarred or sold. The \"takes them down\" rows show the other way it could go: "
			"the buds stop changing at the first look after they're dry.\n\n");

		for (const FScenario& Scenario : Scenarios)
		{
			PrintPlayers(Scenario);
		}
		PrintAtTheDoor(Scenarios[0], Scenarios[1]);
		PrintPricePoints(Ships);
		std::printf("## What this leaves out\n\n");
		std::printf("- These are simulated players. They say what the numbers allow, not what a person will find fun.\n");
		std::printf("- Regulars only spend their weekly budgets, so bud can be left over however good it is.\n");
		std::printf("- Jars and plant food have no lines in the session log yet, so these runs can't be replayed.\n");
		std::printf("- The second strain, picking male flowers, self-seeding and the neighbor's branch of the full plan aren't played.\n");
		std::printf("- Drying is the plain drying of one batch: no room air, and no stems to snap.\n");
	}
}

// ---------------------------------------------------------------------------
// Rows: every run of chosen players as a line of JSON, for looking closer than the report does
// (bash Tools/cut-sweep.sh --rows ...).
namespace
{
	// A player from words: one of CutPlayers() by name, then habits joined with "+".
	//   careful+second+dial=planting+capful+best
	bool PlayerFrom(const std::string& Spec, FStyle& Out, std::string& Why)
	{
		std::vector<std::string> Words;
		size_t From = 0;
		while (From <= Spec.size())
		{
			const size_t Plus = std::min(Spec.find('+', From), Spec.size());
			Words.push_back(Spec.substr(From, Plus - From));
			From = Plus + 1;
		}
		bool bFound = false;
		for (const FStyle& Player : CutPlayers())
		{
			if (Words[0] == Player.Name)
			{
				Out = Player;
				bFound = true;
			}
		}
		if (!bFound)
		{
			Why = "no player called " + Words[0] + " (careful, casual, careless, slow or shortcut)";
			return false;
		}
		for (size_t Index = 1; Index < Words.size(); ++Index)
		{
			const std::string& Word = Words[Index];
			const size_t Equals = Word.find('=');
			const std::string Key = Word.substr(0, Equals);
			const std::string Value = Equals == std::string::npos ? "" : Word.substr(Equals + 1);
			if (Key == "second")
			{
				Out.SecondSeeds = Value.empty() ? 1 : std::atoi(Value.c_str());
				Out.bWatersBeforeDark = Out.Lamp != ELampHabit::LeavesIt; // everybody but the careless player thinks of the dark
			}
			else if (Key == "dial" && Value == "planting") { Out.Dial = EDial::AtPlanting; }
			else if (Key == "dial" && Value == "hairs") { Out.Dial = EDial::AtWhiteHairs; }
			else if (Key == "dial" && Value == "never") { Out.Dial = EDial::Never; }
			else if (Key == "on") { Out.DialOnHour = std::atoi(Value.c_str()); }
			else if (Key == "off") { Out.DialOffHour = std::atoi(Value.c_str()); }
			else if (Key == "cut" && Value == "resin") { Out.CutBy = ECutBy::Resin; }
			else if (Key == "cut" && Value == "hairs") { Out.CutBy = ECutBy::BrownHairs; }
			else if (Key == "cut" && Value == "morning") { Out.CutBy = ECutBy::NextMorning; }
			else if (Key == "tonight") { Out.FirstCutByDay = Value.empty() ? 4 : std::atoi(Value.c_str()); }
			else if (Key == "capful")
			{
				// Alone: one when the leaves pale. =2: two then. =can: one in every can as well. =start: two on the seedling as well.
				Out.bFeeds = true;
				Out.bFeedsByCapful = true;
				Out.CapfulsAtOnce = Value == "2" ? 2.f : Out.CapfulsAtOnce;
				Out.bCapfulWithEveryCan = Out.bCapfulWithEveryCan || Value == "can";
				Out.CapfulsOnSeedling = Value == "start" ? 2.f : Out.CapfulsOnSeedling;
			}
			else if (Key == "count") { Out.CutBy = ECutBy::BrownHairs; Out.CountHoursAfterBrown = std::atoi(Value.c_str()); }
			else if (Key == "count2") { Out.CountHoursAfterBrownSecond = std::atoi(Value.c_str()); }
			else if (Key == "cloudy") { Out.CutAtCloudyPercent = std::atoi(Value.c_str()); }
			else if (Key == "flower") { Out.CountHoursAfterFlower = std::atoi(Value.c_str()); }
			else if (Key == "nofood") { Out.bFeeds = false; }
			else if (Key == "best") { Out.bSellsBestFirst = true; }
			else if (Key == "opensatnight") { Out.bKeepsNights = false; }
			else if (Key == "picks") { Out.bPicksMaleFlowers = true; }
			else if (Key == "takesdown") { Out.bTakesDownWhenDry = true; }
			else if (Key == "lamp") { Out.DryingSpeed = 2.5f; }
			else if (Key == "line") { Out.DryingSpeed = 1.f; }
			else if (Key == "jars") { Out.Jarring = EJarring::AirsWhenDamp; }
			else if (Key == "nojars") { Out.Jarring = EJarring::Never; Out.bSellsFromJarOnly = false; }
			else if (Key == "anybud") { Out.bSellsFromJarOnly = false; }
			else if (Key == "check") { Out.CheckEveryHours = std::atoi(Value.c_str()); }
			else if (Key == "price") { Out.PricePerGramUSD = std::atof(Value.c_str()); }
			else if (Key == "bybud") { Out.bPricesByBud = true; }
			else
			{
				Why = "no habit called " + Word;
				return false;
			}
		}
		return true;
	}

	int PrintRows(int ArgCount, char** Args)
	{
		if (ArgCount < 7)
		{
			std::fprintf(stderr, "Usage: cut-sweep rows <preset> <days> <runs> <folder with Data/> <player>...\n");
			return 2;
		}
		const std::string Preset = Args[2];
		const int Days = std::atoi(Args[3]);
		const int Runs = std::atoi(Args[4]);
		const std::string Folder = Args[5];
		const SimTest::FPlantData Plant = SimTest::LoadPlantData(Folder + "/Data/Growing");
		const SimTest::FCraftData Craft = SimTest::LoadCraftData(Folder + "/Data");
		const SimTest::FEconomyData Economy = SimTest::LoadEconomyData(Folder + "/Data", Preset);
		const SimTest::FGeneticsData Genetics = SimTest::LoadGeneticsData(Folder + "/Data", Plant);
		bool bBroken = false;
		for (const std::vector<std::string>* List : { &Plant.Problems, &Craft.Problems, &Economy.Problems, &Genetics.Problems })
		{
			for (const std::string& Problem : *List)
			{
				std::fprintf(stderr, "cut-sweep: %s\n", Problem.c_str());
				bBroken = true;
			}
		}
		if (bBroken || Days < 1 || Runs < 1)
		{
			return 3;
		}
		FWorld World = WorldOf(Preset, Plant, Craft, Economy.Setup);
		GiveGenetics(World, Genetics);
		FRunOptions Options;
		Options.LastDay = Days;
		Options.bDryBudsKeepDrying = true;
		// CUT_DIARY=3 prints the diary of run 3 of every player asked for, to read one fortnight closely.
		const char* const DiaryRun = std::getenv("CUT_DIARY");
		int Bad = 0;
		for (int Index = 6; Index < ArgCount; ++Index)
		{
			FStyle Style;
			std::string Why;
			if (!PlayerFrom(Args[Index], Style, Why))
			{
				std::fprintf(stderr, "cut-sweep: %s\n", Why.c_str());
				return 2;
			}
			for (int Run = 1; Run <= Runs; ++Run)
			{
				Options.bDiary = DiaryRun != nullptr && std::atoi(DiaryRun) == Run;
				const FWeekResult Week = PlayWeek(Style, static_cast<std::uint64_t>(Run), Options, World);
				for (const std::string& Line : Week.Diary)
				{
					std::fprintf(stderr, "%s\n", Line.c_str());
				}
				for (const std::string& Problem : Week.Problems)
				{
					std::fprintf(stderr, "cut-sweep: %s run %d: %s\n", Args[Index], Run, Problem.c_str());
					++Bad;
				}
				std::printf("{\"player\":\"%s\",\"run\":%d,\"rent1\":%d,\"rent2\":%d,\"week1\":%lld,\"week2\":%lld,\"cash\":%lld",
					Args[Index], Run, Week.bPaidFirstRent ? 1 : 0, Week.bPaidRent ? 1 : 0, static_cast<long long>(Week.Takings[0]),
					static_cast<long long>(Week.Takings[1]), static_cast<long long>(Week.FinalEconomy.Cash));
				std::printf(",\"first_sale\":%lld,\"first_own\":%lld,\"first_second\":%lld,\"second_planted\":%lld,\"second_flower\":%lld,\"second_cut\":%lld",
					static_cast<long long>(Week.FirstSaleMinute), static_cast<long long>(Week.FirstOwnSaleMinute),
					static_cast<long long>(Week.FirstSecondSaleMinute), static_cast<long long>(Week.SecondPlantedMinute),
					static_cast<long long>(Week.SecondFloweringMinute), static_cast<long long>(Week.SecondHarvestMinute));
				std::printf(",\"first_cut\":%lld,\"harvests\":%d,\"sales\":%d,\"sold_g\":%.2f,\"own_sold_g\":%.2f,\"unsold_g\":%.2f,\"second_money\":%lld,\"second_g\":%.2f",
					static_cast<long long>(Week.HarvestMinute), Week.Harvests, Week.Sales, static_cast<double>(Week.GramsSold),
					static_cast<double>(Week.OwnGramsSold), static_cast<double>(Week.OwnUnsoldGrams), static_cast<long long>(Week.SecondTakings),
					static_cast<double>(Week.SecondGramsSold));
				std::printf(",\"capfuls\":%d,\"broken_nights\":%d,\"male\":%d,\"seeded\":%d,\"moldy\":%d,\"died\":%d,\"turned_away\":%d,\"missed_asleep\":%d,\"walked\":%d",
					Week.Capfuls, Week.BrokenNights, Week.PlantsWithMaleFlowers, Week.SeededPlants, Week.MoldyRefused, Week.bPlantDied ? 1 : 0,
					Week.TextsTurnedAway, Week.TextsMissedAsleep + Week.KnocksMissedAsleep, Week.WalkedAway);
				std::printf(",\"cuts\":[");
				for (size_t Cut = 0; Cut < Week.CutDryGrams.size(); ++Cut)
				{
					std::printf("%s[%.2f,%d,%.1f]", Cut > 0 ? "," : "", static_cast<double>(Week.CutDryGrams[Cut]), Week.CutSecond[Cut],
						Cut < Week.Cuts.size() ? static_cast<double>(Week.Cuts[Cut].Overall) : 0.0);
				}
				std::printf("],\"scores\":[");
				for (size_t Bag = 0; Bag < Week.OwnScores.size(); ++Bag)
				{
					std::printf("%s%.1f", Bag > 0 ? "," : "", static_cast<double>(Week.OwnScores[Bag]));
				}
				std::printf("],\"bed\":[");
				for (int Day = 1; Day <= Days && Day < FWeekResult::MostDays; ++Day)
				{
					std::printf("%s%lld", Day > 1 ? "," : "", static_cast<long long>(Week.CashAtBed[Day]));
				}
				std::printf("],\"day\":[");
				for (int Day = 1; Day <= Days && Day < FWeekResult::MostDays; ++Day)
				{
					std::printf("%s%lld", Day > 1 ? "," : "", static_cast<long long>(Week.TakingsByDay[Day]));
				}
				std::printf("]}\n");
			}
		}
		return Bad > 0 ? 1 : 0;
	}
}

int main(int ArgCount, char** Args)
{
	if (ArgCount > 1 && std::string(Args[1]) == "rows")
	{
		return PrintRows(ArgCount, Args);
	}
	const int Runs = ArgCount > 1 ? std::atoi(Args[1]) : 0;
	if (ArgCount != 4 || Runs < 1)
	{
		std::fprintf(stderr, "Usage: cut-sweep <weeks per player> <folder as the slice ships> <folder with all eight on>\n");
		return 2;
	}
	const FTables Ships(Args[2]);
	const FTables AllOn(Args[3]);

	// The tables must load cleanly, or the weeks aren't worth playing.
	std::vector<std::string> DataProblems;
	for (const std::vector<std::string>* List : { &Plants().Problems, &Selling().Problems, &Crafts().Problems,
			 &Ships.Plant.Problems, &Ships.Craft.Problems, &Ships.Economy.Problems,
			 &AllOn.Plant.Problems, &AllOn.Craft.Problems, &AllOn.Economy.Problems })
	{
		DataProblems.insert(DataProblems.end(), List->begin(), List->end());
	}
	for (const std::string& Problem : DataProblems)
	{
		std::fprintf(stderr, "cut-sweep: %s\n", Problem.c_str());
	}
	if (!DataProblems.empty())
	{
		return 3;
	}

	const int Days = std::atoi(SimTest::FCraftData::Text(Ships.Craft.GameRules, CutPreset, "DemoLengthDays").c_str());
	std::vector<FScenario> Scenarios;
	Scenarios.push_back({ "As the slice ships", WorldOf(CutPreset, Ships.Plant, Ships.Craft, Ships.Economy.Setup), {}, {}, {} });
	Scenarios.push_back({ "All eight on", WorldOf(CutPreset, AllOn.Plant, AllOn.Craft, AllOn.Economy.Setup), {}, {}, {} });

	std::vector<std::string> Problems;
	for (FScenario& Scenario : Scenarios)
	{
		for (const FStyle& Style : CutPlayers())
		{
			Scenario.Players.push_back(Play(Style, Scenario.World, Days, Runs, Problems));
		}
		for (const FStyle& Style : TakingDown())
		{
			Scenario.TakenDown.push_back(Play(Style, Scenario.World, Days, Runs, Problems));
		}
		for (const FStyle& Style : AtTheDoor())
		{
			Scenario.Door.push_back(Play(Style, Scenario.World, Days, Runs, Problems));
		}
	}
	if (!Problems.empty())
	{
		for (size_t Index = 0; Index < std::min<size_t>(Problems.size(), 10); ++Index)
		{
			std::fprintf(stderr, "cut-sweep: %s\n", Problems[Index].c_str());
		}
		std::fprintf(stderr, "cut-sweep: %zu times two systems disagreed, so there's no report\n", Problems.size());
		return 1;
	}
	PrintReport(Scenarios, Days);
	return 0;
}
