// Writes a sitting as steps, for the page that walks through it (Tools/playtest/walk/).
//
// The replay (Tests/SessionReplay.h) plays the log line by line, and this keeps what each
// line was and how everything stood after it: the plant, the trays, the scale, the bags, the
// orders and the cash. It also keeps where the waking time went, stretch by stretch, with
// what was asking for the player all through it. Nothing is worked out twice:
// the same replay makes the report's numbers.
//
// The steps are JSON. Of how things stand, a step holds only the parts that changed ("now"),
// so the page keeps the newest of each. docs/playtest/session-log.md says what a line is.

#pragma once

#include "SessionReplay.h"

#include "../prototype/core/Json.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Walk
{
	using Proto::FJson;
	using SessionReplay::ENeed;
	using SessionReplay::EWaking;
	using SessionReplay::FNeed;
	using SessionReplay::FReplay;
	using SessionReplay::FTables;

	// The steps' own version. Raise it when a name in them changes its meaning.
	inline constexpr int StepsVersion = 1;

	inline const char* NeedName(ENeed Need)
	{
		switch (Need)
		{
		case ENeed::EmptyPot: return "EmptyPot";
		case ENeed::DeadPlant: return "DeadPlant";
		case ENeed::RipePlant: return "RipePlant";
		case ENeed::DryPot: return "DryPot";
		case ENeed::LampTooClose: return "LampTooClose";
		case ENeed::Door: return "Door";
		case ENeed::Text: return "Text";
		case ENeed::Bag: return "Bag";
		}
		return "Unknown";
	}

	inline const char* WakingName(EWaking Waking)
	{
		switch (Waking)
		{
		case EWaking::HandsOn: return "HandsOn";
		case EWaking::Needed: return "Needed";
		case EWaking::Waiting: return "Waiting";
		case EWaking::Quiet: return "Quiet";
		}
		return "Unknown";
	}

	inline const char* StatusName(EconomySim::EOrderStatus Status)
	{
		switch (Status)
		{
		case EconomySim::EOrderStatus::Planned: return "Planned";
		case EconomySim::EOrderStatus::Texted: return "Texted";
		case EconomySim::EOrderStatus::Accepted: return "Accepted";
		case EconomySim::EOrderStatus::AtDoor: return "AtDoor";
		case EconomySim::EOrderStatus::Haggling: return "Haggling";
		case EconomySim::EOrderStatus::PushedByText: return "PushedByText";
		case EconomySim::EOrderStatus::Offered: return "Offered";
		}
		return "Unknown";
	}

	// A run of waking time spent the same way. Something can start asking for the player halfway through it.
	struct FStretch
	{
		EWaking What = EWaking::Quiet;
		std::int64_t StartMs = 0;
		std::int64_t EndMs = 0;
		std::vector<FNeed> Needs;           // in the order they began to ask
		std::vector<std::int64_t> SinceMs; // beside Needs: when in this stretch each began
	};

	class FRecorder final : public SessionReplay::FWatcher
	{
	public:
		explicit FRecorder(const FTables& InTables) : T(InTables) {}

		std::vector<std::string> Steps; // each a JSON object
		std::vector<FStretch> Stretches;

		void Played(const SessionSim::FLine& Line, const FReplay& SoFar) override
		{
			FJson Json;
			Json.Object().Int("ms", Line.RealMs).Int("minute", Line.GameMinute).Int("by", Line.Player).Str("what", Line.Kind);
			if (!Line.Details.empty())
			{
				Json.Object("with");
				for (const auto& [Key, Value] : Line.Details)
				{
					Json.Str(Key.c_str(), Value);
				}
				Json.Close();
			}
			// From here on the log and the replay tell different stories.
			if (SoFar.DifferenceCount > 0 && !bParted)
			{
				bParted = true;
				Json.Bool("parted", true);
			}
			std::vector<std::pair<const char*, std::string>> Parts = { { "pots", Pots(SoFar) }, { "trays", Trays(SoFar) }, { "scales", Scales(SoFar) },
				{ "bags", Bags(SoFar) } };
			if (SoFar.bSelling)
			{
				Parts.emplace_back("orders", Orders(SoFar));
				Parts.emplace_back("bills", Bills(SoFar));
				Parts.emplace_back("cash", std::to_string(SoFar.Economy.Cash));
				Parts.emplace_back("price", std::to_string(SoFar.Economy.PricePerGram));
			}
			bool bAny = false;
			for (const auto& [Name, Text] : Parts)
			{
				std::string& Known = Last[Name];
				if (Known != Text)
				{
					if (!bAny)
					{
						Json.Object("now");
					}
					bAny = true;
					Json.Raw(Name, Text);
					Known = Text;
				}
			}
			if (bAny)
			{
				Json.Close();
			}
			Steps.push_back(Json.Close().Text());
			// A night always parts two stretches, however fast it went by.
			bNewStretch = bNewStretch || Line.Kind == "Time.Sleep.Started" || Line.Kind == "Time.Sleep.Ended";
		}

		void Passed(std::int64_t StartMs, std::int64_t EndMs, std::int64_t BusyMs, EWaking Rest, const std::vector<FNeed>& Needs) override
		{
			Add(EWaking::HandsOn, StartMs, StartMs + BusyMs, {});
			Add(Rest, StartMs + BusyMs, EndMs, Needs);
		}

	private:
		const FTables& T;
		std::map<std::string, std::string> Last; // each part as the page last heard it
		bool bParted = false;
		bool bNewStretch = false;

		static constexpr int LookPlaces = 3; // a thousandth is finer than any screen draws

		void Add(EWaking What, std::int64_t StartMs, std::int64_t EndMs, const std::vector<FNeed>& Needs)
		{
			if (EndMs <= StartMs)
			{
				return;
			}
			if (Stretches.empty() || bNewStretch || Stretches.back().What != What || Stretches.back().EndMs != StartMs)
			{
				Stretches.push_back({ What, StartMs, StartMs, {}, {} });
				bNewStretch = false;
			}
			FStretch& Run = Stretches.back();
			Run.EndMs = EndMs;
			for (const FNeed& Need : Needs)
			{
				const auto Same = [&Need](const FNeed& Known) { return Known.What == Need.What && Known.Pot == Need.Pot && Known.Order == Need.Order; };
				if (std::none_of(Run.Needs.begin(), Run.Needs.end(), Same))
				{
					Run.Needs.push_back(Need);
					Run.SinceMs.push_back(StartMs);
				}
			}
		}

		std::string Pots(const FReplay& R) const
		{
			FJson Json;
			Json.Array();
			for (const auto& [Key, Pot] : R.Pots)
			{
				const auto Rules = T.Plants.Rules.find(Pot.RulesRow);
				const bool bKnown = Pot.bHasPlant && Rules != T.Plants.Rules.end() && T.Plants.Strains.count(Pot.StrainRow) == 1;
				float HeightCm = 0.f;
				Json.Object().Str("key", Key).Bool("planted", Pot.bHasPlant);
				if (bKnown)
				{
					const PlantSim::FLook Look = PlantSim::LookOf(Pot.Plant, T.Plants.Strain(Pot.StrainRow), Rules->second);
					HeightCm = Look.HeightCm;
					Json.Str("strain", Pot.StrainRow).Str("stage", SessionSim::StageName(Pot.Plant.Stage));
					Json.Fixed("size", Look.Size, LookPlaces).Fixed("heightCm", Look.HeightCm, 1).Fixed("budFill", Look.BudFill, LookPlaces);
					Json.Fixed("droop", Look.Droop, LookPlaces).Fixed("yellowing", Look.Yellowing, LookPlaces);
					Json.Fixed("tipBurn", Look.TipBurn, LookPlaces).Fixed("legginess", Look.Legginess, LookPlaces);
					Json.Fixed("water", Pot.Plant.Water, LookPlaces).Bool("dry", Pot.Plant.Water < Rules->second.WaterComfortMin);
					Json.Bool("soaked", Pot.Plant.RootWetness > Rules->second.WaterComfortMax);
				}
				if (Pot.LampBestDistanceCm > 0.f)
				{
					Json.Object("lamp").Bool("on", Pot.bLampOn).Fixed("heightCm", Pot.LampHeightAboveSoilCm, 1).Fixed("gapCm", Pot.LampHeightAboveSoilCm - HeightCm, 1);
					Json.Fixed("bestCm", Pot.LampBestDistanceCm, 1).Fixed("burnCm", Pot.LampBurnDistanceCm, 1).Close();
				}
				Json.Close();
			}
			return Json.Close().Text();
		}

		static std::string Trays(const FReplay& R)
		{
			FJson Json;
			Json.Array();
			for (const auto& [Key, Tray] : R.Trays)
			{
				if (Tray.bHasBatch)
				{
					Json.Object().Str("key", Key).Fixed("grams", PlantSim::WeightGrams(Tray.Batch), 2).Close();
				}
			}
			return Json.Close().Text();
		}

		std::string Scales(const FReplay& R) const
		{
			FJson Json;
			Json.Array();
			for (const auto& [Key, Scale] : R.Scales)
			{
				Json.Object().Str("key", Key).Fixed("shows", CraftSim::ScaleReading(Scale.Pan.TrueGrams, T.ScaleStepGrams), 2);
				Json.Fixed("grams", Scale.Pan.TrueGrams, 2).Close();
			}
			return Json.Close().Text();
		}

		static std::string Bags(const FReplay& R)
		{
			FJson Json;
			Json.Array();
			for (const SessionReplay::FSealedBag& Bag : R.Bags)
			{
				if (!Bag.bSold)
				{
					Json.Object().Int("number", Bag.Number).Fixed("target", Bag.Bag.TargetGrams, 2).Fixed("grams", Bag.Bag.TrueGrams, 2);
					Json.Str("verdict", VerdictName(Bag.Bag.Verdict)).Close();
				}
			}
			return Json.Close().Text();
		}

		static const char* VerdictName(CraftSim::EBagVerdict Verdict)
		{
			return Verdict == CraftSim::EBagVerdict::Light ? "light" : Verdict == CraftSim::EBagVerdict::Heavy ? "heavy" : "exact";
		}

		std::string Orders(const FReplay& R) const
		{
			const EconomySim::FSetup& Setup = T.Selling.Setup;
			const auto NameAt = [](const auto& Rows, int Index)
			{
				return Index >= 0 && static_cast<std::size_t>(Index) < Rows.size() ? Rows[static_cast<std::size_t>(Index)].Name : std::string();
			};
			FJson Json;
			Json.Array();
			for (const EconomySim::FOrder& Order : R.Economy.Orders)
			{
				if (Order.Status != EconomySim::EOrderStatus::Planned) // nobody has heard of it yet
				{
					Json.Object().Int("id", Order.Id).Str("customer", NameAt(Setup.Customers, Order.Customer));
					Json.Str("package", NameAt(Setup.PackageSizes, Order.Package)).Int("visit", Order.VisitMinute).Str("status", StatusName(Order.Status));
					// Nobody haggles through a shut door, whatever an older save says.
					Json.Bool("opened", Order.bDoorAnswered || Order.Status == EconomySim::EOrderStatus::Haggling);
					if (Order.Status == EconomySim::EOrderStatus::Haggling)
					{
						Json.Int("ask", Order.AskPrice).Int("offer", Order.OfferPrice).Int("middle", Order.MiddlePrice);
					}
					Json.Close();
				}
			}
			return Json.Close().Text();
		}

		std::string Bills(const FReplay& R) const
		{
			const std::vector<EconomySim::FBill>& Rows = T.Selling.Setup.Bills;
			FJson Json;
			Json.Array();
			for (std::size_t Index = 0; Index < std::min(Rows.size(), R.Economy.Bills.size()); ++Index)
			{
				Json.Object().Str("bill", Rows[Index].Name).Int("cents", Rows[Index].Amount).Int("day", R.Economy.Bills[Index].NextDueDay).Close();
			}
			return Json.Close().Text();
		}

	};

	// One of the report's firsts, next to its target.
	struct FFirst
	{
		std::string Step;
		std::string Name;
		std::int64_t RealMs = SessionReplay::Never;
		int Day = 0;
		std::int64_t TargetMs = SessionReplay::Never;
		std::int64_t WorryMs = SessionReplay::Never;
		int ByDay = 0;
		bool bLate = false;
	};

	// Tools/playtest/marks.csv: how long a stretch has to last before the page shows it, and marks it.
	struct FMark
	{
		std::string Name;
		std::int64_t ShowMs = 0;
		std::int64_t MarkMs = 0;
	};

	// What the tables call a row in front of the player. Rows without a name of their own go by the row's.
	inline void WriteNames(FJson& Json, const char* Group, const std::string& File, const char* Column)
	{
		const SimTest::FCsvTable Table = SimTest::ReadCsv(File);
		const int Index = SimTest::ColumnIndex(Table, Column);
		Json.Object(Group);
		for (const std::vector<std::string>& Row : Table.Rows)
		{
			if (Index >= 0 && static_cast<std::size_t>(Index) < Row.size() && !Row[static_cast<std::size_t>(Index)].empty())
			{
				Json.Str(Row[0].c_str(), Row[static_cast<std::size_t>(Index)]);
			}
		}
		Json.Close();
	}

	// The whole sitting. Root is the folder that holds Data/.
	inline std::string StepsOf(const SessionSim::FLog& Log, const FReplay& Replay, const FRecorder& Recorder, const std::vector<FFirst>& Firsts,
		const std::vector<FMark>& Marks, const std::vector<std::string>& Numbers, const FTables& Tables, const std::string& Root)
	{
		const auto List = [](FJson& Json, const char* Key, const std::vector<std::string>& Texts)
		{
			Json.Array(Key);
			for (const std::string& Text : Texts)
			{
				Json.StrItem(Text);
			}
			Json.Close();
		};
		FJson Json;
		Json.Object().Int("version", StepsVersion).Bool("played", Replay.bPlayed).Str("tester", Replay.Facts.Tester).Str("build", Replay.Facts.Build);
		Json.Bool("selling", Replay.bSelling).Bool("cutOff", Log.bCutOff);
		Json.Int("lines", Replay.LinesPlayed).Int("differences", Replay.DifferenceCount);
		List(Json, "differs", Replay.Differences);
		List(Json, "problems", Replay.Problems);
		List(Json, "numbers", Numbers); // what the run changed, in words

		Json.Object("names");
		WriteNames(Json, "people", Root + "/Data/Economy/DT_Customers.csv", "DisplayName");
		WriteNames(Json, "packages", Root + "/Data/Economy/DT_PackageSizes.csv", "DisplayName");
		WriteNames(Json, "strains", Root + "/Data/Growing/DT_PlantStrains.csv", "DisplayName");
		WriteNames(Json, "bills", Root + "/Data/Economy/DT_Bills.csv", "DisplayName");
		Json.Close();

		// The bag sizes by weight, written as a log writes a bag's target.
		Json.Object("sizes");
		for (const EconomySim::FPackageSize& Size : Tables.Selling.Setup.PackageSizes)
		{
			Json.Str(SessionSim::RealToText(Size.Grams).c_str(), Size.Name);
		}
		Json.Close();

		Json.Array("firsts");
		for (const FFirst& First : Firsts)
		{
			Json.Object().Str("step", First.Step).Str("name", First.Name).Int("ms", First.RealMs).Int("day", First.Day);
			Json.Int("target", First.TargetMs).Int("worry", First.WorryMs).Int("byDay", First.ByDay).Bool("late", First.bLate).Close();
		}
		Json.Close();

		Json.Object("marks");
		for (const FMark& Mark : Marks)
		{
			Json.Object(Mark.Name.c_str()).Int("show", Mark.ShowMs).Int("mark", Mark.MarkMs).Close();
		}
		Json.Close();

		Json.Array("stretches");
		for (const FStretch& Stretch : Recorder.Stretches)
		{
			Json.Object().Str("what", WakingName(Stretch.What)).Int("from", Stretch.StartMs).Int("to", Stretch.EndMs);
			if (!Stretch.Needs.empty())
			{
				Json.Array("needs");
				for (std::size_t Index = 0; Index < Stretch.Needs.size(); ++Index)
				{
					const FNeed& Need = Stretch.Needs[Index];
					Json.Object().Str("need", NeedName(Need.What)).Int("since", Stretch.SinceMs[Index]);
					(Need.Order > 0 ? Json.Int("order", Need.Order) : Json.Str("pot", Need.Pot)).Close();
				}
				Json.Close();
			}
			Json.Close();
		}
		Json.Close();

		Json.Array("steps");
		for (const std::string& Step : Recorder.Steps)
		{
			Json.RawItem(Step);
		}
		Json.Close();
		return Json.Close().Text();
	}
}
