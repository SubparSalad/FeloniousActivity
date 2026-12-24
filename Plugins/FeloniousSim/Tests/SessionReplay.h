// Plays a session log again, through the same models the game runs on.
//
// The log (Playtest/SessionLog.h) begins with a copy of the save and then has a line
// for every call the game made into a model. Play makes the same calls in the same
// order, so it ends up with the same plant, bags and cash, and it can say what the
// log alone doesn't: how dry the pot was at each watering, how many hours the plant
// spent thirsty, how many waking minutes had nothing in them that needed doing.
//
// It also checks itself. Whatever the replay works out that the log also says (a
// grab's grams, a stage change, a text, a sale) has to agree. If it doesn't, either
// the game forgot to log a call or the data tables have changed since the sitting,
// and FReplay::Differences names the first line where the two part ways.
//
// Used by the week playthrough test, which replays logs written by the simulated
// players, and by Tools/replay-session.sh, which reports on a real playtest.
// Not part of the game.

#pragma once

#include "CraftData.h"
#include "EconomyData.h"
#include "GeneticsData.h"
#include "PlantData.h"

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/GrowLights.h"
#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"
#include "Playtest/SessionLog.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace SessionReplay
{
	using EconomySim::FCents;
	using EconomySim::FMinute;
	using SessionSim::FLine;
	namespace Kind = SessionSim::Kind;

	// How the report reads a sitting. These describe the measuring, not the game.
	inline constexpr float GramsTolerance = 0.01f;      // the game and this tool come from different compilers
	inline constexpr FMinute MinuteTolerance = 2;
	inline constexpr std::int64_t HandsOnMs = 10000;    // this long after doing something, a player still counts as busy with it
	inline constexpr std::int64_t SameVisitMs = 20000;  // two looks at the plant closer together than this are one visit
	inline constexpr std::size_t MostDifferences = 20;

	// ---- The data tables a sitting was played with ----

	struct FTables
	{
		SimTest::FPlantData Plants;
		SimTest::FEconomyData Selling;
		SimTest::FCraftData Crafts;
		CraftSim::FRules CraftRules;
		CraftSim::FStep WeighStep;
		float ScaleStepGrams = 0.f;
		float BaggieSmellCut = 0.f;
		double RealMinutesPerGameDay = 0.0;
		std::string StarterStrain;
		SimTest::FGeneticsData Genetics;
		std::vector<std::string> Problems;
	};

	// GameRulesRow is the preset the sitting played by, such as VersionOne.
	inline FTables LoadTables(const std::string& RepoRoot, const std::string& GameRulesRow)
	{
		FTables Out;
		Out.Plants = SimTest::LoadPlantData(RepoRoot + "/Data/Growing");
		Out.Genetics = SimTest::LoadGeneticsData(RepoRoot + "/Data", Out.Plants);
		Out.Selling = SimTest::LoadEconomyData(RepoRoot + "/Data", GameRulesRow);
		Out.Crafts = SimTest::LoadCraftData(RepoRoot + "/Data");
		for (const std::vector<std::string>* List : { &Out.Plants.Problems, &Out.Genetics.Problems, &Out.Selling.Problems, &Out.Crafts.Problems })
		{
			Out.Problems.insert(Out.Problems.end(), List->begin(), List->end());
		}
		if (!Out.Problems.empty())
		{
			return Out;
		}
		const auto Rule = [&](const char* Column) { return SimTest::FCraftData::Text(Out.Crafts.GameRules, GameRulesRow, Column); };
		Out.StarterStrain = Rule("StarterStrain");
		Out.CraftRules = Out.Crafts.RulesFor(Rule("CraftRules"), Rule("SkillRules"));
		Out.WeighStep = Out.Crafts.Recipe("Bag_Zip").Steps[0];
		Out.ScaleStepGrams = SimTest::FCraftData::Number(Out.Crafts.Equipment, "Scale_Pocket", "EffectAmount");
		Out.BaggieSmellCut = SimTest::FCraftData::Number(Out.Crafts.Equipment, "Baggies_100", "SmellReductionPercent");
		Out.RealMinutesPerGameDay = std::atof(Rule("RealMinutesPerGameDay").c_str());
		return Out;
	}

	// ---- What the report says about a sitting ----

	// Real times count from the log's first line. -1 means it never happened.
	inline constexpr std::int64_t Never = -1;

	struct FPour
	{
		std::int64_t RealMs = 0;
		FMinute Minute = 0;
		float Before = 0.f; // pot water, 0 to 1
		float After = 0.f;
		bool bWasThirsty = false; // the pot had dropped below the comfort band
	};

	struct FHarvest
	{
		std::int64_t RealMs = 0;
		FMinute Minute = 0;
		PlantSim::EStage Stage = PlantSim::EStage::Ripe;
		float Grams = 0.f;
		float CleanShare = 0.f;
	};

	struct FBagMade
	{
		std::int64_t RealMs = 0;
		float Target = 0.f;
		float Shown = 0.f;
		float Grams = 0.f;
		int Grabs = 0;
		std::int64_t TookMs = 0; // from the first grab to the seal
	};

	struct FSale
	{
		std::int64_t RealMs = 0;
		FMinute Minute = 0;
		std::string Customer;
		float Grams = 0.f;
		FCents Cents = 0;
		std::string How;    // asking, middle, held or theirs
		std::string Remark; // light, heavy or nothing
		bool bOwnHarvest = false; // grown in this sitting
	};

	struct FNudge
	{
		std::int64_t RealMs = 0;
		FMinute Minute = 0;
		std::string Name;
	};

	struct FDayFacts
	{
		std::int64_t AwakeMs = 0;
		std::int64_t HandsOnMs = 0;  // doing something, or just after
		std::int64_t NeededMs = 0;   // something needed doing: a thirsty or ripe plant, a text, an order to bag, a knock
		std::int64_t WaitingMs = 0;  // nothing to do but wait for a knock that's coming today
		std::int64_t QuietMs = 0;    // nothing at all needed doing
		std::int64_t LongestQuietMs = 0;
		int PlantVisits = 0;
		bool bVisitedUnprompted = false; // the day's first look at the plant came before any nudge that day, or in the summary the night before
		int Texts = 0;
		int Accepted = 0;
		int Sales = 0;
		bool bEnded = false;
		FCents CashAtEnd = 0;
	};

	struct FFacts
	{
		std::string Build;
		std::string Tester;
		FMinute FirstMinute = 0;
		FMinute LastMinute = 0;
		std::int64_t LastMs = 0;

		std::int64_t ClosetOpenedMs = Never;
		std::int64_t FirstSeedMs = Never;
		std::int64_t SecondSeedMs = Never;
		std::int64_t FirstWaterMs = Never;
		std::int64_t SproutSeenMs = Never;
		std::int64_t LampMovedMs = Never; // the first time after planting
		std::int64_t FirstSleepMs = Never;
		std::int64_t FirstTextMs = Never;
		std::int64_t FirstBagMs = Never;
		std::int64_t FirstSaleMs = Never;
		std::int64_t FirstOwnSaleMs = Never; // the first bag of something grown in this sitting, not from the stash jar
		std::int64_t RipeMs = Never;
		FMinute LampMovedMinute = Never;
		FMinute FirstSaleMinute = Never;

		int SeedsPlanted = 0;
		int PlantsDied = 0;
		int LampMoves = 0;
		int GrowingHours = 0;  // in-game hours with a living plant in a pot
		int ThirstyHours = 0;  // ...below the water comfort band
		int SoggyHours = 0;    // ...roots above it
		int BurntHours = 0;    // ...with the lamp too close
		double LampGapSum = 0.0; // cm from lamp to plant, summed over the growing hours

		std::vector<FPour> Pours;
		std::vector<FHarvest> Harvests;
		std::vector<FBagMade> Bags;
		std::vector<FSale> Sales;
		std::vector<FNudge> Nudges;
		std::vector<std::int64_t> PlantVisitsMs;
		std::map<int, FDayFacts> Days;

		int Refused = 0;       // bags too light to take
		int Lost = 0;          // customers who walked over the price
		int GaveUp = 0;        // customers who left a door nobody answered
		int SentAway = 0;      // customers the door opened to who left with nothing, sent home or left standing there
		int TextsExpired = 0;
		int HeldPrice = 0;
		int MetInMiddle = 0;
		int LetThemHaveIt = 0; // answered with their price
		FCents StartPrice = 0; // per gram
		FCents HighestPrice = 0;

		bool RentPaid = false;
		bool Evicted = false;
		FCents CashAfterRent = 0;
	};

	// ---- The replay ----

	struct FSealedBag
	{
		int Number = 0; // as the log counts them
		CraftSim::FBag Bag;
		bool bSold = false;
		bool bOwnHarvest = false; // from a plant cut in this sitting
		std::string ProductKey = SaveSim::FirstProductSaveKey; // what it is of, as the save has it
	};

	struct FReplay
	{
		bool bPlayed = false;
		bool bSelling = false; // the game had its jar, texts and rent; builds from before week 14 have only the plant
		std::vector<std::string> Problems;    // why it couldn't be played, or lines it had to skip
		std::vector<std::string> Differences; // where the log and the replay disagree, first ones first
		int DifferenceCount = 0;
		int LinesPlayed = 0;
		FFacts Facts;

		// Where everything ended up.
		std::map<std::string, SaveSim::FPlantSave> Pots;
		std::map<std::string, SaveSim::FBatchSave> Trays;
		std::map<std::string, SaveSim::FScaleSave> Scales;
		std::vector<FSealedBag> Bags;
		EconomySim::FEconomy Economy;
		SaveSim::FSuppliesSave Supplies;
	};

	// ---- Watching it happen ----

	// What in the room is asking for the player.
	enum class ENeed
	{
		EmptyPot,     // and a seed left to plant in it
		DeadPlant,    // to clear away
		RipePlant,    // to cut
		DryPot,
		LampTooClose,
		Door,         // somebody is standing at it
		Text,         // an order nobody has said yes or no to
		Bag           // an order they said yes to, and no sealed bag for it yet
	};

	struct FNeed
	{
		ENeed What = ENeed::EmptyPot;
		std::string Pot;        // for the first five
		std::int64_t Order = 0; // for the last three
	};

	// Where waking time went, the way FDayFacts adds it up.
	enum class EWaking
	{
		HandsOn,
		Needed,
		Waiting,
		Quiet
	};

	// Sees a sitting go by while Play plays it, for a report that walks through it (Tools/playtest/Walk.h).
	class FWatcher
	{
	public:
		virtual ~FWatcher() = default;
		// A line was just played, and this is how everything stands after it. The first call is the
		// log's first line, with everything as the sitting found it.
		virtual void Played(const FLine& Line, const FReplay& SoFar) = 0;
		// Waking time went by with nothing in the room changing: BusyMs of it still busy with
		// the last thing they did, and then Rest until EndMs. Needs is what was asking for them all along.
		virtual void Passed(std::int64_t StartMs, std::int64_t EndMs, std::int64_t BusyMs, EWaking Rest, const std::vector<FNeed>& Needs) = 0;
	};

	inline std::string ClockText(FMinute Minute)
	{
		char Buffer[48];
		std::snprintf(Buffer, sizeof(Buffer), "day %d %02d:%02d", EconomySim::DayOf(Minute), EconomySim::HourOf(Minute),
			static_cast<int>(Minute % EconomySim::MinutesPerHour));
		return Buffer;
	}

	class FPlayer
	{
	public:
		FPlayer(const SessionSim::FLog& InLog, const FTables& InTables, FWatcher* InWatcher = nullptr) : Log(InLog), T(InTables), Watcher(InWatcher) {}

		FReplay Play()
		{
			R.Problems = Log.Problems;
			if (!Log.bReadable || !T.Problems.empty() || !ReadStart())
			{
				R.Problems.insert(R.Problems.end(), T.Problems.begin(), T.Problems.end());
				return std::move(R);
			}
			R.bPlayed = true;
			FMinute Last = R.Facts.FirstMinute;
			for (At = 0; At < Log.Lines.size(); ++At)
			{
				const FLine& Line = Log.Lines[At];
				if (At > 0)
				{
					PassTime(Log.Lines[At - 1], Line);
				}
				Last = std::max(Last, Line.GameMinute);
				if (!Line.Is(Kind::Started) && !Line.Is(Kind::State))
				{
					PlayLine(Line);
				}
				if (Watcher != nullptr && !Line.Is(Kind::State))
				{
					Watcher->Played(Line, R);
				}
				R.Facts.LastMs = std::max(R.Facts.LastMs, Line.RealMs);
			}
			R.Facts.LastMinute = Last;
			At = Log.Lines.size() - 1;
			AdvanceSelling(Last);
			ReportLeftovers(Last);
			return std::move(R);
		}

	private:
		const SessionSim::FLog& Log;
		const FTables& T;
		FWatcher* Watcher = nullptr;
		FReplay R;
		std::size_t At = 0;

		// What the replay worked out and the log hasn't said yet, oldest first.
		std::deque<FLine> SellingToCome;
		std::deque<FLine> StagesToCome;

		// For the facts: read from the log's own lines, so they hold even if the replay parts ways.
		struct FOpenOrder
		{
			FMinute Visit = 0;
			bool bAccepted = false;
			bool bAtDoor = false;
			bool bSawYou = false; // the door has opened to them
		};
		std::map<std::int64_t, FOpenOrder> Orders;
		bool bAsleep = false;
		std::int64_t LastDoneMs = -HandsOnMs;
		std::int64_t QuietRun = 0;
		std::int64_t LastLookMs = -SameVisitMs - 1;
		std::map<std::string, std::int64_t> FirstGrabMs;
		std::map<std::string, int> Grabs;
		std::map<std::string, bool> CutHere; // trays filled by a harvest in this sitting
		std::map<int, bool> NudgedOnDay;
		bool bToldAsleep = false; // the day summary said something about the plant tonight

		const EconomySim::FSetup& Setup() const { return T.Selling.Setup; }

		// ---- Where the two disagree

		void Differ(const std::string& Text)
		{
			++R.DifferenceCount;
			if (R.Differences.size() < MostDifferences)
			{
				const std::string Where = "line " + std::to_string(Log.LineNumbers[At]) + " (" + ClockText(Log.Lines[At].GameMinute) + "): ";
				R.Differences.push_back(Where + Text);
			}
		}

		// A line without its times and its new line, for messages.
		static std::string Words(const FLine& Line)
		{
			const std::string Text = SessionSim::Format(Line);
			std::size_t Start = 0;
			for (int Skip = 0; Skip < 3; ++Skip)
			{
				Start = Text.find(' ', Start) + 1;
			}
			return Text.substr(Start, Text.size() - Start - 1);
		}

		// The same thing, give or take a hair of weight. A detail only one of them has is let
		// through, so the game can start logging more without breaking this.
		static bool Agree(const FLine& Logged, const FLine& Replayed)
		{
			if (Logged.Kind != Replayed.Kind)
			{
				return false;
			}
			for (const auto& [Key, Value] : Replayed.Details)
			{
				std::string Other;
				if (!Logged.GetText(Key.c_str(), Other) || Other == Value)
				{
					continue;
				}
				float A = 0.f, B = 0.f;
				if (Key != "grams" || !SessionSim::TextToReal(Value, A) || !SessionSim::TextToReal(Other, B) || std::fabs(A - B) > GramsTolerance)
				{
					return false;
				}
			}
			return true;
		}

		void Check(const FLine& Logged, std::deque<FLine>& ToCome)
		{
			for (std::size_t Index = 0; Index < ToCome.size(); ++Index)
			{
				if (Agree(Logged, ToCome[Index]))
				{
					for (; Index > 0; --Index)
					{
						Differ("the replay has " + Words(ToCome.front()) + " before this, and the log doesn't");
						ToCome.pop_front();
					}
					ToCome.pop_front();
					return;
				}
			}
			if (!ToCome.empty() && ToCome.front().Kind == Logged.Kind)
			{
				Differ("the log has " + Words(Logged) + ", the replay has " + Words(ToCome.front()));
				ToCome.pop_front();
				return;
			}
			Differ("the log has " + Words(Logged) + ", and the replay doesn't");
		}

		void ReportLeftovers(FMinute Last)
		{
			for (const std::deque<FLine>* ToCome : { &SellingToCome, &StagesToCome })
			{
				for (const FLine& Line : *ToCome)
				{
					// What was due right at the end may not have been written yet when the game closed.
					if (Line.GameMinute < Last - MinuteTolerance)
					{
						Differ("the log ends without " + Words(Line) + ", which the replay has at " + ClockText(Line.GameMinute));
					}
				}
			}
		}

		// ---- The start

		bool ReadStart()
		{
			SaveSim::FSections Start;
			for (const FLine& Line : Log.Lines)
			{
				SaveSim::FSectionId Id;
				SaveSim::FSection Section;
				if (Line.Is(Kind::State) && SessionSim::ReadState(Line, Id, Section))
				{
					Start[Id] = Section;
				}
			}
			const FLine& First = Log.Lines.front();
			First.GetText("build", R.Facts.Build);
			First.GetText("tester", R.Facts.Tester);
			R.Facts.FirstMinute = First.GameMinute;

			std::string Why;
			if (Start.empty())
			{
				R.Problems.push_back("the log doesn't begin with a copy of the save, so there is nothing to replay from");
				return false;
			}
			if (!SaveSim::CheckVersions(Start, Why))
			{
				R.Problems.push_back(Why);
				return false;
			}
			const auto Find = [&Start](std::uint16_t Type) -> const SaveSim::FSection*
			{
				const auto Found = Start.find({ Type, "" });
				return Found == Start.end() ? nullptr : &Found->second;
			};
			EconomySim::FEvents Ignored;
			std::vector<std::string> Notes;
			R.Economy = EconomySim::NewEconomy(Setup(), First.GameMinute, 0, Ignored);
			// Until build week 14 there is no jar, no phone and no rent, and the plant plays alone.
			R.bSelling = Find(SaveSim::Section::Money) || Find(SaveSim::Section::Orders) || Find(SaveSim::Section::Bills) || Find(SaveSim::Section::Regulars);
			if (R.bSelling && !SaveSim::ReadEconomy(Find(SaveSim::Section::Money), Find(SaveSim::Section::Orders), Find(SaveSim::Section::Bills),
					Find(SaveSim::Section::Regulars), Setup(), R.Economy, Notes, Why))
			{
				R.Problems.push_back("the log's start doesn't hold the cash jar, the orders and the rent, so there is nothing to replay from: " + Why);
				return false;
			}
			R.Problems.insert(R.Problems.end(), Notes.begin(), Notes.end());
			// The replay runs the jar up to every line, so the two clocks have to belong together.
			if (R.bSelling && std::abs(R.Economy.Minute - First.GameMinute) > SessionSim::MostGameMinutes)
			{
				R.Problems.push_back("the clock in the log's first line is years away from the clock of the cash jar it starts with, so one of them is damaged");
				return false;
			}
			const SaveSim::FSection* Supplies = Find(SaveSim::Section::Supplies);
			if (Supplies && !SaveSim::ReadSupplies(*Supplies, R.Supplies, Why))
			{
				R.Problems.push_back(Why);
				return false;
			}
			for (const auto& [Id, Section] : Start)
			{
				bool bRead = true;
				if (Id.Type == SaveSim::Section::Plant)
				{
					SaveSim::FPlantSave& Pot = R.Pots[Id.Key];
					bRead = SaveSim::ReadPlant(Section, Pot, Why);
					PlantSim::RestoreLine(Pot.Genes, T.Genetics.Line(Pot.StrainRow));
				}
				else if (Id.Type == SaveSim::Section::Batch)
				{
					bRead = SaveSim::ReadBatch(Section, R.Trays[Id.Key], Why);
				}
				else if (Id.Type == SaveSim::Section::Scale)
				{
					bRead = SaveSim::ReadScale(Section, R.Scales[Id.Key], Why);
				}
				else if (Id.Type == SaveSim::Section::Bags)
				{
					SaveSim::FBagsSave Shelf;
					bRead = SaveSim::ReadBags(Section, Shelf, Why);
					for (const SaveSim::FBagSave& Bag : Shelf.Bags)
					{
						R.Bags.push_back({ static_cast<int>(R.Bags.size()) + 1, Bag.Bag, false, false, Bag.ProductKey });
					}
				}
				if (!bRead)
				{
					R.Problems.push_back(Why);
					return false;
				}
			}
			for (const EconomySim::FOrder& Order : R.Economy.Orders)
			{
				const bool bHaggling = Order.Status == EconomySim::EOrderStatus::Haggling;
				if (Order.Status != EconomySim::EOrderStatus::Planned)
				{
					// Nobody haggles through a shut door, though saves from before bDoorAnswered was kept don't say so.
					Orders[Order.Id] = { Order.VisitMinute, Order.Status != EconomySim::EOrderStatus::Texted && Order.Status != EconomySim::EOrderStatus::Offered,
						Order.Status == EconomySim::EOrderStatus::AtDoor || bHaggling, Order.bDoorAnswered || bHaggling };
				}
				// Saved in the middle of a haggle: the bag they were shown is still on the shelf, and only its order knows it.
				if (bHaggling)
				{
					const auto Shown = std::find_if(R.Bags.begin(), R.Bags.end(), [&Order](const FSealedBag& Sealed)
					{
						const EconomySim::FBag Bag = EconomySim::BagForSale(Sealed.Bag);
						return Bag.Grams == Order.Bag.Grams && Bag.Grade == Order.Bag.Grade;
					});
					if (Shown != R.Bags.end())
					{
						OfferedBag[Order.Id] = static_cast<std::size_t>(Shown - R.Bags.begin());
					}
				}
			}
			R.Facts.StartPrice = Setup().Rules.StartingPricePerGram;
			R.Facts.HighestPrice = R.Economy.PricePerGram;
			return true;
		}

		// ---- The models

		const PlantSim::FRules* PlantRules(const std::string& Row) const
		{
			const auto Found = T.Plants.Rules.find(Row);
			return Found == T.Plants.Rules.end() ? nullptr : &Found->second;
		}

		const PlantSim::FStrain* Strain(const std::string& Row) const
		{
			return T.Plants.Strains.count(Row) == 1 ? &T.Plants.Strain(Row) : nullptr;
		}

		void AdvanceSelling(FMinute Minute)
		{
			if (!R.bSelling)
			{
				return;
			}
			EconomySim::FEvents Events;
			EconomySim::AdvanceTo(R.Economy, Setup(), Minute, Events);
			Expect(Events);
		}

		void Expect(const EconomySim::FEvents& Events)
		{
			for (const EconomySim::FEvent& Event : Events)
			{
				SellingToCome.push_back(SessionSim::Happened(Event, Setup()));
				// A sale can come with no answer in the log: saying nothing holds your price, and they may pay it.
				const auto Bag = OfferedBag.find(Event.OrderId);
				if (Event.Type == EconomySim::EEventType::SaleCompleted && Bag != OfferedBag.end())
				{
					R.Bags[Bag->second].bSold = true;
				}
			}
		}

		// As the game saves a pot with nothing in it: with the starter's strain.
		void Empty(SaveSim::FPlantSave& Pot)
		{
			Pot.bHasPlant = false;
			Pot.Plant = PlantSim::FPlant();
			Pot.Genes = PlantSim::FPlantGenes();
			Pot.StrainRow = T.StarterStrain;
		}

		// A pot with a plant whose rows are still in the tables, or null with the reason said.
		SaveSim::FPlantSave* GrowingPot(const FLine& Line)
		{
			std::string Key;
			Line.GetText("pot", Key);
			const auto Found = R.Pots.find(Key);
			if (Found == R.Pots.end() || !Found->second.bHasPlant)
			{
				Differ("the log has " + Words(Line) + ", but there is no plant in that pot");
				return nullptr;
			}
			if (PlantRules(Found->second.RulesRow) == nullptr || Strain(Found->second.StrainRow) == nullptr)
			{
				Differ("the tables have no row for the plant in that pot (" + Found->second.StrainRow + ", " + Found->second.RulesRow + ")");
				return nullptr;
			}
			return &Found->second;
		}

		// The strain as this one plant has it: its own genes, or its strain's row.
		PlantSim::FStrain Grown(const SaveSim::FPlantSave& Pot) const
		{
			const PlantSim::FStrain* Row = Strain(Pot.StrainRow);
			return Pot.Genes.bHasGenome ? PlantSim::Express(Pot.Genes, T.Genetics.RulesRow(Pot.RulesRow)) : Row != nullptr ? *Row : PlantSim::FStrain();
		}

		float PlantTop(const SaveSim::FPlantSave& Pot) const
		{
			const PlantSim::FRules* Rules = PlantRules(Pot.RulesRow);
			return Rules && Strain(Pot.StrainRow) ? PlantSim::HeightCm(Pot.Plant, Grown(Pot), *Rules) : 0.f;
		}

		float LampGap(const SaveSim::FPlantSave& Pot) const
		{
			const PlantSim::FRules* Rules = PlantRules(Pot.RulesRow);
			return Rules && Strain(Pot.StrainRow) ? Pot.LampHeightAboveSoilCm - PlantTop(Pot) : 0.f;
		}

		// The light of an hours line. One that says where the pot and the lamps are (SessionSim::PlacedHours) is
		// lit from there; any other has one lamp right above the pot.
		PlantSim::FLight LightFrom(const FLine& Line, const SaveSim::FPlantSave& Pot, bool bTimerHasItOn) const
		{
			float Side = 0.f;
			float Spread = 100.f;
			float Hung = 0.f;
			float High = 0.f;
			if (!Line.GetReal("side", Side) || !Line.GetReal("spread", Spread) || !Line.GetReal("hung", Hung) || !Line.GetReal("high", High))
			{
				return LightOn(Pot, bTimerHasItOn);
			}
			const PlantSim::FLamp Lamp{ Pot.LampLightOutput, Pot.LampBestDistanceCm, Pot.LampBurnDistanceCm };
			std::vector<PlantSim::FHungLamp> Lamps = { { Lamp, Hung, High, Spread } };
			float Hung2 = 0.f;
			float High2 = 0.f;
			if (Line.GetReal("hung2", Hung2) && Line.GetReal("high2", High2))
			{
				Lamps.push_back({ Lamp, Hung2, High2, Spread });
			}
			return PlantSim::LightAtPlace(Lamps, Pot.bLampOn && bTimerHasItOn, Side, PlantTop(Pot));
		}

		PlantSim::FLight LightOn(const SaveSim::FPlantSave& Pot, bool bTimerHasItOn = true) const
		{
			return PlantSim::LightAtCanopy({ Pot.LampLightOutput, Pot.LampBestDistanceCm, Pot.LampBurnDistanceCm }, Pot.bLampOn && bTimerHasItOn, LampGap(Pot));
		}

		void PlayLine(const FLine& Line)
		{
			++R.LinesPlayed;
			if (Line.Player > 0 && !Line.Is(Kind::PlantChecked) && !Line.Is(Kind::SleepStarted) && !Line.Is(Kind::Woke))
			{
				LastDoneMs = Line.RealMs;
				QuietRun = 0;
			}
			if (PlayGrowing(Line) || PlayCrafting(Line) || PlaySelling(Line))
			{
				return;
			}
			FFacts& Facts = R.Facts;
			if (Line.Is(Kind::SleepStarted))
			{
				bAsleep = true;
				Facts.FirstSleepMs = Facts.FirstSleepMs == Never ? Line.RealMs : Facts.FirstSleepMs;
			}
			else if (Line.Is(Kind::Woke))
			{
				bAsleep = false;
				QuietRun = 0;
				// A plant line in the summary is what sends them the next morning.
				if (bToldAsleep)
				{
					NudgedOnDay[EconomySim::DayOf(Line.GameMinute)] = true;
					bToldAsleep = false;
				}
			}
			else if (Line.Is(Kind::ClosetOpened))
			{
				Facts.ClosetOpenedMs = Facts.ClosetOpenedMs == Never ? Line.RealMs : Facts.ClosetOpenedMs;
			}
			else if (Line.Is(Kind::Nudged))
			{
				FNudge Nudge{ Line.RealMs, Line.GameMinute, "" };
				Line.GetText("nudge", Nudge.Name);
				Facts.Nudges.push_back(Nudge);
				NudgedOnDay[EconomySim::DayOf(Line.GameMinute)] = true;
				bToldAsleep = bToldAsleep || bAsleep;
			}
			// Anything else is something this replay doesn't know: kept in the log, no part of the models.
		}

		void LookedAtPlant(const FLine& Line)
		{
			if (Line.RealMs - LastLookMs > SameVisitMs)
			{
				R.Facts.PlantVisitsMs.push_back(Line.RealMs);
				const int Day = EconomySim::DayOf(Line.GameMinute);
				FDayFacts& Today = R.Facts.Days[Day];
				Today.bVisitedUnprompted = Today.bVisitedUnprompted || (Today.PlantVisits == 0 && !NudgedOnDay[Day]);
				Today.PlantVisits += 1;
			}
			LastLookMs = Line.RealMs;
		}

		bool PlayGrowing(const FLine& Line)
		{
			FFacts& Facts = R.Facts;
			std::string Key;
			Line.GetText("pot", Key);
			if (Line.Is(Kind::SeedPlanted))
			{
				SaveSim::FPlantSave& Pot = R.Pots[Key];
				Line.GetText("strain", Pot.StrainRow);
				Line.GetText("rules", Pot.RulesRow);
				const PlantSim::FRules* Rules = PlantRules(Pot.RulesRow);
				if (Rules == nullptr || Strain(Pot.StrainRow) == nullptr)
				{
					Differ("the tables have no row for " + Pot.StrainRow + " or " + Pot.RulesRow);
					Pot.bHasPlant = false;
					return true;
				}
				Pot.Plant = PlantSim::NewPlant(*Rules);
				Line.GetReal("ripen", Pot.Plant.RipenShift);
				Pot.Genes = PlantSim::NightGenes(T.Genetics.Line(Pot.StrainRow), T.Genetics.RulesRow(Pot.RulesRow), static_cast<std::uint64_t>(Line.GameMinute));
				Pot.bHasPlant = true;
				const auto Seeds = R.Supplies.Seeds.find(Pot.StrainRow);
				if (Seeds != R.Supplies.Seeds.end())
				{
					Seeds->second -= 1;
				}
				Facts.SeedsPlanted += 1;
				Facts.FirstSeedMs = Facts.FirstSeedMs == Never ? Line.RealMs : Facts.FirstSeedMs;
				Facts.SecondSeedMs = Facts.SeedsPlanted == 2 ? Line.RealMs : Facts.SecondSeedMs;
				return true;
			}
			if (Line.Is(Kind::PotCleared))
			{
				if (SaveSim::FPlantSave* Pot = GrowingPot(Line))
				{
					Facts.PlantsDied += Pot->Plant.Stage == PlantSim::EStage::Dead ? 1 : 0;
					Empty(*Pot);
				}
				return true;
			}
			if (Line.Is(Kind::MaleFlowersPicked))
			{
				SaveSim::FPlantSave* Pot = GrowingPot(Line);
				if (Pot != nullptr && !PlantSim::PickMaleFlowers(Pot->Plant))
				{
					Differ("the log has " + Words(Line) + ", and the replay's plant has none");
				}
				return true;
			}
			if (Line.Is(Kind::Watered))
			{
				float Amount = 0.f;
				SaveSim::FPlantSave* Pot = GrowingPot(Line);
				if (Pot != nullptr && Line.GetReal("amount", Amount))
				{
					FPour Pour{ Line.RealMs, Line.GameMinute, Pot->Plant.Water, 0.f, false };
					const PlantSim::FRules& Rules = *PlantRules(Pot->RulesRow);
					Pour.bWasThirsty = Pour.Before < Rules.WaterComfortMin;
					float Capfuls = 0.f;
					if (Line.GetReal("capfuls", Capfuls))
					{
						PlantSim::FeedCapfuls(Pot->Plant, Rules, Capfuls);
					}
					PlantSim::Water(Pot->Plant, Rules, Amount);
					Pour.After = Pot->Plant.Water;
					Facts.Pours.push_back(Pour);
					Facts.FirstWaterMs = Facts.FirstWaterMs == Never ? Line.RealMs : Facts.FirstWaterMs;
					LookedAtPlant(Line);
				}
				return true;
			}
			if (Line.Is(Kind::LampSet))
			{
				SaveSim::FPlantSave& Pot = R.Pots[Key];
				const float Before = Pot.LampHeightAboveSoilCm;
				if (!Line.GetReal("height", Pot.LampHeightAboveSoilCm) || !Line.GetFlag("on", Pot.bLampOn) || !Line.GetReal("light", Pot.LampLightOutput)
					|| !Line.GetReal("best", Pot.LampBestDistanceCm) || !Line.GetReal("burn", Pot.LampBurnDistanceCm))
				{
					Differ("the lamp's numbers can't be read from " + Words(Line));
				}
				// The game also sets the lamp by itself, when it loads or the seed goes in.
				if (Line.Player > 0 && Pot.bHasPlant && Pot.Plant.AgeHours > 0.f && std::fabs(Before - Pot.LampHeightAboveSoilCm) > 0.5f)
				{
					Facts.LampMoves += 1;
					Facts.LampMovedMinute = Facts.LampMovedMs == Never ? Line.GameMinute : Facts.LampMovedMinute;
					Facts.LampMovedMs = Facts.LampMovedMs == Never ? Line.RealMs : Facts.LampMovedMs;
				}
				return true;
			}
			if (Line.Is(Kind::PlantHours))
			{
				std::int64_t Hours = 0;
				SaveSim::FPlantSave* Pot = GrowingPot(Line);
				if (Pot == nullptr || !Line.GetWhole("hours", Hours) || Hours < 1 || Hours > 24 * 60)
				{
					return true;
				}
				const PlantSim::FRules& Rules = *PlantRules(Pot->RulesRow);
				bool bLampOn = true;
				PlantSim::FSurroundings Around;
				Line.GetFlag("lamp", bLampOn);
				Line.GetFlag("lit", Around.bRoomLight);
				for (std::int64_t Hour = 0; Hour < Hours; ++Hour)
				{
					const PlantSim::FLight Light = LightFrom(Line, *Pot, bLampOn);
					const std::uint32_t Happened = Pot->Genes.bHasGenome
						? PlantSim::AdvancePlantHour(Pot->Plant, Pot->Genes, T.Genetics.RulesRow(Pot->RulesRow), Rules, Light, Around)
						: PlantSim::AdvanceGameHour(Pot->Plant, *Strain(Pot->StrainRow), Rules, Light, Around);
					if (Pot->Plant.Stage != PlantSim::EStage::Dead)
					{
						Facts.GrowingHours += 1;
						Facts.ThirstyHours += Pot->Plant.Water < Rules.WaterComfortMin ? 1 : 0;
						Facts.SoggyHours += Pot->Plant.RootWetness > Rules.WaterComfortMax ? 1 : 0;
						Facts.BurntHours += Light.Burn > 0.f ? 1 : 0;
						Facts.LampGapSum += static_cast<double>(LampGap(*Pot));
					}
					if ((Happened & PlantSim::Event::StageChanged) != 0)
					{
						FLine Stage = SessionSim::StageChanged(Key, Pot->Plant.Stage);
						Stage.GameMinute = Line.GameMinute;
						StagesToCome.push_back(Stage);
						Facts.RipeMs = Facts.RipeMs == Never && Pot->Plant.Stage == PlantSim::EStage::Ripe ? Line.RealMs : Facts.RipeMs;
					}
				}
				return true;
			}
			if (Line.Is(Kind::Harvested))
			{
				SaveSim::FPlantSave* Pot = GrowingPot(Line);
				std::string TrayKey;
				float Trim = 0.f, Grams = 0.f;
				if (Pot == nullptr || !Line.GetText("tray", TrayKey) || !Line.GetReal("trim", Trim))
				{
					return true;
				}
				FHarvest Cut{ Line.RealMs, Line.GameMinute, Pot->Plant.Stage, 0.f, 0.f };
				Line.GetReal("clean", Cut.CleanShare);
				Line.GetReal("grams", Cut.Grams);
				SaveSim::FBatchSave Tray;
				Tray.RulesRow = Pot->RulesRow;
				if (Pot->StrainRow != T.StarterStrain)
				{
					Tray.ProductKey = Pot->StrainRow; // another bought strain is a product of its own
				}
				Tray.bHasBatch = PlantSim::Harvest(Pot->Plant, Grown(*Pot), *PlantRules(Pot->RulesRow), Trim, Tray.Batch);
				Grams = Tray.bHasBatch ? PlantSim::WeightGrams(Tray.Batch) : 0.f;
				if (std::fabs(Grams - Cut.Grams) > GramsTolerance)
				{
					Differ("the log has " + Words(Line) + ", the replay cut " + SessionSim::RealToText(Grams) + " g");
				}
				R.Trays[TrayKey] = Tray;
				CutHere[TrayKey] = true;
				Empty(*Pot);
				Facts.Harvests.push_back(Cut);
				LookedAtPlant(Line);
				return true;
			}
			if (Line.Is(Kind::StageChanged))
			{
				Check(Line, StagesToCome);
				return true;
			}
			if (Line.Is(Kind::PlantChecked))
			{
				const auto Pot = R.Pots.find(Key);
				LookedAtPlant(Line);
				if (Facts.SproutSeenMs == Never && Pot != R.Pots.end() && Pot->second.bHasPlant && Pot->second.Plant.Stage != PlantSim::EStage::Seed)
				{
					Facts.SproutSeenMs = Line.RealMs;
				}
				return true;
			}
			return false;
		}

		bool PlayCrafting(const FLine& Line)
		{
			FFacts& Facts = R.Facts;
			std::string TrayKey, ScaleKey;
			Line.GetText("tray", TrayKey);
			Line.GetText("scale", ScaleKey);
			if (Line.Is(Kind::TrayHours))
			{
				std::int64_t Hours = 0;
				float Drying = 1.f;
				const auto Tray = R.Trays.find(TrayKey);
				if (Tray == R.Trays.end() || PlantRules(Tray->second.RulesRow) == nullptr)
				{
					Differ("the log has " + Words(Line) + ", and the replay has no such tray of buds");
					return true;
				}
				Line.GetReal("drying", Drying);
				Line.GetWhole("hours", Hours);
				for (std::int64_t Hour = 0; Hour < std::min<std::int64_t>(Hours, 24 * 60); ++Hour)
				{
					PlantSim::AdvanceBatchGameHour(Tray->second.Batch, *PlantRules(Tray->second.RulesRow), Drying);
				}
				return true;
			}
			if (Line.Is(Kind::BranchGiven))
			{
				std::string StrainRow;
				SaveSim::FBatchSave Tray;
				float Grams = 0.f, Quality = 0.f;
				Line.GetText("strain", StrainRow);
				Line.GetText("rules", Tray.RulesRow);
				Line.GetReal("grams", Grams);
				Line.GetReal("quality", Quality);
				Tray.bHasBatch = PlantRules(Tray.RulesRow) != nullptr && Strain(StrainRow) != nullptr
					&& PlantSim::GiftBranch(*Strain(StrainRow), *PlantRules(Tray.RulesRow), Grams, Quality, Tray.Batch);
				if (!Tray.bHasBatch)
				{
					Differ("the log has " + Words(Line) + ", which gives the replay no branch");
					return true;
				}
				R.Trays[TrayKey] = Tray;
				return true;
			}
			if (Line.Is(Kind::TrayHung) || Line.Is(Kind::TrayJarred) || Line.Is(Kind::JarLid))
			{
				const auto Tray = R.Trays.find(TrayKey);
				if (Tray == R.Trays.end() || PlantRules(Tray->second.RulesRow) == nullptr)
				{
					Differ("the log has " + Words(Line) + ", and the replay has no such tray of buds");
					return true;
				}
				const PlantSim::FRules& Rules = *PlantRules(Tray->second.RulesRow);
				PlantSim::FBatch& Batch = Tray->second.Batch;
				bool bRail = false, bOff = false;
				float Touching = 0.f;
				Line.GetFlag("rail", bRail);
				Line.GetFlag("off", bOff);
				Line.GetReal("touching", Touching);
				if (Line.Is(Kind::TrayJarred))
				{
					PlantSim::MoveToJar(Batch, Rules);
				}
				else if (Line.Is(Kind::TrayHung) ? !PlantSim::HangBatch(Batch, Rules, bRail, Touching) : !PlantSim::SetLid(Batch, Rules, bOff))
				{
					Differ("the log has " + Words(Line) + ", which these buds can't do in the replay");
				}
				return true;
			}
			const bool bAdded = Line.Is(Kind::GrabAdded);
			const bool bSeal = Line.Is(Kind::BagSealed);
			if (!bAdded && !bSeal && !Line.Is(Kind::GrabTaken))
			{
				return false;
			}
			const auto Tray = R.Trays.find(TrayKey);
			const auto Scale = R.Scales.find(ScaleKey);
			if (Tray == R.Trays.end() || Scale == R.Scales.end() || PlantRules(Tray->second.RulesRow) == nullptr)
			{
				Differ("the log has " + Words(Line) + ", and the replay has no such scale or tray of buds");
				return true;
			}
			float Logged = 0.f;
			Line.GetReal("grams", Logged);
			if (!bSeal)
			{
				std::string Name;
				CraftSim::EGrab Grab = CraftSim::EGrab::Pinch;
				Line.GetText("grab", Name);
				if (!SessionSim::FindGrab(Name, Grab))
				{
					Differ("'" + Name + "' isn't a size of grab");
					return true;
				}
				if (Grabs[ScaleKey]++ == 0)
				{
					FirstGrabMs[ScaleKey] = Line.RealMs;
				}
				SaveSim::FScaleSave& S = Scale->second;
				const float Moved = bAdded ? CraftSim::AddToPan(S.Pan, Tray->second.Batch, T.CraftRules, Grab, S.Random)
					: CraftSim::TakeFromPan(S.Pan, Tray->second.Batch, T.CraftRules, Grab, S.Random);
				if (std::fabs(Moved - Logged) > GramsTolerance)
				{
					Differ("the log has " + Words(Line) + ", the replay moved " + SessionSim::RealToText(Moved) + " g");
				}
				return true;
			}

			std::int64_t Number = 0;
			FBagMade Made{ Line.RealMs, 0.f, 0.f, Logged, Grabs[ScaleKey], 0 };
			Line.GetReal("target", Made.Target);
			Line.GetReal("shown", Made.Shown);
			Line.GetWhole("bag", Number);
			Made.TookMs = Made.Grabs > 0 ? Line.RealMs - FirstGrabMs[ScaleKey] : 0;
			Grabs[ScaleKey] = 0;
			Facts.Bags.push_back(Made);
			Facts.FirstBagMs = Facts.FirstBagMs == Never ? Line.RealMs : Facts.FirstBagMs;

			FSealedBag Sealed;
			Sealed.Number = static_cast<int>(std::clamp<std::int64_t>(Number, 0, 1000000));
			if (Sealed.Number != static_cast<int>(R.Bags.size()) + 1)
			{
				Differ("the log seals bag " + std::to_string(Number) + ", the replay has sealed " + std::to_string(R.Bags.size()) + " so far");
			}
			if (!CraftSim::SealBag(Scale->second.Pan, Tray->second.Batch, *PlantRules(Tray->second.RulesRow), T.WeighStep, Made.Target, T.ScaleStepGrams,
					T.BaggieSmellCut, Sealed.Bag))
			{
				Differ("the log has " + Words(Line) + ", but the replay's scale is empty");
				return true;
			}
			if (std::fabs(Sealed.Bag.TrueGrams - Logged) > GramsTolerance)
			{
				Differ("the log has " + Words(Line) + ", the replay sealed " + SessionSim::RealToText(Sealed.Bag.TrueGrams) + " g");
			}
			Sealed.bOwnHarvest = CutHere[TrayKey];
			Sealed.ProductKey = Tray->second.ProductKey.empty() ? SaveSim::FirstProductSaveKey : Tray->second.ProductKey;
			R.Bags.push_back(Sealed);
			return true;
		}

		bool bSaidNoJar = false;

		static bool SellingCall(const FLine& Line)
		{
			return SessionSim::IsSellingOutcome(Line) || Line.Is(Kind::PriceSet) || Line.Is(Kind::OrderAnswered) || Line.Is(Kind::LessOffered) || Line.Is(Kind::BagOffered)
				|| Line.Is(Kind::HaggleAnswered) || Line.Is(Kind::DoorAnswered) || Line.Is(Kind::SentAway) || Line.Is(Kind::CameBack) || Line.Is(Kind::BulkSold);
		}

		bool PlaySelling(const FLine& Line)
		{
			FFacts& Facts = R.Facts;
			std::int64_t Number = 0;
			Line.GetWhole("order", Number);
			const int OrderId = static_cast<int>(std::clamp<std::int64_t>(Number, 0, 1000000000));
			EconomySim::FEvents Events;
			if (!R.bSelling)
			{
				if (!SellingCall(Line))
				{
					return false;
				}
				if (!bSaidNoJar)
				{
					R.Problems.push_back("line " + std::to_string(Log.LineNumbers[At]) + " sells something, but the log's start doesn't hold the cash jar, so "
						"nothing from the phone and the door is played or counted");
				}
				bSaidNoJar = true;
				return true;
			}
			if (SessionSim::IsSellingOutcome(Line))
			{
				NoteOutcome(Line, Number);
				AdvanceSelling(Line.GameMinute);
				Check(Line, SellingToCome);
				return true;
			}
			if (Line.Is(Kind::BulkSold))
			{
				// Val's tin (Economy/BulkBuyers.h): her dice aren't replayed, only what changed hands.
				AdvanceSelling(Line.GameMinute);
				std::string TrayKey;
				float Grams = 0.f;
				std::int64_t Cents = 0;
				Line.GetText("tray", TrayKey);
				Line.GetReal("grams", Grams);
				Line.GetWhole("cents", Cents);
				const auto Tray = R.Trays.find(TrayKey);
				if (Tray == R.Trays.end() || !Tray->second.bHasBatch)
				{
					Differ("the log has " + Words(Line) + ", and the replay has no such tray of buds");
					return true;
				}
				PlantSim::TakeGrams(Tray->second.Batch, Grams);
				R.Economy.Cash += Cents;
				R.Economy.Today.MoneyIn += Cents;
				return true;
			}
			if (Line.Is(Kind::CameBack))
			{
				AdvanceSelling(Line.GameMinute);
				EconomySim::TextAhead(R.Economy, Setup(), Events);
				Expect(Events);
				return true;
			}
			if (Line.Is(Kind::PriceSet))
			{
				std::int64_t Cents = 0;
				AdvanceSelling(Line.GameMinute);
				if (Line.GetWhole("cents", Cents) && EconomySim::SetPricePerGram(R.Economy, Setup(), Cents) != Cents)
				{
					Differ("the log has " + Words(Line) + ", which the rules don't allow");
				}
				Facts.HighestPrice = std::max(Facts.HighestPrice, Cents);
				return true;
			}
			if (Line.Is(Kind::OrderAnswered))
			{
				bool bAccept = false;
				AdvanceSelling(Line.GameMinute);
				if (Line.GetFlag("accept", bAccept) && !EconomySim::AnswerOrder(R.Economy, Setup(), OrderId, bAccept, Events))
				{
					Differ("the log has " + Words(Line) + ", but the replay has no such text waiting");
				}
				if (bAccept)
				{
					Orders[Number].bAccepted = true;
					Facts.Days[EconomySim::DayOf(Line.GameMinute)].Accepted += 1;
				}
				Expect(Events);
				return true;
			}
			if (Line.Is(Kind::LessOffered))
			{
				std::string Size;
				std::int64_t Reply = 0;
				Line.GetText("size", Size);
				Line.GetWhole("reply", Reply);
				AdvanceSelling(Line.GameMinute);
				const auto Package = std::find_if(Setup().PackageSizes.begin(), Setup().PackageSizes.end(), [&Size](const EconomySim::FPackageSize& One) { return One.Name == Size; });
				// The log doesn't keep what was in hand: just enough for this bag offers it and no bigger one.
				if (Package == Setup().PackageSizes.end()
					|| !EconomySim::OfferLess(R.Economy, Setup(), OrderId, static_cast<int>(Package - Setup().PackageSizes.begin()), Package->Grams, static_cast<int>(Reply), Events))
				{
					Differ("the log has " + Words(Line) + ", but the replay has no such text waiting");
				}
				Expect(Events);
				return true;
			}
			if (Line.Is(Kind::BagOffered))
			{
				std::int64_t BagNumber = 0;
				Line.GetWhole("bag", BagNumber);
				AdvanceSelling(Line.GameMinute);
				const auto Bag = std::find_if(R.Bags.begin(), R.Bags.end(), [BagNumber](const FSealedBag& Sealed) { return Sealed.Number == BagNumber && !Sealed.bSold; });
				if (Bag == R.Bags.end())
				{
					Differ("the log has " + Words(Line) + ", and the replay has no such bag");
					return true;
				}
				bool bByWeight = false;
				Line.GetFlag("weighed", bByWeight);
				const EconomySim::EOfferResult Result = EconomySim::OfferBag(R.Economy, Setup(), OrderId, EconomySim::BagForSale(Bag->Bag), Events,
					EconomySim::FCharm(), bByWeight ? EconomySim::EBagPrice::ByWeight : EconomySim::EBagPrice::Agreed);
				if (Result == EconomySim::EOfferResult::NotAtDoor)
				{
					Differ("the log has " + Words(Line) + ", but in the replay nobody is at the door for that order");
				}
				Facts.Refused += (Result == EconomySim::EOfferResult::BagTooLight || Result == EconomySim::EOfferResult::BagMoldy) ? 1 : 0;
				Bag->bSold = Result == EconomySim::EOfferResult::Sold;
				OfferedBag[OrderId] = static_cast<std::size_t>(Bag - R.Bags.begin());
				SawYou(Number);
				Expect(Events);
				return true;
			}
			if (Line.Is(Kind::HaggleAnswered))
			{
				std::string Answer;
				Line.GetText("answer", Answer);
				const bool bHold = Answer == "hold";
				const bool bTheirs = Answer == "theirs";
				AdvanceSelling(Line.GameMinute);
				const EconomySim::FOrder* Pushing = EconomySim::FindOrder(R.Economy, OrderId);
				const bool bByText = Pushing != nullptr && Pushing->Status == EconomySim::EOrderStatus::PushedByText; // no bag yet
				const EconomySim::EOfferResult Result = EconomySim::AnswerHaggle(R.Economy, Setup(), OrderId,
					bHold ? EconomySim::EHaggleAnswer::Hold
					: bTheirs ? EconomySim::EHaggleAnswer::LetThemHaveIt : EconomySim::EHaggleAnswer::MeetInMiddle, Events);
				const auto Bag = OfferedBag.find(OrderId);
				if (Result == EconomySim::EOfferResult::NotAtDoor || (!bByText && Bag == OfferedBag.end()))
				{
					Differ("the log has " + Words(Line) + ", but in the replay nobody is haggling over that order");
				}
				else if (!bByText)
				{
					R.Bags[Bag->second].bSold = Result == EconomySim::EOfferResult::Sold;
				}
				Facts.HeldPrice += bHold ? 1 : 0;
				Facts.MetInMiddle += bHold || bTheirs ? 0 : 1;
				Facts.LetThemHaveIt += bTheirs ? 1 : 0;
				Expect(Events);
				return true;
			}
			if (Line.Is(Kind::DoorAnswered) || Line.Is(Kind::SentAway))
			{
				AdvanceSelling(Line.GameMinute);
				if (Line.Is(Kind::DoorAnswered) ? !EconomySim::AnswerDoor(R.Economy, Setup(), OrderId, Events)
					: !EconomySim::SendAway(R.Economy, Setup(), OrderId, Events))
				{
					Differ("the log has " + Words(Line) + ", but in the replay nobody is at the door for that order");
				}
				SawYou(Number);
				Expect(Events);
				return true;
			}
			return false;
		}

		std::map<int, std::size_t> OfferedBag;

		void SawYou(std::int64_t OrderId)
		{
			if (const auto Open = Orders.find(OrderId); Open != Orders.end())
			{
				Open->second.bSawYou = true;
			}
		}

		// The facts a selling line carries by itself.
		void NoteOutcome(const FLine& Line, std::int64_t OrderId)
		{
			using EType = EconomySim::EEventType;
			FFacts& Facts = R.Facts;
			const auto Is = [&Line](EType Type) { return Line.Is(SessionSim::OutcomeName(Type)); };
			const int DayNumber = EconomySim::DayOf(Line.GameMinute);
			if (Is(EType::OrderTexted))
			{
				std::int64_t Visit = 0;
				Line.GetWhole("visit", Visit);
				Orders[OrderId] = { Visit, false, false, false };
				Facts.Days[DayNumber].Texts += 1;
				Facts.FirstTextMs = Facts.FirstTextMs == Never ? Line.RealMs : Facts.FirstTextMs;
			}
			else if (Is(EType::OfferAnswered))
			{
				// They took the smaller bag, which is a yes like any other, or the order is off.
				std::string How;
				Line.GetText("how", How);
				if (How == "takes")
				{
					Line.GetWhole("visit", Orders[OrderId].Visit);
					Orders[OrderId].bAccepted = true;
					Facts.Days[DayNumber].Accepted += 1;
				}
				else
				{
					Orders.erase(OrderId);
				}
			}
			else if (Is(EType::VisitorArrived))
			{
				Orders[OrderId].bAtDoor = true;
			}
			else if (Is(EType::OrderDeclined) || Is(EType::OrderExpired) || Is(EType::VisitorLeft) || Is(EType::SaleCompleted) || Is(EType::WalkedAway))
			{
				Facts.TextsExpired += Is(EType::OrderExpired) ? 1 : 0;
				if (Is(EType::VisitorLeft))
				{
					(Orders[OrderId].bSawYou ? Facts.SentAway : Facts.GaveUp) += 1;
				}
				Facts.Lost += Is(EType::WalkedAway) ? 1 : 0;
				Orders.erase(OrderId);
			}
			else if (Is(EType::BillPaid))
			{
				Facts.RentPaid = true;
				bRentJustPaid = true;
			}
			else if (Is(EType::Evicted))
			{
				Facts.Evicted = true;
			}
			else if (Is(EType::DayEnded))
			{
				// The day that ended is the one before this midnight.
				FDayFacts& Day = Facts.Days[std::max(1, DayNumber - 1)];
				std::int64_t Cents = 0;
				Line.GetWhole("cents", Cents);
				Day.bEnded = true;
				Day.CashAtEnd = Cents;
				Facts.CashAfterRent = bRentJustPaid ? Cents : Facts.CashAfterRent;
				bRentJustPaid = false;
			}
			if (Is(EType::SaleCompleted))
			{
				FSale Sale{ Line.RealMs, Line.GameMinute, "", 0.f, 0, "", "", false };
				Line.GetText("customer", Sale.Customer);
				Line.GetReal("grams", Sale.Grams);
				Line.GetWhole("cents", Sale.Cents);
				Line.GetText("how", Sale.How);
				Line.GetText("remark", Sale.Remark);
				const auto Bag = OfferedBag.find(static_cast<int>(OrderId));
				Sale.bOwnHarvest = Bag != OfferedBag.end() && R.Bags[Bag->second].bOwnHarvest;
				Facts.FirstOwnSaleMs = Sale.bOwnHarvest && Facts.FirstOwnSaleMs == Never ? Line.RealMs : Facts.FirstOwnSaleMs;
				Facts.Sales.push_back(Sale);
				Facts.Days[DayNumber].Sales += 1;
				if (Facts.FirstSaleMs == Never)
				{
					Facts.FirstSaleMs = Line.RealMs;
					Facts.FirstSaleMinute = Line.GameMinute;
				}
			}
		}

		bool bRentJustPaid = false;

		// ---- Where the waking time went

		// Everything in the room that is asking for the player.
		std::vector<FNeed> Needs() const
		{
			std::vector<FNeed> Out;
			for (const auto& [Key, Pot] : R.Pots)
			{
				const PlantSim::FRules* Rules = PlantRules(Pot.RulesRow);
				if (!Pot.bHasPlant)
				{
					const auto HasSome = [](const auto& Seed) { return Seed.second > 0; };
					if (std::any_of(R.Supplies.Seeds.begin(), R.Supplies.Seeds.end(), HasSome))
					{
						Out.push_back({ ENeed::EmptyPot, Key, 0 });
					}
				}
				else if (Rules != nullptr && Pot.Plant.Stage >= PlantSim::EStage::Ripe)
				{
					Out.push_back({ Pot.Plant.Stage == PlantSim::EStage::Dead ? ENeed::DeadPlant : ENeed::RipePlant, Key, 0 });
				}
				if (Pot.bHasPlant && Rules != nullptr && Pot.Plant.Stage != PlantSim::EStage::Dead)
				{
					if (Pot.Plant.Water < Rules->WaterComfortMin)
					{
						Out.push_back({ ENeed::DryPot, Key, 0 });
					}
					if (LightOn(Pot).Burn > 0.f)
					{
						Out.push_back({ ENeed::LampTooClose, Key, 0 });
					}
				}
			}
			// Any sealed bag counts for the oldest order that still needs one.
			auto BagsLeft = std::count_if(R.Bags.begin(), R.Bags.end(), [](const FSealedBag& Bag) { return !Bag.bSold; });
			for (const auto& [Id, Order] : Orders)
			{
				if (Order.bAtDoor || !Order.bAccepted)
				{
					Out.push_back({ Order.bAtDoor ? ENeed::Door : ENeed::Text, "", Id });
				}
				else if (BagsLeft-- <= 0)
				{
					Out.push_back({ ENeed::Bag, "", Id });
				}
			}
			return Out;
		}

		bool KnockComing(int Day) const
		{
			for (const auto& [Id, Order] : Orders)
			{
				if (Order.bAccepted && EconomySim::DayOf(Order.Visit) == Day)
				{
					return true;
				}
			}
			return false;
		}

		// The stretch between two lines, in which nothing in the room changed.
		void PassTime(const FLine& From, const FLine& To)
		{
			const std::int64_t Length = To.RealMs - From.RealMs;
			if (bAsleep || Length <= 0)
			{
				return;
			}
			const int DayNumber = EconomySim::DayOf(From.GameMinute);
			FDayFacts& Day = R.Facts.Days[DayNumber];
			const std::int64_t HandsOn = std::clamp<std::int64_t>(LastDoneMs + HandsOnMs - From.RealMs, 0, Length);
			const std::int64_t Rest = Length - HandsOn;
			Day.AwakeMs += Length;
			Day.HandsOnMs += HandsOn;
			const std::vector<FNeed> Asking = Needs();
			const EWaking Kind = !Asking.empty() ? EWaking::Needed : KnockComing(DayNumber) ? EWaking::Waiting : EWaking::Quiet;
			if (Watcher != nullptr)
			{
				Watcher->Passed(From.RealMs, To.RealMs, HandsOn, Kind, Asking);
			}
			if (Kind == EWaking::Needed)
			{
				Day.NeededMs += Rest;
				QuietRun = 0;
			}
			else if (Kind == EWaking::Waiting)
			{
				Day.WaitingMs += Rest;
				QuietRun = 0;
			}
			else
			{
				Day.QuietMs += Rest;
				QuietRun += Rest;
				Day.LongestQuietMs = std::max(Day.LongestQuietMs, QuietRun);
			}
		}
	};

	inline FReplay Play(const SessionSim::FLog& Log, const FTables& Tables, FWatcher* Watcher = nullptr)
	{
		return FPlayer(Log, Tables, Watcher).Play();
	}

	// ---- Next to the simulated players ----

	// The share of a plant's life it spent thirsty or under a lamp that was too close, 0 to 1.
	inline double TroubleShare(const FFacts& Facts)
	{
		return Facts.GrowingHours > 0 ? static_cast<double>(Facts.ThirstyHours + Facts.BurntHours) / static_cast<double>(Facts.GrowingHours) : 0.0;
	}

	// Real minutes awake per finished day, on average.
	inline double AwakeMinutesPerDay(const FFacts& Facts)
	{
		double Awake = 0.0;
		int Count = 0;
		for (const auto& [Number, Day] : Facts.Days)
		{
			if (Day.bEnded)
			{
				Awake += static_cast<double>(Day.AwakeMs) / 60000.0;
				Count += 1;
			}
		}
		return Count > 0 ? Awake / Count : 0.0;
	}

	// Which of the balance dashboard's simulated players this one played most like, so the
	// dashboard's column of that name says what a changed number would do to them. Empty if they
	// never grew anything. The lines between the players are drawn between what the week
	// playthrough's own five come out at (trouble: careful 3%, casual 12%, careless 72%; the
	// impatient one is awake for half of the day), and a test holds all five to them.
	inline std::string ClosestPlayer(const FFacts& Facts, const FTables& Tables)
	{
		constexpr double CarefulTrouble = 0.07;
		constexpr double CarelessTrouble = 0.35;
		constexpr double EarlyToBed = 0.75; // of a whole waking day
		if (Facts.GrowingHours == 0)
		{
			return "";
		}
		if (Facts.HighestPrice > Facts.StartPrice && Facts.HeldPrice > Facts.MetInMiddle)
		{
			return "pushy";
		}
		if (TroubleShare(Facts) > CarelessTrouble)
		{
			return "careless";
		}
		const EconomySim::FRules& Rules = Tables.Selling.Setup.Rules;
		const double WholeDay = Tables.RealMinutesPerGameDay * static_cast<double>(Rules.NightStartHour - Rules.WakeUpHour) / 24.0;
		const double Awake = AwakeMinutesPerDay(Facts);
		if (Awake > 0.0 && Awake < EarlyToBed * WholeDay)
		{
			return "impatient";
		}
		return TroubleShare(Facts) < CarefulTrouble ? "careful" : "casual";
	}
}
