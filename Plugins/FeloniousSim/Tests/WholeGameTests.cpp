// Every system of demo versions 2 to 5, switched on together and played badly.
//
// Each system has its own tests, and most of those run it alone. This file asks what only all
// of them at once can answer: when cash moves between the jar, the stash and its bricks, buds go
// from plant to tray to scale to bag to customer, and gear wears out under it all, does anything
// appear, vanish or leave its range? Does the same seed still play the same game? And does it
// play the same with everything saved to a file and loaded again and again along the way?
//
// The player here does things at random, in any order, whether or not they make sense. When a new
// system is switched on in a later version, give it a turn in Act(), a line in Check() and its
// section in Save() and Load().

#include "CashData.h"
#include "CraftData.h"
#include "EconomyData.h"
#include "GearData.h"
#include "GeneticsData.h"
#include "GrowRoomData.h"
#include "HeatData.h"
#include "NerveData.h"
#include "PreRollData.h"
#include "RecipeLearningData.h"
#include "RivalData.h"
#include "SaveTestStorage.h"
#include "SkillData.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Crafting/CraftTrail.h"
#include "Crafting/RecipeNotebook.h"
#include "Phone/PhoneLog.h"
#include "Progression/SkillHooks.h"
#include "Rivals/RivalStreet.h"
#include "Saving/BrickSaveSections.h"
#include "Saving/CrossBookSave.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/PreRollSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/RivalSaveSections.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace
{
	using EconomySim::FCents;
	using EconomySim::FMinute;

	constexpr const char* Preset = "FullDemo";
	constexpr int PotCount = 2;
	constexpr int Actions = 4000; // about four in-game weeks
	constexpr int GamesPerVersion = 12;
	constexpr float DisplayStep = 0.1f; // the pocket scale's ScaleStepGrams

	// The tables, as one demo version plays them.
	struct FTables
	{
		// bRivals: the first rival crew as well, which stage 3 switches on.
		explicit FTables(int InVersion, bool bRivals = false)
			: Version(InVersion)
		{
			const char* const Root = std::getenv("SIM_REPO_ROOT");
			const std::string Data = std::string(Root != nullptr ? Root : ".") + "/Data";
			const auto Keep = [this](const std::vector<std::string>& Found) { Problems.insert(Problems.end(), Found.begin(), Found.end()); };

			Crafts = SimTest::LoadCraftData(Data);
			Keep(Crafts.Problems);
			Plants = SimTest::LoadPlantData(Data + "/Growing");
			Keep(Plants.Problems);
			Gear = SimTest::LoadGearData(Data);
			Keep(Gear.Problems);
			Rooms = SimTest::LoadGrowRoomData(Data + "/Growing");
			Keep(Rooms.Problems);
			const SimTest::FEconomyData Economy = SimTest::LoadEconomyData(Data, Preset, Version);
			for (const std::string& Problem : Economy.Problems)
			{
				// The one thing the selling model says it can't do yet. The players here pay no electric bill.
				if (Problem.find("bills by the unit") == std::string::npos)
				{
					Problems.push_back(Problem);
				}
			}
			Selling = Economy.Setup;
			const SimTest::FHeatDataLoad HeatLoad = SimTest::LoadHeatData(Data, Preset, "Demo", Version);
			Keep(HeatLoad.Problems);
			Heat = HeatLoad.Data;
			HeatLevels = HeatLoad.LevelNames;
			const SimTest::FStashDataLoad StashLoad = SimTest::LoadStashData(Data, Preset, Version);
			Keep(StashLoad.Problems);
			Stash = StashLoad.Data;
			const SimTest::FCashDataLoad CashLoad = SimTest::LoadCashData(Data, Preset, Version);
			Keep(CashLoad.Problems);
			Cash = CashLoad.Data;
			const SimTest::FPreRollDataLoad PreRollLoad = SimTest::LoadPreRollData(Data, Preset, Version);
			Keep(PreRollLoad.Problems);
			PreRolls = PreRollLoad.Data;
			const SimTest::FNerveDataLoad NerveLoad = SimTest::LoadNerveData(Data, Preset, Version);
			Keep(NerveLoad.Problems);
			Nerve = NerveLoad.Data;
			const SimTest::FLearningData Learning = SimTest::LoadLearningData(Data);
			Keep(Learning.Problems);
			Lessons = Learning.In(Version);

			const std::string PlantRow = SimTest::FCraftData::Text(Crafts.GameRules, Preset, "PlantRules");
			const std::string SkillRow = SimTest::FCraftData::Text(Crafts.GameRules, Preset, "SkillRules");
			SkillSim::FContent Content;
			Content.DemoVersion = Version;
			const SimTest::FSkillDataLoad SkillLoad = SimTest::LoadSkillData(Data, SkillRow, Content);
			Keep(SkillLoad.Problems);
			Skills = SkillLoad.Data;
			CraftRules = CraftSim::NotebookInVersion(Crafts.RulesFor(SimTest::FCraftData::Text(Crafts.GameRules, Preset, "CraftRules"), SkillRow), Version);
			PlantRules = Plants.RulesRow(PlantRow);
			RoomRules = PlantSim::PlayedRoomRules(Rooms.Room(PlantRow), Version);
			Troubles = PlantSim::PlayedProblems(Rooms.Troubles, Version);
			Genetics = SimTest::LoadGeneticsData(Data, Plants);
			Keep(Genetics.Problems);
			const PlantSim::FGeneticsRules& Genes = Genetics.RulesRow(PlantRow);
			GeneRules = PlantSim::StrainGeneticsOn(Genes, Version) ? Genes : PlantSim::FGeneticsRules{};
			if (bRivals)
			{
				const SimTest::FRivalDataLoad RivalLoad = SimTest::LoadRivalData(Data, "Stage3");
				Keep(RivalLoad.Problems);
				Rivals = RivalLoad.Data;
				Rivals.Rules.QuietMinutes = 0; // the quiet time after loading is meant to change the game, and here a save may not
				RivalNames.Blocks = RivalLoad.BlockNames;
				for (std::size_t Index = 0; Index < Selling.Customers.size(); ++Index)
				{
					RivalNames.Customers.push_back(Selling.Customers[Index].Name);
					Residents.push_back({ static_cast<int>(Index) % 3 % Rivals.BlockCount, true });
				}
			}
		}

		int Version = 0;
		std::vector<std::string> Problems;
		SimTest::FCraftData Crafts;
		SimTest::FPlantData Plants;
		SimTest::FGearData Gear;
		SimTest::FGrowRoomData Rooms;
		SimTest::FGeneticsData Genetics;
		EconomySim::FSetup Selling;
		HeatSim::FData Heat;
		std::vector<std::string> HeatLevels; // the names of their rows
		StashSim::FData Stash;
		CashSim::FData Cash;
		PreRollSim::FData PreRolls;
		NerveSim::FData Nerve;
		CraftSim::FLessons Lessons;
		SkillSim::FData Skills;
		CraftSim::FRules CraftRules;
		PlantSim::FRules PlantRules;
		PlantSim::FRoomRules RoomRules;
		PlantSim::FProblemRules Troubles;
		PlantSim::FGeneticsRules GeneRules;
		RivalSim::FData Rivals; // no crew unless they were asked for
		SaveSim::FRivalNames RivalNames;
		RivalSim::FResidents Residents; // which block each customer lives on
	};

	// The player's own dice, apart from every system's.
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
		int Below(int Count) { return static_cast<int>(Next() % static_cast<std::uint64_t>(Count)); }
		bool OneIn(int Count) { return Below(Count) == 0; }
		float Share() { return static_cast<float>(Below(10000)) / 10000.f; }
	};

	constexpr PlantSim::FShelfRules SeedShelf{ 10, 3 };
	constexpr std::uint64_t SeedRun = 1224; // the run's own number, for the seeds out of an envelope

	struct FPot
	{
		bool bPlanted = false;
		std::string StrainRow; // the row it is saved under: its mother's, for a seed from a cross
		PlantSim::FPlant Plant;
		PlantSim::FPlantTroubles Troubles;
		PlantSim::FPlantGenes Genes;
		PlantSim::FPlantLine Line; // what they bred it from, and whose pollen reached it
		PlantSim::FStrain Strain; // its own numbers, from its genes
		float LampHeightCm = 60.f;
		float LastBudFill = 0.f;
	};

	// A cutting, not planted yet.
	struct FCutting
	{
		std::string StrainRow;
		PlantSim::FBred Bred;
		PlantSim::FPlantGenes Genes;
	};

	struct FTray
	{
		std::string ProductKey; // the cross it is of, or nothing
		PlantSim::FBatch Batch;
		CraftSim::FPan Pan;
	};

	// A sealed bag, and how much plant is in it with no water at all.
	struct FSealed
	{
		CraftSim::FBag Bag;
		double DryGrams = 0.0;
	};

	class FGame
	{
	public:
		FGame(const FTables& InTables, std::uint64_t Seed)
			: Tables(InTables)
			, Dice{ Seed * 7919 }
			, GearDice(CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed) * 3 + 1))
			, HandDice(CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed) * 5 + 1))
		{
			Economy = EconomySim::NewEconomy(Tables.Selling, Tables.Selling.Rules.WakeUpHour * EconomySim::MinutesPerHour, Seed, Events);
			Economy.Cash += Dollars(5000); // enough to try everything, and to miss a few rents
			StartCash = Economy.Cash;
			Heat = HeatSim::NewHeat(Tables.Heat, Seed);
			Heat.Minute = Economy.Minute;
			Rivals = RivalSim::NewRivals(Tables.Rivals, Seed, Economy.Minute);
			if (Tables.Rivals.Rules.bEnabled)
			{
				Economy.Cash += Dollars(20000); // three months is a lot of rent
				StartCash = Economy.Cash;
				if (Seed % 2 == 0)
				{
					Rivals.bKnowYou = true; // half the games start with bad blood
					Rivals.Step = RivalSim::EStep::Warning;
					Rivals.Grudge = 45.f;
				}
			}
			Room = PlantSim::NewGrowRoom(Tables.RoomRules, Tables.Troubles);
			for (const char* Owned : { "TrimKit", "Scale_Pocket" })
			{
				Gear[Owned] = GearSim::NewGear(Wear(Owned), GearDice);
			}
		}

		// Plays the game to the end, or until rent day evicts them. The number is every bit of how it went.
		// CloseEvery: quit, and start again from the save, after so many turns. 0 is never.
		std::uint64_t Play(bool bCheck, int CloseEvery = 0)
		{
			for (int Turn = 0; Turn < (Tables.Rivals.Rules.bEnabled ? 3 * Actions : Actions) && !Economy.bEvicted; ++Turn)
			{
				Act();
				if (!Dice.OneIn(5))
				{
					AnswerCustomers(); // most of the time they hear the phone and the door
				}
				HearEvents();
				Remember(static_cast<std::uint64_t>(Economy.Cash));
				Remember(static_cast<std::uint64_t>(Stash.Cash));
				if (bCheck && !bBroken)
				{
					Check(Turn);
				}
				if (CloseEvery > 0 && Turn % CloseEvery == CloseEvery - 1 && !bBroken)
				{
					const SaveSim::FSections Saved = Save();
					Forget();
					Load(Saved);
				}
			}
			Remember(static_cast<std::uint64_t>(Economy.Minute));
			return Print;
		}

		std::map<std::string, int> Did; // how often each thing really happened
		std::set<int> Warned; // regulars who said they'd had enough, and haven't left since

	private:
		static FCents Dollars(int Whole) { return static_cast<FCents>(Whole) * 100; }
		GearSim::FWear Wear(const std::string& Item) const { return Tables.Gear.In(Item, Tables.Version); }
		bool Has(const std::string& Item) const { return Gear.count(Item) != 0; }
		float ShareOf(const std::string& Item) const { return Has(Item) ? GearSim::EffectShare(Gear.at(Item), Wear(Item)) : 0.f; }

		void Remember(std::uint64_t Bits) { Print = (Print ^ Bits) * 1099511628211ull; }
		void Remember(float Number)
		{
			std::uint32_t Bits = 0;
			std::memcpy(&Bits, &Number, sizeof(Bits));
			Remember(static_cast<std::uint64_t>(Bits));
		}

		// Stops at the first thing wrong, or one mistake would fail on every turn after it.
		void Expect(bool bFine, const std::string& What)
		{
			if (!bFine && !bBroken)
			{
				bBroken = true;
				EXPECT_TRUE(bFine, "version " + std::to_string(Tables.Version) + ", " + What);
			}
		}

		bool Spend(int Whole)
		{
			if (Economy.Cash < Dollars(Whole))
			{
				return false;
			}
			Economy.Cash -= Dollars(Whole);
			CashOut += Dollars(Whole);
			CashSim::OpenToPay(JarBricks, Economy.Cash);
			return true;
		}

		void HearEvents()
		{
			using EType = EconomySim::EEventType;
			for (const EconomySim::FEvent& Event : Events)
			{
				Remember(static_cast<std::uint64_t>(Event.Type));
				Remember(static_cast<std::uint64_t>(Event.Amount));
				HearOnPhone(Event);
				switch (Event.Type)
				{
				case EType::SaleCompleted:
					CashIn += Event.bOnCredit ? 0 : Event.Amount;
					HeatSim::RecordSale(Heat, Tables.Heat, Tables.Selling.Customers[static_cast<size_t>(Event.Customer)].Name == "Undercover");
					++Did["sold a bag"];
					break;
				case EType::PreRollsSold:
					CashIn += Event.Amount;
					PreRollsSold += Event.Count;
					HeatSim::RecordSale(Heat, Tables.Heat, Tables.Selling.Customers[static_cast<size_t>(Event.Customer)].Name == "Undercover");
					++Did["sold pre-rolls"];
					break;
				case EType::Tipped:
				case EType::CreditRepaid:
					CashIn += Event.Amount;
					break;
				case EType::BillPaid:
					CashOut += Event.Amount;
					break;
				case EType::VisitorArrived:
					Expect(Heat.Minute == Event.Minute / EconomySim::MinutesPerHour * EconomySim::MinutesPerHour, "a knock counts in its own hour");
					HeatSim::RecordVisitor(Heat, Tables.Heat, Event.bFirstVisit);
					break;
				default:
					break;
				}
			}
			SkillSim::PracticeSelling(Skills, Tables.Skills, Events, Practices);
			RivalSim::FEvents Happened;
			RivalSim::HearSales(Rivals, Tables.Rivals, Economy, Tables.Selling, Tables.Residents, Events, Happened);
			for (const EconomySim::FEvent& Event : Events)
			{
				if (Event.Type == EType::OrderTexted)
				{
					Expect(!Economy.Regulars[static_cast<size_t>(Event.Customer)].bElsewhere, "nobody texts you while they buy from the crew");
				}
			}
			Events.clear();
			HearRivals(Happened);
		}

		// A text for each order and from whoever nobody opened to. Whoever buys has their thread read.
		void HearOnPhone(const EconomySim::FEvent& Event)
		{
			PhoneSim::Heard(Phone, Event, Tables.Selling, Economy.PricePerGram);
			const std::string Thread = Event.Customer >= 0 ? Tables.Selling.Customers[static_cast<std::size_t>(Event.Customer)].Name : "Pruitt";
			if (Event.Type == EconomySim::EEventType::SaleCompleted)
			{
				PhoneSim::ReadThread(Phone, Thread);
			}
			else if (Event.Type == EconomySim::EEventType::OrderTexted || Event.Type == EconomySim::EEventType::VisitorLeft || Event.Type == EconomySim::EEventType::BillPaid)
			{
				PhoneSim::AddText(Phone, { Thread, Event.Minute, "DT_Barks", Thread + "_01", { { "Time", PhoneSim::EValueKind::Minute, Event.VisitMinute, 0.f, "" } }, Event.OrderId, false });
			}
			Remember(static_cast<std::uint64_t>(Phone.Texts.size() * 1000 + Phone.Cards.size()));
			Remember(static_cast<std::uint64_t>(PhoneSim::Unread(Phone)));
		}

		// The crew's turn, and what it does to the regulars and the landlord.
		void HearRivals(RivalSim::FEvents& Happened)
		{
			RivalSim::AdvanceTo(Rivals, Tables.Rivals, RivalSim::LookAround(Economy, Tables.Selling, Tables.Residents, 1), Economy.Minute, Happened);
			for (const RivalSim::FEvent& Event : Happened)
			{
				Remember(static_cast<std::uint64_t>(Event.Type));
				++Did[RivalSim::EventNames[static_cast<int>(Event.Type)]];
				if (Event.Type == RivalSim::EEvent::RegularWarned)
				{
					Warned.insert(Event.Customer);
				}
				if (Event.Type == RivalSim::EEvent::RegularLeft)
				{
					Expect(Event.bByThem || Warned.count(Event.Customer) != 0, "nobody leaves over bad visits without a warning first");
					Warned.erase(Event.Customer);
				}
			}
			RivalSim::TellRegulars(Economy, Tables.Selling, Happened);
			Did["the crew called the inspector"] += RivalSim::TellLandlord(Heat, Tables.Heat, Happened) ? 1 : 0;
			Remember(Rivals.Grudge);
			Remember(Rivals.Reliability);
			Remember(static_cast<std::uint64_t>(Rivals.Cash));
		}

		void DealWithRivals()
		{
			if (!Tables.Rivals.Rules.bEnabled)
			{
				return;
			}
			RivalSim::FEvents Happened;
			FCents Cost = 0;
			const int Choice = Dice.Below(40);
			const char* What = "asked them for something";
			RivalSim::EResult Result = RivalSim::EResult::NotNow;
			if (Choice == 0)
			{
				What = "signed a deal";
				Result = RivalSim::SignDeal(Rivals, Tables.Rivals, 1, 1, Cost, Happened);
			}
			else if (Choice == 1 && Dice.OneIn(4))
			{
				What = "broke a deal";
				Result = RivalSim::BreakDeal(Rivals, Tables.Rivals, Happened);
			}
			else if (Choice == 2)
			{
				What = "answered about renewing a deal";
				Result = RivalSim::RenewDeal(Rivals, Tables.Rivals, Dice.OneIn(2));
			}
			else if (Choice == 3)
			{
				What = "sat down with them";
				Result = RivalSim::AskForSitDown(Rivals, Tables.Rivals);
			}
			else if (Choice < 8 && Economy.Cash > Dollars(2000))
			{
				What = "made a move on them";
				const auto Move = static_cast<RivalSim::EMove>(Dice.Below(RivalSim::MoveCount));
				Result = RivalSim::MakeMove(Rivals, Tables.Rivals, Move, Dice.Below(Tables.Rivals.BlockCount), Cost, Happened);
			}
			else if (Choice < 11)
			{
				What = "answered whether they take new customers";
				Result = RivalSim::TakeNewCustomers(Rivals, Tables.Rivals, !Dice.OneIn(4));
			}
			Did[What] += Result == RivalSim::EResult::Done ? 1 : 0;
			Expect(Cost >= 0 && (Result == RivalSim::EResult::Done || Cost == 0), "a move that didn't happen costs nothing");
			Economy.Cash -= Cost;
			CashOut += Cost;
			CashSim::OpenToPay(JarBricks, Economy.Cash);
			HearRivals(Happened);
		}

		// Crafts a recipe with clumsy hands, if they may, or half the time from their notes once they've mastered it. Uses up what goes in and tells the heat what it left behind.
		bool Craft(const std::string& Name, CraftSim::FCraftResult& Out, float OrderGrams = 0.f)
		{
			const auto Found = Tables.Crafts.Recipes.find(Name);
			if (Found == Tables.Crafts.Recipes.end() || Found->second.Version > Tables.Version)
			{
				return false;
			}
			const SimTest::FCraftRecipeRow& Row = Found->second;
			CraftSim::FCraftContext Context;
			Context.bKnowsRecipe = CraftSim::Knows(Known, Tables.Lessons, Name.c_str());
			Context.bAtStation = true;
			Context.bHasTool = true;
			Context.OrderGrams = OrderGrams;
			for (int Input = 0; Input < CraftSim::MaxInputs; ++Input)
			{
				const std::string& Item = Row.Inputs[Input];
				Context.InputsOnHand[Input] = Item == "LooseCash" ? static_cast<float>(CashSim::LooseCash(Economy.Cash, JarBricks) / 100)
					: Item == "Buds" ? OrderGrams : Has(Item) ? 1.f : static_cast<float>(Items[Item]);
			}
			if (CraftSim::CheckCanCraft(Row.Recipe, Context) != CraftSim::ECraftCheck::Ok)
			{
				return false;
			}
			float Values[CraftSim::MaxSteps] = {};
			for (int Step = 0; Step < Row.Recipe.StepCount; ++Step)
			{
				const CraftSim::FStep& Wanted = Row.Recipe.Steps[Step];
				Values[Step] = Wanted.Target + (Dice.Share() - 0.5f) * 2.6f * Wanted.Window;
			}
			const float Steadiness = NerveSim::SteadinessAt(Nerve, Tables.Nerve, Economy.Minute);
			Did["crafted with shaking hands"] += Steadiness < 1.f ? 1 : 0;
			const CraftSim::FCrafter Crafter = SkillSim::CrafterFor(Skills, Tables.Skills, Steadiness);
			const float ToolShare = Row.Tool == "TrimKit" ? ShareOf("TrimKit") : 1.f;
			const bool bMastered = CraftSim::CheckCanRepeat(Notebook, Tables.CraftRules, Name.c_str(), Row.Recipe, Context) == CraftSim::ECraftCheck::Ok;
			if (bMastered && Dice.OneIn(2))
			{
				Out = CraftSim::CraftFromNotes(Notebook, Tables.CraftRules, Name.c_str(), Row.Recipe, Crafter, Context, ToolShare);
				Expect(!Out.bHazard && !Out.bRuined && Out.XpGained == 0.f, Name + ": from the notes nothing goes wrong and nothing is learned");
				++Did["repeated a recipe from the notes"];
			}
			else
			{
				Out = CraftSim::Craft(Row.Recipe, Tables.CraftRules, Crafter, Values, Row.Recipe.StepCount, OrderGrams, ToolShare);
			}
			CraftSim::WriteDown(Notebook, Tables.CraftRules, Name.c_str(), Out);
			Expect(Out.Finish >= 0.f && Out.Finish <= 1.f && Out.OutputAmount >= 0.f, Name + ": a finish from 0 to 1, and never less than nothing made");
			for (int Input = 0; Input < CraftSim::MaxInputs; ++Input)
			{
				const std::string& Item = Row.Inputs[Input];
				if (Item != "None" && Item != "LooseCash" && Item != "Buds" && !Has(Item))
				{
					Items[Item] -= static_cast<double>(CraftSim::InputNeeded(Row.Recipe, Input, OrderGrams));
				}
			}
			SkillSim::PracticeCraft(Skills, Tables.Skills, Name.c_str(), Out, Economy.Minute, Practices);
			CraftSim::FTrail Trail;
			CraftSim::LeaveTrail(Row.Recipe, Out, Trail);
			if (Out.ByproductAmount > 0.f)
			{
				CraftSim::PutInBin(Tables.Crafts.HeatIfBinned(Row.Byproduct), Out.ByproductAmount, Trail);
			}
			CraftSim::ApplyHeat(Heat, Tables.Heat, Trail);
			Remember(Out.Finish);
			return true;
		}

		// One in-game hour of everything that runs by itself, ending at this minute.
		void RunHour(FMinute Minute)
		{
			const int Hour = static_cast<int>(Minute / EconomySim::MinutesPerHour % 24);
			bool bLampOn = Hour >= 6 && Hour < (Pots[0].bPlanted && Pots[0].Plant.Stage >= PlantSim::EStage::Vegetative ? 18 : 24);
			if (Has("Timer_Outlet"))
			{
				bLampOn = GearSim::OutletOn(Gear.at("Timer_Outlet"), Wear("Timer_Outlet"), bLampOn);
			}
			for (auto& [Item, Piece] : Gear)
			{
				const GearSim::FWear Row = Wear(Item);
				if (Row.WearsBy == GearSim::EWearsBy::Days)
				{
					GearSim::Run(Piece, Row, 1.f, bLampOn);
				}
				const float Share = GearSim::EffectShare(Piece, Row);
				Expect(Piece.Condition >= 0.f && Piece.Condition <= 1.f && Share >= 0.f && Share <= 1.f, Item + " is between worn out and new");
			}

			PlantSim::FRoomGear Running;
			Running.LampWatts = 100.f;
			Running.bLampOn = bLampOn;
			Running.bDoorOpen = bDoorOpen;
			Running.Airflow = ShareOf("Fan_Clip");
			Running.CoolingWatts = 150.f * ShareOf("Exhaust_FilterKit");
			float Smell = GrowPlants(Running, Minute);
			for (FTray& Tray : Trays)
			{
				const float DryBefore = Tray.Batch.DryGrams;
				const float MoldBefore = Tray.Batch.MoldDays;
				PlantSim::AdvanceBatchInRoom(Tray.Batch, Room.Air, Tables.PlantRules, Tables.RoomRules, 1.f);
				Expect(Tray.Batch.DryGrams == DryBefore, "drying takes water out of buds and nothing else");
				Expect(Tray.Batch.MoldDays >= MoldBefore, "mold never goes away by itself");
				const PlantSim::FQuality Quality = PlantSim::GradeBatch(Tray.Batch, Tables.PlantRules);
				Expect(Quality.Overall >= 0.f && Quality.Overall <= 100.f && Quality.Safety >= 0.f && Quality.Safety <= 100.f, "a report card is 0 to 100");
				Smell += PlantSim::SmellOf(Tray.Batch, Tables.PlantRules);
				Remember(Quality.Overall);
			}

			const float Barriers[2] = { 80.f * ShareOf("Exhaust_FilterKit"), 60.f * ShareOf("Exhaust_FanBox") };
			HeatSim::FHourConditions Now;
			Now.SmellInHallway = HeatSim::SmellReachingHallway(Smell, Barriers, 2);
			Now.LightLeak = bLampOn ? 0.3f : 0.f;
			Now.bFoilInWindow = Has("Window_Foil");
			const auto Report = HeatSim::AdvanceGameHour(Heat, Tables.Heat, Now);
			if (Report.bInspectionNow)
			{
				HeatSim::ResolveInspection(Heat, Tables.Heat, Dice.OneIn(5), Smell);
			}
			if (Report.Response == HeatSim::EResponse::PatrolSlowsDown)
			{
				NerveSim::Feel(Nerve, Tables.Nerve, "Heat.Patrol.Slowed", Economy.Minute);
			}
			if (Report.Response == HeatSim::EResponse::PoliceKnock)
			{
				NerveSim::Feel(Nerve, Tables.Nerve, "Heat.Knock.Police", Economy.Minute);
				HeatSim::ResolveKnock(Heat, Tables.Heat, Dice.OneIn(2), false);
			}
			Remember(Report.Heat);
			if (Hour == 2)
			{
				NerveSim::Sleep(Nerve, Tables.Nerve, Economy.Minute, Economy.Minute + 5 * EconomySim::MinutesPerHour); // a short night, every night
			}
			Remember(NerveSim::NerveAt(Nerve, Tables.Nerve, Economy.Minute));
		}

		// The closet's hour. Returns how much the plants smell.
		float GrowPlants(const PlantSim::FRoomGear& Running, FMinute Minute)
		{
			for (int Index = 0; Index < PotCount; ++Index)
			{
				FPot& Pot = Pots[static_cast<size_t>(Index)];
				const FPot& Other = Pots[static_cast<size_t>(PotCount - 1 - Index)];
				if (!Pot.bPlanted)
				{
					continue;
				}
				PlantSim::RestMother(Pot.Genes, Tables.GeneRules, Tables.PlantRules.BiologySpeed);
				if (Other.bPlanted && PlantSim::Pollinate(Pot.Genes, Pot.Plant, Other.Genes, Other.Plant, Tables.GeneRules))
				{
					Pot.Strain = PlantSim::Express(Pot.Genes, Tables.GeneRules);
					PlantSim::PollenLanded(Seeds, Pot.Line, PlantSim::BredOf(Other.Line, Other.StrainRow));
					++Did["seeded a plant"];
				}
			}
			PlantSim::FRoomPot InRoom[PotCount];
			FPot* Growing[PotCount] = {};
			FPot Before[PotCount];
			int Count = 0;
			for (FPot& Pot : Pots)
			{
				if (!Pot.bPlanted)
				{
					continue;
				}
				Growing[Count] = &Pot;
				Before[Count] = Pot;
				InRoom[Count].Plant = &Pot.Plant;
				InRoom[Count].Troubles = &Pot.Troubles;
				InRoom[Count].Strain = &Pot.Strain;
				InRoom[Count].Light = PlantSim::LightAtCanopy({ 0.65f, 40.f, 25.f }, Running.bLampOn,
					Pot.LampHeightCm - PlantSim::HeightCm(Pot.Plant, Pot.Strain, Tables.PlantRules));
				++Count;
			}
			PlantSim::AdvanceGrowRoom(Room, InRoom, Count, Running, Tables.PlantRules, Tables.RoomRules, Tables.Troubles);
			const float Humidity = PlantSim::Humidity(Room.Air);
			Expect(Humidity >= 0.f && Humidity <= 1.0001f, "the closet's air holds from none to all the water it can");

			float Smell = 0.f;
			for (int Index = 0; Index < Count; ++Index)
			{
				FPot& Pot = *Growing[Index];
				const PlantSim::FPlant& Plant = Pot.Plant;
				SkillSim::PracticePlantHour(Skills, Tables.Skills, Before[Index].Plant, Plant, InRoom[Index].Events, Tables.PlantRules, Minute,
					Practices, Before[Index].Troubles, Pot.Troubles);
				Expect(Plant.Water >= 0.f && Plant.Water <= 1.0001f && Plant.Health >= 0.f && Plant.Health <= 1.f && Plant.Stress >= 0.f
					&& Plant.Stress <= 1.f && Plant.Feed >= 0.f && Plant.BudGrams >= 0.f, "a plant's numbers are ones a plant can have");
				const PlantSim::FLook Look = PlantSim::LookOf(Plant, Pot.Strain, Tables.PlantRules);
				Expect(Look.BudFill < 1.6f && Look.BudFill < Pot.LastBudFill + 0.12f, "buds fill out, and never jump");
				Expect(!PlantSim::IsMale(Pot.Genes) || Plant.BudGrams == 0.f, "a male grows no buds");
				Pot.LastBudFill = Look.BudFill;
				Smell += PlantSim::SmellOf(Plant, Pot.Strain, Tables.PlantRules);
				Remember(Plant.BudGrams);
				Remember(Plant.Water);
			}
			return Smell;
		}

		void Sell(FMinute Until)
		{
			EconomySim::AdvanceTo(Economy, Tables.Selling, Until, Events);
			CashSim::OpenToPay(JarBricks, Economy.Cash);
			HearEvents();
		}

		void PassTime()
		{
			constexpr FMinute Waits[] = { 1, 5, 10, 10, 20, 30, 60, 120 };
			const FMinute Until = Economy.Minute + Waits[Dice.Below(8)];
			while (Economy.Minute < Until && !Economy.bEvicted)
			{
				const FMinute NextHour = (Economy.Minute / EconomySim::MinutesPerHour + 1) * EconomySim::MinutesPerHour;
				const FMinute Next = std::min(Until, NextHour);
				// The clock's promise (Saving.md): on the hour, heat and the plants go before the customers.
				if (Next == NextHour)
				{
					Sell(Next - 1);
					RunHour(Next);
				}
				Sell(Next);
				Expect(Heat.Minute == Economy.Minute / EconomySim::MinutesPerHour * EconomySim::MinutesPerHour, "the heat's clock and the jar's agree");
			}
			SkillSim::AdvanceTo(Skills, Tables.Skills, Economy.Minute);
		}

		void AnswerCustomers()
		{
			const std::vector<EconomySim::FOrder> Orders = Economy.Orders;
			for (const EconomySim::FOrder& Order : Orders)
			{
				if (Order.Status == EconomySim::EOrderStatus::Texted)
				{
					EconomySim::AnswerOrder(Economy, Tables.Selling, Order.Id, !Dice.OneIn(10), Events);
				}
				else if (Order.Status == EconomySim::EOrderStatus::AtDoor)
				{
					const int Offered = Dice.Below(5);
					const int Sold = PreRollSim::SellAtDoor(Economy, Tables.Selling, Order.Id, PreRolls, Offered, Tables.PreRolls, Events);
					Expect(Sold >= 0 && Sold <= Offered, "nobody takes more pre-rolls than they're offered");
					Sell(Order);
				}
			}
		}

		// Offers the bag nearest to what they asked for, sealed on the spot if there is something to seal.
		void Sell(const EconomySim::FOrder& Order)
		{
			const float Wanted = Tables.Selling.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
			for (FTray& Tray : Trays)
			{
				if (PlantSim::WeightGrams(Tray.Batch) > Wanted)
				{
					Seal(Tray, Wanted);
					break;
				}
			}
			if (Tables.Rivals.Rules.bEnabled && !Dice.OneIn(8))
			{
				// A crew cares about a seller who sells, and playing at random hardly does. This bag comes out of nowhere.
				EconomySim::FBag Bag;
				Bag.Grams = Wanted;
				Bag.Grade = static_cast<PlantSim::EGrade>(2 + Dice.Below(3));
				if (EconomySim::OfferBag(Economy, Tables.Selling, Order.Id, Bag, Events) == EconomySim::EOfferResult::Haggling)
				{
					EconomySim::AnswerHaggle(Economy, Tables.Selling, Order.Id, EconomySim::EHaggleAnswer::Hold, Events);
				}
				++Did["offered a bag from nowhere"];
				return;
			}
			if (Bags.empty())
			{
				return;
			}
			const auto Miss = [Wanted](const FSealed& Sealed) { return std::fabs(Sealed.Bag.TrueGrams - Wanted); };
			const auto Best = std::min_element(Bags.begin(), Bags.end(), [&Miss](const FSealed& A, const FSealed& B) { return Miss(A) < Miss(B); });
			const EconomySim::FCharm Charm = SkillSim::CharmFor(Skills, Tables.Skills);
			const FCents Before = Economy.Cash;
			EconomySim::EOfferResult Result = EconomySim::OfferBag(Economy, Tables.Selling, Order.Id, EconomySim::BagForSale(Best->Bag), Events, Charm);
			if (Result == EconomySim::EOfferResult::Haggling)
			{
				Result = EconomySim::AnswerHaggle(Economy, Tables.Selling, Order.Id,
					Dice.OneIn(2) ? EconomySim::EHaggleAnswer::Hold : EconomySim::EHaggleAnswer::MeetInMiddle, Events, Charm);
			}
			if (Result == EconomySim::EOfferResult::Sold)
			{
				Expect(Best->Bag.Quality.bReadyToSell, "nobody is sold wet buds");
				DryGramsGone += Best->DryGrams;
				Bags.erase(Best);
			}
			else
			{
				Expect(Economy.Cash == Before, "no sale, no money");
			}
		}

		void Plant()
		{
			FPot& Pot = Pots[static_cast<size_t>(Dice.Below(PotCount))];
			if (Pot.bPlanted)
			{
				return;
			}
			constexpr const char* Strains[] = { "ShortNotice", "RentParty", "QuietNeighbor", "Bagseed" };
			Pot = FPot{};
			Pot.StrainRow = Strains[Tables.Version < 4 ? 0 : Dice.Below(4)];
			Pot.Genes = PlantSim::SeedFromStrain(Tables.Genetics.Line(Pot.StrainRow), Tables.GeneRules, Dice.Next());
			if (!Cuttings.empty() && Dice.OneIn(2))
			{
				Pot.StrainRow = Cuttings.back().StrainRow;
				Pot.Genes = Cuttings.back().Genes;
				Pot.Line.Own = Cuttings.back().Bred;
				Cuttings.pop_back();
				++Did["planted a cutting"];
			}
			else if (!Seeds.Envelopes.empty() && Dice.OneIn(2))
			{
				const PlantSim::FEnvelope Envelope = Seeds.Envelopes[static_cast<size_t>(Dice.Below(static_cast<int>(Seeds.Envelopes.size())))];
				PlantSim::FSownSeed Seed;
				Expect(PlantSim::TakeSeed(Seeds, Envelope.Lot, Tables.Genetics.Line(Envelope.StrainRow), Tables.GeneRules, SeedShelf, SeedRun, Seed), "every envelope on the shelf has a seed in it");
				Pot.StrainRow = Seed.StrainRow;
				Pot.Line = Seed.Line;
				Pot.Genes = Seed.Genes;
				++Did["planted their own seed"];
			}
			Pot.Strain = PlantSim::Express(Pot.Genes, Tables.GeneRules);
			Pot.Plant = PlantSim::NewPlant(Tables.PlantRules);
			Pot.Troubles = PlantSim::NewTroubles(Tables.RoomRules);
			Pot.bPlanted = true;
		}

		void LookAfterPlants()
		{
			for (FPot& Pot : Pots)
			{
				if (!Pot.bPlanted)
				{
					continue;
				}
				if (Pot.Plant.Water < 0.4f || Dice.OneIn(10))
				{
					PlantSim::WaterPot(Pot.Plant, Pot.Troubles, Tables.PlantRules, Tables.RoomRules, 0.8f, Dice.OneIn(2) ? 0.f : 30.f);
				}
				if (Pot.Plant.Feed < 0.35f || Dice.OneIn(20))
				{
					PlantSim::FeedPot(Pot.Plant, Pot.Troubles, Tables.RoomRules, 0.25f);
				}
				Pot.LampHeightCm = PlantSim::HeightCm(Pot.Plant, Pot.Strain, Tables.PlantRules) + 40.f;
				if (PlantSim::CanTakeClone(Pot.Genes, Pot.Plant, Tables.GeneRules) && Dice.OneIn(10))
				{
					Cuttings.push_back({ Pot.StrainRow, PlantSim::BredOf(Pot.Line, Pot.StrainRow), PlantSim::TakeClone(Pot.Genes, Tables.GeneRules) });
				}
			}
			auto Remedy = Tables.Rooms.Remedies.begin();
			std::advance(Remedy, Dice.Below(static_cast<int>(Tables.Rooms.Remedies.size())));
			FPot& Treated = Pots[static_cast<size_t>(Dice.Below(PotCount))];
			if (Remedy->second.Version <= Tables.Version && Treated.bPlanted && Dice.OneIn(4))
			{
				PlantSim::UseRemedy(Remedy->second, Room, &Treated.Plant, &Treated.Troubles, Tables.RoomRules, Tables.Troubles);
			}
			bDoorOpen = Dice.OneIn(10) ? !bDoorOpen : bDoorOpen;
		}

		void CutPlants()
		{
			for (FPot& Pot : Pots)
			{
				const bool bThrowOut = Pot.Plant.Stage == PlantSim::EStage::Dead
					|| (PlantSim::ShowsPollenSacs(Pot.Genes, Pot.Plant) && PlantSim::IsMale(Pot.Genes) && Pot.Plant.FlowerProgress > 0.6f);
				if (!Pot.bPlanted || (!bThrowOut && Pot.Plant.Stage < PlantSim::EStage::Ripe))
				{
					continue;
				}
				CraftSim::FCraftResult Trim;
				const bool bTrimmed = !bThrowOut && Craft("Trim_Hand", Trim);
				GearSim::Use(Gear.at("TrimKit"), Wear("TrimKit"));
				FTray Tray;
				if (!bThrowOut && PlantSim::HarvestFromRoom(Pot.Plant, Pot.Troubles, Pot.Strain, Tables.PlantRules, Tables.RoomRules, Tables.Troubles,
					bTrimmed ? Trim.Finish : 0.5f, Tray.Batch))
				{
					Expect(Tray.Batch.DryGrams <= Pot.Plant.BudGrams + 0.0001f, "a harvest is no more than what grew");
					if (Tables.PreRolls.bEnabled && Dice.OneIn(3))
					{
						// The buds of a plant nobody looked after. Playing at random hardly ever makes Shake, and pre-rolls need it.
						Tray.Batch.Care = Tray.Batch.TrimQuality = Tray.Batch.AromaPotential = Tray.Batch.Consistency = 0.f;
						Tray.Batch.PotencyPercent *= 0.2f;
					}
					DryGramsGrown += static_cast<double>(Tray.Batch.DryGrams);
					Tray.ProductKey = PlantSim::ProductOf(Seeds, Pot.Line);
					Did["harvested a cross"] += Tray.ProductKey.empty() ? 0 : 1;
					Did["kept seeds"] += PlantSim::KeepSeeds(Seeds, Pot.Line, Pot.StrainRow, Pot.Genes, Pot.Plant, Tables.GeneRules, SeedShelf) > 0 ? 1 : 0;
					while (PlantSim::EnvelopesOver(Seeds, SeedShelf) > 0)
					{
						PlantSim::TipOut(Seeds, Seeds.Envelopes[static_cast<size_t>(Dice.Below(static_cast<int>(Seeds.Envelopes.size())))].Lot);
					}
					Trays.push_back(Tray);
					++Did["harvested"];
				}
				Pot.bPlanted = false;
			}
		}

		void HandleTray()
		{
			if (Trays.empty())
			{
				return;
			}
			FTray& Tray = Trays[static_cast<size_t>(Dice.Below(static_cast<int>(Trays.size())))];
			if (Tray.Batch.DryProgress >= 1.f || Dice.OneIn(20))
			{
				PlantSim::MoveToJar(Tray.Batch, Tables.PlantRules);
			}
			PlantSim::Burp(Tray.Batch, Tables.PlantRules);
			if (Dice.OneIn(4))
			{
				const float Before = PlantSim::WeightGrams(Tray.Batch);
				const float DryBefore = Tray.Batch.DryGrams;
				const float Thrown = PlantSim::PickOver(Tray.Batch, Tables.RoomRules);
				Expect(std::fabs(Before - PlantSim::WeightGrams(Tray.Batch) - Thrown) < 0.002f, "picked over, a batch loses what is thrown away");
				DryGramsGone += static_cast<double>(DryBefore) - static_cast<double>(Tray.Batch.DryGrams);
			}
			RollPreRolls(Tray);
			Seal(Tray, Tables.Selling.PackageSizes[static_cast<size_t>(Dice.Below(static_cast<int>(Tables.Selling.PackageSizes.size())))].Grams);
		}

		void RollPreRolls(FTray& Tray)
		{
			CraftSim::FCraftResult Work;
			if (Tray.Pan.TrueGrams > 0.f || PreRollSim::CanRoll(Tables.PreRolls, Tray.Batch, Tables.PlantRules) != PreRollSim::EResult::Done
				|| !Craft("Roll_PreRolls", Work, Tables.PreRolls.ShakeGrams))
			{
				return;
			}
			const float Before = PlantSim::WeightGrams(Tray.Batch);
			const float DryBefore = Tray.Batch.DryGrams;
			const int CountBefore = PreRolls.Count;
			const bool bRolled = PreRollSim::Roll(PreRolls, Tables.PreRolls, Tray.Batch, Tables.PlantRules, Work) == PreRollSim::EResult::Done;
			const float Used = Before - PlantSim::WeightGrams(Tray.Batch);
			Expect(std::fabs(Used - (bRolled ? Tables.PreRolls.ShakeGrams : 0.f)) < 0.002f && (PreRolls.Count > CountBefore) == bRolled,
				"what is rolled comes out of the tray, and nothing is rolled from nothing");
			DryGramsGone += static_cast<double>(DryBefore) - static_cast<double>(Tray.Batch.DryGrams);
			PreRollsMade += PreRolls.Count - CountBefore;
			Did["rolled pre-rolls"] += bRolled ? 1 : 0;
		}

		// What pressing seal would do right now, without a look at the scale first, as when a friend's
		// hand was in the tray that very moment. Tried on copies, so the game itself goes on by the
		// rule. The model has to refuse a reading that has gone, take nothing, drop the pan to what is
		// left, and seal that at the next press.
		void PressSealWithoutLooking(const FTray& Tray, float Wanted, float Drift)
		{
			PlantSim::FBatch Batch = Tray.Batch;
			CraftSim::FPan Pan = Tray.Pan;
			const float Left = PlantSim::WeightGrams(Batch);
			if (!(Pan.TrueGrams > Left) || !PlantSim::GradeBatch(Batch, Tables.PlantRules).bReadyToSell)
			{
				return;
			}
			const CraftSim::FStep& Weigh = Tables.Crafts.Recipe("Bag_Zip").Steps[0];
			const float Shown = CraftSim::ScaleReading(Pan.TrueGrams, DisplayStep, Drift);
			CraftSim::FBag Bag;
			if (CraftSim::SealBag(Pan, Batch, Tables.PlantRules, Weigh, Wanted, DisplayStep, 20.f, Bag, Drift))
			{
				// The tray was short by less than this scale can show.
				Expect(std::fabs(Bag.ShownGrams - Shown) <= DisplayStep + 0.001f, "a bag sealed without a look still reads what the scale showed");
				return;
			}
			++Did["pressed seal on a reading that had gone"];
			Expect(PlantSim::WeightGrams(Batch) == Left, "a refused seal takes nothing out of the tray");
			Expect(Pan.TrueGrams == Left, "and drops the pan to what is left of the tray");
			Expect(!(Left > 0.f) || CraftSim::ScaleReading(Pan.TrueGrams, DisplayStep, Drift) < Shown,
				"a seal is refused over the pan only when the scale then shows less than it did");
			if (Left > 0.f)
			{
				Expect(CraftSim::SealBag(Pan, Batch, Tables.PlantRules, Weigh, Wanted, DisplayStep, 20.f, Bag, Drift), "the next press seals what is left");
				Expect(Bag.TrueGrams == Left && PlantSim::WeightGrams(Batch) == 0.f && Pan.TrueGrams == 0.f, "all of it, and no more");
			}
		}

		void Seal(FTray& Tray, float Wanted)
		{
			const GearSim::FWear ScaleRow = Wear("Scale_Pocket");
			GearSim::FGear& Scale = Gear.at("Scale_Pocket");
			GearSim::UseOn(Scale, ScaleRow, static_cast<int>(Economy.Minute / EconomySim::MinutesPerDay) + 1);
			const float Drift = GearSim::ScaleDrift(Scale, ScaleRow);
			// Buds can sit on the pan for days while the tray dries, is burped and is picked over. The
			// scale is read after the pan has settled to what is left of the tray, as the game shows it.
			PressSealWithoutLooking(Tray, Wanted, Drift);
			Did["found less on the scale than was left on it"] += CraftSim::SettlePan(Tray.Pan, Tray.Batch) > 0.f ? 1 : 0;
			for (int Grab = 0; Grab < 60 && CraftSim::ScaleReading(Tray.Pan.TrueGrams, DisplayStep, Drift) < Wanted; ++Grab)
			{
				const bool bClose = Tray.Pan.TrueGrams > Wanted - 1.f;
				CraftSim::AddToPan(Tray.Pan, Tray.Batch, Tables.CraftRules, bClose ? CraftSim::EGrab::Crumb : CraftSim::EGrab::Pinch, HandDice);
			}
			const bool bReady = PlantSim::GradeBatch(Tray.Batch, Tables.PlantRules).bReadyToSell;
			CraftSim::FCraftResult Work;
			if (!(Tray.Pan.TrueGrams > 0.f) || (bReady && !Craft("Bag_Zip", Work, Tray.Pan.TrueGrams)))
			{
				return;
			}
			const float Before = PlantSim::WeightGrams(Tray.Batch);
			const float DryBefore = Tray.Batch.DryGrams;
			const float Shown = CraftSim::ScaleReading(Tray.Pan.TrueGrams, DisplayStep, Drift);
			FSealed Sealed;
			const bool bSealed = CraftSim::SealBag(Tray.Pan, Tray.Batch, Tables.PlantRules, Tables.Crafts.Recipe("Bag_Zip").Steps[0], Wanted, DisplayStep,
				20.f, Sealed.Bag, Drift);
			Expect(bSealed == bReady, "dry buds can be bagged and wet ones can't");
			if (!bSealed)
			{
				return;
			}
			// Taking the buds out of the tray rounds, so the bag can read one step of the scale off.
			Expect(std::fabs(Sealed.Bag.ShownGrams - Shown) <= DisplayStep + 0.001f, "a bag reads what the scale showed when seal was pressed");
			Expect(std::fabs(Before - PlantSim::WeightGrams(Tray.Batch) - Sealed.Bag.TrueGrams) < 0.002f, "what goes into a bag comes out of the tray");
			Sealed.DryGrams = static_cast<double>(DryBefore) - static_cast<double>(Tray.Batch.DryGrams);
			Bags.push_back(Sealed);
			Did["bagged on a scale that had drifted"] += Drift > 0.f ? 1 : 0;
		}

		void UseStash()
		{
			CraftSim::FCraftResult Work;
			if (!Stash.bBuilt && Craft("Build_FloorStash", Work))
			{
				StashSim::Build(Stash, Tables.Stash, Work, Economy.Minute);
			}
			else if (StashSim::FreshLook(Stash, Tables.Stash, Economy.Minute) > 0.f && Dice.OneIn(4))
			{
				Items["Stash_Floorboard"] = 1.0; // the same stash goes in and comes back
				const float Before = StashSim::SpotOf(Stash, Tables.Stash, Economy.Minute).Concealment;
				if (Craft("Age_FloorStash", Work) && StashSim::Age(Stash, Tables.Stash, Work, Economy.Minute) == StashSim::EResult::Done)
				{
					Expect(StashSim::SpotOf(Stash, Tables.Stash, Economy.Minute).Concealment >= Before, "taking the new look off never makes a stash easier to find");
					++Did["took the new look off the stash"];
				}
			}
			int Id = 0;
			if (!Bags.empty() && Dice.OneIn(3) && StashSim::PutBag(Stash, Tables.Stash, Bags.back().Bag, Id) == StashSim::EResult::Done)
			{
				HiddenDryGrams[Id] = Bags.back().DryGrams;
				Bags.pop_back();
				++Did["hid a bag"];
			}
			else if (!Stash.Bags.empty() && Dice.OneIn(2))
			{
				Id = Stash.Bags[static_cast<size_t>(Dice.Below(static_cast<int>(Stash.Bags.size())))].Id;
				FSealed Sealed;
				Expect(StashSim::TakeBag(Stash, Tables.Stash, Id, Sealed.Bag) == StashSim::EResult::Done, "a bag in the stash can be taken out");
				Sealed.DryGrams = HiddenDryGrams[Id];
				HiddenDryGrams.erase(Id);
				Bags.push_back(Sealed);
			}
			const FCents Amount = Dollars(Dice.Below(600));
			const bool bMoved = (Dice.OneIn(2) ? StashSim::PutCash(Stash, Tables.Stash, Economy.Cash, Amount)
				: StashSim::TakeCash(Stash, Tables.Stash, Economy.Cash, Amount)) == StashSim::EResult::Done;
			CashSim::OpenToPay(JarBricks, Economy.Cash);
			Did["moved cash"] += bMoved ? 1 : 0;
			if (Dice.OneIn(60))
			{
				// Police, or anyone else who goes through the room.
				const auto Found = StashSim::Search(Stash, Tables.Stash, Economy.Minute, HandDice);
				NerveSim::Feel(Nerve, Tables.Nerve, "Heat.Knock.Police", Economy.Minute);
				if (Found.bFound)
				{
					CashOut += Found.Cash;
					for (const auto& [Hidden, DryGrams] : HiddenDryGrams)
					{
						DryGramsGone += DryGrams;
					}
					HiddenDryGrams.clear();
					Expect(Stash.Cash == 0 && Stash.Bags.empty() && Stash.Bricks.empty(), "a stash that was found is empty");
					++Did["lost the stash"];
				}
			}
		}

		void BandCash()
		{
			CraftSim::FCraftResult Work;
			if (Craft("Band_Cash", Work))
			{
				Expect(CashSim::Band(JarBricks, Tables.Cash, Economy.Cash, Work) == CashSim::EResult::Done, "cash that can be banded is banded");
				++Did["banded a brick"];
			}
			if (Dice.OneIn(2))
			{
				const size_t Bricks = JarBricks.size() + Stash.Bricks.size();
				const bool bMoved = (Dice.OneIn(2) ? StashSim::PutBrick(Stash, Tables.Stash, Economy.Cash, JarBricks)
					: StashSim::TakeBrick(Stash, Tables.Stash, Economy.Cash, JarBricks)) == StashSim::EResult::Done;
				Expect(JarBricks.size() + Stash.Bricks.size() == Bricks, "a brick is in the jar or in the stash");
				Did["moved a brick"] += bMoved ? 1 : 0;
			}
		}

		void ShopAndRepair()
		{
			constexpr const char* Shelf[] = { "Fan_Clip", "Exhaust_FilterKit", "Timer_Outlet" };
			const char* const Wanted = Shelf[Dice.Below(3)];
			if (!Has(Wanted) && Spend(40))
			{
				Gear[Wanted] = GearSim::NewGear(Wear(Wanted), GearDice);
			}
			constexpr const char* Supplies[] = { "Baggie", "SparePart", "RubberBand", "FilterPad", "FoilSheet", "SmallBox", "Groceries", "RollingPaper" };
			if (Spend(5))
			{
				Items[Supplies[Dice.Below(8)]] += 20;
			}
			constexpr const char* Repairs[][2] = { { "Repair_ClipFan", "Fan_Clip" }, { "Repair_Exhaust", "Exhaust_FilterKit" }, { "Repair_Timer", "Timer_Outlet" },
				{ "Clean_TrimKit", "TrimKit" }, { "Repair_FanBox", "Exhaust_FanBox" }, { "Calibrate_Scale", "Scale_Pocket" } };
			const auto& Repair = Repairs[Dice.Below(6)];
			CraftSim::FCraftResult Work;
			if (Has(Repair[1]) && GearSim::CanRepair(Gear.at(Repair[1]), Wear(Repair[1])) && Craft(Repair[0], Work))
			{
				const float Before = Gear.at(Repair[1]).Condition;
				Did["repaired something"] += GearSim::Repair(Gear.at(Repair[1]), Wear(Repair[1]), Work) ? 1 : 0;
				Expect(Gear.at(Repair[1]).Condition >= Before, std::string(Repair[0]) + " never makes it worse");
			}
			constexpr const char* Builds[][2] = { { "Build_FanBox", "Exhaust_FanBox" }, { "Build_WindowFoil", "Window_Foil" } };
			const auto& Build = Builds[Dice.Below(2)];
			GearSim::FGear Made;
			if (Craft(Build[0], Work) && GearSim::Build(Made, Wear(Build[1]), Work, GearDice))
			{
				Gear[Build[1]] = Made;
				++Did["built gear"];
			}
			Craft("Cook_Noodles", Work);
		}

		void LearnSomething()
		{
			for (const auto& Lesson : Tables.Lessons)
			{
				if (Dice.OneIn(10))
				{
					CraftSim::LearnFromEvent(Known, Tables.Lessons, Lesson.Event.c_str(), Economy.Minute);
				}
			}
		}

		void Act()
		{
			switch (Dice.Below(14))
			{
			case 0:
			case 1:
			case 2:
			case 3:
				PassTime();
				break;
			case 4:
			case 5:
			case 6:
				Plant();
				break;
			case 7:
				LookAfterPlants();
				break;
			case 8:
				CutPlants();
				break;
			case 9:
				HandleTray();
				break;
			case 10:
				UseStash();
				break;
			case 11:
				BandCash();
				break;
			case 12:
				ShopAndRepair();
				break;
			default:
				DealWithRivals();
				LearnSomething();
				EconomySim::SetPricePerGram(Economy, Tables.Selling, 700 + Dice.Below(300));
				break;
			}
		}

		// What has to hold after everything anyone does.
		void Check(int Turn)
		{
			const std::string When = " (turn " + std::to_string(Turn) + ")";
			Expect(Economy.Cash >= 0 && Stash.Cash >= 0, "no pile of cash is below zero" + When);
			Expect(Economy.Cash + Stash.Cash == StartCash + CashIn - CashOut, "every cent came from somewhere and went somewhere" + When);
			Expect(CashSim::BandedCash(JarBricks) <= Economy.Cash && CashSim::BandedCash(Stash.Bricks) <= Stash.Cash, "bricks are made of cash that is there" + When);

			double DryGrams = DryGramsGone;
			for (const FTray& Tray : Trays)
			{
				DryGrams += static_cast<double>(Tray.Batch.DryGrams);
			}
			for (const FSealed& Sealed : Bags)
			{
				DryGrams += Sealed.DryGrams;
			}
			for (const auto& [Id, Hidden] : HiddenDryGrams)
			{
				DryGrams += Hidden;
			}
			Expect(std::fabs(DryGrams - DryGramsGrown) < 0.01 + 0.00001 * DryGramsGrown, "every gram grew on a plant and is still somewhere" + When);

			std::set<int> Ids;
			for (const auto& Hidden : Stash.Bags)
			{
				Ids.insert(Hidden.Id);
			}
			Expect(Ids.size() == Stash.Bags.size() && Ids.size() == HiddenDryGrams.size(), "every bag in the stash has a number of its own" + When);
			if (Stash.bBuilt)
			{
				Expect(StashSim::UsedLiters(Stash, Tables.Stash) <= StashSim::SpotOf(Stash, Tables.Stash, Economy.Minute).SizeLiters + 0.001f, "the stash holds what it can hold" + When);
			}
			Expect(PreRolls.Count >= 0 && PreRolls.Count == PreRollsMade - PreRollsSold && PreRolls.Safety >= 0.f && PreRolls.Safety <= 100.f,
				"every pre-roll was rolled, and is sold or still in the pile" + When);
			const float Rattled = NerveSim::NerveAt(Nerve, Tables.Nerve, Economy.Minute);
			const float Steadiness = NerveSim::SteadinessAt(Nerve, Tables.Nerve, Economy.Minute);
			Expect(Rattled >= 0.f && Rattled <= NerveSim::MaxNerve && Steadiness > 0.f && Steadiness <= 1.f, "Nerve is 0 to 100, and hands never stop working or get better than steady" + When);
			if (Tables.Rivals.Rules.bEnabled)
			{
				Expect(Rivals.Minute == Economy.Minute && Rivals.Cash >= 0 && Rivals.Grudge >= 0.f && Rivals.Grudge <= 100.f && Rivals.Respect >= 0.f && Rivals.Respect <= 100.f
					&& Rivals.Reliability >= 0.f && Rivals.Reliability <= 1.f && Rivals.Price > 0.f, "the crew keeps time with the jar, and its numbers are ones it can have" + When);
				for (const RivalSim::FBlock& Block : Rivals.Blocks)
				{
					Expect(Block.Yours >= 0.f && Block.Theirs >= 0.f && Block.Yours + Block.Theirs <= 1.0001f, "nobody on a block is counted twice" + When);
				}
				for (std::size_t Index = 0; Index < Economy.Regulars.size(); ++Index)
				{
					const RivalSim::FTie* const Tie = RivalSim::FindTie(Rivals, static_cast<int>(Index));
					Expect(Economy.Regulars[Index].bElsewhere == (Tie != nullptr && Tie->bAway), "the regulars and the crew agree about who " + Tables.Selling.Customers[Index].Name + " buys from" + When);
				}
			}
			for (const EconomySim::FOrder& Order : Economy.Orders)
			{
				const PhoneSim::FCard* const Card = PhoneSim::FindCard(Phone, Order.Id);
				Expect((Card != nullptr && Card->Ended == PhoneSim::EEnding::Open) == (Order.Status != EconomySim::EOrderStatus::Planned), "an order is on the phone from its text to its end" + When);
			}
			for (const PhoneSim::FCard& Card : Phone.Cards)
			{
				Expect(Card.Ended != PhoneSim::EEnding::Open || EconomySim::FindOrder(Economy, Card.Order) != nullptr, "no card stays open for an order that is gone" + When);
			}
			for (const auto& [Item, Count] : Items)
			{
				Expect(Count >= 0.0, "never fewer than no " + Item + When);
			}
		}

		// The whole game in one save file, opened again as the game does when it starts.
		SaveSim::FSections Save()
		{
			using namespace SaveSim;
			SimTest::FMemoryStorage Disk;
			FSaveStore Store(Disk, "Run");
			Store.Load();
			const FEconomySave Selling = WriteEconomy(Economy, Tables.Selling);
			bool bWritten = Store.Apply(EconomyChanges(Selling));
			const auto Put = [&Store, &bWritten](std::uint16_t Kind, const std::string& Key, const FSection& Section) { bWritten = Store.Put(Kind, Key, Section) && bWritten; };
			Put(Section::Phone, "", WritePhone(Phone));
			Put(Section::Bricks, "", WriteBricks(JarBricks));
			Put(Section::PreRolls, "Drawer", WritePreRolls(PreRolls));
			if (!PlantSim::IsEmpty(Seeds))
			{
				Put(Section::CrossBook, "", WriteCrossBook(Seeds));
			}
			Put(Section::Heat, "Home", WriteHeat({ "Demo", Heat }, Tables.HeatLevels));
			Put(Section::Rivals, "", WriteRivals(Rivals, Tables.RivalNames));
			Put(Section::Stash, FloorStashSaveKey, WriteStash({ Stash, {} }));
			Put(Section::Player, "Player1", WritePlayer({ Skills, Known, Nerve, Notebook }, Tables.Skills));
			Put(Section::GrowRoom, DemoHomeSaveKey, WriteGrowRoom({ "Demo", Room }));
			FHomeGearSave Home;
			Home.Random = GearDice;
			for (const auto& [Item, Piece] : Gear)
			{
				Home.Pieces.push_back({ Item + "1", Item, Piece });
			}
			Put(Section::Gear, DemoHomeSaveKey, WriteHomeGear(Home));
			for (std::size_t Index = 0; Index < Pots.size(); ++Index)
			{
				const FPot& Pot = Pots[Index];
				FPlantSave One;
				One.bHasPlant = Pot.bPlanted;
				One.StrainRow = Pot.StrainRow;
				One.RulesRow = "Demo";
				One.Plant = Pot.Plant;
				One.Troubles = Pot.Troubles;
				One.Genes = Pot.Genes;
				One.Line = Pot.Line;
				Put(Section::Plant, "Pot" + std::to_string(Index), WritePlant(One));
			}
			for (std::size_t Index = 0; Index < Trays.size(); ++Index)
			{
				Put(Section::Batch, "Tray" + std::to_string(Index), WriteBatch({ true, "Demo", Trays[Index].Batch, Trays[Index].ProductKey }));
				Put(Section::Scale, "Pan" + std::to_string(Index), WriteScale({ Trays[Index].Pan, HandDice, Gear.at("Scale_Pocket") }));
			}
			FBagsSave Drawer;
			for (const FSealed& Sealed : Bags)
			{
				Drawer.Bags.push_back({ FirstProductSaveKey, "Baggies_100", Sealed.Bag });
			}
			Put(Section::Bags, "Drawer", WriteBags(Drawer));
			Expect(bWritten, "the whole game can be saved");
			++Did["closed the game"];
			return SimTest::Reopen(Disk);
		}

		// What starting the program again does to everything the save should bring back.
		void Forget()
		{
			Economy = EconomySim::FEconomy{};
			Phone = PhoneSim::FLog{};
			Heat = HeatSim::FHeat{};
			Rivals = RivalSim::NewRivals(Tables.Rivals, 1, 0);
			Stash = StashSim::FStash{};
			JarBricks.clear();
			PreRolls = PreRollSim::FPile{};
			Skills = SkillSim::FSkills{};
			Practices = SkillSim::FPractices{};
			Known = CraftSim::FKnownRecipes{};
			Nerve = NerveSim::FNerve{};
			Notebook = CraftSim::FNotebook{};
			Room = PlantSim::FGrowRoom{};
			Gear.clear();
			GearDice = CraftSim::FRandom{};
			for (FPot& Pot : Pots)
			{
				Pot.StrainRow.clear();
				Pot.Plant = PlantSim::FPlant{};
				Pot.Troubles = PlantSim::FPlantTroubles{};
				Pot.Genes = PlantSim::FPlantGenes{};
				Pot.Strain = PlantSim::FStrain{};
			}
			for (FTray& Tray : Trays)
			{
				Tray = FTray{};
			}
			for (FSealed& Sealed : Bags)
			{
				Sealed.Bag = CraftSim::FBag{};
			}
		}

		// Everything a save holds comes from it. The rest is the test's own: its dice and its counts,
		// what is in the player's hands (cuttings, and supplies used by the part), the door and the lamp.
		void Load(const SaveSim::FSections& Saved)
		{
			using namespace SaveSim;
			std::string Problem;
			const auto Find = [&Saved](std::uint16_t Kind, const std::string& Key) -> const FSection*
			{
				const auto Found = Saved.find(FSectionId{ Kind, Key });
				return Found != Saved.end() ? &Found->second : nullptr;
			};
			const auto Read = [this, &Find, &Problem](std::uint16_t Kind, const std::string& Key, auto&& How)
			{
				const FSection* const Found = Find(Kind, Key);
				Expect(Found != nullptr && How(*Found), "section " + std::to_string(Kind) + " \"" + Key + "\" loads: " + Problem);
			};

			EconomySim::FEvents Ignored;
			Economy = EconomySim::NewEconomy(Tables.Selling, 0, 1, Ignored); // for the shelf of prices and people
			std::vector<std::string> Notes;
			Expect(ReadEconomy(Find(Section::Money, ""), Find(Section::Orders, ""), Find(Section::Bills, ""), Find(Section::Regulars, ""), Tables.Selling, Economy, Notes, Problem)
				&& Notes.empty(), "selling loads: " + Problem);
			Read(Section::Phone, "", [&](const FSection& In)
			{
				const bool bRead = ReadPhone(In, Phone, Problem);
				PhoneSim::MatchOrders(Phone, Economy, Tables.Selling);
				return bRead;
			});
			Read(Section::Bricks, "", [&](const FSection& In) { return ReadBricks(In, JarBricks, Problem); });
			Read(Section::PreRolls, "Drawer", [&](const FSection& In) { return ReadPreRolls(In, PreRolls, Problem); });
			if (!PlantSim::IsEmpty(Seeds))
			{
				Read(Section::CrossBook, "", [&](const FSection& In) { return ReadCrossBook(In, Seeds, Problem); });
			}
			Read(Section::Heat, "Home", [&](const FSection& In)
			{
				FHeatSave Home;
				const bool bRead = ReadHeat(In, Tables.HeatLevels, Home, Problem);
				Heat = Home.Heat;
				return bRead;
			});
			Read(Section::Rivals, "", [&](const FSection& In)
			{
				const bool bRead = ReadRivals(In, Tables.RivalNames, Rivals, Problem);
				Expect(RivalSim::MatchRegulars(Economy, Tables.Selling, Rivals) == 0, "the regulars were saved buying where the crew says they do");
				RivalSim::AfterLoading(Rivals, Tables.Rivals);
				return bRead;
			});
			Read(Section::Stash, FloorStashSaveKey, [&](const FSection& In)
			{
				FStashSave Spot;
				const bool bRead = ReadStash(In, Spot, Problem);
				Stash = Spot.Stash;
				return bRead;
			});
			Read(Section::Player, "Player1", [&](const FSection& In)
			{
				FPlayerSave Player;
				const bool bRead = ReadPlayer(In, Tables.Skills, Player, Problem);
				Skills = Player.Skills;
				Known = Player.Recipes;
				Nerve = Player.Nerve;
				Notebook = Player.Notebook;
				return bRead;
			});
			Read(Section::GrowRoom, DemoHomeSaveKey, [&](const FSection& In)
			{
				FGrowRoomSave Closet;
				const bool bRead = ReadGrowRoom(In, Closet, Problem);
				Room = Closet.Room;
				return bRead;
			});
			Read(Section::Gear, DemoHomeSaveKey, [&](const FSection& In)
			{
				FHomeGearSave Home;
				const bool bRead = ReadHomeGear(In, Home, Problem);
				GearDice = Home.Random;
				for (const FGearPieceSave& Piece : Home.Pieces)
				{
					Gear[Piece.EquipmentRow] = Piece.Gear;
				}
				return bRead;
			});
			for (std::size_t Index = 0; Index < Pots.size(); ++Index)
			{
				Read(Section::Plant, "Pot" + std::to_string(Index), [&](const FSection& In)
				{
					FPlantSave One;
					const bool bRead = ReadPlant(In, One, Problem);
					FPot& Pot = Pots[Index];
					Pot.StrainRow = One.StrainRow;
					Pot.Plant = One.Plant;
					Pot.Troubles = One.Troubles;
					Pot.Genes = One.Genes;
					Pot.Line = One.Line;
					PlantSim::RestoreLine(Pot.Genes, Tables.Genetics.Line(One.StrainRow));
					Pot.Strain = PlantSim::Express(Pot.Genes, Tables.GeneRules);
					return bRead && One.bHasPlant == Pot.bPlanted;
				});
			}
			for (std::size_t Index = 0; Index < Trays.size(); ++Index)
			{
				Read(Section::Batch, "Tray" + std::to_string(Index), [&](const FSection& In)
				{
					FBatchSave Tray;
					const bool bRead = ReadBatch(In, Tray, Problem);
					Trays[Index].Batch = Tray.Batch;
					Trays[Index].ProductKey = Tray.ProductKey;
					return bRead && Tray.bHasBatch;
				});
				Read(Section::Scale, "Pan" + std::to_string(Index), [&](const FSection& In)
				{
					FScaleSave Scale;
					const bool bRead = ReadScale(In, Scale, Problem);
					Trays[Index].Pan = Scale.Pan;
					HandDice = Scale.Random;
					Gear["Scale_Pocket"] = Scale.Gear;
					return bRead;
				});
			}
			Read(Section::Bags, "Drawer", [&](const FSection& In)
			{
				FBagsSave Drawer;
				const bool bRead = ReadBags(In, Drawer, Problem) && Drawer.Bags.size() == Bags.size();
				for (std::size_t Index = 0; bRead && Index < Bags.size(); ++Index)
				{
					Bags[Index].Bag = Drawer.Bags[Index].Bag;
				}
				return bRead;
			});
		}

		const FTables& Tables;
		FDice Dice;
		CraftSim::FRandom GearDice;
		CraftSim::FRandom HandDice;
		std::uint64_t Print = 1469598103934665603ull;
		bool bBroken = false;

		EconomySim::FEconomy Economy;
		EconomySim::FEvents Events;
		PhoneSim::FLog Phone;
		HeatSim::FHeat Heat;
		RivalSim::FRivals Rivals;
		StashSim::FStash Stash;
		CashSim::FBricks JarBricks;
		PreRollSim::FPile PreRolls;
		SkillSim::FSkills Skills;
		SkillSim::FPractices Practices;
		CraftSim::FKnownRecipes Known;
		NerveSim::FNerve Nerve;
		CraftSim::FNotebook Notebook;
		std::map<std::string, GearSim::FGear> Gear;
		std::map<std::string, double> Items;
		PlantSim::FGrowRoom Room;
		bool bDoorOpen = false;
		std::array<FPot, PotCount> Pots;
		std::vector<FCutting> Cuttings;
		PlantSim::FCrossBook Seeds;
		std::vector<FTray> Trays;
		std::vector<FSealed> Bags;
		std::map<int, double> HiddenDryGrams; // by the number the stash gave the bag

		FCents StartCash = 0;
		FCents CashIn = 0;
		FCents CashOut = 0;
		int PreRollsMade = 0;
		int PreRollsSold = 0;
		double DryGramsGrown = 0.0;
		double DryGramsGone = 0.0;
	};

	// Plays every game of a version twice, and returns how often each thing happened.
	std::map<std::string, int> PlayVersion(int Version, bool bRivals = false)
	{
		const auto Tables = std::make_unique<FTables>(Version, bRivals);
		for (const std::string& Problem : Tables->Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		constexpr int CloseEvery[] = { 8, 37, 150, 900 };
		std::map<std::string, int> Did;
		for (std::uint64_t Seed = 1; Seed <= GamesPerVersion; ++Seed)
		{
			const auto Game = std::make_unique<FGame>(*Tables, Seed);
			const auto Again = std::make_unique<FGame>(*Tables, Seed);
			EXPECT_TRUE(Game->Play(true) == Again->Play(false, CloseEvery[Seed % 4]), "seed " + std::to_string(Seed) + " plays the same game twice, once in one go and once closed and opened every "
				+ std::to_string(CloseEvery[Seed % 4]) + " turns");
			for (const auto& [What, Times] : Game->Did)
			{
				Did[What] += Times;
			}
			Did["closed the game"] += Again->Did["closed the game"];
		}
		std::printf("    version %d%s:", Version, bRivals ? " and the rival crew" : "");
		for (const auto& [What, Times] : Did)
		{
			std::printf(" %s %d,", What.c_str(), Times);
		}
		std::printf(" in %d games\n", GamesPerVersion);
		return Did;
	}
}

SIM_TEST("every system of demo versions 2 to 5 at once, played badly and at random: no cash, bud, brick or bag appears or vanishes, and quitting and loading changes nothing")
{
	for (int Version = 2; Version <= 5; ++Version)
	{
		std::map<std::string, int> Did = PlayVersion(Version);
		// The checks mean nothing if the player never gets to do these things.
		const auto Happened = [&Did, Version](int FromVersion, const char* What)
		{
			if (Version >= FromVersion)
			{
				EXPECT_GT(Did[What], 0, "version " + std::to_string(Version) + ": " + What);
			}
		};
		Happened(2, "closed the game");
		Happened(2, "harvested");
		Happened(2, "sold a bag");
		Happened(2, "hid a bag");
		Happened(2, "moved cash");
		Happened(2, "lost the stash");
		Happened(2, "took the new look off the stash");
		Happened(2, "crafted with shaking hands");
		Happened(2, "found less on the scale than was left on it");
		Happened(2, "pressed seal on a reading that had gone");
		Happened(3, "banded a brick");
		Happened(3, "moved a brick");
		Happened(4, "seeded a plant");
		Happened(4, "planted a cutting");
		Happened(4, "kept seeds");
		Happened(4, "planted their own seed");
		Happened(4, "bagged on a scale that had drifted");
		Happened(4, "repaired something");
		Happened(4, "repeated a recipe from the notes");
		Happened(4, "rolled pre-rolls");
		Happened(4, "sold pre-rolls");
		Happened(5, "built gear");
	}
}

SIM_TEST("the first rival crew on top of every system of demo version 5: no regular lost or doubled, no cent vanishes, and quitting and loading changes nothing")
{
	std::map<std::string, int> Did = PlayVersion(5, true);
	for (const char* const What : { "closed the game", "sold a bag", "signed a deal", "sat down with them", "made a move on them", "the crew called the inspector",
		"Rival.Regular.Warned", "Rival.Regular.Left", "Rival.Regular.Back", "Rival.Move.Made", "Rival.Deal.Broken",
		"harvested a cross" }) // rare in the test above, which plays fewer games
	{
		EXPECT_GT(Did[What], 0, What);
	}
}
