// What the save holds. See SaveSections.h.
//
// Each section lists its field numbers once, here. They are written into save
// files: never change or reuse a number. A field that is no longer needed keeps
// its number, commented as retired.

#include "Saving/SaveSections.h"

#include "CrossBookFields.h"
#include "FieldList.h"
#include "SaveLimits.h"
#include "Saving/AwaySaveSections.h"
#include "Saving/BankSaveSections.h"
#include "Saving/BrickSaveSections.h"
#include "Saving/BulkBuyerSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/CrossBookSave.h"
#include "Saving/CustodySaveSections.h"
#include "Saving/DaySaveSections.h"
#include "Saving/DeputySaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/FrontSaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/InvestigatorSaveSections.h"
#include "Saving/LampSaveSections.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/PreRollSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/RegularsSave.h"
#include "Saving/PropertySaveSections.h"
#include "Saving/RivalSaveSections.h"
#include "Saving/StorySaveSections.h"
#include "Saving/RoadSaveSections.h"

#include <cmath>

namespace SaveSim
{
	// If one of these fails to compile, a field was added to the plant or batch model.
	// Add it to WritePlantModel and ReadPlantModel (or the batch pair) below with a new
	// field number, then update the size here. That keeps every field in the save.
	static_assert(sizeof(PlantSim::FPlant) == 240, "PlantSim::FPlant changed: save its new field in SaveSections.cpp, then update this size.");
	static_assert(sizeof(PlantSim::FBatch) == 108, "PlantSim::FBatch changed: save its new field in SaveSections.cpp, then update this size.");

	namespace
	{
		namespace RunInfoField
		{
			constexpr std::uint16_t GameRulesRow = 1;
			constexpr std::uint16_t SavedByBuild = 2;
			constexpr std::uint16_t Seed = 3;
		}

		namespace ClockField
		{
			constexpr std::uint16_t GameMinutes = 1;
		}

		namespace PlantField
		{
			constexpr std::uint16_t HasPlant = 1;
			constexpr std::uint16_t StrainRow = 2;
			constexpr std::uint16_t RulesRow = 3;
			constexpr std::uint16_t Model = 4;
			constexpr std::uint16_t LampLightOutput = 5;
			constexpr std::uint16_t LampBestDistanceCm = 6;
			constexpr std::uint16_t LampBurnDistanceCm = 7;
			constexpr std::uint16_t LampHeightAboveSoilCm = 8;
			constexpr std::uint16_t LampOn = 9;
			constexpr std::uint16_t Troubles = 10; // from demo version 4; left out while nothing can be wrong with a plant
			constexpr std::uint16_t Genes = 11; // only for a plant with genes of its own.
			constexpr std::uint16_t Line = 300; // only for a plant the player bred, or one with seeds
		}

		// Inside the plant model object.
		namespace PlantModelField
		{
			constexpr std::uint16_t Stage = 1;
			constexpr std::uint16_t AgeHours = 2;
			constexpr std::uint16_t StageHours = 3;
			constexpr std::uint16_t Frame = 4;
			constexpr std::uint16_t BudGrams = 5;
			constexpr std::uint16_t FlowerProgress = 6;
			constexpr std::uint16_t Water = 7;
			constexpr std::uint16_t RootWetness = 8;
			constexpr std::uint16_t Feed = 9;
			constexpr std::uint16_t Health = 10;
			constexpr std::uint16_t Stress = 11;
			constexpr std::uint16_t TipBurn = 12;
			constexpr std::uint16_t Legginess = 13;
			constexpr std::uint16_t GrowthHours = 14;
			constexpr std::uint16_t LightHistory = 15;
			constexpr std::uint16_t LightHistoryNext = 16;
			constexpr std::uint16_t LightHoursRecorded = 17;
			constexpr std::uint16_t LastWaterScore = 18;
			constexpr std::uint16_t LastFeedScore = 19;
			constexpr std::uint16_t LastDailyLight = 20;
			constexpr std::uint16_t FlowerStatHours = 21;
			constexpr std::uint16_t FlowerCareSum = 22;
			constexpr std::uint16_t FlowerStressSum = 23;
			constexpr std::uint16_t FlowerLightSum = 24;
			// Broken nights. A save from before them has none of these, and loads with no night trouble.
			constexpr std::uint16_t NightHours = 25;
			constexpr std::uint16_t NightTrouble = 26;
			constexpr std::uint16_t MaleFlowers = 27;
			constexpr std::uint16_t MaleFlowersOpen = 28;
			// Stress by trouble. A save from before it has none counted.
			constexpr std::uint16_t TroubleStress = 29;
			// The seed's own ripening. A save from before it has none, and loads on the strain's hour.
			constexpr std::uint16_t RipenShift = 30;
		}

		namespace BatchField
		{
			constexpr std::uint16_t HasBatch = 1;
			constexpr std::uint16_t RulesRow = 2;
			constexpr std::uint16_t Model = 3;
			constexpr std::uint16_t ProductKey = 300; // only for the bud of a cross
		}

		// Inside the batch model object.
		namespace BatchModelField
		{
			constexpr std::uint16_t Stage = 1;
			constexpr std::uint16_t DryGrams = 2;
			constexpr std::uint16_t Moisture = 3;
			constexpr std::uint16_t PotencyPercent = 4;
			constexpr std::uint16_t Care = 5;
			constexpr std::uint16_t AromaPotential = 6;
			constexpr std::uint16_t Consistency = 7;
			constexpr std::uint16_t TrimQuality = 8;
			constexpr std::uint16_t DryingHours = 9;
			constexpr std::uint16_t DryProgress = 10;
			constexpr std::uint16_t DaysToDry = 11;
			constexpr std::uint16_t DrySmoothnessScore = 12;
			constexpr std::uint16_t AromaKeep = 13;
			constexpr std::uint16_t MoldDays = 14;
			constexpr std::uint16_t CureHours = 15;
			constexpr std::uint16_t Taint = 16; // from demo version 4; left out of a clean batch, and reads as 0
			// What the grow was like. A harvest from before these reads as not known and no trouble.
			constexpr std::uint16_t CutRipeness = 17;
			constexpr std::uint16_t WorstTrouble = 18;
			constexpr std::uint16_t WorstTroubleStress = 19;
			// How it hung and the sweat. Each is left out while it has its plain value, so a save from
			// before them reads as a batch hung on the line with a dry, closed jar, and version one's
			// save stays as it was.
			constexpr std::uint16_t OnRail = 32;
			constexpr std::uint16_t Touching = 33;
			constexpr std::uint16_t Thickness = 34;
			constexpr std::uint16_t Sweat = 35;
			constexpr std::uint16_t SweatInside = 36;
			constexpr std::uint16_t LidOff = 37;
			constexpr std::uint16_t Aired = 38;
			constexpr std::uint16_t Light = 48; // after the drying line's and the jar's 32 to 47
			constexpr std::uint16_t AmberLoss = 49;
		}

		// Reads floats and remembers whether any of them was not a real number of a
		// sensible size, which would break the simulation. Missing fields keep their default.
		struct FFloatReader
		{
			const FFieldReader& In;
			bool bAllGood = true;

			void operator()(std::uint16_t Tag, float& Value)
			{
				In.ReadFloat(Tag, Value);
				bAllGood = bAllGood && Limits::IsNumber(Value);
			}
		};
	}

	// ---- Shared by every section's Read and Write ----

	bool OpenSection(const FSection& Section, std::uint16_t CurrentVersion, const char* What, FFieldReader& OutReader, std::string& OutProblem)
	{
		if (Section.Version > CurrentVersion)
		{
			OutProblem = std::string("The ") + What + " was saved by a newer version of the game.";
			return false;
		}
		if (Section.Version == 0)
		{
			OutProblem = std::string("The ") + What + " in the save is damaged (version 0).";
			return false;
		}
		OutReader = FFieldReader(Section.Payload);
		if (!OutReader.IsValid())
		{
			OutProblem = std::string("The ") + What + " in the save is damaged.";
			return false;
		}
		return true;
	}

	FSection FinishSection(std::uint16_t Version, FFieldWriter& Writer)
	{
		FSection Section;
		Section.Version = Version;
		Section.Payload = Writer.TakeBytes();
		return Section;
	}

	// ---- Run info ----

	FSection WriteRunInfo(const FRunInfoSave& Info)
	{
		FFieldWriter Out;
		Out.WriteString(RunInfoField::GameRulesRow, Info.GameRulesRow);
		Out.WriteString(RunInfoField::SavedByBuild, Info.SavedByBuild);
		if (Info.Seed != 0)
		{
			Out.WriteUInt64(RunInfoField::Seed, Info.Seed);
		}
		return FinishSection(RunInfoVersion, Out);
	}

	bool ReadRunInfo(const FSection& Section, FRunInfoSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, RunInfoVersion, "run info", In, OutProblem))
		{
			return false;
		}
		FRunInfoSave Info;
		In.ReadString(RunInfoField::GameRulesRow, Info.GameRulesRow);
		In.ReadString(RunInfoField::SavedByBuild, Info.SavedByBuild);
		In.ReadUInt64(RunInfoField::Seed, Info.Seed);
		Out = Info;
		return true;
	}

	// ---- Clock ----

	FSection WriteClock(const FClockSave& Clock)
	{
		FFieldWriter Out;
		Out.WriteInt64(ClockField::GameMinutes, Clock.GameMinutes);
		return FinishSection(ClockVersion, Out);
	}

	bool ReadClock(const FSection& Section, FClockSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, ClockVersion, "clock", In, OutProblem))
		{
			return false;
		}
		FClockSave Clock;
		if (!In.ReadInt64(ClockField::GameMinutes, Clock.GameMinutes) || !Limits::IsMinute(Clock.GameMinutes))
		{
			OutProblem = "The clock in the save is damaged.";
			return false;
		}
		Out = Clock;
		return true;
	}

	// ---- Plant model ----

	void WritePlantModel(FFieldWriter& Out, const PlantSim::FPlant& Plant)
	{
		using namespace PlantModelField;
		Out.WriteInt32(Stage, static_cast<std::int32_t>(Plant.Stage));
		Out.WriteFloat(AgeHours, Plant.AgeHours);
		Out.WriteFloat(StageHours, Plant.StageHours);
		Out.WriteFloat(Frame, Plant.Frame);
		Out.WriteFloat(BudGrams, Plant.BudGrams);
		Out.WriteFloat(FlowerProgress, Plant.FlowerProgress);
		Out.WriteFloat(Water, Plant.Water);
		Out.WriteFloat(RootWetness, Plant.RootWetness);
		Out.WriteFloat(Feed, Plant.Feed);
		Out.WriteFloat(Health, Plant.Health);
		Out.WriteFloat(Stress, Plant.Stress);
		Out.WriteFloat(TipBurn, Plant.TipBurn);
		Out.WriteFloat(Legginess, Plant.Legginess);
		Out.WriteFloat(GrowthHours, Plant.GrowthHours);
		Out.WriteFloats(LightHistory, Plant.LightHistory, PlantSim::HoursPerDay);
		Out.WriteInt32(LightHistoryNext, Plant.LightHistoryNext);
		Out.WriteInt32(LightHoursRecorded, Plant.LightHoursRecorded);
		Out.WriteFloat(LastWaterScore, Plant.LastWaterScore);
		Out.WriteFloat(LastFeedScore, Plant.LastFeedScore);
		Out.WriteFloat(LastDailyLight, Plant.LastDailyLight);
		Out.WriteFloat(FlowerStatHours, Plant.FlowerStatHours);
		Out.WriteFloat(FlowerCareSum, Plant.FlowerCareSum);
		Out.WriteFloat(FlowerStressSum, Plant.FlowerStressSum);
		Out.WriteFloat(FlowerLightSum, Plant.FlowerLightSum);
		// Only a plant that broken nights have touched writes these, so every other plant's save,
		// version one's included, is byte for byte what it was before the rule existed.
		if (Plant.NightHours != 0 || Plant.NightTrouble != 0.f || Plant.bMaleFlowers || Plant.MaleFlowersOpen != 0.f)
		{
			Out.WriteInt32(NightHours, Plant.NightHours);
			Out.WriteFloat(NightTrouble, Plant.NightTrouble);
			Out.WriteBool(MaleFlowers, Plant.bMaleFlowers);
			Out.WriteFloat(MaleFlowersOpen, Plant.MaleFlowersOpen);
		}
		// Left out of a plant nothing has troubled, the same way.
		if (std::any_of(std::begin(Plant.TroubleStress), std::end(Plant.TroubleStress), [](float Added) { return Added != 0.f; }))
		{
			Out.WriteFloats(TroubleStress, Plant.TroubleStress, PlantSim::TroubleCount);
		}
		if (Plant.RipenShift != 0.f)
		{
			Out.WriteFloat(RipenShift, Plant.RipenShift);
		}
	}

	bool ReadPlantModel(const FFieldReader& In, PlantSim::FPlant& Out, std::string& OutProblem)
	{
		using namespace PlantModelField;
		if (!In.IsValid())
		{
			OutProblem = "The plant in the save is damaged.";
			return false;
		}

		PlantSim::FPlant Plant;
		std::int32_t StageValue = 0;
		if (!In.ReadInt32(Stage, StageValue) || StageValue < 0 || StageValue > static_cast<std::int32_t>(PlantSim::EStage::Dead))
		{
			OutProblem = "The plant in the save has an unknown growth stage.";
			return false;
		}
		Plant.Stage = static_cast<PlantSim::EStage>(StageValue);

		FFloatReader Float{ In };
		Float(AgeHours, Plant.AgeHours);
		Float(StageHours, Plant.StageHours);
		Float(Frame, Plant.Frame);
		Float(BudGrams, Plant.BudGrams);
		Float(FlowerProgress, Plant.FlowerProgress);
		Float(Water, Plant.Water);
		Float(RootWetness, Plant.RootWetness);
		Float(Feed, Plant.Feed);
		Float(Health, Plant.Health);
		Float(Stress, Plant.Stress);
		Float(TipBurn, Plant.TipBurn);
		Float(Legginess, Plant.Legginess);
		Float(GrowthHours, Plant.GrowthHours);
		Float(LastWaterScore, Plant.LastWaterScore);
		Float(LastFeedScore, Plant.LastFeedScore);
		Float(LastDailyLight, Plant.LastDailyLight);
		Float(FlowerStatHours, Plant.FlowerStatHours);
		Float(FlowerCareSum, Plant.FlowerCareSum);
		Float(FlowerStressSum, Plant.FlowerStressSum);
		Float(FlowerLightSum, Plant.FlowerLightSum);
		Float(NightTrouble, Plant.NightTrouble);
		Float(MaleFlowersOpen, Plant.MaleFlowersOpen);
		Float(RipenShift, Plant.RipenShift);
		In.ReadBool(MaleFlowers, Plant.bMaleFlowers);
		In.ReadInt32(NightHours, Plant.NightHours);

		// The light history is a ring of 24 hours; its position must point inside it.
		const std::int64_t HistoryCount = In.ReadFloats(LightHistory, Plant.LightHistory, PlantSim::HoursPerDay);
		In.ReadInt32(LightHistoryNext, Plant.LightHistoryNext);
		In.ReadInt32(LightHoursRecorded, Plant.LightHoursRecorded);
		bool bHistoryOk = HistoryCount == -1 || HistoryCount == PlantSim::HoursPerDay;
		for (float Value : Plant.LightHistory)
		{
			bHistoryOk = bHistoryOk && Limits::IsNumber(Value);
		}
		bHistoryOk = bHistoryOk
			&& Plant.LightHistoryNext >= 0 && Plant.LightHistoryNext < PlantSim::HoursPerDay
			&& Plant.LightHoursRecorded >= 0 && Plant.LightHoursRecorded <= PlantSim::HoursPerDay
			// The hours since the plant's last whole night count up to a day, or are not counted yet.
			&& Plant.NightHours >= PlantSim::NightHoursWaiting && Plant.NightHours < PlantSim::HoursPerDay;

		// Health is a share of 1 that an hour's growth is multiplied by, and the hours the
		// plant has grown are divided by, so a few below zero would divide by nothing.
		const bool bGrowthOk = std::fabs(Plant.Health) <= Limits::HighestShare && Plant.GrowthHours >= 0.f;
		// A save from a game with fewer troubles has a shorter list. One with more has a longer one, and keeps the ones this game knows.
		In.ReadFloats(TroubleStress, Plant.TroubleStress, PlantSim::TroubleCount);
		bool bTroubleOk = true;
		for (float Added : Plant.TroubleStress)
		{
			bTroubleOk = bTroubleOk && Limits::IsAmount(Added);
		}
		if (!Float.bAllGood || !bHistoryOk || !bGrowthOk || !bTroubleOk)
		{
			OutProblem = "The plant in the save is damaged.";
			return false;
		}
		Out = Plant;
		return true;
	}

	// ---- A plant's own genes ----

	namespace
	{
		// If a line with brackets fails to compile, a value was added to that struct: name it
		// there, then save it with a new number.

		static_assert(PlantSim::GeneSlots == 8 && PlantSim::TraitCount == 13,
			"saves hold 13 traits with 8 gene slots each: a change here needs a step that gives plants from older saves the missing copies");
		inline constexpr std::size_t CopiesPerTrait = static_cast<std::size_t>(PlantSim::GeneSlots) * 2;

		template <typename TFields, typename TGenome>
		void GenomeFields(TFields& Fields, TGenome& Genome)
		{
			auto& [Copies, AutoflowerCopies, ScentCopies, bMale, FounderStability] = Genome;
			for (int Trait = 0; Trait < PlantSim::TraitCount; ++Trait)
			{
				Fields.NamedNumbers(1, PlantSim::TraitNames[Trait], &Copies[Trait][0][0], CopiesPerTrait);
			}
			Fields.Bool(2, AutoflowerCopies[0]);
			Fields.Bool(3, AutoflowerCopies[1]);
			Fields.Named(4, ScentCopies[0], PlantSim::ScentNames);
			Fields.Named(5, ScentCopies[1], PlantSim::ScentNames);
			Fields.Bool(6, bMale);
			Fields.Share(7, FounderStability);
		}

		template <typename TFields, typename TGenes>
		void GenesFields(TFields& Fields, TGenes& Genes)
		{
			auto& [bHasGenome, Line, Genome, Evenness, Luck, Scent, bClone, CloneVigor, MotherFatigue, bSexReversed, bSeeded, PollinatedAtProgress, Father,
				bFatherSexReversed] = Genes;
			// Line isn't saved: it is the strain row's numbers, and PlantSim::RestoreLine puts them back.
			Fields.Must(1);
			Fields.Bool(1, bHasGenome);
			Fields.Object(2, [&Genes](auto& Inner) { GenomeFields(Inner, Genes.Genome); });
			Fields.NamedAmounts(3, Luck, PlantSim::TraitNames);
			Fields.Named(4, Scent, PlantSim::ScentNames);
			Fields.Bool(5, bClone);
			Fields.Share(6, CloneVigor);
			Fields.Share(7, MotherFatigue);
			Fields.Bool(8, bSexReversed);
			Fields.Bool(9, bSeeded);
			Fields.Share(10, PollinatedAtProgress);
			Fields.Object(11, [&Genes](auto& Inner) { GenomeFields(Inner, Genes.Father); });
			Fields.Bool(12, bFatherSexReversed);
			Fields.Share(13, Evenness);
		}
	}

	void WriteGenesModel(FFieldWriter& Out, const PlantSim::FPlantGenes& Genes)
	{
		FFieldsOut Fields(Out);
		GenesFields(Fields, Genes);
	}

	bool ReadGenesModel(const FFieldReader& In, PlantSim::FPlantGenes& Out, std::string& OutProblem)
	{
		PlantSim::FPlantGenes Genes;
		FFieldsIn Fields(In);
		GenesFields(Fields, Genes);
		if (!In.Has(13))
		{
			// A save from before Evenness: its strains' own Stability is exact for a bought seed,
			// a little low for a first cross and too high for most later ones, whose parents aren't saved.
			Genes.Evenness = Genes.Genome.FounderStability;
		}
		if (!Fields.IsGood())
		{
			OutProblem = "The plant's genes in the save are damaged.";
			return false;
		}
		Out = Genes;
		return true;
	}

	// ---- Plant section ----

	FSection WritePlant(const FPlantSave& Pot)
	{
		FFieldWriter Out;
		Out.WriteBool(PlantField::HasPlant, Pot.bHasPlant);
		Out.WriteString(PlantField::StrainRow, Pot.StrainRow);
		Out.WriteString(PlantField::RulesRow, Pot.RulesRow);
		if (Pot.bHasPlant)
		{
			FFieldWriter Model;
			WritePlantModel(Model, Pot.Plant);
			Out.WriteObject(PlantField::Model, Model);
			if (HasTroubles(Pot.Troubles))
			{
				FFieldWriter Troubles;
				WriteTroublesModel(Troubles, Pot.Troubles);
				Out.WriteObject(PlantField::Troubles, Troubles);
			}
		}
		Out.WriteFloat(PlantField::LampLightOutput, Pot.LampLightOutput);
		Out.WriteFloat(PlantField::LampBestDistanceCm, Pot.LampBestDistanceCm);
		Out.WriteFloat(PlantField::LampBurnDistanceCm, Pot.LampBurnDistanceCm);
		Out.WriteFloat(PlantField::LampHeightAboveSoilCm, Pot.LampHeightAboveSoilCm);
		Out.WriteBool(PlantField::LampOn, Pot.bLampOn);
		if (Pot.bHasPlant && Pot.Genes.bHasGenome)
		{
			FFieldWriter Genes;
			WriteGenesModel(Genes, Pot.Genes);
			Out.WriteObject(PlantField::Genes, Genes);
		}
		if (Pot.bHasPlant)
		{
			WritePlantLine(Out, PlantField::Line, Pot.Line);
		}
		return FinishSection(PlantVersion, Out);
	}

	bool ReadPlant(const FSection& Section, FPlantSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, PlantVersion, "plant", In, OutProblem))
		{
			return false;
		}

		FPlantSave Pot;
		if (!In.ReadBool(PlantField::HasPlant, Pot.bHasPlant)) // every save says it: without it, a plant would load as an empty pot
		{
			OutProblem = "The plant in the save is damaged.";
			return false;
		}
		In.ReadString(PlantField::StrainRow, Pot.StrainRow);
		In.ReadString(PlantField::RulesRow, Pot.RulesRow);
		if (Pot.bHasPlant)
		{
			FFieldReader Model;
			if (Pot.StrainRow.empty() || Pot.RulesRow.empty() || !In.ReadObject(PlantField::Model, Model))
			{
				OutProblem = "The plant in the save is damaged.";
				return false;
			}
			if (!ReadPlantModel(Model, Pot.Plant, OutProblem))
			{
				return false;
			}
			FFieldReader Troubles;
			if (In.ReadObject(PlantField::Troubles, Troubles) && !ReadTroublesModel(Troubles, Pot.Troubles, OutProblem))
			{
				return false;
			}
		}

		FFloatReader Float{ In };
		Float(PlantField::LampLightOutput, Pot.LampLightOutput);
		Float(PlantField::LampBestDistanceCm, Pot.LampBestDistanceCm);
		Float(PlantField::LampBurnDistanceCm, Pot.LampBurnDistanceCm);
		Float(PlantField::LampHeightAboveSoilCm, Pot.LampHeightAboveSoilCm);
		In.ReadBool(PlantField::LampOn, Pot.bLampOn);
		if (!Float.bAllGood)
		{
			OutProblem = "The lamp in the save is damaged.";
			return false;
		}

		FFieldReader Genes;
		if (Pot.bHasPlant && In.ReadObject(PlantField::Genes, Genes) && !ReadGenesModel(Genes, Pot.Genes, OutProblem))
		{
			return false;
		}
		if (Pot.bHasPlant && !ReadPlantLine(In, PlantField::Line, Pot.Line))
		{
			OutProblem = "The plant in the save is damaged.";
			return false;
		}

		Out = Pot;
		return true;
	}

	// ---- Batch model ----

	void WriteBatchModel(FFieldWriter& Out, const PlantSim::FBatch& Batch)
	{
		using namespace BatchModelField;
		Out.WriteInt32(Stage, static_cast<std::int32_t>(Batch.Stage));
		Out.WriteFloat(DryGrams, Batch.DryGrams);
		Out.WriteFloat(Moisture, Batch.Moisture);
		Out.WriteFloat(PotencyPercent, Batch.PotencyPercent);
		Out.WriteFloat(Care, Batch.Care);
		Out.WriteFloat(AromaPotential, Batch.AromaPotential);
		Out.WriteFloat(Consistency, Batch.Consistency);
		Out.WriteFloat(TrimQuality, Batch.TrimQuality);
		Out.WriteFloat(DryingHours, Batch.DryingHours);
		Out.WriteFloat(DryProgress, Batch.DryProgress);
		Out.WriteFloat(DaysToDry, Batch.DaysToDry);
		Out.WriteFloat(DrySmoothnessScore, Batch.DrySmoothnessScore);
		Out.WriteFloat(AromaKeep, Batch.AromaKeep);
		Out.WriteFloat(MoldDays, Batch.MoldDays);
		Out.WriteFloat(CureHours, Batch.CureHours);
		if (Batch.Taint != 0.f) // left out of a clean batch, so version one's save stays as it was
		{
			Out.WriteFloat(Taint, Batch.Taint);
		}
		const auto Changed = [&Out](std::uint16_t Tag, float Value, float Plain)
		{
			if (Value != Plain)
			{
				Out.WriteFloat(Tag, Value);
			}
		};
		if (Batch.bOnRail)
		{
			Out.WriteBool(OnRail, true);
		}
		Changed(Touching, Batch.Touching, 0.f);
		Changed(Thickness, Batch.Thickness, 1.f);
		Changed(Sweat, Batch.Sweat, 0.f);
		Changed(SweatInside, Batch.SweatInside, 0.f);
		if (Batch.bLidOff)
		{
			Out.WriteBool(LidOff, true);
		}
		if (Batch.bAired)
		{
			Out.WriteBool(Aired, true);
		}
		if (Batch.CutRipeness != PlantSim::FBatch{}.CutRipeness)
		{
			Out.WriteFloat(CutRipeness, Batch.CutRipeness);
		}
		if (Batch.WorstTrouble != PlantSim::ETrouble::None)
		{
			Out.WriteInt32(WorstTrouble, static_cast<std::int32_t>(Batch.WorstTrouble));
		}
		if (Batch.WorstTroubleStress != 0.f)
		{
			Out.WriteFloat(WorstTroubleStress, Batch.WorstTroubleStress);
		}
		if (Batch.Light != PlantSim::FBatch{}.Light)
		{
			Out.WriteFloat(Light, Batch.Light);
		}
		if (Batch.AmberLoss != 0.f)
		{
			Out.WriteFloat(AmberLoss, Batch.AmberLoss);
		}
	}

	bool ReadBatchModel(const FFieldReader& In, PlantSim::FBatch& Out, std::string& OutProblem)
	{
		using namespace BatchModelField;
		if (!In.IsValid())
		{
			OutProblem = "The harvested batch in the save is damaged.";
			return false;
		}

		PlantSim::FBatch Batch;
		std::int32_t StageValue = 0;
		if (!In.ReadInt32(Stage, StageValue) || StageValue < 0 || StageValue > static_cast<std::int32_t>(PlantSim::EBatchStage::Curing))
		{
			OutProblem = "The harvested batch in the save has an unknown stage.";
			return false;
		}
		Batch.Stage = static_cast<PlantSim::EBatchStage>(StageValue);

		FFloatReader Float{ In };
		Float(DryGrams, Batch.DryGrams);
		Float(Moisture, Batch.Moisture);
		Float(PotencyPercent, Batch.PotencyPercent);
		Float(Care, Batch.Care);
		Float(AromaPotential, Batch.AromaPotential);
		Float(Consistency, Batch.Consistency);
		Float(TrimQuality, Batch.TrimQuality);
		Float(DryingHours, Batch.DryingHours);
		Float(DryProgress, Batch.DryProgress);
		Float(DaysToDry, Batch.DaysToDry);
		Float(DrySmoothnessScore, Batch.DrySmoothnessScore);
		Float(AromaKeep, Batch.AromaKeep);
		Float(MoldDays, Batch.MoldDays);
		Float(CureHours, Batch.CureHours);
		Float(Taint, Batch.Taint);
		Float(CutRipeness, Batch.CutRipeness);
		Float(WorstTroubleStress, Batch.WorstTroubleStress);
		Float(Light, Batch.Light);
		Float(AmberLoss, Batch.AmberLoss);
		std::int32_t TroubleValue = 0;
		In.ReadInt32(WorstTrouble, TroubleValue);
		In.ReadBool(OnRail, Batch.bOnRail);
		Float(Touching, Batch.Touching);
		Float(Thickness, Batch.Thickness);
		Float(Sweat, Batch.Sweat);
		Float(SweatInside, Batch.SweatInside);
		In.ReadBool(LidOff, Batch.bLidOff);
		In.ReadBool(Aired, Batch.bAired);
		// The drying and jar numbers are multiplied into others, so each has to stay a sensible size.
		const auto Within = [](float Value, float Most) { return Value >= 0.f && Value <= Most; };
		if (!Float.bAllGood || TroubleValue < 0 || !Within(Batch.Touching, 1.f) || !Within(Batch.Thickness, Limits::HighestShare)
			|| !Within(Batch.Sweat, Limits::HighestShare) || !Within(Batch.SweatInside, Limits::HighestShare))
		{
			OutProblem = "The harvested batch in the save is damaged.";
			return false;
		}
		Batch.WorstTrouble = TroubleValue < PlantSim::TroubleCount ? static_cast<PlantSim::ETrouble>(TroubleValue) : PlantSim::ETrouble::None; // one of a later game
		Out = Batch;
		return true;
	}

	// ---- Batch section ----

	FSection WriteBatch(const FBatchSave& Container)
	{
		FFieldWriter Out;
		Out.WriteBool(BatchField::HasBatch, Container.bHasBatch);
		Out.WriteString(BatchField::RulesRow, Container.RulesRow);
		if (Container.bHasBatch)
		{
			FFieldWriter Model;
			WriteBatchModel(Model, Container.Batch);
			Out.WriteObject(BatchField::Model, Model);
			if (!Container.ProductKey.empty())
			{
				Out.WriteString(BatchField::ProductKey, Container.ProductKey);
			}
		}
		return FinishSection(BatchVersion, Out);
	}

	bool ReadBatch(const FSection& Section, FBatchSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, BatchVersion, "harvested batch", In, OutProblem))
		{
			return false;
		}

		FBatchSave Container;
		if (!In.ReadBool(BatchField::HasBatch, Container.bHasBatch)) // every save says it: without it, the buds would load as an empty tray
		{
			OutProblem = "The harvested batch in the save is damaged.";
			return false;
		}
		In.ReadString(BatchField::RulesRow, Container.RulesRow);
		if (Container.bHasBatch)
		{
			FFieldReader Model;
			if (Container.RulesRow.empty() || !In.ReadObject(BatchField::Model, Model))
			{
				OutProblem = "The harvested batch in the save is damaged.";
				return false;
			}
			if (!ReadBatchModel(Model, Container.Batch, OutProblem))
			{
				return false;
			}
			In.ReadString(BatchField::ProductKey, Container.ProductKey);
		}
		Out = Container;
		return true;
	}

	// ---- Checks ----

	std::uint16_t CurrentVersionOf(std::uint16_t Type)
	{
		switch (Type)
		{
		case Section::RunInfo:
			return RunInfoVersion;
		case Section::Clock:
			return ClockVersion;
		case Section::Day:
			return DayVersion;
		case Section::Phone:
			return PhoneVersion;
		case Section::Plant:
			return PlantVersion;
		case Section::Batch:
			return BatchVersion;
		case Section::GrowRoom:
			return GrowRoomVersion;
		case Section::Product:
			return ProductVersion;
		case Section::Supplies:
			return SuppliesVersion;
		case Section::Bags:
			return BagsVersion;
		case Section::Scale:
			return ScaleVersion;
		case Section::Gear:
			return GearVersion;
		case Section::Stash:
			return StashVersion;
		case Section::PreRolls:
			return PreRollsVersion;
		case Section::Money:
			return MoneyVersion;
		case Section::Orders:
			return OrdersVersion;
		case Section::Bills:
			return BillsVersion;
		case Section::Regulars:
			return RegularsVersion;
		case Section::Bank:
			return BankVersion;
		case Section::Bricks:
			return BricksVersion;
		case Section::BulkBuyer:
			return BulkBuyerVersion;
		case Section::Heat:
			return HeatVersion;
		case Section::Player:
			return PlayerVersion;
		case Section::Case:
			return CaseVersion;
		case Section::Crew:
			return CrewVersion;
		case Section::Road:
			return RoadVersion;
		case Section::Custody:
			return CustodyVersion;
		case Section::Rivals:
			return RivalsVersion;
		case Section::Property:
			return PropertyVersion;
		case Section::Fronts:
			return FrontsVersion;
		case Section::CrossBook:
			return CrossBookVersion;
		case Section::Lamps:
			return LampsVersion;
		case Section::Story:
			return StoryVersion;
		case Section::Investigator:
			return InvestigatorVersion;
		case Section::Away:
			return AwayVersion;
		case Section::Deputy:
			return DeputyVersion;
		default:
			return 0;
		}
	}

	bool CheckVersions(const FSections& Sections, std::string& OutProblem)
	{
		for (const auto& [Id, Saved] : Sections)
		{
			// Two ways a newer game wrote something this one would get wrong by playing on: a
			// newer version of a section it knows, and a section it doesn't know from the numbers
			// that say "don't play past me" (IsMustKnowSection). Any other unknown section is fine.
			const std::uint16_t Current = CurrentVersionOf(Id.Type);
			if (Current != 0 ? Saved.Version > Current : IsMustKnowSection(Id.Type))
			{
				OutProblem = "This save was made by a newer version of the game. Update the game to keep playing it. The save has not been changed.";
				return false;
			}
		}
		return true;
	}

	bool HoldsRun(const FSections& Sections)
	{
		for (const auto& Saved : Sections)
		{
			if (Saved.first.Type != Section::RunInfo)
			{
				return true;
			}
		}
		return false;
	}
}
