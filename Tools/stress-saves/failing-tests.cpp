// Tests that fail today, one for each save bug the stress test has found and nobody has
// fixed yet (README.md beside this file explains them). When a bug is fixed, its test
// moves to Plugins/FeloniousSim/Tests and joins the suite.
// Run them with: bash Tools/stress-saves/run.sh failing

#include "EconomyData.h"
#include "HeatData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Heat/HeatModel.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <string>
#include <vector>

using namespace SaveSim;

namespace
{
	constexpr std::int64_t Highest64 = std::numeric_limits<std::int64_t>::max();
	constexpr std::int32_t Highest32 = std::numeric_limits<std::int32_t>::max();
	constexpr float HugeNumber = 3.4e38f; // a real number, so "is it finite?" lets it in

	std::string DataFolder()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		return std::string(Root ? Root : ".") + "/Data";
	}

	// Version 3's regulars, so every field of the money side is in play.
	const EconomySim::FSetup& Setup()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(DataFolder(), "VersionOne", 3);
		return Loaded.Setup;
	}

	const SimTest::FHeatDataLoad& HeatTables()
	{
		static const SimTest::FHeatDataLoad Loaded = SimTest::LoadHeatData(DataFolder(), "FullDemo");
		return Loaded;
	}

	// Six days in or a little more, so that at least one order is open.
	const EconomySim::FEconomy& Played()
	{
		static const EconomySim::FEconomy Run = []
		{
			EconomySim::FEvents Events;
			EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup(), 480, 7, Events);
			for (EconomySim::FMinute Minute = 480; Economy.Orders.empty() || Minute < 6 * EconomySim::MinutesPerDay; Minute += 60)
			{
				EconomySim::AdvanceTo(Economy, Setup(), Minute, Events);
			}
			return Economy;
		}();
		return Run;
	}

	bool Loads(const FEconomySave& Save)
	{
		EconomySim::FEvents Events;
		EconomySim::FEconomy Fresh = EconomySim::NewEconomy(Setup(), 480, 1, Events);
		std::vector<std::string> Notes;
		std::string Problem;
		return ReadEconomy(&Save.Money, &Save.Orders, &Save.Bills, &Save.Regulars, Setup(), Fresh, Notes, Problem);
	}

	// A field that holds a nested set of fields, with bytes that aren't one.
	FBytes GarbledObject(std::uint16_t Tag)
	{
		FFieldWriter Writer;
		Writer.WriteString(Tag, "abc");
		FBytes Bytes = Writer.TakeBytes();
		Bytes[2] = static_cast<std::uint8_t>(EFieldType::Object);
		return Bytes;
	}
}

SIM_TEST("money side: a number at the very top of its range is refused, before it can overflow on the next sale or hour")
{
	EXPECT_TRUE(Loads(WriteEconomy(Played(), Setup())), "the run it starts from loads");
	const std::vector<std::pair<const char*, std::function<void(EconomySim::FEconomy&)>>> Cases = {
		{ "the minute", [](EconomySim::FEconomy& E) { E.Minute = Highest64; } },
		{ "the cash", [](EconomySim::FEconomy& E) { E.Cash = Highest64; } },
		{ "the day's bags sold", [](EconomySim::FEconomy& E) { E.Today.BagsSold = Highest32; } },
		{ "the day's order texts", [](EconomySim::FEconomy& E) { E.Today.OrdersTexted = Highest32; } },
		{ "the day's lost customers", [](EconomySim::FEconomy& E) { E.Today.CustomersLost = Highest32; } },
		{ "the day's money in", [](EconomySim::FEconomy& E) { E.Today.MoneyIn = Highest64; } },
		{ "a customer's visits", [](EconomySim::FEconomy& E) { E.Customers[0].Visits = Highest32; } },
		{ "the next order's number", [](EconomySim::FEconomy& E) { E.NextOrderId = Highest32; } },
		{ "an order's number", [](EconomySim::FEconomy& E) { E.Orders[0].Id = Highest32; } },
		{ "an order's visit", [](EconomySim::FEconomy& E) { E.Orders[0].VisitMinute = Highest64; } },
		{ "an order's knock", [](EconomySim::FEconomy& E) { E.Orders[0].KnockMinute = Highest64; } },
		{ "an asking price", [](EconomySim::FEconomy& E) { E.Orders[0].AskPrice = Highest64; } },
		{ "a bill's next day", [](EconomySim::FEconomy& E) { E.Bills[0].NextDueDay = Highest32; } },
		{ "a bill's days late", [](EconomySim::FEconomy& E) { E.Bills[0].DaysLate = Highest32; } },
		{ "a regular's debt", [](EconomySim::FEconomy& E) { E.Regulars[0].Owed = Highest64; } },
	};
	for (const auto& [What, Break] : Cases)
	{
		EconomySim::FEconomy Economy = Played();
		Break(Economy);
		EXPECT_TRUE(!Loads(WriteEconomy(Economy, Setup())), std::string(What) + " at the top of its range should be refused");
	}
}

SIM_TEST("heat and the clock: a number at the very top of its range is refused, before it can overflow on the next hour")
{
	const std::vector<std::string>& Levels = HeatTables().LevelNames;
	const HeatSim::FHeat Good = HeatSim::NewHeat(HeatTables().Data, 3);
	const auto HeatLoads = [&Levels](const HeatSim::FHeat& Heat)
	{
		FHeatSave Out;
		std::string Problem;
		return ReadHeat(WriteHeat({ "Demo", Heat }, Levels), Levels, Out, Problem);
	};
	EXPECT_TRUE(HeatLoads(Good), "the heat it starts from loads");
	HeatSim::FHeat Heat = Good;
	Heat.Minute = Highest64;
	EXPECT_TRUE(!HeatLoads(Heat), "heat's minute at the top of its range should be refused");
	Heat = Good;
	Heat.Today.Visitors = Highest32;
	EXPECT_TRUE(!HeatLoads(Heat), "the day's visitors at the top of their range should be refused");
	Heat = Good;
	Heat.InspectionAtMinute = Highest64;
	EXPECT_TRUE(!HeatLoads(Heat), "an inspection at the top of the range should be refused");

	FClockSave Clock;
	std::string Problem;
	EXPECT_TRUE(!ReadClock(WriteClock({ Highest64 }), Clock, Problem), "the clock at the top of its range should be refused");
}

SIM_TEST("plant and buds: a number far beyond anything that grows is refused, before an hour turns it into no number at all")
{
	FPlantSave Pot;
	Pot.bHasPlant = true;
	Pot.StrainRow = "ShortNotice";
	Pot.RulesRow = "VersionOne";
	Pot.Plant.Stage = PlantSim::EStage::Vegetative;
	FPlantSave PotOut;
	std::string Problem;
	EXPECT_TRUE(ReadPlant(WritePlant(Pot), PotOut, Problem), "the plant it starts from loads");
	const std::vector<std::pair<const char*, float PlantSim::FPlant::*>> PlantFields = {
		{ "water", &PlantSim::FPlant::Water }, { "food", &PlantSim::FPlant::Feed }, { "buds", &PlantSim::FPlant::BudGrams },
		{ "legginess", &PlantSim::FPlant::Legginess }, { "growing hours", &PlantSim::FPlant::GrowthHours },
	};
	for (const auto& [What, Field] : PlantFields)
	{
		FPlantSave Broken = Pot;
		Broken.Plant.*Field = HugeNumber;
		EXPECT_TRUE(!ReadPlant(WritePlant(Broken), PotOut, Problem), std::string(What) + " of 3.4e38 should be refused");
	}
	FBatchSave Tray;
	Tray.bHasBatch = true;
	Tray.RulesRow = "VersionOne";
	Tray.Batch.DryGrams = HugeNumber;
	FBatchSave TrayOut;
	EXPECT_TRUE(!ReadBatch(WriteBatch(Tray), TrayOut, Problem), "3.4e38 grams of buds should be refused");
}

SIM_TEST("money side: a garbled day, regular or bill is refused, not quietly swapped for a fresh one")
{
	const FEconomySave Good = WriteEconomy(Played(), Setup());
	const auto With = [&Good](FSection FEconomySave::*Part, std::uint16_t Tag)
	{
		FEconomySave Save = Good;
		const FBytes Extra = GarbledObject(Tag);
		FBytes& Payload = (Save.*Part).Payload;
		Payload.insert(Payload.end(), Extra.begin(), Extra.end());
		return Save;
	};
	EXPECT_TRUE(!Loads(With(&FEconomySave::Money, 4)), "a garbled day's money (field 4 of section 30) should be refused");
	EXPECT_TRUE(!Loads(With(&FEconomySave::Orders, 1)), "a garbled customer (field 1 of section 31) should be refused");
	EXPECT_TRUE(!Loads(With(&FEconomySave::Bills, 1)), "a garbled bill (field 1 of section 32) should be refused");
}

SIM_TEST("money side: bytes that belong to another section are refused, not loaded as a fresh cash jar")
{
	const FEconomySave Good = WriteEconomy(Played(), Setup());
	const FSection Clock = WriteClock({ 600 });
	for (FSection FEconomySave::*Part : { &FEconomySave::Money, &FEconomySave::Orders, &FEconomySave::Bills })
	{
		FEconomySave Save = Good;
		Save.*Part = Clock;
		const char* What = Part == &FEconomySave::Money ? "cash jar" : (Part == &FEconomySave::Orders ? "orders" : "bills");
		EXPECT_TRUE(!Loads(Save), std::string("the clock's bytes as the ") + What + " should be refused");
	}
}

SIM_TEST("a save that can only be half deleted still loads, or starts fresh: it is never called damaged")
{
	class FHeldJournal : public SimTest::FMemoryStorage
	{
	public:
		bool Remove(const std::string& Name) override { return Name != "Run.fajournal" && FMemoryStorage::Remove(Name); }
	};
	FHeldJournal Disk;
	{
		FSaveStore Store(Disk, "Run");
		Store.Load();
		Store.Put(Section::Clock, "", WriteClock({ 600 }));
		EXPECT_TRUE(!Store.DeleteSave(), "with the journal held by another program, deleting says it failed");
	}
	FSaveStore Store(Disk, "Run");
	const FLoadReport Report = Store.Load(&CheckVersions);
	EXPECT_TRUE(Report.bLoaded, "the next start should load what is left or start fresh: " + Report.Problem);
}
