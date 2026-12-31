// What the save holds: one section per thing in the game, and the code that
// turns each into tagged fields and back.
//
// Rules every section follows:
//   - Save state, never tuning numbers. Growth rates, prices and heat amounts come
//     from the data tables when the game loads, so a balance patch reaches old saves.
//   - Refer to data table rows by name ("ShortNotice"), never by position.
//   - Money is whole cents in a 64-bit integer. Time is in-game minutes in a 64-bit
//     integer, counted from midnight at the start of day 1 (see FClockSave).
//   - A random stream's state is saved with its system, so loading can't re-roll an outcome.
//   - Field numbers and section type numbers are written into save files: never change
//     or reuse one. Add new fields with new numbers.
//   - Raise a section's version only when the meaning of a field changes, and add a step
//     to its Read function that upgrades the older version.
//
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Growing/CrossBook.h"
#include "Growing/GrowProblems.h"
#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
// Set where Unreal's linker needs a function by name; the plain C++ tests have no need of it.
#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace SaveSim
{
	// Section types. These numbers are written into save files: never change or reuse one.
	namespace Section
	{
		inline constexpr std::uint16_t RunInfo = 1;  // which rules the run uses, and which build saved it
		inline constexpr std::uint16_t Clock = 2;    // in-game time
		inline constexpr std::uint16_t Day = 3;      // the notes for the day's summary and the phone's light, one per save (DaySaveSections.h)
		inline constexpr std::uint16_t Phone = 4;    // the phone's texts, what was read and how each order ended, one per save (PhoneSaveSections.h)
		inline constexpr std::uint16_t Plant = 10;   // a pot and its plant, keyed by the pot's save id
		inline constexpr std::uint16_t Batch = 11;   // harvested buds in a container, keyed by its save id
		inline constexpr std::uint16_t GrowRoom = 12; // a closet or tent: its air and what lives in it, keyed by its save id (version 4; GrowRoomSaveSections.h)
		inline constexpr std::uint16_t CrossBook = 13; // the crosses the player bred and the envelopes of seeds, one per save (CrossBookSave.h)
		inline constexpr std::uint16_t Lamps = 15;   // each lamp's place, height and switch, one per save (LampSaveSections.h)
		inline constexpr std::uint16_t Product = 20;  // a product's name, keyed by the product's save id (ProductSaveSections.h)
		inline constexpr std::uint16_t Supplies = 21; // seeds and supplies left, such as empty baggies (ProductSaveSections.h)
		inline constexpr std::uint16_t Bags = 22;     // sealed bags in a container, keyed by its save id (ProductSaveSections.h)
		inline constexpr std::uint16_t Scale = 23;    // the scale's pan and random stream, keyed by its save id (ProductSaveSections.h)
		inline constexpr std::uint16_t Gear = 24;     // how worn and how well built each piece of gear is, keyed by the home's save id (GearSaveSections.h)
		inline constexpr std::uint16_t Stash = 25;    // a hiding spot the player built and what's in it, keyed by its save id (GearSaveSections.h)
		inline constexpr std::uint16_t PreRolls = 26; // pre-rolls kept together, keyed by the save id of what holds them (version 4; PreRollSaveSections.h)
		inline constexpr std::uint16_t Money = 30;    // cash jar, price per gram, the day's ledger (EconomySaveSections.h)
		inline constexpr std::uint16_t Orders = 31;   // regulars, open orders, the economy's random stream (EconomySaveSections.h)
		inline constexpr std::uint16_t Bills = 32;    // bills and rent due, eviction (EconomySaveSections.h)
		inline constexpr std::uint16_t Regulars = 33; // what the regulars remember: trust, memories, credit, one per save (version 3; RegularsSave.h)
		inline constexpr std::uint16_t Bank = 34;     // clean money, front businesses and the paper trail, keyed by the player's save id (BankSaveSections.h)
		inline constexpr std::uint16_t Bricks = 35;   // which part of the jar's cash is banded (version 3; BrickSaveSections.h)
		inline constexpr std::uint16_t BulkBuyer = 36; // Val, who buys the extra bud on Saturdays, one per save (BulkBuyerSaveSections.h)
		inline constexpr std::uint16_t Heat = 40;     // the heat around a home, keyed by the home's save id (HeatSaveSections.h); 41 to 49 kept for heat
		inline constexpr std::uint16_t Player = 50;   // one player's own state, their skills for now, keyed by the player's save id (PlayerSaveSections.h)
		inline constexpr std::uint16_t Case = 60;     // the case file against one player, keyed by the player's save id (CaseSaveSections.h)
		inline constexpr std::uint16_t Crew = 61;     // everyone who works for the player, one per save (CrewSaveSections.h)
		inline constexpr std::uint16_t Road = 62;     // cars, deliveries and traffic stops, one per save (RoadSaveSections.h)
		inline constexpr std::uint16_t Custody = 63;  // one player's arrest: bail, court and the sentence, keyed by the player's save id (CustodySaveSections.h)
		inline constexpr std::uint16_t Rivals = 64;   // the first rival crew and whose customers are whose, one per save (RivalSaveSections.h)
		inline constexpr std::uint16_t Property = 65; // places rented and owned, what is owed on them and proven pay, one per save (PropertySaveSections.h)
		inline constexpr std::uint16_t Fronts = 66;   // the shops behind the fronts: machines, customers, soap and visits, keyed by the player's save id (FrontSaveSections.h)
		inline constexpr std::uint16_t Investigator = 67; // the financial investigator's file on one player, keyed by their save id (InvestigatorSaveSections.h)
		inline constexpr std::uint16_t Away = 68;     // a crew's time away from an always-on server: who is on, waiting warrants and the report, one per save (AwaySaveSections.h)
		inline constexpr std::uint16_t Deputy = 70;   // the one-hour deputy test, one per save; its two case files are sections of their own (DeputySaveSections.h)
		inline constexpr std::uint16_t Story = 80;    // the scripted scenes played and what the regulars have told, one per save (StorySaveSections.h)
	}

	// Numbers no line above may take. The save plan keeps them for a feature that isn't built yet,
	// or for the tests (docs/proposals/save-plan.md, "Reserved numbers": that page has the reasons,
	// and wins where this list is behind). A feature takes its numbers from there, never "the next
	// free one": two pull requests that each took the next free number have cost a run before.
	//   5            the last tenant's line in a run
	//   14           one spare beside the cross book
	//   15, 16       the lamps, and one spare
	//   27, 28       the shop's open orders and parcels, and one spare
	//   37           a spare beside Val, the cheap buyer (36)
	//   41 to 49     heat
	//   68, 69       what happened while you were away, and one spare
	//   71 to 79     the police and deputy side
	//   81           a spare beside the story (80)
	//   82 to 99     the pool for a system the plan doesn't name yet
	//   200 to 203, 250, 777   never: the tests use them as kinds no game knows
	//   1000 to 1999 "must know" sections, below
	//   60000 to 60099   the browser game's own (Tools/prototype/core): 60000 its extras, 60001 the
	//                sticker book, 60002 the whole moment, 60003 to 60009 friends, the rest its pool

	// "Must know" sections. A section this game doesn't know is kept as it is and written back, so
	// an older game can open a newer save and lose nothing. That is wrong for a feature an older
	// game would break by playing on without it, such as a friends' run opened as a solo one. Such
	// a feature gives its section a number from 1000 to 1999: its own number plus 1000, with 1900
	// for the friends' crew run and 1901 to 1999 for the browser game. CheckVersions refuses a save
	// that holds one this game doesn't know, as it refuses a newer version of a section it does know.
	inline constexpr std::uint16_t FirstMustKnowSection = 1000;
	inline constexpr std::uint16_t LastMustKnowSection = 1999;
	constexpr bool IsMustKnowSection(std::uint16_t Type)
	{
		return Type >= FirstMustKnowSection && Type <= LastMustKnowSection;
	}

	// ---- Run info: section 1, one per save ----

	inline constexpr std::uint16_t RunInfoVersion = 1;

	struct FRunInfoSave
	{
		std::string GameRulesRow; // the DT_GameRules row this run plays by, such as "VersionOne"
		std::string SavedByBuild; // the game build that last saved, for bug reports
		std::uint64_t Seed = 0;   // the run's one seed, for what is planned from it again and again, such as the
		                          // hallway's days. 0 until something needs it, and then the save is as it was before.
	};

	FSection WriteRunInfo(const FRunInfoSave& Info);
	bool ReadRunInfo(const FSection& Section, FRunInfoSave& Out, std::string& OutProblem);

	// ---- Clock: section 2, one per save ----

	inline constexpr std::uint16_t ClockVersion = 1;
	inline constexpr std::int64_t MinutesPerDay = 24 * 60; // a unit, not a balance number

	struct FClockSave
	{
		// In-game minutes since midnight at the start of day 1. A new run starts at
		// NewRunClockMinute (from DT_GameRules). Counting from midnight means saved times
		// keep their meaning even if that is retuned.
		std::int64_t GameMinutes = 0;

		std::int64_t Day() const { return 1 + GameMinutes / MinutesPerDay; }          // 1 on the first day
		int HourOfDay() const { return static_cast<int>((GameMinutes / 60) % 24); } // 0 to 23
		int MinuteOfHour() const { return static_cast<int>(GameMinutes % 60); }     // 0 to 59
	};

	FELONIOUSSIM_API FSection WriteClock(const FClockSave& Clock);
	FELONIOUSSIM_API bool ReadClock(const FSection& Section, FClockSave& Out, std::string& OutProblem);

	// ---- Plant: section 10, one per pot ----

	inline constexpr std::uint16_t PlantVersion = 1;

	struct FPlantSave
	{
		bool bHasPlant = false;    // false: an empty pot
		std::string StrainRow;     // DT_PlantStrains row
		std::string RulesRow;      // DT_PlantRules row
		PlantSim::FPlant Plant;    // the plant model's whole state
		PlantSim::FPlantTroubles Troubles; // what is wrong with it (demo version 4). Nothing before that, and then nothing is written

		// The plant's own genes, once strains differ from plant to plant (demo version 4).
		// Before that bHasGenome is false, nothing is saved and the section stays as it was.
		// Genes.Line is the strain row's own numbers, which a save never holds: after loading,
		// call PlantSim::RestoreLine with StrainRow's row (the mother's, for a seed from a cross).
		PlantSim::FPlantGenes Genes;

		// The lamp the plant was last told about, so it isn't left in the dark after a load. The
		// height is also where the lamp itself hangs when the level starts again: it asks the pot
		// (Get Lamp Start Notch), so it needs no section of its own. 0 cm: no lamp was ever hung.
		float LampLightOutput = 0.f;
		float LampBestDistanceCm = 0.f;
		float LampBurnDistanceCm = 0.f;
		float LampHeightAboveSoilCm = 0.f;
		bool bLampOn = false;

		PlantSim::FPlantLine Line; // what the player bred it from, and whose pollen reached it. Nothing for a bought plant, and then nothing is written
	};

	FSection WritePlant(const FPlantSave& Pot);
	bool ReadPlant(const FSection& Section, FPlantSave& Out, std::string& OutProblem);

	// ---- Harvested batch: section 11, one per container ----

	inline constexpr std::uint16_t BatchVersion = 1;

	struct FBatchSave
	{
		bool bHasBatch = false;  // false: an empty container
		std::string RulesRow;    // DT_PlantRules row of the plant it came from
		PlantSim::FBatch Batch;  // the batch model's whole state
		std::string ProductKey{}; // the cross it is of (PlantSim::ProductOf), or the row of a bought strain, or the stash jar's own name. Empty: the run's own product, and then nothing is written. The PC game always says which strain
	};

	FSection WriteBatch(const FBatchSave& Container);
	bool ReadBatch(const FSection& Section, FBatchSave& Out, std::string& OutProblem);

	// ---- The plant and batch models on their own, for any section that holds one ----

	void WritePlantModel(FFieldWriter& Out, const PlantSim::FPlant& Plant);
	bool ReadPlantModel(const FFieldReader& In, PlantSim::FPlant& Out, std::string& OutProblem);
	void WriteGenesModel(FFieldWriter& Out, const PlantSim::FPlantGenes& Genes); // all but Line
	bool ReadGenesModel(const FFieldReader& In, PlantSim::FPlantGenes& Out, std::string& OutProblem);
	void WriteBatchModel(FFieldWriter& Out, const PlantSim::FBatch& Batch);
	bool ReadBatchModel(const FFieldReader& In, PlantSim::FBatch& Out, std::string& OutProblem);

	// ---- Shared by every section's Read and Write ----

	// Checks a section's version and shape before its fields are read. What names the
	// section in the message for the player, such as "clock". False, with OutProblem
	// set, if it was saved by a newer version of the game or is damaged.
	bool OpenSection(const FSection& Section, std::uint16_t CurrentVersion, const char* What, FFieldReader& OutReader, std::string& OutProblem);

	// Turns written fields into a section of the given version.
	FSection FinishSection(std::uint16_t Version, FFieldWriter& Writer);

	// ---- Checks on a whole save ----

	// The newest version of a section type this code can read, or 0 for a type it
	// doesn't know yet (those sections are kept as they are, unless IsMustKnowSection).
	std::uint16_t CurrentVersionOf(std::uint16_t Type);

	// Fails, with a message for the player, if any section was saved by a newer
	// version of the game, or is a "must know" section this game doesn't know.
	// Run it right after loading, before anything reads the save.
	bool CheckVersions(const FSections& Sections, std::string& OutProblem);

	// Whether a save holds a run somebody began: any part of one, and not only the run info, which
	// the game writes at every start to note which build opened the save. The title screen's
	// Continue goes by this, so a save that was only ever opened, or was deleted for a new run
	// that never began, offers nothing to continue.
	bool HoldsRun(const FSections& Sections);
}
