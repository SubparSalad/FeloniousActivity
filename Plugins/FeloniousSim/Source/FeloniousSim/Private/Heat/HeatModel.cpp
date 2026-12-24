// The heat model. See HeatModel.h for how heat works.

#include "Heat/HeatModel.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace HeatSim
{
	namespace
	{
		float Clamp(float Value, float Low, float High)
		{
			if (!std::isfinite(Value))
			{
				return Low;
			}
			return Value < Low ? Low : (Value > High ? High : Value);
		}

		int ClampInt(int Value, int Low, int High)
		{
			return Value < Low ? Low : (Value > High ? High : Value);
		}

		// Rounds down, also for times before midnight of day 1.
		std::int64_t FloorDiv(std::int64_t Value, std::int64_t By)
		{
			const std::int64_t Quotient = Value / By;
			return (Value % By != 0 && Value < 0) ? Quotient - 1 : Quotient;
		}

		// splitmix64: a small, fast random stream whose whole state is one number,
		// so a save can store it and a reload can't re-roll a patrol or a knock.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		// 0 up to (not including) 1.
		float RandomShare(std::uint64_t& State)
		{
			return static_cast<float>(NextRandom(State) >> 40) / 16777216.f;
		}

		const FEventRow& EventRowOf(const FData& Data, EHeatEvent Event)
		{
			static const FEventRow Missing{};
			const int Index = static_cast<int>(Event);
			return Index >= 0 && Index < EventCount ? Data.Events[Index] : Missing;
		}

		int LevelCountOf(const FData& Data)
		{
			return ClampInt(Data.LevelCount, 0, MaxLevels);
		}

		std::int64_t WakeUpMinute(const FRules& Rules)
		{
			return static_cast<std::int64_t>(ClampInt(Rules.WakeUpHour, 0, HoursPerDay - 1)) * MinutesPerHour;
		}

		void UpdateHighestLevel(FHeat& Heat, const FData& Data)
		{
			const int Level = LevelFor(HeatNow(Heat, Data), Data);
			if (Level > Heat.HighestLevel)
			{
				Heat.HighestLevel = Level;
			}
		}

		void RemoveMarkAt(FHeat& Heat, int Index)
		{
			for (int Next = Index + 1; Next < Heat.MarkCount; ++Next)
			{
				Heat.Marks[Next - 1] = Heat.Marks[Next];
			}
			--Heat.MarkCount;
		}

		// Drops marks that have faded completely, keeping the rest oldest first.
		void RemoveFadedMarks(FHeat& Heat, const FData& Data)
		{
			int Kept = 0;
			for (int Index = 0; Index < Heat.MarkCount; ++Index)
			{
				if (MarkHeatNow(Heat.Marks[Index], Data, Heat.Minute) > 0.f)
				{
					Heat.Marks[Kept++] = Heat.Marks[Index];
				}
			}
			Heat.MarkCount = Kept;
		}

		// Frees one place in a full mark list: the two marks of the same event that are
		// closest in time become one. Two marks fading at an even rate add up to one mark
		// that starts at their heat-weighted time, so the merged mark gives exactly the
		// same heat until the older one would have run out, and very nearly the same
		// after: the closer the two were, the nearer. Merging the oldest every time would
		// pile weeks of heat onto one mark, which then runs out all at once. Only if no
		// two marks share an event does the weakest go.
		void MakeRoom(FHeat& Heat, const FData& Data)
		{
			int LastOf[EventCount]; // where each event's mark before this one is
			for (int& Place : LastOf)
			{
				Place = -1;
			}
			int Older = -1;
			int Newer = -1;
			std::int64_t Closest = 0;
			for (int Index = 0; Index < Heat.MarkCount; ++Index)
			{
				const int Event = static_cast<int>(Heat.Marks[Index].Event);
				if (Event < 0 || Event >= EventCount)
				{
					continue;
				}
				if (LastOf[Event] >= 0)
				{
					const std::int64_t Apart = std::abs(Heat.Marks[Index].AddedAtMinute - Heat.Marks[LastOf[Event]].AddedAtMinute);
					if (Older < 0 || Apart < Closest)
					{
						Older = LastOf[Event];
						Newer = Index;
						Closest = Apart;
					}
				}
				LastOf[Event] = Index;
			}
			if (Older >= 0)
			{
				const FMark& From = Heat.Marks[Older];
				FMark& Into = Heat.Marks[Newer];
				const double Total = static_cast<double>(From.Heat) + static_cast<double>(Into.Heat);
				if (Total > 0.0)
				{
					const double Time = (static_cast<double>(From.Heat) * static_cast<double>(From.AddedAtMinute)
						+ static_cast<double>(Into.Heat) * static_cast<double>(Into.AddedAtMinute)) / Total;
					Into.AddedAtMinute = static_cast<std::int64_t>(std::llround(Time));
					Into.Heat = static_cast<float>(Total);
				}
				RemoveMarkAt(Heat, Older);
				return;
			}
			int Weakest = 0;
			float WeakestHeat = MarkHeatNow(Heat.Marks[0], Data, Heat.Minute);
			for (int Index = 1; Index < Heat.MarkCount; ++Index)
			{
				const float Left = MarkHeatNow(Heat.Marks[Index], Data, Heat.Minute);
				if (Left < WeakestHeat)
				{
					Weakest = Index;
					WeakestHeat = Left;
				}
			}
			RemoveMarkAt(Heat, Weakest);
		}

		// Puts a mark on the list. Returns the heat added. For what builds up during an hour:
		// the hour's report shows it only after that hour's fading, so the highest level waits
		// for the report too. What happens between two reports goes through RecordMark.
		float AddMark(FHeat& Heat, const FData& Data, EHeatEvent Event, float Amount)
		{
			const FEventRow& Row = EventRowOf(Data, Event);
			if (!Row.bActive || !(Amount > 0.f) || !std::isfinite(Amount))
			{
				return 0.f;
			}
			const int EventIndex = static_cast<int>(Event);
			Heat.LifetimeAdded[EventIndex] += Amount;
			Heat.Today.Added[EventIndex] += Amount;

			Heat.MarkCount = ClampInt(Heat.MarkCount, 0, MaxMarks);
			if (Heat.MarkCount == MaxMarks)
			{
				MakeRoom(Heat, Data);
			}
			FMark& Mark = Heat.Marks[Heat.MarkCount++];
			Mark.Event = Event;
			Mark.Heat = Amount;
			Mark.AddedAtMinute = Heat.Minute;
			return Amount;
		}

		// The same for something that happens at one moment, such as a sale: the game shows
		// the new heat at once, so a level it reaches counts even if it fades by the report.
		float RecordMark(FHeat& Heat, const FData& Data, EHeatEvent Event, float Amount)
		{
			const float Added = AddMark(Heat, Data, Event, Amount);
			if (Added > 0.f)
			{
				UpdateHighestLevel(Heat, Data);
			}
			return Added;
		}

		// The morning's half of the day's log starts over at the wake-up hour: which day it
		// is, the visitors and the close calls.
		void StartDay(FHeat& Heat, int Day)
		{
			Heat.Today.Day = Day;
			Heat.Today.Visitors = 0;
			Heat.Today.ResponseCount = 0;
			for (EResponse& Response : Heat.Today.Responses)
			{
				Response = EResponse::None;
			}
		}

		// The summary's half starts over when a day ends, at midnight: the heat there is
		// then, and nothing added yet. Not at the wake-up hour: the game makes the day's
		// summary at midnight, so a log that started over in the morning threw away what
		// the hours slept had added before any summary could show it.
		void StartSummary(FHeat& Heat, const FData& Data)
		{
			Heat.Today.StartHeat = HeatNow(Heat, Data);
			for (float& Added : Heat.Today.Added)
			{
				Added = 0.f;
			}
		}

		// The inspection notice went up this morning: the inspection comes
		// InspectionDelayDays later at InspectionHour. A second notice while one is
		// announced doesn't move it. If that time has already gone (a delay of 0 and
		// an hour before wake-up), the inspector comes the next hour instead.
		void AnnounceInspection(FHeat& Heat, const FData& Data, int Day)
		{
			if (Heat.InspectionAtMinute != 0)
			{
				return;
			}
			const std::int64_t Delay = ClampInt(Data.Responses.InspectionDelayDays, 0, 30);
			const std::int64_t Hour = ClampInt(Data.Responses.InspectionHour, 0, HoursPerDay - 1);
			std::int64_t At = (static_cast<std::int64_t>(Day) - 1 + Delay) * MinutesPerDay + Hour * MinutesPerHour;
			if (At <= Heat.Minute)
			{
				At = Heat.Minute + MinutesPerHour;
			}
			Heat.InspectionAtMinute = At;
		}

		// Writes the events with heat left, biggest first, skipping those Include rules out.
		int BiggestCauses(const FBreakdown& Split, const bool (&Include)[EventCount], EHeatEvent* Out, int MaxCount)
		{
			bool Used[EventCount] = {};
			int Written = 0;
			while (Out != nullptr && Written < MaxCount)
			{
				int Best = -1;
				for (int Index = 0; Index < EventCount; ++Index)
				{
					if (Include[Index] && !Used[Index] && Split.ByEvent[Index] > 0.f && (Best < 0 || Split.ByEvent[Index] > Split.ByEvent[Best]))
					{
						Best = Index;
					}
				}
				if (Best < 0)
				{
					break;
				}
				Used[Best] = true;
				Out[Written++] = static_cast<EHeatEvent>(Best);
			}
			return Written;
		}

		bool Roll(FHeat& Heat, float Chance)
		{
			// One draw per roll, whatever the chance, so the stream stays in step.
			return RandomShare(Heat.RandomState) < Chance;
		}

		// Decides the day's response. At most one a day: a once-only warning that
		// heat has reached but that hasn't happened yet comes first, lowest level
		// first, so a jump in heat can't skip the inspection notice and go straight
		// to a knock. Otherwise the current level's own response may happen.
		EResponse DecideResponse(FHeat& Heat, const FData& Data, int& OutLevel)
		{
			OutLevel = -1;
			const int Level = LevelFor(HeatNow(Heat, Data), Data);
			if (Level < 0)
			{
				return EResponse::None;
			}
			for (int Index = 0; Index <= Level; ++Index)
			{
				const FLevelRow& Row = Data.Levels[Index];
				const std::uint32_t Bit = 1u << Index;
				if (!Row.bOnlyOnce || Row.Response == EResponse::None || (Heat.OnceFired & Bit) != 0)
				{
					continue;
				}
				if (Roll(Heat, Row.ChancePerDay))
				{
					Heat.OnceFired |= Bit;
					OutLevel = Index;
					return Row.Response;
				}
				if (Row.ChancePerDay > 0.f)
				{
					// It didn't come this morning, and it still comes first: no later warning
					// and no knock may overtake it. A row with no chance at all is switched
					// off, and holds nothing up.
					return EResponse::None;
				}
			}
			const FLevelRow& Current = Data.Levels[Level];
			if (!Current.bOnlyOnce && Current.Response != EResponse::None && Roll(Heat, Current.ChancePerDay))
			{
				OutLevel = Level;
				return Current.Response;
			}
			return EResponse::None;
		}
	}

	int DayOf(std::int64_t Minute)
	{
		return static_cast<int>(FloorDiv(Minute, MinutesPerDay) + 1);
	}

	int HourOfDay(std::int64_t Minute)
	{
		const std::int64_t Hour = FloorDiv(Minute, MinutesPerHour) % HoursPerDay;
		return static_cast<int>(Hour < 0 ? Hour + HoursPerDay : Hour);
	}

	bool IsNight(int Hour, const FRules& Rules)
	{
		const int Start = Rules.NightStartHour;
		const int End = Rules.NightEndHour;
		if (Start == End)
		{
			return false;
		}
		// Night usually runs past midnight, from 22 to 6.
		return Start > End ? (Hour >= Start || Hour < End) : (Hour >= Start && Hour < End);
	}

	FHeat NewHeat(const FData& Data, std::uint64_t Seed)
	{
		return NewHeat(Data, Seed, WakeUpMinute(Data.Rules));
	}

	FHeat NewHeat(const FData& Data, std::uint64_t Seed, std::int64_t Now)
	{
		// The game hands the run's one seed to every system, and the selling model starts its
		// stream from the seed itself. Heat starts from a different number, or the patrol and
		// the knock would follow the regulars' texts roll for roll. The case file and the
		// regulars' memory each have a number of their own too; no seed brings two of these
		// streams within millions of rolls of each other.
		constexpr std::uint64_t HeatStream = 0xE7037ED1A0B428DBull;
		// No clock reaches this (over 2,700 in-game years). It is half of what a save can hold, so heat can go on from there.
		constexpr std::int64_t LatestStart = std::int64_t{ 1'000'000 } * MinutesPerDay;
		const std::int64_t Wake = WakeUpMinute(Data.Rules);
		const std::int64_t Within = Now < Wake ? Wake : (Now > LatestStart ? LatestStart : Now);
		FHeat Heat;
		// Heat runs in whole hours: started mid-hour, its hours would never line up with the clock's.
		Heat.Minute = FloorDiv(Within, MinutesPerHour) * MinutesPerHour;
		Heat.RandomState = Seed ^ HeatStream;
		Heat.HighestLevel = LevelFor(0.f, Data);
		Heat.LastLevel = Heat.HighestLevel;
		// The day of the last wake-up, as AdvanceGameHour counts it: after midnight, still yesterday's.
		StartDay(Heat, DayOf(Heat.Minute - Wake));
		StartSummary(Heat, Data);
		return Heat;
	}

	FHourReport AdvanceGameHour(FHeat& Heat, const FData& Data, const FHourConditions& Conditions)
	{
		FHourReport Report;
		// Not the level right now: a sale, a visitor or a knock since the last report has already
		// changed that, and this report is where the game hears of it. A save from before heat
		// remembered the level, or one whose level is gone from the table, goes by its heat.
		Report.PreviousLevel = Heat.LastLevel >= 0 && Heat.LastLevel < LevelCountOf(Data) ? Heat.LastLevel : LevelFor(HeatNow(Heat, Data), Data);

		const bool bNight = IsNight(HourOfDay(Heat.Minute), Data.Rules);
		const float Smell = Clamp(Conditions.SmellInHallway, 0.f, 10.f);
		AddMark(Heat, Data, EHeatEvent::SmellLeak, EventRowOf(Data, EHeatEvent::SmellLeak).HeatAdded * Smell);
		if (bNight)
		{
			const float Leak = Clamp(Conditions.LightLeak, 0.f, 1.f);
			AddMark(Heat, Data, EHeatEvent::LightLeakHour, EventRowOf(Data, EHeatEvent::LightLeakHour).HeatAdded * Leak);
			const float Limit = Data.Rules.NightNoiseLimitDb;
			if (Limit > 0.f && std::isfinite(Conditions.NoiseDb) && Conditions.NoiseDb > Limit)
			{
				AddMark(Heat, Data, EHeatEvent::NoiseHour, EventRowOf(Data, EHeatEvent::NoiseHour).HeatAdded);
			}
		}
		else if (Conditions.bFoilInWindow)
		{
			// Foil shines by day. After dark it's one more dark window, and only light at its edges shows.
			AddMark(Heat, Data, EHeatEvent::FoilWindowHour, EventRowOf(Data, EHeatEvent::FoilWindowHour).HeatAdded);
		}

		const std::int64_t From = Heat.Minute;
		Heat.Minute += MinutesPerHour;
		RemoveFadedMarks(Heat, Data);

		// Did the day end? The game makes the day's summary when midnight passes (the
		// selling model's DayEnded), so that is when the day's log is handed over, with
		// this hour in it, and the count for the new day starts. This comes before the
		// morning below: where the wake-up hour is midnight, the day that ended keeps its
		// own day number and close calls.
		if (DayOf(Heat.Minute) != DayOf(From))
		{
			Report.bDayEnded = true;
			Report.Yesterday = Heat.Today;
			StartSummary(Heat, Data);
		}

		// Did a new day start? Then heat decides the day's response. The day's log says
		// which day it has, and the last wake-up says which day it should have. Asking only
		// whether the wake-up hour passed in this hour goes wrong when WakeUpHour is retuned
		// between a save and its load: moved later, the same day started twice; moved
		// earlier, a day never started. So the log decides. Behind, the day starts now; on
		// the right day already, the hour passing changes nothing. A log that is ahead (a
		// broken save) is put right the next time the wake-up hour passes.
		const std::int64_t Wake = WakeUpMinute(Data.Rules);
		const std::int64_t LastWake = FloorDiv(Heat.Minute - Wake, MinutesPerDay) * MinutesPerDay + Wake;
		const int WakeDay = DayOf(LastWake);
		if (WakeDay > Heat.Today.Day || (LastWake > From && WakeDay < Heat.Today.Day))
		{
			StartDay(Heat, WakeDay);
			Report.bNewDay = true;
			Report.Response = DecideResponse(Heat, Data, Report.ResponseLevel);
			if (Report.Response != EResponse::None && Heat.Today.ResponseCount < MaxResponsesPerDay)
			{
				Heat.Today.Responses[Heat.Today.ResponseCount++] = Report.Response;
			}
			if (Report.Response == EResponse::InspectionNotice)
			{
				AnnounceInspection(Heat, Data, WakeDay);
			}
		}

		// Did the inspection's time come during this hour?
		const std::int64_t Inspection = Heat.InspectionAtMinute;
		Report.bInspectionNow = Inspection != 0 && Inspection > From && Inspection <= Heat.Minute;

		Report.Heat = HeatNow(Heat, Data);
		Report.Level = LevelFor(Report.Heat, Data);
		Heat.LastLevel = Report.Level;
		UpdateHighestLevel(Heat, Data);
		return Report;
	}

	float RecordVisitor(FHeat& Heat, const FData& Data, bool bFirstVisit)
	{
		++Heat.Today.Visitors;
		float Added = 0.f;
		if (IsNight(HourOfDay(Heat.Minute), Data.Rules))
		{
			Added += RecordMark(Heat, Data, EHeatEvent::VisitorAtNight, EventRowOf(Data, EHeatEvent::VisitorAtNight).HeatAdded);
		}
		if (bFirstVisit)
		{
			Added += RecordMark(Heat, Data, EHeatEvent::NewFaceAtDoor, EventRowOf(Data, EHeatEvent::NewFaceAtDoor).HeatAdded);
		}
		const int Limit = Data.Rules.MaxVisitorsPerDay;
		if (Limit > 0 && Heat.Today.Visitors > Limit)
		{
			Added += RecordMark(Heat, Data, EHeatEvent::ExtraVisitor, EventRowOf(Data, EHeatEvent::ExtraVisitor).HeatAdded);
		}
		return Added;
	}

	float RecordSale(FHeat& Heat, const FData& Data, bool bUndercoverBuyer)
	{
		float Added = RecordMark(Heat, Data, EHeatEvent::SaleAtDoor, EventRowOf(Data, EHeatEvent::SaleAtDoor).HeatAdded);
		if (bUndercoverBuyer)
		{
			Added += RecordMark(Heat, Data, EHeatEvent::UndercoverSale, EventRowOf(Data, EHeatEvent::UndercoverSale).HeatAdded);
		}
		return Added;
	}

	bool RecordPowerBill(FHeat& Heat, const FData& Data, float BilledKWh, float NormalLivingKWh)
	{
		const float SpikePercent = Data.Rules.PowerSpikePercent;
		if (!(SpikePercent > 0.f) || !(NormalLivingKWh > 0.f) || !std::isfinite(BilledKWh) || !std::isfinite(NormalLivingKWh))
		{
			return false;
		}
		if (BilledKWh > NormalLivingKWh * (1.f + SpikePercent / 100.f))
		{
			return RecordMark(Heat, Data, EHeatEvent::PowerBillSpike, EventRowOf(Data, EHeatEvent::PowerBillSpike).HeatAdded) > 0.f;
		}
		return false;
	}

	float RecordEvent(FHeat& Heat, const FData& Data, EHeatEvent Event, float Times)
	{
		const float Scale = Clamp(Times, 0.f, 1000.f);
		return RecordMark(Heat, Data, Event, EventRowOf(Data, Event).HeatAdded * Scale);
	}

	int InspectionDay(const FHeat& Heat)
	{
		return Heat.InspectionAtMinute != 0 ? DayOf(Heat.InspectionAtMinute) : 0;
	}

	bool OrderInspection(FHeat& Heat, const FData& Data)
	{
		// With no DT_HeatRules row there is no inspector to send, and with heat switched off
		// (version one) nothing the inspector could notice.
		if (!(Data.Responses.InspectionOdorLimit > 0.f) || !EventRowOf(Data, EHeatEvent::LandlordSmellsGrow).bActive || Heat.InspectionAtMinute != 0)
		{
			return false;
		}
		AnnounceInspection(Heat, Data, DayOf(Heat.Minute));
		return true;
	}

	bool InspectionDue(const FHeat& Heat)
	{
		return Heat.InspectionAtMinute != 0 && Heat.Minute >= Heat.InspectionAtMinute;
	}

	EInspectionResult ResolveInspection(FHeat& Heat, const FData& Data, bool bGrowInSight, float SmellInRoom)
	{
		Heat.InspectionAtMinute = 0;
		const FResponseRules& Rules = Data.Responses;
		const float OneRow = EventRowOf(Data, EHeatEvent::LandlordSmellsGrow).HeatAdded;
		if (bGrowInSight)
		{
			RecordMark(Heat, Data, EHeatEvent::LandlordSmellsGrow, OneRow * Clamp(Rules.InspectionGrowSeenTimes, 0.f, 10.f));
			return EInspectionResult::GrowSeen;
		}
		const float Limit = Rules.InspectionOdorLimit;
		if (!(Limit > 0.f) || !std::isfinite(Limit))
		{
			return EInspectionResult::Passed; // broken data, which ValidateData reports: smell can't fail it
		}
		const float Smell = Clamp(SmellInRoom, 0.f, 10.f);
		if (Smell >= Limit)
		{
			RecordMark(Heat, Data, EHeatEvent::LandlordSmellsGrow, OneRow);
			return EInspectionResult::Failed;
		}
		RecordMark(Heat, Data, EHeatEvent::LandlordSmellsGrow, OneRow * Smell / Limit);
		return EInspectionResult::Passed;
	}

	EKnockResult ResolveKnock(FHeat& Heat, const FData& Data, bool bOpenedDoor, bool bAnythingInSight)
	{
		if (!bOpenedDoor)
		{
			return EKnockResult::Ignored;
		}
		if (bAnythingInSight)
		{
			return EKnockResult::Caught;
		}
		const float Keep = 1.f - Clamp(Data.Responses.KnockPassedHeatCutPercent, 0.f, 100.f) / 100.f;
		Heat.MarkCount = ClampInt(Heat.MarkCount, 0, MaxMarks);
		for (int Index = 0; Index < Heat.MarkCount; ++Index)
		{
			Heat.Marks[Index].Heat *= Keep;
		}
		RemoveFadedMarks(Heat, Data);
		return EKnockResult::Passed;
	}

	std::uint32_t NoticedMask(const FHeat& Heat)
	{
		std::uint32_t Mask = 0;
		for (int Index = 0; Index < EventCount; ++Index)
		{
			if (Heat.LifetimeAdded[Index] > 0.f)
			{
				Mask |= 1u << Index;
			}
		}
		return Mask;
	}

	float MarkHeatNow(const FMark& Mark, const FData& Data, std::int64_t Minute)
	{
		const FEventRow& Row = EventRowOf(Data, Mark.Event);
		const float FadeMinutes = Row.FadeDays * static_cast<float>(MinutesPerDay);
		if (!(FadeMinutes > 0.f) || !std::isfinite(FadeMinutes) || !(Mark.Heat > 0.f))
		{
			return 0.f;
		}
		const std::int64_t Elapsed = Minute - Mark.AddedAtMinute;
		if (Elapsed <= 0)
		{
			return Mark.Heat;
		}
		const float Left = 1.f - static_cast<float>(Elapsed) / FadeMinutes;
		return Left > 0.f ? Mark.Heat * Left : 0.f;
	}

	float HeatNow(const FHeat& Heat, const FData& Data)
	{
		float Total = 0.f;
		const int Count = ClampInt(Heat.MarkCount, 0, MaxMarks);
		for (int Index = 0; Index < Count; ++Index)
		{
			Total += MarkHeatNow(Heat.Marks[Index], Data, Heat.Minute);
		}
		return Total;
	}

	int LevelFor(float HeatAmount, const FData& Data)
	{
		int Level = -1;
		const int Count = LevelCountOf(Data);
		for (int Index = 0; Index < Count; ++Index)
		{
			if (HeatAmount >= Data.Levels[Index].MinHeat)
			{
				Level = Index;
			}
		}
		return Level;
	}

	FBreakdown Breakdown(const FHeat& Heat, const FData& Data)
	{
		FBreakdown Split;
		const int Count = ClampInt(Heat.MarkCount, 0, MaxMarks);
		for (int Index = 0; Index < Count; ++Index)
		{
			const FMark& Mark = Heat.Marks[Index];
			const int EventIndex = static_cast<int>(Mark.Event);
			if (EventIndex < 0 || EventIndex >= EventCount)
			{
				continue;
			}
			const float Left = MarkHeatNow(Mark, Data, Heat.Minute);
			const int WitnessIndex = ClampInt(static_cast<int>(Data.Events[EventIndex].NoticedBy), 0, WitnessCount - 1);
			Split.ByEvent[EventIndex] += Left;
			Split.ByWitness[WitnessIndex] += Left;
			Split.Total += Left;
		}
		return Split;
	}

	int TopCauses(const FBreakdown& Split, EHeatEvent* Out, int MaxCount)
	{
		bool All[EventCount];
		for (bool& Include : All)
		{
			Include = true;
		}
		return BiggestCauses(Split, All, Out, MaxCount);
	}

	int TopCausesNoticedBy(const FBreakdown& Split, const FData& Data, EWitness Witness, EHeatEvent* Out, int MaxCount)
	{
		bool ByWitness[EventCount];
		for (int Index = 0; Index < EventCount; ++Index)
		{
			ByWitness[Index] = Data.Events[Index].NoticedBy == Witness;
		}
		return BiggestCauses(Split, ByWitness, Out, MaxCount);
	}

	float SmellReachingHallway(float RawSmell, const float* ReductionPercents, int Count)
	{
		float Smell = Clamp(RawSmell, 0.f, 10.f);
		for (int Index = 0; ReductionPercents != nullptr && Index < Count; ++Index)
		{
			Smell *= 1.f - Clamp(ReductionPercents[Index], 0.f, 100.f) / 100.f;
		}
		return Smell;
	}

	float CombinedNoiseDb(const float* LevelsDb, int Count)
	{
		double Power = 0.0;
		for (int Index = 0; LevelsDb != nullptr && Index < Count; ++Index)
		{
			const float Level = LevelsDb[Index];
			if (Level > 0.f && std::isfinite(Level))
			{
				Power += std::pow(10.0, static_cast<double>(Level) / 10.0);
			}
		}
		return Power > 0.0 ? static_cast<float>(10.0 * std::log10(Power)) : 0.f;
	}

	float LightLeak(bool bLampOn, bool bGrowInView, float BlockedPercent)
	{
		if (!bLampOn || !bGrowInView)
		{
			return 0.f;
		}
		return 1.f - Clamp(BlockedPercent, 0.f, 100.f) / 100.f;
	}

	int FindName(const char* const* Names, int Count, const char* Name)
	{
		for (int Index = 0; Names != nullptr && Name != nullptr && Index < Count; ++Index)
		{
			if (Names[Index] != nullptr && std::strcmp(Names[Index], Name) == 0)
			{
				return Index;
			}
		}
		return -1;
	}
}
