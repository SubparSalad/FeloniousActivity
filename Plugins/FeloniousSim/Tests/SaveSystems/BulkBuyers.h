// Val, who buys the extra, on the save lists: her struct, an example and a script (section 36).

#pragma once

#include "BulkBuyerData.h"
#include "EconomyData.h"
#include "PlantData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h" // FScriptDice, Put and the data folder, for the script
#include "Saving/BulkBuyerSaveSections.h"
#include "Saving/SaveSections.h"

#include <string>
#include <vector>

SAVE_FIELDS(BulkBuyerSim::FBuyer, Phase, TextMinute, VisitMinute, LeaveMinute, LastGrams, LastDay, RandomState)
NOT_SAVED(BulkBuyerSim::FRules, FromTables)
NOT_SAVED(BulkBuyerSim::FData, FromTables)
NOT_SAVED(BulkBuyerSim::FEvent, HandedOver, Type, Minute, Amount, Grams)
NOT_SAVED(BulkBuyerSim::FJar, HandedOver, Batch, PlantRules) // points at bud the containers' own sections save
NOT_SAVED(BulkBuyerSim::FPour, "it is bud still in its jar until the tin closes, so closing the game returns it", Jar, Grams, Batch)
NOT_SAVED(BulkBuyerSim::FTin, "the open tin is not saved: nothing has left a jar, so closing the game returns it", VisitMinute, Pours)

namespace SimTest::SaveSystem
{
	struct BulkBuyers
	{
		using FSave = BulkBuyerSim::FBuyer;
		static constexpr const char* Name = "bulk buyer"; // its ranges: Fixtures/SaveRanges/bulk-buyer.txt
		static constexpr std::uint16_t Kind = SaveSim::Section::BulkBuyer;
		static constexpr const char* Key = "";

		// The grower's cut, with her switched on at the price it gets with the switch.
		static const EconomySim::FSetup& Setup()
		{
			static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(SimTest::DataFolder(), "GrowersCut");
			return Loaded.Setup;
		}

		static const BulkBuyerSim::FData& Tables()
		{
			static const BulkBuyerSim::FData Loaded = []
			{
				BulkBuyerSim::FData Data = SimTest::LoadBulkBuyerData(SimTest::DataFolder(), "FullDemo").Data;
				Data.bEnabled = true;
				return Data;
			}();
			return Loaded;
		}

		static const PlantSim::FRules& Biology()
		{
			static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(SimTest::DataFolder() + "/Growing");
			return Loaded.RulesRow("GrowersCut");
		}

		static FSave Example()
		{
			return { BulkBuyerSim::EPhase::AtDoor, 17900, 18450, 18570, 7.5f, 6, 0x123456789ABCDEFull };
		}

		static FSave Start() { return BulkBuyerSim::NewBuyer(Tables(), Setup().Rules, 11, 8 * 60); }

		// Three quarters of an hour a step: she's answered, and her tin is filled and closed or tipped
		// back, now and then with a regular in the way. The pour lives inside one step, as the tin isn't saved.
		static void Step(FSave& Save, int Number, std::string& Log)
		{
			using namespace BulkBuyerSim;
			FScriptDice Dice(Number);
			EconomySim::FEconomy Economy;
			Economy.Minute = 8 * 60 + Number * 45;
			if (Dice.OneIn(5))
			{
				EconomySim::FOrder Order;
				Order.Status = Dice.OneIn(3) ? EconomySim::EOrderStatus::AtDoor : EconomySim::EOrderStatus::Accepted;
				Order.VisitMinute = Economy.Minute - Economy.Minute % 60 + 60 * Dice.Below(3);
				Economy.Orders.push_back(Order);
			}
			FEvents Events;
			AdvanceTo(Save, Economy, Setup(), Tables(), Dice.OneIn(6) ? 3.f : 25.f, Events);
			if (Save.Phase == EPhase::Texted && Dice.OneIn(3))
			{
				Log += Answer(Save, Economy, Setup(), Tables(), !Dice.OneIn(4)) ? "answered; " : "too late; ";
			}
			else if (Save.Phase == EPhase::AtDoor && Dice.OneIn(2))
			{
				PlantSim::FBatch Buds;
				Buds.Stage = PlantSim::EBatchStage::Curing;
				Buds.Moisture = 0.1f;
				Buds.DryGrams = 0.9f * static_cast<float>(1 + Dice.Below(30));
				Buds.Consistency = 100.f * Dice.Unit();
				const std::vector<FJar> Jars = { { &Buds, &Biology() } };
				FTin Tin;
				Log += "poured " + std::to_string(static_cast<int>(Pour(Tin, Save, Economy, Tables(), Jars, 0, static_cast<float>(Dice.Below(30))))) + "; ";
				if (Dice.OneIn(4))
				{
					TipBack(Tin);
				}
				Log += "lid " + std::to_string(static_cast<int>(Close(Tin, Save, Economy, Setup(), Tables(), Jars, Events))) + "; ";
				Put(Log, "left in the jar", PlantSim::WeightGrams(Buds), Economy.Cash);
			}
			for (const FEvent& Event : Events)
			{
				Put(Log, "event", static_cast<int>(Event.Type), Event.Minute, Event.Amount, Event.Grams);
			}
			Put(Log, "her", static_cast<int>(Save.Phase), Save.TextMinute, Save.VisitMinute, Save.LeaveMinute, Save.RandomState);
		}

		static SaveSim::FSection Write(const FSave& In) { return SaveSim::WriteBulkBuyer(In); }
		static bool Read(const SaveSim::FSection& Saved, FSave& Out, std::string& Problem) { return SaveSim::ReadBulkBuyer(Saved, Out, Problem); }
	};
}
