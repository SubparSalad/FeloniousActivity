// What goes wrong with a grow, in plain C++. See GrowProblems.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Growing/GrowProblems.h"

#include "Core/PresetRows.h"

#include <cmath>

namespace PlantSim
{
	namespace
	{
		constexpr float HoursInDay = static_cast<float>(HoursPerDay);

		const char* const ProblemNames[ProblemCount + 1] = {
			"Hungry", "FeedBurn", "PhLockout", "HeatStress", "SpiderMites", "FungusGnats", "PowderyMildew", "BudRot", "RootRot", "None",
		};

		const char* const SignNames[SignCount + 1] = {
			"LowerLeafDrop", "TipCurl", "NewLeafTwist", "EdgeCurl", "Webbing", "Flies", "PowderPatches", "FuzzyBud", "WetCollapse", "None",
		};

		float Clamp01(float Value)
		{
			return Value < 0.f ? 0.f : (Value > 1.f ? 1.f : Value);
		}

		float Larger(float A, float B)
		{
			return A > B ? A : B;
		}

		float Smaller(float A, float B)
		{
			return A < B ? A : B;
		}

		// An amount from outside the model: anything that isn't a real number, or is below nothing, counts as none.
		float Amount(float Value)
		{
			return std::isfinite(Value) && Value > 0.f ? Value : 0.f;
		}

		// 0 at From, 1 at To, straight in between, whichever of the two is higher. Both the same means "doesn't care": always 1.
		float Suits(float Value, float From, float To)
		{
			return From == To ? 1.f : Clamp01((Value - From) / (To - From));
		}

		// What is left after an hour of something that goes away at this speed a day. Never below 0, however fast.
		float LeftAfterAnHour(float PerDay)
		{
			return PerDay > 0.f ? std::exp(-PerDay / HoursInDay) : 1.f;
		}

		// How much of its cause is there right now, 0 to 1, for the problems that aren't alive.
		float CauseOf(EProblem Problem, const FGrowRoom& Room, const FPlant& Plant, const FPlantTroubles& Troubles, const FRules& Rules,
			const FRoomRules& RoomRules, const FProblemRule& Rule)
		{
			switch (Problem)
			{
			case EProblem::Hungry:
				return Rules.FeedComfortMin > 0.f ? Clamp01(1.f - Plant.Feed / Rules.FeedComfortMin) : 0.f;
			case EProblem::FeedBurn:
				return Rules.FeedBurnMax > Rules.FeedComfortMax ? Suits(Plant.Feed, Rules.FeedComfortMax, Rules.FeedBurnMax) : 0.f;
			case EProblem::PhLockout:
				return PhLockout(Troubles.SoilPh, RoomRules);
			default:
				return Rule.TempFromC == Rule.TempFullC ? 0.f : Suits(Room.Air.TemperatureC, Rule.TempFromC, Rule.TempFullC);
			}
		}

		// The share of each living problem that a remedy takes away, by problem.
		float ShareTaken(const FRemedy& Remedy, EProblem Problem)
		{
			switch (Problem)
			{
			case EProblem::SpiderMites:
				return Remedy.SpiderMites;
			case EProblem::FungusGnats:
				return Remedy.FungusGnats;
			case EProblem::PowderyMildew:
				return Remedy.PowderyMildew;
			case EProblem::BudRot:
				return Remedy.BudRot;
			case EProblem::RootRot:
				return Remedy.RootRot;
			default:
				return 0.f;
			}
		}

		// One hour of everything that is wrong with one plant.
		void AdvanceTroubles(FRoomPot& Pot, const FGrowRoom& Room, const FRules& Rules, const FRoomRules& RoomRules, const FProblemRules& Problems)
		{
			FPlant& Plant = *Pot.Plant;
			FPlantTroubles& Troubles = *Pot.Troubles;
			// A dead plant stays as it was, and a seed under the soil has no leaves to bother.
			if (Plant.Stage == EStage::Dead || Plant.Stage == EStage::Seed)
			{
				return;
			}

			const float Resists = 1.f - Clamp01(RoomRules.HardinessHelps) * Clamp01(Pot.Strain->Hardiness / 100.f);
			const float LivingPace = Larger(RoomRules.ProblemSpeed, 0.f);
			const float Weakness = 1.f + RoomRules.StressHelps * Plant.Stress;
			for (int Index = 0; Index < ProblemCount; ++Index)
			{
				const EProblem Problem = static_cast<EProblem>(Index);
				const FProblemRule& Rule = Problems.Rule(Problem);
				if (Rule.Version <= 0)
				{
					continue;
				}

				float& Level = Troubles.Level[Index];
				if (Rule.bLiving)
				{
					// It grows like a crowd: from the few that are always around, faster the more there
					// are, until it runs out of plant. Where it doesn't suit it, it fades.
					const float Suited = SuitsProblem(Problem, Room, Plant, *Pot.Strain, Problems);
					const float Growth = Rule.GrowthPerDay * RoomRules.ProblemPressure * Suited * Resists * Weakness;
					Level += (1.f - Level) * (1.f - LeftAfterAnHour(LivingPace * Growth * (Level + Room.Around[Index])));
					const float Taken = Room.WorksDays[Index] > 0.f ? Room.TakenPerDay[Index] : 0.f;
					Level *= LeftAfterAnHour(LivingPace * (Rule.FadePerDay * (1.f - Suited) + Taken));
				}
				else
				{
					// It follows its cause: up while the cause lasts, down once it is fixed.
					const float Cause = CauseOf(Problem, Room, Plant, Troubles, Rules, RoomRules, Rule);
					Level += (Cause - Level) * (1.f - LeftAfterAnHour(Cause > Level ? Rule.GrowthPerDay : Rule.FadePerDay));
				}
				Level = Clamp01(Level);

				Plant.BudGrams *= LeftAfterAnHour((Rule.bLiving ? LivingPace : 1.f) * Rule.BudLossPerDay * Level);

				// The first moment it can be seen, and the moment it's gone.
				if (!Troubles.bShows[Index] && Level >= Rule.SeenFrom)
				{
					Troubles.bShows[Index] = true;
					Pot.Appeared |= ProblemBit(Problem);
				}
				else if (Troubles.bShows[Index] && Level < Rule.GoneBelow)
				{
					Troubles.bShows[Index] = false;
					Pot.Cured |= ProblemBit(Problem);
				}
			}
			Troubles.Residue = Clamp01(Troubles.Residue * LeftAfterAnHour(RoomRules.ResidueFadePerDay));
		}

		// What the plants leave around the room, and what fades from it.
		void AdvanceAround(FGrowRoom& Room, const FRoomPot* Pots, int PotCount, const FRoomRules& RoomRules, const FProblemRules& Problems)
		{
			const float LivingDays = Larger(RoomRules.ProblemSpeed, 0.f) / HoursInDay;
			for (int Index = 0; Index < ProblemCount; ++Index)
			{
				const FProblemRule& Rule = Problems.Rows[Index];
				if (Rule.Version <= 0 || !Rule.bLiving)
				{
					Room.Around[Index] = 0.f;
					continue;
				}
				const float HalfAway = Rule.LingersDays > 0.f ? std::exp2(-LivingDays / Rule.LingersDays) : 0.f;
				float Now = Rule.AlwaysAround + Larger(Room.Around[Index] - Rule.AlwaysAround, 0.f) * HalfAway;
				for (int PotIndex = 0; PotIndex < PotCount; ++PotIndex)
				{
					if (Pots[PotIndex].Troubles != nullptr)
					{
						Now = Larger(Now, Pots[PotIndex].Troubles->Level[Index] * Rule.Sheds);
					}
				}
				Room.Around[Index] = Clamp01(Now);
				Room.WorksDays[Index] = Larger(Room.WorksDays[Index] - LivingDays, 0.f);
			}
		}

		// The mold and the damage that count at harvest: what was too little to matter is trimmed away.
		float WorthAtHarvest(float Level, const FProblemRule& Rule)
		{
			return Rule.GoneBelow < 1.f ? Clamp01((Level - Rule.GoneBelow) / (1.f - Rule.GoneBelow)) : 0.f;
		}
	}

	const char* ProblemName(EProblem Problem)
	{
		const int Index = static_cast<int>(Problem);
		return ProblemNames[Index < ProblemCount ? Index : ProblemCount];
	}

	bool FindProblem(const std::string& Name, EProblem& OutProblem)
	{
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			if (Name == ProblemNames[Index])
			{
				OutProblem = static_cast<EProblem>(Index);
				return true;
			}
		}
		return false;
	}

	const char* SignName(ESign Sign)
	{
		const int Index = static_cast<int>(Sign);
		return SignNames[Index < SignCount ? Index : SignCount];
	}

	bool FindSign(const std::string& Name, ESign& OutSign)
	{
		for (int Index = 0; Index < SignCount; ++Index)
		{
			if (Name == SignNames[Index])
			{
				OutSign = static_cast<ESign>(Index);
				return true;
			}
		}
		return false;
	}

	const FProblemRule& FProblemRules::Rule(EProblem Problem) const
	{
		static const FProblemRule Missing{};
		return Problem == EProblem::None ? Missing : Rows[static_cast<int>(Problem)];
	}

	FProblemRules PlayedProblems(const FProblemRules& Rows, int DemoVersion)
	{
		FProblemRules Played = Rows;
		for (FProblemRule& Rule : Played.Rows)
		{
			if (!PresetRows::InPlay(Rule.Version, DemoVersion))
			{
				Rule = FProblemRule{};
			}
		}
		return Played;
	}

	FGrowRoom NewGrowRoom(const FRoomRules& RoomRules, const FProblemRules& Problems)
	{
		FGrowRoom Room;
		Room.Air = NewRoomAir(RoomRules);
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			Room.Around[Index] = Problems.Rows[Index].bLiving ? Problems.Rows[Index].AlwaysAround : 0.f;
		}
		return Room;
	}

	FPlantTroubles NewTroubles(const FRoomRules& RoomRules)
	{
		FPlantTroubles Troubles;
		Troubles.SoilPh = RoomRules.bGrowProblems ? RoomRules.StartPh : 0.f;
		return Troubles;
	}

	void AdvanceGrowRoom(FGrowRoom& Room, FRoomPot* Pots, int PotCount, const FRoomGear& Gear, const FRules& Rules,
		const FRoomRules& RoomRules, const FProblemRules& Problems)
	{
		const bool bOn = RoomRules.bGrowProblems;
		if (bOn)
		{
			// Air always holds some water, so a room without any was never set up: it starts with the studio's air.
			if (!(Room.Air.VaporKpa > 0.f))
			{
				Room.Air = NewRoomAir(RoomRules);
			}
			AdvanceRoomAir(Room.Air, RoomRules, Gear, Room.PotWaterLost);
			Room.PotWaterLost = 0.f;
		}

		for (int Index = 0; Index < PotCount; ++Index)
		{
			FRoomPot& Pot = Pots[Index];
			Pot.Events = Event::None;
			Pot.Appeared = 0;
			Pot.Cured = 0;
			if (Pot.Plant == nullptr || Pot.Strain == nullptr)
			{
				continue;
			}
			if (!bOn || Pot.Troubles == nullptr)
			{
				Pot.Events = AdvanceGameHour(*Pot.Plant, *Pot.Strain, Rules, Pot.Light);
				continue;
			}
			if (!(Pot.Troubles->SoilPh > 0.f))
			{
				Pot.Troubles->SoilPh = RoomRules.StartPh; // planted before there were problems
			}
			const float WaterBefore = Pot.Plant->Water;
			Pot.Events = AdvanceGameHour(*Pot.Plant, *Pot.Strain, Rules, Pot.Light, SurroundingsOf(Room, *Pot.Troubles, RoomRules, Problems));
			Room.PotWaterLost += Larger(WaterBefore - Pot.Plant->Water, 0.f);
			AdvanceTroubles(Pot, Room, Rules, RoomRules, Problems);
		}

		if (bOn)
		{
			AdvanceAround(Room, Pots, PotCount, RoomRules, Problems);
		}
	}

	FSurroundings SurroundingsOf(const FGrowRoom& Room, const FPlantTroubles& Troubles, const FRoomRules& RoomRules, const FProblemRules& Problems)
	{
		FSurroundings Around;
		if (!RoomRules.bGrowProblems)
		{
			return Around;
		}
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			// The worst one counts, the way the plant model treats water, food and light.
			Around.Condition = Smaller(Around.Condition, 1.f - Problems.Rows[Index].CareLoss * Clamp01(Troubles.Level[Index]));
		}
		Around.WaterUse = SoilDrying(Room.Air, RoomRules);
		return Around;
	}

	float SuitsProblem(EProblem Problem, const FGrowRoom& Room, const FPlant& Plant, const FStrain& Strain, const FProblemRules& Problems)
	{
		const FProblemRule& Rule = Problems.Rule(Problem);
		if (Rule.Version <= 0)
		{
			return 0.f;
		}
		const float BudFill = Strain.MaxDryYieldGrams > 0.f ? Plant.BudGrams / Strain.MaxDryYieldGrams : 0.f;
		return Suits(Room.Air.TemperatureC, Rule.TempFromC, Rule.TempFullC)
			* Suits(Humidity(Room.Air), Rule.HumidityFrom, Rule.HumidityFull)
			* Suits(Plant.RootWetness, Rule.WetSoilFrom, Rule.WetSoilFull)
			* (1.f - Clamp01(Rule.StillAirShare) * Clamp01(Room.Air.Stir))
			* Suits(BudFill, 0.f, Rule.NeedsBuds);
	}

	float PhLockout(float SoilPh, const FRoomRules& RoomRules)
	{
		if (!(SoilPh > 0.f) || RoomRules.PhLockoutSpan <= 0.f)
		{
			return 0.f;
		}
		const float Outside = Larger(RoomRules.PhLow - SoilPh, SoilPh - RoomRules.PhHigh);
		return Clamp01(Outside / RoomRules.PhLockoutSpan);
	}

	void WaterPot(FPlant& Plant, FPlantTroubles& Troubles, const FRules& Rules, const FRoomRules& RoomRules, float PotShare, float WaterQuality)
	{
		Water(Plant, Rules, PotShare);
		if (!RoomRules.bGrowProblems)
		{
			return;
		}
		const float SoilPh = Troubles.SoilPh > 0.f ? Troubles.SoilPh : RoomRules.StartPh;
		const float WaterPh = RoomRules.TapWaterPh + (RoomRules.GoodWaterPh - RoomRules.TapWaterPh) * Clamp01(Amount(WaterQuality) / 100.f);
		// Every pot of water moves the soil part of the way toward the water's own pH, and never past it.
		const float Stays = 1.f - Clamp01(RoomRules.PhPerPot);
		Troubles.SoilPh = WaterPh + (SoilPh - WaterPh) * std::pow(Stays, Smaller(Amount(PotShare), 10.f));
	}

	void FeedPot(FPlant& Plant, FPlantTroubles& Troubles, const FRoomRules& RoomRules, float FoodAmount)
	{
		Feed(Plant, FoodAmount);
		if (!RoomRules.bGrowProblems)
		{
			return;
		}
		const float SoilPh = Troubles.SoilPh > 0.f ? Troubles.SoilPh : RoomRules.StartPh;
		// Food can sour the soil until nothing gets through, and there it stops mattering.
		const float Sourest = RoomRules.PhLow - RoomRules.PhLockoutSpan;
		Troubles.SoilPh = Larger(SoilPh - RoomRules.PhDropPerFeed * Amount(FoodAmount), Smaller(SoilPh, Sourest));
	}

	void UseRemedy(const FRemedy& Remedy, FGrowRoom& Room, FPlant* Plant, FPlantTroubles* Troubles,
		const FRoomRules& RoomRules, const FProblemRules& Problems)
	{
		if (!RoomRules.bGrowProblems || Remedy.Version <= 0)
		{
			return;
		}
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			const EProblem Problem = static_cast<EProblem>(Index);
			const float Share = ShareTaken(Remedy, Problem);
			if (Share <= 0.f)
			{
				continue;
			}
			if (Remedy.WorksDays > 0.f)
			{
				// Two traps don't catch twice the flies: the better one counts, for as long as it lasts.
				Room.TakenPerDay[Index] = Room.WorksDays[Index] > 0.f ? Larger(Room.TakenPerDay[Index], Share) : Share;
				Room.WorksDays[Index] = Larger(Room.WorksDays[Index], Remedy.WorksDays);
			}
			else if (Troubles != nullptr)
			{
				const float Removed = Troubles->Level[Index] * Clamp01(Share);
				Troubles->Level[Index] -= Removed;
				if (Problem == EProblem::BudRot && Plant != nullptr)
				{
					Plant->BudGrams *= 1.f - Clamp01(Removed * Remedy.BudsLost);
				}
			}
		}
		if (Troubles != nullptr)
		{
			Troubles->Residue = Clamp01(Troubles->Residue + Remedy.Residue);
			const float SoilPh = Troubles->SoilPh > 0.f ? Troubles->SoilPh : RoomRules.StartPh;
			Troubles->SoilPh = SoilPh + (RoomRules.StartPh - SoilPh) * Clamp01(Remedy.FixesPh);
		}
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			const float Trace = Problems.Rows[Index].bLiving ? Problems.Rows[Index].AlwaysAround : 0.f;
			Room.Around[Index] = Trace + (Room.Around[Index] - Trace) * (1.f - Clamp01(Remedy.CleansRoom));
		}
	}

	void BringIn(FGrowRoom& Room, EProblem Problem, float HowMuch)
	{
		if (Problem != EProblem::None)
		{
			float& Around = Room.Around[static_cast<int>(Problem)];
			Around = Clamp01(Around + Amount(HowMuch));
		}
	}

	float FSigns::Of(ESign Sign) const
	{
		return Sign == ESign::None ? 0.f : Shape[static_cast<int>(Sign)];
	}

	FSigns SignsOf(const FPlantTroubles& Troubles, const FProblemRules& Problems)
	{
		FSigns Signs;
		for (int Index = 0; Index < ProblemCount; ++Index)
		{
			const ESign Sign = Problems.Rows[Index].Shape;
			if (Troubles.bShows[Index] && Sign != ESign::None)
			{
				float& Shape = Signs.Shape[static_cast<int>(Sign)];
				Shape = Larger(Shape, Troubles.Level[Index]);
			}
		}
		return Signs;
	}

	bool CanFind(EProblem Problem, const FPlantTroubles& Troubles, const FProblemRules& Problems, bool bLoupe)
	{
		const FProblemRule& Rule = Problems.Rule(Problem);
		if (Rule.Version <= 0)
		{
			return false;
		}
		const int Index = static_cast<int>(Problem);
		return Troubles.bShows[Index] || Troubles.Level[Index] >= (bLoupe ? Rule.LoupeFrom : Rule.SeenFrom);
	}

	bool HarvestFromRoom(const FPlant& Plant, const FPlantTroubles& Troubles, const FStrain& Strain, const FRules& Rules,
		const FRoomRules& RoomRules, const FProblemRules& Problems, float TrimQuality, FBatch& OutBatch)
	{
		if (!Harvest(Plant, Strain, Rules, TrimQuality, OutBatch))
		{
			return false;
		}
		// Buds cut from a soaked pot are full of water in the middle, where it can't get out. Off is 0.
		if (Rules.WaterComfortMax < 1.f)
		{
			OutBatch.MoldDays += RoomRules.SoakedHarvestMoldDays * Suits(Plant.RootWetness, Rules.WaterComfortMax, 1.f);
		}
		if (RoomRules.bGrowProblems)
		{
			for (int Index = 0; Index < ProblemCount; ++Index)
			{
				const FProblemRule& Rule = Problems.Rows[Index];
				const float Worth = WorthAtHarvest(Troubles.Level[Index], Rule);
				OutBatch.MoldDays += Rule.HarvestMoldDays * Worth;
				OutBatch.Care *= 1.f - Clamp01(Rule.HarvestCareLoss * Worth);
			}
			OutBatch.Taint = RoomRules.ResidueTaint * Clamp01(Troubles.Residue);
		}
		return true;
	}

	void AdvanceBatchInRoom(FBatch& Batch, const FRoomAir& Air, const FRules& Rules, const FRoomRules& RoomRules, float DryingSpeed)
	{
		if (!RoomRules.bGrowProblems)
		{
			AdvanceBatchGameHour(Batch, Rules, DryingSpeed);
			return;
		}
		const float MoldBefore = Batch.MoldDays;
		const bool bHadMold = MoldBefore > 0.f;
		const float HoursBefore = Batch.DryingHours;
		AdvanceBatchGameHour(Batch, Rules, BudDryingSpeed(Air, RoomRules));
		// The good buds are touching the bad ones, so mold spreads for as long as they are damp.
		if (Batch.Stage == EBatchStage::Drying && Batch.DryProgress < 1.f && bHadMold)
		{
			Batch.MoldDays += RoomRules.MoldSpread * (Batch.DryingHours - HoursBefore) / HoursInDay;
		}
		if (Batch.Stage == EBatchStage::Curing)
		{
			// The smell of damp is the warning, so there has to be time to act on it, even where plants grow fast.
			Batch.MoldDays = MoldBefore + (Batch.MoldDays - MoldBefore) * Clamp01(RoomRules.JarMoldPace);
		}
	}

	float PickOver(FBatch& Batch, const FRoomRules& RoomRules)
	{
		if (!(Batch.MoldDays > 0.f))
		{
			return 0.f;
		}
		const float Thrown = TakeGrams(Batch, WeightGrams(Batch) * Clamp01(RoomRules.PickOverLoss * Batch.MoldDays));
		Batch.MoldDays *= Clamp01(RoomRules.PickOverLeaves);
		return Thrown;
	}

	bool IsBadBatch(const FBatch& Batch, const FRules& Rules, const FRoomRules& RoomRules)
	{
		return Batch.DryGrams > 0.f && GradeBatch(Batch, Rules).Safety < RoomRules.BadBatchSafety;
	}

	bool JarSmellsDamp(const FBatch& Batch, const FRules& Rules, const FRoomRules& RoomRules)
	{
		return RoomRules.bGrowProblems && Batch.Stage == EBatchStage::Curing && Batch.DryGrams > 0.f
			&& JarWaterActivity(Batch, Rules) > RoomRules.JarDampActivity
			&& !IsBadBatch(Batch, Rules, RoomRules);
	}
}
