// The air of a grow space, in plain C++. See GrowRoom.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Growing/GrowRoom.h"

#include "Core/PresetRows.h"

#include <cmath>

namespace PlantSim
{
	namespace
	{
		// Physics, not balance: how water behaves in air.
		constexpr float ZeroCelsiusInKelvin = 273.15f;
		constexpr float GramsPerLiter = 1000.f;
		constexpr float KpaTimesCubicMeterPerGramKelvin = 1.f / 2165.f; // the pressure one gram of water adds to one cubic meter of air

		float Clamp01(float Value)
		{
			return Value < 0.f ? 0.f : (Value > 1.f ? 1.f : Value);
		}

		// An amount from outside the model: anything that isn't a real number, or is below nothing, counts as none.
		float Amount(float Value)
		{
			return std::isfinite(Value) && Value > 0.f ? Value : 0.f;
		}

		// The most water air this warm can hold, in kPa (the Tetens formula). Warm air holds more.
		float MostVaporKpa(float TemperatureC)
		{
			return 0.61078f * std::exp(17.27f * TemperatureC / (TemperatureC + 237.3f));
		}

		// The share of the way to where it is heading that something gets in one hour. Always between
		// 0 and 1, however fast it goes, so nothing in the room can overshoot.
		float SettledInAnHour(float PerHour)
		{
			return PerHour > 0.f ? 1.f - std::exp(-PerHour) : 0.f;
		}
	}

	FRoomRules PlayedRoomRules(const FRoomRules& Row, int DemoVersion)
	{
		FRoomRules Played = Row;
		Played.bGrowProblems = Row.bGrowProblems && PresetRows::InPlay(Row.Version, DemoVersion);
		if (Row.SoakedHarvestVersion <= 0 || !PresetRows::InPlay(Row.SoakedHarvestVersion, DemoVersion))
		{
			Played.SoakedHarvestMoldDays = 0.f;
			Played.BadBatchSafety = 0.f;
		}
		return Played;
	}

	FRoomAir NewRoomAir(const FRoomRules& Rules)
	{
		FRoomAir Air;
		Air.TemperatureC = Rules.OutsideTempC;
		Air.VaporKpa = Rules.OutsideHumidity * MostVaporKpa(Rules.OutsideTempC);
		return Air;
	}

	void AdvanceRoomAir(FRoomAir& Air, const FRoomRules& Rules, const FRoomGear& Gear, float PotWaterLost)
	{
		// Heat: every watt that goes in has to leak out, or be carried out, before it stops getting warmer.
		const float Cooling = Amount(Gear.CoolingWatts);
		const float Heating = (Gear.bLampOn ? Amount(Gear.LampWatts) : 0.f) + Amount(Gear.GearWatts);
		const float HeatLoss = Gear.bDoorOpen ? Rules.HeatLossOpen : Rules.HeatLossShut;
		if (HeatLoss > 0.f)
		{
			// An exhaust pulls the studio's air in, so it can't make the closet colder than the studio.
			const float Left = Heating > Cooling ? Heating - Cooling : 0.f;
			const float Heading = Rules.OutsideTempC + Left / HeatLoss;
			const float Speed = Rules.HeatHeld > 0.f ? SettledInAnHour(HeatLoss / Rules.HeatHeld) : 1.f;
			Air.TemperatureC += (Heading - Air.TemperatureC) * Speed;
		}

		// Water: what the pots give off leaves with the air that swaps in and out.
		const float Swaps = (Gear.bDoorOpen ? Rules.AirSwapsOpen : Rules.AirSwapsShut) + Cooling * Rules.AirSwapsPerCoolingWatt;
		if (Swaps > 0.f && Rules.RoomCubicMeters > 0.f)
		{
			const float OutsideVapor = Rules.OutsideHumidity * MostVaporKpa(Rules.OutsideTempC);
			const float Grams = Amount(PotWaterLost) * Rules.PotLiters * GramsPerLiter;
			const float Added = Grams / (Rules.RoomCubicMeters * Swaps)
				* (Air.TemperatureC + ZeroCelsiusInKelvin) * KpaTimesCubicMeterPerGramKelvin;
			Air.VaporKpa += (OutsideVapor + Added - Air.VaporKpa) * SettledInAnHour(Swaps);
		}
		// Air can't hold more than its fill. The rest ends up as drops on the walls.
		const float Most = MostVaporKpa(Air.TemperatureC);
		Air.VaporKpa = Air.VaporKpa > Most ? Most : Amount(Air.VaporKpa);

		Air.Stir = Rules.FullAirflow > 0.f ? Clamp01(Amount(Gear.Airflow) / Rules.FullAirflow) : 0.f;
	}

	float Humidity(const FRoomAir& Air)
	{
		return Clamp01(Air.VaporKpa / MostVaporKpa(Air.TemperatureC));
	}

	float DrynessKpa(const FRoomAir& Air)
	{
		return MostVaporKpa(Air.TemperatureC) * (1.f - Humidity(Air));
	}

	float SoilDrying(const FRoomAir& Air, const FRoomRules& Rules)
	{
		if (Rules.SoilDryingKpa <= 0.f)
		{
			return 1.f;
		}
		const float Speed = DrynessKpa(Air) / Rules.SoilDryingKpa;
		return Speed < Rules.SoilDryingLeast ? Rules.SoilDryingLeast : (Speed > Rules.SoilDryingMost ? Rules.SoilDryingMost : Speed);
	}

	float BudDryingSpeed(const FRoomAir& Air, const FRoomRules& Rules)
	{
		if (Rules.BudDryingKpa <= 0.f)
		{
			return 1.f;
		}
		return DrynessKpa(Air) / Rules.BudDryingKpa * (Rules.StillAirDrying + (1.f - Rules.StillAirDrying) * Clamp01(Air.Stir));
	}
}
