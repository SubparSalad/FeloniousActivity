// Tests that play thousands of random sequences instead of a few chosen ones, to find
// what nobody thought to try. Every random choice comes from a fixed seed, so a run on
// one PC is the same as on another, and a failure names the round to look at.
//
//   - the save store: random saves, compactions, deletions, restarts, second copies of the
//     game, crashes, full disks, files another program holds open and damaged bytes, in any
//     order, checked against a plain list of everything the save should have held;
//   - whole runs played at random, sloppily and unwisely: whatever a run reaches, the game
//     can be closed and opened there and is exactly where it was.
//
// bash Tools/test-sim.sh plays a second or so of each. To play far more, with new seeds
// and under Clang's memory checks: bash Tools/stress-saves/run.sh store

#include "CraftData.h"
#include "EconomyData.h"
#include "GearData.h"
#include "GrowRoomData.h"
#include "HeatData.h"
#include "PlantData.h"
#include "SaveTestStorage.h"
#include "SkillData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Gear/GearModel.h"
#include "Growing/GrowProblems.h"
#include "Growing/PlantModel.h"
#include "Heat/HeatModel.h"
#include "Progression/SkillModel.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace SaveSim;
using SimTest::FMemoryStorage;

namespace
{
	// SIM_STRESS_TIMES plays that many times more rounds, and SIM_STRESS_SEED other ones.
	std::uint64_t FromEnvironment(const char* Name, std::uint64_t Otherwise)
	{
		const char* Text = std::getenv(Name);
		return Text != nullptr ? std::strtoull(Text, nullptr, 10) : Otherwise;
	}

	std::uint64_t Rounds(std::uint64_t Usual) { return Usual * FromEnvironment("SIM_STRESS_TIMES", 1); }

	struct FRandom
	{
		std::uint64_t State;

		explicit FRandom(std::uint64_t Round) : State((FromEnvironment("SIM_STRESS_SEED", 1) << 40) ^ Round) {}

		std::uint64_t Next()
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Z = State;
			Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ull;
			Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBull;
			return Z ^ (Z >> 31);
		}

		std::size_t Below(std::size_t Limit) { return Limit == 0 ? 0 : static_cast<std::size_t>(Next() % Limit); }
		bool OneIn(std::size_t Many) { return Below(Many) == 0; }
	};

	// ---- A disk where things go wrong ----

	// While OneInTrouble is above 0, about one call in that many fails, the way real disks
	// fail: a file another program holds can't be read, moved or deleted, and a full disk
	// takes only the first part of a write.
	class FTroubledStorage : public FMemoryStorage
	{
	public:
		explicit FTroubledStorage(FRandom& InRandom) : Random(InRandom) {}

		std::size_t OneInTrouble = 0;
		bool bForgetful = false; // instead of failing to read a file, it sometimes says a file isn't there

		bool Exists(const std::string& Name) override { return !(bForgetful && Trouble()) && FMemoryStorage::Exists(Name); }
		bool Read(const std::string& Name, FBytes& Out) override { return (bForgetful || !Trouble()) && FMemoryStorage::Read(Name, Out); }
		bool Rename(const std::string& From, const std::string& To) override { return !Trouble() && FMemoryStorage::Rename(From, To); }
		bool Remove(const std::string& Name) override { return !Trouble() && FMemoryStorage::Remove(Name); }

		bool Write(const std::string& Name, const FBytes& Bytes) override
		{
			if (!Trouble())
			{
				return FMemoryStorage::Write(Name, Bytes);
			}
			if (!Random.OneIn(3))
			{
				FMemoryStorage::Write(Name, FirstPart(Bytes));
			}
			return false;
		}

		bool Append(const std::string& Name, const FBytes& Bytes) override
		{
			if (!Trouble())
			{
				return FMemoryStorage::Append(Name, Bytes);
			}
			FMemoryStorage::Append(Name, FirstPart(Bytes));
			return false;
		}

	private:
		FRandom& Random;

		bool Trouble() { return !bCrashed && OneInTrouble > 0 && Random.OneIn(OneInTrouble); }

		// None, some or all of it: a write can also reach the disk whole and still report an error.
		FBytes FirstPart(const FBytes& Bytes)
		{
			return FBytes(Bytes.begin(), Bytes.begin() + static_cast<std::ptrdiff_t>(Random.Below(Bytes.size() + 1)));
		}
	};

	// ---- One round ----

	// Everything the save has ever held, oldest first, and the newest entry the store said is
	// safely on disk. Whatever happens, the next start must find that one or a later one,
	// whole: never an older one, never a mix, never nothing.
	class FStoreRound
	{
	public:
		explicit FStoreRound(std::uint64_t Round) : Random(Round), Disk(Random), bTroubled(Random.OneIn(2)) { Disk.bForgetful = Random.OneIn(4); }

		std::string Problem; // empty: the round went well
		int Refusals = 0;
		int Damages = 0;

		void Play()
		{
			History.push_back({});
			Start();
			for (int Step = 0; Step < 60 && Problem.empty() && !bOver; ++Step)
			{
				Disk.OneInTrouble = bTroubled && Random.OneIn(3) ? 2 + Random.Below(6) : 0;
				if (Random.OneIn(12))
				{
					Disk.CrashBudget = static_cast<long long>(Random.Below(400));
				}
				switch (Random.Below(20))
				{
				case 0: case 1:
					if (Store->Compact()) { Saved = History.size() - 1; }
					break;
				case 2:
					if (Random.OneIn(3)) { Delete(); }
					break;
				case 3: Restart(); break;
				case 4:
					if (Random.OneIn(3)) { OpenSecondCopy(); }
					break;
				case 5:
					if (Random.OneIn(3)) { DamageOneFile(); }
					break;
				default: Change(); break;
				}
				if (Disk.bCrashed)
				{
					Restart();
				}
			}
			if (Problem.empty() && !bOver)
			{
				Restart();
			}
		}

	private:
		FRandom Random;
		FTroubledStorage Disk;
		bool bTroubled;
		std::unique_ptr<FSaveStore> Store;
		std::vector<FSections> History;
		std::size_t Saved = 0;
		bool bOver = false;     // the save was refused for good, as it should have been
		bool bDamaged = false;  // a file was damaged, and the save hasn't been written afresh since
		bool bKnowsItsOwn = false; // the owner file could be written, so this copy notices a second one

		static std::string Describe(const FSections& Sections)
		{
			std::string Text;
			for (const auto& [Id, Section] : Sections)
			{
				Text += std::to_string(Id.Type) + Id.Key + "(" + std::to_string(Section.Version) + ") ";
			}
			return Text.empty() ? "nothing" : Text;
		}

		FSection SomeSection()
		{
			// Few enough different ones that some changes change nothing.
			FFieldWriter Writer;
			Writer.WriteInt64(1, static_cast<std::int64_t>(Random.Below(6)));
			Writer.WriteString(2, std::string(Random.Below(4) * 20, 'x'));
			return { static_cast<std::uint16_t>(Random.Below(50) + 1), Writer.TakeBytes() };
		}

		void Change()
		{
			std::vector<FChange> Changes(1 + (Random.OneIn(3) ? Random.Below(3) : 0));
			FSections After = History.back();
			for (FChange& Each : Changes)
			{
				Each.Id.Type = static_cast<std::uint16_t>(200 + Random.Below(4));
				Each.Id.Key = Random.OneIn(2) ? "" : "Pot" + std::to_string(Random.Below(3));
				Each.bRemove = Random.OneIn(4);
				if (!Each.bRemove)
				{
					Each.Section = SomeSection();
					After[Each.Id] = Each.Section;
				}
				else
				{
					After.erase(Each.Id);
				}
			}
			const bool bCouldWrite = Store->CanWrite();
			const bool bSaid = Changes.size() > 1 ? Store->Apply(Changes) : Changes[0].bRemove ? Store->Remove(Changes[0].Id.Type, Changes[0].Id.Key)
				: Store->Put(Changes[0].Id.Type, Changes[0].Id.Key, Changes[0].Section);
			if (!bCouldWrite)
			{
				if (bSaid)
				{
					Problem = "a store that can't write said a change was saved";
				}
				return;
			}
			const bool bNothingNew = After == History.back();
			History.push_back(After);
			// A change that changes nothing says yes without writing, so it proves nothing about the ones before it.
			Saved = bSaid && !bNothingNew ? History.size() - 1 : Saved;
			if (Store->All() != After)
			{
				Problem = "memory holds " + Describe(Store->All()) + " after a change, and should hold " + Describe(After);
			}
		}

		void Delete()
		{
			const bool bGone = Store->DeleteSave();
			bKnowsItsOwn = Disk.OneInTrouble == 0;
			History.push_back({});
			// Half deleted, the old run may come back, and so may an older copy of it.
			Saved = bGone ? History.size() - 1 : 0;
			if (!bGone && !Disk.bCrashed)
			{
				Restart();
			}
		}

		// The state a start came up with has to be one the save could hold.
		bool Accept(const FLoadReport& Report)
		{
			for (std::size_t Index = Saved; Index < History.size(); ++Index)
			{
				if (History[Index] == Store->All())
				{
					History.push_back(Store->All());
					Saved = Report.bCanWrite ? History.size() - 1 : Saved;
					return true;
				}
			}
			bool bOlder = false;
			for (std::size_t Index = 0; Index < Saved; ++Index)
			{
				bOlder = bOlder || History[Index] == Store->All();
			}
			Problem = std::string("the game started with ") + (bOlder ? "an older save: " : "something never saved: ") + Describe(Store->All()) + "instead of "
				+ Describe(History[Saved]);
			for (const std::string& Note : Report.Notes)
			{
				Problem += " [" + Note + "]";
			}
			return false;
		}

		void Start()
		{
			const auto Before = Disk.Files;
			Store = std::make_unique<FSaveStore>(Disk, "Run");
			Store->SetCompactAtJournalBytes(100 + Random.Below(1500));
			bKnowsItsOwn = Disk.OneInTrouble == 0;
			const FLoadReport Report = Store->Load(&CheckVersions);
			if (Report.bLoaded)
			{
				bDamaged = bDamaged && !Report.bCanWrite; // until a start could write a whole fresh save
				Accept(Report);
				return;
			}
			++Refusals;
			if (Disk.Files != Before)
			{
				Problem = "a refused save was changed: " + Report.Problem;
				return;
			}
			if (Store->CanWrite() || !Store->All().empty())
			{
				Problem = "a refused save can still be written, or handed something to the game";
				return;
			}
			if (Disk.OneInTrouble > 0)
			{
				// The other program lets go of the files, and the player tries again.
				Disk.OneInTrouble = 0;
				Start();
				return;
			}
			bOver = bDamaged && (NoOtherGoodCopy() || LooksLikeANewerGames());
			if (!bOver)
			{
				Problem = "a save with a good copy left was refused: " + Report.Problem;
			}
		}

		void Restart()
		{
			Store.reset();
			if (Random.OneIn(4) && !Disk.bCrashed)
			{
				// The power goes again while the game is starting.
				Disk.CrashBudget = static_cast<long long>(Random.Below(400));
				FSaveStore Interrupted(Disk, "Run");
				Interrupted.Load(&CheckVersions);
			}
			Disk.bCrashed = false;
			Disk.CrashBudget = -1;
			Start();
		}

		// Another copy of the game opens the same save. The first may not write another byte.
		void OpenSecondCopy()
		{
			if (Disk.OneInTrouble > 0 || Disk.CrashBudget >= 0 || !Store->CanWrite() || !bKnowsItsOwn)
			{
				return;
			}
			std::unique_ptr<FSaveStore> First = std::move(Store);
			Start();
			if (!Problem.empty() || bOver)
			{
				return;
			}
			const auto Before = Disk.Files;
			const bool bWrote = Random.OneIn(3) ? First->Compact() : Random.OneIn(3) ? First->DeleteSave() : First->Put(250, "Older", SomeSection());
			if (bWrote || Disk.Files != Before || !First->OpenedElsewhere())
			{
				Problem = "a second copy of the game had the save open, and the first still wrote to it";
			}
		}

		// ---- Damage ----

		std::string DamagedFile;

		void DamageOneFile()
		{
			if (Disk.bCrashed || Disk.CrashBudget >= 0 || Disk.Files.empty())
			{
				return;
			}
			auto File = Disk.Files.begin();
			std::advance(File, static_cast<std::ptrdiff_t>(Random.Below(Disk.Files.size())));
			FBytes& Bytes = File->second;
			if (Bytes.empty())
			{
				return;
			}
			if (Random.OneIn(4))
			{
				Bytes.resize(Random.Below(Bytes.size()));
			}
			else
			{
				Bytes[Random.Below(Bytes.size())] ^= static_cast<std::uint8_t>(1 + Random.Below(255));
			}
			DamagedFile = File->first;
			bDamaged = true;
			++Damages;
			Saved = 0; // what only that file held is gone, but what loads must still be a state that was
			Restart();
		}

		// With the main file gone or damaged, and the version number of the journal damaged to a higher one,
		// nothing tells the save from a newer game's. It is refused and left alone, which loses nothing.
		bool LooksLikeANewerGames()
		{
			const auto Main = Disk.Files.find("Run.fasave");
			const auto Journal = Disk.Files.find("Run.fajournal");
			FSections Sections;
			std::uint64_t Sequence = 0;
			const bool bMainIsGood = Main != Disk.Files.end() && DecodeSnapshot(Main->second, Sections, Sequence) == EDecode::Ok;
			return !bMainIsGood && Journal != Disk.Files.end() && Journal->second.size() >= 8 && Journal->second[4] + 256 * Journal->second[5] > FileFormatVersion;
		}

		bool NoOtherGoodCopy()
		{
			for (const char* Name : { "Run.fasave", "Run.fasave.next", "Run.fasave.backup" })
			{
				FSections Sections;
				std::uint64_t Sequence = 0;
				if (Disk.Files.count(Name) == 1 && DecodeSnapshot(Disk.Files.at(Name), Sections, Sequence) == EDecode::Ok)
				{
					return false;
				}
			}
			return true;
		}
	};
}

SIM_TEST("random saves, crashes, full disks, held files and damaged bytes in any order never lose a finished change or load a save that never was")
{
	const std::uint64_t Count = Rounds(4000);
	int Failures = 0;
	int Refusals = 0;
	int Damages = 0;
	for (std::uint64_t Round = 0; Round < Count && Failures < 5; ++Round)
	{
		FStoreRound Each(Round);
		Each.Play();
		Refusals += Each.Refusals;
		Damages += Each.Damages;
		if (!Each.Problem.empty())
		{
			++Failures;
			SimTest::Fail(__FILE__, __LINE__, "round " + std::to_string(Round) + ": " + Each.Problem);
		}
	}
	EXPECT_TRUE(Failures > 0 || (Refusals > 0 && Damages > 0), "the rounds hold refused and damaged saves, or they test too little");
	std::printf("    %llu rounds, %d files damaged, %d starts refused\n", static_cast<unsigned long long>(Count), Damages, Refusals);
}

// ---- Whole runs, played at random ----

namespace
{
	std::string DataFolder()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		return std::string(Root != nullptr ? Root : ".") + "/Data";
	}

	struct FAllTables
	{
		SimTest::FPlantData Plants = SimTest::LoadPlantData(DataFolder() + "/Growing");
		SimTest::FEconomyData Selling = SimTest::LoadEconomyData(DataFolder(), "VersionOne");
		SimTest::FEconomyData Remembering = SimTest::LoadEconomyData(DataFolder(), "VersionOne", 3); // with the regulars' memory
		SimTest::FGrowRoomData Rooms = SimTest::LoadGrowRoomData(DataFolder() + "/Growing");
		SimTest::FCraftData Crafts = SimTest::LoadCraftData(DataFolder());
		SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(DataFolder(), "FullDemo");
		SimTest::FSkillDataLoad Skills = SimTest::LoadSkillData(DataFolder(), "Hardcore", { 0, SkillSim::ERelease::Later }); // the row whose skills rust
		SimTest::FGearData Gear = SimTest::LoadGearData(DataFolder());
		GearSim::FWear ScaleWear = Gear.In("Scale_Pocket", 6); // in a version where scales drift
	};

	const FAllTables& AllTables()
	{
		static const FAllTables Loaded;
		return Loaded;
	}

	// Everything a run saves, played by someone who does any of it at any time.
	class FRandomRun
	{
	public:
		explicit FRandomRun(std::uint64_t Round)
			: Random(Round), T(AllTables()), Setup(Random.OneIn(2) ? T.Selling.Setup : T.Remembering.Setup),
			  CraftRules(T.Crafts.RulesRow("VersionOne")), WeighStep(T.Crafts.Recipe("Bag_Zip").Steps[0])
		{
			for (const auto& [Name, Strain] : T.Plants.Strains) { Strains.push_back(Name); }
			const int Version = Setup.Trust.bEnabled ? 3 + static_cast<int>(Random.Below(2)) : 1; // half the later runs have mold and pests
			RoomRules = PlantSim::PlayedRoomRules(T.Rooms.Room("Demo"), Version);
			Troubles = PlantSim::PlayedProblems(T.Rooms.Troubles, Version);
			Closet = { "Demo", PlantSim::NewGrowRoom(RoomRules, Troubles) };
			Economy = EconomySim::NewEconomy(Setup, 480, static_cast<std::uint32_t>(Random.Next()), Events);
			Home.RulesRow = "Demo";
			Home.Heat = HeatSim::NewHeat(T.Heat.Data, Random.Next());
			Scale.Random = CraftSim::SeededRandom(static_cast<std::uint32_t>(Random.Next()));
			Tray.RulesRow = "VersionOne";
			Supplies.Items["Baggies_100"] = 100;
			Wildness = 1 + static_cast<int>(Random.Below(10));
		}

		std::string Problem;
		int Restarts = 0;

		void Play(int Hours)
		{
			for (int Hour = 0; Hour < Hours && Problem.empty(); ++Hour)
			{
				Grow();
				Craft();
				Sell();
				Attract();
				Practice();
				if (Random.OneIn(5))
				{
					SaveAndReopen();
				}
			}
		}

	private:
		FRandom Random;
		const FAllTables& T;
		const EconomySim::FSetup& Setup;
		CraftSim::FRules CraftRules;
		CraftSim::FStep WeighStep;
		std::vector<std::string> Strains;
		int Wildness = 1; // out of 10: how often an amount is anything at all
		EconomySim::FEvents Events;
		PlantSim::FRoomRules RoomRules;
		PlantSim::FProblemRules Troubles;

		FGrowRoomSave Closet;
		FPlantSave Pot;
		FBatchSave Tray;
		FScaleSave Scale;
		FBagsSave Shelf;
		FSuppliesSave Supplies;
		FHeatSave Home;
		FPlayerSave Player;
		EconomySim::FEconomy Economy;
		FMemoryStorage Disk;

		float Share() { return static_cast<float>(Random.Below(1001)) / 1000.f; }
		float Amount(float Usual) { return static_cast<int>(Random.Below(10)) < Wildness ? Share() * 4.f * Usual : Usual; }

		void Grow()
		{
			const PlantSim::FRules& Rules = T.Plants.RulesRow("VersionOne");
			if (!Pot.bHasPlant)
			{
				if (Random.OneIn(12))
				{
					Pot.bHasPlant = true;
					Pot.StrainRow = Strains[Random.Below(Strains.size())];
					Pot.RulesRow = "VersionOne";
					Pot.Plant = PlantSim::NewPlant(Rules);
					Pot.Troubles = PlantSim::NewTroubles(RoomRules);
					Supplies.Seeds[Pot.StrainRow] += static_cast<int>(Random.Below(3));
				}
				return;
			}
			const PlantSim::FStrain& Strain = T.Plants.Strain(Pot.StrainRow);
			if (Random.OneIn(24))
			{
				Pot.LampLightOutput = Amount(0.35f);
				Pot.LampBestDistanceCm = 40.f;
				Pot.LampBurnDistanceCm = 25.f;
				Pot.LampHeightAboveSoilCm = Amount(60.f);
			}
			Pot.bLampOn = Random.OneIn(10) ? !Pot.bLampOn : Pot.bLampOn;
			if (Pot.Plant.Water < 0.35f ? !Random.OneIn(4) : Random.OneIn(40)) { PlantSim::WaterPot(Pot.Plant, Pot.Troubles, Rules, RoomRules, Amount(0.8f), Amount(50.f)); }
			if (Random.OneIn(60)) { PlantSim::FeedPot(Pot.Plant, Pot.Troubles, RoomRules, Amount(0.5f)); }
			const float Gap = Pot.LampHeightAboveSoilCm - PlantSim::HeightCm(Pot.Plant, Strain, Rules);
			if (Random.OneIn(60))
			{
				const auto Remedy = std::next(T.Rooms.Remedies.begin(), static_cast<std::ptrdiff_t>(Random.Below(T.Rooms.Remedies.size())));
				PlantSim::UseRemedy(Remedy->second, Closet.Room, &Pot.Plant, &Pot.Troubles, RoomRules, Troubles);
			}
			PlantSim::FRoomGear Gear;
			Gear.LampWatts = Amount(75.f);
			Gear.bLampOn = Pot.bLampOn;
			Gear.CoolingWatts = Random.OneIn(3) ? Amount(150.f) : 0.f;
			Gear.Airflow = Share();
			Gear.bDoorOpen = Random.OneIn(4);
			PlantSim::FRoomPot InRoom;
			InRoom.Plant = &Pot.Plant;
			InRoom.Troubles = &Pot.Troubles;
			InRoom.Strain = &Strain;
			InRoom.Light = PlantSim::LightAtCanopy({ Pot.LampLightOutput, Pot.LampBestDistanceCm, Pot.LampBurnDistanceCm }, Pot.bLampOn, Gap);
			PlantSim::AdvanceGrowRoom(Closet.Room, &InRoom, 1, Gear, Rules, RoomRules, Troubles);
			const bool bDone = Pot.Plant.Stage == PlantSim::EStage::Ripe || Pot.Plant.Stage == PlantSim::EStage::Dead;
			if (Random.OneIn(bDone ? 30 : 400))
			{
				FBatchSave Cut;
				Cut.RulesRow = Pot.RulesRow;
				Cut.bHasBatch = PlantSim::HarvestFromRoom(Pot.Plant, Pot.Troubles, Strain, Rules, RoomRules, Troubles, Share(), Cut.Batch);
				Tray = Cut.bHasBatch ? Cut : Tray;
				Pot.bHasPlant = false;
				Pot.Plant = PlantSim::FPlant();
				Pot.Troubles = PlantSim::FPlantTroubles();
			}
		}

		void Craft()
		{
			if (!Tray.bHasBatch)
			{
				return;
			}
			const PlantSim::FRules& Rules = T.Plants.RulesRow(Tray.RulesRow);
			PlantSim::AdvanceBatchInRoom(Tray.Batch, Closet.Room.Air, Rules, RoomRules, Amount(1.f));
			if (Random.OneIn(80)) { PlantSim::MoveToJar(Tray.Batch, Rules); }
			if (Random.OneIn(24)) { PlantSim::Burp(Tray.Batch, Rules); }
			if (Random.OneIn(100)) { PlantSim::PickOver(Tray.Batch, RoomRules); }
			for (std::size_t Grabs = Random.OneIn(4) ? Random.Below(12) : 0; Grabs > 0; --Grabs)
			{
				const CraftSim::EGrab Grab = static_cast<CraftSim::EGrab>(Random.Below(3));
				if (Random.OneIn(4)) { CraftSim::TakeFromPan(Scale.Pan, Tray.Batch, CraftRules, Grab, Scale.Random); }
				else { CraftSim::AddToPan(Scale.Pan, Tray.Batch, CraftRules, Grab, Scale.Random); }
				GearSim::UseOn(Scale.Gear, T.ScaleWear, EconomySim::DayOf(Economy.Minute));
			}
			if (Random.OneIn(60))
			{
				const float OnThePan = Amount(50.f);
				GearSim::Repair(Scale.Gear, T.ScaleWear, CraftSim::Craft(T.Crafts.Recipe("Calibrate_Scale"), CraftRules, CraftSim::FCrafter{}, &OnThePan, 1, 0.f));
			}
			if (Random.OneIn(8))
			{
				FBagSave Sealed;
				Sealed.ProductKey = FirstProductSaveKey;
				Sealed.PackagingRow = "Baggies_100";
				if (CraftSim::SealBag(Scale.Pan, Tray.Batch, Rules, WeighStep, Amount(3.5f), 0.1f, 60.f, Sealed.Bag, GearSim::ScaleDrift(Scale.Gear, T.ScaleWear)))
				{
					Shelf.Bags.push_back(Sealed);
					Supplies.Items["Baggies_100"] -= 1;
				}
			}
		}

		void Sell()
		{
			Events.clear();
			EconomySim::AdvanceTo(Economy, Setup, Economy.Minute + 60, Events);
			const std::vector<EconomySim::FOrder> Open = Economy.Orders;
			for (const EconomySim::FOrder& Order : Open)
			{
				EconomySim::FBag Bag;
				Bag.Grams = Amount(Order.Package >= 0 ? Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams : 1.f);
				Bag.Grade = static_cast<PlantSim::EGrade>(Random.Below(5));
				Bag.Safety = Random.OneIn(3) ? Amount(30.f) : 100.f;
				const bool bFromShelf = !Shelf.Bags.empty() && Random.OneIn(2);
				Bag = bFromShelf ? EconomySim::BagForSale(Shelf.Bags.back().Bag) : Bag;
				switch (Random.Below(6))
				{
				case 0: EconomySim::AnswerOrder(Economy, Setup, Order.Id, !Random.OneIn(4), Events); break;
				case 1: case 2:
					EconomySim::AnswerOrder(Economy, Setup, Order.Id, true, Events);
					if (EconomySim::OfferBag(Economy, Setup, Order.Id, Bag, Events) == EconomySim::EOfferResult::Sold)
					{
						HeatSim::RecordSale(Home.Heat, T.Heat.Data, Random.OneIn(20));
						if (bFromShelf) { Shelf.Bags.pop_back(); }
					}
					break;
				case 3: EconomySim::AnswerHaggle(Economy, Setup, Order.Id, Random.OneIn(2) ? EconomySim::EHaggleAnswer::Hold : EconomySim::EHaggleAnswer::MeetInMiddle, Events); break;
				case 4: if (Random.OneIn(6)) { EconomySim::SendAway(Economy, Setup, Order.Id, Events); } break;
				case 5: EconomySim::GiveSample(Economy, Setup, Order.Id, Bag, Events); break; // Off without the regulars' memory
				default: break;
				}
			}
			if (Random.OneIn(50)) { EconomySim::SetPricePerGram(Economy, Setup, static_cast<EconomySim::FCents>(Random.Below(4000))); }
			if (Setup.Trust.bEnabled && Random.OneIn(30))
			{
				EconomySim::RecordTrustEvent(Economy, Setup, static_cast<int>(Random.Below(Setup.Customers.size())),
					static_cast<EconomySim::ETrustEvent>(Random.Below(EconomySim::TrustEventCount)), Amount(10.f), Events);
			}
		}

		void Attract()
		{
			HeatSim::FHeat& Heat = Home.Heat;
			HeatSim::FHourConditions Conditions;
			Conditions.SmellInHallway = Amount(1.f);
			Conditions.LightLeak = Random.OneIn(10) ? 1.f : 0.f;
			Conditions.NoiseDb = Amount(45.f);
			HeatSim::AdvanceGameHour(Heat, T.Heat.Data, Conditions);
			if (Random.OneIn(8)) { HeatSim::RecordVisitor(Heat, T.Heat.Data, Random.OneIn(3)); }
			if (Random.OneIn(100)) { HeatSim::RecordPowerBill(Heat, T.Heat.Data, Amount(150.f), 100.f); }
			if (Random.OneIn(100)) { HeatSim::RecordEvent(Heat, T.Heat.Data, static_cast<HeatSim::EHeatEvent>(Random.Below(HeatSim::EventCount)), Amount(1.f)); }
			if (Random.OneIn(24)) { HeatSim::ResolveInspection(Heat, T.Heat.Data, Random.OneIn(2), Amount(1.f)); }
			if (Random.OneIn(24)) { HeatSim::ResolveKnock(Heat, T.Heat.Data, Random.OneIn(2), Random.OneIn(2)); }
		}

		void Practice()
		{
			SkillSim::FPractices Gained;
			const SkillSim::FData& Data = T.Skills.Data;
			const SkillSim::FSource& Row = Data.Sources[Random.Below(Data.Sources.size())];
			const char* Name = Row.Source.c_str();
			switch (Row.Kind)
			{
			case SkillSim::EXpKind::Event: SkillSim::PracticeEvent(Player.Skills, Data, Name, Economy.Minute, Gained); break;
			case SkillSim::EXpKind::Recipe: SkillSim::PracticeRecipe(Player.Skills, Data, Name, Amount(10.f), Economy.Minute, Gained); break;
			case SkillSim::EXpKind::Study: SkillSim::Study(Player.Skills, Data, Name, Amount(2.f), Row.bInside, Economy.Minute, Gained); break;
			case SkillSim::EXpKind::Lesson: SkillSim::TakeLesson(Player.Skills, Data, Name, Economy.Minute, Gained); break;
			default: SkillSim::Teach(Player.Skills, Data, Name, static_cast<SkillSim::ESkill>(Random.Below(SkillSim::SkillCount)), Economy.Minute, Gained); break;
			}
		}

		FSections Everything() const
		{
			FSections All;
			All[{ Section::RunInfo, "" }] = WriteRunInfo({ "FullDemo", "build 12" });
			All[{ Section::Clock, "" }] = WriteClock({ Economy.Minute });
			All[{ Section::Plant, "Pot1" }] = WritePlant(Pot);
			All[{ Section::Batch, "Tray1" }] = WriteBatch(Tray);
			All[{ Section::GrowRoom, DemoGrowRoomSaveKey }] = WriteGrowRoom(Closet);
			All[{ Section::Scale, "Scale" }] = WriteScale(Scale);
			All[{ Section::Bags, "Shelf" }] = WriteBags(Shelf);
			All[{ Section::Supplies, "" }] = WriteSupplies(Supplies);
			All[{ Section::Heat, "Home" }] = WriteHeat(Home, T.Heat.LevelNames);
			All[{ Section::Player, SoloPlayerSaveKey }] = WritePlayer(Player, T.Skills.Data);
			for (const FChange& Each : EconomyChanges(WriteEconomy(Economy, Setup))) { All[Each.Id] = Each.Section; }
			return All;
		}

		// Saves only what changed, as the game does, then closes the game, opens it and
		// plays on from what came back.
		void SaveAndReopen()
		{
			++Restarts;
			const FSections Before = Everything();
			std::vector<FChange> Changes;
			for (const auto& [Id, Each] : Before)
			{
				Changes.push_back({ Id, false, Each });
			}
			{
				FSaveStore Store(Disk, "Run");
				if (!Store.Load(&CheckVersions).bLoaded || !Store.Apply(Changes))
				{
					Problem = "the store wouldn't take the run";
					return;
				}
			}
			FSaveStore Store(Disk, "Run");
			const FLoadReport Report = Store.Load(&CheckVersions);
			std::string Why = Report.Problem;
			const auto Find = [&Store](std::uint16_t Type) -> const FSection*
			{
				const auto Found = Store.All().lower_bound({ Type, "" });
				return Found == Store.All().end() || Found->first.Type != Type ? nullptr : &Found->second;
			};
			EconomySim::FEvents Ignored;
			std::vector<std::string> Notes;
			Economy = EconomySim::NewEconomy(Setup, 480, 1, Ignored);
			const bool bRead = Report.bLoaded && Report.Notes.empty() && Store.All() == Before
				&& ReadPlant(*Find(Section::Plant), Pot, Why) && ReadBatch(*Find(Section::Batch), Tray, Why) && ReadScale(*Find(Section::Scale), Scale, Why)
				&& ReadGrowRoom(*Find(Section::GrowRoom), Closet, Why) && ReadBags(*Find(Section::Bags), Shelf, Why) && ReadSupplies(*Find(Section::Supplies), Supplies, Why)
				&& ReadHeat(*Find(Section::Heat), T.Heat.LevelNames, Home, Why) && ReadPlayer(*Find(Section::Player), T.Skills.Data, Player, Why)
				&& ReadEconomy(Find(Section::Money), Find(Section::Orders), Find(Section::Bills), Find(Section::Regulars), Setup, Economy, Notes, Why);
			const std::string When = " at in-game minute " + std::to_string(Economy.Minute);
			if (!bRead || !Notes.empty())
			{
				Problem = "a run the game itself played was refused" + When + ": " + Why + (Notes.empty() ? "" : Notes[0]);
				return;
			}
			for (const auto& [Id, Each] : Everything())
			{
				if (!(Before.at(Id) == Each))
				{
					Problem = "section " + std::to_string(Id.Type) + " came back different" + When;
				}
			}
		}
	};
}

SIM_TEST("runs played at random, sloppily and unwisely, can be closed and opened at any hour and are exactly where they were")
{
	for (const auto* List : { &AllTables().Plants.Problems, &AllTables().Selling.Problems, &AllTables().Remembering.Problems, &AllTables().Rooms.Problems, &AllTables().Crafts.Problems,
			&AllTables().Heat.Problems, &AllTables().Skills.Problems, &AllTables().Gear.Problems })
	{
		EXPECT_TRUE(List->empty(), "the data tables have a problem: " + (List->empty() ? "" : List->front()));
	}
	const std::uint64_t Count = Rounds(10);
	int Failures = 0;
	int Restarts = 0;
	for (std::uint64_t Round = 0; Round < Count && Failures < 5; ++Round)
	{
		FRandomRun Run(Round);
		Run.Play(24 * 40);
		Restarts += Run.Restarts;
		if (!Run.Problem.empty())
		{
			++Failures;
			SimTest::Fail(__FILE__, __LINE__, "run " + std::to_string(Round) + ": " + Run.Problem);
		}
	}
	std::printf("    %llu runs of 40 days, closed and opened %d times\n", static_cast<unsigned long long>(Count), Restarts);
}
