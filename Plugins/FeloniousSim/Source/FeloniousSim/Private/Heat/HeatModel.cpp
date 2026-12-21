// The heat model. See HeatModel.h for how heat works.

#include "Heat/HeatModel.h"

#include <cmath>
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

		// Frees one place in a full mark list. The oldest mark merges into the next
		// mark of the same event. Two marks fading at an even rate add up to one mark
		// that starts at their heat-weighted time, so the merged mark gives exactly
		// the same heat until the older one would have run out, and very nearly the
		// same after. Only if no two marks share an event does the weakest go.
		void MakeRoom(FHeat& Heat, const FData& Data)
		{
			for (int Older = 0; Older < Heat.MarkCount; ++Older)
			{
				for (int Newer = Older + 1; Newer < Heat.MarkCount; ++Newer)
				{
					FMark& Into = Heat.Marks[Newer];
					const FMark& From = Heat.Marks[Older];
					if (Into.Event != From.Event)
					{
						continue;
					}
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

		// Puts a mark on the list. Returns the heat added.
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
			UpdateHighestLevel(Heat, Data);
			return Amount;
		}

		void StartDay(FHeat& Heat, const FData& Data, int Day)
		{
			Heat.Today = FDayLog{};
			Heat.Today.Day = Day;
			Heat.Today.StartHeat = HeatNow(Heat, Data);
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
		FHeat Heat;
		Heat.Minute = WakeUpMinute(Data.Rules);
		Heat.RandomState = Seed;
		Heat.HighestLevel = LevelFor(0.f, Data);
		StartDay(Heat, Data, DayOf(Heat.Minute));
		return Heat;
	}

	FHourReport AdvanceGameHour(FHeat& Heat, const FData& Data, const FHourConditions& Conditions)
	{
		FHourReport Report;
		Report.PreviousLevel = LevelFor(HeatNow(Heat, Data), Data);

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

		const std::int64_t From = Heat.Minute;
		Heat.Minute += MinutesPerHour;
		RemoveFadedMarks(Heat, Data);

		// Did the wake-up hour pass during this hour? Then a new day starts, and heat
		// decides the day's response.
		const std::int64_t Wake = WakeUpMinute(Data.Rules);
		const std::int64_t LastWake = FloorDiv(Heat.Minute - Wake, MinutesPerDay) * MinutesPerDay + Wake;
		if (LastWake > From)
		{
			StartDay(Heat, Data, DayOf(LastWake));
			Report.bNewDay = true;
			Report.Response = DecideResponse(Heat, Data, Report.ResponseLevel);
			if (Report.Response != EResponse::None && Heat.Today.ResponseCount < MaxResponsesPerDay)
			{
				Heat.Today.Responses[Heat.Today.ResponseCount++] = Report.Response;
			}
		}

		Report.Heat = HeatNow(Heat, Data);
		Report.Level = LevelFor(Report.Heat, Data);
		UpdateHighestLevel(Heat, Data);
		return Report;
	}

	float RecordVisitor(FHeat& Heat, const FData& Data, bool bFirstVisit)
	{
		++Heat.Today.Visitors;
		float Added = 0.f;
		if (IsNight(HourOfDay(Heat.Minute), Data.Rules))
		{
			Added += AddMark(Heat, Data, EHeatEvent::VisitorAtNight, EventRowOf(Data, EHeatEvent::VisitorAtNight).HeatAdded);
		}
		if (bFirstVisit)
		{
			Added += AddMark(Heat, Data, EHeatEvent::NewFaceAtDoor, EventRowOf(Data, EHeatEvent::NewFaceAtDoor).HeatAdded);
		}
		const int Limit = Data.Rules.MaxVisitorsPerDay;
		if (Limit > 0 && Heat.Today.Visitors > Limit)
		{
			Added += AddMark(Heat, Data, EHeatEvent::ExtraVisitor, EventRowOf(Data, EHeatEvent::ExtraVisitor).HeatAdded);
		}
		return Added;
	}

	float RecordSale(FHeat& Heat, const FData& Data, bool bUndercoverBuyer)
	{
		float Added = AddMark(Heat, Data, EHeatEvent::SaleAtDoor, EventRowOf(Data, EHeatEvent::SaleAtDoor).HeatAdded);
		if (bUndercoverBuyer)
		{
			Added += AddMark(Heat, Data, EHeatEvent::UndercoverSale, EventRowOf(Data, EHeatEvent::UndercoverSale).HeatAdded);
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
			AddMark(Heat, Data, EHeatEvent::PowerBillSpike, EventRowOf(Data, EHeatEvent::PowerBillSpike).HeatAdded);
			return true;
		}
		return false;
	}

	float RecordEvent(FHeat& Heat, const FData& Data, EHeatEvent Event, float Times)
	{
		const float Scale = Clamp(Times, 0.f, 1000.f);
		return AddMark(Heat, Data, Event, EventRowOf(Data, Event).HeatAdded * Scale);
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
		bool Used[EventCount] = {};
		int Written = 0;
		while (Out != nullptr && Written < MaxCount)
		{
			int Best = -1;
			for (int Index = 0; Index < EventCount; ++Index)
			{
				if (!Used[Index] && Split.ByEvent[Index] > 0.f && (Best < 0 || Split.ByEvent[Index] > Split.ByEvent[Best]))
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
