// One full example of everything the save holds: every struct on the saved list of
// SaveCoverageLists.h is in here at least once, and every list has entries. The coverage test
// changes each value of these in turn, and the save stress tool damages them.
//
// The numbers are made up, and only have to make sense to the save: a bag with an id, dates in
// order. When a model gets a new value, a value that depends on nothing needs no line here.

#pragma once

#include "CaseData.h"
#include "CrewData.h"
#include "CustodyData.h"
#include "DeputyData.h"
#include "EconomyData.h"
#include "HaggleData.h"
#include "HeatData.h"
#include "LaunderingData.h"
#include "FrontData.h"
#include "PropertyData.h"
#include "RivalData.h"
#include "RoadData.h"
#include "SkillData.h"

#include "Case/CaseModel.h"
#include "Crew/CrewModel.h"
#include "Custody/CustodyModel.h"
#include "Economy/CashBricks.h"
#include "Economy/EconomyModel.h"
#include "Economy/PreRolls.h"
#include "Saving/DaySaveSections.h"
#include "Growing/StrainGenetics.h"
#include "Laundering/LaunderingModel.h"
#include "Property/PropertyModel.h"
#include "Rivals/RivalModel.h"
#include "Road/RoadModel.h"
#include "Saving/CustodySaveSections.h"
#include "Saving/DeputySaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/InvestigatorSaveSections.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/FrontSaveSections.h"
#include "Saving/PropertySaveSections.h"
#include "Saving/RivalSaveSections.h"
#include "Saving/RoadSaveSections.h"
#include "Saving/SaveSections.h"

#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace SimTest
{
	// The tables the later systems play by, each at the release that has the most of it, so
	// everything the save could hold is in play.
	struct FSaveTables
	{
		FEconomyData Economy; // demo version 3: the regulars remember
		FHeatDataLoad Heat;
		FSkillDataLoad Skills;
		FLaunderingData Money;
		FCaseDataLoad Case;
		FCrewDataLoad Crew;
		FRoadDataLoad Road;
		SaveSim::FRoadNames RoadNames;
		FCustodyDataLoad Custody;
		SaveSim::FCustodyNames CustodyNames;
		FPropertyDataLoad Property;
		FFrontDataLoad Fronts;
		SaveSim::FFrontNames FrontNames;
		FRivalDataLoad Rivals;
		SaveSim::FRivalNames RivalNames;
		FDeputyDataLoad Deputy;
		SaveSim::FDeputyNames DeputyNames;
		std::vector<std::string> Problems;
	};

	inline FSaveTables LoadSaveTables(const std::string& DataFolder)
	{
		FSaveTables Tables;
		Tables.Economy = LoadEconomyData(DataFolder, "VersionOne", 3);
		const FHaggleDataLoad Haggle = LoadHaggleData(DataFolder, 3); // for the reasons an order saves by name
		Tables.Economy.Setup.Haggle = Haggle.Data;
		Tables.Economy.Problems.insert(Tables.Economy.Problems.end(), Haggle.Problems.begin(), Haggle.Problems.end());
		Tables.Heat = LoadHeatData(DataFolder, "FullDemo");
		Tables.Skills = LoadSkillData(DataFolder, "Hardcore", { 0, SkillSim::ERelease::Later });
		Tables.Money = LoadMoneyRules(DataFolder, "Standard");
		Tables.Case = LoadCaseData(DataFolder, "Update2");
		Tables.Crew = LoadCrewData(DataFolder, "Update2");
		Tables.Road = LoadRoadData(DataFolder, "Stage3");
		Tables.RoadNames.Vehicles = Tables.Road.VehicleNames;
		Tables.Property = LoadPropertyData(DataFolder, "Update2");
		Tables.Fronts = LoadFrontData(DataFolder, "Stage3", Tables.Money);
		Tables.FrontNames = { Tables.Fronts.FaultNames, Tables.Fronts.FindNames, Tables.Fronts.NewsNames, Tables.Fronts.QuestionNames, Tables.Fronts.UpgradeNames };
		for (const EconomySim::FCustomer& Customer : Tables.Economy.Setup.Customers)
		{
			Tables.RoadNames.Customers.push_back(Customer.Name);
		}
		Tables.Custody = LoadCustodyData(DataFolder, "Update2");
		Tables.CustodyNames = { Tables.Custody.CallNames, Tables.Custody.RouteNames, Tables.Custody.WorkNames, Tables.Custody.LawyerNames,
			Tables.Custody.LadderNames, Tables.Custody.EventNames };
		Tables.Rivals = LoadRivalData(DataFolder, "Stage3");
		Tables.RivalNames = { Tables.Rivals.BlockNames, Tables.RoadNames.Customers };
		Tables.Deputy = LoadDeputyData(DataFolder);
		Tables.DeputyNames = { Tables.Deputy.LeadNames, Tables.Deputy.HideNames };
		for (const std::vector<std::string>* List : { &Tables.Economy.Problems, &Tables.Heat.Problems, &Tables.Skills.Problems, &Tables.Money.Problems,
			&Tables.Case.Problems, &Tables.Crew.Problems, &Tables.Road.Problems, &Tables.Custody.Problems, &Tables.Rivals.Problems, &Tables.Property.Problems, &Tables.Fronts.Problems,
			&Tables.Deputy.Problems })
		{
			Tables.Problems.insert(Tables.Problems.end(), List->begin(), List->end());
		}
		return Tables;
	}

	// The game's own tables, loaded once.
	inline const FSaveTables& SaveTables()
	{
		static const FSaveTables Loaded = []
		{
			const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
			return LoadSaveTables(std::string(FromEnvironment ? FromEnvironment : ".") + "/Data");
		}();
		return Loaded;
	}

	namespace SaveSample
	{
		// Times below are in-game minutes: day 12, 10:00, unless they say otherwise.
		inline constexpr std::int64_t Now = 11 * 24 * 60 + 10 * 60;

		inline PlantSim::FGenome Genome(float Shift, bool bMale)
		{
			PlantSim::FGenome Genome;
			for (int Trait = 0; Trait < PlantSim::TraitCount; ++Trait)
			{
				for (int Slot = 0; Slot < PlantSim::GeneSlots; ++Slot)
				{
					Genome.Copies[Trait][Slot][0] = Shift + static_cast<float>(Trait) + 0.125f * static_cast<float>(Slot);
					Genome.Copies[Trait][Slot][1] = Shift + static_cast<float>(Trait) - 0.0625f * static_cast<float>(Slot); // some are below 0
				}
			}
			Genome.AutoflowerCopies[1] = true;
			Genome.ScentCopies[0] = PlantSim::EScent::FruityHerbal;
			Genome.bMale = bMale;
			Genome.FounderStability = 0.75f;
			return Genome;
		}

		// A flowering cross with pollen on it, in a pot with a lamp.
		inline SaveSim::FPlantSave Pot()
		{
			SaveSim::FPlantSave Pot;
			Pot.bHasPlant = true;
			Pot.StrainRow = "ShortNotice";
			Pot.RulesRow = "Demo";
			Pot.Plant.Stage = PlantSim::EStage::Flowering;
			Pot.Plant.AgeHours = 1000.5f;
			Pot.Plant.FlowerProgress = 0.4f;
			Pot.Plant.BudGrams = 11.75f;
			Pot.Troubles.Level[static_cast<int>(PlantSim::EProblem::SpiderMites)] = 0.25f;
			Pot.Troubles.bShows[static_cast<int>(PlantSim::EProblem::SpiderMites)] = true;
			Pot.Troubles.SoilPh = 6.25f;
			Pot.Troubles.Residue = 0.125f;
			Pot.Genes.bHasGenome = true;
			Pot.Genes.Genome = Genome(0.25f, false);
			Pot.Genes.Evenness = 0.625f;
			Pot.Genes.Luck[0] = -1.5f;
			Pot.Genes.Luck[PlantSim::TraitCount - 1] = 2.25f;
			Pot.Genes.Scent = PlantSim::EScent::FruityHerbal;
			Pot.Genes.bSeeded = true;
			Pot.Genes.PollinatedAtProgress = 0.3f;
			Pot.Genes.Father = Genome(-0.5f, true);
			Pot.LampLightOutput = 300.f;
			Pot.LampBestDistanceCm = 45.f;
			Pot.LampBurnDistanceCm = 20.f;
			Pot.LampHeightAboveSoilCm = 80.f;
			Pot.bLampOn = true;
			Pot.Line = { { "Cross1", 2 }, { "QuietNeighbor", 1 }, 5 };
			return Pot;
		}

		inline SaveSim::FBatchSave Tray()
		{
			SaveSim::FBatchSave Tray;
			Tray.bHasBatch = true;
			Tray.RulesRow = "Demo";
			Tray.Batch.Stage = PlantSim::EBatchStage::Curing;
			Tray.Batch.DryGrams = 21.5f;
			Tray.Batch.DaysToDry = 6.f;
			Tray.Batch.DrySmoothnessScore = 0.8f;
			Tray.Batch.Thickness = 1.25f;
			Tray.Batch.Sweat = 0.5f;
			Tray.Batch.SweatInside = 1.5f;
			Tray.Batch.bAired = true;
			Tray.ProductKey = "Cross1";
			return Tray;
		}

		// A warm, damp closet with mites about and a trap still catching gnats.
		inline SaveSim::FGrowRoomSave Closet()
		{
			SaveSim::FGrowRoomSave Closet;
			Closet.RulesRow = "Demo";
			Closet.Room.Air = { 26.5f, 1.75f, 0.5f };
			Closet.Room.PotWaterLost = 0.125f;
			Closet.Room.Around[static_cast<int>(PlantSim::EProblem::SpiderMites)] = 0.0625f;
			Closet.Room.TakenPerDay[static_cast<int>(PlantSim::EProblem::FungusGnats)] = 0.375f;
			Closet.Room.WorksDays[static_cast<int>(PlantSim::EProblem::FungusGnats)] = 5.5f;
			return Closet;
		}

		inline CraftSim::FBag Bag(float Grams)
		{
			CraftSim::FBag Bag;
			Bag.TrueGrams = Grams;
			Bag.ShownGrams = Grams + 0.01f;
			Bag.TargetGrams = 3.5f;
			Bag.Verdict = CraftSim::EBagVerdict::Light;
			Bag.SmellReductionPercent = 20.f;
			Bag.Quality.PotencyPercent = 17.5f;
			Bag.Quality.Overall = 0.7f;
			Bag.Quality.Grade = PlantSim::EGrade::Good;
			Bag.Quality.bReadyToSell = true;
			Bag.Quality.WeightGrams = Grams;
			return Bag;
		}

		inline SaveSim::FSuppliesSave Supplies()
		{
			SaveSim::FSuppliesSave Supplies;
			Supplies.Seeds = { { "ShortNotice", 1 }, { "SlowNews", 3 } };
			Supplies.Items = { { "Baggies_100", 93 } };
			return Supplies;
		}

		inline SaveSim::FBagsSave Shelf()
		{
			SaveSim::FBagsSave Shelf;
			Shelf.Bags = { { "Product1", "Baggies_100", Bag(3.4f) }, { "Product1", "Baggies_100", Bag(1.f) } };
			return Shelf;
		}

		inline SaveSim::FScaleSave Scale()
		{
			SaveSim::FScaleSave Scale;
			Scale.Pan.TrueGrams = 0.75f;
			Scale.Random.State = 12345u;
			Scale.Gear = { 0.6875f, 1.0625f, false, 1.f, 12 }; // a little off by now
			return Scale;
		}

		// A worn shop fan, a repaired homemade fan box and a timer that stuck with the lamp on.
		inline SaveSim::FHomeGearSave Gear()
		{
			SaveSim::FHomeGearSave Home;
			Home.Pieces = { { "Fan1", "Fan_Clip", { 0.375f, 1.0625f, false, 1.f, 0 } }, { "Exhaust1", "Exhaust_FanBox", { 0.8125f, 0.9375f, false, 0.71875f, 0 } },
				{ "Timer1", "Timer_Outlet", { 0.f, 0.875f, true, 1.f, 11 } } };
			Home.Random.State = 0xC0FFEEu;
			return Home;
		}

		// Two bags and some cash under the floor. Bag 1 was taken out again, and nobody wrote
		// down what bag 4 is. Some of the new look was taken off by hand.
		inline SaveSim::FStashSave Stash()
		{
			SaveSim::FStashSave Spot;
			Spot.Stash.bBuilt = true;
			Spot.Stash.Finish = 0.625f;
			Spot.Stash.BuiltAtMinute = 3 * 24 * 60 + 20 * 60 + 15;
			Spot.Stash.Aged = 0.375f;
			Spot.Stash.Bags = { { 2, Bag(3.4f) }, { 4, Bag(28.25f) } };
			Spot.Stash.NextBagId = 7;
			Spot.Stash.Cash = 41250;
			Spot.Stash.Bricks = { { 10000, 0.9375f }, { 10000, 0.40625f } };
			Spot.Labels[2] = { "Product1", "Baggies_100" };
			return Spot;
		}

		inline EconomySim::FEconomy FreshEconomy(const FSaveTables& Tables)
		{
			EconomySim::FEvents Ignored;
			return EconomySim::NewEconomy(Tables.Economy.Setup, 7 * 60, 999, Ignored);
		}

		// Two haggles at the door, one by the old rules and one over a reason, and regulars with things to remember.
		inline EconomySim::FEconomy Selling(const FSaveTables& Tables)
		{
			EconomySim::FEconomy Economy = FreshEconomy(Tables);
			Economy.Minute = Now;
			Economy.Cash = 31500;
			Economy.Today.Day = 12;
			Economy.Yesterday.Day = 11;
			Economy.Orders.clear();
			for (const int Id : { 8, 11 })
			{
				EconomySim::FOrder Order;
				Order.Id = Id;
				Order.Customer = Id == 8 ? 0 : 1;
				Order.Package = 0;
				Order.Status = EconomySim::EOrderStatus::Haggling;
				Order.TextMinute = Now - 300;
				Order.VisitMinute = Now - 5;
				Order.LeaveMinute = Now + 20;
				Order.KnockMinute = Now - 4;
				Order.Bag = { 3.4f, PlantSim::EGrade::Good };
				Order.AskPrice = 4000;
				Order.OfferPrice = 3000;
				Order.MiddlePrice = 3500;
				// The second one is over a reason. The first keeps no offer open, so the ranges test can give it any state.
				Order.Haggle = { 0x9E3779B97F4A7C15ull, 3, Id == 8 ? HaggleSim::EOpenOffer::None : HaggleSim::EOpenOffer::Discount,
					HaggleSim::ETextPush::Settled, true, true, true };
				Order.Bag.ShownGrams = 3.45f;
				Economy.Orders.push_back(Order);
			}
			// The first one took a smaller bag than they asked for. A third is still thinking about one.
			Economy.Orders[0].Offer.Asked = 1;
			EconomySim::FOrder Thinking;
			Thinking.Id = 9;
			Thinking.Customer = 2;
			Thinking.Package = 1;
			Thinking.Status = EconomySim::EOrderStatus::Offered;
			Thinking.TextMinute = Now - 200;
			Thinking.VisitMinute = Now + 90;
			Thinking.Offer = { 1, 0, Now + 12, 1700 };
			Economy.Orders.push_back(Thinking);
			Economy.OffersRandomState = 0xC2B2AE3D27D4EB4Full;
			Economy.NextOrderId = 15;
			Economy.Customers[0].Urge = -0.25; // extra they paid for
			Economy.Customers[0].Haggle = { true, 2, 71.5f };
			Economy.Customers[0].Bigger = { 2, 1, 1.5f, true, true };
			EconomySim::FRegular& Regular = Economy.Regulars[0];
			Regular.Trust = 61.5;
			Regular.Memories = { { EconomySim::ETrustEvent::LightBag, Now - 3000, 6.5, 3.2f, 11, 10 }, { EconomySim::ETrustEvent::OnTime, Now - 900, 2.5, 0.f, 0, 0 } };
			Regular.bHasBought = true;
			Regular.LastPaidPerGram = 1025.5;
			Regular.Owed = 3500;
			return Economy;
		}

		inline SaveSim::FHeatSave Heat()
		{
			SaveSim::FHeatSave Home;
			Home.RulesRow = "Demo";
			Home.Heat.Minute = Now;
			Home.Heat.Marks[0] = { HeatSim::EHeatEvent::SaleAtDoor, 2.5f, Now - 600 };
			Home.Heat.Marks[1] = { HeatSim::EHeatEvent::SaleAtDoor, 1.5f, Now - 60 };
			Home.Heat.MarkCount = 2;
			Home.Heat.RandomState = 99;
			Home.Heat.HighestLevel = 1;
			Home.Heat.Today.Day = 12;
			for (HeatSim::EResponse& Response : Home.Heat.Today.Responses)
			{
				Response = HeatSim::EResponse::PoliceKnock;
			}
			Home.Heat.Today.ResponseCount = HeatSim::MaxResponsesPerDay;
			return Home;
		}

		inline SaveSim::FPlayerSave Player()
		{
			SaveSim::FPlayerSave Player;
			Player.Skills.Skills[0] = { 312.75f, 1, 11 };
			Player.Skills.Day = 12;
			Player.Skills.DoneToday[0] = 4;
			Player.Recipes = { { "Build_FloorStash", "FloorStash_Board", 2 * 24 * 60 + 90 }, { "Bag_Mylar", "Mylar_Plumber", Now - 1440 } };
			Player.Nerve = { 15.5f, 40.25f, Now - 30 };
			Player.Notebook = { { "Trim_Hand", 3, 2, 2, 0.9375f, 0.8125f, 0.96875f }, { "Bag_Zip", 41, 118, 37, 1.f, 0.90625f, 0.9375f } };
			return Player;
		}

		// Three hundred dollars of the jar with a band around each hundred, the last one done in a hurry.
		inline CashSim::FBricks Bricks()
		{
			return { { 10000, 1.f }, { 10000, 0.8125f }, { 10000, 0.21875f } };
		}

		// Day 4, late in the evening: the plant was watered on soaked roots, a bag was light, the rent went out,
		// and a text has buzzed twice with nobody looking.
		inline SaveSim::FDaySave Day()
		{
			SaveSim::FDaySave Save;
			Save.Day = { 4, 0.125f, 0.25f, true, true, true, true, true };
			Save.Phone = { true, 1, 3 * 1440 + 21 * 60 + 40 };
			Save.Closet = { true, false, true, 8, 20 };
			return Save;
		}

		// A bag sold on credit last night, with what Kai thinks of it still on its way; the rent nobody has read about;
		// and an order that came with an older save, so nobody knows its words.
		inline PhoneSim::FLog Phone()
		{
			using PhoneSim::EValueKind;
			PhoneSim::FLog Log;
			Log.Texts = {
				{ "Kai", Now - 1000, "DT_Barks", "Kai_Order_02", { { "Amount", EValueKind::Package, 0, 0.f, "Quarter" }, { "Time", EValueKind::Minute, Now - 840, 0.f, "" },
					{ "ProductName", EValueKind::Typed, 0, 0.f, "Hallway Haze" } }, 14, true },
				{ "Pruitt", Now - 180, "DT_Barks", "Pruitt_RentReminder_01", { { "Rent", EValueKind::Cents, 16000, 0.f, "" }, { "RentDay", EValueKind::Day, 14, 0.f, "" } }, 0, false },
				{ "Lenny", Now - 90, "", "", {}, 17, false },
				{ "Nadia", Now - 5, "DT_Barks", "Nadia_LightBag_01", { { "Weight", EValueKind::Grams, 0, 3.8125f, "" }, { "MemoryMinutes", EValueKind::Count, 45, 0.f, "" } }, 0, true },
			};
			Log.OnTheWay = { { "Kai", Now + 15, "DT_Barks", "Kai_LightBag_01", { { "Weight", EValueKind::Grams, 0, 6.4375f, "" }, { "Amount", EValueKind::Package, 0, 0.f, "Quarter" },
				{ "Price", EValueKind::Cents, 7000, 0.f, "" } }, 14, false } };
			Log.Cards = { { 14, "Kai", "Quarter", "", Now - 840, true, PhoneSim::EEnding::Sold, 7000 }, { 17, "Lenny", "Eighth", "Quarter", Now + 480, false, PhoneSim::EEnding::Open, 0 } };
			return Log;
		}

		// Two crafts' worth, some of it from buds that got a little mold.
		inline PreRollSim::FPile PreRolls()
		{
			return { 11, 62.5f };
		}

		// Two fronts, one of them losing money, and a paper trail.
		inline LaunderingSim::FMoney Bank()
		{
			LaunderingSim::FMoney Money;
			Money.bEnabled = true;
			Money.Minute = Now;
			Money.Bank = 1234567;
			LaunderingSim::FFront Front;
			Front.Type = 0;
			Front.OpenHoursPerWeek = 84;
			Front.NextOpenHours = 105;
			Front.Machines = 12;
			Front.ThisWeek.RealSales = 45000;
			Front.ThisWeek.CashThroughTill = 60000;
			Front.LastWeek.Reported = 98000;
			Front.LastWeek.Profit = -12500;
			Front.LastWeek.OwnerPaidIn = 10000;
			Front.LastWeek.DebtAfter = 2500;
			Front.LastWeek.ClosedAt = Now - 2000;
			Front.LastWeek.PaidToSeller = 7700;
			Front.Debt = 2500;
			Front.SellerOwed = 612500;
			Front.WorkingMachines = 9;
			Front.ExtraUncountedPoints = 4.5f;
			Front.ExtraWeeklyCosts = 500;
			LaunderingSim::FFront Second;
			Second.Type = 0;
			Second.OpenHoursPerWeek = 60;
			Second.Machines = 3;
			Money.Fronts = { Front, Second };
			Money.Deposits = { { Now - 1500, 450000, false, true }, { Now - 30, 990000, true, false } };
			Money.Payments = { { Now - 4000, 700000, 3, false }, { Now - 100, 200000, -1, true } };
			Money.Visible = { { Now - 5000, 450000 }, { Now - 100, 200000 } };
			Money.Salary = { { Now - 2000, 31000 } };
			Money.NextBooksMinute = Now + 3000;
			return Money;
		}

		// A letter waiting for an answer, after an accountant and an earlier settlement.
		inline InvestigatorSim::FFile Investigator()
		{
			using namespace InvestigatorSim;
			FFile File;
			File.Minute = Now;
			File.FirstDay = 2;
			File.UsedThroughDay = 3;
			File.Trail[0] = { 4, 90000, 25000 };
			File.Trail[1] = { 9, 1100000, 0 };
			File.TrailCount = 2;
			File.ShownRead = { Now - 100, 2 };
			File.PayRead = { Now - 2000, 1 };
			File.Stage = EStage::Asking;
			File.CaseNumber = 2;
			File.DueMinute = Now + 3000;
			File.NotBeforeMinute = Now - 500;
			File.LetterDay = 10;
			File.Amount = 1150000;
			File.Explained = 460000;
			File.bAccountant = true;
			File.SettledMinute = Now - 4000;
			File.BooksReadMinute = Now - 2000;
			return File;
		}

		// An open case: a tip, a search under a warrant and what it found, one thing thrown out,
		// and another warrant on its way.
		inline CaseSim::FCase Case()
		{
			using namespace CaseSim;
			FCase Case;
			Case.Minute = Now;
			Case.RandomState = 777;
			Case.State = ECaseState::Open;
			Case.CaseNumber = 2;
			Case.OpenedAtMinute = Now - 6000;
			Case.ColdReviews = 1;
			const auto Add = [&Case](int Id, EEvidence Kind, EFeed From, int FeedIndex) -> FItem&
			{
				FItem& Item = Case.Items[Case.ItemCount++];
				Item.Id = Id;
				Item.CaseNumber = 2;
				Item.Kind = Kind;
				Item.From = From;
				Item.FeedIndex = FeedIndex;
				Item.Strength = 4.5f;
				Item.AddedAtMinute = Now - 1000;
				Item.LastAtMinute = Now - 500;
				Item.Links[0] = { ELinkKind::Place, 41 };
				Item.LinkCount = 1;
				return Item;
			};
			Add(3, EEvidence::NeighborTip, EFeed::Heat, static_cast<int>(HeatSim::EHeatEvent::SaleAtDoor));
			Add(5, EEvidence::LargeCashReport, EFeed::Money, 0).Cents = 1500000;
			Add(6, EEvidence::CrewTip, EFeed::Crew, 3);
			Add(8, EEvidence::SearchRecord, EFeed::Police, -1).Basis = EBasis::Warrant;
			FItem& Found = Add(12, EEvidence::ProductSeized, EFeed::Police, -1);
			Found.Grams = 28.25f;
			Found.Basis = EBasis::Warrant;
			Found.Custody = ECustody::SkippedStep;
			Found.LedBy = 8;
			Found.Links[1] = { ELinkKind::Person, 1 };
			Found.Links[2] = { ELinkKind::Phone, 9 };
			Found.LinkCount = MaxLinks;
			FItem& Out = Add(14, EEvidence::PhoneSeized, EFeed::Police, -1);
			Out.Custody = ECustody::Gap;
			Out.Excluded = EExclusion::CustodyGap;
			Case.NextItemId = 20;
			Case.FadedAway[0] = 3;
			Case.Suspect = { ELinkKind::Person, 1 };
			Case.Tied[0] = { ELinkKind::Person, 1 };
			Case.Tied[1] = { ELinkKind::Place, 41 };
			Case.TiedCount = 2;
			Case.Warrant = { true, EWarrant::Arrest, { ELinkKind::Place, 41 }, Now - 100, Now + 1000, Now + 9000, false };
			Case.NextWarrantAtMinute = Now + 50;
			Case.bHasApproved = true;
			Case.LastApproved.Type = EWarrant::Arrest;
			Case.LastApproved.Result = ERuling::Approved;
			Case.LastApproved.Strength = 31.5f;
			Case.LastApproved.Needed = 25.f;
			Case.LastApproved.Sources = 3;
			Case.LastApproved.MinSources = 2;
			Case.LastApproved.Place = { ELinkKind::Place, 41 };
			for (int Index = 0; Index < MaxAffidavitItems; ++Index)
			{
				Case.LastApproved.Items[Index] = 3 + Index;
				Case.LastApproved.Weights[Index] = 5.f - 0.5f * static_cast<float>(Index);
				Case.LastApproved.Kinds[Index] = static_cast<EEvidence>(Index + 1);
			}
			Case.LastApproved.ItemCount = MaxAffidavitItems;
			Case.Searches[0].Item = 8;
			FRuling& Search = Case.Searches[0].Ruling;
			Search.Result = ERuling::Approved;
			Search.Strength = 28.5f;
			Search.Needed = 25.f;
			Search.Place = { ELinkKind::Place, 41 };
			for (int Index = 0; Index < MaxAffidavitItems; ++Index)
			{
				Search.Items[Index] = 1 + Index; // the first two have faded from the file since
				Search.Kinds[Index] = EEvidence::NeighborTip;
				Search.Weights[Index] = 4.25f;
			}
			Search.ItemCount = MaxAffidavitItems;
			Case.SearchCount = 1;
			Case.bSearchedSinceOpen = true;
			Case.Arrests = 1;
			Case.HeatSeen[0] = 12.5f;
			return Case;
		}

		// A runner on the street, someone police are holding and someone who left angry, with
		// empty places between them.
		inline CrewSim::FCrew Crew()
		{
			using namespace CrewSim;
			FCrew Crew;
			Crew.Minute = Now;
			Crew.Seed = 4242;
			FWorker& Runner = Crew.Workers[0];
			Runner.Id = 2;
			Runner.Hire = 1;
			Runner.Role = ERole::Runner;
			Runner.Status = EStatus::Working;
			Runner.RandomState = 1001;
			Runner.Post = 41;
			Runner.WorkDays = 0b0011111;
			Runner.WorkWaiting = -1.f;
			Runner.Wage = 9000;
			Runner.Loyalty = 55.5f;
			Runner.Knows = 0.25f;
			Runner.Met = 1;
			FWorker& Held = Crew.Workers[2];
			Held = Runner;
			Held.Id = 5;
			Held.Hire = 2;
			Held.Status = EStatus::Held;
			Held.HeldUntil = Now + 2880;
			Held.bLawyer = true;
			FWorker& Gone = Crew.Workers[3];
			Gone = Runner;
			Gone.Id = 6;
			Gone.Hire = 3;
			Gone.Status = EStatus::Gone;
			Gone.Left = ELeft::Fired;
			Gone.LeftAt = Now - 1440;
			Gone.bAngry = true;
			Crew.NextId = 9;
			Crew.HiredOnce = 0b1010;
			Crew.Places[1] = { 41, 3 };
			Crew.PolicePressure = 0.375f;
			return Crew;
		}

		// Day 4 of a second arrest's week on bail with a bondsman: a photo, a lie, a lawyer of your
		// own, work done on the file, a strike, and an old fine still being paid off.
		inline CustodySim::FCustody Custody()
		{
			using namespace CustodySim;
			FCustody Custody;
			Custody.Minute = Now;
			Custody.RandomState = 909090;
			Custody.Phase = EPhase::OnBail;
			Custody.Convictions = 1;
			Custody.bEverMissedCourt = true;
			Custody.Photo = EFace::Smiling;
			Custody.Lawyer = 1;
			FDocket& Docket = Custody.Docket;
			Docket.CaseNumber = 2;
			Docket.PriorArrests = 1;
			Docket.ArrestedAt = Now - 3 * MinutesPerDay;
			Docket.GaveAway = EEvidence::SmellComplaint;
			Docket.ChargesBail = 1500000;
			Docket.WorstCharge = 3;
			Docket.Past.bHelps[static_cast<int>(EHelp::DoreenFriendly)] = true;
			Docket.Past.Ties = 2;
			Docket.Past.Speakers = 1;
			Docket.bGuessed = true;
			Docket.Answered = 2;
			Docket.bLied = true;
			Docket.Call = 1;
			Docket.Explained = 0b101;
			Docket.Route = 1;
			Docket.Bail = 1200000;
			Docket.Paid = 60000;
			Docket.StillToPay = 60000;
			Docket.FromBank = 15000;
			Docket.FirstDay = 9;
			Docket.CourtDay = 16;
			Docket.SpotSessions[static_cast<int>(EEvidence::SmellComplaint)] = 2;
			Docket.WorkDone[0] = 3;
			Docket.WorkDone[2] = 1;
			Docket.SeenAgain = 1;
			const int Small[MaxSmallEvents][2] = { { 2, 5 }, { 5, 2 }, { 6, 3 }, { 4, 6 }, { 7, 4 }, { 1, 7 } };
			for (int Slot = 0; Slot < MaxSmallEvents; ++Slot)
			{
				Docket.SmallEvent[Slot] = Small[Slot][0];
				Docket.SmallEventDay[Slot] = Small[Slot][1];
			}
			FTerms& Terms = Custody.Terms;
			Terms.Sets = 0b10;
			Terms.FirstDay = 9;
			Terms.Days = 7;
			Terms.Strikes = 1;
			Terms.LastKept[static_cast<int>(ERule::CheckIn)] = 1;
			Terms.Breaks[static_cast<int>(ERule::BondCalls)] = 2;
			Terms.NoticedOnDay[static_cast<int>(ERule::Curfew)] = 11;
			Terms.bCallRinging = true;
			Terms.CallAt = Now + 300;
			Terms.VisitAt = Now + 1500;
			Terms.VisitsPlanned = 1;
			Custody.Took = CaseSim::ECaught::Bail;
			Custody.SlotsOnDay = 12;
			Custody.SlotsUsed = 1;
			Custody.DayWorkWeek = 4;
			Custody.DayWorkShifts = 1;
			Custody.RentWaitDays = 4;
			Custody.bBeenHome = true;
			Custody.ToBank = 12000;
			Custody.Collected = 6600;
			Custody.Sentence = 2;
			Custody.InsideUntil = Now + 9000;
			Custody.FineOwed = 45000;
			Custody.FineLate = 5500;
			Custody.FinePart = 15000;
			Custody.FinePaid = 5000;
			Custody.FineDueAt = Now + 4000;
			return Custody;
		}

		// A bike and a car with a light out, one order waiting, and a player at the roadside.
		inline RoadSim::FRoad Road()
		{
			using namespace RoadSim;
			FRoad Road;
			Road.Minute = Now;
			Road.RandomState = 31337;
			FVehicle& Bike = Road.Vehicles[0];
			Bike.Id = 1;
			Bike.Row = 0;
			Bike.Meters = 5210.5;
			FVehicle& Car = Road.Vehicles[2];
			Car.Id = 4;
			Car.Row = 1;
			Car.Broken = 1;
			Car.Meters = 88123.25;
			for (double& At : Car.BreaksAt)
			{
				At = -1.0;
			}
			Car.BreaksAt[0] = 90000.5;
			Car.TagUntil = Now + 40000;
			Car.InNameOf = 0;
			Road.NextVehicle = 8;
			Road.Deliveries[1] = { 11, 0, 77, Now - 30, Now + 90, EDelivery::Waiting };
			Road.Deliveries[4] = { 9, 1, 12, -60, Now - 90, EDelivery::Missed };
			FTraveler& Traveler = Road.Travelers[0];
			Traveler.bOut = true;
			Traveler.LeftAt = Now - 45;
			Traveler.Handed = 2;
			Traveler.Late = 1;
			Traveler.Stops = 1;
			Traveler.bDrove = true;
			Traveler.Stop = { EStep::Where, static_cast<EReason>(1), 0b11, 0b10, 4, 6, -0.25f, false, true, false, {} };
			Traveler.Stop.Load.At[static_cast<int>(EPlace::Trunk)] = { 3.5f, 1.25f, 4200, true };
			Traveler.Ticketed = 0b10;
			Traveler.NoStopBefore = Now + 60;
			Traveler.NoKnownStopBefore = Now + 600;
			Road.Travelers[3].NoStopBefore = Now + 5;
			return Road;
		}

		// A warning, an offer on its way to one of your regulars, another who has left, a story
		// about you, one about them, and a deal that is close to its line.
		inline RivalSim::FRivals Rivals()
		{
			using namespace RivalSim;
			FRivals Rivals;
			Rivals.Minute = Now;
			Rivals.RandomState = 27182818;
			Rivals.DecidedDay = 12;
			Rivals.Blocks = { { 1, 0.3125f, 0.25f, 12000, { 0, 31500, 28000 }, ELevel::Working }, { 0, 0.0625f, 0.5f, 0, { 4000 }, ELevel::Known } };
			Rivals.Ties = { { 1, 1, Now - 3000, true, true, false, 0 }, { 2, 0, Now - 9000, false, false, true, 6 } };
			Rivals.bTakingNew = true;
			Rivals.DaysSelling = 9;
			Rivals.DaysIdle = 1;
			Rivals.Reliability = 0.8125f;
			Rivals.Price = 1.125f;
			Rivals.PriceOver = 34500;
			Rivals.StoryDays = 3;
			Rivals.Cash = 512500;
			Rivals.BrokeDays = 2;
			Rivals.TheirStoryDays = 5;
			Rivals.bKnowYou = true;
			Rivals.Step = EStep::Warning;
			Rivals.DaysOnStep = 4;
			Rivals.Grudge = 41.5f;
			Rivals.Respect = 12.25f;
			Rivals.Tolerated = 15.5f;
			Rivals.LastDone[static_cast<int>(EMove::LeanOnRegular)] = 12;
			Rivals.LastDone[static_cast<int>(EMove::SpreadWord)] = 4;
			Rivals.Pending = { EMove::LeanOnRegular, 1, 1, Now + 24 * 60, true };
			Rivals.Deal = { true, 10, 18, 2, false };
			Rivals.YouLastDid[static_cast<int>(EMove::SpreadWord)] = 9;
			Rivals.LastSitDown = 7;
			Rivals.bOffered = true;
			return Rivals;
		}

		// The studio, a mortgaged house with a week owed and a letter on the mat, and a lock-up that was lost.
		inline PropertySim::FProperty Property()
		{
			using namespace PropertySim;
			FProperty Property;
			Property.Minute = Now;
			const int Today = DayOf(Now);
			FPlace House;
			House.Row = 1;
			House.Hold = EHold::Owned;
			House.SinceDay = 1;
			House.Deposit = 5000; // the model leaves none on a place you own, and the save keeps it all the same
			House.bHoles = true;
			House.Rooms = Bit(ERoom::GrowRoom);
			House.Searches = 1;
			House.NextBillDay = Today + 3;
			House.Owed = 24212;
			House.LateSinceDay = 2;
			House.bFeeAdded = true;
			House.OutDay = Today + 52;
			House.LoanLeft = 11183250;
			House.LoanPerWeek = 17190;
			House.bStreetMoney = true;
			FPlace LockUp;
			LockUp.Row = 3;
			LockUp.NotBeforeDay = Today + 40;
			Property.Places = { FPlace{ 0, EHold::Rented, 1 }, House, LockUp };
			Property.Home = 1;
			Property.InsideUntilDay = 4;
			Property.PayThisWeek = 41000;
			Property.ProvenPay = { 88000, 0, 91234 };
			return Property;
		}

		// A shop on a bad day: Mr. Ledbetter has his wash in, one question is answered and one isn't, a page
		// that doesn't add up is waiting, two machines are dead and the ring is in your pocket.
		inline FrontSim::FFronts Fronts()
		{
			using namespace FrontSim;
			FShop Shop;
			Shop.Front = 1;
			Shop.WordPercent = 71.25f;
			Shop.Care = 82.5f;
			Shop.InUse = { 6, 10 };
			Shop.Broken = { { 3, 0, true, 0 }, { 17, 2, false, 14 } };
			Shop.Upgrades = 0b1;
			Shop.Served = 88;
			Shop.TurnedAway = 5;
			Shop.DaysSeen = 5;
			Shop.CareSum = 361.5;
			Shop.WorkingSum = 151;
			Shop.GivenAway = 4;
			Shop.bPageWritten = true;
			Shop.WrittenIn = 41000;
			Shop.bPageFits = true;
			Shop.News = 1;
			Shop.NextNews = 2;
			Shop.bHeardNext = true;
			Shop.Ordered = 7;
			Shop.OnTruck = 3;
			Shop.Pile = 9;
			Shop.OnTable = 2;
			Shop.MoppedOn = 12;
			Shop.LintedOn = 11;
			Shop.FoldedOn = 10;
			Shop.FindsSeen = 0b1011;
			Shop.FindsHeld = 0b0010;
			Shop.WeeksClosed = 6;
			Shop.LastClosedOn = 7;
			Shop.LastWeek = { EWords::Over, 73.5f, 3, 11 };
			Shop.WaitingSize = 0.375f;
			Shop.WaitingCents = 23400;
			Shop.Visit = { EVisitStep::Here, 9, 12, { { 2, EAnswered::Helped }, { 4, EAnswered::Waiting } } };
			Shop.LastVisitOn = 12;
			Shop.InOrder = 2;
			FFronts Fronts;
			Fronts.Minute = Now;
			Fronts.AwayUntilDay = 14;
			Fronts.RandomState = 0xFEDCBA9876543210ull;
			Fronts.Shops = { Shop };
			return Fronts;
		}

		// The second shift, in the middle of the search: half the room done, and the talk at the door behind them.
		inline DeputySim::FHour Deputy()
		{
			using namespace DeputySim;
			FHour Hour;
			Hour.Phase = EPhase::Searching;
			Hour.Shift = 2;
			Hour.BlocksLeft = 1;
			Hour.AsksLeft = 1;
			Hour.Hide = 2;
			Hour.Notice = 3;
			Hour.bKnowsSpot = true;
			Hour.bWorked[0] = true;
			Hour.bWorked[3] = true;
			Hour.bWorked[6] = true; // the knock at 1B, which gives no card
			Hour.bChecked[0] = true;
			Hour.Items[0] = 1;
			Hour.Items[3] = 4;
			Hour.bCleared = true;
			Hour.Patience = 1;
			Hour.bLieCaught = true;
			Hour.SecondsLeft = 70;
			Hour.bPartnerSent = true;
			Hour.bFound[static_cast<int>(EFind::Plants)] = true;
			Hour.bFound[static_cast<int>(EFind::Cash)] = true;
			Hour.Ending = EEnding::LetGo;
			Hour.Random = CraftSim::SeededRandom(99);
			return Hour;
		}
	}
}
