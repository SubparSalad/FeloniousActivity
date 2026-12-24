// The world of the long-game playthrough: every table the real systems need,
// plus the numbers that only a design has so far. Those come from
// Tools/balance/long-game.csv, which says what each one stands in for.
// Nothing here is a tuning value.

#pragma once

#include "CaseData.h"
#include "CrewData.h"
#include "EconomyData.h"
#include "HeatData.h"
#include "LaunderingData.h"
#include "PlantData.h"
#include "PropertyData.h"
#include "RoadData.h"
#include "SkillData.h"

#include "Case/CaseModel.h"
#include "Crew/CrewModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/GrowLights.h"
#include "Growing/PlantModel.h"
#include "Heat/HeatModel.h"
#include "Laundering/LaunderingModel.h"
#include "Progression/Carryover.h"
#include "Progression/SkillHooks.h"
#include "Progression/SkillModel.h"
#include "Property/PropertyMoney.h"
#include "Road/RoadCase.h"
#include "Road/RoadModel.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace LongGame
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;
	constexpr FCents Dollar = 100;

	inline FCents Usd(double Dollars) { return static_cast<FCents>(std::llround(Dollars * 100.0)); }

	// SplitMix64, as the models use.
	struct FDice
	{
		std::uint64_t State = 0;

		std::uint64_t Next()
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return Mixed ^ (Mixed >> 31);
		}
		double Share() { return static_cast<double>(Next() >> 11) / 9007199254740992.0; }
		int Below(int Count) { return Count > 0 ? static_cast<int>(Share() * Count) : 0; }
		bool Roll(double Chance) { return Share() < Chance; }
	};

	// A table with rows found by name and cells by column.
	struct FTable
	{
		SimTest::FCsvTable Csv;
		std::string File;
		std::vector<std::string>* Problems = nullptr;

		const std::vector<std::string>& Row(const std::string& Name) const
		{
			static const std::vector<std::string> Missing;
			for (const std::vector<std::string>& Entry : Csv.Rows)
			{
				if (Entry[0] == Name)
				{
					return Entry;
				}
			}
			Problems->push_back(File + " has no row " + Name);
			return Missing;
		}
		std::string Text(const std::vector<std::string>& Entry, const std::string& Column) const
		{
			if (SimTest::ColumnIndex(Csv, Column) < 0)
			{
				Problems->push_back(File + " has no column " + Column);
			}
			return SimTest::Cell(Csv, Entry, Column);
		}
		double Number(const std::vector<std::string>& Entry, const std::string& Column) const
		{
			const std::string Written = Text(Entry, Column);
			char* End = nullptr;
			const double Value = std::strtod(Written.c_str(), &End);
			if (Written.empty() || *End != '\0')
			{
				Problems->push_back(File + ": " + Column + " isn't a number: '" + Written + "'");
				return 0.0;
			}
			return Value;
		}
		double Number(const std::string& Name, const std::string& Column) const { return Number(Row(Name), Column); }
	};

	// One kind of player: a row of long-game-players.csv.
	struct FStyle
	{
		std::string Name;
		std::string Drives;
		std::string RivalAnswer;
		std::map<std::string, double> Numbers;

		double Get(const char* Column) const
		{
			const auto Found = Numbers.find(Column);
			return Found != Numbers.end() ? Found->second : 0.0;
		}
	};

	struct FBlock
	{
		std::string Name;
		double X = 0.0;
		double Y = 0.0;
		double Buyers = 0.0;
		double Spend = 0.0;    // what one customer spends in a week, in dollars
		float Patrols = 0.f;
		int Crew = -1;         // the rival crew that sells here
		double CrewShare = 0.0;
	};

	struct FRivalCrew
	{
		std::string Name;
		std::string Signature;
		int MaxStep = 0;
		double PriceFactor = 1.0;
		double GrudgeScale = 1.0;
		double Boldness = 0.0;
		double TaxShare = 0.0;
		double Demand = 0.0; // what its blocks spend in a week, in dollars
	};

	struct FRivalStep
	{
		double MinGrudge = 0.0;
		int MinDaysBefore = 0;
		bool bHostile = false;
	};

	struct FRivalMove
	{
		std::string Name;
		int MinStep = 0;
		bool bOnlySignature = false; // only the crew known for it does this
		int LastsDays = 0;
		int CooldownDays = 0;
		double VictimLoses = 0.0;
		double VictimStrength = 0.0;
	};

	// An address the player can grow at, keep things at, or both.
	struct FPlaceRow
	{
		std::string Name;
		int Row = -1;            // in the property model's places
		FCents RentPerWeek = 0;  // the first home's, which the selling code takes. The property model has the others'
		double PowerLimit = 0.0;
		int StashLevel = 0;
		double SmellShare = 1.0; // share of its smell that reaches other people
	};

	struct FRungRow
	{
		std::string Name;
		double SalesFull = 0.0;
		double Upkeep = 0.0;
		int TargetDay = 0;
	};

	struct FWorld
	{
		std::vector<std::string> Problems;
		std::map<std::string, double> Scenario;

		SimTest::FPlantData Plants;
		const PlantSim::FRules* PlantRules = nullptr;
		SimTest::FEconomyData Selling;
		SimTest::FHeatDataLoad Heat;
		SimTest::FCaseDataLoad Police;
		SimTest::FLaunderingData Money;
		SimTest::FCrewDataLoad Crew;
		SimTest::FRoadDataLoad Road;
		SimTest::FSkillDataLoad Skills;
		SimTest::FPropertyDataLoad Property;
		SkillSim::FCarryover Carryover;

		std::vector<int> CustomerBlock;       // by customer, the block they live on
		std::vector<int> BlockCustomers;      // by block, how many customers live there
		int NamedCustomers = 0;               // the ones DT_Customers wrote by hand, who never drift away
		int Undercover = -1;
		std::vector<FBlock> Blocks;
		std::vector<float> Windows;           // how long customers wait for a delivery, in hours
		std::vector<FRivalCrew> Rivals;
		std::vector<FRivalStep> Steps;
		std::vector<FRivalMove> Moves;
		std::vector<FRungRow> Rungs;
		std::vector<FPlaceRow> Places;        // home, house, grow house, warehouse

		double ShopAround = 0.0;
		double PricePower = 0.0;
		double ReliabilityPower = 0.0;
		double Tolerated = 0.0;               // percent
		double ToleranceRise = 0.0;
		double GrudgePerPoint = 0.0;
		double GrudgeFade = 0.0;
		double UpkeepPerBlock = 0.0;
		double UpkeepPower = 1.0;
		double SalesWindowDays = 14.0;
		double DealShareCap = 0.0;            // what KeepYourSide allows, percent

		FCents SeedPrice = 0;
		FCents SlotPrice = 0;                 // one plant's part of a tent and its lamp, and its pot
		int TentSlots = 0;                    // plants that share a tent and its one big lamp
		FCents FirstLampPrice = 0;
		FCents SoilPrice = 0;                 // soil for one crop
		FCents FilterPrice = 0;
		float FilterCut = 0.f;
		float SpaceCut = 0.f;
		PlantSim::FLamp StarterLamp;
		PlantSim::FLamp BigLamp;
		float BigSpreadPercent = 0.f;         // how wide its light spreads
		PlantSim::FLight StarterAlone;        // one plant in the middle, under its own starter lamp
		PlantSim::FLight BigAlone;            // the same under its own big lamp
		PlantSim::FLight BigShared;           // what each plant in a tent gets from the one big lamp, on average
		double StarterWatts = 0.0;
		double BigWatts = 0.0;
		double FilterWatts = 0.0;
		double PowerPrice = 0.0;              // dollars per kWh
		double PowerBaseline = 0.0;           // kWh a day of ordinary living
		double TrimMinutes = 0.0;
		double BagMinutes = 0.0;
		double TrimXp = 0.0;
		double BagXp = 0.0;

		double FrontedGrams = 0.0;
		FCents FrontedDebt = 0;
		int FrontedDue = 0;
		FCents OuncePrice = 0;
		double OunceRise = 0.0;
		FCents DayWorkPays = 0;
		int DayWorkPerWeek = 0;
		FCents DayWorkBelow = 0; // for anybody with less than this, cash and bank
		int GraceAfterRelease = 0;

		FCents CarPrice = 0;
		int CrewCustomers = 0;
		int MentorCustomers = 0;
		int PlumberCustomers = 0;
		FCents WholesaleWeeklySales = 0;
		FCents SecondFrontPrice = 0;
		FCents FrontDown = 0;           // the first front on the seller's terms (DT_FrontRules): what you pay first
		FCents FrontOffPerMachine = 0;  // what each machine you bring back takes off the rest
		double FrontSellerShare = 0.0;  // the seller's part of what each week leaves
		int FrontBroken = 0;            // machines that don't work the day you buy it
		FCents LicensePrice = 0;
		FCents RecordPrice = 0;
		int RecordDays = 0;
		FCents BossSavings = 0;     // cash and bank together, before a held block makes you a Boss (Block_Hold)
		double HoldingShare = 0.0;  // the share of a block's sales that makes it yours (DT_TurfLevels)
		FCents LawyerPrice = 0;

		double BondNow = 0.0;
		double BondLater = 0.0;
		int BondMaxSeverity = 0;
		int BailWeekDays = 0;
		std::vector<int> LadderDays;          // by rung, days spent inside
		std::vector<bool> LadderPrison;

		double Get(const char* Name) const
		{
			const auto Found = Scenario.find(Name);
			return Found != Scenario.end() ? Found->second : 0.0;
		}
		bool On(const char* Name) const { return Get(Name) > 0.0; }
	};

	inline void AddProblems(FWorld& World, const char* Where, const std::vector<std::string>& Found)
	{
		for (const std::string& Problem : Found)
		{
			World.Problems.push_back(std::string(Where) + ": " + Problem);
		}
	}

	inline FTable Open(FWorld& World, const std::string& Path)
	{
		FTable Table;
		Table.Csv = SimTest::ReadCsv(Path);
		Table.File = Path.substr(Path.find_last_of('/') + 1);
		Table.Problems = &World.Problems;
		AddProblems(World, "", Table.Csv.Problems);
		return Table;
	}

	inline PlantSim::FLamp LampFrom(const FTable& Gear, const std::string& Name)
	{
		PlantSim::FLamp Lamp;
		Lamp.LightOutput = static_cast<float>(Gear.Number(Name, "LightOutput"));
		Lamp.BestDistanceCm = static_cast<float>(Gear.Number(Name, "BestDistanceCm"));
		Lamp.BurnDistanceCm = static_cast<float>(Gear.Number(Name, "BurnDistanceCm"));
		return Lamp;
	}

	// The light a plant gets in the middle, right under its own lamp at the best height.
	inline PlantSim::FLight LightAlone(const PlantSim::FLamp& Lamp, float SpreadPercent)
	{
		PlantSim::FHungLamp Hung;
		Hung.Lamp = Lamp;
		Hung.HeightAboveSoilCm = Lamp.BestDistanceCm;
		Hung.SpreadPercent = SpreadPercent;
		return PlantSim::LightAtPlace({ Hung }, true, 0.f, 0.f);
	}

	// The light each plant in a tent gets, on average: one lamp on the hook DT_GrowSpots gives a
	// single lamp, as high above the plants as is best for it, over every place a pot stands.
	inline PlantSim::FLight LightShared(FWorld& World, const FTable& Spots, const std::string& Tent, const PlantSim::FLamp& Lamp, float SpreadPercent)
	{
		PlantSim::FHungLamp Hung;
		Hung.Lamp = Lamp;
		Hung.HeightAboveSoilCm = Lamp.BestDistanceCm;
		Hung.SpreadPercent = SpreadPercent;
		bool bHook = false;
		for (const std::vector<std::string>& Row : Spots.Csv.Rows)
		{
			if (Spots.Text(Row, "Space") == Tent && Spots.Text(Row, "Kind") == "Hook" && Spots.Number(Row, "LampsHung") == 1.0)
			{
				Hung.SideCm = static_cast<float>(Spots.Number(Row, "SideCm"));
				bHook = true;
			}
		}
		PlantSim::FLight Average;
		int Pots = 0;
		for (const std::vector<std::string>& Row : Spots.Csv.Rows)
		{
			if (Spots.Text(Row, "Space") == Tent && Spots.Text(Row, "Kind") == "Pot")
			{
				const PlantSim::FLight Here = PlantSim::LightAtPlace({ Hung }, true, static_cast<float>(Spots.Number(Row, "SideCm")), 0.f);
				Average.Intensity += Here.Intensity;
				Average.Burn += Here.Burn;
				++Pots;
			}
		}
		if (!bHook || Pots == 0)
		{
			World.Problems.push_back(Spots.File + " needs pots and a hook for a single lamp in " + Tent);
			return {};
		}
		Average.Intensity /= static_cast<float>(Pots);
		Average.Burn /= static_cast<float>(Pots);
		return Average;
	}

	// The whole town's customers. The first ones are DT_Customers as written; the rest are
	// made from the same rows, one per buyer DT_Blocks says the town has, spending what the
	// block's row says in the shares the economy design gives. Everyone new knows somebody:
	// they're reached through ReferredBy, so the real regulars code decides who introduces whom.
	inline void FillTown(FWorld& World)
	{
		EconomySim::FSetup& Setup = World.Selling.Setup;
		const auto Named = [&World](const char* Name) { return World.Selling.CustomerIndex(Name); };
		const int Heavy = Named("Lenny");
		const int Regular = Named("Kai");
		const int Occasional = Named("Nadia");
		const int Undercover = Named("Undercover");
		if (Heavy < 0 || Regular < 0 || Occasional < 0 || Undercover < 0 || World.Blocks.empty())
		{
			World.Problems.push_back("DT_Customers needs Lenny, Kai, Nadia and Undercover, and DT_Blocks needs rows");
			return;
		}
		World.NamedCustomers = static_cast<int>(Setup.Customers.size());
		World.Undercover = Undercover;
		World.CustomerBlock.assign(Setup.Customers.size(), 0);
		World.BlockCustomers.assign(World.Blocks.size(), 0);
		World.BlockCustomers[0] = World.NamedCustomers - 1;

		// The town is the same in every playthrough, so its dice are its own.
		FDice Dice{ 20261222 };
		const double RegularShare = World.Get("RegularShare");
		const double HeavyShare = World.Get("HeavyShare");
		const double RestShare = 1.0 - RegularShare - HeavyShare;
		const double RestVolume = 1.0 - World.Get("RegularVolume") - World.Get("HeavyVolume");
		for (size_t Block = 0; Block < World.Blocks.size(); ++Block)
		{
			const int Buyers = static_cast<int>(std::lround(World.Blocks[Block].Buyers));
			const size_t FirstHere = Block == 0 ? 0 : Setup.Customers.size();
			for (int Buyer = World.BlockCustomers[Block]; Buyer < Buyers; ++Buyer)
			{
				const double Kind = Dice.Share();
				int From = Occasional;
				double Weekly = World.Blocks[Block].Spend * (RestShare > 0.0 ? RestVolume / RestShare : 0.0);
				if (Kind < RegularShare)
				{
					From = Regular;
					Weekly = World.Blocks[Block].Spend * World.Get("RegularVolume") / RegularShare;
				}
				else if (Kind < RegularShare + HeavyShare)
				{
					From = Heavy;
					Weekly = World.Blocks[Block].Spend * World.Get("HeavyVolume") / HeavyShare;
				}
				EconomySim::FCustomer Customer = Setup.Customers[static_cast<size_t>(From)];
				const double Bag = static_cast<double>(EconomySim::BagPrice(Customer.PaysPerGram,
					Setup.PackageSizes[static_cast<size_t>(Customer.UsualOrder)].Grams)) / 100.0;
				Customer.Name = World.Blocks[Block].Name + "_" + std::to_string(Buyer + 1);
				Customer.OrdersPerWeek = static_cast<float>(Weekly / Bag);
				Customer.WeeklyBudget = Usd(std::max(1.15 * Weekly, 1.1 * Bag));
				Customer.PayDay = static_cast<EconomySim::EWeekday>(Dice.Below(7));
				Customer.FirstDay = 1;
				// Four times in five a neighbor, otherwise anybody met before them.
				const size_t Known = Setup.Customers.size();
				const bool bNeighbor = Known > FirstHere && Dice.Roll(0.8);
				const size_t Low = bNeighbor ? FirstHere : 0;
				size_t Friend = Low + static_cast<size_t>(Dice.Below(static_cast<int>(Known - Low)));
				Customer.ReferredBy = static_cast<int>(static_cast<int>(Friend) == Undercover ? static_cast<size_t>(Regular) : Friend);
				Setup.Customers.push_back(Customer);
				World.CustomerBlock.push_back(static_cast<int>(Block));
			}
			World.BlockCustomers[Block] = std::max(World.BlockCustomers[Block], Buyers);
		}
	}

	inline FWorld LoadWorld(const std::string& Root, const std::map<std::string, double>& Changed)
	{
		FWorld World;
		const std::string Data = Root + "/Data";

		const FTable Scenario = Open(World, Root + "/Tools/balance/long-game.csv");
		for (const std::vector<std::string>& Row : Scenario.Csv.Rows)
		{
			World.Scenario[Row[0]] = Scenario.Number(Row, "Value");
		}
		for (const auto& [Name, Value] : Changed)
		{
			if (World.Scenario.count(Name) == 0)
			{
				World.Problems.push_back("long-game.csv has no row " + Name + " to change");
			}
			World.Scenario[Name] = Value;
		}

		// The real systems' own tables, for the full game on Real pace.
		World.Plants = SimTest::LoadPlantData(Data + "/Growing");
		AddProblems(World, "growing", World.Plants.Problems);
		World.PlantRules = &World.Plants.RulesRow("Standard");
		World.Selling = SimTest::LoadEconomyData(Data, "FullGame");
		// The selling code can't charge by the unit yet, so the playthrough pays the electric bill itself.
		std::erase_if(World.Selling.Problems, [](const std::string& Problem) { return Problem.find("DT_Bills.csv row Electricity: bills by the unit") != std::string::npos; });
		std::erase_if(World.Selling.Setup.Bills, [](const EconomySim::FBill& Bill) { return Bill.Name == "Electricity"; });
		AddProblems(World, "selling", World.Selling.Problems);
		World.Heat = SimTest::LoadHeatData(Data, "FullGame");
		AddProblems(World, "heat", World.Heat.Problems);
		World.Police = SimTest::LoadCaseData(Data, "Update2");
		AddProblems(World, "police", World.Police.Problems);
		World.Money = SimTest::LoadMoneyRules(Data, "Standard");
		AddProblems(World, "money", World.Money.Problems);
		World.Crew = SimTest::LoadCrewData(Data, "Update2");
		AddProblems(World, "crew", World.Crew.Problems);
		World.Road = SimTest::LoadRoadData(Data, "Stage3");
		AddProblems(World, "road", World.Road.Problems);
		SkillSim::FContent Content;
		Content.DemoVersion = 0; // the full game, not the demo
		Content.Release = SkillSim::ERelease::Update2;
		World.Skills = SimTest::LoadSkillData(Data, "Standard", Content);
		AddProblems(World, "skills", World.Skills.Problems);
		std::vector<std::string> CarryoverProblems;
		World.Carryover = SimTest::LoadCarryover(Data, CarryoverProblems);
		AddProblems(World, "carryover", CarryoverProblems);
		if (!World.On("UsePolice"))
		{
			World.Police.Data.Rules.bEnabled = false;
		}
		if (!World.On("UseReferrals"))
		{
			for (auto& Customer : World.Selling.Setup.Customers)
			{
				Customer.ReferralChancePerWeek = 0.f;
			}
		}
		if (!World.On("UseSkills"))
		{
			World.Skills.Data.Rules.SkillXpScale = 0.f;
		}
		if (!World.On("UseGrades"))
		{
			std::fill(std::begin(World.Selling.Setup.GradeMultiplier), std::end(World.Selling.Setup.GradeMultiplier), 1.f);
		}

		const FTable Game = Open(World, Data + "/Core/DT_GameRules.csv");
		World.FrontedGrams = Game.Number("FullGame", "FrontedProductGrams");
		World.FrontedDebt = Usd(Game.Number("FullGame", "FrontedDebtUSD"));
		World.FrontedDue = static_cast<int>(Game.Number("FullGame", "FrontDueDay"));
		World.OuncePrice = Usd(Game.Number("FullGame", "ContactOuncePriceUSD"));
		World.OunceRise = Game.Number("FullGame", "ContactPriceRisePercent") / 100.0;
		World.DayWorkPays = Usd(Open(World, Data + "/Custody/DT_DefenseWork.csv").Number("OddJob", "PaysUSD"));

		const FTable Custody = Open(World, Data + "/Custody/DT_CustodyRules.csv");
		World.GraceAfterRelease = static_cast<int>(Custody.Number("Update2", "GraceDaysAfterRelease"));
		World.DayWorkPerWeek = static_cast<int>(Custody.Number("Update2", "DayWorkPerWeek"));
		World.DayWorkBelow = Usd(Custody.Number("Update2", "BrokeBelowUSD"));

		const FTable Gear = Open(World, Data + "/Growing/DT_Equipment.csv");
		World.StarterLamp = LampFrom(Gear, "Lamp_GC75");
		World.BigLamp = LampFrom(Gear, "Lamp_SP200");
		World.StarterWatts = Gear.Number("Lamp_GC75", "PowerWatts");
		World.BigWatts = Gear.Number("Lamp_SP200", "PowerWatts");
		World.FilterWatts = Gear.Number("Exhaust_FilterKit", "PowerWatts");
		World.FirstLampPrice = Usd(Gear.Number("Lamp_SP200", "PriceUSD"));
		World.TentSlots = std::max(1, static_cast<int>(Gear.Number("GrowTent_2x4", "PlantSlots")));
		World.SlotPrice = Usd((Gear.Number("GrowTent_2x4", "PriceUSD") + Gear.Number("Lamp_SP200", "PriceUSD")) / World.TentSlots
			+ Gear.Number("Pot_11L", "PriceUSD"));
		World.BigSpreadPercent = static_cast<float>(Gear.Number("Lamp_SP200", "LightSpreadPercent"));
		World.StarterAlone = LightAlone(World.StarterLamp, static_cast<float>(Gear.Number("Lamp_GC75", "LightSpreadPercent")));
		World.BigAlone = LightAlone(World.BigLamp, World.BigSpreadPercent);
		const FTable Spots = Open(World, Data + "/Growing/DT_GrowSpots.csv");
		World.BigShared = LightShared(World, Spots, "GrowTent_2x4", World.BigLamp, World.BigSpreadPercent);
		World.SoilPrice = Usd(Gear.Number("Soil_50L", "PriceUSD") / Gear.Number("Soil_50L", "Uses"));
		World.FilterPrice = Usd(Gear.Number("Exhaust_FilterKit", "PriceUSD"));
		World.FilterCut = static_cast<float>(Gear.Number("Exhaust_FilterKit", "SmellReductionPercent"));
		World.SpaceCut = static_cast<float>(Gear.Number("GrowTent_2x4", "SmellReductionPercent"));
		World.SeedPrice = Usd(Open(World, Data + "/Economy/DT_Seeds.csv").Number("RentParty", "PriceUSD"));
		const FTable Bills = Open(World, Data + "/Economy/DT_Bills.csv");
		World.PowerPrice = Bills.Number("Electricity", "PricePerUnitUSD");
		World.PowerBaseline = Bills.Number("Electricity", "BaselineUnitsPerDay");
		const FTable Recipes = Open(World, Data + "/Crafting/DT_Recipes.csv");
		World.TrimMinutes = Recipes.Number("Trim_Hand", "WorkMinutes");
		World.TrimXp = Recipes.Number("Trim_Hand", "Xp");
		World.BagMinutes = Recipes.Number("Bag_Zip", "WorkMinutes");
		World.BagXp = Recipes.Number("Bag_Zip", "Xp");
		std::vector<EconomySim::FBill>& Due = World.Selling.Setup.Bills;
		Due.erase(std::remove_if(Due.begin(), Due.end(), [](const EconomySim::FBill& Bill) { return Bill.Name != "Rent"; }), Due.end());

		const FTable Unlocks = Open(World, Data + "/Progression/DT_Unlocks.csv");
		const auto Cost = [&Unlocks](const char* Row) { return Usd(Unlocks.Number(Row, "CostUSD")); };
		const auto Needs = [&Unlocks](const char* Row) { return static_cast<int>(Unlocks.Number(Row, "ReqAmount")); };
		World.CarPrice = Cost("Car_Private");
		World.CrewCustomers = Needs("Runner_Hire");
		World.SecondFrontPrice = Cost("SecondFront_Accountant");
		const FTable Terms = Open(World, Data + "/Fronts/DT_FrontRules.csv");
		World.FrontDown = Usd(Terms.Number("Laundromat", "DownPaymentUSD"));
		World.FrontOffPerMachine = Usd(Terms.Number("Laundromat", "OffPerOldMachineUSD"));
		World.FrontSellerShare = Terms.Number("Laundromat", "SellerSharePercent") / 100.0;
		World.FrontBroken = static_cast<int>(Terms.Number("Laundromat", "BrokenAtStart"));
		World.LicensePrice = Cost("License_Apply");
		World.RecordPrice = Cost("Record_Lawyer");
		World.RecordDays = Needs("Record_Lawyer");
		if (Unlocks.Text(Unlocks.Row("Block_Hold"), "ReqKind") != "Cash")
		{
			World.Problems.push_back("DT_Unlocks Block_Hold: this playthrough only knows a Cash requirement there.");
		}
		World.BossSavings = Usd(Unlocks.Number("Block_Hold", "ReqAmount"));
		World.LawyerPrice = Cost("Lawyer_Retainer");
		const FTable Contacts = Open(World, Data + "/Progression/DT_Contacts.csv");
		World.PlumberCustomers = static_cast<int>(Contacts.Number("Plumber", "MeetReqAmount"));
		World.MentorCustomers = static_cast<int>(Contacts.Number("Mentor", "MeetReqAmount"));
		World.WholesaleWeeklySales = Usd(Contacts.Number("Connect", "MeetReqAmount"));
		const FTable Rungs = Open(World, Data + "/Progression/DT_Rungs.csv");
		for (const std::vector<std::string>& Row : Rungs.Csv.Rows)
		{
			World.Rungs.push_back({ Row[0], Rungs.Number(Row, "SalesFullPerWeekUSD"), Rungs.Number(Row, "UpkeepPerWeekUSD"),
				static_cast<int>(Rungs.Number(Row, "TargetStartDay")) });
		}

		World.Property = SimTest::LoadPropertyDataForPreset(Data, "FullGame");
		AddProblems(World, "Property", World.Property.Problems);
		const FTable Properties = Open(World, Data + "/World/DT_Properties.csv");
		for (const char* Name : { "Halcyon_4B", "Calder_House", "Ropewalk_GrowHouse", "Ropewalk_Warehouse" })
		{
			FPlaceRow Place;
			Place.Name = Name;
			Place.Row = World.Property.Row(Name);
			Place.RentPerWeek = Usd(Bills.Number("Rent", "FixedAmountUSD"));
			Place.PowerLimit = Properties.Number(Name, "PowerLimitWatts");
			Place.StashLevel = static_cast<int>(Properties.Number(Name, "StashLevel"));
			const double Walls = Properties.Number(Name, "SharedWalls");
			Place.SmellShare = std::clamp(Walls * World.Get("WallSmellShare"), World.Get("OpenAirSmellShare"), 1.0);
			World.Places.push_back(Place);
		}

		const FTable Blocks = Open(World, Data + "/World/DT_Blocks.csv");
		for (const std::vector<std::string>& Row : Blocks.Csv.Rows)
		{
			FBlock Block;
			Block.Name = Row[0];
			Block.X = Blocks.Number(Row, "CenterXM");
			Block.Y = Blocks.Number(Row, "CenterYM");
			Block.Buyers = Blocks.Number(Row, "Residents") * Blocks.Number(Row, "CustomerShare");
			Block.Spend = Blocks.Number(Row, "SpendPerCustomerUSD");
			Block.Patrols = static_cast<float>(Blocks.Number(Row, "PatrolsPerDay"));
			if (Blocks.Text(Row, "Release") != "Later")
			{
				World.Blocks.push_back(Block);
			}
		}

		const FTable Steps = Open(World, Data + "/Rivals/DT_RivalSteps.csv");
		const auto StepOrder = [&Steps](const std::string& Name) { return static_cast<int>(Steps.Number(Name, "Order")); };
		for (const std::vector<std::string>& Row : Steps.Csv.Rows)
		{
			if (Steps.Text(Row, "Release") != "Later")
			{
				World.Steps.push_back({ Steps.Number(Row, "MinGrudge"), static_cast<int>(Steps.Number(Row, "MinDaysOnStepBefore")),
					Steps.Text(Row, "bHostile") == "True" });
			}
		}
		const FTable Crews = Open(World, Data + "/Rivals/DT_RivalCrews.csv");
		std::map<std::string, int> CrewIndex;
		for (const std::vector<std::string>& Row : Crews.Csv.Rows)
		{
			if (Crews.Text(Row, "bSellsProduct") != "True")
			{
				continue;
			}
			FRivalCrew Crew;
			Crew.Name = Row[0];
			Crew.Signature = Crews.Text(Row, "SignatureMove");
			Crew.MaxStep = std::min(StepOrder(Crews.Text(Row, "MaxStep")), static_cast<int>(World.Steps.size()) - 1);
			Crew.PriceFactor = Crews.Number(Row, "PriceFactor");
			Crew.GrudgeScale = Crews.Number(Row, "GrudgeScale");
			Crew.Boldness = Crews.Number(Row, "Boldness");
			Crew.TaxShare = Crews.Number(Row, "TaxPercent") / 100.0;
			CrewIndex[Crew.Name] = static_cast<int>(World.Rivals.size());
			World.Rivals.push_back(Crew);
		}
		const FTable Held = Open(World, Data + "/Rivals/DT_RivalBlocks.csv");
		for (const std::vector<std::string>& Row : Held.Csv.Rows)
		{
			const auto Crew = CrewIndex.find(Held.Text(Row, "Crew"));
			for (FBlock& Block : World.Blocks)
			{
				// A block with two crews counts for the one that holds more of it.
				const double Share = Held.Number(Row, "StartSharePercent") / 100.0;
				if (Crew != CrewIndex.end() && Block.Name == Held.Text(Row, "Block") && Share > Block.CrewShare)
				{
					Block.Crew = Crew->second;
					Block.CrewShare = Share;
				}
			}
		}
		for (const FBlock& Block : World.Blocks)
		{
			if (Block.Crew >= 0)
			{
				World.Rivals[static_cast<size_t>(Block.Crew)].Demand += Block.Buyers * Block.Spend;
			}
		}
		const FTable Moves = Open(World, Data + "/Rivals/DT_RivalMoves.csv");
		const std::map<std::string, bool> Played = { { "SpreadWord", true }, { "LeanOnRegular", true }, { "LandlordWord", true },
			{ "UndercutBlock", true }, { "CallItIn", true }, { "StashRobbery", true }, { "FileComplaints", true } };
		for (const std::vector<std::string>& Row : Moves.Csv.Rows)
		{
			if (Played.count(Row[0]) > 0)
			{
				World.Moves.push_back({ Row[0], StepOrder(Moves.Text(Row, "MinStep")), Moves.Text(Row, "Who") == "Rival",
					static_cast<int>(Moves.Number(Row, "LastsDays")), static_cast<int>(Moves.Number(Row, "CooldownDays")),
					Moves.Number(Row, "VictimLosesPercent") / 100.0, Moves.Number(Row, "VictimStrength") });
			}
		}
		const FTable Turf = Open(World, Data + "/Rivals/DT_TurfRules.csv");
		World.ShopAround = Turf.Number("Update2", "ShopAroundPercentPerDay") / 100.0;
		World.PricePower = Turf.Number("Update2", "PricePower");
		World.ReliabilityPower = Turf.Number("Update2", "ReliabilityPower");
		World.Tolerated = Turf.Number("Update2", "ToleratedSharePercent");
		World.ToleranceRise = Turf.Number("Update2", "ToleranceRisePointsPerWeek");
		World.GrudgePerPoint = Turf.Number("Update2", "GrudgePerPointPerDay");
		World.GrudgeFade = Turf.Number("Update2", "GrudgeFadePerDay");
		World.UpkeepPerBlock = Turf.Number("Update2", "UpkeepPerBlockUSD");
		World.UpkeepPower = Turf.Number("Update2", "UpkeepPower");
		World.SalesWindowDays = Turf.Number("Update2", "SalesWindowDays");
		World.HoldingShare = Open(World, Data + "/Rivals/DT_TurfLevels.csv").Number("Holding", "MinSharePercent") / 100.0;
		World.DealShareCap = Open(World, Data + "/Rivals/DT_RivalDeals.csv").Number("KeepYourSide", "ShareCapPercent");

		const FTable Release = Open(World, Data + "/Custody/DT_ReleaseRoutes.csv");
		World.BondNow = Release.Number("Bondsman", "PayNowPercent") / 100.0;
		World.BondLater = Release.Number("Bondsman", "PayLaterPercent") / 100.0;
		World.BondMaxSeverity = static_cast<int>(Release.Number("Bondsman", "MaxSeverity"));
		World.BailWeekDays = static_cast<int>(Open(World, Data + "/Custody/DT_CustodyRules.csv").Number("Update2", "BailWeekDays"));
		const FTable Ladder = Open(World, Data + "/Custody/DT_SentenceLadder.csv");
		for (const std::vector<std::string>& Row : Ladder.Csv.Rows)
		{
			const size_t Rung = static_cast<size_t>(Ladder.Number(Row, "Rung"));
			World.LadderDays.resize(std::max(World.LadderDays.size(), Rung + 1), 0);
			World.LadderPrison.resize(std::max(World.LadderPrison.size(), Rung + 1), false);
			const std::string Kind = Ladder.Text(Row, "Kind");
			if (Kind == "County" || Kind == "Prison")
			{
				World.LadderDays[Rung] = static_cast<int>(Ladder.Number(Row, "DaysOutside"));
				World.LadderPrison[Rung] = Kind == "Prison";
			}
		}

		const FTable Customers = Open(World, Data + "/Economy/DT_Customers.csv");
		for (const std::vector<std::string>& Row : Customers.Csv.Rows)
		{
			World.Windows.push_back(static_cast<float>(Customers.Number(Row, "MeetingWindowHours")));
		}
		FillTown(World);
		AddProblems(World, "the town", EconomySim::ValidateSetup(World.Selling.Setup));
		return World;
	}

	inline std::vector<FStyle> LoadStyles(FWorld& World, const std::string& Root, const std::map<std::string, double>& Changed)
	{
		std::vector<FStyle> Styles;
		const FTable Table = Open(World, Root + "/Tools/balance/long-game-players.csv");
		for (const std::vector<std::string>& Row : Table.Csv.Rows)
		{
			FStyle Style;
			Style.Name = Row[0];
			Style.Drives = Table.Text(Row, "Drives");
			Style.RivalAnswer = Table.Text(Row, "RivalAnswer");
			for (const std::string& Column : Table.Csv.Header)
			{
				if (Column != "Player" && Column != "Name" && Column != "Description" && Column != "Drives" && Column != "RivalAnswer")
				{
					Style.Numbers[Column] = Table.Number(Row, Column);
				}
			}
			for (const auto& [Column, Value] : Changed)
			{
				if (Style.Numbers.count(Column) == 0)
				{
					World.Problems.push_back("long-game-players.csv has no column " + Column + " to change");
				}
				Style.Numbers[Column] = Value;
			}
			Styles.push_back(Style);
		}
		return Styles;
	}
}
