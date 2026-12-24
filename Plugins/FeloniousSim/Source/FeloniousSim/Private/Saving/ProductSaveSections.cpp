// The product part of the save. See ProductSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.

#include "Saving/ProductSaveSections.h"

#include "SaveLimits.h"
#include "Saving/SaveSections.h"

#include <cmath>

namespace SaveSim
{
	namespace
	{
		// The models' structs field by field, in the same order. If a size check below
		// fails to compile, a field was added to one of them: save it in the Write and
		// Read functions here with a new field number, then add it here too.
		struct FQualityFields
		{
			float PotencyPercent;
			float Potency;
			float Aroma;
			float Look;
			float Smoothness;
			float Safety;
			float Consistency;
			float Overall;
			PlantSim::EGrade Grade;
			bool bReadyToSell;
			float WeightGrams;
			float CutRipeness;
			PlantSim::ETrouble WorstTrouble;
			float WorstTroubleStress;
		};
		struct FBagFields
		{
			float TrueGrams;
			float ShownGrams;
			float TargetGrams;
			CraftSim::EBagVerdict Verdict;
			float SmellReductionPercent;
			PlantSim::FQuality Quality;
		};
		struct FGearFields
		{
			float Condition;
			float LifeScale;
			bool bStuckOn;
			float Finish;
			int LastUsedDay;
		};
	}

	static_assert(sizeof(PlantSim::FQuality) == sizeof(FQualityFields), "PlantSim::FQuality changed: save its new field in ProductSaveSections.cpp.");
	static_assert(sizeof(CraftSim::FBag) == sizeof(FBagFields), "CraftSim::FBag changed: save its new field in ProductSaveSections.cpp.");
	static_assert(sizeof(GearSim::FGear) == sizeof(FGearFields), "GearSim::FGear changed: save its new field in ProductSaveSections.cpp.");
	static_assert(sizeof(CraftSim::FPan) == sizeof(float), "CraftSim::FPan changed: save its new field in ProductSaveSections.cpp.");
	static_assert(sizeof(CraftSim::FRandom) == sizeof(std::uint32_t), "CraftSim::FRandom changed: save its new field in ProductSaveSections.cpp.");

	namespace
	{
		namespace ProductField
		{
			constexpr std::uint16_t Name = 1;
			constexpr std::uint16_t StrainRow = 2;
		}

		namespace SuppliesField
		{
			constexpr std::uint16_t Seed = 1; // repeated: one row count per seed row
			constexpr std::uint16_t Item = 2; // repeated: one row count per equipment row
		}

		// Inside one row count.
		namespace RowCountField
		{
			constexpr std::uint16_t Row = 1;
			constexpr std::uint16_t Count = 2;
		}

		namespace BagsField
		{
			constexpr std::uint16_t Bag = 1; // repeated: one object per bag, in order
		}

		// Inside one bag.
		namespace BagField
		{
			constexpr std::uint16_t ProductKey = 1;
			constexpr std::uint16_t PackagingRow = 2;
			constexpr std::uint16_t Model = 3;
		}

		// Inside the bag model object.
		namespace BagModelField
		{
			constexpr std::uint16_t TrueGrams = 1;
			constexpr std::uint16_t ShownGrams = 2;
			constexpr std::uint16_t TargetGrams = 3;
			constexpr std::uint16_t Verdict = 4;
			constexpr std::uint16_t SmellReductionPercent = 5;
			constexpr std::uint16_t Quality = 6;
		}

		// Inside a report card.
		namespace QualityField
		{
			constexpr std::uint16_t PotencyPercent = 1;
			constexpr std::uint16_t Potency = 2;
			constexpr std::uint16_t Aroma = 3;
			constexpr std::uint16_t Look = 4;
			constexpr std::uint16_t Smoothness = 5;
			constexpr std::uint16_t Safety = 6;
			constexpr std::uint16_t Consistency = 7;
			constexpr std::uint16_t Overall = 8;
			constexpr std::uint16_t Grade = 9;
			constexpr std::uint16_t ReadyToSell = 10;
			constexpr std::uint16_t WeightGrams = 11;
			// What the grow was like. A bag from before these reads as not known and no trouble.
			constexpr std::uint16_t CutRipeness = 12;
			constexpr std::uint16_t WorstTrouble = 13;
			constexpr std::uint16_t WorstTroubleStress = 14;
		}

		// Inside a piece of gear.
		namespace GearField
		{
			constexpr std::uint16_t Condition = 1;
			constexpr std::uint16_t LifeScale = 2;
			constexpr std::uint16_t StuckOn = 3;
			constexpr std::uint16_t Finish = 4;
			constexpr std::uint16_t LastUsedDay = 5;
		}

		namespace ScaleField
		{
			constexpr std::uint16_t PanTrueGrams = 1;
			constexpr std::uint16_t RandomState = 2;
			constexpr std::uint16_t Gear = 3; // only once it isn't as good as new
		}

		bool IsGrams(float Value)
		{
			return Limits::IsAmount(Value);
		}

		void WriteRowCounts(FFieldWriter& Out, std::uint16_t Tag, const std::map<std::string, std::int32_t>& Counts)
		{
			for (const auto& [Row, Count] : Counts)
			{
				FFieldWriter Entry;
				Entry.WriteString(RowCountField::Row, Row);
				Entry.WriteInt32(RowCountField::Count, Count);
				Out.WriteObject(Tag, Entry);
			}
		}

		bool ReadRowCounts(const FFieldReader& In, std::uint16_t Tag, std::map<std::string, std::int32_t>& Out)
		{
			for (const FFieldReader& Entry : In.ReadObjects(Tag))
			{
				std::string Row;
				std::int32_t Count = 0;
				Entry.ReadString(RowCountField::Row, Row);
				Entry.ReadInt32(RowCountField::Count, Count);
				if (!Entry.IsValid() || Row.empty() || !Limits::IsCount(Count))
				{
					return false;
				}
				Out[Row] = Count;
			}
			return true;
		}
	}

	// ---- Report card ----

	void WriteQuality(FFieldWriter& Out, const PlantSim::FQuality& Quality)
	{
		using namespace QualityField;
		Out.WriteFloat(PotencyPercent, Quality.PotencyPercent);
		Out.WriteFloat(Potency, Quality.Potency);
		Out.WriteFloat(Aroma, Quality.Aroma);
		Out.WriteFloat(Look, Quality.Look);
		Out.WriteFloat(Smoothness, Quality.Smoothness);
		Out.WriteFloat(Safety, Quality.Safety);
		Out.WriteFloat(Consistency, Quality.Consistency);
		Out.WriteFloat(Overall, Quality.Overall);
		Out.WriteInt32(Grade, static_cast<std::int32_t>(Quality.Grade));
		Out.WriteBool(ReadyToSell, Quality.bReadyToSell);
		Out.WriteFloat(WeightGrams, Quality.WeightGrams);
		// Left out when not known, so a report card from before them stays as it was.
		if (Quality.CutRipeness != PlantSim::FQuality{}.CutRipeness)
		{
			Out.WriteFloat(CutRipeness, Quality.CutRipeness);
		}
		if (Quality.WorstTrouble != PlantSim::ETrouble::None)
		{
			Out.WriteInt32(WorstTrouble, static_cast<std::int32_t>(Quality.WorstTrouble));
		}
		if (Quality.WorstTroubleStress != 0.f)
		{
			Out.WriteFloat(WorstTroubleStress, Quality.WorstTroubleStress);
		}
	}

	bool ReadQuality(const FFieldReader& In, PlantSim::FQuality& Out, std::string& OutProblem)
	{
		using namespace QualityField;
		PlantSim::FQuality Quality;
		bool bOk = In.IsValid();
		const auto Float = [&In, &bOk](std::uint16_t Tag, float& Value)
		{
			In.ReadFloat(Tag, Value);
			bOk = bOk && Limits::IsNumber(Value);
		};
		Float(PotencyPercent, Quality.PotencyPercent);
		Float(Potency, Quality.Potency);
		Float(Aroma, Quality.Aroma);
		Float(Look, Quality.Look);
		Float(Smoothness, Quality.Smoothness);
		Float(Safety, Quality.Safety);
		Float(Consistency, Quality.Consistency);
		Float(Overall, Quality.Overall);
		Float(WeightGrams, Quality.WeightGrams);
		Float(CutRipeness, Quality.CutRipeness);
		Float(WorstTroubleStress, Quality.WorstTroubleStress);
		std::int32_t GradeValue = 0;
		In.ReadInt32(Grade, GradeValue);
		std::int32_t TroubleValue = 0;
		In.ReadInt32(WorstTrouble, TroubleValue);
		In.ReadBool(ReadyToSell, Quality.bReadyToSell);
		bOk = bOk && GradeValue >= 0 && GradeValue <= static_cast<std::int32_t>(PlantSim::EGrade::Exotic) && Quality.WeightGrams >= 0.f
			&& TroubleValue >= 0;
		if (!bOk)
		{
			OutProblem = "A bag's grade in the save is damaged.";
			return false;
		}
		Quality.Grade = static_cast<PlantSim::EGrade>(GradeValue);
		Quality.WorstTrouble = TroubleValue < PlantSim::TroubleCount ? static_cast<PlantSim::ETrouble>(TroubleValue) : PlantSim::ETrouble::None; // one of a later game
		Out = Quality;
		return true;
	}

	// ---- Bag model ----

	void WriteBagModel(FFieldWriter& Out, const CraftSim::FBag& Bag)
	{
		using namespace BagModelField;
		Out.WriteFloat(TrueGrams, Bag.TrueGrams);
		Out.WriteFloat(ShownGrams, Bag.ShownGrams);
		Out.WriteFloat(TargetGrams, Bag.TargetGrams);
		Out.WriteInt32(Verdict, static_cast<std::int32_t>(Bag.Verdict));
		Out.WriteFloat(SmellReductionPercent, Bag.SmellReductionPercent);
		Out.WriteObjectWith(Quality, [&Bag](FFieldWriter& Card) { WriteQuality(Card, Bag.Quality); });
	}

	bool ReadBagModel(const FFieldReader& In, CraftSim::FBag& Out, std::string& OutProblem)
	{
		using namespace BagModelField;
		CraftSim::FBag Bag;
		std::int32_t VerdictValue = 0;
		In.ReadFloat(TrueGrams, Bag.TrueGrams);
		In.ReadFloat(ShownGrams, Bag.ShownGrams);
		In.ReadFloat(TargetGrams, Bag.TargetGrams);
		In.ReadInt32(Verdict, VerdictValue);
		In.ReadFloat(SmellReductionPercent, Bag.SmellReductionPercent);
		const bool bOk = In.IsValid() && IsGrams(Bag.TrueGrams) && IsGrams(Bag.ShownGrams) && IsGrams(Bag.TargetGrams)
			&& VerdictValue >= 0 && VerdictValue <= static_cast<std::int32_t>(CraftSim::EBagVerdict::Heavy)
			&& std::isfinite(Bag.SmellReductionPercent) && Bag.SmellReductionPercent >= 0.f && Bag.SmellReductionPercent <= 100.f;
		if (!bOk)
		{
			OutProblem = "A bag in the save is damaged.";
			return false;
		}
		Bag.Verdict = static_cast<CraftSim::EBagVerdict>(VerdictValue);
		FFieldReader Card;
		if (In.ReadObject(Quality, Card) && !ReadQuality(Card, Bag.Quality, OutProblem))
		{
			return false;
		}
		Out = Bag;
		return true;
	}

	// ---- A piece of gear ----

	void WriteGear(FFieldWriter& Out, const GearSim::FGear& Gear)
	{
		using namespace GearField;
		Out.WriteFloat(Condition, Gear.Condition);
		Out.WriteFloat(LifeScale, Gear.LifeScale);
		Out.WriteBool(StuckOn, Gear.bStuckOn);
		Out.WriteFloat(Finish, Gear.Finish);
		Out.WriteInt32(LastUsedDay, Gear.LastUsedDay);
	}

	bool ReadGear(const FFieldReader& In, GearSim::FGear& Out, std::string& OutProblem)
	{
		using namespace GearField;
		GearSim::FGear Gear;
		In.ReadFloat(Condition, Gear.Condition);
		In.ReadFloat(LifeScale, Gear.LifeScale);
		In.ReadBool(StuckOn, Gear.bStuckOn);
		In.ReadFloat(Finish, Gear.Finish);
		In.ReadInt32(LastUsedDay, Gear.LastUsedDay);
		const bool bOk = In.IsValid() && Gear.Condition >= 0.f && Gear.Condition <= 1.f && Gear.LifeScale > 0.f && Gear.LifeScale <= Limits::HighestShare
			&& Gear.Finish >= 0.f && Gear.Finish <= 1.f && Limits::IsDay(Gear.LastUsedDay);
		if (!bOk)
		{
			OutProblem = "A piece of gear in the save is damaged.";
			return false;
		}
		Out = Gear;
		return true;
	}

	// ---- Product ----

	FSection WriteProduct(const FProductSave& Product)
	{
		FFieldWriter Out;
		Out.WriteString(ProductField::Name, Product.Name);
		Out.WriteString(ProductField::StrainRow, Product.StrainRow);
		return FinishSection(ProductVersion, Out);
	}

	bool ReadProduct(const FSection& Section, FProductSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, ProductVersion, "product", In, OutProblem))
		{
			return false;
		}
		FProductSave Product;
		In.ReadString(ProductField::Name, Product.Name);
		In.ReadString(ProductField::StrainRow, Product.StrainRow);
		Out = Product;
		return true;
	}

	// ---- Supplies ----

	FSection WriteSupplies(const FSuppliesSave& Supplies)
	{
		FFieldWriter Out;
		WriteRowCounts(Out, SuppliesField::Seed, Supplies.Seeds);
		WriteRowCounts(Out, SuppliesField::Item, Supplies.Items);
		return FinishSection(SuppliesVersion, Out);
	}

	bool ReadSupplies(const FSection& Section, FSuppliesSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, SuppliesVersion, "supplies", In, OutProblem))
		{
			return false;
		}
		FSuppliesSave Supplies;
		if (!ReadRowCounts(In, SuppliesField::Seed, Supplies.Seeds) || !ReadRowCounts(In, SuppliesField::Item, Supplies.Items))
		{
			OutProblem = "The supplies in the save are damaged.";
			return false;
		}
		Out = Supplies;
		return true;
	}

	// ---- Bags ----

	FSection WriteBags(const FBagsSave& Container)
	{
		FFieldWriter Out;
		for (const FBagSave& Each : Container.Bags)
		{
			Out.WriteObjectWith(BagsField::Bag, [&Each](FFieldWriter& Entry)
			{
				Entry.WriteString(BagField::ProductKey, Each.ProductKey);
				Entry.WriteString(BagField::PackagingRow, Each.PackagingRow);
				Entry.WriteObjectWith(BagField::Model, [&Each](FFieldWriter& Model) { WriteBagModel(Model, Each.Bag); });
			});
		}
		return FinishSection(BagsVersion, Out);
	}

	bool ReadBags(const FSection& Section, FBagsSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, BagsVersion, "bags", In, OutProblem))
		{
			return false;
		}
		FBagsSave Container;
		for (const FFieldReader& Entry : In.ReadObjects(BagsField::Bag))
		{
			FBagSave Each;
			Entry.ReadString(BagField::ProductKey, Each.ProductKey);
			Entry.ReadString(BagField::PackagingRow, Each.PackagingRow);
			FFieldReader Model;
			if (!Entry.IsValid() || !Entry.ReadObject(BagField::Model, Model))
			{
				OutProblem = "A bag in the save is damaged.";
				return false;
			}
			if (!ReadBagModel(Model, Each.Bag, OutProblem))
			{
				return false;
			}
			Container.Bags.push_back(Each);
		}
		Out = Container;
		return true;
	}

	// ---- Scale ----

	FSection WriteScale(const FScaleSave& Scale)
	{
		FFieldWriter Out;
		Out.WriteFloat(ScaleField::PanTrueGrams, Scale.Pan.TrueGrams);
		Out.WriteUInt64(ScaleField::RandomState, Scale.Random.State);
		if (Scale.Gear != GearSim::FGear{})
		{
			FFieldWriter Gear;
			WriteGear(Gear, Scale.Gear);
			Out.WriteObject(ScaleField::Gear, Gear);
		}
		return FinishSection(ScaleVersion, Out);
	}

	bool ReadScale(const FSection& Section, FScaleSave& Out, std::string& OutProblem)
	{
		FFieldReader In;
		if (!OpenSection(Section, ScaleVersion, "scale", In, OutProblem))
		{
			return false;
		}
		FScaleSave Scale;
		std::uint64_t State = Scale.Random.State;
		// Every save has both of these.
		if (!In.ReadFloat(ScaleField::PanTrueGrams, Scale.Pan.TrueGrams) || !In.ReadUInt64(ScaleField::RandomState, State)
			|| !IsGrams(Scale.Pan.TrueGrams) || State > 0xFFFFFFFFull)
		{
			OutProblem = "The scale in the save is damaged.";
			return false;
		}
		Scale.Random.State = static_cast<std::uint32_t>(State);
		FFieldReader Gear;
		if (In.ReadObject(ScaleField::Gear, Gear) && !ReadGear(Gear, Scale.Gear, OutProblem))
		{
			return false;
		}
		Out = Scale;
		return true;
	}
}
