// Runs the models on whatever a save reader accepted, checking after every step that the
// state can still be saved and loaded. Shared by the fuzzer and the reproducer.
#pragma once

#include "common.h"

namespace Stress
{
	struct FContext
	{
		const std::uint8_t* Data = nullptr;
		std::size_t Size = 0;
		void Find(const std::string& Key, const std::string& Detail) const { Finding(Key, Detail, Data, Size); }
	};

	inline std::string Num(double Value)
	{
		char Buffer[64];
		std::snprintf(Buffer, sizeof(Buffer), "%.9g", Value);
		return Buffer;
	}

	// ---- plant ----

	inline bool PlantReloads(const SaveSim::FPlantSave& Pot, std::string& Why)
	{
		SaveSim::FPlantSave Again;
		const FSection Saved = SaveSim::WritePlant(Pot);
		return SaveSim::ReadPlant(Saved, Again, Why) && SaveSim::WritePlant(Again) == Saved;
	}

	inline bool BatchReloads(const SaveSim::FBatchSave& Tray, std::string& Why)
	{
		SaveSim::FBatchSave Again;
		const FSection Saved = SaveSim::WriteBatch(Tray);
		return SaveSim::ReadBatch(Saved, Again, Why) && SaveSim::WriteBatch(Again) == Saved;
	}

	inline void ExerciseScale(SaveSim::FScaleSave Scale, PlantSim::FBatch Batch, const PlantSim::FRules& Rules, FRng& Rng, const FContext& C)
	{
		const FTables& T = Tables();
		std::string Why;
		for (int Step = 0; Step < 24; ++Step)
		{
			const CraftSim::EGrab Grab = static_cast<CraftSim::EGrab>(Pick(Rng, 3));
			switch (Pick(Rng, 6))
			{
			case 0: case 1: CraftSim::AddToPan(Scale.Pan, Batch, T.CraftRules, Grab, Scale.Random); break;
			case 2: CraftSim::TakeFromPan(Scale.Pan, T.CraftRules, Grab, Scale.Random); break;
			case 3: GearSim::UseOn(Scale.Gear, T.ScaleWear, 1 + static_cast<int>(Pick(Rng, 30))); break;
			case 4:
			{
				CraftSim::FCraftResult Calibration;
				Calibration.Finish = 0.25f * static_cast<float>(Pick(Rng, 5));
				GearSim::Repair(Scale.Gear, T.ScaleWear, Calibration);
				break;
			}
			default:
			{
				SaveSim::FBagSave Sealed;
				Sealed.ProductKey = "Product1";
				Sealed.PackagingRow = "Baggies_100";
				if (CraftSim::SealBag(Scale.Pan, Batch, Rules, T.WeighStep, 3.5f, T.ScaleStep, T.SmellCut, Sealed.Bag, GearSim::ScaleDrift(Scale.Gear, T.ScaleWear)))
				{
					SaveSim::FBagsSave Shelf, Again;
					Shelf.Bags.push_back(Sealed);
					if (!SaveSim::ReadBags(SaveSim::WriteBags(Shelf), Again, Why))
					{
						C.Find("sealed-bag-wont-reload", Why + " grams " + Num(Sealed.Bag.TrueGrams));
						return;
					}
				}
				break;
			}
			}
			SaveSim::FScaleSave Again;
			if (!SaveSim::ReadScale(SaveSim::WriteScale(Scale), Again, Why))
			{
				C.Find("scale-wont-reload-after-use", Why + " pan " + Num(Scale.Pan.TrueGrams) + " condition " + Num(Scale.Gear.Condition));
				return;
			}
		}
	}

	inline void ExerciseBatch(SaveSim::FBatchSave Tray, FRng& Rng, const FContext& C)
	{
		if (!Tray.bHasBatch)
		{
			return;
		}
		const FTables& T = Tables();
		const PlantSim::FRules& Rules = T.Plants.Rules.count(Tray.RulesRow) ? T.Plants.RulesRow(Tray.RulesRow) : T.Plants.RulesRow("VersionOne");
		std::string Why;
		static const float Speeds[] = { 0.f, 0.5f, 1.f, 3.f };
		for (int Step = 0; Step < 60; ++Step)
		{
			switch (Pick(Rng, 12))
			{
			case 0: PlantSim::MoveToJar(Tray.Batch); break;
			case 1: PlantSim::Burp(Tray.Batch, Rules); break;
			case 2: PlantSim::TakeGrams(Tray.Batch, static_cast<float>(Pick(Rng, 8))); break;
			default: PlantSim::AdvanceBatchGameHour(Tray.Batch, Rules, Speeds[Pick(Rng, 4)]); break;
			}
			PlantSim::GradeBatch(Tray.Batch, Rules);
			PlantSim::JarWaterActivity(Tray.Batch, Rules);
			PlantSim::SmellOf(Tray.Batch, Rules);
			if (Step % 8 == 7 && !BatchReloads(Tray, Why))
			{
				C.Find("batch-wont-reload-after-hours", Why + " after step " + std::to_string(Step));
				return;
			}
		}
		SaveSim::FScaleSave Scale;
		ExerciseScale(Scale, Tray.Batch, Rules, Rng, C);
	}

	// ---- grow room ----

	inline bool RoomReloads(const SaveSim::FGrowRoomSave& Closet, std::string& Why)
	{
		SaveSim::FGrowRoomSave Again;
		const FSection Saved = SaveSim::WriteGrowRoom(Closet);
		return SaveSim::ReadGrowRoom(Saved, Again, Why) && SaveSim::WriteGrowRoom(Again) == Saved;
	}

	// Two days in a version 4 closet: the room, the plant in it and everything that can be done to them.
	inline void ExerciseRoom(SaveSim::FGrowRoomSave Closet, SaveSim::FPlantSave Pot, FRng& Rng, const FContext& C)
	{
		const FTables& T = Tables();
		const PlantSim::FRules& Rules = T.Plants.RulesRow("Demo");
		const PlantSim::FStrain& Strain = T.Plants.Strains.count(Pot.StrainRow) ? T.Plants.Strain(Pot.StrainRow) : T.Plants.Strain("ShortNotice");
		std::string Why;
		for (int Hour = 0; Hour < 48; ++Hour)
		{
			if (Pick(Rng, 6) == 0) { PlantSim::WaterPot(Pot.Plant, Pot.Troubles, Rules, T.RoomRules, 0.5f, 50.f); }
			if (Pick(Rng, 6) == 0) { PlantSim::FeedPot(Pot.Plant, Pot.Troubles, T.RoomRules, 0.5f); }
			if (Pick(Rng, 6) == 0)
			{
				const auto Remedy = std::next(T.Rooms.Remedies.begin(), Pick(Rng, static_cast<std::uint32_t>(T.Rooms.Remedies.size())));
				PlantSim::UseRemedy(Remedy->second, Closet.Room, &Pot.Plant, &Pot.Troubles, T.RoomRules, T.GrowProblems);
			}
			PlantSim::FRoomGear Gear;
			Gear.LampWatts = 200.f;
			Gear.bLampOn = Pick(Rng, 3) != 0;
			Gear.CoolingWatts = Pick(Rng, 2) == 0 ? 150.f : 0.f;
			Gear.bDoorOpen = Pick(Rng, 4) == 0;
			PlantSim::FRoomPot InRoom;
			InRoom.Plant = &Pot.Plant;
			InRoom.Troubles = &Pot.Troubles;
			InRoom.Strain = &Strain;
			InRoom.Light = PlantSim::FLight{ Gear.bLampOn ? 0.5f : 0.f, 0.f };
			PlantSim::AdvanceGrowRoom(Closet.Room, &InRoom, 1, Gear, Rules, T.RoomRules, T.GrowProblems);
			PlantSim::SignsOf(Pot.Troubles, T.GrowProblems);
			if (Hour % 8 == 7 && !(RoomReloads(Closet, Why) && PlantReloads(Pot, Why)))
			{
				C.Find("grow-room-wont-reload-after-hours", Why + " after hour " + std::to_string(Hour));
				return;
			}
		}
		SaveSim::FBatchSave Tray;
		Tray.RulesRow = "Demo";
		Tray.bHasBatch = PlantSim::HarvestFromRoom(Pot.Plant, Pot.Troubles, Strain, Rules, T.RoomRules, T.GrowProblems, 0.8f, Tray.Batch);
		for (int Hour = 0; Tray.bHasBatch && Hour < 24; ++Hour)
		{
			PlantSim::AdvanceBatchInRoom(Tray.Batch, Closet.Room.Air, Rules, T.RoomRules, 1.f);
			if (Pick(Rng, 8) == 0) { PlantSim::PickOver(Tray.Batch, T.RoomRules); }
		}
		if (Tray.bHasBatch && !BatchReloads(Tray, Why)) { C.Find("harvest-from-room-wont-reload", Why); }
	}

	inline void ExercisePlant(SaveSim::FPlantSave Pot, FRng& Rng, const FContext& C)
	{
		if (!Pot.bHasPlant)
		{
			return;
		}
		const FTables& T = Tables();
		const PlantSim::FRules& Rules = T.Plants.Rules.count(Pot.RulesRow) ? T.Plants.RulesRow(Pot.RulesRow) : T.Plants.RulesRow("VersionOne");
		const PlantSim::FStrain& Strain = T.Plants.Strains.count(Pot.StrainRow) ? T.Plants.Strain(Pot.StrainRow) : T.Plants.Strain("ShortNotice");
		std::string Why;
		for (int Hour = 0; Hour < 48; ++Hour)
		{
			const PlantSim::FLamp Lamp{ Pot.LampLightOutput, Pot.LampBestDistanceCm, Pot.LampBurnDistanceCm };
			const PlantSim::FLight Light = PlantSim::LightAtCanopy(Lamp, Pot.bLampOn, Pot.LampHeightAboveSoilCm - PlantSim::HeightCm(Pot.Plant, Strain, Rules));
			PlantSim::AdvanceGameHour(Pot.Plant, Strain, Rules, Light);
			if (Pick(Rng, 6) == 0) { PlantSim::Water(Pot.Plant, Rules, 0.5f); }
			if (Pick(Rng, 6) == 0) { PlantSim::Feed(Pot.Plant, 0.5f); }
			PlantSim::LookOf(Pot.Plant, Strain, Rules);
			PlantSim::SmellOf(Pot.Plant, Strain, Rules);
			if (Hour % 8 == 7 && !PlantReloads(Pot, Why))
			{
				C.Find("plant-wont-reload-after-hours", Why + " after hour " + std::to_string(Hour));
				return;
			}
		}
		SaveSim::FBatchSave Tray;
		Tray.RulesRow = "VersionOne";
		Tray.bHasBatch = PlantSim::Harvest(Pot.Plant, Strain, Rules, 0.8f, Tray.Batch);
		if (Tray.bHasBatch && !BatchReloads(Tray, Why))
		{
			C.Find("harvest-wont-reload", Why);
			return;
		}
		ExerciseBatch(Tray, Rng, C);
	}

	// ---- heat ----

	inline bool HeatReloads(const SaveSim::FHeatSave& Home, std::string& Why)
	{
		SaveSim::FHeatSave Again;
		const FSection Saved = SaveSim::WriteHeat(Home, Tables().Heat.LevelNames);
		return SaveSim::ReadHeat(Saved, Tables().Heat.LevelNames, Again, Why) && SaveSim::WriteHeat(Again, Tables().Heat.LevelNames) == Saved;
	}

	inline void ExerciseHeat(SaveSim::FHeatSave Home, FRng& Rng, const FContext& C)
	{
		const HeatSim::FData& Data = Tables().Heat.Data;
		HeatSim::FHeat& Heat = Home.Heat;
		std::string Why;
		for (int Step = 0; Step < 80; ++Step)
		{
			const std::int64_t Before = Heat.Minute;
			switch (Pick(Rng, 12))
			{
			case 0: HeatSim::RecordVisitor(Heat, Data, Pick(Rng, 2) == 0); break;
			case 1: HeatSim::RecordSale(Heat, Data, Pick(Rng, 8) == 0); break;
			case 2: HeatSim::RecordPowerBill(Heat, Data, 300.f, 100.f); break;
			case 3: HeatSim::RecordEvent(Heat, Data, static_cast<HeatSim::EHeatEvent>(Pick(Rng, HeatSim::EventCount)), 1.f); break;
			case 4: HeatSim::ResolveInspection(Heat, Data, Pick(Rng, 2) == 0, static_cast<float>(Pick(Rng, 11))); break;
			case 5: HeatSim::ResolveKnock(Heat, Data, Pick(Rng, 2) == 0, false); break;
			default:
			{
				HeatSim::FHourConditions Conditions;
				Conditions.SmellInHallway = static_cast<float>(Pick(Rng, 11));
				Conditions.LightLeak = static_cast<float>(Pick(Rng, 2));
				Conditions.NoiseDb = static_cast<float>(Pick(Rng, 80));
				const HeatSim::FHourReport Report = HeatSim::AdvanceGameHour(Heat, Data, Conditions);
				if (Heat.Minute < Before)
				{
					C.Find("heat-clock-went-back", "from " + std::to_string(Before) + " to " + std::to_string(Heat.Minute));
					return;
				}
				if (!std::isfinite(Report.Heat) || Report.Heat < 0.f)
				{
					C.Find("heat-not-a-number", Num(Report.Heat));
					return;
				}
				break;
			}
			}
			HeatSim::Breakdown(Heat, Data);
			HeatSim::InspectionDay(Heat);
			HeatSim::InspectionDue(Heat);
			HeatSim::NoticedMask(Heat);
			if (Step % 16 == 15 && !HeatReloads(Home, Why))
			{
				C.Find("heat-wont-reload-after-hours", Why + " after step " + std::to_string(Step));
				return;
			}
		}
	}

	// ---- the player: their skills and their notebook ----

	inline bool PlayerReloads(const SaveSim::FPlayerSave& Player, std::string& Why)
	{
		const SkillSim::FData& Data = Tables().Skills.Data;
		SaveSim::FPlayerSave Again;
		const FSection Saved = SaveSim::WritePlayer(Player, Data);
		return SaveSim::ReadPlayer(Saved, Data, Again, Why) && SaveSim::WritePlayer(Again, Data) == Saved;
	}

	// Any row of DT_SkillXp, done the way the game does that kind.
	inline void PracticeSomething(SkillSim::FSkills& Skills, const SkillSim::FData& Data, SkillSim::FMinute Minute, FRng& Rng)
	{
		SkillSim::FPractices Ignored;
		const SkillSim::FSource& Row = Data.Sources[Pick(Rng, static_cast<std::uint32_t>(Data.Sources.size()))];
		switch (Row.Kind)
		{
		case SkillSim::EXpKind::Event: SkillSim::PracticeEvent(Skills, Data, Row.Source.c_str(), Minute, Ignored); break;
		case SkillSim::EXpKind::Recipe: SkillSim::PracticeRecipe(Skills, Data, Row.Source.c_str(), static_cast<float>(Pick(Rng, 50)), Minute, Ignored); break;
		case SkillSim::EXpKind::Study:
			if (Row.bInside && Pick(Rng, 4) == 0) { SkillSim::ServeSentence(Skills, Data, Row.Source.c_str(), static_cast<float>(Pick(Rng, 6)), Pick(Rng, 2) == 0, Minute, Ignored); }
			else { SkillSim::Study(Skills, Data, Row.Source.c_str(), static_cast<float>(Pick(Rng, 9)), Row.bInside, Minute, Ignored); }
			break;
		case SkillSim::EXpKind::Lesson: SkillSim::TakeLesson(Skills, Data, Row.Source.c_str(), Minute, Ignored); break;
		default: SkillSim::Teach(Skills, Data, Row.Source.c_str(), static_cast<SkillSim::ESkill>(Pick(Rng, SkillSim::SkillCount)), Minute, Ignored); break;
		}
	}

	// Trims or bags once, by hand or from the notes, and writes it down. False when a repeat from the notes makes no sense.
	inline bool CraftSomething(CraftSim::FNotebook& Notebook, FRng& Rng)
	{
		const FTables& T = Tables();
		const char* Name = Pick(Rng, 2) == 0 ? "Trim_Hand" : "Bag_Zip";
		const CraftSim::FRecipe& Recipe = T.Craft.Recipe(Name);
		CraftSim::FCraftResult Result;
		Result.Finish = static_cast<float>(Pick(Rng, 101)) / 100.f;
		Result.Grip = static_cast<float>(Pick(Rng, 101)) / 100.f;
		if (CraftSim::GoodOnesToGo(Notebook, T.NotebookRules, Name, Recipe) == 0 && Pick(Rng, 2) == 0)
		{
			Result = CraftSim::CraftFromNotes(Notebook, T.NotebookRules, Name, Recipe, CraftSim::FCrafter{}, CraftSim::FCraftContext{});
		}
		CraftSim::WriteDown(Notebook, T.NotebookRules, Name, Result);
		return std::isfinite(Result.Finish) && Result.Finish >= 0.f && Result.Finish <= 1.f;
	}

	inline void ExercisePlayer(SaveSim::FPlayerSave Player, FRng& Rng, const FContext& C)
	{
		const SkillSim::FData& Data = Tables().Skills.Data;
		std::string Why;
		SkillSim::FMinute Minute = static_cast<SkillSim::FMinute>(Pick(Rng, 3) == 0 ? 1 : Player.Skills.Day) * SkillSim::MinutesPerDay;
		for (int Step = 0; Step < 60; ++Step)
		{
			static const int Ahead[] = { 0, 10, 60, 600, 1440, 1440 * 30, 1440 * 365 };
			Minute += Ahead[Pick(Rng, 7)];
			SkillSim::AdvanceTo(Player.Skills, Data, Minute);
			PracticeSomething(Player.Skills, Data, Minute, Rng);
			SkillSim::PerksOf(Player.Skills, Data);
			if (!CraftSomething(Player.Notebook, Rng))
			{
				C.Find("notebook-nonsense", "a craft from the notes has a finish outside 0 to 1, at step " + std::to_string(Step));
				return;
			}
			for (int Skill = 0; Skill < SkillSim::SkillCount; ++Skill)
			{
				const SkillSim::FProgress Progress = SkillSim::ProgressOf(Player.Skills, Data, static_cast<SkillSim::ESkill>(Skill));
				if (Progress.Level < 0 || !std::isfinite(Progress.Into) || Progress.Into < 0.f)
				{
					C.Find("skill-progress-nonsense", "level " + std::to_string(Progress.Level) + " and " + Num(Progress.Into) + " into it");
					return;
				}
			}
			if (Step % 10 == 9 && !PlayerReloads(Player, Why))
			{
				C.Find("player-wont-reload-after-practice", Why + " after step " + std::to_string(Step));
				return;
			}
		}
	}

	// ---- the money side ----

	inline bool EconomyReloads(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, std::string& Why)
	{
		EconomySim::FEvents Ignored;
		static const EconomySim::FEconomy FreshOne = [] { EconomySim::FEvents E; return EconomySim::NewEconomy(Tables().VersionOne.Setup, 480, 1, E); }();
		static const EconomySim::FEconomy FreshThree = [] { EconomySim::FEvents E; return EconomySim::NewEconomy(Tables().Remembering.Setup, 480, 1, E); }();
		EconomySim::FEconomy Again = Setup.Trust.bEnabled ? FreshThree : FreshOne;
		const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, Setup);
		std::vector<std::string> Notes;
		if (!SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, Saved.bHasRegulars ? &Saved.Regulars : nullptr, Setup, Again, Notes, Why))
		{
			return false;
		}
		const SaveSim::FEconomySave Twice = SaveSim::WriteEconomy(Again, Setup);
		if (!(Twice.Money == Saved.Money && Twice.Orders == Saved.Orders && Twice.Bills == Saved.Bills && Twice.Regulars == Saved.Regulars))
		{
			Why = std::string("different after a reload:") + (Twice.Money == Saved.Money ? "" : " money") + (Twice.Orders == Saved.Orders ? "" : " orders")
				+ (Twice.Bills == Saved.Bills ? "" : " bills") + (Twice.Regulars == Saved.Regulars ? "" : " regulars");
			return false;
		}
		return true;
	}

	inline void ExerciseEconomy(EconomySim::FEconomy Economy, const EconomySim::FSetup& Setup, FRng& Rng, const FContext& C, const char* Which)
	{
		std::string Why;
		EconomySim::FEvents Events;
		if (!EconomyReloads(Economy, Setup, Why))
		{
			C.Find(std::string("economy-wont-reload-at-once-") + Which, Why);
			return;
		}
		static const EconomySim::FMinute Steps[] = { 0, 1, 7, 30, 60, 180, 1440, 1440, 10080 };
		static const float Grams[] = { 3.5f, 3.5f, 3.4f, 1.f, 7.f, 0.f, 28.f, 1e30f, -1.f };
		std::size_t EventsSoFar = 0;
		for (int Step = 0; Step < 24; ++Step)
		{
			const EconomySim::FMinute Before = Economy.Minute;
			const EconomySim::FMinute Ahead = Steps[Pick(Rng, 9)];
			EconomySim::AdvanceTo(Economy, Setup, Before > LLONG_MAX - Ahead ? LLONG_MAX : Before + Ahead, Events);
			if (Economy.Minute < Before)
			{
				C.Find(std::string("economy-clock-went-back-") + Which, "from " + std::to_string(Before) + " to " + std::to_string(Economy.Minute));
				return;
			}
			const std::vector<EconomySim::FOrder> Open = Economy.Orders;
			for (const EconomySim::FOrder& Order : Open)
			{
				EconomySim::FBag Bag;
				Bag.Grams = Pick(Rng, 4) != 0 && Order.Package >= 0 ? Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams : Grams[Pick(Rng, 9)];
				Bag.Grade = static_cast<PlantSim::EGrade>(Pick(Rng, 5));
				EconomySim::FCharm Charm;
				Charm.BetterPriceShare = Pick(Rng, 2) == 0 ? 0.f : 0.3f;
				Charm.ReferralBonus = Pick(Rng, 2) == 0 ? 0.f : 0.5f;
				switch (Pick(Rng, 6))
				{
				case 0: EconomySim::AnswerOrder(Economy, Setup, Order.Id, Pick(Rng, 4) != 0, Events); break;
				case 1: case 2: EconomySim::AnswerOrder(Economy, Setup, Order.Id, true, Events); EconomySim::OfferBag(Economy, Setup, Order.Id, Bag, Events, Charm); break;
				case 3: EconomySim::AnswerHaggle(Economy, Setup, Order.Id, Pick(Rng, 2) == 0 ? EconomySim::EHaggleAnswer::Hold : EconomySim::EHaggleAnswer::MeetInMiddle, Events, Charm); break;
				case 4: if (Pick(Rng, 4) == 0) { EconomySim::SendAway(Economy, Setup, Order.Id, Events); } break;
				case 5: EconomySim::GiveSample(Economy, Setup, Order.Id, Bag, Events); break;
				default: break;
				}
			}
			if (Pick(Rng, 6) == 0)
			{
				EconomySim::SetPricePerGram(Economy, Setup, static_cast<EconomySim::FCents>(Pick(Rng, 4000)));
			}
			if (Setup.Trust.bEnabled && Pick(Rng, 4) == 0)
			{
				EconomySim::RecordTrustEvent(Economy, Setup, static_cast<int>(Pick(Rng, static_cast<std::uint32_t>(Setup.Customers.size()))),
					static_cast<EconomySim::ETrustEvent>(Pick(Rng, EconomySim::TrustEventCount)), static_cast<float>(Pick(Rng, 40)), Events);
			}
			for (int Bill = 0; Bill < static_cast<int>(Setup.Bills.size()); ++Bill)
			{
				EconomySim::DaysUntilDue(Economy, Bill);
			}
			if (Economy.Cash < 0)
			{
				C.Find(std::string("cash-below-zero-") + Which, std::to_string(Economy.Cash));
				return;
			}
			if (Step % 6 == 5 && !EconomyReloads(Economy, Setup, Why))
			{
				C.Find(std::string("economy-wont-reload-after-play-") + Which, Why + " after step " + std::to_string(Step));
				return;
			}
			if (Events.size() - EventsSoFar > 200000 || Economy.Orders.size() > 10000)
			{
				C.Find(std::string("economy-runaway-") + Which, std::to_string(Events.size()) + " events, " + std::to_string(Economy.Orders.size()) + " orders");
				return;
			}
			Events.clear();
		}
	}

	// ---- the systems after version one ----

	// Reads a section with this Read, and if that is a save the game would take, checks that it
	// can be saved again, and plays on from it with the script the save tests play.
	template <typename TModel, typename TRead, typename TWrite, typename TStep>
	void ExerciseLater(const char* Name, const FSection& Section, FRng& Rng, const FContext& C, bool bReadersOnly, int Steps, TRead&& Read, TWrite&& Write, TStep&& Step)
	{
		std::string Why;
		TModel Model;
		if (!Read(Section, Model, Why))
		{
			return;
		}
		const auto Reloads = [&](const TModel& Now)
		{
			TModel Again;
			const FSection Saved = Write(Now);
			return Read(Saved, Again, Why) && Write(Again) == Saved;
		};
		if (!Reloads(Model))
		{
			C.Find(std::string(Name) + "-wont-reload-at-once", Why);
			return;
		}
		std::string Log;
		for (int Done = 1; !bReadersOnly && Done <= Steps; ++Done)
		{
			const int Number = 1 + static_cast<int>(Pick(Rng, 1000000));
			Log.clear();
			Step(Model, Number, Log);
			if (Done % 10 == 0 && !Reloads(Model))
			{
				C.Find(std::string(Name) + "-wont-reload-after-play", Why + " after step " + std::to_string(Done));
				return;
			}
		}
	}

	// ---- while you're away ----

	// Time passes on the server's clock, somebody comes or goes, and the police act on a warrant.
	// Only the away state is saved here, so the rest of the server is made new each step.
	inline void StepAway(AwaySim::FAway& Away, int Number, std::string&)
	{
		SimTest::FScriptDice Dice(Number);
		const AwaySim::FRules& Rules = Tables().Away.Rules;
		const SimTest::FSaveTables& Later = SimTest::SaveTables();
		// From the latest moment the save knows of, on a clock that stays in the years a server can.
		const AwaySim::FSec Latest = std::max({ Away.SeenAt, Away.LeftAt, Away.BackAt, AwaySim::FSec{ 1'800'000'000 } });
		const AwaySim::FSec Unit = Dice.OneIn(2) ? 60 : Dice.OneIn(2) ? 3600 : 86400;
		const AwaySim::FSec Now = std::min(Latest, AwaySim::FSec{ 900'000'000'000 }) + Dice.Below(20) * Unit;
		const int Day = std::min(std::max(Away.SeenDay, Away.LeftDay) + Dice.Below(3), 1'999'999);
		AwaySim::TakeBusinessHours(Away, Rules, Now);
		AwaySim::TakePoliceHours(Away, Rules, Now);
		AwaySim::CountsOnline(Away, Rules, Now);
		AwaySim::OnVacation(Away, Rules, Now);
		AwaySim::PlayersMayRob(Away, Rules, AwaySim::EPlace::Stash, Now);
		AwaySim::RivalsMayMove(Away, Rules, Now);
		EconomySim::FEvents Events;
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(Later.Economy.Setup, 480, 7, Events);
		switch (Dice.Below(8))
		{
		case 0:
		{
			const AwaySim::FCameBack Back = AwaySim::Joined(Away, Rules, Now, Dice.OneIn(2));
			AwaySim::PushBills(Economy, Back.LeftDay, Day, Back.BillDays);
			break;
		}
		case 1: AwaySim::Left(Away, Rules, Now, Day); break;
		case 2: AwaySim::Beat(Away, Now, Day); break;
		case 3: AwaySim::AfterLoad(Away, Rules); break;
		case 4: AwaySim::DeclareVacation(Away, Rules, Dice.Below(40), Now); break;
		case 5: AwaySim::CancelVacation(Away, Rules); break;
		case 6: AwaySim::ReadReport(Away); break;
		default:
		{
			// A warrant a judge has just signed: often one the save has waiting.
			std::string Suspect = "Player1";
			CaseSim::FCase File = CaseSim::NewCase(Later.Case.Data, static_cast<std::uint64_t>(Number), { CaseSim::ELinkKind::Person, 1 },
				{ CaseSim::ELinkKind::Place, 41 }, 10 * CaseSim::MinutesPerDay);
			File.Warrant.bActive = true;
			File.Warrant.Type = Dice.OneIn(3) ? CaseSim::EWarrant::Arrest : CaseSim::EWarrant::Search;
			File.Warrant.ApprovedAtMinute = File.Minute;
			File.Warrant.ServeAtMinute = File.Minute + 8 * 60;
			File.Warrant.ExpiresAtMinute = File.Warrant.ServeAtMinute + 3 * CaseSim::MinutesPerDay;
			if (!Away.Held.empty() && !Dice.OneIn(3))
			{
				const AwaySim::FHeld& Held = Away.Held[static_cast<std::size_t>(Dice.Below(static_cast<int>(Away.Held.size())))];
				Suspect = Held.Suspect;
				File.Warrant.Type = Held.Type;
				File.Warrant.ApprovedAtMinute = Held.ApprovedMinute;
			}
			const AwaySim::EServe How = AwaySim::Step(Away, Rules, Suspect, Dice.OneIn(3), File, Now);
			if (How == AwaySim::EServe::Paper || How == AwaySim::EServe::FullSearch)
			{
				static std::vector<std::string> Problems;
				static const SkillSim::FCarryover Carryover = SimTest::LoadCarryover(Root() + "/Data", Problems);
				std::vector<CraftSim::FBag> Bags(static_cast<std::size_t>(Dice.Below(4)));
				LaunderingSim::FMoney Money = LaunderingSim::NewMoney(Later.Money.Setup, 480);
				StashSim::FStash Stash;
				CraftSim::FCraftResult Work;
				Work.Finish = 0.9f;
				Work.OutputAmount = 1.f;
				StashSim::Build(Stash, SimTest::PlayStash::Tables(), Work, 480);
				Economy.Cash = Dice.Below(1'000'000);
				CustodySim::FHoldings Has;
				Has.Economy = &Economy;
				Has.Setup = &Later.Economy.Setup;
				Has.Bags = &Bags;
				Has.Stash = &Stash;
				Has.StashData = &SimTest::PlayStash::Tables();
				Has.Money = &Money;
				Has.MoneySetup = &Later.Money.Setup;
				AwaySim::FFinds Finds;
				Finds.bGrowInSight = Dice.OneIn(2);
				Finds.bPackagingInSight = Dice.OneIn(2);
				Finds.bNotebookInSight = Dice.OneIn(4);
				Finds.bCaseNamesStash = Dice.OneIn(4);
				CraftSim::FRandom Random = CraftSim::SeededRandom(static_cast<std::uint32_t>(Number));
				CustodySim::FHeard Heard;
				AwaySim::ServeWhileAway(Away, Rules, Suspect, How, Now, Finds, Has, Later.Custody.Data, Carryover, File, Later.Case.Data, Random, Heard);
			}
			break;
		}
		}
	}

	// ---- everything a save holds ----

	inline void ExerciseSave(const FSections& Sections, std::uint64_t Seed, const FContext& C, bool bReadersOnly = false)
	{
		const FTables& T = Tables();
		FRng Rng(static_cast<std::uint32_t>(Seed ^ (Seed >> 32)) | 1u);
		std::string Why;
		SaveSim::CheckVersions(Sections, Why);
		const FSection* Money = nullptr;
		const FSection* Orders = nullptr;
		const FSection* Bills = nullptr;
		const FSection* Regulars = nullptr;
		for (const auto& [Id, Section] : Sections)
		{
			switch (Id.Type)
			{
			case SaveSim::Section::RunInfo:
			{
				SaveSim::FRunInfoSave Info, Again;
				if (SaveSim::ReadRunInfo(Section, Info, Why) && !SaveSim::ReadRunInfo(SaveSim::WriteRunInfo(Info), Again, Why)) { C.Find("runinfo-wont-reload", Why); }
				break;
			}
			case SaveSim::Section::Clock:
			{
				SaveSim::FClockSave Clock, Again;
				if (SaveSim::ReadClock(Section, Clock, Why))
				{
					if (!SaveSim::ReadClock(SaveSim::WriteClock(Clock), Again, Why)) { C.Find("clock-wont-reload", Why); }
					if (Clock.Day() < 1 || Clock.HourOfDay() < 0 || Clock.HourOfDay() > 23) { C.Find("clock-day-nonsense", std::to_string(Clock.GameMinutes)); }
				}
				break;
			}
			case SaveSim::Section::Plant:
			{
				SaveSim::FPlantSave Pot;
				if (SaveSim::ReadPlant(Section, Pot, Why))
				{
					if (!PlantReloads(Pot, Why)) { C.Find("plant-wont-reload-at-once", Why); }
					if (!bReadersOnly)
					{
						ExercisePlant(Pot, Rng, C);
						if (Pot.bHasPlant) { ExerciseRoom({ "Demo", PlantSim::NewGrowRoom(T.RoomRules, T.GrowProblems) }, Pot, Rng, C); }
					}
				}
				break;
			}
			case SaveSim::Section::GrowRoom:
			{
				SaveSim::FGrowRoomSave Closet;
				if (SaveSim::ReadGrowRoom(Section, Closet, Why))
				{
					if (!RoomReloads(Closet, Why)) { C.Find("grow-room-wont-reload-at-once", Why); }
					if (!bReadersOnly)
					{
						SaveSim::FPlantSave Pot;
						Pot.bHasPlant = true;
						Pot.StrainRow = "ShortNotice";
						Pot.RulesRow = "Demo";
						Pot.Plant = PlantSim::NewPlant(T.Plants.RulesRow("Demo"));
						ExerciseRoom(Closet, Pot, Rng, C);
					}
				}
				// The same pot in the releases where strains differ: it grows by its own genes.
				ExerciseLater<SaveSim::FPlantSave>("genes", Section, Rng, C, bReadersOnly, 48, [](const FSection& In, SaveSim::FPlantSave& Out, std::string& Problem)
				{
					const bool bRead = SaveSim::ReadPlant(In, Out, Problem);
					PlantSim::RestoreLine(Out.Genes, SimTest::PlayPot::Genetics().Genes.Line(Out.StrainRow));
					return bRead;
				}, &SaveSim::WritePlant, &SimTest::PlayPot::Step);
				break;
			}
			case SaveSim::Section::Batch:
			{
				SaveSim::FBatchSave Tray;
				if (SaveSim::ReadBatch(Section, Tray, Why))
				{
					if (!BatchReloads(Tray, Why)) { C.Find("batch-wont-reload-at-once", Why); }
					if (!bReadersOnly) { ExerciseBatch(Tray, Rng, C); }
				}
				break;
			}
			case SaveSim::Section::Product:
			{
				SaveSim::FProductSave Product, Again;
				if (SaveSim::ReadProduct(Section, Product, Why) && !SaveSim::ReadProduct(SaveSim::WriteProduct(Product), Again, Why)) { C.Find("product-wont-reload", Why); }
				break;
			}
			case SaveSim::Section::Supplies:
			{
				SaveSim::FSuppliesSave Supplies, Again;
				if (SaveSim::ReadSupplies(Section, Supplies, Why) && (!SaveSim::ReadSupplies(SaveSim::WriteSupplies(Supplies), Again, Why)
					|| Again.Seeds != Supplies.Seeds || Again.Items != Supplies.Items)) { C.Find("supplies-wont-reload", Why); }
				break;
			}
			case SaveSim::Section::Bags:
			{
				SaveSim::FBagsSave Shelf, Again;
				if (SaveSim::ReadBags(Section, Shelf, Why))
				{
					const FSection Saved = SaveSim::WriteBags(Shelf);
					if (!SaveSim::ReadBags(Saved, Again, Why) || !(SaveSim::WriteBags(Again) == Saved)) { C.Find("bags-wont-reload", Why); }
				}
				break;
			}
			case SaveSim::Section::Scale:
			{
				SaveSim::FScaleSave Scale, Again;
				if (SaveSim::ReadScale(Section, Scale, Why))
				{
					if (!SaveSim::ReadScale(SaveSim::WriteScale(Scale), Again, Why)) { C.Find("scale-wont-reload", Why); }
					PlantSim::FBatch Batch;
					Batch.DryGrams = 20.f;
					Batch.Moisture = 0.1f;
					if (!bReadersOnly) { ExerciseScale(Scale, Batch, T.Plants.RulesRow("VersionOne"), Rng, C); }
				}
				break;
			}
			case SaveSim::Section::Heat:
			{
				SaveSim::FHeatSave Home;
				if (SaveSim::ReadHeat(Section, T.Heat.LevelNames, Home, Why))
				{
					if (!HeatReloads(Home, Why)) { C.Find("heat-wont-reload-at-once", Why); }
					if (!bReadersOnly) { ExerciseHeat(Home, Rng, C); }
				}
				break;
			}
			case SaveSim::Section::Player:
			{
				SaveSim::FPlayerSave Player;
				if (SaveSim::ReadPlayer(Section, T.Skills.Data, Player, Why))
				{
					if (!PlayerReloads(Player, Why)) { C.Find("player-wont-reload-at-once", Why); }
					if (!bReadersOnly) { ExercisePlayer(Player, Rng, C); }
				}
				break;
			}
			case SaveSim::Section::Gear:
				ExerciseLater<SaveSim::FHomeGearSave>("gear", Section, Rng, C, bReadersOnly, 60, &SaveSim::ReadHomeGear, &SaveSim::WriteHomeGear, &SimTest::PlayGear::Step);
				break;
			case SaveSim::Section::Stash:
				ExerciseLater<SaveSim::FStashSave>("stash", Section, Rng, C, bReadersOnly, 60, &SaveSim::ReadStash, &SaveSim::WriteStash, &SimTest::PlayStash::Step);
				break;
			case SaveSim::Section::PreRolls:
				ExerciseLater<PreRollSim::FPile>("pre-rolls", Section, Rng, C, bReadersOnly, 60, &SaveSim::ReadPreRolls, &SaveSim::WritePreRolls, &SimTest::PlayPreRolls::Step);
				break;
			case SaveSim::Section::Day:
				ExerciseLater<SaveSim::FDaySave>("day", Section, Rng, C, bReadersOnly, 60, &SaveSim::ReadDay, &SaveSim::WriteDay, &SimTest::PlayDay::Step);
				break;
			case SaveSim::Section::Bank:
			{
				const LaunderingSim::FSetup& Setup = SimTest::PlayBank::Tables();
				ExerciseLater<LaunderingSim::FMoney>("bank", Section, Rng, C, bReadersOnly, 40,
					[&Setup](const FSection& In, LaunderingSim::FMoney& Out, std::string& Problem) { return SaveSim::ReadBank(In, Setup, Out, Problem); },
					[&Setup](const LaunderingSim::FMoney& In) { return SaveSim::WriteBank(In, Setup); }, &SimTest::PlayBank::Step);
				break;
			}
			case SaveSim::Section::Bricks:
				ExerciseLater<SimTest::PlayJar::FJar>("bricks", Section, Rng, C, bReadersOnly, 60,
					[](const FSection& In, SimTest::PlayJar::FJar& Out, std::string& Problem)
					{
						const bool bLoaded = SaveSim::ReadBricks(In, Out.Bricks, Problem);
						Out.Cash = CashSim::BandedCash(Out.Bricks) + 4200; // the cash itself is in the money section
						return bLoaded;
					},
					[](const SimTest::PlayJar::FJar& In) { return SaveSim::WriteBricks(In.Bricks); }, &SimTest::PlayJar::Step);
				break;
			case SaveSim::Section::Case:
				ExerciseLater<CaseSim::FCase>("case", Section, Rng, C, bReadersOnly, 60, &SaveSim::ReadCase, &SaveSim::WriteCase, &SimTest::PlayCase::Step);
				break;
			case SaveSim::Section::Crew:
			{
				const std::vector<std::string>& Names = SimTest::PlayCrew::Names();
				ExerciseLater<CrewSim::FCrew>("crew", Section, Rng, C, bReadersOnly, 60,
					[&Names](const FSection& In, CrewSim::FCrew& Out, std::string& Problem) { return SaveSim::ReadCrew(In, Names, Out, Problem); },
					[&Names](const CrewSim::FCrew& In) { return SaveSim::WriteCrew(In, Names); }, &SimTest::PlayCrew::Step);
				break;
			}
			case SaveSim::Section::Custody:
			{
				using SimTest::PlayCustody::FArrest;
				const SaveSim::FCustodyNames& Names = SimTest::PlayCustody::Names();
				ExerciseLater<FArrest>("custody", Section, Rng, C, bReadersOnly, 60,
					[&Names](const FSection& In, FArrest& Out, std::string& Problem)
					{
						CustodySim::FCustody Custody;
						const bool bLoaded = SaveSim::ReadCustody(In, Names, Custody, Problem);
						Out = SimTest::PlayCustody::With(Custody); // the case file has its own section
						return bLoaded;
					},
					[&Names](const FArrest& In) { return SaveSim::WriteCustody(In.Custody, Names); }, &SimTest::PlayCustody::Step);
				break;
			}
			case SaveSim::Section::Road:
			{
				const SaveSim::FRoadNames& Names = SimTest::PlayRoad::Names();
				ExerciseLater<RoadSim::FRoad>("road", Section, Rng, C, bReadersOnly, 60,
					[&Names](const FSection& In, RoadSim::FRoad& Out, std::string& Problem) { return SaveSim::ReadRoad(In, Names, Out, Problem); },
					[&Names](const RoadSim::FRoad& In) { return SaveSim::WriteRoad(In, Names); }, &SimTest::PlayRoad::Step);
				break;
			}
			case SaveSim::Section::Rivals:
			{
				const SaveSim::FRivalNames& Names = SimTest::PlayRivals::Names();
				ExerciseLater<RivalSim::FRivals>("rivals", Section, Rng, C, bReadersOnly, 60,
					[&Names](const FSection& In, RivalSim::FRivals& Out, std::string& Problem) { return SaveSim::ReadRivals(In, Names, Out, Problem); },
					[&Names](const RivalSim::FRivals& In) { return SaveSim::WriteRivals(In, Names); }, &SimTest::PlayRivals::Step);
				break;
			}
			case SaveSim::Section::Property:
			{
				const std::vector<std::string>& Names = SimTest::PlayProperty::Names();
				ExerciseLater<PropertySim::FProperty>("places", Section, Rng, C, bReadersOnly, 60,
					[&Names](const FSection& In, PropertySim::FProperty& Out, std::string& Problem) { return SaveSim::ReadProperty(In, Names, Out, Problem); },
					[&Names](const PropertySim::FProperty& In) { return SaveSim::WriteProperty(In, Names); }, &SimTest::PlayProperty::Step);
				break;
			}
			case SaveSim::Section::Fronts:
			{
				using SimTest::PlayFronts::FBusiness;
				const SaveSim::FFrontNames& Names = SimTest::PlayFronts::Names();
				ExerciseLater<FBusiness>("fronts", Section, Rng, C, bReadersOnly, 60,
					[&Names](const FSection& In, FBusiness& Out, std::string& Problem)
					{
						FrontSim::FFronts Fronts;
						const bool bLoaded = SaveSim::ReadFronts(In, Names, Fronts, Problem);
						Out = SimTest::PlayFronts::With(Fronts); // the books have their own section
						return bLoaded;
					},
					[&Names](const FBusiness& In) { return SaveSim::WriteFronts(In.Fronts, Names); }, &SimTest::PlayFronts::Step);
				break;
			}
			case SaveSim::Section::Deputy:
			{
				const SaveSim::FDeputyNames& Names = SimTest::PlayDeputy::Names();
				ExerciseLater<DeputySim::FHour>("deputy", Section, Rng, C, bReadersOnly, 60,
					[&Names](const FSection& In, DeputySim::FHour& Out, std::string& Problem)
					{
						const bool bLoaded = SaveSim::ReadDeputy(In, Names, Out, Problem);
						static const DeputySim::FHour Fresh = SimTest::PlayDeputy::Start();
						std::copy(std::begin(Fresh.Files), std::end(Fresh.Files), Out.Files); // the case files have sections of their own
						return bLoaded;
					},
					[&Names](const DeputySim::FHour& In) { return SaveSim::WriteDeputy(In, Names); }, &SimTest::PlayDeputy::Step);
				break;
			}
			case SaveSim::Section::Away:
				ExerciseLater<AwaySim::FAway>("away", Section, Rng, C, bReadersOnly, 60, &SaveSim::ReadAway, &SaveSim::WriteAway, &StepAway);
				break;
			case SaveSim::Section::Money: Money = &Section; break;
			case SaveSim::Section::Orders: Orders = &Section; break;
			case SaveSim::Section::Bills: Bills = &Section; break;
			case SaveSim::Section::Regulars: Regulars = &Section; break;
			default: break;
			}
		}
		if (Money || Orders || Bills || Regulars)
		{
			for (const EconomySim::FSetup* Setup : { &T.VersionOne.Setup, &T.Remembering.Setup })
			{
				EconomySim::FEvents Ignored;
				static const EconomySim::FEconomy FreshOne = [] { EconomySim::FEvents E; return EconomySim::NewEconomy(Tables().VersionOne.Setup, 480, 1, E); }();
				static const EconomySim::FEconomy FreshThree = [] { EconomySim::FEvents E; return EconomySim::NewEconomy(Tables().Remembering.Setup, 480, 1, E); }();
				EconomySim::FEconomy Economy = Setup->Trust.bEnabled ? FreshThree : FreshOne;
				std::vector<std::string> Notes;
				if (SaveSim::ReadEconomy(Money, Orders, Bills, Regulars, *Setup, Economy, Notes, Why) && !bReadersOnly)
				{
					ExerciseEconomy(Economy, *Setup, Rng, C, Setup->Trust.bEnabled ? "v3" : "v1");
				}
			}
		}
	}
}
