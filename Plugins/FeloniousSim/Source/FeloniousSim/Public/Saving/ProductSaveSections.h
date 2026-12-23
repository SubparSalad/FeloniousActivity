// The product part of the save: what the player has made and has left to make it
// with. Version one's end-of-day save needs it (feature 16: "a fresh start shows
// the plant, jar, product, name and day exactly as you left them").
//
//   - Product, section 20: the product's name, the one the player types the first
//     time they bag a harvest (feature 10), keyed by the product's save id.
//   - Supplies, section 21: seeds and supplies left, such as empty baggies, counted
//     by data table row name. One per save.
//   - Bags, section 22: the sealed bags in one container, keyed by the container's
//     save id, each with its true weight, what the scale showed, the order it was
//     made for and its report card (feature 9).
//   - Scale, section 23: the buds on the scale's pan and the scale's random stream,
//     so a reload can't re-roll the next pinch, and how far the scale has drifted, once
//     it has (C19, demo version 4). Keyed by the scale's save id.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Crafting/CraftModel.h"
#include "Gear/GearModel.h"
#include "Growing/PlantModel.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t ProductVersion = 1;
	inline constexpr std::uint16_t SuppliesVersion = 1;
	inline constexpr std::uint16_t BagsVersion = 1;
	inline constexpr std::uint16_t ScaleVersion = 1;

	// Version one has one product, one shelf of bags and one scale.
	inline constexpr const char* FirstProductSaveKey = "Product1";

	// ---- Product: section 20, one per product ----

	struct FProductSave
	{
		std::string Name;      // what the player called it; empty until they name it
		std::string StrainRow; // DT_PlantStrains row it is made from, if known
	};

	FSection WriteProduct(const FProductSave& Product);
	bool ReadProduct(const FSection& Section, FProductSave& Out, std::string& OutProblem);

	// ---- Supplies: section 21, one per save ----

	struct FSuppliesSave
	{
		// DT_Seeds row name: seeds left. Keep a strain with 0 left: being on the list is how
		// DaySim::TakeSecondPacket knows that its packet has come.
		std::map<std::string, std::int32_t> Seeds;
		std::map<std::string, std::int32_t> Items; // DT_Equipment row name: uses left, such as empty baggies
	};

	FSection WriteSupplies(const FSuppliesSave& Supplies);
	bool ReadSupplies(const FSection& Section, FSuppliesSave& Out, std::string& OutProblem);

	// ---- Bags: section 22, one per container of sealed bags ----

	struct FBagSave
	{
		std::string ProductKey;   // the product's save id, such as FirstProductSaveKey
		std::string PackagingRow; // DT_Equipment row of what sealed it, such as Baggies_100.
		                          // On load the game can read the bag's smell cut from this row again,
		                          // so a balance change to the packaging reaches bags already sealed.
		CraftSim::FBag Bag;       // the bag model's whole state
	};

	struct FBagsSave
	{
		std::vector<FBagSave> Bags; // in the order they sit in the container
	};

	FSection WriteBags(const FBagsSave& Container);
	bool ReadBags(const FSection& Section, FBagsSave& Out, std::string& OutProblem);

	// ---- Scale: section 23, one per scale ----

	struct FScaleSave
	{
		CraftSim::FPan Pan;       // buds on the pan, still part of their batch until a bag is sealed
		CraftSim::FRandom Random; // the scale's random stream: the size of the next grab
		GearSim::FGear Gear{};    // how far it has drifted (C19). Left out of the save while it is as good as new,
		                          // so before demo version 4 a scale saves the same bytes as ever.
	};

	FSection WriteScale(const FScaleSave& Scale);
	bool ReadScale(const FSection& Section, FScaleSave& Out, std::string& OutProblem);

	// ---- The bag model, a report card and a piece of gear on their own, for any section that holds one ----

	void WriteBagModel(FFieldWriter& Out, const CraftSim::FBag& Bag);
	bool ReadBagModel(const FFieldReader& In, CraftSim::FBag& Out, std::string& OutProblem);
	void WriteQuality(FFieldWriter& Out, const PlantSim::FQuality& Quality);
	bool ReadQuality(const FFieldReader& In, PlantSim::FQuality& Out, std::string& OutProblem);
	void WriteGear(FFieldWriter& Out, const GearSim::FGear& Gear);
	bool ReadGear(const FFieldReader& In, GearSim::FGear& Out, std::string& OutProblem);
}
