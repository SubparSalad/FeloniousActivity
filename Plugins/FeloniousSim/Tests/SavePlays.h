// The game played by a script, one step at a time, for each system that came after version one.
//
// The save tests play every script twice, once with the game closed and opened again all along,
// and both must end the same. The save stress tool (Tools/stress-saves) plays on from damaged
// saves with them. A step looks only at the model and its own number, so it always does the same
// to the same model, and writes what came of it at the end of a log.

#pragma once

#include "CraftData.h"
#include "GearData.h"
#include "GeneticsData.h"
#include "PlantData.h"
#include "PreRollData.h"
#include "SaveCoverage.h"
#include "SaveSamples.h"
#include "StashData.h"

#include "Case/CaseModel.h"
#include "Crew/CrewModel.h"
#include "Custody/CustodyModel.h"
#include "Day/DayModel.h"
#include "Deputy/DeputyModel.h"
#include "Economy/CashBricks.h"
#include "Economy/PreRolls.h"
#include "Gear/GearModel.h"
#include "Growing/StrainGenetics.h"
#include "Laundering/LaunderingModel.h"
#include "Rivals/RivalModel.h"
#include "Road/RoadModel.h"
#include "Saving/BankSaveSections.h"
#include "Saving/BrickSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/CustodySaveSections.h"
#include "Saving/DaySaveSections.h"
#include "Saving/DeputySaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/PreRollSaveSections.h"
#include "Saving/FrontSaveSections.h"
#include "Saving/PropertySaveSections.h"
#include "Saving/RivalSaveSections.h"
#include "Saving/RoadSaveSections.h"
#include "Saving/SaveSections.h"
#include "Storage/StashModel.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace SimTest
{
	inline std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}
}

namespace SimTest::PlayGear
{
	using namespace SaveSim;

	inline const SimTest::FGearData& WearRows()
	{
		static const SimTest::FGearData Loaded = SimTest::LoadGearData(DataFolder());
		return Loaded;
	}

	inline bool Reload(const FHomeGearSave& In, FHomeGearSave& Out)
	{
		std::string Problem;
		return ReadHomeGear(WriteHomeGear(In), Out, Problem);
	}

	// A day in a home full of gear: everything runs, what quit gets fixed or replaced, and now
	// and then the player builds a new fan box.
	inline void Step(FHomeGearSave& Home, int Day, std::string& Log)
	{
		FScriptDice Dice(Day);
		if (Home.Pieces.empty())
		{
			for (const auto& [Row, Wear] : WearRows().Wear)
			{
				Home.Pieces.push_back({ Row + "_1", Row, GearSim::NewGear(WearRows().In(Row, 5), Home.Random) });
			}
		}
		for (FGearPieceSave& Piece : Home.Pieces)
		{
			const GearSim::FWear Wear = WearRows().In(Piece.EquipmentRow, 5);
			std::uint32_t Happened = 0;
			for (int Hour = 0; Hour < 24; ++Hour)
			{
				Happened |= GearSim::Run(Piece.Gear, Wear, 1.f, Hour >= 6);
			}
			Happened |= GearSim::Use(Piece.Gear, Wear, Dice.Below(4));
			Log += Piece.SaveId + " " + std::to_string(Happened) + (GearSim::OutletOn(Piece.Gear, Wear, false) ? " on; " : "; ");
			CraftSim::FCraftResult Work;
			Work.Finish = 0.5f + 0.5f * Dice.Unit();
			Work.OutputAmount = 1.f;
			if (GearSim::HasFailed(Piece.Gear, Wear) && Dice.OneIn(3))
			{
				Log += GearSim::Repair(Piece.Gear, Wear, Work) ? "repaired; " : "kept; ";
			}
			else if (GearSim::HasFailed(Piece.Gear, Wear) && Dice.OneIn(3))
			{
				Piece.Gear = GearSim::NewGear(Wear, Home.Random);
			}
			else if (Piece.EquipmentRow == "Exhaust_FanBox" && Dice.OneIn(20))
			{
				Log += GearSim::Build(Piece.Gear, Wear, Work, Home.Random) ? "built; " : "botched; ";
			}
		}
	}
}

namespace SimTest::PlayStash
{
	using namespace SaveSim;

	inline const StashSim::FData& Tables()
	{
		static const SimTest::FStashDataLoad Loaded = SimTest::LoadStashData(SimTest::DataFolder(), "FullDemo");
		return Loaded.Data;
	}

	inline bool Reload(const FStashSave& In, FStashSave& Out)
	{
		std::string Problem;
		return ReadStash(WriteStash(In), Out, Problem);
	}

	// One reach into the stash, an hour after the last: a bag in, a bag out, or cash either way, loose or in bricks.
	// Now and then someone takes some of the new look off, or searches it.
	inline void Step(FStashSave& Spot, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		if (!Spot.Stash.bBuilt)
		{
			CraftSim::FCraftResult Work;
			Work.Finish = 0.8f;
			Work.OutputAmount = 1.f;
			StashSim::Build(Spot.Stash, Tables(), Work, Number * 60);
		}
		if (Dice.OneIn(8))
		{
			CraftSim::FCraftResult Work;
			Work.Finish = Dice.Unit();
			Work.OutputAmount = 1.f;
			Log += "aged " + std::to_string(static_cast<int>(StashSim::Age(Spot.Stash, Tables(), Work, Number * 60))) + ", ";
		}
		Log += "looks new " + SimTest::Num(StashSim::FreshLook(Spot.Stash, Tables(), Number * 60)) + ", ";
		StashSim::FCents Jar = 1000000;
		CashSim::FBricks JarBricks = { { Tables().Bricks.BrickCash, Dice.Unit() } };
		int Id = 0;
		switch (Dice.Below(7))
		{
		case 0:
		case 1:
			Log += std::to_string(static_cast<int>(StashSim::PutBag(Spot.Stash, Tables(), SimTest::SaveSample::Bag(1.f + 7.f * Dice.Unit()), Id)));
			if (Id > 0)
			{
				Spot.Labels[Id] = { "Product" + std::to_string(1 + Dice.Below(3)), "Baggies_100" };
			}
			break;
		case 2:
			if (!Spot.Stash.Bags.empty())
			{
				Id = Spot.Stash.Bags[static_cast<std::size_t>(Dice.Below(static_cast<int>(Spot.Stash.Bags.size())))].Id;
				CraftSim::FBag Bag;
				StashSim::TakeBag(Spot.Stash, Tables(), Id, Bag);
				Log += SimTest::Num(Bag.TrueGrams) + " of " + Spot.Labels[Id].ProductKey;
				Spot.Labels.erase(Id);
			}
			break;
		case 3:
			StashSim::PutCash(Spot.Stash, Tables(), Jar, 1 + Dice.Below(20000));
			break;
		case 4:
			Log += "brick in " + std::to_string(static_cast<int>(StashSim::PutBrick(Spot.Stash, Tables(), Jar, JarBricks)));
			break;
		case 5:
			Log += "brick out " + std::to_string(static_cast<int>(StashSim::TakeBrick(Spot.Stash, Tables(), Jar, JarBricks)));
			Log += " as neat as " + SimTest::Num(JarBricks.back().Finish);
			break;
		default:
			StashSim::TakeCash(Spot.Stash, Tables(), Jar, 1 + Dice.Below(20000));
			break;
		}
		Log += " bag " + std::to_string(Id) + ", jar " + std::to_string(Jar);
		if (Dice.OneIn(40))
		{
			CraftSim::FRandom Searcher = CraftSim::SeededRandom(static_cast<std::uint32_t>(Number));
			const StashSim::FFound Found = StashSim::Search(Spot.Stash, Tables(), Number * 60, Searcher);
			Log += Found.bFound ? ", found " + SimTest::Num(Found.ProductGrams) + " g and " + std::to_string(Found.Cash) : ", missed";
			for (const StashSim::FStoredBag& Bag : Found.Bags)
			{
				Spot.Labels.erase(Bag.Id);
			}
		}
	}
}

namespace SimTest::PlayJar
{
	using namespace SaveSim;

	// The cash is saved with the money (section 30), and what is banded in a section of its own.
	struct FJar
	{
		CashSim::FCents Cash = 0;
		CashSim::FBricks Bricks;
	};

	inline const CashSim::FData& Tables()
	{
		return PlayStash::Tables().Bricks;
	}

	inline bool Reload(const FJar& In, FJar& Out)
	{
		std::string Problem;
		Out.Cash = In.Cash;
		return ReadBricks(WriteBricks(In.Bricks), Out.Bricks, Problem);
	}

	// A sale, a brick made, or something paid for, and the jar counted after each.
	inline void Step(FJar& Jar, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		switch (Dice.Below(3))
		{
		case 0:
			Jar.Cash += 3500 * (1 + Dice.Below(4));
			break;
		case 1:
		{
			CraftSim::FCraftResult Work;
			Work.Finish = Dice.Unit();
			Work.OutputAmount = 1.f;
			Log += "banded " + std::to_string(static_cast<int>(CashSim::Band(Jar.Bricks, Tables(), Jar.Cash, Work))) + "; ";
			break;
		}
		default:
			Jar.Cash -= std::min<CashSim::FCents>(Jar.Cash, 1 + Dice.Below(20000));
			Log += "opened " + std::to_string(CashSim::OpenToPay(Jar.Bricks, Jar.Cash)) + "; ";
			break;
		}
		Log += std::to_string(CashSim::LooseCash(Jar.Cash, Jar.Bricks)) + " loose, " + SimTest::Num(CashSim::CountMinutes(Jar.Cash, Jar.Bricks, Tables())) + " minutes to count";
	}
}

namespace SimTest::PlayPreRolls
{
	using namespace SaveSim;

	inline const PreRollSim::FData& Tables()
	{
		static const SimTest::FPreRollDataLoad Loaded = SimTest::LoadPreRollData(DataFolder(), "FullDemo");
		return Loaded.Data;
	}

	inline const PlantSim::FRules& Biology()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded.RulesRow("Demo");
	}

	inline bool Reload(const PreRollSim::FPile& In, PreRollSim::FPile& Out)
	{
		std::string Problem;
		return ReadPreRolls(WritePreRolls(In), Out, Problem);
	}

	// Six more rolled from the worst buds there are, now and then moldy, or a few sold.
	inline void Step(PreRollSim::FPile& Pile, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		if (Dice.OneIn(3))
		{
			PlantSim::FBatch Buds; // dry, and from a plant nobody looked after
			Buds.Stage = PlantSim::EBatchStage::Curing;
			Buds.Moisture = 0.1f;
			Buds.DryGrams = 30.f;
			Buds.DryProgress = 1.f;
			Buds.DaysToDry = 1.f;
			Buds.DrySmoothnessScore = 0.f;
			Buds.MoldDays = Dice.OneIn(4) ? 2.f * Dice.Unit() : 0.f;
			CraftSim::FCraftResult Work;
			Work.Finish = Dice.Unit();
			Work.OutputAmount = 6.f;
			Log += "rolled " + std::to_string(static_cast<int>(PreRollSim::Roll(Pile, Tables(), Buds, Biology(), Work))) + "; ";
		}
		else if (Pile.Count > 0)
		{
			Pile.Count -= std::min(Pile.Count, 1 + Dice.Below(3));
			Log += Pile.Count > 0 ? "sold; " : "sold out; ";
		}
		Put(Log, "pile", Pile.Count, Pile.Safety);
	}
}

namespace SimTest::PlayPot
{
	using namespace SaveSim;

	struct FGenetics
	{
		SimTest::FPlantData Plants = SimTest::LoadPlantData(DataFolder() + "/Growing");
		SimTest::FGeneticsData Genes = SimTest::LoadGeneticsData(DataFolder(), Plants);
		PlantSim::FGeneticsRules Rules = Genes.RulesRow("Standard"); // the row where strains differ and the player can breed
		PlantSim::FRules PlantRules = Plants.RulesRow("Standard");
	};

	inline const FGenetics& Genetics()
	{
		static const FGenetics Loaded;
		return Loaded;
	}

	// Closes and opens the game: what the save holds, with the strain row put back.
	inline bool Reload(const FPlantSave& In, FPlantSave& Out)
	{
		std::string Problem;
		if (!ReadPlant(WritePlant(In), Out, Problem))
		{
			return false;
		}
		PlantSim::RestoreLine(Out.Genes, Genetics().Genes.Line(Out.StrainRow));
		return true;
	}

	// An hour in a pot: water and food when it needs them, twelve-hour days once it has grown
	// enough, and pollen from a male next door a third of the way through flowering.
	inline void Step(FPlantSave& Pot, int Hour, std::string& Log)
	{
		const FGenetics& G = Genetics();
		if (Pot.Plant.Water < 0.35f)
		{
			PlantSim::Water(Pot.Plant, G.PlantRules, 0.8f);
		}
		if (Pot.Plant.Stage != PlantSim::EStage::Seed && Pot.Plant.Feed < 0.35f)
		{
			PlantSim::Feed(Pot.Plant, 0.3f);
		}
		const PlantSim::FStrain Strain = PlantSim::Express(Pot.Genes, G.Rules);
		const bool bLongDays = Pot.Plant.Stage < PlantSim::EStage::Vegetative
			|| (Pot.Plant.Stage == PlantSim::EStage::Vegetative && Pot.Plant.StageHours < Strain.VegDays * 24.f);
		PlantSim::FLamp Lamp;
		Lamp.LightOutput = Pot.LampLightOutput;
		Lamp.BestDistanceCm = Pot.LampBestDistanceCm;
		Lamp.BurnDistanceCm = Pot.LampBurnDistanceCm;
		const PlantSim::FLight Light = PlantSim::LightAtCanopy(Lamp, Hour % 24 < (bLongDays ? 18 : 12), Lamp.BestDistanceCm);
		Log += std::to_string(PlantSim::AdvanceGameHour(Pot.Plant, Strain, G.PlantRules, Light));
		if (!Pot.Genes.bSeeded && Pot.Plant.FlowerProgress > 0.33f)
		{
			PlantSim::FPlantGenes Male = PlantSim::SeedFromStrain(G.Genes.Line("RentParty"), G.Rules, 7);
			Male.Genome.bMale = true;
			PlantSim::FPlant Shedding;
			Shedding.Stage = PlantSim::EStage::Flowering;
			Shedding.FlowerProgress = 0.5f;
			Log += PlantSim::Pollinate(Pot.Genes, Pot.Plant, Male, Shedding, G.Rules) ? " pollinated" : " no pollen";
		}
		Log += " " + std::to_string(PlantSim::SeedCount(Pot.Genes, Pot.Plant, G.Rules)) + " seeds";
	}

	// The same pot in the hands of a breeder: cuttings from the mother until she is tired, one of
	// them planted in her place, and that one sprayed into growing pollen, so she seeds herself.
	inline void BreederStep(FPlantSave& Pot, int Hour, std::string& Log)
	{
		const FGenetics& G = Genetics();
		if (Hour % 4 == 0 && PlantSim::CanTakeClone(Pot.Genes, Pot.Plant, G.Rules))
		{
			const PlantSim::FPlantGenes Clone = PlantSim::TakeClone(Pot.Genes, G.Rules);
			Put(Log, "cutting", Clone.CloneVigor, Pot.Genes.MotherFatigue);
			if (Hour == 180)
			{
				Pot.Genes = Clone;
				Pot.Plant = PlantSim::NewPlant(G.PlantRules);
			}
		}
		if (Pot.Genes.bClone && PlantSim::ReverseSex(Pot.Genes, Pot.Plant, G.Rules))
		{
			Log += "sprayed ";
		}
		if (Pot.Genes.bSexReversed)
		{
			const PlantSim::FPlantGenes Father = Pot.Genes;
			Log += PlantSim::Pollinate(Pot.Genes, Pot.Plant, Father, Pot.Plant, G.Rules) ? "seeded herself " : "";
		}
		PlantSim::RestMother(Pot.Genes, G.Rules, G.PlantRules.BiologySpeed);
		Step(Pot, Hour, Log);
	}

	inline FPlantSave NewPot(const std::string& Strain)
	{
		const FGenetics& G = Genetics();
		FPlantSave Pot = SimTest::SaveSample::Pot();
		Pot.StrainRow = Strain;
		Pot.RulesRow = "Standard";
		Pot.Plant = PlantSim::NewPlant(G.PlantRules);
		Pot.Genes = PlantSim::SeedFromStrain(G.Genes.Line(Strain), G.Rules, 42);
		Pot.Genes.Genome.bMale = false;
		return Pot;
	}
}

namespace SimTest::PlayBank
{
	using namespace LaunderingSim;
	using SaveSim::ReadBank;
	using SaveSim::WriteBank;

	inline const FSetup& Tables()
	{
		return SimTest::SaveTables().Money.Setup;
	}

	inline bool Reload(const FMoney& In, FMoney& Out)
	{
		std::string Problem;
		return ReadBank(WriteBank(In, Tables()), Tables(), Out, Problem);
	}

	// Some hours pass, and then one thing happens with the money: often sensible, sometimes
	// greedy, so the bank, the sellers and the books all have something to write down.
	inline void Step(FMoney& Money, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		FSignals Signals;
		FEvents Events;
		AdvanceTo(Money, Tables(), Money.Minute + 30 + Dice.Below(1800), Signals, Events);
		const int Front = Money.Fronts.empty() ? 0 : Dice.Below(static_cast<int>(Money.Fronts.size()));
		int Bought = -1;
		EResult Result = EResult::Done;
		switch (Dice.Below(9))
		{
		case 0:
			Result = DepositCash(Money, Tables(), 100 * (1 + Dice.Below(9900)), Signals);
			break;
		case 1:
			Result = DepositCash(Money, Tables(), 100 * (9000 + Dice.Below(3000)), Signals);
			break;
		case 2:
			Result = PayCash(Money, Tables(), { 100 * (1 + Dice.Below(12000)), Dice.Below(4) - 1, !Dice.OneIn(3), Dice.OneIn(2) }, Signals);
			break;
		case 3:
			Result = Money.Fronts.size() < 3 ? (Dice.OneIn(2) ? BuyFront(Money, Tables(), 0, Bought) : BuyFrontOnTerms(Money, Tables(), 0, Bought)) : PayFromBank(Money, Tables(), 100 * Dice.Below(500));
			break;
		case 4:
			Result = SetOpenHours(Money, Tables(), Front, 40 + Dice.Below(80));
			break;
		case 5:
			Result = BuyMachines(Money, Tables(), Front, 1 + Dice.Below(3));
			break;
		case 6:
			Result = BuySupplies(Money, Tables(), Front, 100 * (1 + Dice.Below(200)));
			break;
		case 7:
			Result = RecordRealSales(Money, Tables(), Front, 100 * (1 + Dice.Below(3000)));
			if (Dice.OneIn(4))
			{
				SetShop(Money, Tables(), Front, Dice.Below(30), static_cast<float>(Dice.Below(10)), 100 * Dice.Below(20));
			}
			break;
		default:
			Result = PutCashThroughTill(Money, Tables(), Front, 100 * (1 + Dice.Below(4000)));
			break;
		}
		Put(Log, "step", static_cast<int>(Result), Bought, Money.Minute, Money.Bank);
		for (const FSignal& Signal : Signals)
		{
			Put(Log, SignalNames[static_cast<int>(Signal.Signal)], Signal.Minute, Signal.Size, Signal.AmountCents, static_cast<int>(Signal.Link), Signal.LinkId);
		}
		for (const FEvent& Event : Events)
		{
			Put(Log, "books", static_cast<int>(Event.Type), Event.Minute, Event.Front, Event.Amount);
		}
		const FCoverMeter Cover = CoverMeter(Money, Tables());
		Put(Log, "cover", Cover.Explained, Cover.Visible, Cover.Gap, static_cast<int>(Cover.Band), FrontLimit(Money, Tables(), Front).Room);
	}

	inline FMoney Start()
	{
		FMoney Money = NewMoney(Tables(), 7 * 60);
		Money.Bank = 100000000; // enough to buy a front with
		return Money;
	}
}

namespace SimTest::PlayCrew
{
	using namespace CrewSim;
	using SaveSim::ReadCrew;
	using SaveSim::WriteCrew;

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Crew.Data;
	}

	inline const std::vector<std::string>& Names()
	{
		return SimTest::SaveTables().Crew.HireNames;
	}

	inline bool Reload(const FCrew& In, FCrew& Out)
	{
		std::string Problem;
		return ReadCrew(WriteCrew(In, Names()), Names(), Out, Problem);
	}

	// Up to a day passes, and then the player does one thing with one of their people.
	inline void Step(FCrew& Crew, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		FEvents Events;
		FSignals Signals;
		if (Dice.OneIn(10))
		{
			Crew.PolicePressure = 0.6f * Dice.Unit();
			Crew.bBossAway = Dice.OneIn(5);
		}
		AdvanceTo(Crew, Tables(), Crew.Minute + 60 + Dice.Below(1440), Events, Signals);

		// Someone by their place in the crew, so both runs pick the same person.
		std::vector<int> People;
		for (const FWorker& Worker : Crew.Workers)
		{
			if (Worker.Status == EStatus::Working || Worker.Status == EStatus::Held)
			{
				People.push_back(Worker.Id);
			}
		}
		const int Someone = People.empty() ? 0 : People[static_cast<std::size_t>(Dice.Below(static_cast<int>(People.size())))];
		const std::uint32_t Post = 40 + static_cast<std::uint32_t>(Dice.Below(4));
		int Hired = 0;
		bool bYes = false;
		FCents Paid = 0;
		FCents Tax = 0;
		EResult Result = EResult::Done;
		const int Choice = People.size() < 4 ? 0 : Dice.Below(18);
		switch (Choice)
		{
		case 0:
			Result = Hire(Crew, Tables(), Dice.Below(Tables().HireCount), static_cast<std::uint8_t>(Dice.Below(4)), Post, Dice.OneIn(8) ? 0 : 1000000, Hired);
			break;
		case 1:
			Result = Dice.OneIn(4) ? Fire(Crew, Tables(), Someone, 10000 * Dice.Below(10), Events) : EResult::Done;
			break;
		case 2:
			Result = Promote(Crew, Tables(), Someone);
			break;
		case 3:
			Result = SetWage(Crew, Tables(), Someone, 100 * (50 + Dice.Below(200)));
			break;
		case 4:
			Result = SetSchedule(Crew, Tables(), Someone, Dice.Below(24), static_cast<std::uint8_t>(1 + Dice.Below(127)));
			break;
		case 5:
			Result = SetPost(Crew, Tables(), Someone, Post);
			break;
		case 6:
			Result = SetWork(Crew, Tables(), Someone, 100.f * Dice.Unit() - 20.f);
			break;
		case 7:
			Result = SetQuietWorkers(Crew, Tables(), Post, 1 + Dice.Below(4));
			break;
		case 8:
			Result = Meet(Crew, Tables(), Someone, Dice.Below(4));
			break;
		case 9:
			Result = Teach(Crew, Tables(), Someone, 50.f * Dice.Unit());
			break;
		case 10:
			Result = HelpOut(Crew, Tables(), Someone);
			break;
		case 11:
			Result = Confront(Crew, Tables(), Someone, bYes);
			break;
		case 12:
		{
			const FCount Count = CountStock(Crew, Tables(), Someone);
			Put(Log, "count", static_cast<int>(Count.Result), Count.Handled, Count.Short, Count.ShortPercent);
			break;
		}
		case 13:
			Result = Dice.OneIn(3) ? ArrestWorker(Crew, Tables(), Someone, Dice.Below(9), 30.f * Dice.Unit(), Events, Signals) : PostBail(Crew, Tables(), Someone, Events);
			break;
		case 14:
			Put(Log, "raid", Dice.OneIn(3) ? RaidPost(Crew, Tables(), Post, Events, Signals) : -1);
			break;
		case 15:
			Result = PayLawyer(Crew, Tables(), Someone);
			break;
		case 16:
			Result = OfferFromRival(Crew, Tables(), Someone, 100 * (200 + Dice.Below(2000)), bYes, Events);
			break;
		default:
			Put(Log, "caught", Dice.OneIn(8) ? BossCaught(Crew, Tables(), 60.f, Events) : -1);
			break;
		}
		if (Dice.OneIn(2))
		{
			for (const int Id : People)
			{
				FCents TheirPay = 0;
				FCents TheirTax = 0;
				Pay(Crew, Tables(), Id, 100000, Dice.OneIn(3) ? EPay::Payroll : EPay::Cash, TheirPay, TheirTax);
				Paid += TheirPay;
				Tax += TheirTax;
			}
		}
		Put(Log, "step", Choice, static_cast<int>(Result), Hired, bYes, Paid, Tax, Crew.Minute, WeeklyWages(Crew), TurfPresence(Crew, Tables(), Post));
		for (const FEvent& Event : Events)
		{
			Put(Log, "event", static_cast<int>(Event.Type), Event.Minute, Event.Worker, static_cast<int>(Event.Role), Event.Post, Event.Amount, Event.Lost,
				Event.Cents, Event.Mistake, Event.HeatEvent, Event.HeatTimes, static_cast<int>(Event.Reason), Event.bEarly);
		}
		for (const FSignal& Signal : Signals)
		{
			Put(Log, SignalNames[static_cast<int>(Signal.Signal)], Signal.Minute, Signal.Size, Signal.Grams, Signal.Worker, Signal.Post, Signal.Met,
				Signal.bInside, Signal.bOnPayroll);
		}
	}
}

namespace SimTest::PlayCase
{
	using namespace CaseSim;
	using SaveSim::ReadCase;
	using SaveSim::WriteCase;

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Case.Data;
	}

	inline bool Reload(const FCase& In, FCase& Out)
	{
		std::string Problem;
		return ReadCase(WriteCase(In), Out, Problem);
	}

	inline void PutRuling(std::string& Log, const FRuling& Ruling)
	{
		Put(Log, "ruling", static_cast<int>(Ruling.Type), static_cast<int>(Ruling.Result), static_cast<int>(Ruling.Reason), Ruling.Strength, Ruling.Needed,
			Ruling.Sources, Ruling.MinSources, Ruling.ItemCount);
		for (int Index = 0; Index < Ruling.ItemCount; ++Index)
		{
			Put(Log, "on", Ruling.Items[Index], Ruling.Weights[Index]);
		}
	}

	// A few hours pass, and then police learn something, look somewhere, or make an arrest.
	inline void Step(FCase& Case, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		const FLink Suspect = { ELinkKind::Person, 1 };
		const FLink Home = { ELinkKind::Place, 41 };
		const FLink Elsewhere = { ELinkKind::Place, 50u + static_cast<std::uint32_t>(Dice.Below(3)) };
		bool bServe = false;
		for (int Hour = Dice.Below(8); Hour > 0; --Hour)
		{
			const FHourReport Report = AdvanceGameHour(Case, Tables());
			Put(Log, "hour", Report.Strength, static_cast<int>(Report.Line), static_cast<int>(Report.State), Report.bCaseOpened, Report.bCaseWentCold,
				Report.Confirmed, Report.LabResults, Report.bServeWarrant);
			for (int Index = 0; Index < Report.RulingCount; ++Index)
			{
				PutRuling(Log, Report.Rulings[Index]);
			}
			bServe = bServe || Report.bServeWarrant;
		}
		// Heat only ever grows during a run, and starts over with the next one, every 400 steps.
		float Heat[HeatSim::EventCount] = {};
		for (int Event = 0; Event < HeatSim::EventCount; ++Event)
		{
			Heat[Event] = 0.5f * static_cast<float>((Number % 400) / (Event + 5));
		}
		Put(Log, "heat", SyncHeat(Case, Tables(), Heat, Home));

		int Item = 0;
		const int Choice = bServe ? 6 : Dice.Below(12);
		switch (Choice)
		{
		case 0:
			Item = RecordMoneySignal(Case, Tables(), static_cast<EMoneySignal>(Dice.Below(LaunderingSim::SignalCount)), 0.2f + Dice.Unit(),
				1000 * Dice.Below(2000), Dice.OneIn(2) ? Suspect : FrontLink(Dice.Below(2)), Case.Minute);
			break;
		case 1:
		{
			CrewSim::FSignal Signal;
			Signal.Signal = static_cast<CrewSim::ESignal>(Dice.Below(CrewSim::SignalCount));
			Signal.Minute = Case.Minute;
			Signal.Size = Dice.Unit();
			Signal.Grams = 20.f * Dice.Unit();
			Signal.Worker = 1 + Dice.Below(4);
			Signal.Post = 41;
			Signal.Met = static_cast<std::uint8_t>(Dice.Below(2));
			Signal.bInside = Dice.OneIn(2);
			Signal.bOnPayroll = Dice.OneIn(3);
			Item = RecordCrewSignals(Case, Tables(), &Signal, 1, 0);
			break;
		}
		case 2:
			Item = RecordUndercoverBuy(Case, Tables(), 3.5f + Dice.Unit(), 4000 + Dice.Below(2000), Home);
			break;
		case 3:
			Item = RecordEvidence(Case, Tables(), static_cast<EEvidence>(Dice.Below(EvidenceCount)), 0.5f + Dice.Unit(), Dice.OneIn(2) ? Home : Elsewhere,
				static_cast<EBasis>(Dice.Below(static_cast<int>(EBasis::Count))), Dice.OneIn(3) ? Case.NextItemId - 1 - Dice.Below(5) : 0);
			break;
		case 4:
			if (Dice.OneIn(6))
			{
				TieLink(Case, Elsewhere);
			}
			break;
		case 5:
		{
			const EWarrant Type = static_cast<EWarrant>(Dice.Below(WarrantCount));
			int Items[MaxAffidavitItems] = {};
			const int Count = BuildAffidavit(Case, Tables(), Type, Home, Items, MaxAffidavitItems);
			PutRuling(Log, RequestWarrant(Case, Tables(), Type, Items, Count, Home));
			break;
		}
		case 6:
			if (bServe || Dice.OneIn(8))
			{
				FSearch Search;
				Search.Basis = bServe ? EBasis::Warrant : static_cast<EBasis>(Dice.Below(static_cast<int>(EBasis::Count)));
				Search.Place = Home;
				Search.ProductGrams = Dice.OneIn(3) ? 0.f : 40.f * Dice.Unit();
				Search.CashCents = Dice.OneIn(2) ? 0 : 100 * Dice.Below(5000);
				Search.bPhoneFound = Dice.OneIn(3);
				Search.bPackagingFound = Dice.OneIn(3);
				const FSearchResult Result = ResolveSearch(Case, Tables(), Search);
				Put(Log, "search", Result.SearchItem, Result.FoundCount, Result.Found[0], Result.bUsedWarrant, Result.bThrownOut, Result.bEmpty, Result.bCanArrest);
			}
			break;
		case 7:
			if (Dice.OneIn(10))
			{
				const FArrestReport Report = Arrest(Case, Tables());
				Put(Log, "arrest", Report.CaseNumber, Report.bHeld, Report.Strength, Report.ChargeCount, Report.BailCents, Report.CashSeizedCents,
					Report.AssetsMarkedCents, Report.GramsSeized, Report.GramsBought, Report.TopCount, Report.bByWarrant, Report.ChallengeableCount,
					Report.ItemsToCourt, Report.PriorArrests);
				PutRuling(Log, Report.Warrant);
				for (const int Faded : Report.FadedAway)
				{
					Put(Log, "faded", Faded);
				}
			}
			break;
		case 8:
			if (Case.ItemCount > 0)
			{
				// A lawyer goes for the weakest item: one with a gap in its chain of custody, if there is one.
				Item = Case.Items[Dice.Below(Case.ItemCount)].Id;
				for (int Index = 0; Index < Case.ItemCount; ++Index)
				{
					if (Case.Items[Index].Custody == ECustody::Gap && Case.Items[Index].Excluded == EExclusion::None)
					{
						Item = Case.Items[Index].Id;
						break;
					}
				}
				Put(Log, "challenge", static_cast<int>(ChallengeItem(Case, Tables(), Item)));
			}
			break;
		case 9:
		{
			// What the bank hands over in one go: a report about the player and a front that doesn't add up.
			LaunderingSim::FSignal Signals[2];
			Signals[0].Signal = static_cast<LaunderingSim::ESignal>(Dice.Below(LaunderingSim::SignalCount));
			Signals[0].Minute = Case.Minute;
			Signals[0].AmountCents = 1000 * Dice.Below(2000);
			Signals[1].Signal = LaunderingSim::ESignal::FrontDoesntAddUp;
			Signals[1].Minute = Case.Minute;
			Signals[1].Size = Dice.Unit();
			Signals[1].AmountCents = 1000 * Dice.Below(500);
			Signals[1].Link = LaunderingSim::ELink::Front;
			Signals[1].LinkId = Dice.Below(2);
			Item = RecordMoneySignals(Case, Tables(), Signals, 2);
			break;
		}
		default:
			break;
		}
		const FBreakdown Split = Breakdown(Case, Tables());
		Put(Log, "step", Choice, Item, Case.Minute, Case.ItemCount, Split.Total, Split.Sources, Split.CorroborationTimes, Case.CaseNumber);
	}

	inline FCase Start()
	{
		return NewCase(Tables(), 2024, { ELinkKind::Person, 1 }, { ELinkKind::Place, 41 }, 7 * 60);
	}
}

namespace SimTest::PlayRoad
{
	using namespace RoadSim;
	using SaveSim::ReadRoad;
	using SaveSim::WriteRoad;

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Road.Data;
	}

	inline const SaveSim::FRoadNames& Names()
	{
		return SimTest::SaveTables().RoadNames;
	}

	inline bool Reload(const FRoad& In, FRoad& Out)
	{
		std::string Problem;
		return ReadRoad(WriteRoad(In, Names()), Names(), Out, Problem);
	}

	inline void PutEnd(std::string& Log, const FStopEnd& End)
	{
		Put(Log, "stop ends", End.bOver, static_cast<int>(End.Reason), End.OnTicket, End.Ticket, End.bWarning, End.Vehicle, End.bPlateRun, End.bPattedDown,
			static_cast<int>(End.Search), End.FoundIn, End.Grams, End.Cash, End.bLosesCar, End.bPassed, End.bClears, End.Minutes);
	}

	// Some minutes pass, and then one of two players does the next thing: an order comes in, a
	// drive, a door, a patrol car, an answer to the officer.
	inline void Step(FRoad& Road, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		FEvents Events;
		AdvanceTo(Road, Tables(), Road.Minute + Dice.Below(90), Events);
		const int Player = Dice.Below(2);
		FTraveler& Traveler = Road.Travelers[Player];
		int Cars[MaxVehicles] = {};
		int CarCount = 0;
		for (const FVehicle& Vehicle : Road.Vehicles)
		{
			if (Vehicle.Id > 0)
			{
				Cars[CarCount++] = Vehicle.Id;
			}
		}
		const int Car = CarCount > 0 ? Cars[Dice.Below(CarCount)] : 0;
		FLoad Load; // the same through a whole stop, as the server keeps it
		Load.At[static_cast<int>(EPlace::OnYou)].Grams = 4.f * static_cast<float>(Traveler.Handed % 3);
		int Choice = CarCount < 2 ? 0 : 1 + Dice.Below(10);
		int Result = 0;
		if (Traveler.Stop.Step != EStep::None)
		{
			Choice = 20;
			FStopEnd End;
			if (Traveler.Stop.Step == EStep::Window)
			{
				Result = static_cast<int>(OfficerArrives(Road, Tables(), Player, Load, Dice.OneIn(3), End));
			}
			else
			{
				// Any answer to the question the officer asked.
				const EQuestion Asked = Traveler.Stop.Step == EStep::Why ? EQuestion::Why : Traveler.Stop.Step == EStep::Where ? EQuestion::Where : EQuestion::Look;
				int Row = Dice.Below(Tables().AnswerCount);
				while (Tables().Answers[Row].Question != Asked || !Tables().Answers[Row].bActive)
				{
					Row = (Row + 1) % Tables().AnswerCount;
				}
				Result = static_cast<int>(Answer(Road, Tables(), Player, Row, static_cast<EReason>(Dice.Below(ReasonCount)), 10, Load, End));
			}
			PutEnd(Log, End);
		}
		switch (Choice)
		{
		case 0:
		{
			int Bought = 0;
			Result = static_cast<int>(AddVehicle(Road, Tables(), Player, Dice.Below(Tables().VehicleCount), Bought));
			Put(Log, "bought", Bought);
			break;
		}
		case 1:
		case 2:
		{
			// The selling model numbers its orders up, and so does the script.
			const int Customers = static_cast<int>(Names().Customers.size());
			Result = static_cast<int>(AddDelivery(Road, Tables(), Number, Dice.Below(Customers), 60 + static_cast<std::uint32_t>(Dice.Below(5)),
				Road.Minute + Dice.Below(400), 0.5f + 2.f * Dice.Unit()));
			break;
		}
		case 3:
			Result = static_cast<int>(LeaveHome(Road, Tables(), Player));
			break;
		case 4:
		{
			const FRunEnd End = ComeHome(Road, Tables(), Player, Dice.OneIn(9));
			Put(Log, "home", static_cast<int>(End.Result), End.Minutes, End.Handed, End.Late, End.Stops, End.bDrove, End.bClean);
			break;
		}
		case 5:
		case 6:
			Result = static_cast<int>(Drive(Road, Tables(), Player, Car, 40000.f * Dice.Unit(), Events));
			break;
		case 7:
			for (const FDelivery& Delivery : Road.Deliveries)
			{
				if (Delivery.State == EDelivery::Waiting)
				{
					const int Order = Delivery.Order;
					EArrival Arrival = EArrival::Count;
					if (Dice.OneIn(6))
					{
						CallOff(Road, Tables(), Order, Arrival);
					}
					else
					{
						Arrival = HandOver(Road, Tables(), Player, Order, Dice.OneIn(4) ? 1 - Player : -1);
					}
					Put(Log, "door", Order, static_cast<int>(Arrival));
					break;
				}
			}
			break;
		case 8:
		{
			FCents Cost = 0;
			int Minutes = 0;
			const std::uint32_t Wrong = WrongWith(Road, Tables(), Car);
			for (int Reason = 0; Reason < ReasonCount && Dice.OneIn(2); ++Reason)
			{
				if (Wrong & Bit(static_cast<EReason>(Reason)))
				{
					Result = static_cast<int>(Fix(Road, Tables(), Player, Car, static_cast<EReason>(Reason), Cost, Minutes));
					Put(Log, "fixed", Reason, Cost, Minutes);
				}
			}
			break;
		}
		case 9:
		case 10:
		{
			FSeen Seen;
			Seen.Vehicle = Car;
			Seen.bLightsOn = !Dice.OneIn(5);
			Seen.bPhoneInHand = Dice.OneIn(4);
			Seen.bSpeeding = Dice.OneIn(4);
			Seen.bSuspect = Dice.OneIn(4);
			Seen.bCarKnown = Dice.OneIn(3);
			Put(Log, "patrol", ReasonsNow(Road, Tables(), Player, Seen), MeetPatrol(Road, Tables(), Player, Seen));
			if (Dice.OneIn(60))
			{
				Result = static_cast<int>(RemoveVehicle(Road, Tables(), Car));
			}
			break;
		}
		default:
			break;
		}
		Put(Log, "step", Choice, Player, Result, Road.Minute, WaitingCount(Road), WrongWith(Road, Tables(), Car));
		for (const FEvent& Event : Events)
		{
			Put(Log, "event", static_cast<int>(Event.Type), Event.Minute, Event.Order, Event.Customer, Event.Vehicle, static_cast<int>(Event.Reason));
		}
	}
}

namespace SimTest::PlayRivals
{
	using namespace RivalSim;
	using SaveSim::ReadRivals;
	using SaveSim::WriteRivals;

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Rivals.Data;
	}

	inline const SaveSim::FRivalNames& Names()
	{
		return SimTest::SaveTables().RivalNames;
	}

	inline bool Reload(const FRivals& In, FRivals& Out)
	{
		std::string Problem;
		return ReadRivals(WriteRivals(In, Names()), Names(), Out, Problem);
	}

	// Some hours pass on the street, and then the next thing happens: sales, a visit that goes
	// well or badly, the deal, a move of your own, a question to the notebook. Sales come and
	// go in waves of a few hundred steps, so grudges rise and settle, and deals are kept and broken.
	inline void Step(FRivals& Rivals, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		FEvents Events;
		FAround Around;
		Around.PlayersOnline = 1 + Dice.Below(4);
		for (int Customer = 0; Customer < 3; ++Customer)
		{
			const FTie* const Tie = FindTie(Rivals, Customer);
			if (Tie == nullptr || !Tie->bAway)
			{
				// The last of them is on your side whatever happens.
				const float Trust = Customer == 2 ? 80.f : static_cast<float>(Dice.Below(101));
				Around.Regulars.push_back({ Customer, Customer % Tables().BlockCount, Trust, 0.125f * static_cast<float>(Customer) });
			}
		}
		AdvanceTo(Rivals, Tables(), Around, Rivals.Minute + Dice.Below(700), Events);
		const bool bBusy = (Number / 300) % 3 != 2;
		const int Block = Dice.Below(Tables().BlockCount);
		const int Choice = Dice.Below(16);
		int Result = 0;
		FCents Cost = 0;
		switch (Choice)
		{
		case 0:
			Result = static_cast<int>(TakeNewCustomers(Rivals, Tables(), !Dice.OneIn(3)));
			break;
		case 1:
			Result = static_cast<int>(SignDeal(Rivals, Tables(), Around.PlayersOnline, 1 + Dice.Below(2), Cost, Events));
			break;
		case 2:
			Result = Dice.OneIn(20) ? static_cast<int>(BreakDeal(Rivals, Tables(), Events)) : static_cast<int>(RenewDeal(Rivals, Tables(), Dice.OneIn(3)));
			break;
		case 3:
			Result = Dice.OneIn(8) ? static_cast<int>(AskForSitDown(Rivals, Tables())) : -1;
			break;
		case 4:
			Result = Dice.OneIn(2) ? static_cast<int>(MakeMove(Rivals, Tables(), static_cast<EMove>(Dice.Below(MoveCount)), Block, Cost, Events)) : -1;
			break;
		case 5:
			Result = NewcomerPicksYou(Rivals, Tables(), Block) ? 1 : 0;
			break;
		case 6:
			if (Dice.OneIn(6))
			{
				AfterLoading(Rivals, Tables());
			}
			break;
		case 7:
		case 8:
		case 9:
		{
			FVisit Visit;
			Visit.How = Dice.OneIn(5) ? static_cast<EVisit>(Dice.Below(static_cast<int>(EVisit::Count))) : EVisit::Good;
			Visit.Customer = Dice.Below(4) - 1;
			Visit.Block = Block;
			Visit.Trust = static_cast<float>(Dice.Below(101));
			Result = static_cast<int>(RecordVisit(Rivals, Tables(), Visit, Events));
			break;
		}
		default:
			if (bBusy)
			{
				// A run that brings in a few days of what the block spends.
				const FCents Usual = Tables().Blocks[Block].DemandPerWeek * (1 + Dice.Below(5)) / DaysPerWeek;
				Result = static_cast<int>(RecordSale(Rivals, Tables(), Block, Usual * (80 + Dice.Below(50)) / 100, Usual));
			}
			break;
		}
		const FBlockPage Page = BlockPage(Rivals, Tables(), Block);
		Put(Log, "step", Choice, Result, Cost, Rivals.Minute, static_cast<int>(Rivals.Step), Rivals.Grudge, Rivals.Respect, SalesShareOfAll(Rivals, Tables()),
			Turf(Rivals, Tables(), Block), CustomersOn(Rivals, Tables(), Block), static_cast<int>(Page.Whose), static_cast<int>(Page.Yours), static_cast<int>(Page.Theirs));
		for (const FEvent& Event : Events)
		{
			Put(Log, "event", static_cast<int>(Event.Type), Event.Minute, static_cast<int>(Event.Step), static_cast<int>(Event.Level), static_cast<int>(Event.Move),
				Event.Block, Event.Customer, Event.At, Event.Days, Event.bByThem);
		}
	}
}

namespace SimTest::PlayCustody
{
	using namespace CustodySim;
	using SaveSim::ReadCustody;
	using SaveSim::WriteCustody;

	// An arrest and the case file it came from. A ruling changes both, so they're saved together.
	struct FArrest
	{
		CaseSim::FCase Case;
		FCustody Custody;
		FCents Cash = 0; // the player's, whatever holds it
	};

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Custody.Data;
	}

	inline const SaveSim::FCustodyNames& Names()
	{
		return SimTest::SaveTables().CustodyNames;
	}

	inline bool Reload(const FArrest& In, FArrest& Out)
	{
		std::string Problem;
		Out.Cash = In.Cash;
		return ReadCustody(WriteCustody(In.Custody, Names()), Names(), Out.Custody, Problem) && PlayCase::Reload(In.Case, Out.Case);
	}

	inline FArrest With(const FCustody& Custody)
	{
		FArrest Arrest;
		Arrest.Case = CaseSim::NewCase(PlayCase::Tables(), 2024, { CaseSim::ELinkKind::Person, 1 }, { CaseSim::ELinkKind::Place, 41 }, Custody.Minute);
		Arrest.Custody = Custody;
		Arrest.Cash = 500000;
		return Arrest;
	}

	inline FArrest Start()
	{
		return With(NewCustody(2024, 7 * 60));
	}

	// Some hours pass, and then the player does the next thing: sells to the wrong person, gets
	// booked, answers questions, picks a way out, works on the case, breaks a rule, goes to court.
	inline void Step(FArrest& Arrest, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		const CaseSim::FLink Home = { CaseSim::ELinkKind::Place, 41 };
		FCustody& Custody = Arrest.Custody;
		const FFile File{ Arrest.Case, PlayCase::Tables() };
		// A new player every 400 steps: one who does as they're told, one who forgets the day, and
		// one who doesn't care.
		if (Number % 400 == 0)
		{
			const FMinute Now = Custody.Minute;
			Arrest = With(NewCustody(static_cast<std::uint64_t>(Number), Now));
		}
		const int Kind = Number / 400 % 3;
		const bool bCareful = Kind != 2;
		const auto KeepTheRules = [&]
		{
			for (int Duty = 0; Duty < RuleCount; ++Duty)
			{
				Put(Log, "duty", static_cast<int>(KeepDuty(Custody, Tables(), static_cast<ERule>(Duty))));
			}
			Put(Log, "answered", static_cast<int>(AnswerBondCall(Custody)));
		};
		FEvents Events;
		for (int Hour = Dice.Below(7); Hour > 0; --Hour)
		{
			const CaseSim::FHourReport Report = CaseSim::AdvanceGameHour(Arrest.Case, PlayCase::Tables());
			Put(Log, "hour", Report.Strength, Report.bServeWarrant);
			AdvanceTo(Custody, File, Tables(), Arrest.Case.Minute, Arrest.Cash, Events);
			if (bCareful)
			{
				KeepTheRules();
				if (Kind == 0 && Custody.Phase == EPhase::OnBail && Dice.OneIn(3))
				{
					Put(Log, "came", static_cast<int>(ArriveAtCourt(Custody, File, Tables(), Arrest.Cash, Events)));
				}
			}
		}
		const FHelpers Helpers = { Dice.OneIn(2), Dice.OneIn(4), Dice.OneIn(2) };
		int Choice = 0;
		int Result = 0;
		switch (Custody.Phase)
		{
		case EPhase::Booked:
			Choice = 10 + Dice.Below(9);
			switch (Choice)
			{
			case 10: Result = static_cast<int>(TakePhoto(Custody, static_cast<EFace>(1 + Dice.Below(static_cast<int>(EFace::Count) - 1)))); break;
			case 11: Result = static_cast<int>(AnswerQuestion(Custody, static_cast<EAnswer>(Dice.Below(static_cast<int>(EAnswer::Count))))); break;
			case 12: Result = static_cast<int>(MakeCall(Custody, Tables(), Dice.Below(Tables().CallCount), Helpers, Dice.OneIn(2), Arrest.Cash)); break;
			case 13: Result = static_cast<int>(GuessWhy(Custody, static_cast<EEvidence>(Dice.Below(EvidenceCount)))); break;
			case 14: Result = static_cast<int>(AskAbout(Custody, File, Tables(), static_cast<EEvidence>(Dice.Below(EvidenceCount)))); break;
			case 15: Result = static_cast<int>(HireLawyer(Custody, Tables(), Dice.Below(Tables().LawyerCount))); break;
			default: Result = static_cast<int>(ChooseRoute(Custody, File, Tables(), Dice.Below(Tables().RouteCount), Helpers, Arrest.Cash, Events)); break;
			}
			break;
		case EPhase::InCourt:
			Choice = 30 + Dice.Below(3);
			Result = static_cast<int>(Choice == 30 ? TakeDeal(Custody, File, Tables(), static_cast<EDeal>(Dice.Below(DealCount)), Arrest.Cash, Events)
				: Choice == 31 ? PleadGuilty(Custody, File, Tables(), Arrest.Cash, Events) : ProveIt(Custody, File, Tables(), Arrest.Cash, Events));
			break;
		default:
			Choice = Kind == 0 && Custody.Phase == EPhase::OnBail && !Dice.OneIn(8) ? 23 + Dice.Below(3) : 20 + Dice.Below(10);
			switch (Choice)
			{
			case 20:
				if (Kind != 0) // the careful player grows and never sells to a stranger, so a fine is in reach
				{
					CaseSim::RecordUndercoverBuy(Arrest.Case, PlayCase::Tables(), 3.5f, 4200, Home);
				}
				break;
			case 21:
				CaseSim::RecordEvidence(Arrest.Case, PlayCase::Tables(),
					Kind == 0 ? Dice.OneIn(2) ? EEvidence::GrowSeized : EEvidence::PlainView : static_cast<EEvidence>(Dice.Below(EvidenceCount)), 0.5f + Dice.Unit(),
					Home, CaseSim::EBasis::Report, 0);
				break;
			case 22:
				if (Dice.OneIn(Custody.Phase == EPhase::Free ? 1 : 25))
				{
					FPast Past;
					for (int Help = 1; Help < HelpCount; ++Help)
					{
						Past.bHelps[Help] = Dice.OneIn(2);
					}
					Past.Ties = Dice.Below(4);
					Past.Speakers = Dice.Below(3);
					Result = static_cast<int>(Book(Custody, File, Tables(), CaseSim::Arrest(Arrest.Case, PlayCase::Tables()), Past, Events));
				}
				break;
			case 23:
				// The first spot that takes any work, from somewhere in the list.
				for (int First = Dice.Below(EvidenceCount), Next = 0; Next < EvidenceCount; ++Next)
				{
					Result = static_cast<int>(WorkSpot(Custody, File, Tables(), static_cast<EEvidence>((First + Next) % EvidenceCount), Arrest.Cash));
					if (Result == static_cast<int>(EResult::Done))
					{
						break;
					}
				}
				break;
			case 24: Result = static_cast<int>(DoWork(Custody, Tables(), Dice.Below(Tables().WorkCount), Arrest.Cash)); break;
			case 25: KeepTheRules(); break;
			case 26: Result = Dice.OneIn(3) ? static_cast<int>(BreakRule(Custody, Tables(), static_cast<ERule>(Dice.Below(RuleCount)), Events)) : -1; break;
			case 27: Result = static_cast<int>(Dice.OneIn(2) ? PayBond(Custody, Arrest.Cash) : PayFine(Custody, 100 * Dice.Below(200), Arrest.Cash, Events)); break;
			case 28:
				RentWasPaid(Custody);
				Arrest.Cash += 20000; // the plants are doing fine
				break;
			default: Result = Kind != 1 ? static_cast<int>(ArriveAtCourt(Custody, File, Tables(), Arrest.Cash, Events)) : -1; break;
			}
			break;
		}
		Put(Log, "step", Choice, Result, static_cast<int>(Custody.Phase), Custody.Minute, Arrest.Cash, Custody.Terms.Strikes, JudgesView(Custody, Tables()).Points,
			GuiltyChance(Custody, File, Tables()), BailSheet(Custody, Tables()).Total, AppointmentsLeft(Custody, Tables()), QuestionsLeft(Custody, Tables()));
		for (const FEvent& Event : Events)
		{
			Put(Log, "event", static_cast<int>(Event.Type), Event.Minute, Event.Index, Event.Number, static_cast<int>(Event.Rule), static_cast<int>(Event.Kind),
				Event.Amount, Event.Before, Event.After, Event.bHelped, Event.bGuilty, static_cast<int>(Event.From), static_cast<int>(Event.To));
		}
	}
}

namespace SimTest::PlayProperty
{
	using namespace PropertySim;
	using SaveSim::ReadProperty;
	using SaveSim::WriteProperty;

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Property.Data;
	}

	inline const std::vector<std::string>& Names()
	{
		return SimTest::SaveTables().Property.PlaceNames;
	}

	inline bool Reload(const FProperty& In, FProperty& Out)
	{
		std::string Problem;
		return ReadProperty(WriteProperty(In, Names()), Names(), Out, Problem);
	}

	// Some days pass, and then somebody does the next thing: takes a place any way there is,
	// wires it, pays late or not at all, moves, sells, gets searched or goes away for a while.
	inline void Step(FProperty& Property, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		FEvents Events;
		AdvanceTo(Property, Tables(), Property.Minute + Dice.Below(4 * MinutesPerDay), Events);
		FStanding Standing;
		Standing.Customers = Dice.Below(60);
		Standing.Contacts = static_cast<std::uint8_t>(Dice.Below(8));
		Standing.Engineering = Dice.Below(9);
		const int Row = Dice.Below(static_cast<int>(Tables().Places.size()));
		// Mostly one of the places they have, or had.
		const int Known = Property.Places.empty() ? Row : Property.Places[static_cast<std::size_t>(Dice.Below(static_cast<int>(Property.Places.size())))].Row;
		const int Choice = Dice.Below(16);
		FQuote Bill;
		FCents Cents = 0;
		EMoney Money = EMoney::Either;
		EResult Result = EResult::Done;
		switch (Choice)
		{
		case 0:
		case 1:
		case 2:
			Result = Take(Property, Tables(), Standing, Row, static_cast<EDeal>(Dice.Below(static_cast<int>(EDeal::Count))), Bill);
			break;
		case 3:
		case 4:
			Result = Fit(Property, Tables(), Standing, Known, static_cast<ERoom>(Dice.Below(RoomCount)), Dice.OneIn(2), Bill);
			break;
		case 5:
			Result = MoveHome(Property, Tables(), Known);
			break;
		case 6:
			Result = Dice.OneIn(3) ? MoveOut(Property, Tables(), Known, Cents, Events) : EResult::Done;
			break;
		case 7:
			Result = Dice.OneIn(3) ? Sell(Property, Tables(), Known, Cents, Money, Events) : EResult::Done;
			break;
		case 8:
			Result = Dice.OneIn(3) ? Searched(Property, Tables(), Known, Dice.OneIn(2), Events) : EResult::Done;
			break;
		case 9:
			if (Dice.OneIn(8))
			{
				LockedUp(Property, Tables(), DayOf(Property.Minute) + Dice.Below(60), Dice.OneIn(3), Events);
			}
			else if (Dice.OneIn(3))
			{
				CameHome(Property, Tables());
			}
			break;
		case 10:
		case 11:
			RecordPay(Property, Tables(), 100 * Dice.Below(200000));
			break;
		default:
			Result = Pay(Property, Tables(), Known, Dice.OneIn(3) ? 100 * Dice.Below(300) : 100'000'000, Cents);
			break;
		}
		const FGives Gets = Gives(Property, Tables(), Known);
		Put(Log, "step", Choice, Row, Known, static_cast<int>(Result), Bill.Now, Cents, static_cast<int>(Money));
		Put(Log, "now", Property.Minute, HomeRow(Property, Tables()), PlacesHeld(Property, Tables()), BillsPerWeek(Property, Tables()), ProvenPerWeek(Property, Tables()),
			DaysLate(Property, Tables(), Known), Gets.PlantSpots, static_cast<int>(Gets.Rooms));
		for (const FEvent& Event : Events)
		{
			Put(Log, "event", static_cast<int>(Event.Type), Event.Minute, Event.Row, Event.Cents, Event.Day, static_cast<int>(Event.Why), static_cast<int>(Event.Money));
		}
	}

	inline FProperty Start() { return NewProperty(Tables(), 7 * 60); }
}

namespace SimTest::PlayFronts
{
	using namespace FrontSim;
	using SaveSim::ReadFronts;
	using SaveSim::WriteFronts;

	// The shops, and the books they run on.
	struct FBusiness
	{
		LaunderingSim::FMoney Money;
		FFronts Fronts;
	};

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Fronts.Data;
	}

	inline const SaveSim::FFrontNames& Names()
	{
		return SimTest::SaveTables().FrontNames;
	}

	inline bool Reload(const FBusiness& In, FBusiness& Out)
	{
		std::string Problem;
		return ReadFronts(WriteFronts(In.Fronts, Names()), Names(), Out.Fronts, Problem) && PlayBank::Reload(In.Money, Out.Money);
	}

	// These shops, with books for three fronts and money in the bank.
	inline FBusiness With(const FFronts& Fronts)
	{
		FBusiness Business;
		Business.Money = LaunderingSim::NewMoney(PlayBank::Tables(), Fronts.Minute);
		Business.Money.Bank = 100000000;
		int Fronted = 0; // books for the shops that are loaded
		for (const FShop& Shop : Fronts.Shops)
		{
			Fronted = std::max(Fronted, Shop.Front + 1);
		}
		for (int Front = 0, Bought = -1; Front < Fronted; ++Front)
		{
			LaunderingSim::BuyFront(Business.Money, PlayBank::Tables(), SimTest::SaveTables().Money.FrontType("Laundromat"), Bought);
		}
		Business.Fronts = Fronts;
		return Business;
	}

	// Some hours pass, and then somebody does the next thing in one of the shops: any chore, the
	// page with a sensible number or a greedy one, or an answer for Mr. Ledbetter.
	inline void Step(FBusiness& Business, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		FFronts& Fronts = Business.Fronts;
		const FWorld World{ Tables(), Business.Money, PlayBank::Tables() };
		LaunderingSim::FSignals Signals;
		LaunderingSim::FEvents Books;
		FEvents Events;
		FMinute Next = Fronts.Minute + 30 + Dice.Below(1200);
		if (Dice.OneIn(3))
		{
			Next = std::max(Next, Business.Money.NextBooksMinute - 60 * (1 + Dice.Below(15))); // the last day of the week
		}
		for (const FShop& Shop : Fronts.Shops)
		{
			const FMinute Comes = LaunderingSim::StartOfDay(Shop.Visit.Day) + Tables().Visit.VisitHour * 60 + Dice.Below(120);
			Next = Shop.Visit.Step == EVisitStep::Lettered && Comes > Fronts.Minute && !Dice.OneIn(4) ? std::min(Next, Comes) : Next;
		}
		AdvanceTo(Fronts, World, Next, Signals, Books, Events);
		const bool bDue = std::any_of(Fronts.Shops.begin(), Fronts.Shops.end(), [](const FShop& Each) { return Each.Visit.Step == EVisitStep::Lettered; });
		if (Dice.OneIn(bDue ? 4 : 40)) // the owner is picked up for a few days, or gets home
		{
			LockedUp(Fronts, Tables(), LaunderingSim::DayOf(Fronts.Minute) + Dice.Below(12), Events);
		}
		else if (Dice.OneIn(40))
		{
			CameHome(Fronts, Tables());
		}

		const FShop* const Shop = Fronts.Shops.empty() ? nullptr : &Fronts.Shops[static_cast<std::size_t>(Dice.Below(static_cast<int>(Fronts.Shops.size())))];
		const int Front = Shop ? Shop->Front : 0;
		const int Machine = Shop && !Shop->Broken.empty() ? Shop->Broken[static_cast<std::size_t>(Dice.Below(static_cast<int>(Shop->Broken.size())))].Machine : 0;
		const bool bRivals = Dice.OneIn(2);
		const int Choice = Dice.Below(15);
		int Found = -1;
		FCents Cents = 0;
		EWords Words = EWords::None;
		EAnswered Answered = EAnswered::Waiting;
		EResult Result = EResult::Done;
		switch (QuestionNow(Fronts, Front) >= 0 ? 15 : Choice)
		{
		case 0:
		{
			const int Type = SimTest::SaveTables().Money.FrontType("Laundromat");
			if (Fronts.Shops.size() == 1) // nobody sells a second on terms: this one is bought outright, and run like the first
			{
				int Bought = -1;
				if (LaunderingSim::BuyFront(Business.Money, PlayBank::Tables(), Type, Bought) == LaunderingSim::EResult::Done)
				{
					FShop Second = Fronts.Shops[0];
					Second.Front = Bought;
					Second.Visit = FVisit{};
					Fronts.Shops.push_back(Second);
				}
			}
			Result = Fronts.Shops.size() < 2 ? Buy(Fronts, World, Type, Found) : EResult::AlreadyYours;
			break;
		}
		case 1:
			Result = SayHello(Fronts, World, Front, Words);
			break;
		case 2:
			Result = Mop(Fronts, World, Front);
			break;
		case 3:
			Result = ClearLint(Fronts, World, Front, bRivals, Found);
			break;
		case 4:
			Result = FixMachine(Fronts, World, Front, Machine, bRivals, Cents, Found, Events);
			break;
		case 5:
			Result = Dice.OneIn(3) ? CallRepairman(Fronts, World, Front, Machine, Cents) : EResult::Done;
			break;
		case 6:
			for (int Regular = 0; Regular < static_cast<int>(Tables().Regulars.size()); ++Regular)
			{
				Result = IsIn(Fronts, World, Front, Regular) ? Fold(Fronts, World, Front, Regular, bRivals, Found) : Result;
			}
			break;
		case 7:
			Result = FillTable(Fronts, World, Front);
			break;
		case 8:
		case 9:
			for (int Find = 0; Find < static_cast<int>(Tables().Finds.size()); ++Find)
			{
				Result = Choice == 8 ? ReturnFind(Fronts, World, Front, Find, Events) : (Dice.OneIn(4) ? KeepFind(Fronts, World, Front, Find, Cents) : Result);
			}
			break;
		case 10:
			Result = Dice.OneIn(4) ? BuyUpgrade(Fronts, World, Front, Dice.Below(static_cast<int>(Tables().Upgrades.size()))) : EResult::Done;
			break;
		case 11:
			Result = PaySeller(Fronts, World, Front, 100 * Dice.Below(300), Cents, Events);
			break;
		case 15:
			Result = Answer(Fronts, World, Front, static_cast<EReply>(Dice.Below(3)), Answered, Signals, Events);
			break;
		default:
		{
			const FPage Page = PageOf(Fronts, World, Front, true);
			Result = WritePage(Fronts, World, Front, Dice.OneIn(2) ? Page.Line : Page.SoapFor, Dice.Below(Page.MostBoxes + 1));
			break;
		}
		}
		const FRoom Room = RoomOf(Fronts, World, Front);
		Put(Log, "step", Choice, static_cast<int>(Result), Found, Cents, static_cast<int>(Words), static_cast<int>(Answered), Fronts.Minute, Business.Money.Bank);
		Put(Log, "room", Room.People, Room.Working, Room.Free, Room.Pile, Room.OnTable, Room.Shine, NewsHeard(Fronts, Front), PageOf(Fronts, World, Front, true).Line);
		for (const LaunderingSim::FSignal& Signal : Signals)
		{
			Put(Log, LaunderingSim::SignalNames[static_cast<int>(Signal.Signal)], Signal.Minute, Signal.Size, Signal.AmountCents, Signal.LinkId);
		}
		for (const FEvent& Event : Events)
		{
			Put(Log, EventNames[static_cast<int>(Event.Type)], Event.Minute, Event.Front, Event.Index, Event.Count, Event.Cents, Event.Day, Event.bByYou, Event.bAudit);
		}
	}

	inline FBusiness Start() { return With(NewFronts(Tables(), 31, 7 * 60)); }
}

// The day's notes and the phone: texts that buzz, get picked up or lie there, a plant that is
// watered, burns, stretches and now and then dies, sales and the rent, and a night every so often.
namespace SimTest::PlayDay
{
	using namespace SaveSim;

	struct FTables
	{
		PlantSim::FStrain Strain;
		PlantSim::FRules Rules;
		PlantSim::FLamp Lamp;
		DaySim::FPhoneRules Phone;
		DaySim::FHours Hours;
		DaySim::FWindow Window;
		EconomySim::FSetup Selling;
	};

	inline const FTables& Tables()
	{
		static const FTables Loaded = []
		{
			FTables T;
			const SimTest::FCraftData Crafts = SimTest::LoadCraftData(DataFolder());
			const SimTest::FPlantData Plants = SimTest::LoadPlantData(DataFolder() + "/Growing");
			const auto Rule = [&Crafts](const char* Name) { return SimTest::FCraftData::Text(Crafts.GameRules, "VersionOne", Name); };
			const auto Gear = [&Crafts](const char* Name) { return SimTest::FCraftData::Number(Crafts.Equipment, "Lamp_GC75", Name); };
			T.Strain = Plants.Strain(Rule("StarterStrain"));
			T.Rules = Plants.RulesRow(Rule("PlantRules"));
			T.Lamp = { Gear("LightOutput"), Gear("BestDistanceCm"), Gear("BurnDistanceCm") };
			T.Phone = { std::atoi(Rule("PhoneRebuzzTimes").c_str()), static_cast<DaySim::FMinute>(std::atoi(Rule("PhoneRebuzzGameMinutes").c_str())) };
			T.Hours = { std::atoi(Rule("WakeUpHour").c_str()), std::atoi(Rule("NightStartHour").c_str()), std::atoi(Rule("PassOutHour").c_str()) };
			T.Window = { std::atoi(Rule("SunriseHour").c_str()), std::atoi(Rule("SunsetHour").c_str()) };
			T.Selling.Bills.push_back({ "Rent", 16000, 7, 7 });
			return T;
		}();
		return Loaded;
	}

	inline bool Reload(const FDaySave& In, FDaySave& Out)
	{
		std::string Problem;
		return ReadDay(WriteDay(In), Out, Problem);
	}

	// Twenty-four game minutes, so sixty of these are a day, and whatever the dice bring in them.
	inline void Step(FDaySave& Save, int Number, std::string& Log)
	{
		const FTables& T = Tables();
		FScriptDice Dice(Number);
		DaySim::FDay& Today = Save.Day;
		DaySim::FPhone& Phone = Save.Phone;
		const DaySim::FMinute Now = static_cast<DaySim::FMinute>(T.Hours.WakeUpHour) * 60 + static_cast<DaySim::FMinute>(Number) * 24;
		if (Dice.OneIn(6))
		{
			Put(Log, "text", DaySim::TextArrived(Phone, T.Phone, Now, Dice.OneIn(4)));
		}
		if (DaySim::BuzzesAgain(Phone, T.Phone, Now))
		{
			Put(Log, "again", Phone.BuzzesLeft, Phone.NextBuzz);
		}
		if (Dice.OneIn(25))
		{
			DaySim::PickedUp(Phone);
		}
		if (Dice.OneIn(15))
		{
			DaySim::ThreadRead(Phone, Dice.Below(3));
		}
		if (Dice.OneIn(40))
		{
			Put(Log, "woke", DaySim::WokeUp(Phone, T.Phone, Now));
		}
		if (Dice.OneIn(9))
		{
			DaySim::Watered(Today);
		}
		if (Dice.OneIn(300))
		{
			DaySim::SeedPlanted(Today);
		}
		DaySim::PlantHourPassed(Today, Dice.OneIn(200) ? PlantSim::Event::Died : PlantSim::Event::StageChanged);
		EconomySim::FEvent Event;
		Event.Type = Dice.OneIn(90) ? EconomySim::EEventType::BillPaid : EconomySim::EEventType::SaleCompleted;
		Event.BagLine = Dice.OneIn(30) ? EconomySim::ELine::LightBag : EconomySim::ELine::Thanks;
		if (Dice.OneIn(4))
		{
			DaySim::Heard(Today, Event);
		}
		Put(Log, "out", DaySim::PassesOut(Now, Today.WokeDay, T.Hours), Phone.bLit, Phone.BuzzesLeft);
		if (Now / 60 != (Now - 24) / 60)
		{
			const DaySim::FClosetHour Closet = DaySim::TakeHour(Save.Closet, Now, T.Window);
			Put(Log, "closet", Closet.bLampOn, Closet.bRoomLight);
		}
		if (Dice.OneIn(5))
		{
			DaySim::SetClosetDoor(Save.Closet, Dice.OneIn(2), Now, T.Window);
		}
		if (Dice.OneIn(5))
		{
			DaySim::SetRoomSwitch(Save.Closet, Dice.OneIn(2), Now, T.Window);
		}
		if (Dice.OneIn(100))
		{
			const int OnHour = Dice.Below(24);
			DaySim::TurnDial(Save.Closet, OnHour, Dice.Below(24), Now);
		}
		if (Number % 60 != 0)
		{
			return;
		}

		// Bedtime: a pot in whatever state the dice left it, the two lines, and the next day's notes.
		DaySim::FPot Pot;
		Pot.bPlanted = !Dice.OneIn(6);
		Pot.Plant = PlantSim::NewPlant(T.Rules);
		Pot.Plant.Stage = Dice.OneIn(3) ? static_cast<PlantSim::EStage>(Dice.Below(7)) : PlantSim::EStage::Vegetative;
		Pot.Plant.Water = Dice.OneIn(2) ? 1.f : Dice.Unit();
		Pot.Plant.RootWetness = Dice.OneIn(2) ? 1.f : Dice.Unit();
		Pot.Plant.TipBurn = Dice.OneIn(2) ? Today.TipBurnBefore : Dice.Unit() * 0.5f;
		Pot.Plant.Legginess = Dice.OneIn(2) ? Today.LegginessBefore : Dice.Unit() * 0.5f;
		Pot.LampCm = 30.f + 60.f * Dice.Unit();
		Pot.SeedsLeft = Dice.Below(3);
		const DaySim::EPlantLine Plant = DaySim::TakePlantLine(Today, Pot, T.Strain, T.Rules, T.Lamp);
		EconomySim::FEconomy Economy;
		Economy.Yesterday.Day = Today.WokeDay;
		Economy.Yesterday.BagsSold = Dice.Below(4);
		Economy.Yesterday.CashAtEnd = 4000 * Dice.Below(8);
		Economy.Bills.push_back({ 7 * (1 + Today.WokeDay / 7), 0 });
		const DaySim::EMoneyLine Money = DaySim::MoneyLine(Today, Dice.OneIn(5), DaySim::NoPlant(Pot), Economy, T.Selling);
		Log += std::string("plant ") + DaySim::Situation(Plant) + ", money " + DaySim::Situation(Money) + "; ";
		Today = DaySim::NextDay(Today, Today.WokeDay + 1, DaySim::RootsSoaked(Pot, T.Rules));
		Put(Log, "day", Today.WokeDay, Today.TipBurnBefore, Today.LegginessBefore, Today.bWokeSoaked, Today.bPlantDied);
	}
}

namespace SimTest::PlayDeputy
{
	using namespace DeputySim;

	inline const FData& Tables()
	{
		return SimTest::SaveTables().Deputy.Data;
	}

	inline const SaveSim::FDeputyNames& Names()
	{
		return SimTest::SaveTables().DeputyNames;
	}

	// The game closed and opened again: the hour and its two files, as one action writes them.
	inline bool Reload(const FHour& In, FHour& Out)
	{
		SaveSim::FSections Sections;
		for (const SaveSim::FChange& Change : SaveSim::DeputyChanges(In, Names()))
		{
			Sections[Change.Id] = Change.Section;
		}
		std::string Problem;
		return SaveSim::LoadDeputy(Sections, Names(), Out, Problem);
	}

	inline FHour Start()
	{
		return NewHour(Tables(), 2026);
	}

	// The deputy does one thing: works a lead, checks one, knocks, shows a card, asks the judge,
	// goes home, goes in, looks somewhere. After the last page a new hour starts. One in three
	// deputies knocks for no reason, and one in three keeps away from 2C's door and asks about
	// nobody else.
	inline void Step(FHour& Hour, int Number, std::string& Log)
	{
		FScriptDice Dice(Number);
		const int Kind = Number / 300 % 3;
		FNews News;
		int Choice = 0;
		int Result = 0;
		// The first lead this can be done with, from somewhere in the list.
		const auto FirstOf = [&](auto&& Do)
		{
			for (int First = Dice.Below(MaxLeads), Next = 0; Next < MaxLeads; ++Next)
			{
				if (Do((First + Next) % MaxLeads) == EResult::Done)
				{
					return 0;
				}
			}
			return 1;
		};
		const auto bWants = [&](int Lead) { return Kind != 2 || (Lead < Tables().LeadCount && Tables().Leads[Lead].Door == EDoor::Apt2C); };
		switch (Hour.Phase)
		{
		case EPhase::OnShift:
			Choice = Hour.BlocksLeft > 0 && !Dice.OneIn(15) ? 10 + Dice.Below(8) : 16 + Dice.Below(3);
			// More often than not a case that would do goes to the judge, a warrant gets used and a
			// day with nothing left in it ends, or hardly an hour would see the inside of 2C.
			if (!Dice.OneIn(3))
			{
				const bool bWouldDo = CaseSim::LineFor(CaseSim::Strength(Hour.Files[0], Tables().Case), Tables().Case) >= CaseSim::ELine::ProbableCause;
				Choice = HasWarrant(Hour) ? 18 : bWouldDo && Hour.AsksLeft > 0 ? 17 : Hour.BlocksLeft <= 0 ? 18 : Choice;
			}
			if (Choice <= 13)
			{
				Result = FirstOf([&](int Lead) { return bWants(Lead) ? Work(Hour, Tables(), Lead, News) : EResult::NotNow; });
			}
			else if (Choice == 14)
			{
				Result = FirstOf([&](int Lead) { return bWants(Lead) ? FollowUp(Hour, Tables(), Lead, News) : EResult::NotNow; });
			}
			else if (Choice == 15)
			{
				const int Reason = Dice.Below(MaxLeads);
				Result = FirstOf([&](int Lead)
				{
					const bool bIsLead = Lead < Tables().LeadCount;
					const EDoor Door = bIsLead ? Tables().Leads[Lead].Door : EDoor::Apt1B;
					const bool bWould = Kind == 0 || (IsReason(Hour, Tables(), Door, Reason) && (Kind == 1 || Door == EDoor::Apt1B));
					return bWould ? Knock(Hour, Tables(), Lead, Reason, News) : EResult::NotNow;
				});
			}
			else if (Choice <= 17)
			{
				int Leads[CaseSim::MaxAffidavitItems] = {};
				int Count = 0;
				for (int Lead = 0; Lead < Tables().LeadCount && Count < 6; ++Lead)
				{
					if (Hour.Items[Lead] != 0 && (Tables().Leads[Lead].Door == EDoor::Apt2C || Dice.OneIn(8)))
					{
						Leads[Count++] = Lead;
					}
				}
				FAnswer Answer;
				Result = static_cast<int>(AskJudge(Hour, Tables(), Dice.OneIn(20) ? EDoor::Apt1B : EDoor::Apt2C, Leads, Count, Answer));
				Put(Log, "judge", static_cast<int>(Answer.Ruling.Result), static_cast<int>(Answer.Ruling.Reason), Answer.Ruling.Strength, Answer.bThin, Answer.NoteCount,
					static_cast<int>(Answer.Notes[0]));
			}
			else
			{
				Result = static_cast<int>(StartSearch(Hour, Tables()));
				Result = Result == 0 ? 0 : 100 + static_cast<int>(EndShift(Hour, Tables(), News));
			}
			break;
		case EPhase::Talking:
		{
			Choice = 20 + Dice.Below(6);
			// One roll to a line: compilers disagree on which argument of a call is worked out first.
			const int Claim = Dice.Below(MaxClaims);
			const int Lead = Dice.Below(MaxLeads);
			Result = Choice == 20 ? static_cast<int>(EndTalk(Hour, Tables())) : static_cast<int>(ShowCard(Hour, Tables(), Claim, Lead, News));
			break;
		}
		case EPhase::Searching:
			Choice = 30 + Dice.Below(8);
			Result = Choice == 30 ? static_cast<int>(SendPartner(Hour, Tables(), Dice.Below(MaxSpots), News))
				: static_cast<int>(CheckSpot(Hour, Tables(), Dice.Below(MaxSpots), News));
			if (Result == static_cast<int>(EResult::NoTime))
			{
				Result = 100 + static_cast<int>(FinishSearch(Hour, Tables(), News));
			}
			break;
		default:
		{
			const FPage Page = PageOf(Hour, Tables());
			Put(Log, "page", static_cast<int>(Page.Ending), Page.bCleared, static_cast<int>(Page.Verdict), static_cast<int>(Page.Argued), Page.bSearchFell, Page.Court.Strength,
				Page.Court.ChargeCount, Page.Sentence.Rung, Page.bMissed[0], Page.bMissed[1], Page.bMissed[2], Page.bMissed[3]);
			Hour = NewHour(Tables(), static_cast<std::uint64_t>(Number), Hour.Hide);
			break;
		}
		}
		Put(Log, "step", Choice, Result, static_cast<int>(Hour.Phase), Hour.Shift, Hour.BlocksLeft, Hour.Notice, Hour.SecondsLeft, SearchSeconds(Hour, Tables()), HasWarrant(Hour),
			static_cast<int>(MoodOf(Hour, Tables())), CaseSim::Strength(Hour.Files[0], Tables().Case), CaseSim::Strength(Hour.Files[1], Tables().Case));
		Put(Log, "news", News.Card, News.bCantUse, News.bHolds, News.bCleared, News.bTell, News.bTalk, News.bLie, News.bLawyer, News.bFound[0], News.bFound[1], News.bFound[2],
			News.bFound[3], News.bWentDark, News.bOver);
	}
}
