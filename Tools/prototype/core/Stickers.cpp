// The sticker book. See Stickers.h.

#include "Stickers.h"

#include "Saving/SaveFields.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Proto
{
	namespace
	{
		// The numbers this page counts, by their DT_TrackedStats row. Adding an achievement on one of
		// these takes only a row in the table. A new number needs a name here and a line that counts it.
		constexpr const char* Counted[] = {
			"PlantsHarvested",    "PlantsNeverThirsty", "BestTrim",       "BagsSold",
			"ExactBagsInARow",    "HagglesMet",         "HagglesHeld",    "RentsPaidOnTime",
			"LeastCashAfterRent", "WeeksNobodyLost",    "MoneyEarned",    "NamedKevin",
		};

		constexpr const char* NowSuffix = ".now"; // a streak's run of the moment, beside its best
		constexpr double Slack = 1e-6;            // 0.95 as a float is a hair under 0.95

		std::string Lower(std::string Text)
		{
			for (char& Letter : Text)
			{
				if (Letter >= 'A' && Letter <= 'Z')
				{
					Letter = static_cast<char>(Letter - 'A' + 'a');
				}
			}
			return Text;
		}

		bool Has(const std::vector<std::string>& List, const std::string& Item)
		{
			return std::find(List.begin(), List.end(), Item) != List.end();
		}

		// One run's record put into the book's copy of it. A run's counts only grow, but for the lowest. A
		// name that no job here has is a later page's count: it stays, at the larger of the two. Of the
		// latest run only what is counted over all runs goes in, and not a streak's run of the moment.
		void SameRun(std::map<std::uint64_t, FStats>& Runs, std::uint64_t Id, const FStats& From, const std::vector<FJob>& Jobs, bool bLatest)
		{
			for (const auto& [Stat, Value] : From)
			{
				bool bKnown = false;
				bool bOverRuns = false;
				bool bLowest = false;
				for (const FJob& Job : Jobs)
				{
					const bool bIts = Job.Stat == Stat;
					bKnown = bKnown || bIts || (Job.bStreak && Job.Stat + NowSuffix == Stat);
					bOverRuns = bOverRuns || (bIts && Job.bAllRuns);
					bLowest = bLowest || (bIts && Job.bAtMost);
				}
				if (!bLatest || bOverRuns || !bKnown)
				{
					FStats& Into = Runs[Id];
					const auto Had = Into.find(Stat);
					Into[Stat] = Had == Into.end() ? Value : bLowest ? std::min(Had->second, Value) : std::max(Had->second, Value);
				}
			}
		}

		// ---- The save's field numbers. Written into saves: never change or reuse one.
		enum EField : std::uint16_t
		{
			RunStat = 1,  // one object per number
			OtherRun = 2, // one object per run
			Earned = 3,   // one text per sticker
			New = 4,
			Product = 5,  // one object per name
			Counts = 6,
			Thirsty = 7,
			WeekSold = 8,
			WeekLost = 9,
			RentMissed = 10,
			BestGrams = 11,
			RunId = 12,
		};

		void WriteStats(SaveSim::FFieldWriter& Out, std::uint16_t Tag, const FStats& Stats)
		{
			for (const auto& [Stat, Value] : Stats)
			{
				SaveSim::FFieldWriter Object;
				Object.WriteString(1, Stat);
				Object.WriteDouble(2, Value);
				Out.WriteObject(Tag, Object);
			}
		}

		bool ReadStats(const SaveSim::FFieldReader& In, std::uint16_t Tag, FStats& Stats)
		{
			for (const SaveSim::FFieldReader& Object : In.ReadObjects(Tag))
			{
				std::string Stat;
				double Value = 0.0;
				if (!Object.ReadString(1, Stat) || Stat.empty() || !Object.ReadDouble(2, Value) || !std::isfinite(Value) || Value < 0.0)
				{
					return false;
				}
				Stats[Stat] = Value;
			}
			return true;
		}
	}

	std::vector<FJob> LoadJobs(const SimTest::FCsvTable& Achievements, const SimTest::FCsvTable& Stats, int DemoVersion)
	{
		const auto Column = [](const SimTest::FCsvTable& Table, const char* Name)
		{
			const auto Found = std::find(Table.Header.begin(), Table.Header.end(), Name);
			return Found == Table.Header.end() ? -1 : static_cast<int>(Found - Table.Header.begin());
		};
		const auto Cell = [](const std::vector<std::string>& Row, int Index)
		{
			return Index >= 0 && Index < static_cast<int>(Row.size()) ? Row[static_cast<std::size_t>(Index)] : std::string();
		};
		std::vector<FJob> Jobs;
		for (const std::vector<std::string>& Row : Achievements.Rows)
		{
			FJob Job;
			Job.Stat = Cell(Row, Column(Achievements, "Stat"));
			const int Version = std::atoi(Cell(Row, Column(Achievements, "Version")).c_str());
			if (Version < 1 || Version > DemoVersion || std::find(std::begin(Counted), std::end(Counted), Job.Stat) == std::end(Counted))
			{
				continue;
			}
			Job.Row = Cell(Row, Column(Achievements, "Name"));
			Job.Title = Cell(Row, Column(Achievements, "DisplayName"));
			Job.What = Cell(Row, Column(Achievements, "Description"));
			Job.Path = Cell(Row, Column(Achievements, "Path"));
			Job.bAtMost = Cell(Row, Column(Achievements, "Comparison")) == "AtMost";
			Job.Threshold = std::atof(Cell(Row, Column(Achievements, "Threshold")).c_str());
			Job.bAllRuns = Cell(Row, Column(Achievements, "CountedOver")) == "AllRuns";
			Job.bSpoiler = Cell(Row, Column(Achievements, "bSpoiler")) == "True";
			for (const std::vector<std::string>& Stat : Stats.Rows)
			{
				if (Cell(Stat, Column(Stats, "Name")) == Job.Stat)
				{
					const std::string Kind = Cell(Stat, Column(Stats, "Kind"));
					Job.bAdds = Kind == "Count" || Kind == "Sum";
					Job.bStreak = Kind == "Streak";
					// A streak's count would tell whether the last bag was exact.
					Job.bShowsProgress = !Job.bAtMost && Job.Threshold > 1.0 && !Job.bStreak;
					Job.bMoney = Cell(Stat, Column(Stats, "Unit")) == "USD";
				}
			}
			Jobs.push_back(Job);
		}
		return Jobs;
	}

	// ---- Counting

	void FStickers::Count(const char* Stat, double Amount)
	{
		Run[Stat] += Amount;
	}

	void FStickers::Highest(const char* Stat, double Value)
	{
		double& Best = Run[Stat];
		Best = std::max(Best, Value);
	}

	void FStickers::Lowest(const char* Stat, double Value)
	{
		const auto Found = Run.find(Stat);
		Run[Stat] = Found == Run.end() ? Value : std::min(Found->second, Value);
	}

	// Version one's one streak goes on into the next run, as its table says.
	void FStickers::Streak(const char* Stat, bool bKept)
	{
		double& Now = Run[std::string(Stat) + NowSuffix];
		Now = bKept ? Now + 1.0 : 0.0;
		const double Reached = Now;
		Highest(Stat, Reached);
	}

	void FStickers::AddName(FNamedProduct Product)
	{
		if (Product.Name.empty())
		{
			return;
		}
		auto Old = std::find_if(Names.begin(), Names.end(), [&Product](const FNamedProduct& Kept) { return Lower(Kept.Name) == Lower(Product.Name); });
		if (Old != Names.end())
		{
			Product.BestGrams = std::max(Old->BestGrams, Product.BestGrams);
			// An entry with no family loses none that is known, and one family keeps its furthest generation.
			if (Product.Parents.empty() || Product.Parents == Old->Parents)
			{
				Product.Parents = Old->Parents;
				Product.Generation = std::max(Old->Generation, Product.Generation);
			}
		}
		else if (Names.size() >= MaxNamesKept)
		{
			Old = Names.begin(); // a full book lets go of its oldest
		}
		if (Old != Names.end())
		{
			Names.erase(Old);
		}
		Names.push_back(Product);
	}

	// ---- What happens in the game

	void FStickers::Planted()
	{
		bThirsty = false;
	}

	void FStickers::Thirsty()
	{
		bThirsty = true;
	}

	void FStickers::Harvested(float Trim, float Grams, const std::string& Product)
	{
		if (!bCounts)
		{
			return;
		}
		Count("PlantsHarvested", 1.0);
		if (!bThirsty)
		{
			Count("PlantsNeverThirsty", 1.0);
		}
		Highest("BestTrim", static_cast<double>(Trim));
		AddName({ Product, Grams, "", 0 }); // empty for what has no typed name, or none yet
	}

	void FStickers::Named(const std::string& Product, float Grams)
	{
		if (!bCounts)
		{
			return;
		}
		AddName({ Product, Grams, "", 0 });
		if (Lower(Product) == "kevin")
		{
			Count("NamedKevin", 1.0);
		}
	}

	void FStickers::Bred(const std::string& Product, const std::string& Parents, int Generation)
	{
		if (!bCounts)
		{
			return;
		}
		for (FNamedProduct& Kept : Names)
		{
			if (Lower(Kept.Name) == Lower(Product))
			{
				Kept.Parents = Parents;
				Kept.Generation = Generation;
			}
		}
	}

	void FStickers::Heard(const EconomySim::FEvent& Event, bool bExactBag, bool bRent, EconomySim::FCents Cash, int WeekMinBags)
	{
		using EconomySim::EEventType;
		if (!bCounts)
		{
			return;
		}
		const double Dollars = static_cast<double>(Event.Amount) / 100.0;
		switch (Event.Type)
		{
		case EEventType::SaleCompleted:
			Count("BagsSold", 1.0);
			Streak("ExactBagsInARow", bExactBag);
			if (!Event.bOnCredit)
			{
				Count("MoneyEarned", Dollars);
			}
			if (Event.Line == EconomySim::ELine::MetInMiddle)
			{
				Count("HagglesMet", 1.0);
			}
			else if (Event.Line == EconomySim::ELine::HeldPays)
			{
				Count("HagglesHeld", 1.0);
			}
			++WeekSold;
			break;
		case EEventType::Tipped:
		case EEventType::CreditRepaid:
			Count("MoneyEarned", Dollars);
			break;
		case EEventType::WalkedAway:
		case EEventType::VisitorLeft:
			++WeekLost;
			break;
		case EEventType::BillMissed:
			bRentMissed = bRentMissed || bRent;
			break;
		case EEventType::BillPaid:
			if (!bRent)
			{
				break;
			}
			if (!bRentMissed)
			{
				Count("RentsPaidOnTime", 1.0);
			}
			Lowest("LeastCashAfterRent", static_cast<double>(Cash) / 100.0);
			if (WeekSold >= WeekMinBags && WeekLost == 0)
			{
				Count("WeeksNobodyLost", 1.0);
			}
			WeekSold = 0;
			WeekLost = 0;
			bRentMissed = false;
			break;
		default:
			break;
		}
	}

	bool FStickers::Find(const FJob& Job, double& Out) const
	{
		bool bFound = false;
		const auto Take = [&](const FStats& Stats, bool bAdd)
		{
			const auto Found = Stats.find(Job.Stat);
			if (Found == Stats.end())
			{
				return;
			}
			const double Value = Found->second;
			Out = !bFound ? Value : bAdd ? Out + Value : Job.bAtMost ? std::min(Out, Value) : std::max(Out, Value);
			bFound = true;
		};
		Take(Run, false);
		if (!Job.bAllRuns)
		{
			return bFound;
		}
		const auto Mine = Runs.find(RunId); // this run, at the most this copy or the device's ever saw of it
		if (Mine != Runs.end())
		{
			Take(Mine->second, false);
		}
		for (const auto& [Id, Stats] : Runs)
		{
			if (Id != RunId)
			{
				Take(Stats, Job.bAdds);
			}
		}
		return bFound;
	}

	double FStickers::Have(const FJob& Job) const
	{
		double Value = 0.0;
		return Find(Job, Value) ? Value : 0.0;
	}

	void FStickers::EndOfDay(const std::vector<FJob>& Jobs)
	{
		New.clear();
		if (!bCounts)
		{
			return;
		}
		for (const FJob& Job : Jobs)
		{
			double Value = 0.0;
			if (Has(Earned, Job.Row) || !Find(Job, Value))
			{
				continue; // nothing counted, such as the rent before the first one is paid
			}
			if (Job.bAtMost ? Value <= Job.Threshold + Slack : Value >= Job.Threshold - Slack)
			{
				Earned.push_back(Job.Row);
				New.push_back(Job.Row);
			}
		}
	}

	void FStickers::Keep(const FStickers& Kept, const std::vector<FJob>& Jobs, bool bNewRun)
	{
		for (const std::string& Row : Kept.Earned)
		{
			if (!Has(Earned, Row))
			{
				Earned.push_back(Row);
			}
		}
		for (const auto& [Id, Stats] : Kept.Runs)
		{
			SameRun(Runs, Id, Stats, Jobs, false);
		}
		SameRun(Runs, Kept.RunId, Kept.Run, Jobs, true);
		if (bNewRun)
		{
			for (const FJob& Job : Jobs)
			{
				const std::string Now = Job.Stat + NowSuffix;
				const auto Found = Kept.Run.find(Now);
				if (Job.bStreak && Found != Kept.Run.end())
				{
					Run[Now] = Found->second;
				}
			}
		}
		// This run's own names go in last, as the newest: a full book lets go of the other's first.
		std::vector<FNamedProduct> Own = Kept.Names;
		Own.swap(Names);
		for (const FNamedProduct& Product : Own)
		{
			AddName(Product);
		}
	}

	// ---- What the page is told

	void JobsJson(FJson& Json, const std::vector<FJob>& Jobs)
	{
		Json.Array("jobs");
		for (const FJob& Job : Jobs)
		{
			Json.Object().Str("row", Job.Row).Str("title", Job.Title).Str("what", Job.What).Str("path", Job.Path);
			Json.Bool("spoiler", Job.bSpoiler).Fixed("of", Job.bShowsProgress ? Job.Threshold : 0.0, 2).Bool("money", Job.bMoney).Close();
		}
		Json.Close();
	}

	std::string FStickers::BookJson(const std::vector<FJob>& Jobs, const std::vector<FNamedProduct>& Bred) const
	{
		FJson Json;
		Json.Object().Bool("counts", bCounts).Array("earned");
		for (const std::string& Row : Earned)
		{
			Json.StrItem(Row);
		}
		Json.Close().Array("new");
		for (const std::string& Row : New)
		{
			Json.StrItem(Row);
		}
		Json.Close().Object("have");
		for (const FJob& Job : Jobs)
		{
			if (Job.bShowsProgress)
			{
				Json.Int(Job.Row.c_str(), static_cast<long long>(std::floor(std::min(Have(Job), Job.Threshold) + Slack)));
			}
		}
		const auto Family = [&Json](const FNamedProduct& Product)
		{
			if (!Product.Parents.empty())
			{
				Json.Str("of", Product.Parents).Int("generation", Product.Generation);
			}
		};
		Json.Close().Array("names");
		for (const FNamedProduct& Product : Names)
		{
			Json.Object().Str("name", Product.Name).Fixed("grams", Product.BestGrams, 1);
			Family(Product);
			Json.Close();
		}
		Json.Close();
		if (!Bred.empty())
		{
			Json.Array("bred");
			for (const FNamedProduct& Product : Bred)
			{
				Json.Object().Str("name", Product.Name);
				Family(Product);
				Json.Close();
			}
			Json.Close();
		}
		return Json.Close().Text();
	}

	// ---- The save

	SaveSim::FSection FStickers::Write() const
	{
		SaveSim::FFieldWriter Out;
		WriteStats(Out, EField::RunStat, Run);
		for (const auto& [Id, Stats] : Runs)
		{
			SaveSim::FFieldWriter Object;
			Object.WriteUInt64(1, Id);
			WriteStats(Object, 2, Stats);
			Out.WriteObject(EField::OtherRun, Object);
		}
		Out.WriteUInt64(EField::RunId, RunId);
		for (const std::string& Row : Earned)
		{
			Out.WriteString(EField::Earned, Row);
		}
		for (const std::string& Row : New)
		{
			Out.WriteString(EField::New, Row);
		}
		for (const FNamedProduct& Product : Names)
		{
			SaveSim::FFieldWriter Object;
			Object.WriteString(1, Product.Name);
			Object.WriteFloat(2, Product.BestGrams);
			if (!Product.Parents.empty()) // left out for what wasn't bred: those save as before
			{
				Object.WriteString(3, Product.Parents);
				Object.WriteInt32(4, Product.Generation);
			}
			Out.WriteObject(EField::Product, Object);
		}
		Out.WriteBool(EField::Counts, bCounts);
		Out.WriteBool(EField::Thirsty, bThirsty);
		Out.WriteInt32(EField::WeekSold, WeekSold);
		Out.WriteInt32(EField::WeekLost, WeekLost);
		Out.WriteBool(EField::RentMissed, bRentMissed);
		Out.WriteFloat(EField::BestGrams, BestGrams);
		// An older page would read a family's book and write it back without the family, so only a book
		// that holds one says it is newer. Every other book is byte for byte what it was.
		const bool bFamily = std::any_of(Names.begin(), Names.end(), [](const FNamedProduct& Product) { return !Product.Parents.empty(); });
		return SaveSim::FinishSection(bFamily ? StickersVersion : std::uint16_t(1), Out);
	}

	bool FStickers::Read(const SaveSim::FSection& Section, FStickers& Out, std::string& OutProblem)
	{
		SaveSim::FFieldReader In;
		if (!SaveSim::OpenSection(Section, StickersVersion, "sticker book", In, OutProblem))
		{
			return false;
		}
		FStickers Loaded;
		bool bSound = ReadStats(In, EField::RunStat, Loaded.Run);
		for (const SaveSim::FFieldReader& Object : In.ReadObjects(EField::OtherRun))
		{
			std::uint64_t Id = 0;
			bSound = bSound && Object.ReadUInt64(1, Id) && ReadStats(Object, 2, Loaded.Runs[Id]);
		}
		In.ReadUInt64(EField::RunId, Loaded.RunId);
		Loaded.Earned = In.ReadStrings(EField::Earned);
		Loaded.New = In.ReadStrings(EField::New);
		for (const SaveSim::FFieldReader& Object : In.ReadObjects(EField::Product))
		{
			FNamedProduct Product;
			bSound = bSound && Object.ReadString(1, Product.Name) && !Product.Name.empty();
			Object.ReadFloat(2, Product.BestGrams);
			Object.ReadString(3, Product.Parents);
			Object.ReadInt32(4, Product.Generation);
			bSound = bSound && std::isfinite(Product.BestGrams) && Product.BestGrams >= 0.f && Product.Generation >= 0;
			Loaded.AddName(Product); // a later page may keep more of them
		}
		In.ReadBool(EField::Counts, Loaded.bCounts);
		In.ReadBool(EField::Thirsty, Loaded.bThirsty);
		In.ReadInt32(EField::WeekSold, Loaded.WeekSold);
		In.ReadInt32(EField::WeekLost, Loaded.WeekLost);
		In.ReadBool(EField::RentMissed, Loaded.bRentMissed);
		In.ReadFloat(EField::BestGrams, Loaded.BestGrams);
		bSound = bSound && Loaded.WeekSold >= 0 && Loaded.WeekLost >= 0 && std::isfinite(Loaded.BestGrams) && Loaded.BestGrams >= 0.f;
		if (!bSound)
		{
			OutProblem = "The sticker book in this save is damaged.";
			return false;
		}
		Out = Loaded;
		return true;
	}
}
