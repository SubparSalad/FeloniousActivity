// The crew. See CrewModel.h for how it works.

#include "Crew/CrewModel.h"

#include <algorithm>
#include <cmath>

namespace CrewSim
{
	namespace
	{
		inline constexpr float MaxTrait = 100.f; // loyalty, nerve, reliability and honesty run 0 to this
		inline constexpr std::uint8_t WeekdaysMondayToFriday = 0x1F;
		inline constexpr std::uint8_t AllWeekdays = 0x7F;
		inline constexpr std::uint8_t AllPlayers = (1u << MaxPlayers) - 1u;
		inline constexpr FCents CentsPerDollar = 100;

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

		FMinute FloorDiv(FMinute Value, FMinute By)
		{
			const FMinute Quotient = Value / By;
			return (Value % By != 0 && Value < 0) ? Quotient - 1 : Quotient;
		}

		// splitmix64, as in the heat model and the case file: a save stores one number
		// per person, and a reload can't re-roll anyone.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		// 0 up to (not including) 1.
		float RandomShare(FWorker& Worker)
		{
			return static_cast<float>(NextRandom(Worker.RandomState) >> 40) / 16777216.f;
		}

		bool Roll(FWorker& Worker, float Chance)
		{
			return RandomShare(Worker) < Chance;
		}

		// A trait as a share: 0 for none, 1 for all of it.
		float Trait(float Value)
		{
			return Clamp(Value, 0.f, MaxTrait) / MaxTrait;
		}

		float PercentShare(float Percent)
		{
			return Clamp(Percent, 0.f, 100.f) / 100.f;
		}

		const FRoleRow& RowOf(const FData& Data, ERole Role)
		{
			static const FRoleRow Missing{};
			const int Index = static_cast<int>(Role);
			return Index >= 0 && Index < RoleCount ? Data.Roles[Index] : Missing;
		}

		const FHireRow& HireOf(const FData& Data, int Hire)
		{
			static const FHireRow Missing{};
			return Hire >= 0 && Hire < ClampInt(Data.HireCount, 0, MaxHires) ? Data.Hires[Hire] : Missing;
		}

		// Weekday (0 is Monday) of the day that starts at or before Minute.
		int WeekdayAt(const FRules& Rules, FMinute Minute)
		{
			const FMinute Day = FloorDiv(Minute, MinutesPerDay) + Rules.StartDayOfWeek;
			return static_cast<int>(Day - FloorDiv(Day, DaysPerWeek) * DaysPerWeek);
		}

		int HourAt(FMinute Minute)
		{
			return HeatSim::HourOfDay(Minute);
		}

		bool IsNight(const FRules& Rules, int Hour)
		{
			return Rules.NightStartHour > Rules.NightEndHour ? Hour >= Rules.NightStartHour || Hour < Rules.NightEndHour
				: Hour >= Rules.NightStartHour && Hour < Rules.NightEndHour;
		}

		bool OnCrew(const FWorker& Worker)
		{
			return Worker.Status == EStatus::Working || Worker.Status == EStatus::Held;
		}

		FWorker* Find(FCrew& Crew, int Id)
		{
			for (FWorker& Worker : Crew.Workers)
			{
				if (Id > 0 && Worker.Id == Id && Worker.Status != EStatus::None)
				{
					return &Worker;
				}
			}
			return nullptr;
		}

		// The state a call needs a worker to be in: the shared start of every call
		// about one person.
		EResult Check(FCrew& Crew, const FData& Data, int Id, EStatus Wanted, FWorker*& OutWorker)
		{
			OutWorker = nullptr;
			if (!Data.Rules.bEnabled)
			{
				return EResult::Off;
			}
			OutWorker = Find(Crew, Id);
			if (OutWorker == nullptr)
			{
				return EResult::NoSuchWorker;
			}
			return OutWorker->Status == Wanted ? EResult::Done : EResult::NotNow;
		}

		const FWorker* ManagerOf(const FCrew& Crew)
		{
			for (const FWorker& Worker : Crew.Workers)
			{
				if (Worker.Status == EStatus::Working && Worker.Role == ERole::Manager)
				{
					return &Worker;
				}
			}
			return nullptr;
		}

		// Somebody does their job for a day from the hour each of their shifts begins. A
		// shift counts here as it does for pay: on a day they work, and begun since their
		// hours were last set.
		bool AtWork(const FCrew& Crew, const FData& Data, const FWorker& Worker)
		{
			const FMinute Today = FloorDiv(Crew.Minute, MinutesPerDay) * MinutesPerDay;
			FMinute Start = Today + static_cast<FMinute>(Worker.ShiftStartHour) * MinutesPerHour;
			Start -= Start > Crew.Minute ? MinutesPerDay : 0; // the last time their shift's hour struck
			return Start >= Worker.AvailableFrom && (Worker.WorkDays >> WeekdayAt(Data.Rules, Start) & 1) != 0;
		}

		// The manager, on a day they work. Holding the job is not doing it: a manager
		// with no shifts costs nothing, so they watch nobody and hire nobody.
		const FWorker* ManagerWorking(const FCrew& Crew, const FData& Data)
		{
			const FWorker* Manager = ManagerOf(Crew);
			return Manager != nullptr && AtWork(Crew, Data, *Manager) ? Manager : nullptr;
		}

		// Paid so far under what they'd ask that they mind: the gap a raise is asked for.
		bool PaidUnderWorth(const FData& Data, const FWorker& Worker)
		{
			return static_cast<double>(Worker.Wage) * (1.0 + static_cast<double>(PercentShare(Data.Rules.RaiseAskPercent)))
				< static_cast<double>(AskedWage(Data, Worker));
		}

		// Something happened to someone's loyalty, and the others may have seen it.
		// A pay cut hurts at once: its share of the PayCut row, and at least what a raise
		// earns, so cutting a wage and putting it back is never a way to be liked.
		void CutPay(const FData& Data, FWorker& Worker, FCents NewWage)
		{
			const FLoyaltyRow& Cut = Data.Loyalty[static_cast<int>(ELoyalty::PayCut)];
			const FLoyaltyRow& Raise = Data.Loyalty[static_cast<int>(ELoyalty::RaiseGiven)];
			if (Cut.bActive)
			{
				const float Share = 1.f - static_cast<float>(static_cast<double>(NewWage) / static_cast<double>(Worker.Wage));
				const float Change = std::min(Cut.Change * Share, Raise.bActive ? -Raise.Change : 0.f);
				Worker.Loyalty = Clamp(Worker.Loyalty + Change, 0.f, MaxTrait);
			}
		}

		void ChangeLoyalty(FCrew& Crew, const FData& Data, FWorker& Worker, ELoyalty What)
		{
			const FLoyaltyRow& Row = Data.Loyalty[static_cast<int>(What)];
			if (!Row.bActive)
			{
				return;
			}
			Worker.Loyalty = Clamp(Worker.Loyalty + Row.Change, 0.f, MaxTrait);
			for (FWorker& Other : Crew.Workers)
			{
				if (OnCrew(Other) && Other.Id != Worker.Id)
				{
					Other.Loyalty = Clamp(Other.Loyalty + Row.SeenByCrew, 0.f, MaxTrait);
				}
			}
		}

		FEvent EventFor(const FCrew& Crew, const FWorker& Worker, EEvent Type)
		{
			FEvent Event;
			Event.Type = Type;
			Event.Minute = Crew.Minute;
			Event.Worker = Worker.Id;
			Event.Role = Worker.Role;
			Event.Post = Worker.Post;
			return Event;
		}

		FSignal SignalFor(const FCrew& Crew, const FData& Data, const FWorker& Worker, ESignal Type)
		{
			FSignal Signal;
			Signal.Signal = Type;
			Signal.Minute = Crew.Minute;
			Signal.Worker = Worker.Id;
			Signal.Post = Worker.Post;
			Signal.Met = Worker.Met;
			Signal.bInside = RowOf(Data, Worker.Role).bInside;
			Signal.bOnPayroll = Worker.bOnPayroll;
			return Signal;
		}

		void SendHeat(const FCrew& Crew, const FWorker& Worker, HeatSim::EHeatEvent Heat, FEvents& OutEvents)
		{
			FEvent Event = EventFor(Crew, Worker, EEvent::Noticed);
			Event.HeatEvent = static_cast<int>(Heat);
			Event.HeatTimes = 1.f;
			OutEvents.push_back(Event);
		}

		// Practice needed to stand at the start of a level.
		float XpAtLevel(const FSkillCurve& Curve, int Level)
		{
			float Total = 0.f;
			float Step = Curve.XpFirstLevel;
			for (int At = 0; At < Level; ++At)
			{
				Total += Step;
				Step *= Curve.XpGrowth;
			}
			return Total;
		}

		void AddXp(const FData& Data, FWorker& Worker, float Xp)
		{
			// Nobody practices past their own top level.
			const float Most = XpAtLevel(Data.Skill, ClampInt(Worker.MaxSkill, 0, Data.Skill.MaxLevel));
			Worker.Xp = Clamp(Worker.Xp + Clamp(Xp, 0.f, 1.0e6f), 0.f, Most);
		}

		// What's left of a mistake or a stop's chance at this skill.
		float CareShare(const FData& Data, const FWorker& Worker)
		{
			return 1.f - PercentShare(Data.Rules.CarePerLevelPercent * static_cast<float>(SkillLevel(Data, Worker)));
		}

		void Leave(FCrew& Crew, const FData& Data, FWorker& Worker, ELeft Why, bool bAngry, FEvents& OutEvents)
		{
			Worker.Status = EStatus::Gone;
			Worker.Left = Why;
			Worker.LeftAt = Crew.Minute;
			Worker.bAngry = bAngry && Data.Rules.AngryDays > 0;
			FEvent Event = EventFor(Crew, Worker, EEvent::Left);
			Event.Reason = Why;
			OutEvents.push_back(Event);
		}

		// Someone is angry when they leave disliking the player, or unpaid.
		bool LeavesAngry(const FData& Data, const FWorker& Worker)
		{
			return Worker.Loyalty < Data.Rules.AngryBelowLoyalty || Worker.Due + Worker.Earned > 0;
		}

		void TakeIntoCustody(FCrew& Crew, const FData& Data, FWorker& Worker, int HeldDays, float Grams, FEvents& OutEvents,
			FSignals& OutSignals)
		{
			const int Days = HeldDays > 0 ? HeldDays : Data.Rules.HeldDays;
			Worker.Status = EStatus::Held;
			Worker.HeldUntil = Crew.Minute + static_cast<FMinute>(Days) * MinutesPerDay;
			Worker.bLawyer = false;
			FEvent Event = EventFor(Crew, Worker, EEvent::Arrested);
			Event.Amount = Clamp(Grams, 0.f, 1.0e6f);
			OutEvents.push_back(Event);
			FSignal Signal = SignalFor(Crew, Data, Worker, ESignal::CrewArrested);
			Signal.Grams = Event.Amount;
			OutSignals.push_back(Signal);
		}

		void Release(FCrew& Crew, FWorker& Worker, bool bEarly, FEvents& OutEvents)
		{
			Worker.Status = EStatus::Working;
			Worker.AvailableFrom = Crew.Minute;
			Worker.HeldUntil = 0;
			Worker.bLawyer = false;
			FEvent Event = EventFor(Crew, Worker, EEvent::Released);
			Event.bEarly = bEarly;
			OutEvents.push_back(Event);
		}

		// What a shift gets wrong, picked by weight from the role's own mistakes and
		// the ones anyone makes. -1 if there are none.
		int PickMistake(const FData& Data, FWorker& Worker)
		{
			const int Role = static_cast<int>(Worker.Role);
			const int Count = ClampInt(Data.MistakeCount, 0, MaxMistakes);
			const auto Weight = [&Data, Role](int Index)
			{
				const FMistakeRow& Row = Data.Mistakes[Index];
				return Row.bActive && (Row.Role == Role || Row.Role == AnyRole) ? Clamp(Row.Weight, 0.f, 1000.f) : 0.f;
			};
			float Total = 0.f;
			for (int Index = 0; Index < Count; ++Index)
			{
				Total += Weight(Index);
			}
			float At = RandomShare(Worker) * Total;
			int Last = -1;
			for (int Index = 0; Index < Count; ++Index)
			{
				const float Here = Weight(Index);
				if (Here <= 0.f)
				{
					continue;
				}
				Last = Index;
				At -= Here;
				if (At < 0.f)
				{
					break;
				}
			}
			return Last;
		}

		// How fast work goes while the boss is away, as a share.
		float AwaySpeed(const FCrew& Crew, const FData& Data)
		{
			if (!Crew.bBossAway)
			{
				return 1.f;
			}
			float Percent = Data.Rules.AwaySpeedPercent;
			if (const FWorker* Manager = ManagerWorking(Crew, Data))
			{
				Percent += Data.Rules.ManagerSpeedPerLevelPercent * static_cast<float>(SkillLevel(Data, *Manager));
			}
			return PercentShare(Percent);
		}

		int QuietWorkersAt(const FCrew& Crew, const FData& Data, std::uint32_t Post)
		{
			for (const FPlace& Place : Crew.Places)
			{
				if (Place.QuietWorkers >= 0 && Place.Post == Post)
				{
					return Place.QuietWorkers;
				}
			}
			return Data.Rules.QuietWorkersPerPost;
		}

		// People come and go: past the quiet number for a place, and at night,
		// somebody notices.
		void ComeAndGo(const FCrew& Crew, const FData& Data, const FWorker& Worker, FMinute Start, FEvents& OutEvents)
		{
			const int Weekday = WeekdayAt(Data.Rules, Start);
			int Before = 0;
			for (const FWorker& Other : Crew.Workers)
			{
				if (Other.Id == Worker.Id)
				{
					break;
				}
				const bool bSameDay = Other.Status == EStatus::Working && Other.Post == Worker.Post && RowOf(Data, Other.Role).bInside
					&& (Other.WorkDays >> Weekday & 1) != 0;
				Before += bSameDay ? 1 : 0;
			}
			if (Before >= QuietWorkersAt(Crew, Data, Worker.Post))
			{
				SendHeat(Crew, Worker, HeatSim::EHeatEvent::ExtraVisitor, OutEvents);
			}
			// The hour they left counts as the hour before the shift's end, so a
			// shift that ends as night begins is still an evening walk home.
			if (IsNight(Data.Rules, HourAt(Start)) || IsNight(Data.Rules, HourAt(Crew.Minute - MinutesPerHour)))
			{
				SendHeat(Crew, Worker, HeatSim::EHeatEvent::VisitorAtNight, OutEvents);
			}
		}

		// One person's shift, worked out as it ends.
		void WorkShift(FCrew& Crew, const FData& Data, FWorker& Worker, FMinute Start, FEvents& OutEvents, FSignals& OutSignals)
		{
			const FRules& Rules = Data.Rules;
			const FRoleRow& Role = RowOf(Data, Worker.Role);
			if (Roll(Worker, (1.f - Trait(Worker.Reliability)) * Clamp(Rules.NoShowMaxChance, 0.f, 1.f)))
			{
				OutEvents.push_back(EventFor(Crew, Worker, EEvent::NoShow));
				return;
			}
			++Worker.ShiftsThisWeek;
			Worker.Earned += Worker.Wage;
			const bool bTired = Worker.ShiftsThisWeek > Rules.TiredAfterShifts;
			if (bTired)
			{
				ChangeLoyalty(Crew, Data, Worker, ELoyalty::Overworked);
			}

			// The work. No two days are alike: a tenth either way.
			const float Speed = 1.f + PercentShare(Role.SpeedPerLevelPercent) * static_cast<float>(SkillLevel(Data, Worker));
			float Done = Role.WorkPerShift * Speed * (0.9f + 0.2f * RandomShare(Worker)) * AwaySpeed(Crew, Data);
			if (Worker.WorkWaiting >= 0.f)
			{
				Done = Done < Worker.WorkWaiting ? Done : Worker.WorkWaiting;
				Worker.WorkWaiting -= Done;
			}
			Done = Clamp(Done, 0.f, 1.0e9f);

			FEvent Shift = EventFor(Crew, Worker, EEvent::ShiftDone);
			Shift.Amount = Done;
			Shift.Lost = Done * PercentShare(Role.NormalLossPercent) * 2.f * RandomShare(Worker);

			// Taking some for themselves. An officer never does.
			float SkimChance = Clamp(Rules.SkimChancePerShift, 0.f, 1.f) * (1.f - Trait(Worker.Honesty)) * (1.f - 0.5f * Trait(Worker.Loyalty));
			SkimChance *= Worker.DaysLate > Rules.PayGraceDays ? Rules.OwedSkimTimes : 1.f;
			SkimChance *= Crew.bBossAway ? Rules.AwaySkimTimes : 1.f;
			SkimChance *= Worker.Role != ERole::Manager && ManagerWorking(Crew, Data) != nullptr ? Rules.ManagerSkimShare : 1.f;
			if (Roll(Worker, SkimChance) && !Worker.bUndercover)
			{
				const float Taken = Done * PercentShare(Role.SkimMaxPercent) * (0.3f + 0.7f * RandomShare(Worker));
				Worker.Skimmed += Taken;
				Shift.Lost += Taken;
			}

			// Mistakes: fewer with skill, more when tired. An officer is careful.
			const float MistakeChance = Role.MistakeChance * CareShare(Data, Worker) * (bTired ? Rules.TiredMistakeTimes : 1.f);
			if (Roll(Worker, MistakeChance) && !Worker.bUndercover)
			{
				const int Index = PickMistake(Data, Worker);
				if (Index >= 0)
				{
					const FMistakeRow& Row = Data.Mistakes[Index];
					FEvent Mistake = EventFor(Crew, Worker, EEvent::Mistake);
					Mistake.Mistake = Index;
					// It spoils a share of what was left.
					Mistake.Lost = (Done - Shift.Lost) * PercentShare(Row.LostPercent);
					Mistake.HeatEvent = Row.HeatEvent;
					Mistake.HeatTimes = Row.HeatEvent >= 0 ? Row.HeatTimes : 0.f;
					OutEvents.push_back(Mistake);
					Shift.Lost += Mistake.Lost;
				}
			}
			Shift.Lost = Clamp(Shift.Lost, 0.f, Done);
			Worker.Handled += Done;
			Worker.Short += Shift.Lost;
			OutEvents.push_back(Shift);

			AddXp(Data, Worker, Rules.XpPerShift);
			if (Worker.Knows < Role.KnowsMax)
			{
				Worker.Knows = Clamp(Worker.Knows + Role.KnowsPerShift, 0.f, Role.KnowsMax);
			}
			if (Role.bInside)
			{
				ComeAndGo(Crew, Data, Worker, Start, OutEvents);
			}
			// Out on the street, police may stop them on the way home.
			const float Pressure = Clamp(Crew.PolicePressure, 0.f, 1.f);
			if (Roll(Worker, Role.StopChance * CareShare(Data, Worker) * (1.f + Pressure * Rules.StopPressureTimes)) && !Worker.bUndercover)
			{
				TakeIntoCustody(Crew, Data, Worker, 0, Role.CarryGrams, OutEvents, OutSignals);
			}
		}

		// Wages fall due, raises are asked for, and a week of being seen together ends.
		void Payday(FCrew& Crew, const FData& Data, FWorker& Worker, FEvents& OutEvents, FSignals& OutSignals)
		{
			const FRules& Rules = Data.Rules;
			const bool bWorked = Worker.ShiftsThisWeek > 0;
			Worker.ShiftsThisWeek = 0;
			if (Worker.Earned > 0 || bWorked || Worker.bCashForWeek)
			{
				// The week closes. Cash in wages still owed stays with them.
				Worker.bCashForDue = (Worker.Due > 0 && Worker.bCashForDue) || Worker.bCashForWeek;
				Worker.bCashForWeek = false;
			}
			if (Worker.Earned > 0)
			{
				Worker.DaysLate = Worker.Due > 0 ? Worker.DaysLate : 0;
				Worker.Due += Worker.Earned;
				Worker.Earned = 0;
				FEvent Event = EventFor(Crew, Worker, EEvent::Payday);
				Event.Cents = Worker.Due;
				OutEvents.push_back(Event);
			}
			else if (bWorked && Worker.Due == 0)
			{
				ChangeLoyalty(Crew, Data, Worker, ELoyalty::PaidOnTime); // paid as they went
				Worker.bOnPayroll = !Worker.bCashForDue;
			}

			// Loyalty settles back toward who they are.
			const float Drift = Clamp(Rules.LoyaltyDriftPerWeek, 0.f, MaxTrait);
			const float Gap = Worker.BaseLoyalty - Worker.Loyalty;
			Worker.Loyalty = Clamp(Worker.Loyalty + Clamp(Gap, -Drift, Drift), 0.f, MaxTrait);

			const FCents Worth = AskedWage(Data, Worker);
			if (PaidUnderWorth(Data, Worker))
			{
				if (Worker.Asking > 0)
				{
					ChangeLoyalty(Crew, Data, Worker, ELoyalty::Underpaid);
				}
				if (Worth != Worker.Asking)
				{
					Worker.Asking = Worth;
					FEvent Event = EventFor(Crew, Worker, EEvent::AsksForRaise);
					Event.Cents = Worth;
					OutEvents.push_back(Event);
				}
			}
			else
			{
				Worker.Asking = 0; // close enough
			}
			if (bWorked && Worker.Met != 0)
			{
				OutSignals.push_back(SignalFor(Crew, Data, Worker, ESignal::SeenWithYou));
			}
		}

		void SendKnowledge(const FCrew& Crew, const FData& Data, const FWorker& Worker, ESignal Type, FSignals& OutSignals)
		{
			if (!(Worker.Knows > 0.f))
			{
				return; // nothing to tell yet
			}
			FSignal Signal = SignalFor(Crew, Data, Worker, Type);
			Signal.Size = Worker.Knows;
			OutSignals.push_back(Signal);
		}

		void NightWorking(FCrew& Crew, const FData& Data, FWorker& Worker, FEvents& OutEvents, FSignals& OutSignals)
		{
			const FRules& Rules = Data.Rules;
			if (Worker.Due > 0)
			{
				++Worker.DaysLate;
				if (Worker.DaysLate == Rules.PayGraceDays + 1)
				{
					ChangeLoyalty(Crew, Data, Worker, ELoyalty::MissedPayday);
					Worker.bOnPayroll = false; // a job that doesn't pay is no job
					FEvent Event = EventFor(Crew, Worker, EEvent::MissedPayday);
					Event.Cents = Worker.Due;
					OutEvents.push_back(Event);
				}
				else if (Worker.DaysLate > Rules.PayGraceDays)
				{
					ChangeLoyalty(Crew, Data, Worker, ELoyalty::StillOwed);
				}
			}
			if ((Worker.bInformant || Worker.bUndercover) && Crew.Minute >= Worker.NextReportAt)
			{
				SendKnowledge(Crew, Data, Worker, ESignal::CrewTalked, OutSignals);
				Worker.NextReportAt = Crew.Minute + static_cast<FMinute>(Rules.InformantReportDays) * MinutesPerDay;
			}
			if (Worker.bUndercover)
			{
				return; // an officer never quits and never gossips
			}
			const float Cold = 1.f - Trait(Worker.Loyalty);
			const float Talk = Rules.TalkChancePerDay * Worker.Knows * Cold * Cold * (Worker.bOnPayroll ? 1.f : Rules.CashTalkTimes);
			if (Roll(Worker, Talk))
			{
				SendKnowledge(Crew, Data, Worker, ESignal::CrewTipped, OutSignals);
			}
			const float Pressure = Clamp(Crew.PolicePressure, 0.f, 1.f);
			if (Roll(Worker, Rules.ScaredQuitChancePerDay * Pressure * (1.f - Trait(Worker.Nerve))))
			{
				Leave(Crew, Data, Worker, ELeft::Scared, LeavesAngry(Data, Worker), OutEvents);
			}
			else if (Worker.Loyalty < Rules.QuitBelowLoyalty && Roll(Worker, Rules.QuitChancePerDay))
			{
				Leave(Crew, Data, Worker, ELeft::Quit, LeavesAngry(Data, Worker), OutEvents);
			}
		}

		void NightHeld(FCrew& Crew, const FData& Data, FWorker& Worker, FEvents& OutEvents, FSignals& OutSignals)
		{
			const FRules& Rules = Data.Rules;
			// Nerve halves the chance at best. Loyalty is what keeps people quiet.
			const float Flip = Rules.FlipChancePerDay * (1.f - Trait(Worker.Loyalty)) * (1.f - 0.5f * Trait(Worker.Nerve))
				* (Worker.bLawyer ? Rules.LawyerFlipShare : 1.f);
			if (!Worker.bInformant && !Worker.bUndercover && Roll(Worker, Flip))
			{
				Worker.bInformant = true;
				SendKnowledge(Crew, Data, Worker, ESignal::CrewTalked, OutSignals);
				Worker.NextReportAt = Crew.Minute + static_cast<FMinute>(Rules.InformantReportDays) * MinutesPerDay;
				Release(Crew, Worker, true, OutEvents);
				return;
			}
			// Some people come back early because nothing stuck, so an early return
			// is a reason to wonder and never proof.
			if (Roll(Worker, Rules.DroppedChancePerDay))
			{
				Release(Crew, Worker, true, OutEvents);
				return;
			}
			if (Crew.Minute >= Worker.HeldUntil)
			{
				if (!Worker.bLawyer)
				{
					ChangeLoyalty(Crew, Data, Worker, ELoyalty::LeftInside);
				}
				Release(Crew, Worker, false, OutEvents);
			}
		}

		void NightGone(FCrew& Crew, const FData& Data, FWorker& Worker, FSignals& OutSignals)
		{
			const FRules& Rules = Data.Rules;
			if (Worker.bAngry && Roll(Worker, Rules.TalkChancePerDay * Rules.AngryTalkTimes * Worker.Knows * Clamp(1.5f - Trait(Worker.Loyalty), 0.f, 1.f)))
			{
				SendKnowledge(Crew, Data, Worker, ESignal::CrewTipped, OutSignals);
				Worker.bAngry = false; // said what they had to say
			}
			if (!Worker.bAngry || Crew.Minute >= Worker.LeftAt + static_cast<FMinute>(Rules.AngryDays) * MinutesPerDay)
			{
				Worker = FWorker{};
			}
		}

		// The shift, if any, that this person finishes exactly now. Returns its start, or -1.
		FMinute ShiftEndingNow(const FCrew& Crew, const FData& Data, const FWorker& Worker)
		{
			const FRoleRow& Role = RowOf(Data, Worker.Role);
			const FMinute Start = Crew.Minute - static_cast<FMinute>(Role.ShiftHours) * MinutesPerHour;
			const bool bTheirs = Start >= Worker.AvailableFrom && HourAt(Start) == Worker.ShiftStartHour
				&& (Worker.WorkDays >> WeekdayAt(Data.Rules, Start) & 1) != 0;
			return bTheirs ? Start : -1;
		}

		// One hour struck.
		void RunHour(FCrew& Crew, const FData& Data, FEvents& OutEvents, FSignals& OutSignals)
		{
			const int Hour = HourAt(Crew.Minute);
			const bool bPayday = Hour == Data.Rules.PayHour && WeekdayAt(Data.Rules, Crew.Minute) == Data.Rules.PayDay;
			for (FWorker& Worker : Crew.Workers)
			{
				if (Worker.Status == EStatus::Working)
				{
					const FMinute Start = ShiftEndingNow(Crew, Data, Worker);
					if (Start >= 0)
					{
						WorkShift(Crew, Data, Worker, Start, OutEvents, OutSignals);
					}
				}
			}
			for (FWorker& Worker : Crew.Workers)
			{
				if (bPayday && Worker.Status == EStatus::Working)
				{
					Payday(Crew, Data, Worker, OutEvents, OutSignals);
				}
				else if (bPayday && Worker.Status == EStatus::Held)
				{
					if (Worker.Earned == 0 && (Worker.ShiftsThisWeek > 0 || Worker.bCashForWeek))
					{
						Worker.bCashForDue = Worker.bCashForWeek; // that week was paid ahead, so how it was paid stays with it
						Worker.bCashForWeek = false;
						Worker.bOnPayroll = !Worker.bCashForDue;
					}
					Worker.ShiftsThisWeek = 0; // their wages wait until they're out, but the week is over for them too
				}
			}
			for (FWorker& Worker : Crew.Workers)
			{
				if (Hour != 0)
				{
					break;
				}
				if (Worker.Status == EStatus::Working)
				{
					NightWorking(Crew, Data, Worker, OutEvents, OutSignals);
				}
				else if (Worker.Status == EStatus::Held)
				{
					NightHeld(Crew, Data, Worker, OutEvents, OutSignals);
				}
				else if (Worker.Status == EStatus::Gone)
				{
					NightGone(Crew, Data, Worker, OutSignals);
				}
			}
		}

		float StartingXp(const FData& Data, const FHireRow& Row)
		{
			return XpAtLevel(Data.Skill, ClampInt(Row.SkillLevel, 0, Data.Skill.MaxLevel));
		}

		// A free slot, or the one whose person has been gone the longest.
		FWorker* FreeSlot(FCrew& Crew)
		{
			FWorker* Oldest = nullptr;
			for (FWorker& Worker : Crew.Workers)
			{
				if (Worker.Status == EStatus::None)
				{
					return &Worker;
				}
				if (Worker.Status == EStatus::Gone && (Oldest == nullptr || Worker.LeftAt < Oldest->LeftAt))
				{
					Oldest = &Worker;
				}
			}
			return Oldest;
		}
	}

	FCrew NewCrew(const FData& Data, std::uint64_t Seed, FMinute Minute)
	{
		FCrew Crew;
		if (Data.Rules.bEnabled)
		{
			Crew.Seed = Seed;
			Crew.Minute = Minute;
		}
		return Crew;
	}

	EResult Hire(FCrew& Crew, const FData& Data, int HireRow, std::uint8_t Players, std::uint32_t Post, FCents UpFront, int& OutWorker)
	{
		OutWorker = 0;
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		const FHireRow& Row = HireOf(Data, HireRow);
		const FRoleRow& Role = RowOf(Data, Row.Role);
		if (!Row.bActive || !Role.bActive || Role.bPromotionOnly || Row.Age < 18)
		{
			return EResult::NoSuchHire;
		}
		const std::uint64_t Bit = std::uint64_t{ 1 } << HireRow;
		if (!Row.bRepeats && (Crew.HiredOnce & Bit) != 0)
		{
			return EResult::AlreadyHired;
		}
		if (CrewSize(Crew) >= Data.Rules.MaxCrew)
		{
			return EResult::CrewFull;
		}
		const std::uint8_t Met = static_cast<std::uint8_t>(Players & AllPlayers);
		if (Met == 0 && !ManagerAtWork(Crew, Data))
		{
			return EResult::NobodyToHire;
		}
		FWorker* Slot = FreeSlot(Crew);
		if (Slot == nullptr)
		{
			return EResult::CrewFull;
		}
		if (UpFront < PayToStart(Data, HireRow))
		{
			return EResult::BadAmount;
		}

		FWorker Worker;
		Worker.Id = Crew.NextId++;
		Worker.Hire = HireRow;
		Worker.Role = Row.Role;
		Worker.Status = EStatus::Working;
		Worker.RandomState = Crew.Seed ^ (static_cast<std::uint64_t>(Worker.Id) * 0xD6E8FEB86659FD93ull);
		Worker.Post = Post;
		Worker.AvailableFrom = Crew.Minute;
		Worker.ShiftStartHour = Role.ShiftStartHour;
		Worker.WorkDays = WeekdaysMondayToFriday;
		Worker.MaxSkill = Row.MaxSkill;
		Worker.Xp = StartingXp(Data, Row);
		const auto Vary = [&Worker, &Row](float Middle)
		{
			const float Offset = (2.f * RandomShare(Worker) - 1.f) * Clamp(Row.Spread, 0.f, MaxTrait);
			return Clamp(Middle + Offset, 0.f, MaxTrait);
		};
		Worker.Loyalty = Vary(Row.Loyalty);
		Worker.BaseLoyalty = Worker.Loyalty;
		Worker.Nerve = Vary(Row.Nerve);
		Worker.Reliability = Vary(Row.Reliability);
		Worker.Honesty = Vary(Row.Honesty);
		Worker.Met = Met;
		Worker.bUndercover = Row.bUndercover;
		Worker.NextReportAt = Crew.Minute + static_cast<FMinute>(Data.Rules.InformantReportDays) * MinutesPerDay;
		Worker.Wage = AskedWage(Data, Worker);
		if (!Row.bRepeats)
		{
			Crew.HiredOnce |= Bit;
		}
		*Slot = Worker;
		OutWorker = Worker.Id;
		return EResult::Done;
	}

	FCents PayToStart(const FData& Data, int HireRow)
	{
		const FHireRow& Row = HireOf(Data, HireRow);
		FWorker Somebody;
		Somebody.Hire = HireRow;
		Somebody.Role = Row.Role;
		Somebody.MaxSkill = Row.MaxSkill;
		Somebody.Xp = StartingXp(Data, Row);
		return AskedWage(Data, Somebody) * Data.Rules.TiredAfterShifts;
	}

	EResult Fire(FCrew& Crew, const FData& Data, int Worker, FCents Severance, FEvents& OutEvents)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (Severance < 0)
		{
			return EResult::BadAmount;
		}
		const bool bUnpaid = Found->Due + Found->Earned > 0;
		const bool bSoftened = Severance >= FullSeverance(Data, *Found);
		ChangeLoyalty(Crew, Data, *Found, ELoyalty::Fired);
		Leave(Crew, Data, *Found, ELeft::Fired, bUnpaid || (!bSoftened && LeavesAngry(Data, *Found)), OutEvents);
		return EResult::Done;
	}

	EResult Promote(FCrew& Crew, const FData& Data, int Worker)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		const FRoleRow& Manager = RowOf(Data, ERole::Manager);
		if (!Manager.bActive || HasManager(Crew))
		{
			return EResult::NotNow; // one manager at a time
		}
		if (SkillLevel(Data, *Found) < Data.Rules.PromoteAtLevel)
		{
			return EResult::NotReady;
		}
		if (RowOf(Data, Found->Role).Skill != Manager.Skill)
		{
			Found->Xp = 0.f;
		}
		Found->Role = ERole::Manager;
		Found->ShiftStartHour = Manager.ShiftStartHour;
		Found->AvailableFrom = Crew.Minute;
		Found->WorkWaiting = -1.f;
		Found->Handled = 0.f;
		Found->Short = 0.f;
		Found->Asking = 0;
		const FCents Worth = AskedWage(Data, *Found);
		Found->Wage = Found->Wage > Worth ? Found->Wage : Worth;
		ChangeLoyalty(Crew, Data, *Found, ELoyalty::Promoted);
		return EResult::Done;
	}

	EResult SetWage(FCrew& Crew, const FData& Data, int Worker, FCents PerShift)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (PerShift <= 0 || PerShift > 100000 * CentsPerDollar)
		{
			return EResult::BadAmount;
		}
		const bool bCut = PerShift < Found->Wage;
		const bool bWasUnderWorth = PaidUnderWorth(Data, *Found);
		if (bCut)
		{
			CutPay(Data, *Found, PerShift);
		}
		Found->Wage = PerShift;
		if (Found->Asking > 0 && PerShift >= Found->Asking)
		{
			Found->Asking = 0;
			ChangeLoyalty(Crew, Data, *Found, ELoyalty::RaiseGiven);
		}
		else if (bCut && Found->Asking == 0 && !bWasUnderWorth && PaidUnderWorth(Data, *Found))
		{
			// Cut to less than they're worth, they mind it now, and for two weeks at once:
			// this one, and the one in which they ask again, since asking costs nothing.
			// Without this a raise given and taken back was better than no raise at all:
			// glad of it once, and every payday after they asked as if for the first time.
			// Only the cut that takes them under counts, so a wage lowered in steps pays this once.
			ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
			ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
		}
		return EResult::Done;
	}

	EResult SetSchedule(FCrew& Crew, const FData& Data, int Worker, int ShiftStartHour, std::uint8_t WorkDays)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (ShiftStartHour < 0 || ShiftStartHour >= HeatSim::HoursPerDay || (WorkDays & ~AllWeekdays) != 0)
		{
			return EResult::BadAmount;
		}
		// A shift under way goes on if the new schedule has it too. Anything else in a
		// new schedule starts with the next shift, so nobody gets today's twice.
		FWorker After = *Found;
		After.ShiftStartHour = ShiftStartHour;
		After.WorkDays = WorkDays;
		const bool bAtWork = OnShift(Crew, Data, *Found);
		const bool bGoesOn = bAtWork && ShiftStartHour == Found->ShiftStartHour && OnShift(Crew, Data, After);
		if (bAtWork && !bGoesOn && Found->Role == ERole::Manager)
		{
			// A shift called off under way is never paid. Everyone else's shift is the work
			// they hand in at its end, so that's fair. A manager's is being there, and the
			// others have had it since it began: their hours change after the shift.
			return EResult::NotNow;
		}
		Found->ShiftStartHour = ShiftStartHour;
		Found->WorkDays = WorkDays;
		if (!bGoesOn)
		{
			Found->AvailableFrom = Crew.Minute;
		}
		return EResult::Done;
	}

	EResult SetPost(FCrew& Crew, const FData& Data, int Worker, std::uint32_t Post)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result == EResult::Done)
		{
			Found->Post = Post;
		}
		return Result;
	}

	EResult SetWork(FCrew& Crew, const FData& Data, int Worker, float Waiting)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (!std::isfinite(Waiting))
		{
			return EResult::BadAmount;
		}
		Found->WorkWaiting = Waiting < 0.f ? -1.f : Waiting;
		return EResult::Done;
	}

	EResult SetQuietWorkers(FCrew& Crew, const FData& Data, std::uint32_t Post, int Workers)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (Workers < 0)
		{
			return EResult::BadAmount;
		}
		FPlace* Free = nullptr;
		for (FPlace& Place : Crew.Places)
		{
			if (Place.QuietWorkers >= 0 && Place.Post == Post)
			{
				Place.QuietWorkers = Workers;
				return EResult::Done;
			}
			if (Place.QuietWorkers < 0 && Free == nullptr)
			{
				Free = &Place;
			}
		}
		if (Free == nullptr)
		{
			return EResult::NotNow; // far more places than the game has
		}
		*Free = FPlace{ Post, Workers };
		return EResult::Done;
	}

	EResult Meet(FCrew& Crew, const FData& Data, int Worker, int Player)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (Player < 0 || Player >= MaxPlayers)
		{
			return EResult::BadAmount;
		}
		Found->Met = static_cast<std::uint8_t>(Found->Met | (1u << Player));
		return EResult::Done;
	}

	EResult Teach(FCrew& Crew, const FData& Data, int Worker, float Xp)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (!(Xp > 0.f) || !std::isfinite(Xp))
		{
			return EResult::BadAmount;
		}
		AddXp(Data, *Found, Xp);
		return EResult::Done;
	}

	EResult HelpOut(FCrew& Crew, const FData& Data, int Worker)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result == EResult::Done)
		{
			ChangeLoyalty(Crew, Data, *Found, ELoyalty::HelpedOut);
		}
		return Result;
	}

	EResult Pay(FCrew& Crew, const FData& Data, int Worker, FCents Cents, EPay How, FCents& OutPaid, FCents& OutTax)
	{
		OutPaid = 0;
		OutTax = 0;
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		// Anyone who is owed can be paid, inside or already gone.
		FWorker* Found = Find(Crew, Worker);
		if (Found == nullptr)
		{
			return EResult::NoSuchWorker;
		}
		const FCents Owed = Found->Due + Found->Earned;
		if (Cents <= 0 || Owed <= 0)
		{
			return EResult::BadAmount;
		}
		OutPaid = Cents < Owed ? Cents : Owed;
		if (How == EPay::Payroll)
		{
			// Rounded up, in hundredths of a percent, so a wage paid in tiny pieces never
			// costs less tax than the same wage paid at once.
			const FCents Rate = static_cast<FCents>(std::llround(static_cast<double>(PercentShare(Data.Rules.PayrollTaxPercent)) * 10000.0));
			OutTax = OutPaid / 10000 * Rate + (OutPaid % 10000 * Rate + 9999) / 10000;
		}
		const bool bWasDue = Found->Due > 0;
		const FCents ToDue = OutPaid < Found->Due ? OutPaid : Found->Due;
		Found->Due -= ToDue;
		Found->Earned -= OutPaid - ToDue;
		// Any envelope money makes it a cash week. Payroll makes a job on paper only once
		// nothing is left due, so one cent of it with the rest held back doesn't.
		if (How == EPay::Cash)
		{
			Found->bCashForDue = Found->bCashForDue || ToDue > 0;
			Found->bCashForWeek = Found->bCashForWeek || OutPaid > ToDue;
			Found->bOnPayroll = false;
		}
		else if (ToDue > 0 && Found->Due == 0)
		{
			Found->bOnPayroll = !Found->bCashForDue && !Found->bCashForWeek;
		}
		if (bWasDue && Found->Due == 0)
		{
			ChangeLoyalty(Crew, Data, *Found, Found->DaysLate > Data.Rules.PayGraceDays ? ELoyalty::PaidUp : ELoyalty::PaidOnTime);
			Found->DaysLate = 0;
		}
		if (Found->Status == EStatus::Gone)
		{
			Found->bAngry = Found->bAngry && LeavesAngry(Data, *Found); // settling up can calm someone who left unpaid
		}
		return EResult::Done;
	}

	FCount CountStock(FCrew& Crew, const FData& Data, int Worker)
	{
		FCount Count;
		FWorker* Found = nullptr;
		Count.Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Count.Result != EResult::Done)
		{
			return Count;
		}
		Count.Handled = Found->Handled;
		Count.Short = Found->Short;
		Count.ShortPercent = Found->Handled > 0.f ? 100.f * Found->Short / Found->Handled : 0.f;
		Count.NormalPercent = RowOf(Data, Found->Role).NormalLossPercent;
		Found->Handled = 0.f;
		Found->Short = 0.f;
		return Count;
	}

	EResult Confront(FCrew& Crew, const FData& Data, int Worker, bool& OutGuilty)
	{
		OutGuilty = false;
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		OutGuilty = Found->Skimmed > 0.f;
		if (OutGuilty)
		{
			Found->Skimmed = 0.f;
			Found->Honesty = Clamp(Found->Honesty + Data.Rules.CaughtHonestyGain, 0.f, MaxTrait);
		}
		ChangeLoyalty(Crew, Data, *Found, OutGuilty ? ELoyalty::CaughtStealing : ELoyalty::WronglyAccused);
		return EResult::Done;
	}

	EResult ArrestWorker(FCrew& Crew, const FData& Data, int Worker, int HeldDays, float Grams, FEvents& OutEvents, FSignals& OutSignals)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (HeldDays < 0 || HeldDays > 3650)
		{
			return EResult::BadAmount;
		}
		TakeIntoCustody(Crew, Data, *Found, HeldDays, Grams, OutEvents, OutSignals);
		return EResult::Done;
	}

	int RaidPost(FCrew& Crew, const FData& Data, std::uint32_t Post, FEvents& OutEvents, FSignals& OutSignals)
	{
		int Taken = 0;
		if (!Data.Rules.bEnabled)
		{
			return Taken;
		}
		for (FWorker& Worker : Crew.Workers)
		{
			if (Worker.Post == Post && OnShift(Crew, Data, Worker) && RowOf(Data, Worker.Role).bInside)
			{
				ChangeLoyalty(Crew, Data, Worker, ELoyalty::RaidAtWork);
				TakeIntoCustody(Crew, Data, Worker, 0, 0.f, OutEvents, OutSignals); // the search counts what was in the room
				++Taken;
			}
		}
		return Taken;
	}

	EResult PostBail(FCrew& Crew, const FData& Data, int Worker, FEvents& OutEvents)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Held, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		ChangeLoyalty(Crew, Data, *Found, ELoyalty::BailedOut);
		Release(Crew, *Found, false, OutEvents);
		return EResult::Done;
	}

	EResult PayLawyer(FCrew& Crew, const FData& Data, int Worker)
	{
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Held, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (Found->bLawyer)
		{
			return EResult::NotNow; // they have one
		}
		Found->bLawyer = true;
		ChangeLoyalty(Crew, Data, *Found, ELoyalty::LawyerPaid);
		return EResult::Done;
	}

	EResult OfferFromRival(FCrew& Crew, const FData& Data, int Worker, FCents PerWeek, bool& OutLeaves, FEvents& OutEvents)
	{
		OutLeaves = false;
		FWorker* Found = nullptr;
		const EResult Result = Check(Crew, Data, Worker, EStatus::Working, Found);
		if (Result != EResult::Done)
		{
			return Result;
		}
		if (PerWeek <= 0)
		{
			return EResult::BadAmount;
		}
		if (Found->bUndercover)
		{
			return EResult::Done; // an officer has no reason to change crews
		}
		int Shifts = 0;
		for (int Day = 0; Day < DaysPerWeek; ++Day)
		{
			Shifts += Found->WorkDays >> Day & 1;
		}
		const double Now = static_cast<double>(Found->Wage) * static_cast<double>(Shifts > 0 ? Shifts : 1);
		const float Doubles = static_cast<float>(std::log2(static_cast<double>(PerWeek) / (Now > 1.0 ? Now : 1.0)));
		// The loyalty it takes to say no, give or take a bad day.
		const float Needed = Data.Rules.PoachBaseLoyalty + Data.Rules.PoachLoyaltyPerDouble * Clamp(Doubles, -10.f, 10.f)
			+ 20.f * (RandomShare(*Found) - 0.5f);
		OutLeaves = Found->Loyalty < Needed;
		if (OutLeaves)
		{
			Leave(Crew, Data, *Found, ELeft::Poached, LeavesAngry(Data, *Found), OutEvents);
		}
		return EResult::Done;
	}

	int BossCaught(FCrew& Crew, const FData& Data, float KeepPercent, FEvents& OutEvents)
	{
		int Gone = 0;
		if (!Data.Rules.bEnabled)
		{
			return Gone;
		}
		const float Keep = PercentShare(KeepPercent);
		for (FWorker& Worker : Crew.Workers)
		{
			if (Worker.Status != EStatus::Working || Worker.bUndercover)
			{
				continue;
			}
			// At loyalty 50 the chance is the table's own, and it moves as far up as
			// down, so the table's number holds for the crew as a whole. 0 stays 0.
			const float Room = Keep < 0.5f ? Keep : 1.f - Keep;
			const float Stays = Keep + (2.f * Trait(Worker.Loyalty) - 1.f) * Room;
			if (!Roll(Worker, Stays))
			{
				Leave(Crew, Data, Worker, ELeft::BossCaught, LeavesAngry(Data, Worker), OutEvents);
				++Gone;
			}
			else if (Keep < 1.f)
			{
				ChangeLoyalty(Crew, Data, Worker, ELoyalty::BossCaught);
			}
		}
		return Gone;
	}

	void AdvanceTo(FCrew& Crew, const FData& Data, FMinute Minute, FEvents& OutEvents, FSignals& OutSignals)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		while (true)
		{
			const FMinute NextHour = (FloorDiv(Crew.Minute, MinutesPerHour) + 1) * MinutesPerHour;
			if (NextHour > Minute)
			{
				break;
			}
			Crew.Minute = NextHour;
			RunHour(Crew, Data, OutEvents, OutSignals);
		}
		Crew.Minute = Minute > Crew.Minute ? Minute : Crew.Minute;
	}

	float ApplyHeat(HeatSim::FHeat& Heat, const HeatSim::FData& HeatData, const FEvents& Events, std::uint32_t Post)
	{
		float Added = 0.f;
		for (const FEvent& Event : Events)
		{
			if (Event.Post == Post && Event.HeatEvent >= 0 && Event.HeatEvent < HeatSim::EventCount && Event.HeatTimes > 0.f)
			{
				Added += HeatSim::RecordEvent(Heat, HeatData, static_cast<HeatSim::EHeatEvent>(Event.HeatEvent), Event.HeatTimes);
			}
		}
		return Added;
	}

	const FWorker* FindWorker(const FCrew& Crew, int Worker)
	{
		for (const FWorker& Found : Crew.Workers)
		{
			if (Worker > 0 && Found.Id == Worker && Found.Status != EStatus::None)
			{
				return &Found;
			}
		}
		return nullptr;
	}

	int SkillLevel(const FData& Data, const FWorker& Worker)
	{
		const int Top = ClampInt(Worker.MaxSkill, 0, Data.Skill.MaxLevel);
		int Level = 0;
		float Needed = 0.f;
		float Step = Data.Skill.XpFirstLevel;
		while (Level < Top)
		{
			Needed += Step;
			if (!(Worker.Xp >= Needed))
			{
				break;
			}
			Step *= Data.Skill.XpGrowth;
			++Level;
		}
		return Level;
	}

	FCents AskedWage(const FData& Data, const FWorker& Worker)
	{
		const double Level = 1.0 + static_cast<double>(PercentShare(Data.Rules.WagePerLevelPercent)) * SkillLevel(Data, Worker);
		const double Person = static_cast<double>(Clamp(HireOf(Data, Worker.Hire).WagePercent, 0.f, 1000.f)) / 100.0;
		const double Cents = static_cast<double>(RowOf(Data, Worker.Role).WagePerShift) * Level * Person;
		// Nobody asks for cents: whole dollars, at least one.
		const FCents Dollars = static_cast<FCents>(std::llround(Cents / static_cast<double>(CentsPerDollar)));
		return (Dollars > 1 ? Dollars : 1) * CentsPerDollar;
	}

	int CrewSize(const FCrew& Crew)
	{
		int Size = 0;
		for (const FWorker& Worker : Crew.Workers)
		{
			Size += OnCrew(Worker) ? 1 : 0;
		}
		return Size;
	}

	bool HasManager(const FCrew& Crew)
	{
		return ManagerOf(Crew) != nullptr;
	}

	bool ManagerAtWork(const FCrew& Crew, const FData& Data)
	{
		return ManagerWorking(Crew, Data) != nullptr;
	}

	FCents FullSeverance(const FData& Data, const FWorker& Worker)
	{
		const FCents Worth = AskedWage(Data, Worker);
		return (Worker.Wage > Worth ? Worker.Wage : Worth) * Data.Rules.TiredAfterShifts;
	}

	bool StateBureauInterested(const FCrew& Crew, const FData& Data)
	{
		return Data.Rules.bEnabled && CrewSize(Crew) >= Data.Rules.StateBureauCrew;
	}

	FCents WeeklyWages(const FCrew& Crew)
	{
		FCents Total = 0;
		for (const FWorker& Worker : Crew.Workers)
		{
			for (int Day = 0; Worker.Status == EStatus::Working && Day < DaysPerWeek; ++Day)
			{
				Total += (Worker.WorkDays >> Day & 1) != 0 ? Worker.Wage : 0;
			}
		}
		return Total;
	}

	float TurfPresence(const FCrew& Crew, const FData& Data, std::uint32_t Post)
	{
		float Total = 0.f;
		for (const FWorker& Worker : Crew.Workers)
		{
			Total += Worker.Status == EStatus::Working && Worker.Post == Post ? RowOf(Data, Worker.Role).TurfPresence : 0.f;
		}
		return Total;
	}

	bool OnShift(const FCrew& Crew, const FData& Data, const FWorker& Worker)
	{
		if (!Data.Rules.bEnabled || Worker.Status != EStatus::Working)
		{
			return false;
		}
		const FMinute Length = static_cast<FMinute>(RowOf(Data, Worker.Role).ShiftHours) * MinutesPerHour;
		const FMinute Today = FloorDiv(Crew.Minute, MinutesPerDay) * MinutesPerDay;
		// Today's shift, or yesterday's running past midnight.
		for (const FMinute Day : { Today, Today - MinutesPerDay })
		{
			const FMinute Start = Day + static_cast<FMinute>(Worker.ShiftStartHour) * MinutesPerHour;
			if (Crew.Minute >= Start && Crew.Minute < Start + Length && Start >= Worker.AvailableFrom
				&& (Worker.WorkDays >> WeekdayAt(Data.Rules, Start) & 1) != 0)
			{
				return true;
			}
		}
		return false;
	}
}
