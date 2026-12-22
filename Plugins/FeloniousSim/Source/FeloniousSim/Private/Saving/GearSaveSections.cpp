// The gear and the hiding spot in the save. See GearSaveSections.h.
//
// The field numbers are listed once, here. They are written into save files:
// never change or reuse a number. A field that is no longer needed keeps its
// number, commented as retired.
//
// If a line with brackets fails to compile, a value was added to that struct: name it
// there, then save it with a new number.

#include "Saving/GearSaveSections.h"

#include "BrickFields.h"
#include "FieldList.h"
#include "Saving/ProductSaveSections.h"

#include <algorithm>
#include <set>

namespace SaveSim
{
	namespace
	{
		// ---- Gear ----

		template <typename TFields, typename TGear>
		void GearFields(TFields& Fields, TGear& Gear)
		{
			auto& [Condition, LifeScale, bStuckOn, Finish] = Gear;
			Fields.Share(1, Condition);
			Fields.Share(2, LifeScale);
			Fields.Bool(3, bStuckOn);
			Fields.Share(4, Finish);
		}

		template <typename TFields, typename TPiece>
		void PieceFields(TFields& Fields, TPiece& Piece)
		{
			auto& [SaveId, EquipmentRow, Gear] = Piece;
			Fields.Text(1, SaveId);
			Fields.Text(2, EquipmentRow);
			Fields.Must(3);
			Fields.Object(3, [&Piece](auto& Inner) { GearFields(Inner, Piece.Gear); });
			Fields.Check(!SaveId.empty() && !EquipmentRow.empty());
		}

		template <typename TFields, typename THome>
		void HomeGearFields(TFields& Fields, THome& Home)
		{
			auto& [Pieces, Random] = Home;
			auto& [State] = Random;
			Fields.Must(1);
			Fields.Bits(1, State);
			Fields.List(2, Pieces, [](auto& Inner, auto& Piece) { PieceFields(Inner, Piece); });
			if constexpr (TFields::bReading)
			{
				std::set<std::string> Seen;
				for (const FGearPieceSave& Piece : Pieces)
				{
					Fields.Check(Seen.insert(Piece.SaveId).second); // no piece twice
				}
			}
		}

		// ---- Stash ----

		template <typename TFields, typename TStored, typename TLabel>
		void StoredBagFields(TFields& Fields, TStored& Stored, TLabel& Label)
		{
			auto& [Id, Bag] = Stored;
			auto& [ProductKey, PackagingRow] = Label;
			Fields.Count(1, Id);
			Fields.Text(2, ProductKey);
			Fields.Text(3, PackagingRow);
			Fields.Model(4, Bag, &WriteBagModel, &ReadBagModel);
			Fields.Check(Id > 0);
		}

		template <typename TFields, typename TSpot>
		void StashFields(TFields& Fields, TSpot& Spot)
		{
			auto& [Stash, Labels] = Spot;
			auto& [bBuilt, Finish, BuiltAtMinute, Bags, NextBagId, Cash, Bricks] = Stash;
			Fields.Must(1);
			Fields.Bool(1, bBuilt);
			Fields.Share(2, Finish);
			Fields.Minute(3, BuiltAtMinute);
			Fields.List(4, Bags, [&Spot](auto& Inner, auto& Stored)
			{
				const auto Found = Spot.Labels.find(Stored.Id);
				FStashLabelSave Label = Found != Spot.Labels.end() ? Found->second : FStashLabelSave{};
				StoredBagFields(Inner, Stored, Label);
				if constexpr (TFields::bReading)
				{
					if (!Label.ProductKey.empty() || !Label.PackagingRow.empty())
					{
						Spot.Labels[Stored.Id] = Label;
					}
				}
			});
			Fields.Count(5, NextBagId);
			Fields.Cents(6, Cash);
			Fields.List(7, Bricks, [](auto& Inner, auto& Brick) { BrickFields(Inner, Brick); }); // the part of Cash that is banded
			Fields.Check(FitInPile(Bricks, Cash));
			if constexpr (TFields::bReading)
			{
				std::set<int> Seen;
				for (const StashSim::FStoredBag& Stored : Bags)
				{
					Fields.Check(Seen.insert(Stored.Id).second);  // no bag twice
					NextBagId = std::max(NextBagId, Stored.Id + 1); // and a new one never takes the number of one still in there
				}
			}
		}
	}

	FSection WriteGear(const FHomeGearSave& Home)
	{
		return WriteSectionWith(GearVersion, Home, [](auto& Fields, auto& Model) { HomeGearFields(Fields, Model); });
	}

	bool ReadGear(const FSection& Section, FHomeGearSave& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, GearVersion, "gear", Out, OutProblem, [](auto& Fields, auto& Model) { HomeGearFields(Fields, Model); });
	}

	FSection WriteStash(const FStashSave& Spot)
	{
		return WriteSectionWith(StashVersion, Spot, [](auto& Fields, auto& Model) { StashFields(Fields, Model); });
	}

	bool ReadStash(const FSection& Section, FStashSave& Out, std::string& OutProblem)
	{
		return ReadSectionWith(Section, StashVersion, "stash", Out, OutProblem, [](auto& Fields, auto& Model) { StashFields(Fields, Model); });
	}
}
