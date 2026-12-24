// The lamps in the save. See LampSaveSections.h.

#include "Saving/LampSaveSections.h"

#include <cmath>

namespace SaveSim
{
	namespace
	{
		constexpr std::uint16_t LampField = 1;
		constexpr std::uint16_t GearField = 1;
		constexpr std::uint16_t SpotField = 2;
		constexpr std::uint16_t HeightField = 3;
		constexpr std::uint16_t OnField = 4;
		constexpr float HighestLampCm = 1000.f; // higher than any room
	}

	FSection WriteLamps(const FLampsSave& Lamps)
	{
		FFieldWriter Out;
		for (const FLampSave& Lamp : Lamps.Lamps)
		{
			Out.WriteObjectWith(LampField, [&Lamp](FFieldWriter& Entry)
			{
				Entry.WriteString(GearField, Lamp.GearRow);
				Entry.WriteString(SpotField, Lamp.SpotRow);
				Entry.WriteFloat(HeightField, Lamp.HeightCm);
				Entry.WriteBool(OnField, Lamp.bOn);
			});
		}
		return FinishSection(LampsVersion, Out);
	}

	bool ReadLamps(const FSection& Section, FLampsSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, LampsVersion, "lamps", In, OutProblem))
		{
			return false;
		}
		FLampsSave Lamps;
		for (const FFieldReader& Entry : In.ReadObjects(LampField))
		{
			FLampSave Lamp;
			Entry.ReadString(GearField, Lamp.GearRow);
			Entry.ReadString(SpotField, Lamp.SpotRow);
			Entry.ReadFloat(HeightField, Lamp.HeightCm);
			Entry.ReadBool(OnField, Lamp.bOn);
			if (!Entry.IsValid() || Lamp.GearRow.empty() || Lamp.SpotRow.empty() || !(Lamp.HeightCm >= 0.f && Lamp.HeightCm <= HighestLampCm))
			{
				OutProblem = "A lamp in the save is damaged.";
				return false;
			}
			Lamps.Lamps.push_back(Lamp);
		}
		if (Lamps.Lamps.empty())
		{
			OutProblem = "The save's lamps are missing.";
			return false;
		}
		Out = Lamps;
		return true;
	}
}
