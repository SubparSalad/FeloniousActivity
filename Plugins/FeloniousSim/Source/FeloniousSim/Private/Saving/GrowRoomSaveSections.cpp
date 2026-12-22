// The grow room part of the save. See GrowRoomSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.

#include "Saving/GrowRoomSaveSections.h"

#include "SaveLimits.h"
#include "Saving/SaveSections.h"

namespace SaveSim
{
	namespace
	{
		// The model's structs field by field, in the same order. If a size check below
		// fails to compile, a field was added to the model: save it here with a new field
		// number, then add it to these too.
		struct FAirFields
		{
			float TemperatureC;
			float VaporKpa;
			float Stir;
		};
		struct FRoomFields
		{
			PlantSim::FRoomAir Air;
			float PotWaterLost;
			float Around[PlantSim::ProblemCount];
			float TakenPerDay[PlantSim::ProblemCount];
			float WorksDays[PlantSim::ProblemCount];
		};
		struct FTroubleFields
		{
			float Level[PlantSim::ProblemCount];
			bool bShows[PlantSim::ProblemCount];
			float SoilPh;
			float Residue;
		};
	}

	static_assert(sizeof(PlantSim::FRoomAir) == sizeof(FAirFields), "PlantSim::FRoomAir changed: save its new field in GrowRoomSaveSections.cpp.");
	static_assert(sizeof(PlantSim::FGrowRoom) == sizeof(FRoomFields), "PlantSim::FGrowRoom changed: save its new field in GrowRoomSaveSections.cpp.");
	static_assert(sizeof(PlantSim::FPlantTroubles) == sizeof(FTroubleFields), "PlantSim::FPlantTroubles changed: save its new field in GrowRoomSaveSections.cpp.");

	namespace
	{
		namespace GrowRoomField
		{
			constexpr std::uint16_t RulesRow = 1;
			constexpr std::uint16_t Model = 2;
		}

		// Inside the room model object.
		namespace RoomModelField
		{
			constexpr std::uint16_t TemperatureC = 1;
			constexpr std::uint16_t VaporKpa = 2;
			constexpr std::uint16_t Stir = 3;
			constexpr std::uint16_t PotWaterLost = 4;
			constexpr std::uint16_t Problem = 5; // repeated: one object per problem that is in the room or being fought
		}

		// Inside one of the room's problems.
		namespace RoomProblemField
		{
			constexpr std::uint16_t Name = 1; // DT_GrowProblems row name
			constexpr std::uint16_t Around = 2;
			constexpr std::uint16_t TakenPerDay = 3;
			constexpr std::uint16_t WorksDays = 4;
		}

		// Inside a plant's troubles object.
		namespace TroublesField
		{
			constexpr std::uint16_t SoilPh = 1;
			constexpr std::uint16_t Residue = 2;
			constexpr std::uint16_t Problem = 3; // repeated: one object per problem the plant has
		}

		// Inside one of the plant's problems.
		namespace PlantProblemField
		{
			constexpr std::uint16_t Name = 1; // DT_GrowProblems row name
			constexpr std::uint16_t Level = 2;
			constexpr std::uint16_t Shows = 3;
		}

		const char* const DamagedRoom = "The grow room in the save is damaged.";
		const char* const DamagedTroubles = "What is wrong with the plant in the save is damaged.";

		// Far colder and far hotter than any closet gets, and still temperatures the air's
		// arithmetic can work with. Like everything in SaveLimits.h, never tune these.
		constexpr float ColdestC = -100.f;
		constexpr float HottestC = 1000.f;
		constexpr float HighestPh = 14.f; // where the scale ends

		// A share of 1. One a little over is an old rounding, not damage, so it is brought back to 1.
		bool ReadShare(float& Value)
		{
			if (!Limits::IsAmount(Value) || Value > Limits::HighestShare)
			{
				return false;
			}
			Value = Value > 1.f ? 1.f : Value;
			return true;
		}
	}

	// ---- What is wrong with a plant ----

	bool HasTroubles(const PlantSim::FPlantTroubles& Troubles)
	{
		if (Troubles.SoilPh != 0.f || Troubles.Residue != 0.f)
		{
			return true;
		}
		for (int Index = 0; Index < PlantSim::ProblemCount; ++Index)
		{
			if (Troubles.Level[Index] != 0.f || Troubles.bShows[Index])
			{
				return true;
			}
		}
		return false;
	}

	void WriteTroublesModel(FFieldWriter& Out, const PlantSim::FPlantTroubles& Troubles)
	{
		Out.WriteFloat(TroublesField::SoilPh, Troubles.SoilPh);
		Out.WriteFloat(TroublesField::Residue, Troubles.Residue);
		for (int Index = 0; Index < PlantSim::ProblemCount; ++Index)
		{
			if (Troubles.Level[Index] != 0.f || Troubles.bShows[Index])
			{
				FFieldWriter Entry;
				Entry.WriteString(PlantProblemField::Name, PlantSim::ProblemName(static_cast<PlantSim::EProblem>(Index)));
				Entry.WriteFloat(PlantProblemField::Level, Troubles.Level[Index]);
				Entry.WriteBool(PlantProblemField::Shows, Troubles.bShows[Index]);
				Out.WriteObject(TroublesField::Problem, Entry);
			}
		}
	}

	bool ReadTroublesModel(const FFieldReader& In, PlantSim::FPlantTroubles& Out, std::string& OutProblem)
	{
		PlantSim::FPlantTroubles Troubles;
		const bool bHasPh = In.ReadFloat(TroublesField::SoilPh, Troubles.SoilPh);
		In.ReadFloat(TroublesField::Residue, Troubles.Residue);
		if (!In.IsValid() || !bHasPh || !Limits::IsAmount(Troubles.SoilPh) || Troubles.SoilPh > HighestPh || !ReadShare(Troubles.Residue))
		{
			OutProblem = DamagedTroubles;
			return false;
		}
		for (const FFieldReader& Entry : In.ReadObjects(TroublesField::Problem))
		{
			std::string Name;
			float Level = 0.f;
			bool bShows = false;
			Entry.ReadString(PlantProblemField::Name, Name);
			Entry.ReadFloat(PlantProblemField::Level, Level);
			Entry.ReadBool(PlantProblemField::Shows, bShows);
			if (!Entry.IsValid() || !ReadShare(Level))
			{
				OutProblem = DamagedTroubles;
				return false;
			}
			PlantSim::EProblem Problem = PlantSim::EProblem::None;
			if (PlantSim::FindProblem(Name, Problem) && Problem != PlantSim::EProblem::None)
			{
				Troubles.Level[static_cast<int>(Problem)] = Level;
				Troubles.bShows[static_cast<int>(Problem)] = bShows;
			}
		}
		Out = Troubles;
		return true;
	}

	// ---- The room ----

	FSection WriteGrowRoom(const FGrowRoomSave& Closet)
	{
		const PlantSim::FGrowRoom& Room = Closet.Room;
		FFieldWriter Model;
		Model.WriteFloat(RoomModelField::TemperatureC, Room.Air.TemperatureC);
		Model.WriteFloat(RoomModelField::VaporKpa, Room.Air.VaporKpa);
		Model.WriteFloat(RoomModelField::Stir, Room.Air.Stir);
		Model.WriteFloat(RoomModelField::PotWaterLost, Room.PotWaterLost);
		for (int Index = 0; Index < PlantSim::ProblemCount; ++Index)
		{
			if (Room.Around[Index] != 0.f || Room.TakenPerDay[Index] != 0.f || Room.WorksDays[Index] != 0.f)
			{
				FFieldWriter Entry;
				Entry.WriteString(RoomProblemField::Name, PlantSim::ProblemName(static_cast<PlantSim::EProblem>(Index)));
				Entry.WriteFloat(RoomProblemField::Around, Room.Around[Index]);
				Entry.WriteFloat(RoomProblemField::TakenPerDay, Room.TakenPerDay[Index]);
				Entry.WriteFloat(RoomProblemField::WorksDays, Room.WorksDays[Index]);
				Model.WriteObject(RoomModelField::Problem, Entry);
			}
		}
		FFieldWriter Out;
		Out.WriteString(GrowRoomField::RulesRow, Closet.RulesRow);
		Out.WriteObject(GrowRoomField::Model, Model);
		return FinishSection(GrowRoomVersion, Out);
	}

	bool ReadGrowRoom(const FSection& Section, FGrowRoomSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, GrowRoomVersion, "grow room", In, OutProblem))
		{
			return false;
		}

		// Built here and copied out only once it all checks out.
		FGrowRoomSave Closet;
		PlantSim::FGrowRoom& Room = Closet.Room;
		FFieldReader Model;
		const bool bHasAir = In.ReadString(GrowRoomField::RulesRow, Closet.RulesRow) && In.ReadObject(GrowRoomField::Model, Model)
			&& Model.ReadFloat(RoomModelField::TemperatureC, Room.Air.TemperatureC) && Model.ReadFloat(RoomModelField::VaporKpa, Room.Air.VaporKpa);
		Model.ReadFloat(RoomModelField::Stir, Room.Air.Stir);
		Model.ReadFloat(RoomModelField::PotWaterLost, Room.PotWaterLost);
		if (!bHasAir || !Model.IsValid()
			|| !Limits::IsNumber(Room.Air.TemperatureC) || Room.Air.TemperatureC < ColdestC || Room.Air.TemperatureC > HottestC
			|| !Limits::IsAmount(Room.Air.VaporKpa) || !ReadShare(Room.Air.Stir) || !Limits::IsAmount(Room.PotWaterLost))
		{
			OutProblem = DamagedRoom;
			return false;
		}
		for (const FFieldReader& Entry : Model.ReadObjects(RoomModelField::Problem))
		{
			std::string Name;
			float Around = 0.f;
			float TakenPerDay = 0.f;
			float WorksDays = 0.f;
			Entry.ReadString(RoomProblemField::Name, Name);
			Entry.ReadFloat(RoomProblemField::Around, Around);
			Entry.ReadFloat(RoomProblemField::TakenPerDay, TakenPerDay);
			Entry.ReadFloat(RoomProblemField::WorksDays, WorksDays);
			if (!Entry.IsValid() || !ReadShare(Around) || !Limits::IsAmount(TakenPerDay) || !Limits::IsAmount(WorksDays))
			{
				OutProblem = DamagedRoom;
				return false;
			}
			PlantSim::EProblem Problem = PlantSim::EProblem::None;
			if (PlantSim::FindProblem(Name, Problem) && Problem != PlantSim::EProblem::None)
			{
				Room.Around[static_cast<int>(Problem)] = Around;
				Room.TakenPerDay[static_cast<int>(Problem)] = TakenPerDay;
				Room.WorksDays[static_cast<int>(Problem)] = WorksDays;
			}
		}
		Out = Closet;
		return true;
	}
}
