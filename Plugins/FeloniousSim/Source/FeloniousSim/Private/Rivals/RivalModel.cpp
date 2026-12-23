// The first rival crew. See RivalModel.h for how it works.

#include "Rivals/RivalModel.h"

#include <algorithm>
#include <cmath>

namespace RivalSim
{
	namespace
	{
		inline constexpr FMinute MaxMinute = 1000000000000; // past any clock: keeps sums from overflowing
		inline constexpr FCents MaxCents = 100000000000000; // the most one day's sales on a block can add up to
		inline constexpr float MaxPrice = 4.f;              // a price this many times the usual one, or a quarter of it, says all there is to say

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

		// splitmix64, as in the heat model, the case file and the road: a save stores one
		// number, and a reload can't re-roll what the crew decided.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		// 0 up to (not including) 1.
		float RandomShare(std::uint64_t& Dice)
		{
			return static_cast<float>(NextRandom(Dice) >> 40) / 16777216.f;
		}

		bool Roll(std::uint64_t& Dice, float Chance)
		{
			return RandomShare(Dice) < Chance;
		}

		int BlockCount(const FData& Data)
		{
			return ClampInt(Data.BlockCount, 0, MaxBlocks);
		}

		bool IsBlock(const FData& Data, int Block)
		{
			return Block >= 0 && Block < BlockCount(Data);
		}

		const FMoveRow& MoveRow(const FData& Data, EMove Move)
		{
			return Data.Moves[static_cast<int>(Move)];
		}

		const FStepRow& StepRow(const FData& Data, EStep Step)
		{
			return Data.Steps[static_cast<int>(Step)];
		}

		// The state of a block, or null for one the tables have and this run hasn't yet.
		FBlock* StateOf(FRivals& Rivals, int Block)
		{
			for (FBlock& Each : Rivals.Blocks)
			{
				if (Each.Row == Block)
				{
					return &Each;
				}
			}
			return nullptr;
		}

		FTie& TieWith(FRivals& Rivals, int Customer)
		{
			for (FTie& Tie : Rivals.Ties)
			{
				if (Tie.Customer == Customer)
				{
					return Tie;
				}
			}
			FTie Tie;
			Tie.Customer = Customer;
			Rivals.Ties.push_back(Tie);
			return Rivals.Ties.back();
		}

		// A block the crew has always sold on: their share, and everybody else's.
		void MeetBlocks(FRivals& Rivals, const FData& Data)
		{
			for (int Index = 0; Index < BlockCount(Data); ++Index)
			{
				if (StateOf(Rivals, Index) == nullptr)
				{
					FBlock Block;
					Block.Row = Index;
					Block.Theirs = Rivals.bFolded ? 0.f : Clamp(Data.Blocks[Index].StartShare, 0.f, 1.f);
					Rivals.Blocks.push_back(Block);
				}
			}
		}

		FEvent EventNow(const FRivals& Rivals, EEvent Type)
		{
			FEvent Event;
			Event.Type = Type;
			Event.Minute = Rivals.Minute;
			Event.Step = Rivals.Step;
			return Event;
		}

		void Stand(FRivals& Rivals, float Grudge, float Respect)
		{
			Rivals.Grudge = Clamp(Rivals.Grudge + Grudge, 0.f, 100.f);
			Rivals.Respect = Clamp(Rivals.Respect + Respect, 0.f, 100.f);
		}

		void Stand(FRivals& Rivals, const FData& Data, EStanding What)
		{
			const FStandingRow& Row = Data.Standing[static_cast<int>(What)];
			Stand(Rivals, Row.Grudge, Row.Respect);
		}

		FCents DemandPerDay(const FData& Data, int Block)
		{
			return std::max<FCents>(0, Data.Blocks[Block].DemandPerWeek) / DaysPerWeek;
		}

		double SoldInWindow(const FBlock& Block)
		{
			double Sum = 0.0;
			for (const FCents Day : Block.Sold)
			{
				Sum += static_cast<double>(Day);
			}
			return Sum;
		}

		float ShareOf(double Sold, double DemandADay, int WindowDays)
		{
			const double Spent = DemandADay * static_cast<double>(std::max(1, WindowDays));
			return Spent > 0.0 ? Clamp(static_cast<float>(Sold / Spent), 0.f, 1.f) : 0.f;
		}

		// ----- how customers choose -----

		// Who people on one block would pick if they looked around now. The crew's start share
		// already says how good they are at their usual price and care, so only changes count.
		struct FPull
		{
			float You = 0.f;
			float Crew = 0.f;
			float Others = 0.f;
			float All() const { return You + Crew + Others; }
		};

		float Power(float Value, float Exponent)
		{
			return std::pow(std::max(0.f, Value), Exponent);
		}

		float AfterStory(const FData& Data, int StoryDays)
		{
			return StoryDays > 0 ? 1.f + Clamp(MoveRow(Data, EMove::SpreadWord).ReliabilityChange, -1.f, 0.f) : 1.f;
		}

		// The share of the neighborhood that has heard of you.
		float Reach(const FRivals& Rivals, const FData& Data)
		{
			if (Rivals.DaysSelling <= 0)
			{
				return 0.f;
			}
			const float Start = Clamp(Data.Rules.ReachStart, 0.f, 1.f);
			const float Days = static_cast<float>(Rivals.DaysSelling) / static_cast<float>(std::max(1, Data.Rules.ReachDays));
			return Start + (1.f - Start) * std::min(1.f, Days);
		}

		FPull PullOn(const FRivals& Rivals, const FData& Data, int Block)
		{
			const FRules& Rules = Data.Rules;
			const float Start = Clamp(Data.Blocks[Block].StartShare, 0.f, 1.f);
			FPull Pull;
			Pull.Others = 1.f - Start;
			Pull.Crew = Rivals.bFolded ? 0.f : Start * Power(AfterStory(Data, Rivals.TheirStoryDays), Rules.ReliabilityPower);
			Pull.You = Reach(Rivals, Data) * Power(Rivals.Reliability * AfterStory(Data, Rivals.StoryDays), Rules.ReliabilityPower)
				* Power(Clamp(Rivals.Price, 1.f / MaxPrice, MaxPrice), -Rules.PricePower);
			return Pull;
		}

		// Everyone's customers, over all the blocks, weighed by what those blocks spend.
		float CustomerShareOfAll(const FRivals& Rivals, const FData& Data)
		{
			double Yours = 0.0;
			double All = 0.0;
			for (const FBlock& Block : Rivals.Blocks)
			{
				if (IsBlock(Data, Block.Row))
				{
					const double Demand = static_cast<double>(DemandPerDay(Data, Block.Row));
					Yours += Demand * static_cast<double>(Block.Yours);
					All += Demand;
				}
			}
			return All > 0.0 ? static_cast<float>(Yours / All) : 0.f;
		}

		// Keeps you at Most of the crew's blocks together: the ones past it go to whoever they
		// would pick without you.
		void SendAwayPast(FRivals& Rivals, const FData& Data, float Most)
		{
			const float Have = CustomerShareOfAll(Rivals, Data);
			if (!(Have > Most))
			{
				return;
			}
			for (FBlock& Block : Rivals.Blocks)
			{
				if (!IsBlock(Data, Block.Row))
				{
					continue;
				}
				const FPull Pull = PullOn(Rivals, Data, Block.Row);
				const float Spare = Block.Yours * (1.f - Most / Have);
				const float Rest = Pull.Crew + Pull.Others;
				Block.Yours -= Spare;
				Block.Theirs = Clamp(Block.Theirs + (Rest > 0.f ? Spare * Pull.Crew / Rest : 0.f), 0.f, 1.f);
			}
		}

		void CustomersChoose(FRivals& Rivals, const FData& Data)
		{
			const float Moving = Clamp(Data.Rules.ShopAroundPerDay, 0.f, 1.f);
			for (FBlock& Block : Rivals.Blocks)
			{
				if (!IsBlock(Data, Block.Row))
				{
					continue;
				}
				const FPull Pull = PullOn(Rivals, Data, Block.Row);
				const float All = Pull.All();
				if (!(All > 0.f))
				{
					continue; // a block that is all theirs, and they just folded: people keep whoever they had
				}
				float Yours = Block.Yours + Moving * (Pull.You / All - Block.Yours);
				const float Rest = Pull.Crew + Pull.Others;
				if (!Rivals.bTakingNew && Yours > Block.Yours)
				{
					Yours = Block.Yours; // whoever would have come to you goes to somebody else
				}
				const float Kept = Clamp(Yours, 0.f, 1.f);
				// The crew and the rest share out everyone who isn't yours.
				const float TheirAim = Rest > 0.f ? (1.f - Kept) * Pull.Crew / Rest : 0.f;
				Block.Yours = Kept;
				Block.Theirs = Clamp(Block.Theirs + Moving * (TheirAim - Block.Theirs), 0.f, 1.f - Kept);
			}
			if (Rivals.Deal.bOn)
			{
				SendAwayPast(Rivals, Data, Clamp(Data.Deal.CapPercent / 100.f, 0.f, 1.f));
			}
		}

		// ----- the crew's books -----

		void Fold(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
		{
			Rivals.bFolded = true;
			Rivals.Cash = 0;
			Rivals.Pending = FPending();
			Rivals.Deal = FDeal();
			Rivals.bOffered = false;
			Rivals.Step = EStep::Watching;
			Rivals.DaysOnStep = 0;
			Rivals.Grudge = 0.f;
			Rivals.StoryDays = 0; // nobody left to tell it
			for (FBlock& Block : Rivals.Blocks)
			{
				if (IsBlock(Data, Block.Row))
				{
					// Their customers text whoever they would have picked without them.
					const FPull Pull = PullOn(Rivals, Data, Block.Row);
					const float You = Rivals.bTakingNew && Pull.All() > 0.f ? Pull.You / Pull.All() : 0.f;
					Block.Yours = Clamp(Block.Yours + Block.Theirs * You, 0.f, 1.f);
				}
				Block.Theirs = 0.f;
			}
			OutEvents.push_back(EventNow(Rivals, EEvent::CrewFolded));
		}

		// What the crew earned since yesterday, after supplies, whoever is above them, and rent.
		void CloseTheirBooks(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
		{
			const FCrewRow& Crew = Data.Crew;
			double Bags = 0.0; // at the usual price
			for (const FBlock& Block : Rivals.Blocks)
			{
				if (IsBlock(Data, Block.Row))
				{
					Bags += static_cast<double>(DemandPerDay(Data, Block.Row)) * static_cast<double>(Block.Theirs);
				}
			}
			const double Sold = Bags * static_cast<double>(Crew.PriceFactor);
			const double Kept = Sold * static_cast<double>(1.f - Crew.Tribute) - Sold * static_cast<double>(1.f - Crew.Margin)
				- static_cast<double>(Crew.FixedCostPerWeek) / DaysPerWeek;
			Rivals.Cash = std::clamp<FCents>(Rivals.Cash + static_cast<FCents>(std::llround(Kept)), 0, MaxCents);
			Rivals.BrokeDays = Rivals.Cash > 0 ? 0 : Rivals.BrokeDays + 1;
			if (Rivals.BrokeDays >= Data.Rules.FoldAfterBrokeDays)
			{
				Fold(Rivals, Data, OutEvents);
			}
		}

		// ----- your side of the street -----

		ELevel LevelFor(const FData& Data, float Percent)
		{
			ELevel Level = ELevel::Nobody;
			for (int Index = 1; Index < LevelCount; ++Index)
			{
				if (Data.Levels[Index].bActive && Percent >= Data.Levels[Index].MinPercent)
				{
					Level = static_cast<ELevel>(Index);
				}
			}
			return Level;
		}

		// How much of their blocks you sell, as a deal counts it. What you sold before you signed
		// is settled: those days, and the one you signed on, count as no more than the line, or
		// the deal would be broken by customers you have already sent away.
		float ShareUnderDeal(const FRivals& Rivals, const FData& Data, int DaysKept)
		{
			const int Window = std::max(1, Data.Rules.SalesWindowDays);
			double Demand = 0.0;
			for (const FBlock& Block : Rivals.Blocks)
			{
				Demand += IsBlock(Data, Block.Row) ? static_cast<double>(DemandPerDay(Data, Block.Row)) : 0.0;
			}
			const double Line = Demand * static_cast<double>(Clamp(Data.Deal.CapPercent / 100.f, 0.f, 1.f));
			double Sum = 0.0;
			for (int Ago = 0; Ago < Window; ++Ago) // 0 is the day that just closed
			{
				double Sold = 0.0;
				for (const FBlock& Block : Rivals.Blocks)
				{
					if (IsBlock(Data, Block.Row) && static_cast<std::size_t>(Ago) < Block.Sold.size())
					{
						Sold += static_cast<double>(Block.Sold[Block.Sold.size() - 1 - static_cast<std::size_t>(Ago)]);
					}
				}
				Sum += Ago < DaysKept ? Sold : std::min(Sold, Line);
			}
			return ShareOf(Sum, Demand, Window);
		}

		// Yesterday's sales go into the window, and every block's page gets its word.
		void CloseTheDay(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
		{
			const std::size_t Window = static_cast<std::size_t>(ClampInt(Data.Rules.SalesWindowDays, 1, 60));
			bool bSold = false;
			for (FBlock& Block : Rivals.Blocks)
			{
				bSold = bSold || Block.SoldToday > 0;
				Block.Sold.push_back(Block.SoldToday);
				Block.SoldToday = 0;
				if (Block.Sold.size() > Window)
				{
					Block.Sold.erase(Block.Sold.begin(), Block.Sold.end() - static_cast<std::ptrdiff_t>(Window));
				}
				if (!IsBlock(Data, Block.Row))
				{
					continue;
				}
				const ELevel Level = LevelFor(Data, 100.f * Turf(Rivals, Data, Block.Row));
				if (Level != Block.Level)
				{
					Block.Level = Level;
					FEvent Event = EventNow(Rivals, EEvent::LevelChanged);
					Event.Block = Block.Row;
					Event.Level = Level;
					OutEvents.push_back(Event);
				}
			}
			// Prices are remembered about as long as sales: a day in the window is a day's worth less.
			Rivals.PriceOver -= Rivals.PriceOver / static_cast<FCents>(Window);
			Rivals.DaysIdle = bSold ? 0 : std::min(Rivals.DaysIdle + 1, 1000000);
			if (bSold)
			{
				Rivals.DaysSelling = std::min(Rivals.DaysSelling + 1, std::max(1, Data.Rules.ReachDays));
			}
		}

		void EndStory(FRivals& Rivals, bool bAboutThem, FEvents& OutEvents)
		{
			(bAboutThem ? Rivals.TheirStoryDays : Rivals.StoryDays) = 0;
			FEvent Event = EventNow(Rivals, EEvent::StoryEnded);
			Event.bByThem = bAboutThem;
			OutEvents.push_back(Event);
		}

		void StoriesFade(FRivals& Rivals, FEvents& OutEvents)
		{
			if (Rivals.StoryDays > 0 && --Rivals.StoryDays == 0)
			{
				EndStory(Rivals, false, OutEvents);
			}
			if (Rivals.TheirStoryDays > 0 && --Rivals.TheirStoryDays == 0)
			{
				EndStory(Rivals, true, OutEvents);
			}
		}

		void LeaveFor(FRivals& Rivals, FTie& Tie, int Block, bool bByOffer, FEvents& OutEvents)
		{
			Tie.bAway = true;
			Tie.DaysAway = 0;
			Tie.Strikes = 0;
			Tie.bWarned = false;
			FEvent Event = EventNow(Rivals, EEvent::RegularLeft);
			Event.Customer = Tie.Customer;
			Event.Block = Block;
			Event.bByThem = bByOffer;
			OutEvents.push_back(Event);
		}

		// A regular who left gives you another try once it's been a while and you're the more
		// reliable one again, or when there is nobody else left to text. After longer still they
		// try you anyway: with nobody left to visit you could never show that you've changed.
		void RegularsComeBack(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
		{
			const bool bBetter = Rivals.Reliability * AfterStory(Data, Rivals.StoryDays)
				>= Data.Crew.Reliability * AfterStory(Data, Rivals.TheirStoryDays);
			for (FTie& Tie : Rivals.Ties)
			{
				if (!Tie.bAway)
				{
					continue;
				}
				Tie.DaysAway = std::min(Tie.DaysAway + 1, 1000000);
				if (Rivals.bFolded || (Tie.DaysAway >= Data.Rules.AwayDays && bBetter) || Tie.DaysAway >= Data.Rules.SecondChanceDays)
				{
					Tie.bAway = false;
					Tie.DaysAway = 0;
					FEvent Event = EventNow(Rivals, EEvent::RegularBack);
					Event.Customer = Tie.Customer;
					OutEvents.push_back(Event);
				}
			}
		}

		// ----- the deal -----

		// Whether they would shake on it now.
		bool WouldSign(const FRivals& Rivals, const FData& Data)
		{
			return Rivals.Respect >= Data.Deal.MinRespect && Rivals.Grudge <= Data.Deal.MaxGrudge;
		}

		// Says once that there is a deal to be had: with the notice, and again the morning after
		// one is over.
		void OfferDeal(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
		{
			if (Rivals.Step < Data.Deal.FromStep)
			{
				Rivals.bOffered = false; // it has blown over: the next notice says it again
			}
			else if (Data.Deal.bActive && !Rivals.Deal.bOn && !Rivals.bOffered && WouldSign(Rivals, Data))
			{
				Rivals.bOffered = true;
				OutEvents.push_back(EventNow(Rivals, EEvent::DealOffered));
			}
		}

		void EndDeal(FRivals& Rivals, EEvent How, bool bByThem, FEvents& OutEvents)
		{
			// A move they had planned when the deal was signed was only put aside. Kept, the
			// deal lets it be forgotten. Broken by you, it leaves the move as it was planned:
			// on again at its hour, or now if that hour has gone by.
			if (How != EEvent::DealBroken || bByThem)
			{
				Rivals.Pending = FPending();
			}
			Rivals.Deal = FDeal();
			Rivals.bOffered = false;
			FEvent Event = EventNow(Rivals, How);
			Event.bByThem = bByThem;
			OutEvents.push_back(Event);
		}

		void YouBrokeIt(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
		{
			Stand(Rivals, Data.Deal.BreakGrudge, Data.Deal.BreakRespect);
			EndDeal(Rivals, EEvent::DealBroken, false, OutEvents);
		}

		// One more day of a deal: is it kept, and does it go on?
		void KeepDeal(FRivals& Rivals, const FData& Data, std::uint64_t Dice, FEvents& OutEvents)
		{
			if (!Rivals.Deal.bOn)
			{
				return;
			}
			const FDealRow& Terms = Data.Deal;
			const bool bOver = 100.f * ShareUnderDeal(Rivals, Data, Rivals.Deal.DaysKept) > Terms.CapPercent + Terms.SlackPercent;
			Rivals.Deal.DaysOver = bOver ? Rivals.Deal.DaysOver + 1 : 0;
			if (Rivals.Deal.DaysOver >= Terms.OverDays)
			{
				YouBrokeIt(Rivals, Data, OutEvents);
				return;
			}
			if (Rivals.Deal.DaysOver == 1)
			{
				FEvent Event = EventNow(Rivals, EEvent::DealLine);
				Event.Days = Terms.OverDays - 1;
				OutEvents.push_back(Event);
			}
			// Their word is as good as KeepsWord, spread over the deal's length.
			const float BreakChance = (1.f - Clamp(Data.Crew.KeepsWord, 0.f, 1.f)) / static_cast<float>(std::max(1, Terms.LastsDays));
			if (Roll(Dice, BreakChance))
			{
				EndDeal(Rivals, EEvent::DealBroken, true, OutEvents);
				return;
			}
			++Rivals.Deal.DaysKept;
			const int Week = Data.Standing[static_cast<int>(EStanding::KeptADeal)].EveryDays;
			if (!bOver && Week > 0 && Rivals.Deal.DaysKept % Week == 0)
			{
				Stand(Rivals, Data, EStanding::KeptADeal);
			}
			if (--Rivals.Deal.DaysLeft <= 0)
			{
				if (Rivals.Deal.bRenew)
				{
					Rivals.Deal.DaysLeft = std::max(1, Terms.LastsDays);
					Rivals.Pending = FPending(); // a whole term kept: the move it put aside is forgotten, as when a deal runs out
				}
				else
				{
					EndDeal(Rivals, EEvent::DealEnded, false, OutEvents);
				}
			}
		}

		// ----- grudge and steps -----

		void StepTo(FRivals& Rivals, EStep Step, FEvents& OutEvents)
		{
			const EStep Before = Rivals.Step;
			Rivals.Step = Step;
			Rivals.DaysOnStep = 0;
			FEvent Event = EventNow(Rivals, EEvent::StepChanged);
			Event.Before = Before;
			OutEvents.push_back(Event);
		}

		void Remember(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
		{
			const FRules& Rules = Data.Rules;
			const float Percent = 100.f * SalesShareOfAll(Rivals, Data);
			if (!Rivals.bKnowYou && LevelFor(Data, Percent) != ELevel::Nobody)
			{
				Rivals.bKnowYou = true;
				StepTo(Rivals, EStep::Watching, OutEvents);
			}
			const float Counted = Rivals.Deal.bOn ? 100.f * ShareUnderDeal(Rivals, Data, Rivals.Deal.DaysKept - 1) : Percent;
			float Gain = std::max(0.f, Counted - Rivals.Tolerated) * Rules.GrudgePerPointPerDay * Data.Crew.GrudgeScale;
			if (Rivals.Deal.bOn)
			{
				Gain = Gain / 2.f + Data.Deal.GrudgePerDay;
				Stand(Rivals, 0.f, Data.Deal.RespectPerWeek / DaysPerWeek);
			}
			Stand(Rivals, Gain - Rules.GrudgeFadePerDay, -Rules.RespectFadePerWeek / DaysPerWeek);
			if (Rivals.bKnowYou && Rivals.DaysIdle == Data.Standing[static_cast<int>(EStanding::LeftTheBlock)].EveryDays)
			{
				Stand(Rivals, Data, EStanding::LeftTheBlock);
			}
			if (Rivals.Step > EStep::Watching)
			{
				Rivals.Tolerated = std::min(100.f, Rivals.Tolerated + Rules.ToleranceRisePerWeek / DaysPerWeek);
			}

			// Up one step at a time, and never past the last one this crew or this release has.
			Rivals.DaysOnStep = std::min(Rivals.DaysOnStep + 1, 1000000);
			const int Above = static_cast<int>(Rivals.Step) + 1;
			if (Above < StepCount && Above <= static_cast<int>(Data.Crew.MaxStep))
			{
				const FStepRow& Row = Data.Steps[Above];
				if (Row.bActive && Rivals.Grudge >= Row.MinGrudge && Rivals.DaysOnStep >= Row.MinDaysOnStepBefore)
				{
					StepTo(Rivals, static_cast<EStep>(Above), OutEvents);
					return;
				}
			}
			// Down again well under what it took to get here, or once there is no grudge left at all.
			if (Rivals.Step > EStep::Watching && Rivals.Grudge <= std::max(0.f, StepRow(Data, Rivals.Step).MinGrudge - Rules.StepDownGrudge))
			{
				StepTo(Rivals, static_cast<EStep>(static_cast<int>(Rivals.Step) - 1), OutEvents);
				if (!StepRow(Data, Rivals.Step).bHostile)
				{
					Rivals.Pending = FPending(); // it has blown over, and so has whatever they had in mind
				}
			}
		}

		// ----- the crew's moves -----

		const FRegular* FindRegular(const FAround& Around, int Customer)
		{
			for (const FRegular& Regular : Around.Regulars)
			{
				if (Customer >= 0 && Regular.Customer == Customer)
				{
					return &Regular;
				}
			}
			return nullptr;
		}

		// Who the crew would court: the regular who knows the most people, once each.
		const FRegular* WhomToCourt(const FRivals& Rivals, const FData& Data, const FAround& Around)
		{
			const FRegular* Best = nullptr;
			for (const FRegular& Regular : Around.Regulars)
			{
				const FTie* Tie = FindTie(Rivals, Regular.Customer);
				if (Regular.Customer < 0 || !IsBlock(Data, Regular.Block) || (Tie != nullptr && (Tie->bAsked || Tie->bAway)))
				{
					continue;
				}
				if (Best == nullptr || Regular.Friends > Best->Friends || (!(Regular.Friends < Best->Friends) && Regular.Customer < Best->Customer))
				{
					Best = &Regular;
				}
			}
			return Best;
		}

		// The block where the most customers text you: the one with something to take.
		int YourBestBlock(const FRivals& Rivals, const FData& Data)
		{
			int Best = -1;
			float Most = 0.f;
			for (const FBlock& Block : Rivals.Blocks)
			{
				const float Customers = IsBlock(Data, Block.Row) ? Block.Yours * Data.Blocks[Block.Row].Buyers : 0.f;
				if (Customers > Most)
				{
					Best = Block.Row;
					Most = Customers;
				}
			}
			return Best;
		}

		int MovesThisWeek(const FRivals& Rivals, int Day)
		{
			int Moves = 0;
			for (const int Last : Rivals.LastDone) // each move at most once a week: ValidateData holds CooldownDays to that
			{
				Moves += Last > 0 && Day - Last < DaysPerWeek ? 1 : 0;
			}
			return Moves;
		}

		// Picks tomorrow's move, if there is to be one, and shows its sign.
		void Decide(FRivals& Rivals, const FData& Data, const FAround& Around, int Day, std::uint64_t Dice, FEvents& OutEvents)
		{
			const FRules& Rules = Data.Rules;
			const int Extra = Rules.PlayersPerExtraMove > 0 ? std::max(1, Around.PlayersOnline) / Rules.PlayersPerExtraMove : 0;
			if (Rivals.Deal.bOn || Rivals.Pending.Move != EMove::Count || !StepRow(Data, Rivals.Step).bHostile
				|| MovesThisWeek(Rivals, Day) >= Rules.HostileMovesPerWeek + Extra)
			{
				return;
			}
			const FRegular* const Courted = WhomToCourt(Rivals, Data, Around);
			const int BestBlock = YourBestBlock(Rivals, Data);
			float Weight[MoveCount] = {};
			float All = 0.f;
			for (int Index = 0; Index < MoveCount; ++Index)
			{
				const FMoveRow& Row = Data.Moves[Index];
				const bool bRested = Rivals.LastDone[Index] == 0 || Day - Rivals.LastDone[Index] >= Row.CooldownDays;
				const bool bCanPay = Rivals.Cash >= Row.Cost + Data.Crew.FixedCostPerWeek; // never their last week of rent
				const bool bHasTarget = static_cast<EMove>(Index) != EMove::LeanOnRegular || Courted != nullptr || BestBlock >= 0;
				if (Row.bActive && Row.bCrewCan && Row.MinStep <= Rivals.Step && bRested && bCanPay && bHasTarget)
				{
					Weight[Index] = static_cast<EMove>(Index) == Data.Crew.Signature ? std::max(1.f, Rules.SignatureTimes) : 1.f;
					All += Weight[Index];
				}
			}
			if (!(All > 0.f) || !Roll(Dice, Clamp(Data.Crew.Boldness, 0.f, 1.f) / 2.f))
			{
				return;
			}
			float Pick = RandomShare(Dice) * All;
			int Chosen = -1;
			for (int Index = 0; Index < MoveCount; ++Index)
			{
				if (Weight[Index] > 0.f)
				{
					Chosen = Index; // the last one that can be, if rounding runs past the end
					if (Pick < Weight[Index])
					{
						break;
					}
					Pick -= Weight[Index];
				}
			}
			Rivals.LastDone[Chosen] = Day;
			FPending& Next = Rivals.Pending;
			Next.Move = static_cast<EMove>(Chosen);
			Next.At = Rivals.Minute + static_cast<FMinute>(std::max(1, Rules.WarningSignDays)) * MinutesPerDay;
			if (Next.Move == EMove::LeanOnRegular)
			{
				Next.Customer = Courted != nullptr ? Courted->Customer : -1;
				Next.Block = Courted != nullptr ? Courted->Block : BestBlock;
			}
			FEvent Sign = EventNow(Rivals, EEvent::SignShown);
			Sign.Move = Next.Move;
			Sign.Block = Next.Block;
			Sign.Customer = Next.Customer;
			Sign.At = Next.At;
			OutEvents.push_back(Sign);
		}

		// Share of a block's customers that goes from one side to the other at once.
		void Take(FBlock& Block, float Share, bool bFromYou)
		{
			float& From = bFromYou ? Block.Yours : Block.Theirs;
			float& To = bFromYou ? Block.Theirs : Block.Yours;
			const float Taken = std::min(Clamp(Share, 0.f, 1.f), From);
			From -= Taken;
			To = Clamp(To + Taken, 0.f, 1.f);
		}

		// The move the sign was about.
		void Land(FRivals& Rivals, const FData& Data, const FAround& Around, FEvents& OutEvents)
		{
			const FPending Move = Rivals.Pending;
			Rivals.Pending = FPending();
			const FMoveRow& Row = MoveRow(Data, Move.Move);
			Rivals.Cash = std::max<FCents>(0, Rivals.Cash - std::max<FCents>(0, Row.Cost));
			FEvent Made = EventNow(Rivals, EEvent::MoveMade);
			Made.Move = Move.Move;
			Made.Block = Move.Block;
			Made.Customer = Move.Customer;
			OutEvents.push_back(Made);
			if (Move.Move == EMove::SpreadWord)
			{
				Rivals.StoryDays = std::max(Rivals.StoryDays, Row.LastsDays);
			}
			else if (Move.Move == EMove::LeanOnRegular && Move.Customer >= 0)
			{
				const FRegular* const Regular = FindRegular(Around, Move.Customer);
				FTie& Tie = TieWith(Rivals, Move.Customer);
				if (Regular == nullptr || Tie.bAway)
				{
					return; // they'd stopped texting you before the offer came
				}
				Tie.bAsked = true;
				if (Regular->Trust > Data.Rules.LoyalTrust)
				{
					FEvent Told = EventNow(Rivals, EEvent::RegularTold);
					Told.Customer = Move.Customer;
					Told.Block = Move.Block;
					OutEvents.push_back(Told);
				}
				else
				{
					LeaveFor(Rivals, Tie, Move.Block, true, OutEvents);
				}
			}
			else if (Move.Move == EMove::LeanOnRegular)
			{
				FBlock* const Block = StateOf(Rivals, Move.Block);
				if (Block != nullptr)
				{
					Take(*Block, Row.ShareTaken, true);
				}
			}
		}

		// ----- one day -----

		void PlayDay(FRivals& Rivals, const FData& Data, const FAround& Around, int Day, FEvents& OutEvents)
		{
			// One roll of the crew's row a day, used or not, so nothing you did can move a later day's.
			std::uint64_t Today = NextRandom(Rivals.RandomState);
			const std::uint64_t DealDice = NextRandom(Today);
			const std::uint64_t MoveDice = NextRandom(Today);
			MeetBlocks(Rivals, Data);
			CloseTheDay(Rivals, Data, OutEvents);
			if (!Rivals.bFolded)
			{
				CloseTheirBooks(Rivals, Data, OutEvents);
			}
			CustomersChoose(Rivals, Data);
			RegularsComeBack(Rivals, Data, OutEvents);
			StoriesFade(Rivals, OutEvents);
			if (Rivals.bFolded)
			{
				return;
			}
			const bool bHadDeal = Rivals.Deal.bOn;
			KeepDeal(Rivals, Data, DealDice, OutEvents);
			Remember(Rivals, Data, OutEvents);
			if (!bHadDeal)
			{
				OfferDeal(Rivals, Data, OutEvents); // never on the morning one falls through
			}
			Decide(Rivals, Data, Around, Day, MoveDice, OutEvents);
		}

		FMinute DecisionOn(const FData& Data, int Day)
		{
			return static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(ClampInt(Data.Rules.DecisionHour, 0, HeatSim::HoursPerDay - 1)) * MinutesPerHour;
		}
	}

	FRivals NewRivals(const FData& Data, std::uint64_t Seed, FMinute Minute)
	{
		// A stream of the rivals' own from the run's one seed, as heat, the case file and the
		// road have, or the crew would follow the selling model's dice roll for roll.
		constexpr std::uint64_t RivalStream = 0x16ACBE2191BCC0FBull;
		FRivals Rivals;
		if (Data.Rules.bEnabled)
		{
			Rivals.Minute = std::clamp<FMinute>(Minute, 0, MaxMinute);
			Rivals.RandomState = Seed ^ RivalStream;
			Rivals.PlayerRandomState = FirstPlayerDice(Rivals.RandomState);
			const int Today = HeatSim::DayOf(Rivals.Minute);
			Rivals.DecidedDay = Rivals.Minute >= DecisionOn(Data, Today) ? Today : Today - 1;
			Rivals.Reliability = Clamp(Data.Rules.StartingReliability, 0.f, 1.f);
			Rivals.Tolerated = Clamp(Data.Rules.ToleratedPercent, 0.f, 100.f);
			Rivals.Cash = std::clamp<FCents>(Data.Crew.StartingCash, 0, MaxCents);
			MeetBlocks(Rivals, Data);
		}
		return Rivals;
	}

	std::uint64_t FirstPlayerDice(std::uint64_t CrewDice)
	{
		std::uint64_t State = CrewDice ^ 0x5851F42D4C957F2Dull;
		return NextRandom(State);
	}

	const FBlock* FindBlock(const FRivals& Rivals, int Block)
	{
		for (const FBlock& Each : Rivals.Blocks)
		{
			if (Block >= 0 && Each.Row == Block)
			{
				return &Each;
			}
		}
		return nullptr;
	}

	const FTie* FindTie(const FRivals& Rivals, int Customer)
	{
		for (const FTie& Tie : Rivals.Ties)
		{
			if (Customer >= 0 && Tie.Customer == Customer)
			{
				return &Tie;
			}
		}
		return nullptr;
	}

	// -----------------------------------------------------------------------
	// What the game tells it

	EResult RecordSale(FRivals& Rivals, const FData& Data, int Block, FCents Paid, FCents Usual)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (!IsBlock(Data, Block))
		{
			return EResult::NoSuchBlock;
		}
		MeetBlocks(Rivals, Data);
		const FCents Money = std::clamp<FCents>(Paid, 0, MaxCents);
		FBlock* const State = StateOf(Rivals, Block);
		State->SoldToday = std::min(MaxCents, State->SoldToday + Money);
		if (Money > 0 && Usual > 0)
		{
			const float Price = Clamp(static_cast<float>(static_cast<double>(Money) / static_cast<double>(Usual)), 1.f / MaxPrice, MaxPrice);
			// Every dollar counts the same, so a handful of tiny cheap bags says little.
			const FCents Bag = std::min(Usual, MaxCents);
			const double Before = static_cast<double>(std::max<FCents>(0, Rivals.PriceOver));
			const double Share = static_cast<double>(Bag) / (Before + static_cast<double>(Bag));
			Rivals.Price += static_cast<float>(static_cast<double>(Price - Rivals.Price) * Share);
			Rivals.PriceOver = std::min(MaxCents, Rivals.PriceOver + Bag);
		}
		return EResult::Done;
	}

	EResult RecordVisit(FRivals& Rivals, const FData& Data, const FVisit& Visit, FEvents& OutEvents)
	{
		const FRules& Rules = Data.Rules;
		if (!Rules.bEnabled)
		{
			return EResult::Off;
		}
		const bool bGood = Visit.How == EVisit::Good;
		Rivals.Reliability = Clamp(Rivals.Reliability + ((bGood ? 1.f : 0.f) - Rivals.Reliability) / static_cast<float>(std::max(1, Rules.RememberedVisits)), 0.f, 1.f);
		if (Visit.Customer < 0 || !IsBlock(Data, Visit.Block))
		{
			return EResult::Done;
		}
		const bool bLoyal = Visit.Trust > Rules.LoyalTrust;
		if (bGood)
		{
			if (bLoyal && Rivals.StoryDays > 0)
			{
				EndStory(Rivals, false, OutEvents); // "i weighed it. it's fine"
			}
			return EResult::Done;
		}
		if (Visit.How == EVisit::TurnedDown || Rivals.bFolded)
		{
			return EResult::Done;
		}
		FTie& Tie = TieWith(Rivals, Visit.Customer);
		if (Tie.bAway)
		{
			return EResult::Done;
		}
		if (Tie.Strikes > 0 && HeatSim::DayOf(Rivals.Minute) == HeatSim::DayOf(Tie.LastStrike))
		{
			return EResult::Done; // late and light at once is one bad day: nobody leaves without a warning
		}
		if (Tie.Strikes > 0 && Rivals.Minute - Tie.LastStrike > static_cast<FMinute>(Rules.StrikeDays) * MinutesPerDay)
		{
			Tie.Strikes = 0;
			Tie.bWarned = false;
		}
		Tie.Strikes = std::min(Tie.Strikes + 1, 1000000);
		Tie.LastStrike = Rivals.Minute;
		if (bLoyal)
		{
			return EResult::Done; // they shrug it off, for as long as they trust you
		}
		if (Tie.Strikes >= Rules.StrikesToLeave && Tie.bWarned)
		{
			LeaveFor(Rivals, Tie, Visit.Block, false, OutEvents);
		}
		else if (Tie.Strikes >= Rules.StrikesToLeave - 1)
		{
			// Somebody whose trust has only just run out says so first, whatever they let pass before.
			Tie.bWarned = true;
			FEvent Event = EventNow(Rivals, EEvent::RegularWarned);
			Event.Customer = Visit.Customer;
			Event.Block = Visit.Block;
			OutEvents.push_back(Event);
		}
		return EResult::Done;
	}

	EResult TakeNewCustomers(FRivals& Rivals, const FData& Data, bool bYes)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		Rivals.bTakingNew = bYes;
		return EResult::Done;
	}

	void AdvanceTo(FRivals& Rivals, const FData& Data, const FAround& Around, FMinute Minute, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		const FMinute Until = std::min(Minute, MaxMinute);
		// Never more than a day behind its own clock, unless a save was damaged: don't play the years between.
		Rivals.DecidedDay = std::max(Rivals.DecidedDay, HeatSim::DayOf(std::min(Rivals.Minute, MaxMinute)) - 1);
		while (true)
		{
			const FMinute Daily = DecisionOn(Data, Rivals.DecidedDay + 1);
			const bool bPending = Rivals.Pending.Move != EMove::Count && !Rivals.Deal.bOn; // a deal puts it aside
			const FMinute Lands = bPending ? Rivals.Pending.At : MaxMinute + 1;
			const FMinute Next = std::min(Daily, Lands);
			if (Next > Until)
			{
				break;
			}
			Rivals.Minute = std::max(Rivals.Minute, Next);
			if (Lands <= Daily)
			{
				Land(Rivals, Data, Around, OutEvents);
			}
			else
			{
				++Rivals.DecidedDay;
				PlayDay(Rivals, Data, Around, Rivals.DecidedDay, OutEvents);
			}
		}
		Rivals.Minute = std::max(Rivals.Minute, Until);
	}

	void AfterLoading(FRivals& Rivals, const FData& Data)
	{
		FPending& Next = Rivals.Pending;
		const FMinute Quiet = Rivals.Minute + std::max<FMinute>(0, Data.Rules.QuietMinutes);
		// Once for each move: loading again and again can't hold it off. A move a deal has
		// put aside isn't coming, so it keeps its one wait for when it is.
		if (Data.Rules.bEnabled && Next.Move != EMove::Count && !Rivals.Deal.bOn && !Next.bPutOff && Next.At < Quiet)
		{
			Next.At = Quiet;
			Next.bPutOff = true;
		}
	}

	// -----------------------------------------------------------------------
	// What the player can do

	EResult SignDeal(FRivals& Rivals, const FData& Data, int PlayersOnline, int Agreed, FCents& OutCost, FEvents& OutEvents)
	{
		OutCost = 0;
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		const FDealRow& Terms = Data.Deal;
		if (!Terms.bActive || Rivals.bFolded || Rivals.Deal.bOn || Rivals.Step < Terms.FromStep)
		{
			return EResult::NotNow;
		}
		if (Rivals.Pending.Move != EMove::Count && Rivals.Pending.At <= Rivals.Minute)
		{
			// Their move's hour has come: only a deal you broke leaves one waiting like this.
			// It lands first, so a deal signed and broken over and over never calls it off.
			return EResult::NotNow;
		}
		if (!WouldSign(Rivals, Data))
		{
			return EResult::Refused;
		}
		if (Terms.bNeedsSecondKey && PlayersOnline >= 2 && Agreed < 2)
		{
			return EResult::NeedsSecondKey;
		}
		Rivals.Deal = FDeal();
		Rivals.Deal.bOn = true;
		Rivals.Deal.DaysLeft = std::max(1, Terms.LastsDays);
		// Whatever they had planned for tomorrow is off for as long as the deal holds: put
		// aside, not forgotten, so that breaking the deal doesn't make it never have been.
		Stand(Rivals, Terms.GrudgeAtSigning, 0.f);
		SendAwayPast(Rivals, Data, Clamp(Terms.CapPercent / 100.f, 0.f, 1.f));
		OutCost = std::max<FCents>(0, Terms.Upfront);
		OutEvents.push_back(EventNow(Rivals, EEvent::DealSigned));
		return EResult::Done;
	}

	EResult BreakDeal(FRivals& Rivals, const FData& Data, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (!Rivals.Deal.bOn)
		{
			return EResult::NotNow;
		}
		YouBrokeIt(Rivals, Data, OutEvents);
		return EResult::Done;
	}

	EResult RenewDeal(FRivals& Rivals, const FData& Data, bool bRenew)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (!Rivals.Deal.bOn)
		{
			return EResult::NotNow;
		}
		Rivals.Deal.bRenew = bRenew;
		return EResult::Done;
	}

	EResult AskForSitDown(FRivals& Rivals, const FData& Data)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (Rivals.bFolded || Rivals.Step == EStep::Watching)
		{
			return EResult::NotNow; // they haven't written to you: there's nobody to ask
		}
		const int Today = HeatSim::DayOf(Rivals.Minute);
		if (Rivals.LastSitDown > 0 && Today - Rivals.LastSitDown < Data.Standing[static_cast<int>(EStanding::AskedForASitDown)].EveryDays)
		{
			return EResult::TooSoon;
		}
		Rivals.LastSitDown = Today;
		Stand(Rivals, Data, EStanding::AskedForASitDown);
		return EResult::Done;
	}

	EResult MakeMove(FRivals& Rivals, const FData& Data, EMove Move, int Block, FCents& OutCost, FEvents& OutEvents)
	{
		OutCost = 0;
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (Move >= EMove::Count)
		{
			return EResult::NotNow;
		}
		const FMoveRow& Row = MoveRow(Data, Move);
		if (!Row.bActive || !Row.bYouCan || Rivals.bFolded || Rivals.Step < Row.MinStep)
		{
			return EResult::NotNow;
		}
		const int Index = static_cast<int>(Move);
		const int Today = HeatSim::DayOf(Rivals.Minute);
		if (Rivals.YouLastDid[Index] > 0 && Today - Rivals.YouLastDid[Index] < Row.CooldownDays)
		{
			return EResult::TooSoon;
		}
		if (Move == EMove::LeanOnRegular)
		{
			if (!IsBlock(Data, Block))
			{
				return EResult::NoSuchBlock;
			}
			MeetBlocks(Rivals, Data);
			Take(*StateOf(Rivals, Block), Row.ShareTaken, false);
		}
		else if (Move == EMove::SpreadWord)
		{
			Rivals.TheirStoryDays = std::max(Rivals.TheirStoryDays, Row.LastsDays);
		}
		// Settled since you last did this. The crew's row moves one step a day, so less its days it is the same all run.
		std::uint64_t Dice = (Rivals.RandomState - static_cast<std::uint64_t>(Rivals.DecidedDay) * 0x9E3779B97F4A7C15ull)
			^ (static_cast<std::uint64_t>(Index + 1) * 0xD1B54A32D192ED03ull + static_cast<std::uint64_t>(Rivals.YouLastDid[Index]) * 0x2545F4914F6CDD1Dull);
		Rivals.YouLastDid[Index] = Today;
		OutCost = std::max<FCents>(0, Row.Cost);
		if (Row.IfTraced < EStanding::Count && Roll(Dice, Row.TraceChance))
		{
			Stand(Rivals, Data, Row.IfTraced);
			FEvent Event = EventNow(Rivals, EEvent::Traced);
			Event.Move = Move;
			OutEvents.push_back(Event);
			if (Rivals.Deal.bOn)
			{
				YouBrokeIt(Rivals, Data, OutEvents);
			}
		}
		return EResult::Done;
	}

	// -----------------------------------------------------------------------
	// What it looks like

	float SalesShare(const FRivals& Rivals, const FData& Data, int Block)
	{
		const FBlock* const State = IsBlock(Data, Block) ? FindBlock(Rivals, Block) : nullptr;
		return State != nullptr ? ShareOf(SoldInWindow(*State), static_cast<double>(DemandPerDay(Data, Block)), Data.Rules.SalesWindowDays) : 0.f;
	}

	float SalesShareOfAll(const FRivals& Rivals, const FData& Data)
	{
		double Sold = 0.0;
		double Demand = 0.0;
		for (const FBlock& Block : Rivals.Blocks)
		{
			if (IsBlock(Data, Block.Row))
			{
				Sold += SoldInWindow(Block);
				Demand += static_cast<double>(DemandPerDay(Data, Block.Row));
			}
		}
		return ShareOf(Sold, Demand, Data.Rules.SalesWindowDays);
	}

	float Turf(const FRivals& Rivals, const FData& Data, int Block)
	{
		const float WithRespect = 1.f + Clamp(Data.Rules.RespectShare, 0.f, 1.f) * Rivals.Respect / 100.f;
		return Clamp(SalesShare(Rivals, Data, Block) * WithRespect, 0.f, 1.f);
	}

	float CustomersOn(const FRivals& Rivals, const FData& Data, int Block)
	{
		const FBlock* const State = Data.Rules.bEnabled && IsBlock(Data, Block) ? FindBlock(Rivals, Block) : nullptr;
		return State != nullptr ? State->Yours * std::max(0.f, Data.Blocks[Block].Buyers) : 0.f;
	}

	bool NewcomerPicksYou(FRivals& Rivals, const FData& Data, int Block)
	{
		if (!Data.Rules.bEnabled || !IsBlock(Data, Block))
		{
			return false;
		}
		const float Theirs = RandomShare(Rivals.PlayerRandomState); // one roll for everybody who comes, taken or not
		if (!Rivals.bTakingNew)
		{
			return false;
		}
		if (Rivals.Deal.bOn && !(100.f * CustomerShareOfAll(Rivals, Data) < Data.Deal.CapPercent))
		{
			return false; // that's their side
		}
		const FBlock* const State = FindBlock(Rivals, Block);
		const float First = State != nullptr ? Clamp(Data.Levels[static_cast<int>(State->Level)].NewcomersFirst, 0.f, 1.f) : 0.f;
		const FPull Pull = PullOn(Rivals, Data, Block);
		const float Looking = Pull.All() > 0.f ? Pull.You / Pull.All() : 0.f;
		return Theirs < First + (1.f - First) * Looking;
	}

	FBlockPage BlockPage(const FRivals& Rivals, const FData& Data, int Block)
	{
		FBlockPage Page;
		const FBlock* const State = Data.Rules.bEnabled && IsBlock(Data, Block) ? FindBlock(Rivals, Block) : nullptr;
		if (State == nullptr)
		{
			return Page;
		}
		Page.Yours = State->Level;
		Page.Theirs = LevelFor(Data, 100.f * State->Theirs);
		Page.bTheirHome = Data.Blocks[Block].bHome && !Rivals.bFolded;
		Page.bWalkable = Data.Blocks[Block].bWalkable;
		const bool bYouCount = Page.Yours == ELevel::Working;
		const bool bTheyCount = Page.Theirs == ELevel::Working;
		if (bYouCount && (!bTheyCount || Turf(Rivals, Data, Block) > State->Theirs))
		{
			Page.Whose = EHolder::You;
		}
		else if (bTheyCount)
		{
			Page.Whose = EHolder::Crew;
		}
		return Page;
	}
}
