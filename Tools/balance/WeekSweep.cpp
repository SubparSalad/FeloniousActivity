// Plays demo version one's first week for every kind of simulated player and
// prints what happened in each week as JSON, for Tools/balance-sweep.sh.
//
// It reads the data tables under SIM_REPO_ROOT (the repository, or a scratch
// copy with one number changed) and plays the very same week as the week
// playthrough test: this file includes that test's source, so the simulated
// players, the clock and every system are the test's own. When the playthrough
// changes, the sweep changes with it. Nothing here is a tuning value.
//
// Usage (the sweep script does this for you):
//   SIM_REPO_ROOT=/path/to/copy ./week-sweep 100

#include "WeekPlaythroughTests.cpp"

namespace
{
	// One number per field below, per week. The sweep script turns them into the report.
	const char* const Fields[] = {
		"ripe_minute",        // game minute the first plant turned ripe, -1 for never
		"harvest_minute",     // game minute of the first cut, -1 for never
		"harvest_grams",      // the first cut's weight
		"cut_early",          // 1 if cut before ripe
		"cut_overripe",       // 1 if cut past ripe
		"plant_died",         // 1 if a plant died
		"harvests",           // plants cut this week
		"first_sale_minute",  // game minute of the first sale, -1 for none
		"first_sale_real",    // real minutes of play before it (waking time only), -1 for none
		"own_sale_minute",    // game minute of the first sale from a plant grown in the room, -1 for none
		"own_sale_real",      // real minutes of play before it, -1 for none
		"sales",              // bags sold
		"grams_sold",
		"money_in_cents",     // cash from sales
		"rent_paid",          // 1 if the rent came out of the jar on rent day
		"cash_cents",         // in the jar the morning after rent day
		"grams_left",         // in trays and unsold bags the morning after rent day
		"texts_turned_down_before_harvest",
		"texts_turned_down",
		"texts_missed_asleep",
		"knocks_missed_asleep",
		"walked_away",
		"weight_remarks",
		"awake_real",         // real minutes awake over the week
		"busy_share",         // share of waking time doing a chore
		"idle_share",         // share of waking time with nothing at all to do
		"waiting_share",      // share of waking time waiting for a knock that's coming
		"neglect_share",      // share of waking time something needed doing and wasn't done
		"longest_idle_real",  // the longest stretch of nothing to do, in real minutes
		"problems",           // disagreements between the systems (should always be 0)
	};

	void PrintNumber(double Value)
	{
		if (Value == std::floor(Value) && std::fabs(Value) < 1e15)
		{
			std::printf("%lld", static_cast<long long>(Value));
		}
		else
		{
			std::printf("%.4f", Value);
		}
	}

	std::vector<double> Numbers(const FWeekResult& Week)
	{
		FMinute Awake = 0, Busy = 0, Idle = 0, Waiting = 0, Neglected = 0, Longest = 0;
		for (const FDayLog& Day : Week.Days)
		{
			Awake += Day.Awake;
			Busy += Day.Busy;
			Idle += Day.Idle;
			Waiting += Day.Waiting;
			Neglected += Day.Neglected;
			Longest = std::max(Longest, Day.LongestIdle);
		}
		const auto Share = [Awake](FMinute Part) { return Awake > 0 ? static_cast<double>(Part) / static_cast<double>(Awake) : 0.0; };
		return {
			static_cast<double>(Week.RipeMinute),
			static_cast<double>(Week.HarvestMinute),
			static_cast<double>(Week.HarvestGrams),
			Week.bCutEarly ? 1.0 : 0.0,
			Week.bCutOverripe ? 1.0 : 0.0,
			Week.bPlantDied ? 1.0 : 0.0,
			static_cast<double>(Week.Harvests),
			static_cast<double>(Week.FirstSaleMinute),
			Week.FirstSaleRealMinutes,
			static_cast<double>(Week.FirstOwnSaleMinute),
			Week.FirstOwnSaleRealMinutes,
			static_cast<double>(Week.Sales),
			static_cast<double>(Week.GramsSold),
			static_cast<double>(Week.MoneyIn),
			Week.bPaidRent ? 1.0 : 0.0,
			static_cast<double>(Week.CashAfterRent),
			static_cast<double>(Week.GramsLeft),
			static_cast<double>(Week.TextsTurnedAwayBeforeHarvest),
			static_cast<double>(Week.TextsTurnedAway),
			static_cast<double>(Week.TextsMissedAsleep),
			static_cast<double>(Week.KnocksMissedAsleep),
			static_cast<double>(Week.WalkedAway),
			static_cast<double>(Week.LightRemarks + Week.HeavyRemarks),
			RealMinutes(Awake),
			Share(Busy),
			Share(Idle),
			Share(Waiting),
			Share(Neglected),
			RealMinutes(Longest),
			static_cast<double>(Week.Problems.size()),
		};
	}

	void PrintText(const std::string& Text)
	{
		std::putchar('"');
		for (const char Character : Text)
		{
			if (Character == '"' || Character == '\\')
			{
				std::putchar('\\');
				std::putchar(Character);
			}
			else if (static_cast<unsigned char>(Character) < 0x20)
			{
				std::printf("\\u%04x", Character);
			}
			else
			{
				std::putchar(Character);
			}
		}
		std::putchar('"');
	}
}

int main(int ArgCount, char** Args)
{
	const int Weeks = ArgCount > 1 ? std::atoi(Args[1]) : 100;
	if (Weeks < 1)
	{
		std::fprintf(stderr, "Usage: week-sweep <weeks per player>\n");
		return 2;
	}

	// The tables must load cleanly, or the week isn't worth playing.
	std::vector<std::string> DataProblems;
	for (const std::vector<std::string>* List : { &Plants().Problems, &Selling().Problems, &Crafts().Problems })
	{
		DataProblems.insert(DataProblems.end(), List->begin(), List->end());
	}

	std::printf("{\"weeks_per_player\":%d,", Weeks);
	std::printf("\"real_seconds_per_game_minute\":");
	PrintNumber(World().RealSecondsPerGameMinute);
	std::printf(",\"starting_cash_cents\":%lld", static_cast<long long>(Setup().Rules.StartingCash));
	std::printf(",\"rent_cents\":%lld", static_cast<long long>(Setup().Bills.empty() ? 0 : Setup().Bills[0].Amount));
	std::printf(",\"rent_day\":%d", Setup().Bills.empty() ? 0 : Setup().Bills[0].FirstDueDay);
	std::printf(",\"data_problems\":[");
	for (size_t Index = 0; Index < DataProblems.size(); ++Index)
	{
		std::printf(Index > 0 ? "," : "");
		PrintText(DataProblems[Index]);
	}
	std::printf("],\"fields\":[");
	for (size_t Index = 0; Index < std::size(Fields); ++Index)
	{
		std::printf(Index > 0 ? "," : "");
		PrintText(Fields[Index]);
	}
	std::printf("],\"players\":{");
	if (DataProblems.empty())
	{
		for (size_t StyleIndex = 0; StyleIndex < std::size(AllStyles); ++StyleIndex)
		{
			const FStyle& Style = *AllStyles[StyleIndex];
			std::printf(StyleIndex > 0 ? "," : "");
			PrintText(Style.Name);
			std::printf(":[");
			for (int Run = 1; Run <= Weeks; ++Run)
			{
				const std::vector<double> Row = Numbers(PlayWeek(Style, static_cast<std::uint64_t>(Run)));
				if (Row.size() != std::size(Fields))
				{
					std::fprintf(stderr, "week-sweep: %zu numbers for %zu fields\n", Row.size(), std::size(Fields));
					return 1;
				}
				std::printf(Run > 1 ? ",[" : "[");
				for (size_t Index = 0; Index < Row.size(); ++Index)
				{
					std::printf(Index > 0 ? "," : "");
					PrintNumber(Row[Index]);
				}
				std::printf("]");
			}
			std::printf("]");
		}
	}
	std::printf("}}\n");
	return DataProblems.empty() ? 0 : 3;
}
