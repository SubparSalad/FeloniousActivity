// Turns session logs from a playtest into a page of facts, for Tools/replay-session.sh.
//
// It plays each log again through the real simulation (Tests/SessionReplay.h), says
// whether the two agree, and prints what happened: the first ten minutes against their
// targets (Tools/playtest/targets.csv), how the plant was looked after, the bags and
// the door, and where each day's real minutes went. Several testers print side by side,
// next to the simulated player they played most like, played on the same tables.
//
// It can also write a page for a browser that walks through one sitting, moment by moment:
// Walk.h writes the steps, and walk/ is the page.
//
// The simulated players are the week playthrough test's own, so this file includes that
// test's source, as Tools/balance/WeekSweep.cpp does. Nothing here is a tuning value.
//
// Usage (the script does this for you):
//   SIM_REPO_ROOT=/path/to/repo ./replay-session F1.log F2.log
//   SIM_REPO_ROOT=/path/to/repo ./replay-session --example careful out.log
//   SIM_REPO_ROOT=/path/to/repo ./replay-session --steps F1.log             the steps, as JSON
//   SIM_REPO_ROOT=/path/to/repo ./replay-session --walk F1.html F1.log      the page

#include "WeekPlaythroughTests.cpp"

#include "Walk.h"

#include <fstream>
#include <functional>
#include <sstream>

namespace
{
	using SessionReplay::FFacts;
	using SessionReplay::FReplay;
	using SessionReplay::Never;

	struct FSitting
	{
		std::string Name; // the column's heading: the tester's label, or the simulated player
		std::string File;
		FReplay Replay;
	};

	// Real time from the start of the sitting, as a stopwatch shows it.
	std::string Stopwatch(std::int64_t Ms)
	{
		if (Ms == Never)
		{
			return "-";
		}
		char Buffer[32];
		const long long Seconds = (Ms + 500) / 1000;
		std::snprintf(Buffer, sizeof(Buffer), "%lld:%02lld", Seconds / 60, Seconds % 60);
		return Buffer;
	}

	std::string Minutes(std::int64_t Ms)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "%.1f", static_cast<double>(Ms) / 60000.0);
		return Buffer;
	}

	std::string Grams(float Value)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "%.1f g", static_cast<double>(Value));
		return Buffer;
	}

	std::string Percent(double Share)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "%.0f%%", 100.0 * Share);
		return Buffer;
	}

	std::string Count(std::size_t Number, const char* One, const char* Many)
	{
		return std::to_string(Number) + " " + (Number == 1 ? One : Many);
	}

	// "0:45" to milliseconds. Never for an empty cell.
	std::int64_t FromStopwatch(const std::string& Text)
	{
		const std::size_t Colon = Text.find(':');
		return Colon == std::string::npos ? Never : (std::atoll(Text.substr(0, Colon).c_str()) * 60 + std::atoll(Text.substr(Colon + 1).c_str())) * 1000;
	}

	std::int64_t WhenOf(const FFacts& Facts, const std::string& Step)
	{
		const std::pair<const char*, std::int64_t> Steps[] = { { "ClosetOpened", Facts.ClosetOpenedMs }, { "SeedPlanted", Facts.FirstSeedMs },
			{ "FirstWater", Facts.FirstWaterMs }, { "SproutSeen", Facts.SproutSeenMs }, { "LampMoved", Facts.LampMovedMs },
			{ "FirstSleep", Facts.FirstSleepMs }, { "FirstText", Facts.FirstTextMs }, { "FirstBag", Facts.FirstBagMs }, { "FirstSale", Facts.FirstSaleMs },
			{ "OwnSale", Facts.FirstOwnSaleMs }, { "SecondSeed", Facts.SecondSeedMs } };
		for (const auto& [Name, Ms] : Steps)
		{
			if (Step == Name)
			{
				return Ms;
			}
		}
		std::fprintf(stderr, "Tools/playtest/targets.csv has a step this tool doesn't know: %s\n", Step.c_str());
		return Never;
	}

	// The in-game day a real moment fell on.
	int DayAt(const FFacts& Facts, std::int64_t Ms)
	{
		std::int64_t Passed = 0;
		int Last = EconomySim::DayOf(Facts.FirstMinute);
		for (const auto& [Number, Day] : Facts.Days)
		{
			if (Day.AwakeMs == 0)
			{
				continue;
			}
			Last = Number;
			Passed += Day.AwakeMs;
			if (Ms <= Passed) // going to bed is the last thing that day
			{
				break;
			}
		}
		return Last;
	}

	// When a step of Tools/playtest/targets.csv happened, next to its target.
	Walk::FFirst FirstOf(const std::vector<std::string>& Target, const FFacts& Facts)
	{
		Walk::FFirst First{ Target[0], Target[1], WhenOf(Facts, Target[0]), 0, FromStopwatch(Target[2]), FromStopwatch(Target[3]), std::atoi(Target[4].c_str()), false };
		if (First.RealMs != Never)
		{
			First.Day = DayAt(Facts, First.RealMs);
			const std::int64_t Latest = First.WorryMs != Never ? First.WorryMs : First.TargetMs;
			First.bLate = (Latest != Never && First.RealMs > Latest) || (First.ByDay > 0 && First.Day > First.ByDay);
		}
		return First;
	}

	// ---- A table with a column for each sitting

	using FCell = std::function<std::string(const FSitting&)>;

	void PrintRow(const std::string& Heading, const std::vector<std::string>& Cells, const std::string& Extra = "")
	{
		std::string Line = "  " + Heading + std::string(Heading.size() < 34 ? 34 - Heading.size() : 1, ' ');
		for (const std::string& Cell : Cells)
		{
			Line += Cell + std::string(Cell.size() < 17 ? 17 - Cell.size() : 1, ' ');
		}
		Line += Extra;
		std::printf("%s\n", Line.substr(0, Line.find_last_not_of(' ') + 1).c_str());
	}

	void PrintRow(const std::string& Heading, const std::vector<FSitting>& Sittings, const FCell& Cell, const std::string& Extra = "")
	{
		std::vector<std::string> Cells;
		for (const FSitting& Sitting : Sittings)
		{
			Cells.push_back(Cell(Sitting));
		}
		PrintRow(Heading, Cells, Extra);
	}

	void PrintSideBySide(const std::vector<FSitting>& Sittings, const SimTest::FCsvTable& Targets)
	{
		std::vector<std::string> Names;
		for (const FSitting& Sitting : Sittings)
		{
			Names.push_back(Sitting.Name);
		}
		PrintRow("FIRSTS (real time from the start)", Names, "target          worry after");
		for (const std::vector<std::string>& Row : Targets.Rows)
		{
			std::string Goal = FromStopwatch(Row[2]) != Never ? Row[2] : std::atoi(Row[4].c_str()) > 0 ? "by day " + Row[4] : "";
			Goal += std::string(16 - std::min<std::size_t>(15, Goal.size()), ' ') + Row[3];
			PrintRow(Row[1], Sittings, [&](const FSitting& Sitting)
			{
				const Walk::FFirst First = FirstOf(Row, Sitting.Replay.Facts);
				return First.RealMs == Never ? std::string("not seen")
					: Stopwatch(First.RealMs) + " (d" + std::to_string(First.Day) + ")" + (First.bLate ? " LATE" : "");
			}, Goal);
		}

		std::printf("\n");
		PrintRow("THE PLANT", Names);
		PrintRow("Days they looked at it unprompted", Sittings, [](const FSitting& Sitting)
		{
			int Looked = 0, Days = 0;
			for (const auto& [Number, Day] : Sitting.Replay.Facts.Days)
			{
				// Day 1 is planting day, so looking at the plant then says nothing.
				if (Number > EconomySim::DayOf(Sitting.Replay.Facts.FirstMinute) && Day.AwakeMs > 0)
				{
					Days += 1;
					Looked += Day.bVisitedUnprompted ? 1 : 0;
				}
			}
			return Days == 0 ? std::string("-") : std::to_string(Looked) + " of " + std::to_string(Days);
		}, "day 2 on; the fun check's first test");
		PrintRow("Waterings (into a thirsty pot)", Sittings, [](const FSitting& Sitting)
		{
			std::size_t Thirsty = 0;
			for (const SessionReplay::FPour& Pour : Sitting.Replay.Facts.Pours)
			{
				Thirsty += Pour.bWasThirsty ? 1u : 0u;
			}
			return std::to_string(Sitting.Replay.Facts.Pours.size()) + " (" + std::to_string(Thirsty) + ")";
		});
		const auto HoursShare = [](int FFacts::* Hours)
		{
			return [Hours](const FSitting& Sitting)
			{
				const FFacts& Facts = Sitting.Replay.Facts;
				return Facts.GrowingHours == 0 ? std::string("-") : Percent(static_cast<double>(Facts.*Hours) / Facts.GrowingHours);
			};
		};
		PrintRow("Time spent thirsty", Sittings, HoursShare(&FFacts::ThirstyHours));
		PrintRow("Time spent soaked", Sittings, HoursShare(&FFacts::SoggyHours));
		PrintRow("Time spent too near the lamp", Sittings, HoursShare(&FFacts::BurntHours));
		PrintRow("Lamp moves", Sittings, [](const FSitting& Sitting) { return std::to_string(Sitting.Replay.Facts.LampMoves); });
		PrintRow("First harvest", Sittings, [](const FSitting& Sitting)
		{
			const FFacts& Facts = Sitting.Replay.Facts;
			return Facts.Harvests.empty() ? std::string(Facts.PlantsDied > 0 ? "died" : "-")
				: Grams(Facts.Harvests[0].Grams) + ", " + SessionSim::StageName(Facts.Harvests[0].Stage);
		});

		std::printf("\n");
		PrintRow("THE TABLE AND THE DOOR", Names);
		PrintRow("Bags (light, heavy)", Sittings, [](const FSitting& Sitting)
		{
			int Light = 0, Heavy = 0;
			for (const SessionReplay::FSealedBag& Bag : Sitting.Replay.Bags)
			{
				Light += Bag.Bag.Verdict == CraftSim::EBagVerdict::Light ? 1 : 0;
				Heavy += Bag.Bag.Verdict == CraftSim::EBagVerdict::Heavy ? 1 : 0;
			}
			return std::to_string(Sitting.Replay.Bags.size()) + " (" + std::to_string(Light) + ", " + std::to_string(Heavy) + ")";
		});
		PrintRow("Grabs and real time for a bag", Sittings, [](const FSitting& Sitting)
		{
			std::vector<int> Grabs;
			std::vector<std::int64_t> Took;
			for (const SessionReplay::FBagMade& Bag : Sitting.Replay.Facts.Bags)
			{
				Grabs.push_back(Bag.Grabs);
				Took.push_back(Bag.TookMs);
			}
			return Grabs.empty() ? std::string("-") : std::to_string(Median(Grabs)) + ", " + Stopwatch(Median(Took));
		}, "a typical bag");
		PrintRow("Sales", Sittings, [](const FSitting& Sitting)
		{
			FCents Total = 0;
			for (const SessionReplay::FSale& Sale : Sitting.Replay.Facts.Sales)
			{
				Total += Sale.Cents;
			}
			return std::to_string(Sitting.Replay.Facts.Sales.size()) + ", " + Money(Total);
		});
		PrintRow("Highest price asked, per gram", Sittings, [](const FSitting& Sitting) { return Money(Sitting.Replay.Facts.HighestPrice); });
		PrintRow("Haggles: held, met halfway", Sittings, [](const FSitting& Sitting)
		{
			return std::to_string(Sitting.Replay.Facts.HeldPrice) + ", " + std::to_string(Sitting.Replay.Facts.MetInMiddle);
		});
		// Only where somebody did: not every preset offers it.
		if (std::any_of(Sittings.begin(), Sittings.end(), [](const FSitting& Sitting) { return Sitting.Replay.Facts.LetThemHaveIt > 0; }))
		{
			PrintRow("Haggles: let them have it", Sittings, [](const FSitting& Sitting) { return std::to_string(Sitting.Replay.Facts.LetThemHaveIt); });
		}
		PrintRow("Lost: price, no answer, sent away, too light", Sittings, [](const FSitting& Sitting)
		{
			const FFacts& Facts = Sitting.Replay.Facts;
			return std::to_string(Facts.Lost) + ", " + std::to_string(Facts.GaveUp + Facts.TextsExpired) + ", " + std::to_string(Facts.SentAway) + ", "
				+ std::to_string(Facts.Refused);
		});
		PrintRow("Rent", Sittings, [](const FSitting& Sitting)
		{
			const FFacts& Facts = Sitting.Replay.Facts;
			return Facts.Evicted ? std::string("evicted") : Facts.RentPaid ? "paid, " + Money(Facts.CashAfterRent) + " left" : std::string("not reached");
		});

		std::printf("\n");
		PrintRow("REAL TIME AWAKE", Names);
		const auto Share = [](std::int64_t SessionReplay::FDayFacts::* Part)
		{
			return [Part](const FSitting& Sitting)
			{
				std::int64_t Total = 0, Awake = 0;
				for (const auto& [Number, Day] : Sitting.Replay.Facts.Days)
				{
					Total += Day.*Part;
					Awake += Day.AwakeMs;
				}
				return Awake == 0 ? std::string("-") : Minutes(Total) + " min, " + Percent(static_cast<double>(Total) / static_cast<double>(Awake));
			};
		};
		PrintRow("Doing something", Sittings, Share(&SessionReplay::FDayFacts::HandsOnMs));
		PrintRow("Something waited to be done", Sittings, Share(&SessionReplay::FDayFacts::NeededMs));
		PrintRow("Waiting for a knock", Sittings, Share(&SessionReplay::FDayFacts::WaitingMs));
		PrintRow("Nothing needed doing", Sittings, Share(&SessionReplay::FDayFacts::QuietMs));
		PrintRow("Longest stretch of nothing", Sittings, [](const FSitting& Sitting)
		{
			std::int64_t Longest = 0;
			int On = 0;
			for (const auto& [Number, Day] : Sitting.Replay.Facts.Days)
			{
				On = Day.LongestQuietMs > Longest ? Number : On;
				Longest = std::max(Longest, Day.LongestQuietMs);
			}
			return Longest == 0 ? std::string("-") : Stopwatch(Longest) + " (d" + std::to_string(On) + ")";
		});
	}

	// ---- One sitting on its own

	void PrintDays(const FSitting& Sitting)
	{
		const FFacts& Facts = Sitting.Replay.Facts;
		std::printf("\n%s, DAY BY DAY (real minutes)\n", Sitting.Name.c_str());
		std::printf("  day  awake  doing  to do  knock  nothing  longest  looks at plant  texts (yes)  sales  jar at midnight\n");
		for (const auto& [Number, Day] : Facts.Days)
		{
			if (Day.AwakeMs == 0)
			{
				continue; // the night after the last day
			}
			std::printf("  %3d  %5s  %5s  %5s  %5s  %7s  %7s  %14s  %11s  %5d  %s\n", Number, Minutes(Day.AwakeMs).c_str(), Minutes(Day.HandsOnMs).c_str(),
				Minutes(Day.NeededMs).c_str(), Minutes(Day.WaitingMs).c_str(), Minutes(Day.QuietMs).c_str(), Minutes(Day.LongestQuietMs).c_str(),
				(std::to_string(Day.PlantVisits) + (Day.PlantVisits > 0 && !Day.bVisitedUnprompted ? ", nudged" : "")).c_str(), (std::to_string(Day.Texts) + " (" + std::to_string(Day.Accepted) + ")").c_str(), Day.Sales,
				!Sitting.Replay.bSelling ? "-" : Day.bEnded ? Money(Day.CashAtEnd).c_str() : "stopped");
		}
		if (!Facts.Pours.empty())
		{
			std::string Pours;
			for (const SessionReplay::FPour& Pour : Facts.Pours)
			{
				Pours += (Pours.empty() ? "" : ", ") + Clock(Pour.Minute) + " at " + Percent(static_cast<double>(Pour.Before));
			}
			std::printf("  Watered (how full the pot was): %s\n", Pours.c_str());
		}
		for (const SessionReplay::FSale& Sale : Facts.Sales)
		{
			std::printf("  Sold %s %.2f g for %s, %s, %s%s%s\n", Sale.Customer.c_str(), static_cast<double>(Sale.Grams), Money(Sale.Cents).c_str(),
				Clock(Sale.Minute).c_str(), Sale.How == "middle" ? "met halfway" : Sale.How == "held" ? "held the price" : "at the asking price",
				Sale.Remark == "light" ? ", said it was light" : Sale.Remark == "heavy" ? ", noticed it was heavy" : "", Sale.bOwnHarvest ? "" : ", from the stash jar");
		}
		if (!Facts.Nudges.empty())
		{
			std::string Nudges;
			for (const SessionReplay::FNudge& Nudge : Facts.Nudges)
			{
				Nudges += (Nudges.empty() ? "" : ", ") + Nudge.Name + " at " + Stopwatch(Nudge.RealMs);
			}
			std::printf("  Nudges the game played: %s\n", Nudges.c_str());
		}
	}

	bool ReadFile(const std::string& Path, std::string& Out)
	{
		std::ifstream File(Path, std::ios::binary);
		std::ostringstream Text;
		Text << File.rdbuf();
		Out = Text.str();
		return static_cast<bool>(File);
	}

	FReplay PlayedBy(const FStyle& Style)
	{
		FRunOptions Options;
		Options.LogFromDay = 1;
		return Replay(PlayWeek(Style, 1, Options).SessionLog);
	}

	const FStyle* FindStyle(const std::string& Name)
	{
		for (const FStyle* Style : AllStyles)
		{
			if (Name == Style->Name)
			{
				return Style;
			}
		}
		return nullptr;
	}

	std::string RulesOf(const SessionSim::FLog& Log)
	{
		std::string Rules = "VersionOne";
		if (!Log.Lines.empty())
		{
			Log.Lines[0].GetText("rules", Rules);
		}
		return Rules;
	}

	// ---- Walking through one sitting

	// What a run from the browser prototype changed, in words: the lines under "# numbers" that core.js puts above its log.
	std::vector<std::string> NumbersOf(const std::string& Text)
	{
		std::vector<std::string> Numbers;
		std::istringstream Lines(Text);
		std::string Line;
		if (!std::getline(Lines, Line) || Line.compare(0, 10, "# numbers ") != 0)
		{
			return Numbers;
		}
		while (std::getline(Lines, Line) && Line.compare(0, 2, "# ") == 0)
		{
			if (Line.back() == '\r')
			{
				Line.pop_back();
			}
			Numbers.push_back(Line.substr(2));
		}
		return Numbers;
	}

	// The sitting as steps, for the page in Tools/playtest/walk/. False if there is nothing to walk through.
	bool WriteSteps(const std::string& Text, const SimTest::FCsvTable& Targets, const SimTest::FCsvTable& MarkRows, std::string& Out)
	{
		const SessionSim::FLog Log = SessionSim::ParseLog(Text);
		const SessionReplay::FTables Tables = SessionReplay::LoadTables(Root(), RulesOf(Log));
		Walk::FRecorder Recorder(Tables);
		const FReplay Played = SessionReplay::Play(Log, Tables, &Recorder);
		std::vector<Walk::FFirst> Firsts;
		for (const std::vector<std::string>& Row : Targets.Rows)
		{
			Firsts.push_back(FirstOf(Row, Played.Facts));
		}
		std::vector<Walk::FMark> Marks;
		for (const std::vector<std::string>& Row : MarkRows.Rows)
		{
			Marks.push_back({ Row[0], FromStopwatch(Row[1]), FromStopwatch(Row[2]) });
		}
		Out = Walk::StepsOf(Log, Played, Recorder, Firsts, Marks, NumbersOf(Text), Tables, Root());
		return Played.bPlayed;
	}

	bool Swap(std::string& Text, const std::string& Mark, const std::string& With)
	{
		const std::size_t At = Text.find(Mark);
		if (At == std::string::npos)
		{
			std::fprintf(stderr, "Tools/playtest/walk/page.html or walk.js has no line that says: %s\n", Mark.c_str());
			return false;
		}
		Text.replace(At, Mark.size(), With);
		return true;
	}

	// One file that is the whole page: the steps, the look, the drawing of the plant and the page's own
	// code, so it opens without the internet. page.html forbids the browser to fetch or send anything.
	bool WritePage(const std::string& File, const std::string& Steps)
	{
		std::string Page, Look, Plant, Code;
		const std::string Walking = Root() + "/Tools/playtest/walk/";
		if (!ReadFile(Walking + "page.html", Page) || !ReadFile(Walking + "walk.css", Look) || !ReadFile(Walking + "walk.js", Code)
			|| !ReadFile(Root() + "/Tools/prototype/web/plant.js", Plant))
		{
			std::fprintf(stderr, "Can't read the page's parts in Tools/playtest/walk/ and Tools/prototype/web/plant.js\n");
			return false;
		}
		// A log can hold any text, and "</script>" in it would end the page's own.
		std::string Safe;
		for (const char Character : Steps)
		{
			Safe += Character == '<' ? "\\u003c" : std::string(1, Character);
		}
		// In one script there is nothing to import: the plant's drawing is right above the page's code.
		// The log's own text goes in last, so nothing in it can be taken for one of the page's marks.
		if (!Swap(Code, "import { drawLamp, drawLight, drawPlant, drawPot, LIGHT_DEFS, PX_PER_CM } from './plant.js';", "") || !Swap(Page, "/* walk.css */", Look)
			|| !Swap(Page, "/* plant.js and walk.js */", Plant + "\n" + Code) || !Swap(Page, "{\"steps\":\"here\"}", Safe))
		{
			return false;
		}
		std::ofstream Written(File, std::ios::binary);
		Written << Page;
		Written.flush();
		if (!Written)
		{
			std::fprintf(stderr, "Can't write %s\n", File.c_str());
		}
		return static_cast<bool>(Written);
	}

	// Whether the log came from a simulated player. Comparing it with itself says nothing.
	bool IsSimulated(const FSitting& Sitting)
	{
		return FindStyle(Sitting.Name) != nullptr && Sitting.Replay.Facts.Build == SimulatedBuild;
	}
}

int main(int ArgCount, char** Args)
{
	std::vector<std::string> Words(Args + 1, Args + ArgCount);
	for (const std::vector<std::string>* List : { &Plants().Problems, &Selling().Problems, &Crafts().Problems })
	{
		for (const std::string& Problem : *List)
		{
			std::fprintf(stderr, "The data tables don't load: %s\n", Problem.c_str());
		}
		if (!List->empty())
		{
			return 2;
		}
	}

	if (Words.size() == 3 && Words[0] == "--example")
	{
		const FStyle* Style = FindStyle(Words[1]);
		if (Style == nullptr)
		{
			std::fprintf(stderr, "No simulated player called %s. There are: careful, casual, careless, impatient, pushy\n", Words[1].c_str());
			return 2;
		}
		FRunOptions Options;
		Options.LogFromDay = 1;
		std::ofstream File(Words[2], std::ios::binary);
		File << PlayWeek(*Style, 1, Options).SessionLog;
		return File ? 0 : 2;
	}
	if (Words.empty())
	{
		std::fprintf(stderr, "Usage: replay-session <session log> [another log ...]\n");
		return 2;
	}

	const SimTest::FCsvTable Targets = SimTest::ReadCsv(Root() + "/Tools/playtest/targets.csv");
	if (!Targets.Problems.empty() || Targets.Header.size() != 5)
	{
		std::fprintf(stderr, "Tools/playtest/targets.csv doesn't read: %s\n", Targets.Problems.empty() ? "it needs five columns" : Targets.Problems[0].c_str());
		return 2;
	}

	const bool bSteps = Words[0] == "--steps" && Words.size() == 2;
	if (bSteps || (Words[0] == "--walk" && Words.size() == 3))
	{
		const SimTest::FCsvTable Marks = SimTest::ReadCsv(Root() + "/Tools/playtest/marks.csv");
		if (!Marks.Problems.empty() || Marks.Header.size() != 4)
		{
			std::fprintf(stderr, "Tools/playtest/marks.csv doesn't read: %s\n", Marks.Problems.empty() ? "it needs four columns" : Marks.Problems[0].c_str());
			return 2;
		}
		std::string Text;
		if (!ReadFile(Words.back(), Text))
		{
			std::fprintf(stderr, "Can't open %s\n", Words.back().c_str());
			return 2;
		}
		std::string Steps;
		const bool bPlayed = WriteSteps(Text, Targets, Marks, Steps);
		if (bSteps)
		{
			std::printf("%s\n", Steps.c_str());
		}
		else if (!WritePage(Words[1], Steps))
		{
			return 2;
		}
		return bPlayed ? 0 : 1;
	}

	int Exit = 0;
	std::vector<FSitting> Sittings;
	for (const std::string& File : Words)
	{
		std::string Text;
		if (!ReadFile(File, Text))
		{
			std::fprintf(stderr, "Can't open %s\n", File.c_str());
			return 2;
		}
		FSitting Sitting;
		Sitting.File = File;
		const SessionSim::FLog Log = SessionSim::ParseLog(Text);
		Sitting.Replay = SessionReplay::Play(Log, SessionReplay::LoadTables(Root(), RulesOf(Log)));
		const FFacts& Facts = Sitting.Replay.Facts;
		Sitting.Name = Facts.Tester.empty() ? "tester " + std::to_string(Sittings.size() + 1) : Facts.Tester;
		std::printf("%s: %s\n", Sitting.Name.c_str(), File.c_str());
		for (const std::string& Problem : Sitting.Replay.Problems)
		{
			std::printf("  Skipped or missing: %s\n", Problem.c_str());
		}
		if (!Sitting.Replay.bPlayed)
		{
			std::printf("  This log can't be played again, so it has no report.\n");
			Exit = 1;
			continue;
		}
		std::printf("  Game build %s, %s to %s, %s of real time%s.\n", Facts.Build.c_str(), Clock(Facts.FirstMinute).c_str(), Clock(Facts.LastMinute).c_str(),
			Stopwatch(Facts.LastMs).c_str(), Log.bCutOff ? ", cut off mid-line (the game crashed or was still running)" : "");
		if (RulesOf(Log) == "Phone")
		{
			std::printf("  Played at phone pace (the Phone row of DT_GameRules). The simulated players and the time targets are for the PC's pace.\n");
		}
		if (!Sitting.Replay.bSelling)
		{
			std::printf("  This build had no phone, jar or rent, so only the plant and the table are in the report.\n");
		}
		if (Sitting.Replay.Differences.empty())
		{
			std::printf("  Replayed %s: the same %s as in the game.\n", Count(static_cast<std::size_t>(Sitting.Replay.LinesPlayed), "line", "lines").c_str(),
				Sitting.Replay.bSelling ? "plant, bags and cash" : "plant");
		}
		else
		{
			std::printf("  The replay parts ways with the game in %s. The first is the one to look at; the rest usually follow from it:\n",
				Count(static_cast<std::size_t>(Sitting.Replay.DifferenceCount), "place", "places").c_str());
			for (std::size_t Index = 0; Index < std::min<std::size_t>(5, Sitting.Replay.Differences.size()); ++Index)
			{
				std::printf("    %s\n", Sitting.Replay.Differences[Index].c_str());
			}
			std::printf("  If the data tables have changed since build %s, replay with that build's: --tables %s\n", Facts.Build.c_str(), Facts.Build.c_str());
			std::printf("  Times, sales, bags and rent below come from the log and still hold. The plant's thirst and the waking time may be off.\n");
			Exit = 1;
		}
		const std::string Closest = SessionReplay::ClosestPlayer(Facts, ReplayTables());
		if (!Closest.empty() && !IsSimulated(Sitting))
		{
			std::printf("  Played most like the %s simulated player: read that column in docs/balance/week-one.md.\n", Closest.c_str());
		}
		Sittings.push_back(std::move(Sitting));
	}
	if (Sittings.empty())
	{
		return Exit;
	}

	// The simulated players these testers were closest to, played on the same tables.
	const std::size_t Real = Sittings.size();
	for (std::size_t Index = 0; Index < Real; ++Index)
	{
		if (IsSimulated(Sittings[Index]))
		{
			continue;
		}
		const std::string Closest = SessionReplay::ClosestPlayer(Sittings[Index].Replay.Facts, ReplayTables());
		const bool bThere = std::any_of(Sittings.begin(), Sittings.end(), [&](const FSitting& Sitting) { return Sitting.Name == "(" + Closest + ")"; });
		if (const FStyle* Style = bThere ? nullptr : FindStyle(Closest))
		{
			Sittings.push_back({ "(" + Closest + ")", "", PlayedBy(*Style) });
		}
	}
	std::printf("\n");
	PrintSideBySide(Sittings, Targets);
	for (std::size_t Index = 0; Index < Real; ++Index)
	{
		PrintDays(Sittings[Index]);
	}
	std::printf("\n%sWhat the numbers can't say is on your observation sheet.\n",
		Sittings.size() > Real ? "Names in brackets are simulated players, here for comparison. " : "");
	return Exit;
}
