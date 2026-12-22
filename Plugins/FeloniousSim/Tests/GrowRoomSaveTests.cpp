// Automated tests for saving and loading a grow room (section 12) and what is wrong
// with a plant (inside section 10). Run them with: bash Tools/test-sim.sh
//
// What they check:
//   - every number comes back exactly as it was saved, bit for bit;
//   - a grow saved and loaded every few hours goes exactly like one that never was: the
//     same air, mites, mold, traps, warnings and harvest;
//   - a plant from before demo version 4 is saved byte for byte as it always was;
//   - problems are saved by name, so a new row in DT_GrowProblems keeps old saves right;
//   - damaged numbers are refused, and whatever does load keeps playing;
//   - the save in Tests/Fixtures/GrowRoomVersion1 still loads (saves must never break).

#include "GrowRoomData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Growing/GrowProblems.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

using namespace PlantSim;
using namespace SaveSim;
using SimTest::SameBits;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const SimTest::FGrowRoomData& Rooms()
	{
		static const SimTest::FGrowRoomData Loaded = SimTest::LoadGrowRoomData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const FRoomRules& Air()
	{
		static const FRoomRules Played = PlayedRoomRules(Rooms().Room("Demo"), 4);
		return Played;
	}

	const FProblemRules& Problems()
	{
		static const FProblemRules Played = PlayedProblems(Rooms().Troubles, 4);
		return Played;
	}

	bool SameTroubles(const FPlantTroubles& A, const FPlantTroubles& B)
	{
		bool bSame = SameBits(A.SoilPh, B.SoilPh) && SameBits(A.Residue, B.Residue);
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			bSame = bSame && SameBits(A.Level[Index], B.Level[Index]) && A.bShows[Index] == B.bShows[Index];
		}
		return bSame;
	}

	bool SameRoom(const FGrowRoom& A, const FGrowRoom& B)
	{
		bool bSame = SameBits(A.Air.TemperatureC, B.Air.TemperatureC) && SameBits(A.Air.VaporKpa, B.Air.VaporKpa)
			&& SameBits(A.Air.Stir, B.Air.Stir) && SameBits(A.PotWaterLost, B.PotWaterLost);
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			bSame = bSame && SameBits(A.Around[Index], B.Around[Index]) && SameBits(A.TakenPerDay[Index], B.TakenPerDay[Index])
				&& SameBits(A.WorksDays[Index], B.WorksDays[Index]);
		}
		return bSame;
	}

	// Every field different, and none of them at its default.
	FGrowRoomSave EveryRoomField()
	{
		FGrowRoomSave Closet;
		Closet.RulesRow = "Demo";
		Closet.Room.Air = FRoomAir{ 26.3f, 1.77f, 0.61f };
		Closet.Room.PotWaterLost = 0.013f;
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			const float Step = static_cast<float>(Index + 1);
			Closet.Room.Around[Index] = Step / 11.f;
			Closet.Room.TakenPerDay[Index] = Step / 13.f;
			Closet.Room.WorksDays[Index] = Step / 1.7f;
		}
		return Closet;
	}

	FPlantTroubles EveryTroubleField()
	{
		FPlantTroubles Troubles;
		Troubles.SoilPh = 6.13f;
		Troubles.Residue = 0.37f;
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			Troubles.Level[Index] = static_cast<float>(Index + 1) / 12.f;
			Troubles.bShows[Index] = Index % 2 == 0;
		}
		return Troubles;
	}

	FPlantSave PotWith(const FPlantTroubles& Troubles)
	{
		FPlantSave Pot;
		Pot.bHasPlant = true;
		Pot.StrainRow = "ShortNotice";
		Pot.RulesRow = "Demo";
		Pot.Plant = NewPlant(Plants().RulesRow("Demo"));
		Pot.Troubles = Troubles;
		return Pot;
	}

	// One closet with two pots, run by somebody who makes every kind of mistake and tries every remedy.
	struct FCloset
	{
		FGrowRoom Room;
		FPlant Plant[2];
		FPlantTroubles Troubles[2];
		std::uint32_t Appeared = 0;
		std::uint32_t Cured = 0;
	};

	FCloset NewCloset()
	{
		FCloset Closet;
		Closet.Room = NewGrowRoom(Air(), Problems());
		for (int Pot = 0; Pot < 2; ++Pot)
		{
			Closet.Plant[Pot] = NewPlant(Plants().RulesRow("Demo"));
			Closet.Troubles[Pot] = NewTroubles(Air());
		}
		return Closet;
	}

	// What they do in this hour depends only on the hour, so two closets get the same care.
	void RunHour(FCloset& Closet, int Hour)
	{
		const FRules& Rules = Plants().RulesRow("Demo");
		const FStrain& Strain = Plants().Strain("ShortNotice");
		const bool bLearned = Hour >= HoursPerDay * 4; // then they water with care and good water, so problems get cured too
		if (bLearned)
		{
			for (int Pot = 0; Pot < 2; ++Pot)
			{
				if (Closet.Plant[Pot].Water < 0.35f)
				{
					WaterPot(Closet.Plant[Pot], Closet.Troubles[Pot], Rules, Air(), 0.4f, 100.f);
				}
				if (Closet.Plant[Pot].Feed < 0.35f)
				{
					FeedPot(Closet.Plant[Pot], Closet.Troubles[Pot], Air(), 0.25f);
				}
			}
		}
		else if (Hour % 30 == 5)
		{
			WaterPot(Closet.Plant[0], Closet.Troubles[0], Rules, Air(), 0.7f, 0.f);
			FeedPot(Closet.Plant[0], Closet.Troubles[0], Air(), 0.3f);
		}
		if (!bLearned && Hour % 9 == 0) // until then the second pot never dries
		{
			WaterPot(Closet.Plant[1], Closet.Troubles[1], Rules, Air(), 0.5f, 50.f);
		}
		if (Hour % 60 == 59)
		{
			auto Remedy = Rooms().Remedies.begin();
			std::advance(Remedy, (Hour / 60) % static_cast<int>(Rooms().Remedies.size()));
			UseRemedy(Remedy->second, Closet.Room, &Closet.Plant[0], &Closet.Troubles[0], Air(), Problems());
		}
		if (Hour % 110 == 70)
		{
			BringIn(Closet.Room, EProblem::SpiderMites, 0.15f); // a gifted cutting that wasn't clean
		}
		const bool bLamp = Hour % HoursPerDay < 18;
		FRoomGear Gear;
		Gear.LampWatts = Hour % 200 < 100 ? 200.f : 75.f; // hot spells for mites, damp ones for mold
		Gear.bLampOn = bLamp;
		Gear.CoolingWatts = Hour % 200 < 100 ? 150.f : 0.f;
		FRoomPot Pots[2];
		for (int Pot = 0; Pot < 2; ++Pot)
		{
			Pots[Pot].Plant = &Closet.Plant[Pot];
			Pots[Pot].Troubles = &Closet.Troubles[Pot];
			Pots[Pot].Strain = &Strain;
			Pots[Pot].Light = FLight{ bLamp ? 0.4f : 0.f, 0.f };
		}
		AdvanceGrowRoom(Closet.Room, Pots, 2, Gear, Rules, Air(), Problems());
		for (const FRoomPot& Pot : Pots)
		{
			Closet.Appeared |= Pot.Appeared;
			Closet.Cured |= Pot.Cured;
		}
	}

	// True if every number is real, so nothing downstream can break on it.
	bool AllReal(const FCloset& Closet)
	{
		bool bReal = std::isfinite(Closet.Room.Air.TemperatureC) && std::isfinite(Closet.Room.Air.VaporKpa) && std::isfinite(Closet.Room.PotWaterLost);
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			bReal = bReal && std::isfinite(Closet.Room.Around[Index]) && std::isfinite(Closet.Room.WorksDays[Index]);
			for (const FPlantTroubles& Troubles : Closet.Troubles)
			{
				bReal = bReal && Troubles.Level[Index] >= 0.f && Troubles.Level[Index] <= 1.f && std::isfinite(Troubles.SoilPh) && std::isfinite(Troubles.Residue);
			}
		}
		for (const FPlant& Plant : Closet.Plant)
		{
			bReal = bReal && std::isfinite(Plant.BudGrams) && std::isfinite(Plant.Health) && std::isfinite(Plant.Water);
		}
		return bReal;
	}
}

SIM_TEST("every field of a grow room and of a plant's troubles survives a save, bit for bit")
{
	const FGrowRoomSave Closet = EveryRoomField();
	FGrowRoomSave Back;
	std::string Problem;
	EXPECT_TRUE(ReadGrowRoom(WriteGrowRoom(Closet), Back, Problem), "the room reads back: " + Problem);
	EXPECT_TRUE(Back.RulesRow == "Demo" && SameRoom(Closet.Room, Back.Room), "every field of the room is the same");

	const FPlantSave Pot = PotWith(EveryTroubleField());
	FPlantSave PotBack;
	EXPECT_TRUE(ReadPlant(WritePlant(Pot), PotBack, Problem), "the plant reads back: " + Problem);
	EXPECT_TRUE(SameTroubles(Pot.Troubles, PotBack.Troubles), "with everything that is wrong with it");

	// One problem on its own, so none of them is hiding behind another.
	for (int Index = 0; Index < ProblemCount; ++Index)
	{
		FPlantTroubles One;
		One.SoilPh = 6.5f;
		One.Level[Index] = 0.25f;
		FPlantSave OneBack;
		EXPECT_TRUE(ReadPlant(WritePlant(PotWith(One)), OneBack, Problem) && SameTroubles(One, OneBack.Troubles),
			std::string(ProblemName(static_cast<EProblem>(Index))) + " alone comes back");
	}
}

SIM_TEST("a plant from before version 4 is saved byte for byte as it always was, and an older save has nothing wrong with it")
{
	const FPlantSave Before = PotWith(FPlantTroubles{});
	FPlantSave With = Before;
	With.Troubles = NewTroubles(Air());
	EXPECT_TRUE(!HasTroubles(Before.Troubles) && HasTroubles(With.Troubles), "only a plant in a version 4 room has anything to save");
	EXPECT_TRUE(!HasTroubles(NewTroubles(PlayedRoomRules(Rooms().Room("Demo"), 3))), "in version 3 it has nothing");

	const FFieldReader Fields(WritePlant(Before).Payload);
	FFieldReader Extra;
	EXPECT_TRUE(!Fields.ReadObject(10, Extra), "no field for troubles is written");
	const FFieldReader FieldsWith(WritePlant(With).Payload);
	EXPECT_TRUE(FieldsWith.ReadObject(10, Extra), "and there is one once the plant has some");

	FPlantSave Loaded;
	Loaded.Troubles = EveryTroubleField();
	std::string Problem;
	EXPECT_TRUE(ReadPlant(WritePlant(Before), Loaded, Problem) && SameTroubles(Loaded.Troubles, FPlantTroubles{}), "an older save loads with nothing wrong");

	FPlantSave EmptyPot;
	EmptyPot.Troubles = EveryTroubleField();
	EXPECT_TRUE(ReadPlant(WritePlant(EmptyPot), Loaded, Problem) && SameTroubles(Loaded.Troubles, FPlantTroubles{}), "and an empty pot has none");
}

SIM_TEST("a grow saved and loaded every five hours goes exactly like one that never was")
{
	FCloset Straight = NewCloset();
	FCloset Saved = NewCloset();
	bool bSameAllAlong = true;
	int Loads = 0;
	for (int Hour = 0; Hour < HoursPerDay * 20; ++Hour)
	{
		RunHour(Straight, Hour);
		RunHour(Saved, Hour);
		if (Hour % 5 == 4)
		{
			std::string Problem;
			FGrowRoomSave Room{ "Demo", Saved.Room };
			FGrowRoomSave RoomBack;
			EXPECT_TRUE(ReadGrowRoom(WriteGrowRoom(Room), RoomBack, Problem), "the room loads: " + Problem);
			Saved.Room = RoomBack.Room;
			for (int Pot = 0; Pot < 2; ++Pot)
			{
				FPlantSave Before = PotWith(Saved.Troubles[Pot]);
				Before.Plant = Saved.Plant[Pot];
				FPlantSave After;
				EXPECT_TRUE(ReadPlant(WritePlant(Before), After, Problem), "the plant loads: " + Problem);
				Saved.Plant[Pot] = After.Plant;
				Saved.Troubles[Pot] = After.Troubles;
			}
			++Loads;
		}
		bSameAllAlong = bSameAllAlong && SameRoom(Straight.Room, Saved.Room)
			&& SameTroubles(Straight.Troubles[0], Saved.Troubles[0]) && SameTroubles(Straight.Troubles[1], Saved.Troubles[1])
			&& SameBits(Straight.Plant[0].BudGrams, Saved.Plant[0].BudGrams) && SameBits(Straight.Plant[1].Health, Saved.Plant[1].Health);
	}
	EXPECT_GT(Loads, 90, "it was loaded many times");
	EXPECT_TRUE(bSameAllAlong, "the same closet every hour");
	int Seen = 0;
	for (std::uint32_t Bits = Straight.Appeared; Bits != 0; Bits &= Bits - 1)
	{
		++Seen;
	}
	EXPECT_GE(Seen, 4, "and plenty went wrong in it");
	EXPECT_TRUE(Straight.Appeared == Saved.Appeared && Straight.Cured == Saved.Cured, "no warning is given twice or lost over a load");
	EXPECT_TRUE(Straight.Cured != 0, "and some of it was cured along the way");
}

SIM_TEST("problems are saved by name: one the game no longer has is left out, and everything else loads")
{
	// A room and a plant with one problem that doesn't exist, written the way the save code writes them.
	const auto Entry = [](const char* Name)
	{
		FFieldWriter One;
		One.WriteString(1, Name);
		One.WriteFloat(2, 0.5f);
		return One;
	};
	FFieldWriter Model;
	Model.WriteFloat(1, 24.f);
	Model.WriteFloat(2, 1.5f);
	Model.WriteObject(5, Entry("Locusts"));
	Model.WriteObject(5, Entry("SpiderMites"));
	FFieldWriter Out;
	Out.WriteString(1, "Demo");
	Out.WriteObject(2, Model);
	FGrowRoomSave Closet;
	std::string Problem;
	EXPECT_TRUE(ReadGrowRoom(FinishSection(GrowRoomVersion, Out), Closet, Problem), "the room loads: " + Problem);
	for (int Index = 0; Index < ProblemCount; ++Index)
	{
		EXPECT_NEAR(Closet.Room.Around[Index], Index == static_cast<int>(EProblem::SpiderMites) ? 0.5 : 0.0, 1e-9, ProblemName(static_cast<EProblem>(Index)));
	}
}

SIM_TEST("a room or a plant's troubles with broken numbers is refused, and nothing already loaded changes")
{
	const float Bad[] = { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -1000.f, 3.4e38f };
	const auto RoomRefused = [](const std::function<void(FGrowRoom&)>& Break, const std::string& What)
	{
		FGrowRoomSave Broken = EveryRoomField();
		Break(Broken.Room);
		FGrowRoomSave Out;
		Out.RulesRow = "untouched";
		std::string Problem;
		EXPECT_TRUE(!ReadGrowRoom(WriteGrowRoom(Broken), Out, Problem) && !Problem.empty() && Out.RulesRow == "untouched", What + " is refused");
	};
	const auto PlantRefused = [](const std::function<void(FPlantTroubles&)>& Break, const std::string& What)
	{
		FPlantTroubles Broken = EveryTroubleField();
		Break(Broken);
		FPlantSave Out;
		Out.StrainRow = "untouched";
		std::string Problem;
		EXPECT_TRUE(!ReadPlant(WritePlant(PotWith(Broken)), Out, Problem) && !Problem.empty() && Out.StrainRow == "untouched", What + " is refused");
	};
	for (const float Value : Bad)
	{
		const std::string Of = " of " + std::to_string(Value);
		RoomRefused([Value](FGrowRoom& Room) { Room.Air.TemperatureC = Value; }, "a temperature" + Of);
		RoomRefused([Value](FGrowRoom& Room) { Room.Air.VaporKpa = Value; }, "damp" + Of);
		RoomRefused([Value](FGrowRoom& Room) { Room.Air.Stir = Value; }, "stirring" + Of);
		RoomRefused([Value](FGrowRoom& Room) { Room.PotWaterLost = Value; }, "water from the pots" + Of);
		RoomRefused([Value](FGrowRoom& Room) { Room.Around[4] = Value; }, "mites around the room" + Of);
		RoomRefused([Value](FGrowRoom& Room) { Room.TakenPerDay[5] = Value; }, "a trap's catch" + Of);
		RoomRefused([Value](FGrowRoom& Room) { Room.WorksDays[5] = Value; }, "a trap's days left" + Of);
		PlantRefused([Value](FPlantTroubles& Troubles) { Troubles.SoilPh = Value; }, "a pH" + Of);
		PlantRefused([Value](FPlantTroubles& Troubles) { Troubles.Residue = Value; }, "leaf spray" + Of);
		PlantRefused([Value](FPlantTroubles& Troubles) { Troubles.Level[7] = Value; }, "bud rot" + Of);
	}

	// Bytes that belong to something else must never load as a fresh, clean closet.
	FGrowRoomSave Out;
	std::string Problem;
	FSection Empty;
	Empty.Version = GrowRoomVersion;
	EXPECT_TRUE(!ReadGrowRoom(Empty, Out, Problem), "a section with no room in it is refused");
	EXPECT_TRUE(!ReadGrowRoom(WriteClock(FClockSave{ 500 }), Out, Problem), "and so is the clock's");
}

SIM_TEST("damaged grow room bytes never crash the game, and whatever still loads keeps growing")
{
	FCloset Start = NewCloset();
	for (int Hour = 0; Hour < HoursPerDay * 9; ++Hour)
	{
		RunHour(Start, Hour);
	}
	const FSection RoomSaved = WriteGrowRoom({ "Demo", Start.Room });
	FPlantSave Pot = PotWith(Start.Troubles[0]);
	Pot.Plant = Start.Plant[0];
	const FSection PlantSaved = WritePlant(Pot);

	int Loaded = 0;
	bool bAllSane = true;
	const auto PlayOn = [&](FCloset Closet)
	{
		++Loaded;
		for (int Hour = 0; Hour < 30; ++Hour)
		{
			RunHour(Closet, Hour);
		}
		bAllSane = bAllSane && AllReal(Closet);
	};
	const auto Check = [&](const FSection& Damaged, bool bRoom)
	{
		std::string Problem;
		FCloset Closet = Start;
		FGrowRoomSave Room;
		FPlantSave Plant;
		if (bRoom && ReadGrowRoom(Damaged, Room, Problem))
		{
			Closet.Room = Room.Room;
			PlayOn(Closet);
		}
		else if (!bRoom && ReadPlant(Damaged, Plant, Problem))
		{
			Closet.Troubles[0] = Plant.Troubles; // the plant's own numbers have their own tests
			PlayOn(Closet);
		}
	};
	std::uint64_t State = 0x5EEDull;
	for (const bool bRoom : { true, false })
	{
		const FSection& Saved = bRoom ? RoomSaved : PlantSaved;
		for (std::size_t Length = 0; Length < Saved.Payload.size(); Length += 5)
		{
			FSection Cut = Saved;
			Cut.Payload.resize(Length);
			Check(Cut, bRoom);
		}
		for (int Round = 0; Round < 3000; ++Round)
		{
			FSection Flipped = Saved;
			for (int Change = 0; Change < 2; ++Change)
			{
				State = State * 6364136223846793005ull + 1442695040888963407ull;
				Flipped.Payload[static_cast<std::size_t>((State >> 33) % Flipped.Payload.size())] = static_cast<std::uint8_t>(State >> 24);
			}
			Check(Flipped, bRoom);
		}
	}
	EXPECT_GT(Loaded, 100, "some damage can't be told from a real save");
	EXPECT_TRUE(bAllSane, "and every one of those keeps playing with real numbers");
}

SIM_TEST("a grow room saved by a newer version of the game is refused, and so is the whole save that holds it")
{
	FSection Newer = WriteGrowRoom(EveryRoomField());
	Newer.Version = GrowRoomVersion + 1;
	FGrowRoomSave Out;
	std::string Problem;
	EXPECT_TRUE(!ReadGrowRoom(Newer, Out, Problem) && Problem.find("newer") != std::string::npos, "the section is refused: " + Problem);
	FSections Save;
	Save[FSectionId{ Section::GrowRoom, DemoGrowRoomSaveKey }] = Newer;
	EXPECT_TRUE(CurrentVersionOf(Section::GrowRoom) == GrowRoomVersion, "the version check knows grow rooms");
	EXPECT_TRUE(!CheckVersions(Save, Problem), "the save as a whole is refused, so nothing writes over it");
}

SIM_TEST("the grow room save in Tests/Fixtures/GrowRoomVersion1 still loads (saves must never break)")
{
	// Made by the first version of the grow room save code. It must keep loading, with
	// these exact values, in every later version of the game. Never change or
	// regenerate it: when the section's version goes up, add a new fixture beside it
	// and keep this test.
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/GrowRoomVersion1/";
	SimTest::FMemoryStorage Disk;
	bool bRead = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bRead);
	EXPECT_TRUE(bRead, "the fixture file was found in " + Folder);

	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), "the save loads cleanly: " + Report.Problem);
	const auto Section = [&Loaded](std::uint16_t Type, const char* Key)
	{
		const auto Found = Loaded.find(FSectionId{ Type, Key });
		return Found != Loaded.end() ? Found->second : FSection{};
	};
	const auto Of = [](EProblem Problem) { return static_cast<int>(Problem); };
	std::string Problem;

	FGrowRoomSave Closet;
	EXPECT_TRUE(ReadGrowRoom(Section(Section::GrowRoom, "Closet"), Closet, Problem), "the closet loads: " + Problem);
	EXPECT_TRUE(Closet.RulesRow == "Demo" && Closet.Room.Air.TemperatureC == 27.25f && Closet.Room.Air.VaporKpa == 1.875f
		&& Closet.Room.Air.Stir == 0.5f && Closet.Room.PotWaterLost == 0.015625f, "its air");
	EXPECT_TRUE(Closet.Room.Around[Of(EProblem::SpiderMites)] == 0.125f && Closet.Room.Around[Of(EProblem::PowderyMildew)] == 0.0625f
		&& Closet.Room.Around[Of(EProblem::BudRot)] == 0.f, "the mites and mildew around the room");
	EXPECT_TRUE(Closet.Room.TakenPerDay[Of(EProblem::FungusGnats)] == 1.5f && Closet.Room.WorksDays[Of(EProblem::FungusGnats)] == 3.75f, "a sticky trap with days left");

	FPlantSave Pot;
	EXPECT_TRUE(ReadPlant(Section(Section::Plant, "Pot1"), Pot, Problem), "the plant loads: " + Problem);
	EXPECT_TRUE(Pot.Troubles.SoilPh == 5.75f && Pot.Troubles.Residue == 0.25f, "its soil and the spray on its leaves");
	EXPECT_TRUE(Pot.Troubles.Level[Of(EProblem::SpiderMites)] == 0.375f && Pot.Troubles.bShows[Of(EProblem::SpiderMites)], "the mites the player has seen");
	EXPECT_TRUE(Pot.Troubles.Level[Of(EProblem::BudRot)] == 0.03125f && !Pot.Troubles.bShows[Of(EProblem::BudRot)], "and the rot they haven't");

	FBatchSave Tray;
	EXPECT_TRUE(ReadBatch(Section(Section::Batch, "Tray1"), Tray, Problem) && Tray.Batch.Taint == 6.5f && Tray.Batch.MoldDays == 1.25f, "a batch cut with spray and mold on it");
}
