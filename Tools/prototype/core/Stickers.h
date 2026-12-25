// The sticker book (docs/browser/mobile-game.md, step 4): the version-one achievements as jobs, and the
// names you made up, each with its best batch and, for a cross, what it was bred from.
//
// The list of jobs is DT_Achievements and DT_TrackedStats; this file only counts the numbers they
// name. A sticker is stuck in at the end of a day, as docs/design/achievements.md says, so a tick never
// gives away a bag's true weight.
//
// The book lasts from run to run: the stickers, the names and, for the jobs counted over all runs,
// what each run has done. It is in the save (section 60001), and the page keeps a copy of that
// section on its own, so a new run, or an eviction, loses nothing. A count over all runs is the
// runs added up, each at the most it ever reached, so opening a run's older save counts nothing twice.

#pragma once

#include "Json.h"
#include "PlantData.h" // SimTest::FCsvTable

#include "Economy/EconomyModel.h"
#include "Saving/SaveSections.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Proto
{
	inline constexpr std::uint16_t StickersType = 60001; // like the extras, far above the game's own sections
	inline constexpr std::uint16_t StickersVersion = 2; // written only once a name has parents; 1 until then
	inline constexpr std::size_t MaxNamesKept = 100;

	// One sticker: a row of DT_Achievements, with what DT_TrackedStats says about its number.
	struct FJob
	{
		std::string Row;
		std::string Title;
		std::string What;
		std::string Path;
		std::string Stat;
		bool bAtMost = false;
		double Threshold = 0.0;
		bool bAllRuns = false;
		bool bSpoiler = false;
		bool bAdds = false;  // over all runs, the runs are added up (a count or a sum), not the best one taken
		bool bStreak = false;
		bool bShowsProgress = false; // a count going up that gives nothing away
		bool bMoney = false;
	};

	// The demo version's rows that this page counts. A row whose number isn't counted here is left
	// out; Tools/prototype/build/stickers.test.mjs fails until it is.
	std::vector<FJob> LoadJobs(const SimTest::FCsvTable& Achievements, const SimTest::FCsvTable& Stats, int DemoVersion);

	struct FNamedProduct
	{
		std::string Name;
		float BestGrams = 0.f; // the heaviest harvest sold under it; 0 where nobody saw one
		std::string Parents;   // a cross's two parents, mother first. Empty: it wasn't bred
		int Generation = 0;    // the newest generation of the cross there has been
	};

	using FStats = std::map<std::string, double>; // by DT_TrackedStats row

	struct FStickers
	{
		FStats Run;               // this run's counts
		std::uint64_t RunId = 0;  // which run that is: its seed
		// The other runs' counts: the ones that go over all runs, and any that only a later page knows.
		// This run is in it too where the device's copy knows more.
		std::map<std::uint64_t, FStats> Runs;
		std::vector<std::string> Earned; // DT_Achievements rows, in the order they were stuck in
		std::vector<std::string> New;    // the ones stuck in at the last end of a day
		std::vector<FNamedProduct> Names;
		bool bCounts = true; // false in a Sandbox run: nothing is counted or stuck in
		bool bFromOldSave = false; // worked out from a save that had no book. Not saved

		// This run's notes
		bool bThirsty = false;    // the plant in the pot has gone thirsty
		int WeekSold = 0;         // bags sold since the last rent day
		int WeekLost = 0;         // customers lost since then
		bool bRentMissed = false; // the rent that is due is late
		float BestGrams = 0.f;    // no longer used: written back as a save holds it (carried.test.mjs)

		// ---- What happens in the game
		void Planted();
		void Thirsty();
		// Product: the name the player typed for what was cut, or empty.
		void Harvested(float Trim, float Grams, const std::string& Product);
		// Grams: the best harvest of it so far, for a name that comes after the cut.
		void Named(const std::string& Product, float Grams);
		// What a name already in the book was bred from. The book keeps it, as the cross stays with its run.
		void Bred(const std::string& Product, const std::string& Parents, int Generation);
		void Heard(const EconomySim::FEvent& Event, bool bExactBag, bool bRent, EconomySim::FCents Cash, int WeekMinBags);
		void EndOfDay(const std::vector<FJob>& Jobs); // sticks in whatever has been done

		// Puts the device's copy of the book into this one. Nothing earned is ever lost, and nothing
		// is counted twice. A run that has just started also goes on with the copy's latest streak.
		void Keep(const FStickers& Kept, const std::vector<FJob>& Jobs, bool bNewRun);

		// ---- What the page is told
		bool Find(const FJob& Job, double& Out) const; // the job's number; false where nothing is counted
		double Have(const FJob& Job) const;            // the same, or 0
		// Bred: the named crosses of a run that doesn't count, shown beside the book and never put in it.
		std::string BookJson(const std::vector<FJob>& Jobs, const std::vector<FNamedProduct>& Bred) const;

		// ---- The save
		SaveSim::FSection Write() const;
		// False, with OutProblem set, if the section is damaged or from a newer page; Out is left alone.
		static bool Read(const SaveSim::FSection& Section, FStickers& Out, std::string& OutProblem);

		void Count(const char* Stat, double Amount);
		void Highest(const char* Stat, double Value);
		void Lowest(const char* Stat, double Value);
		void Streak(const char* Stat, bool bKept);
		void AddName(FNamedProduct Product); // as the newest, which goes last
	};

	void JobsJson(FJson& Json, const std::vector<FJob>& Jobs); // the "jobs" list of the rules
}
