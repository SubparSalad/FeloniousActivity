// Running a front business. See FrontModel.h for how it works.

#include "Fronts/FrontModel.h"

#include <algorithm>
#include <cmath>

namespace FrontSim
{
	namespace
	{
		inline constexpr double MostAnHour = 10000.0; // people through one door: only keeps odd numbers from running for ever
		inline constexpr float MostWaiting = 1000.f;  // pages that don't add up, past anything the case file can count

		inline constexpr std::uint64_t RowStep = 0x9E3779B97F4A7C15ull; // how far one roll moves a row
		inline constexpr std::uint64_t AttendantDice = 0x2545F4914F6CDD1Dull; // apart from what he asks you

		// splitmix64, as in the other models: a save stores one number, and a reload can't
		// re-roll who came in or what broke.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			std::uint64_t Value = (State += RowStep);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}

		// 0 up to (not including) 1.
		double RandomShare(std::uint64_t& State)
		{
			return static_cast<double>(NextRandom(State) >> 11) / 9007199254740992.0;
		}

		int RandomBelow(std::uint64_t& State, int Count)
		{
			return std::min(Count - 1, static_cast<int>(RandomShare(State) * static_cast<double>(Count)));
		}

		// How many come when this many are expected.
		int RandomCount(std::uint64_t& State, double Expected)
		{
			int Count = 0;
			for (double Left = Expected; Left > 0.0; Left -= 30.0) // in parts, or exp() runs out of digits
			{
				const double Limit = std::exp(-std::min(Left, 30.0));
				for (double Product = RandomShare(State); Product > Limit; Product *= RandomShare(State))
				{
					++Count;
				}
			}
			return Count;
		}

		// What the world rolls for one shop in one hour. It all comes from one roll of the world's row,
		// so how much gets used (who comes, what there is to break) never moves what comes later.
		struct FHourDice
		{
			std::uint64_t Faults = 0;
			std::uint64_t Customers = 0;
			std::uint64_t Visit = 0;
			std::uint64_t News = 0;
		};

		FHourDice DiceFor(std::uint64_t HourRoll, int Front)
		{
			std::uint64_t Mine = HourRoll + static_cast<std::uint64_t>(Front) * 0xD1B54A32D192ED03ull;
			FHourDice Dice;
			Dice.Faults = NextRandom(Mine);
			Dice.Customers = NextRandom(Mine);
			Dice.Visit = NextRandom(Mine);
			Dice.News = NextRandom(Mine);
			return Dice;
		}

		// A row of a table by its weight, or -1 if none has any.
		template <typename TWeightOf>
		int RandomRow(std::uint64_t& State, int Rows, TWeightOf&& WeightOf)
		{
			double Total = 0.0;
			for (int Row = 0; Row < Rows; ++Row)
			{
				Total += WeightOf(Row);
			}
			if (!(Total > 0.0))
			{
				return -1;
			}
			double Pick = RandomShare(State) * Total;
			int Last = -1;
			for (int Row = 0; Row < Rows; ++Row)
			{
				const double Weight = WeightOf(Row);
				if (Weight > 0.0)
				{
					Last = Row;
					Pick -= Weight;
					if (Pick < 0.0)
					{
						return Row;
					}
				}
			}
			return Last; // rounding, at the very end of the range
		}

		template <typename TRows>
		int CountOf(const TRows& Rows)
		{
			return static_cast<int>(Rows.size());
		}

		template <typename TRows>
		const typename TRows::value_type* RowOf(const TRows& Rows, int Index)
		{
			return Index >= 0 && Index < CountOf(Rows) ? &Rows[static_cast<std::size_t>(Index)] : nullptr;
		}

		constexpr std::uint64_t FindBit(int Find) { return std::uint64_t{ 1 } << Find; }

		float Percent(double Value)
		{
			return static_cast<float>(std::clamp(Value, 0.0, 100.0));
		}

		void AddTo(int& Counter, int More)
		{
			Counter = std::min(MostCounted, Counter + std::min(More, MostCounted));
		}

		int DayOf(const FFronts& Fronts) { return LaunderingSim::DayOf(Fronts.Minute); }
		int HourOf(const FFronts& Fronts) { return static_cast<int>(Fronts.Minute / MinutesPerHour % HoursPerDay); }

		bool IsOn(const FWorld& World)
		{
			return World.Data.bEnabled && World.Setup.bEnabled && World.Money.bEnabled;
		}

		// The shop with its kind of front and its books, or nothing if any of them is missing.
		struct FAt
		{
			FShop* Shop = nullptr;
			const FKind* Kind = nullptr;
			const LaunderingSim::FFrontType* Type = nullptr;
			LaunderingSim::FFront* Books = nullptr;
			explicit operator bool() const { return Shop != nullptr; }
		};

		FAt At(FShop& Shop, const FWorld& World)
		{
			if (!RowOf(World.Money.Fronts, Shop.Front))
			{
				return FAt{};
			}
			LaunderingSim::FFront& Books = World.Money.Fronts[static_cast<std::size_t>(Shop.Front)];
			const FKind* Kind = RowOf(World.Data.Kinds, Books.Type);
			const LaunderingSim::FFrontType* Type = RowOf(World.Setup.FrontTypes, Books.Type);
			return Kind && Kind->bActive && Type ? FAt{ &Shop, Kind, Type, &Books } : FAt{};
		}

		FAt At(FFronts& Fronts, const FWorld& World, int Front)
		{
			for (FShop& Shop : Fronts.Shops)
			{
				if (Shop.Front == Front)
				{
					return At(Shop, World);
				}
			}
			return FAt{};
		}

		// For looking only: nothing below changes the shop through it.
		FAt At(const FFronts& Fronts, const FWorld& World, int Front)
		{
			return At(const_cast<FFronts&>(Fronts), World, Front);
		}

		EResult WhyNot(const FWorld& World)
		{
			return IsOn(World) ? EResult::NoSuchShop : EResult::Off;
		}

		EResult From(LaunderingSim::EResult Result)
		{
			switch (Result)
			{
			case LaunderingSim::EResult::Done:
				return EResult::Done;
			case LaunderingSim::EResult::Off:
				return EResult::Off;
			case LaunderingSim::EResult::NoSuchFront:
				return EResult::NoSuchShop;
			case LaunderingSim::EResult::NotEnoughMoney:
				return EResult::NotEnoughMoney;
			case LaunderingSim::EResult::NoRoom:
				return EResult::NoRoom;
			case LaunderingSim::EResult::AlreadyOwned:
				return EResult::AlreadyYours;
			case LaunderingSim::EResult::BadAmount:
				break;
			}
			return EResult::BadAmount;
		}

		FEvent& Tell(FEvents& Out, const FFronts& Fronts, const FShop& Shop, EEvent Type)
		{
			FEvent Event;
			Event.Type = Type;
			Event.Minute = Fronts.Minute;
			Event.Front = Shop.Front;
			Out.push_back(Event);
			return Out.back();
		}

		int WorkingNow(const FShop& Shop, const LaunderingSim::FFront& Books)
		{
			const auto Dead = std::count_if(Shop.Broken.begin(), Shop.Broken.end(), [&Books](const FBroken& Each) { return Each.Machine < Books.Machines; });
			return std::max(0, Books.Machines - static_cast<int>(Dead));
		}

		int InUseNow(const FShop& Shop)
		{
			std::int64_t Sum = 0;
			for (const int Machines : Shop.InUse)
			{
				Sum += Machines;
			}
			return static_cast<int>(std::min<std::int64_t>(Sum, MostCounted));
		}

		int PeopleNow(const FAt& Here)
		{
			return InUseNow(*Here.Shop) / std::max(1, Here.Kind->MachinesPerVisit);
		}

		int HoursADay(const FAt& Here)
		{
			return std::clamp(Here.Books->OpenHoursPerWeek / DaysPerWeek, 0, HoursPerDay);
		}

		bool IsOpen(const FAt& Here, int Hour)
		{
			return (Hour - Here.Kind->OpenHour + HoursPerDay) % HoursPerDay < HoursADay(Here);
		}

		double FullVisits(const FAt& Here)
		{
			return static_cast<double>(Here.Type->TypicalWeeklySales) / static_cast<double>(std::max<FCents>(1, Here.Kind->SpendPerVisit));
		}

		// What a week can take that nobody really paid, by its soap.
		FCents SoapWashes(const FAt& Here, FCents Supplies)
		{
			const double Share = static_cast<double>(Here.Type->SupplyCostPercent);
			return Share > 0.0 ? static_cast<FCents>(std::llround(static_cast<double>(Supplies) * 100.0 / Share)) : 0;
		}

		template <typename TValueOf>
		double SumOfUpgrades(const FShop& Shop, const FData& Data, TValueOf&& ValueOf)
		{
			double Sum = 0.0;
			for (int Row = 0; Row < std::min(CountOf(Data.Upgrades), MaxUpgrades); ++Row)
			{
				if (HasUpgrade(Shop, Row) && Data.Upgrades[static_cast<std::size_t>(Row)].bActive)
				{
					Sum += ValueOf(Data.Upgrades[static_cast<std::size_t>(Row)]);
				}
			}
			return Sum;
		}

		// Tells the books what a visitor could count: the machines that ran, on average over the week so far.
		void TellBooks(const FAt& Here, const FWorld& World)
		{
			const FShop& Shop = *Here.Shop;
			const int Now = WorkingNow(Shop, *Here.Books);
			const int Ran = Shop.DaysSeen > 0 ? static_cast<int>(std::lround(static_cast<double>(Shop.WorkingSum) / Shop.DaysSeen)) : Now;
			const double Points = SumOfUpgrades(Shop, World.Data, [](const FUpgradeRow& Row) { return static_cast<double>(Row.UncountedPointsAdded); });
			const double Costs = SumOfUpgrades(Shop, World.Data, [](const FUpgradeRow& Row) { return static_cast<double>(Row.WeeklyCost); });
			LaunderingSim::SetShop(World.Money, World.Setup, Shop.Front, std::clamp(Ran, 0, Here.Books->Machines), static_cast<float>(std::clamp(Points, -100.0, 100.0)),
				static_cast<FCents>(std::llround(Costs)));
		}

		// How the day begins goes into the week: what you do today shows tomorrow.
		void CountTheDay(const FAt& Here, const FWorld& World)
		{
			FShop& Shop = *Here.Shop;
			AddTo(Shop.DaysSeen, 1);
			AddTo(Shop.WorkingSum, WorkingNow(Shop, *Here.Books));
			Shop.CareSum += static_cast<double>(Shop.Care);
			TellBooks(Here, World);
		}

		// ----- the machines -----

		// Takes a machine off the list. The seller takes something off for an old one.
		void Runs(FFronts& Fronts, const FAt& Here, const FWorld& World, std::size_t Index, bool bByYou, FEvents& OutEvents)
		{
			const FBroken Was = Here.Shop->Broken[Index];
			Here.Shop->Broken.erase(Here.Shop->Broken.begin() + static_cast<std::ptrdiff_t>(Index));
			FEvent& Event = Tell(OutEvents, Fronts, *Here.Shop, EEvent::MachineFixed);
			Event.Index = Was.Machine;
			Event.bByYou = bByYou;
			if (Was.bOld && Here.Books->SellerOwed > 0)
			{
				LaunderingSim::TakeOffPrice(World.Money, World.Setup, Here.Shop->Front, Here.Kind->OffPerOldMachine);
				if (Here.Books->SellerOwed == 0)
				{
					Tell(OutEvents, Fronts, *Here.Shop, EEvent::SellerPaidOff);
				}
			}
			if (Here.Shop->DaysSeen == 0)
			{
				TellBooks(Here, World);
			}
		}

		// Breaks a machine that works, any of them.
		bool Breaks(std::uint64_t& Dice, const FAt& Here, const FWorld& World, bool bOld, int FixedOn)
		{
			FShop& Shop = *Here.Shop;
			const int Working = WorkingNow(Shop, *Here.Books);
			if (Working <= 0)
			{
				return false;
			}
			FBroken Broken;
			Broken.Fault = RandomRow(Dice, CountOf(World.Data.Faults), [&World](int Row) { return static_cast<double>(World.Data.Faults[static_cast<std::size_t>(Row)].Weight); });
			Broken.bOld = bOld;
			Broken.FixedOn = FixedOn;
			int Left = RandomBelow(Dice, Working);
			for (Broken.Machine = 0; Broken.Machine < Here.Books->Machines; ++Broken.Machine)
			{
				const bool bDead = std::any_of(Shop.Broken.begin(), Shop.Broken.end(), [&Broken](const FBroken& Each) { return Each.Machine == Broken.Machine; });
				if (!bDead && Left-- == 0)
				{
					break;
				}
			}
			if (Broken.Fault < 0 || Broken.Machine >= Here.Books->Machines)
			{
				return false;
			}
			Shop.Broken.push_back(Broken);
			return true;
		}

		// ----- the things people lose -----

		// Something turns up, or -1. Nothing comes twice until everything else in that place has.
		// Your hands did it, so it rolls from your dice.
		int TurnsUp(FFronts& Fronts, FShop& Shop, const FData& Data, EPlace Place, float Chance, bool bRivalsKnowYou)
		{
			if (Place == EPlace::None || !(RandomShare(Fronts.PlayerRandomState) * 100.0 < static_cast<double>(Chance)))
			{
				return -1;
			}
			const auto CanBe = [&](int Row, bool bAgain)
			{
				const FFindRow& Find = Data.Finds[static_cast<std::size_t>(Row)];
				const bool bSeen = (Shop.FindsSeen & FindBit(Row)) != 0;
				return Find.bActive && Find.FoundIn == Place && (bRivalsKnowYou || !Find.bNeedsRivals) && (bAgain ? Find.bRepeats : !bSeen);
			};
			const int Rows = std::min(CountOf(Data.Finds), MaxFinds);
			for (const bool bAgain : { false, true })
			{
				const int Row = RandomRow(Fronts.PlayerRandomState, Rows, [&](int Each) { return CanBe(Each, bAgain) ? 1.0 : 0.0; });
				if (Row >= 0)
				{
					const FFindRow& Find = Data.Finds[static_cast<std::size_t>(Row)];
					Shop.FindsSeen |= FindBit(Row);
					Shop.FindsHeld |= Find.bCanReturn || Find.CashIfKept > 0 ? FindBit(Row) : 0;
					return Row;
				}
			}
			return -1;
		}

		// ----- the office -----

		bool Holds(const FAt& Here, const FData& Data, ECondition Condition)
		{
			const FShop& Shop = *Here.Shop;
			const bool bBusy = Shop.LastWeek.Words != EWords::None && Shop.LastWeek.FullPercent >= Data.Visit.BusyWeekPercent;
			switch (Condition)
			{
			case ECondition::Always:
				return true;
			case ECondition::LateCard:
				return Here.Books->OpenHoursPerWeek > Here.Type->StandardOpenHoursPerWeek;
			case ECondition::AllMachinesWork:
				return WorkingNow(Shop, *Here.Books) == Here.Books->Machines;
			case ECondition::NoOldFaults:
				return std::none_of(Shop.Broken.begin(), Shop.Broken.end(), [](const FBroken& Each) { return Each.bOld; });
			case ECondition::NoSparePile:
				return Shop.Pile <= Data.Visit.SparePileBoxes;
			case ECondition::TableHasSoap:
				return Shop.OnTable > 0;
			case ECondition::ChairsBusy:
				return PeopleNow(Here) >= Data.Visit.ChairsBusyFrom;
			case ECondition::BagsOnShelf:
			case ECondition::WeekWasBusy:
				return bBusy;
			case ECondition::WeekHadNews:
				return Shop.LastWeek.News >= 0 && Shop.LastWeek.News != Data.OrdinaryWeek;
			case ECondition::Never:
			case ECondition::Count:
				break;
			}
			return false;
		}

		// Decides on a visit, once a week when the books have closed. Never two in LeastWeeksBetween.
		void PlanVisit(FFronts& Fronts, FShop& Shop, const FVisitRules& Rules)
		{
			if (Shop.Visit.Step != EVisitStep::None)
			{
				return; // he's coming already, and looks at every page since the last time
			}
			int Day = DayOf(Fronts) + Rules.LetterAfterDays + Rules.VisitAfterLetterDays;
			const bool bNew = Shop.LastVisitOn == 0;
			const bool bRoutine = bNew ? Shop.WeeksClosed + 1 >= Rules.FirstVisitWeek : Day - Shop.LastVisitOn >= Rules.RoutineEveryWeeks * DaysPerWeek;
			if (!bRoutine && !(Shop.WaitingSize > 0.f))
			{
				return;
			}
			Day = bNew ? Day : std::max(Day, Shop.LastVisitOn + Rules.LeastWeeksBetween * DaysPerWeek);
			Shop.Visit = FVisit{};
			Shop.Visit.Step = EVisitStep::Planned;
			Shop.Visit.Day = Day;
			Shop.Visit.LetterDay = Day - Rules.VisitAfterLetterDays;
		}

		// He comes in with his bag. He asks about the weakest things on your last page first.
		void HeComes(FFronts& Fronts, const FAt& Here, const FWorld& World, std::uint64_t Dice, FEvents& OutEvents)
		{
			FShop& Shop = *Here.Shop;
			Shop.Visit.Step = EVisitStep::Here;
			Shop.Visit.Asked.clear();
			Shop.LastVisitOn = DayOf(Fronts);
			const LaunderingSim::FBooks& Page = Here.Books->LastWeek;
			struct FWeak
			{
				FCents Supports;
				ETopic About;
			};
			const std::size_t Most = 3;
			FWeak Weakest[Most] = { { Page.Capacity, ETopic::Machines }, { Page.SupplySupport, ETopic::Supplies }, { Page.TrafficSupport, ETopic::Customers } };
			std::stable_sort(std::begin(Weakest), std::end(Weakest), [](const FWeak& One, const FWeak& Two) { return One.Supports < Two.Supports; });
			for (int Number = 0; Number < std::min(World.Data.Visit.QuestionsToYou, static_cast<int>(Most)); ++Number)
			{
				FAsked Asked;
				Asked.Question = RandomRow(Dice, CountOf(World.Data.Questions), [&](int Row)
				{
					const FQuestionRow& Question = World.Data.Questions[static_cast<std::size_t>(Row)];
					return Question.bActive && !Question.bToAttendant && Question.About == Weakest[Number].About ? 1.0 : 0.0;
				});
				if (Asked.Question >= 0)
				{
					Shop.Visit.Asked.push_back(Asked);
				}
			}
			Tell(OutEvents, Fronts, Shop, EEvent::VisitStarted).bAudit = Shop.WaitingSize > 0.f;
		}

		// The attendant tells him the truth, he leaves his card, and what he wrote down goes on.
		void HeGoes(FFronts& Fronts, const FAt& Here, const FWorld& World, LaunderingSim::FSignals& OutSignals, FEvents& OutEvents)
		{
			FShop& Shop = *Here.Shop;
			const FVisitRules& Rules = World.Data.Visit;
			for (FAsked& Asked : Shop.Visit.Asked)
			{
				Asked.Answer = Asked.Answer == EAnswered::Waiting ? EAnswered::Nothing : Asked.Answer;
			}
			// Your last answer sends him off early, so what he asks the attendant can't go by the hour he
			// leaves. The world's row moves one step an hour: go back to where it stood when he was due.
			const int Since = (DayOf(Fronts) - Shop.Visit.Day) * HoursPerDay + HourOf(Fronts) - Rules.VisitHour;
			std::uint64_t Then = Fronts.RandomState - static_cast<std::uint64_t>(Since) * RowStep;
			std::uint64_t Dice = DiceFor(NextRandom(Then), Shop.Front).Visit ^ AttendantDice;
			for (int Number = 0; Number < Rules.QuestionsToAttendant; ++Number)
			{
				FAsked Asked;
				Asked.Question = RandomRow(Dice, CountOf(World.Data.Questions), [&World](int Row)
				{
					const FQuestionRow& Question = World.Data.Questions[static_cast<std::size_t>(Row)];
					return Question.bActive && Question.bToAttendant ? 1.0 : 0.0;
				});
				if (Asked.Question >= 0)
				{
					Asked.Answer = Holds(Here, World.Data, World.Data.Questions[static_cast<std::size_t>(Asked.Question)].TrueHelpsWhen) ? EAnswered::Helped : EAnswered::Nothing;
					Shop.Visit.Asked.push_back(Asked);
				}
			}
			int Good = 0;
			int Caught = 0;
			for (const FAsked& Asked : Shop.Visit.Asked)
			{
				Good += Asked.Answer == EAnswered::Helped ? 1 : 0;
				Caught += Asked.Answer == EAnswered::Caught ? 1 : 0;
			}
			const bool bNoted = Shop.WaitingSize > 0.f;
			const float Counts = std::max(0.f, 1.f - static_cast<float>(Good) * Rules.GoodAnswerShare + static_cast<float>(Caught) * Rules.CaughtLieShare);
			if (bNoted && Counts > 0.f)
			{
				LaunderingSim::FSignal Signal;
				Signal.Signal = LaunderingSim::ESignal::FrontDoesntAddUp;
				Signal.Minute = Fronts.Minute;
				Signal.Size = Shop.WaitingSize * Counts;
				Signal.AmountCents = Shop.WaitingCents;
				Signal.Link = LaunderingSim::ELink::Front;
				Signal.LinkId = Shop.Front;
				OutSignals.push_back(Signal);
			}
			FEvent& Event = Tell(OutEvents, Fronts, Shop, EEvent::VisitAnswered);
			Event.Count = Good;
			Event.bAudit = bNoted;
			if (!bNoted)
			{
				AddTo(Shop.InOrder, 1);
				Tell(OutEvents, Fronts, Shop, EEvent::AuditPassed);
			}
			Shop.WaitingSize = 0.f;
			Shop.WaitingCents = 0;
			Shop.Visit.Step = EVisitStep::None;
		}

		// ----- the week -----

		int RandomNews(std::uint64_t Dice, const FData& Data)
		{
			return RandomRow(Dice, CountOf(Data.News), [&Data](int Row)
			{
				const FNewsRow& News = Data.News[static_cast<std::size_t>(Row)];
				return News.bActive ? static_cast<double>(News.Weight) : 0.0;
			});
		}

		EWords WordsFor(const FAt& Here, const FData& Data, float FullPercent)
		{
			const FShop& Shop = *Here.Shop;
			if (!Shop.bPageWritten)
			{
				return EWords::NoPage;
			}
			const FCents Till = Here.Books->LastWeek.CashThroughTill; // what the page says, and anything added since
			if (Till <= 0)
			{
				return FullPercent >= Data.Visit.BusyWeekPercent ? EWords::HonestBusy : EWords::HonestQuiet;
			}
			// She knows who came in and what ran, so she goes by those. The soap is printed on its box.
			const LaunderingSim::FBooks& Page = Here.Books->LastWeek;
			const double Hides = static_cast<double>(std::max<FCents>(0, std::min(Page.Capacity, Page.TrafficSupport) - Page.RealSales));
			const double Wrote = static_cast<double>(Till);
			if (Wrote > Hides && !Shop.bPageFits)
			{
				return Wrote > Hides * static_cast<double>(Here.Kind->FarOverFromShare) ? EWords::FarOver : EWords::Over;
			}
			return Wrote > Hides * static_cast<double>(Here.Kind->EdgeFromShare) ? EWords::Edge : EWords::Under;
		}

		// The books have just closed. Size is by how much they don't add up, 0 if they do.
		void CloseWeek(FFronts& Fronts, const FAt& Here, const FWorld& World, std::uint64_t Dice, float Size, FCents Gap, FEvents& OutEvents)
		{
			FShop& Shop = *Here.Shop;
			const FKind& Kind = *Here.Kind;
			// Cash put through the till some other way after you wrote is not part of the page that fit.
			if (Shop.bPageWritten && Shop.bPageFits && Here.Books->LastWeek.CashThroughTill == Shop.WrittenIn)
			{
				Size = 0.f; // it was fine when you wrote it, and nobody writes to you about one good evening
				Gap = 0;
			}
			const double Came = static_cast<double>(Shop.Served) + static_cast<double>(Shop.TurnedAway);
			const double Walkouts = Came > 0.0 ? 100.0 * Shop.TurnedAway / Came : 0.0;

			FLastWeek Last;
			Last.FullPercent = static_cast<float>(std::min(1e6, 100.0 * Shop.Served / std::max(1.0, FullVisits(Here))));
			Last.News = Shop.News;
			Last.TurnedAway = Shop.TurnedAway;
			Last.Words = WordsFor(Here, World.Data, Last.FullPercent);
			Shop.LastWeek = Last;

			Tell(OutEvents, Fronts, Shop, EEvent::PageClosed).Cents = Shop.WrittenIn;
			if (Shop.bPageWritten && !(Size > 0.f))
			{
				Tell(OutEvents, Fronts, Shop, EEvent::WeekClean);
			}
			if (Here.Books->LastWeek.PaidToSeller > 0 && Here.Books->SellerOwed == 0)
			{
				Tell(OutEvents, Fronts, Shop, EEvent::SellerPaidOff);
			}

			// What the town says about it by next week. A first week that was only a few days long counts for as many.
			const double Care = Shop.DaysSeen > 0 ? Shop.CareSum / Shop.DaysSeen : static_cast<double>(Shop.Care);
			const double Deserves = static_cast<double>(Kind.WordUntendedPercent) + static_cast<double>(Kind.WordPerCare) * (Care - static_cast<double>(Kind.AttendantCare))
				+ static_cast<double>(Kind.WordPerTableBox) * Shop.GivenAway - static_cast<double>(Kind.WordLostPerWalkout) * Walkouts;
			const double Moves = static_cast<double>(Kind.WordMoveShare) * std::min(1.0, static_cast<double>(Shop.DaysSeen) / DaysPerWeek);
			const double Word = static_cast<double>(Shop.WordPercent);
			Shop.WordPercent = Percent(Word + Moves * (std::clamp(Deserves, 0.0, 100.0) - Word));

			Shop.WaitingSize = std::min(MostWaiting, Shop.WaitingSize + std::max(0.f, Size));
			Shop.WaitingCents = std::min(LaunderingSim::MostInAWeek, Shop.WaitingCents + std::clamp<FCents>(Gap, 0, LaunderingSim::MostInAWeek));

			AddTo(Shop.WeeksClosed, 1);
			Shop.LastClosedOn = DayOf(Fronts);
			Shop.Served = 0;
			Shop.TurnedAway = 0;
			Shop.DaysSeen = 0;
			Shop.CareSum = 0.0;
			Shop.WorkingSum = 0;
			Shop.GivenAway = 0;
			Shop.bPageWritten = false;
			Shop.bPageFits = false;
			Shop.WrittenIn = 0;
			Shop.OnTruck = Shop.Ordered;
			Shop.Ordered = 0;
			Shop.News = Shop.NextNews;
			Shop.NextNews = RandomNews(Dice, World.Data);
			Shop.bHeardNext = false;
			PlanVisit(Fronts, Shop, World.Data.Visit);
			TellBooks(Here, World);
		}

		// ----- the day and the hour -----

		void Midnight(FFronts& Fronts, const FAt& Here, const FWorld& World, std::uint64_t Dice, FEvents& OutEvents)
		{
			FShop& Shop = *Here.Shop;
			const FKind& Kind = *Here.Kind;
			const int Day = DayOf(Fronts);
			Shop.Care = std::max(Kind.AttendantCare, Percent(static_cast<double>(Shop.Care) - static_cast<double>(Kind.CareFadePerDay)));
			for (std::size_t Index = Shop.Broken.size(); Index-- > 0;)
			{
				if (Shop.Broken[Index].FixedOn > 0 && Shop.Broken[Index].FixedOn <= Day)
				{
					Runs(Fronts, Here, World, Index, false, OutEvents);
				}
			}
			if (RandomShare(Dice) * DaysPerWeek < static_cast<double>(Kind.NewFaultsPerWeek) && Breaks(Dice, Here, World, false, Day + Kind.AttendantFixDays))
			{
				Tell(OutEvents, Fronts, Shop, EEvent::MachineBroke).Index = Shop.Broken.back().Machine;
			}
			const int Taken = std::min(Shop.OnTable, Kind.TableTakenPerDay);
			Shop.OnTable -= Taken;
			AddTo(Shop.GivenAway, Taken);
			CountTheDay(Here, World);
		}

		// The truck and the mail come as the door opens.
		void Morning(FFronts& Fronts, const FAt& Here, const FWorld& World, FEvents& OutEvents)
		{
			FShop& Shop = *Here.Shop;
			const int Day = DayOf(Fronts);
			if (Shop.OnTruck > 0 && Day > Shop.LastClosedOn)
			{
				// The driver unloads what the bank can pay for.
				const FCents Price = std::max<FCents>(1, Here.Kind->BoxPrice);
				int Boxes = static_cast<int>(std::min<FCents>(Shop.OnTruck, World.Money.Bank / Price));
				Boxes = Boxes > 0 && LaunderingSim::BuySupplies(World.Money, World.Setup, Shop.Front, Price * Boxes) == LaunderingSim::EResult::Done ? Boxes : 0;
				Shop.OnTruck = 0;
				AddTo(Shop.Pile, Boxes);
				Tell(OutEvents, Fronts, Shop, EEvent::SoapCame).Count = Boxes;
			}
			if (Shop.Visit.Step == EVisitStep::Planned && Day >= Shop.Visit.LetterDay && Day >= Fronts.AwayUntilDay)
			{
				Shop.Visit.Step = EVisitStep::Lettered;
				Shop.Visit.Day = std::max(Shop.Visit.Day, Day + World.Data.Visit.VisitAfterLetterDays); // a late letter still gives notice
				FEvent& Letter = Tell(OutEvents, Fronts, Shop, EEvent::LetterSent);
				Letter.Day = Shop.Visit.Day;
				Letter.bAudit = Shop.WaitingSize > 0.f;
			}
		}

		// How many people are likely to come in one hour of today.
		double Expected(const FFronts& Fronts, const FAt& Here, const FWorld& World, int Hour)
		{
			const FShop& Shop = *Here.Shop;
			const int Weekday = static_cast<int>(LaunderingSim::WeekdayOf(World.Setup.Rules, DayOf(Fronts)));
			const FNewsRow* News = RowOf(World.Data.News, Shop.News);
			const double More = SumOfUpgrades(Shop, World.Data, [](const FUpgradeRow& Row) { return static_cast<double>(Row.VisitsPercentAdded); });
			const double Week = FullVisits(Here) * static_cast<double>(Shop.WordPercent) / 100.0 * (News ? static_cast<double>(News->VisitsPercent) / 100.0 : 1.0) * (1.0 + More / 100.0);
			return std::min(MostAnHour, Week * static_cast<double>(Here.Kind->HourShare[Weekday][Hour]));
		}

		void Customers(FFronts& Fronts, const FAt& Here, const FWorld& World, std::uint64_t Dice, FEvents& OutEvents)
		{
			FShop& Shop = *Here.Shop;
			const FKind& Kind = *Here.Kind;
			const int Hour = HourOf(Fronts);
			Shop.InUse.resize(static_cast<std::size_t>(std::max(1, Kind.HoursPerVisit)), 0);
			Shop.InUse.erase(Shop.InUse.begin());
			Shop.InUse.push_back(0);
			if (!IsOpen(Here, Hour))
			{
				std::fill(Shop.InUse.begin(), Shop.InUse.end(), 0);
				return;
			}
			const int Came = RandomCount(Dice, Expected(Fronts, Here, World, Hour));
			const int Each = std::max(1, Kind.MachinesPerVisit);
			const int Took = std::min(Came, std::max(0, WorkingNow(Shop, *Here.Books) - InUseNow(Shop)) / Each);
			Shop.InUse.back() = Took * Each;
			AddTo(Shop.Served, Took);
			if (Took > 0)
			{
				LaunderingSim::RecordRealSales(World.Money, World.Setup, Shop.Front, Kind.SpendPerVisit * Took);
			}
			if (Came > Took)
			{
				AddTo(Shop.TurnedAway, Came - Took);
				Tell(OutEvents, Fronts, Shop, EEvent::CustomerLeft).Count = Came - Took;
			}
		}

		void Visitor(FFronts& Fronts, const FAt& Here, const FWorld& World, std::uint64_t Dice, LaunderingSim::FSignals& OutSignals, FEvents& OutEvents)
		{
			const FVisit& Visit = Here.Shop->Visit;
			const int Hours = (DayOf(Fronts) - Visit.Day) * HoursPerDay + HourOf(Fronts) - World.Data.Visit.VisitHour;
			if (Visit.Step == EVisitStep::Lettered && Hours >= 0)
			{
				HeComes(Fronts, Here, World, Dice, OutEvents);
			}
			else if (Visit.Step == EVisitStep::Here && Hours >= Here.Kind->HoursPerVisit)
			{
				HeGoes(Fronts, Here, World, OutSignals, OutEvents); // his wash is done
			}
		}

		// How much the page could take on top right now. Who comes in after you've written it makes a small
		// shop's week look better and a full one's worse, so this leaves room for the rest of the day's customers.
		FCents LineNow(const FFronts& Fronts, const FAt& Here, const FWorld& World)
		{
			double Coming = 0.0;
			for (int Hour = HourOf(Fronts) + 1; Hour < static_cast<int>(World.Money.NextBooksMinute / MinutesPerHour % HoursPerDay); ++Hour)
			{
				Coming += IsOpen(Here, Hour) ? Expected(Fronts, Here, World, Hour) : 0.0;
			}
			const LaunderingSim::FFrontLimit Limit = LaunderingSim::FrontLimit(World.Money, World.Setup, Here.Shop->Front);
			const FCents Sales = static_cast<FCents>(std::llround(Coming * static_cast<double>(Here.Kind->SpendPerVisit)));
			return std::clamp<FCents>(Limit.Capacity - Limit.ReportedSoFar - Sales, 0, Limit.Room);
		}

		// The books up to Now, which may close a week.
		void RunBooks(FFronts& Fronts, const FWorld& World, FMinute Now, std::uint64_t HourRoll, LaunderingSim::FSignals& OutSignals, LaunderingSim::FEvents& OutMoney, FEvents& OutEvents)
		{
			LaunderingSim::FSignals Signals;
			LaunderingSim::FEvents Money;
			LaunderingSim::AdvanceTo(World.Money, World.Setup, Now, Signals, Money);
			for (FShop& Shop : Fronts.Shops)
			{
				const FAt Here = At(Shop, World);
				const auto Closed = std::find_if(Money.begin(), Money.end(), [&Shop](const LaunderingSim::FEvent& Event) { return Event.Type == LaunderingSim::EEventType::BooksClosed && Event.Front == Shop.Front; });
				if (!Here || Closed == Money.end())
				{
					continue;
				}
				// A page that doesn't add up waits here for the visit.
				float Size = 0.f;
				FCents Gap = 0;
				std::erase_if(Signals, [&](const LaunderingSim::FSignal& Signal)
				{
					const bool bThis = Signal.Signal == LaunderingSim::ESignal::FrontDoesntAddUp && Signal.LinkId == Shop.Front;
					Size += bThis ? Signal.Size : 0.f;
					Gap += bThis ? Signal.AmountCents : 0;
					return bThis;
				});
				CloseWeek(Fronts, Here, World, DiceFor(HourRoll, Shop.Front).News, Size, Gap, OutEvents);
			}
			OutSignals.insert(OutSignals.end(), Signals.begin(), Signals.end());
			OutMoney.insert(OutMoney.end(), Money.begin(), Money.end());
		}
	}

	FFronts NewFronts(const FData& Data, std::uint64_t Seed, FMinute Minute)
	{
		FFronts Fronts;
		if (Data.bEnabled)
		{
			Fronts.Minute = std::max<FMinute>(0, Minute);
			Fronts.RandomState = Seed;
			Fronts.PlayerRandomState = FirstPlayerDice(Seed);
		}
		return Fronts;
	}

	std::uint64_t FirstPlayerDice(std::uint64_t WorldDice)
	{
		std::uint64_t State = WorldDice ^ 0x5851F42D4C957F2Dull;
		return NextRandom(State);
	}

	EResult Buy(FFronts& Fronts, const FWorld& World, int Type, int& OutFront)
	{
		OutFront = -1;
		if (!IsOn(World))
		{
			return EResult::Off;
		}
		const FKind* Kind = RowOf(World.Data.Kinds, Type);
		if (!Kind || !Kind->bActive)
		{
			return EResult::NotOffered;
		}
		const LaunderingSim::EResult Bought = LaunderingSim::BuyFrontOnTerms(World.Money, World.Setup, Type, OutFront);
		if (Bought != LaunderingSim::EResult::Done)
		{
			return From(Bought);
		}
		FShop Shop;
		Shop.Front = OutFront;
		Shop.WordPercent = Kind->StartWordPercent;
		Shop.Care = Kind->AttendantCare;
		Shop.News = World.Data.OrdinaryWeek; // the first two weeks are ordinary ones, so nobody's first page is a disaster
		Shop.NextNews = World.Data.OrdinaryWeek;
		Shop.LastClosedOn = DayOf(Fronts);
		Fronts.Shops.push_back(Shop);
		const FAt Here = At(Fronts, World, OutFront);
		for (int Number = 0; Number < Kind->BrokenAtStart; ++Number)
		{
			if (!Breaks(Fronts.PlayerRandomState, Here, World, true, 0))
			{
				break;
			}
		}
		CountTheDay(Here, World);
		return EResult::Done;
	}

	void AdvanceTo(FFronts& Fronts, const FWorld& World, FMinute Minute, LaunderingSim::FSignals& OutSignals, LaunderingSim::FEvents& OutMoney, FEvents& OutEvents)
	{
		if (!IsOn(World))
		{
			LaunderingSim::AdvanceTo(World.Money, World.Setup, Minute, OutSignals, OutMoney);
			return;
		}
		// The shops and the bank only ever move together, and nothing was done on a day to come.
		// A damaged save that says otherwise goes by the bank.
		Fronts.Minute = World.Money.Minute;
		const int Today = DayOf(Fronts);
		for (FShop& Shop : Fronts.Shops)
		{
			for (int* Day : { &Shop.MoppedOn, &Shop.LintedOn, &Shop.FoldedOn, &Shop.LastClosedOn, &Shop.LastVisitOn })
			{
				*Day = std::min(*Day, Today);
			}
		}
		if (Minute <= Fronts.Minute)
		{
			return;
		}
		if (Fronts.Shops.empty())
		{
			Fronts.RandomState += static_cast<std::uint64_t>(Minute / MinutesPerHour - Fronts.Minute / MinutesPerHour) * RowStep; // the row goes by the clock before you buy, too
		}
		else
		{
			for (FMinute Hour = (Fronts.Minute / MinutesPerHour + 1) * MinutesPerHour; Hour <= Minute; Hour += MinutesPerHour)
			{
				Fronts.Minute = Hour;
				const std::uint64_t HourRoll = NextRandom(Fronts.RandomState); // the world's only roll, whatever anyone did
				RunBooks(Fronts, World, Hour, HourRoll, OutSignals, OutMoney, OutEvents);
				for (FShop& Shop : Fronts.Shops)
				{
					const FAt Here = At(Shop, World);
					if (!Here)
					{
						continue;
					}
					const FHourDice Dice = DiceFor(HourRoll, Shop.Front);
					if (HourOf(Fronts) == 0)
					{
						Midnight(Fronts, Here, World, Dice.Faults, OutEvents);
					}
					if (HourOf(Fronts) == Here.Kind->OpenHour)
					{
						Morning(Fronts, Here, World, OutEvents);
					}
					Customers(Fronts, Here, World, Dice.Customers, OutEvents);
					Visitor(Fronts, Here, World, Dice.Visit, OutSignals, OutEvents);
				}
			}
		}
		Fronts.Minute = Minute;
		std::uint64_t Coming = Fronts.RandomState; // part of an hour: a look at the next one's roll, without using it up
		RunBooks(Fronts, World, Minute, NextRandom(Coming), OutSignals, OutMoney, OutEvents);
	}

	void LockedUp(FFronts& Fronts, const FData& Data, int HomeDay, FEvents& OutEvents)
	{
		if (!Data.bEnabled)
		{
			return;
		}
		Fronts.AwayUntilDay = std::max(Fronts.AwayUntilDay, HomeDay);
		for (FShop& Shop : Fronts.Shops)
		{
			if (Shop.Visit.Step == EVisitStep::Lettered && Shop.Visit.Day <= HomeDay)
			{
				Shop.Visit.Step = EVisitStep::Planned;
				Tell(OutEvents, Fronts, Shop, EEvent::VisitPutOff).Day = HomeDay;
			}
		}
	}

	void CameHome(FFronts& Fronts, const FData& Data)
	{
		if (Data.bEnabled)
		{
			Fronts.AwayUntilDay = std::min(Fronts.AwayUntilDay, DayOf(Fronts));
		}
	}

	// ----- your hands -----

	EResult SayHello(FFronts& Fronts, const FWorld& World, int Front, EWords& OutWords)
	{
		OutWords = EWords::None;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		OutWords = Here.Shop->LastWeek.Words;
		const FNewsRow* Next = RowOf(World.Data.News, Here.Shop->NextNews);
		Here.Shop->bHeardNext = Here.Shop->bHeardNext || (Next && Next->HeardFrom < 0); // the radio is always on
		return EResult::Done;
	}

	namespace
	{
		// A chore that is worth doing once a day: a clean floor can't get cleaner.
		EResult Once(FFronts& Fronts, const FAt& Here, const FWorld& World, EChore Chore, int& LastOn, bool bRivalsKnowYou, int& OutFind)
		{
			if (LastOn == DayOf(Fronts))
			{
				return EResult::NothingToDo;
			}
			LastOn = DayOf(Fronts);
			const FChoreRow& Row = World.Data.Chores[static_cast<int>(Chore)];
			Here.Shop->Care = Percent(static_cast<double>(Here.Shop->Care) + static_cast<double>(Row.CarePoints));
			OutFind = TurnsUp(Fronts, *Here.Shop, World.Data, Row.FindsIn, Row.FindPercent, bRivalsKnowYou);
			return EResult::Done;
		}
	}

	EResult Mop(FFronts& Fronts, const FWorld& World, int Front)
	{
		const FAt Here = At(Fronts, World, Front);
		int Nothing = -1;
		return IsOn(World) && Here ? Once(Fronts, Here, World, EChore::Mop, Here.Shop->MoppedOn, false, Nothing) : WhyNot(World);
	}

	EResult ClearLint(FFronts& Fronts, const FWorld& World, int Front, bool bRivalsKnowYou, int& OutFind)
	{
		OutFind = -1;
		const FAt Here = At(Fronts, World, Front);
		return IsOn(World) && Here ? Once(Fronts, Here, World, EChore::Lint, Here.Shop->LintedOn, bRivalsKnowYou, OutFind) : WhyNot(World);
	}

	EResult Fold(FFronts& Fronts, const FWorld& World, int Front, int Regular, bool bRivalsKnowYou, int& OutFind)
	{
		OutFind = -1;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		if (!IsIn(Fronts, World, Front, Regular))
		{
			return EResult::NotHere;
		}
		const FNewsRow* Next = RowOf(World.Data.News, Here.Shop->NextNews);
		Here.Shop->bHeardNext = Here.Shop->bHeardNext || (Next && Next->HeardFrom == Regular);
		return Once(Fronts, Here, World, EChore::Fold, Here.Shop->FoldedOn, bRivalsKnowYou, OutFind);
	}

	namespace
	{
		int BrokenAt(const FShop& Shop, int Machine)
		{
			const auto Found = std::find_if(Shop.Broken.begin(), Shop.Broken.end(), [Machine](const FBroken& Each) { return Each.Machine == Machine; });
			return Found == Shop.Broken.end() ? -1 : static_cast<int>(Found - Shop.Broken.begin());
		}
	}

	EResult FixMachine(FFronts& Fronts, const FWorld& World, int Front, int Machine, bool bRivalsKnowYou, FCents& OutCost, int& OutFind, FEvents& OutEvents)
	{
		OutCost = 0;
		OutFind = -1;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const int Index = BrokenAt(*Here.Shop, Machine);
		if (Index < 0)
		{
			return EResult::NothingToDo;
		}
		if (const FFaultRow* Fault = RowOf(World.Data.Faults, Here.Shop->Broken[static_cast<std::size_t>(Index)].Fault))
		{
			OutCost = Fault->Part;
			OutFind = TurnsUp(Fronts, *Here.Shop, World.Data, Fault->HoldsFind, 100.f, bRivalsKnowYou);
		}
		Runs(Fronts, Here, World, static_cast<std::size_t>(Index), true, OutEvents);
		return EResult::Done;
	}

	EResult CallRepairman(FFronts& Fronts, const FWorld& World, int Front, int Machine, FCents& OutCost)
	{
		OutCost = 0;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const int Index = BrokenAt(*Here.Shop, Machine);
		if (Index < 0)
		{
			return EResult::NothingToDo;
		}
		FBroken& Broken = Here.Shop->Broken[static_cast<std::size_t>(Index)];
		const FFaultRow* Fault = RowOf(World.Data.Faults, Broken.Fault);
		const int Day = DayOf(Fronts) + (Fault ? Fault->RepairmanDays : 0);
		if (!Fault || (Broken.FixedOn > 0 && Broken.FixedOn <= Day))
		{
			return EResult::NothingToDo; // somebody is coming as soon as he could
		}
		Broken.FixedOn = Day;
		OutCost = Fault->Repairman;
		return EResult::Done;
	}

	EResult FillTable(FFronts& Fronts, const FWorld& World, int Front)
	{
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const int Boxes = std::min(Here.Shop->Pile, Here.Kind->TableBoxes - Here.Shop->OnTable);
		if (Boxes <= 0)
		{
			return EResult::NothingToDo;
		}
		Here.Shop->Pile -= Boxes;
		Here.Shop->OnTable += Boxes;
		return EResult::Done;
	}

	namespace
	{
		// The row of a find that is in your pocket, or null.
		const FFindRow* InPocket(const FShop& Shop, const FData& Data, int Find)
		{
			const FFindRow* Row = Find < MaxFinds ? RowOf(Data.Finds, Find) : nullptr;
			return Row && (Shop.FindsHeld & FindBit(Find)) != 0 ? Row : nullptr;
		}
	}

	EResult ReturnFind(FFronts& Fronts, const FWorld& World, int Front, int Find, FEvents& OutEvents)
	{
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const FFindRow* Row = InPocket(*Here.Shop, World.Data, Find);
		if (!Row || !Row->bCanReturn)
		{
			return EResult::NothingToDo;
		}
		if (Row->Regular >= 0 && !IsIn(Fronts, World, Front, Row->Regular))
		{
			return EResult::NotHere;
		}
		Here.Shop->FindsHeld &= ~FindBit(Find);
		Here.Shop->WordPercent = Percent(static_cast<double>(Here.Shop->WordPercent) + static_cast<double>(Row->WordIfReturned));
		Tell(OutEvents, Fronts, *Here.Shop, EEvent::FindReturned).Index = Find;
		return EResult::Done;
	}

	EResult KeepFind(FFronts& Fronts, const FWorld& World, int Front, int Find, FCents& OutCash)
	{
		OutCash = 0;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const FFindRow* Row = InPocket(*Here.Shop, World.Data, Find);
		if (!Row)
		{
			return EResult::NothingToDo;
		}
		Here.Shop->FindsHeld &= ~FindBit(Find);
		OutCash = Row->CashIfKept;
		return EResult::Done;
	}

	EResult PaySeller(FFronts& Fronts, const FWorld& World, int Front, FCents Cents, FCents& OutPaid, FEvents& OutEvents)
	{
		OutPaid = 0;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const EResult Result = From(LaunderingSim::PaySeller(World.Money, World.Setup, Front, Cents, OutPaid));
		if (Result == EResult::Done && Here.Books->SellerOwed == 0)
		{
			Tell(OutEvents, Fronts, *Here.Shop, EEvent::SellerPaidOff);
		}
		return Result;
	}

	EResult BuyUpgrade(FFronts& Fronts, const FWorld& World, int Front, int Upgrade)
	{
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const FUpgradeRow* Row = Upgrade < MaxUpgrades ? RowOf(World.Data.Upgrades, Upgrade) : nullptr;
		if (!Row || !Row->bActive)
		{
			return EResult::NotOffered;
		}
		if (HasUpgrade(*Here.Shop, Upgrade))
		{
			return EResult::NothingToDo;
		}
		const EResult Paid = Row->Price > 0 ? From(LaunderingSim::PayFromBank(World.Money, World.Setup, Row->Price)) : EResult::Done;
		if (Paid == EResult::Done)
		{
			Here.Shop->Upgrades |= std::uint32_t{ 1 } << Upgrade;
			TellBooks(Here, World);
		}
		return Paid;
	}

	// ----- the page -----

	FPage PageOf(const FFronts& Fronts, const FWorld& World, int Front, bool bSeesLine)
	{
		FPage Page;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return Page;
		}
		const LaunderingSim::FBooks& Week = Here.Books->ThisWeek;
		Page.bCanWrite = !Here.Shop->bPageWritten && DayOf(Fronts) == LaunderingSim::DayOf(World.Money.NextBooksMinute) && HourOf(Fronts) >= Here.Kind->OpenHour;
		Page.InTheBoxes = Week.RealSales;
		Page.SoapFor = SoapWashes(Here, Week.ExtraSupplies);
		Page.Line = bSeesLine ? LineNow(Fronts, Here, World) : -1;
		Page.BoxesInBack = Here.Shop->Pile;
		Page.MostBoxes = Here.Kind->MostBoxesAnOrder;
		Page.BoxPrice = Here.Kind->BoxPrice;
		Page.BoxWashes = SoapWashes(Here, Here.Kind->BoxPrice);
		Page.SellerOwed = Here.Books->SellerOwed;
		return Page;
	}

	EResult WritePage(FFronts& Fronts, const FWorld& World, int Front, FCents Cash, int Boxes)
	{
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const FPage Page = PageOf(Fronts, World, Front, false);
		if (!Page.bCanWrite)
		{
			return EResult::NotNow;
		}
		if (Cash < 0 || Boxes < 0 || Boxes > Page.MostBoxes)
		{
			return EResult::BadAmount;
		}
		if (Cash > Page.SoapFor)
		{
			return EResult::NoSoap;
		}
		const bool bFits = Cash <= LineNow(Fronts, Here, World);
		if (Cash > 0)
		{
			const EResult Put = From(LaunderingSim::PutCashThroughTill(World.Money, World.Setup, Front, Cash));
			if (Put != EResult::Done)
			{
				return Put;
			}
		}
		Here.Shop->bPageWritten = true;
		Here.Shop->WrittenIn = Cash;
		Here.Shop->bPageFits = bFits;
		Here.Shop->Ordered = Boxes;
		return EResult::Done;
	}

	// ----- the visit -----

	int QuestionNow(const FFronts& Fronts, int Front)
	{
		const FShop* Shop = Find(Fronts, Front);
		if (Shop && Shop->Visit.Step == EVisitStep::Here)
		{
			for (const FAsked& Asked : Shop->Visit.Asked)
			{
				if (Asked.Answer == EAnswered::Waiting)
				{
					return Asked.Question;
				}
			}
		}
		return -1;
	}

	EResult Answer(FFronts& Fronts, const FWorld& World, int Front, EReply Reply, EAnswered& OutAnswered, LaunderingSim::FSignals& OutSignals, FEvents& OutEvents)
	{
		OutAnswered = EAnswered::Nothing;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return WhyNot(World);
		}
		const FQuestionRow* Question = RowOf(World.Data.Questions, QuestionNow(Fronts, Front));
		if (!Question)
		{
			return EResult::NothingToDo;
		}
		if (Reply == EReply::Truth)
		{
			OutAnswered = Holds(Here, World.Data, Question->TrueHelpsWhen) ? EAnswered::Helped : EAnswered::Nothing;
		}
		else if (Reply == EReply::Story)
		{
			OutAnswered = Holds(Here, World.Data, Question->StoryHoldsWhen) ? EAnswered::Helped : EAnswered::Caught;
		}
		std::vector<FAsked>& Asked = Here.Shop->Visit.Asked;
		std::find_if(Asked.begin(), Asked.end(), [](const FAsked& Each) { return Each.Answer == EAnswered::Waiting; })->Answer = OutAnswered;
		if (QuestionNow(Fronts, Front) < 0)
		{
			HeGoes(Fronts, Here, World, OutSignals, OutEvents);
		}
		return EResult::Done;
	}

	// ----- looking round -----

	FRoom RoomOf(const FFronts& Fronts, const FWorld& World, int Front)
	{
		FRoom Room;
		const FAt Here = At(Fronts, World, Front);
		if (!IsOn(World) || !Here)
		{
			return Room;
		}
		Room.bOpen = IsOpen(Here, HourOf(Fronts));
		Room.People = PeopleNow(Here);
		Room.Machines = Here.Books->Machines;
		Room.Working = WorkingNow(*Here.Shop, *Here.Books);
		Room.Free = std::max(0, Room.Working - InUseNow(*Here.Shop));
		Room.Pile = Here.Shop->Pile;
		Room.OnTable = Here.Shop->OnTable;
		Room.Shine = Here.Shop->Care / 100.f;
		Room.bBagsOnShelf = Holds(Here, World.Data, ECondition::BagsOnShelf);
		return Room;
	}

	const FShop* Find(const FFronts& Fronts, int Front)
	{
		const auto Found = std::find_if(Fronts.Shops.begin(), Fronts.Shops.end(), [Front](const FShop& Shop) { return Shop.Front == Front; });
		return Found == Fronts.Shops.end() ? nullptr : &*Found;
	}

	bool IsIn(const FFronts& Fronts, const FWorld& World, int Front, int Regular)
	{
		const FAt Here = At(Fronts, World, Front);
		const FRegularRow* Row = RowOf(World.Data.Regulars, Regular);
		if (!IsOn(World) || !Here || !Row || !Row->bActive || !IsOpen(Here, HourOf(Fronts)))
		{
			return false;
		}
		const int Since = HourOf(Fronts) - Row->Hour;
		return LaunderingSim::WeekdayOf(World.Setup.Rules, DayOf(Fronts)) == Row->Day && Since >= 0 && Since < Here.Kind->HoursPerVisit;
	}

	int NewsHeard(const FFronts& Fronts, int Front)
	{
		const FShop* Shop = Find(Fronts, Front);
		return Shop && Shop->bHeardNext ? Shop->NextNews : -1;
	}

	bool Holds(const FFronts& Fronts, const FWorld& World, int Front, ECondition Condition)
	{
		const FAt Here = At(Fronts, World, Front);
		return IsOn(World) && Here && Holds(Here, World.Data, Condition);
	}

	bool HasUpgrade(const FShop& Shop, int Upgrade)
	{
		return Upgrade >= 0 && Upgrade < MaxUpgrades && ((Shop.Upgrades >> Upgrade) & 1u) != 0;
	}
}
