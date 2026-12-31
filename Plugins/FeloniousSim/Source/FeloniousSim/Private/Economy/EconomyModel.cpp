// The selling and money model. See EconomyModel.h for how it is driven.

#include "Economy/EconomyModel.h"

#include "Economy/BiggerBags.h"
#include "Economy/OfferLess.h"
#include "RegularsHooks.h"

#include <algorithm>
#include <cmath>

namespace EconomySim
{
	namespace
	{
		// Float rounding on the scale, not a balance number: a bag exactly at the
		// customer's tolerance must not count as light because 3.3f - 3.5f isn't exactly -0.2f.
		constexpr float WeighingSlackGrams = 0.001f;

		// A regular's want can hold one order now and one waiting behind it, no more. A rule of
		// the model, not a balance number: OrdersPerWeek sets how fast the want grows.
		constexpr double MaxUrge = 2.0;

		// The urge is added up in as many steps as the clock ticks, so a wait of exactly 4032
		// minutes can come out a billionth of a minute over. That must not round up to 4033,
		// or how often the game ticks would change who texts when. Far below a real minute.
		constexpr double WholeMinuteSlack = 1e-6;

		// SplitMix64: a small, fast random stream whose whole state is one number,
		// so the save file can hold it and a reload can't re-roll an outcome.
		std::uint64_t NextRandom(std::uint64_t& State)
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return Mixed ^ (Mixed >> 31);
		}

		// A random number from 0 up to (not including) 1.
		double RandomUnit(std::uint64_t& State)
		{
			return static_cast<double>(NextRandom(State) >> 11) * (1.0 / 9007199254740992.0);
		}

		// A random whole number from Low up to (not including) High. Low if the range is empty.
		std::int64_t RandomBetween(std::uint64_t& State, std::int64_t Low, std::int64_t High)
		{
			if (High <= Low)
			{
				return Low;
			}
			const std::uint64_t Span = static_cast<std::uint64_t>(High - Low);
			return Low + static_cast<std::int64_t>(NextRandom(State) % Span);
		}

		// Where the answers to offers of less get their numbers from: no other system starts from the run's with this one.
		constexpr std::uint64_t OffersStream = 0x71C9E2B45D0F3A97ull;

		// For amounts the model works out itself. Anything DollarsToCents refuses counts as nothing.
		FCents ToCents(double Dollars)
		{
			FCents Cents = 0;
			return DollarsToCents(Dollars, Cents) ? Cents : 0;
		}

		FCents RoundToDollar(FCents Cents)
		{
			const FCents Half = CentsPerDollar / 2;
			const FCents Dollars = Cents >= 0 ? (Cents + Half) / CentsPerDollar : -((-Cents + Half) / CentsPerDollar);
			return Dollars * CentsPerDollar;
		}

		// Half way from their usual price to yours, plus the seller's Charm, but never above your price.
		FCents MiddlePriceFor(FCents AskPrice, FCents Usual, float BetterPriceShare)
		{
			const FCents Middle = (AskPrice + Usual) / 2;
			if (!std::isfinite(BetterPriceShare) || BetterPriceShare <= 0.f)
			{
				return RoundToDollar(Middle);
			}
			const double Better = static_cast<double>(Middle) * (1.0 + static_cast<double>(BetterPriceShare));
			return Better < static_cast<double>(AskPrice)
				? std::min(AskPrice, RoundToDollar(static_cast<FCents>(Better)))
				: AskPrice;
		}

		bool IsValidCustomer(const FSetup& Setup, int Customer)
		{
			return Customer >= 0 && Customer < static_cast<int>(Setup.Customers.size());
		}

		bool IsValidPackage(const FSetup& Setup, int Package)
		{
			return Package >= 0 && Package < static_cast<int>(Setup.PackageSizes.size());
		}

		float GradeMultiplier(const FSetup& Setup, PlantSim::EGrade Grade)
		{
			const int Index = static_cast<int>(Grade);
			if (Index < 0 || Index >= GradeCount)
			{
				return 1.f;
			}
			return std::max(0.f, Setup.GradeMultiplier[Index]);
		}

		// What trust multiplies their usual price by, from version 3. 1 before.
		double TrustPay(const FEconomy& Economy, const FSetup& Setup, int CustomerIndex)
		{
			double Pay = 1.0;
			double WalkAway = 1.0;
			if (Setup.Trust.bEnabled)
			{
				Regulars::PriceScales(Economy, Setup, CustomerIndex, Pay, WalkAway);
			}
			return Pay;
		}

		BiggerBagSim::FPerson BuyerOf(const FCustomer& Customer)
		{
			return { Customer.UsualOrder, Customer.TopOrder };
		}

		// What the bud in their last bag was worth to them, with trust's part, for the bigger bags' sums.
		float LastWorth(const FEconomy& Economy, const FSetup& Setup, int CustomerIndex)
		{
			return static_cast<float>(static_cast<double>(Economy.Customers[static_cast<size_t>(CustomerIndex)].Bigger.LastScale)
				* TrustPay(Economy, Setup, CustomerIndex));
		}

		// Their money for a week: WeeklyBudget, and more once they order bigger bags.
		FCents WeekMoneyOf(const FEconomy& Economy, const FSetup& Setup, int CustomerIndex, int Day)
		{
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(CustomerIndex)];
			return BiggerBagSim::WeekMoney(BiggerBagSim::RulesOf(Setup.Rules), Setup.PackageSizes, BuyerOf(Customer),
				Economy.Customers[static_cast<size_t>(CustomerIndex)].Bigger, Customer.PaysPerGram, Customer.WeeklyBudget,
				LastWorth(Economy, Setup, CustomerIndex), Day);
		}

		// The size they ask for today: their usual, or a bigger one they've come to and can pay for.
		int SizeToAsk(const FEconomy& Economy, const FSetup& Setup, int CustomerIndex, int Day)
		{
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(CustomerIndex)];
			const FCustomerState& State = Economy.Customers[static_cast<size_t>(CustomerIndex)];
			return BiggerBagSim::AsksFor(BiggerBagSim::RulesOf(Setup.Rules), Setup.PackageSizes, BuyerOf(Customer), State.Bigger,
				Customer.PaysPerGram, State.BudgetLeft, LastWorth(Economy, Setup, CustomerIndex), Day);
		}

		// A bag was sold: two fair ones in a row bring them to a bigger size, and a thin one they noticed takes
		// them back one. A smaller bag than they asked for says nothing about a bigger one, unless it was thin.
		void CountTheBag(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, bool bThin, bool bUnnoticed)
		{
			const BiggerBagSim::FRules Rules = BiggerBagSim::RulesOf(Setup.Rules);
			const int Day = DayOf(Economy.Minute);
			if (!BiggerBagSim::IsOn(Rules, Day))
			{
				return;
			}
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
			FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
			State.Bigger.LastScale = std::clamp(QualityPriceScale(Setup, Order.Bag), 0.f, MostScale);
			State.Bigger.bBought = State.Bigger.bBought || !Order.bOnCredit;
			// Nor does a short bag they never noticed: it isn't fair, and they don't know it was thin.
			if (!bThin && (Order.Offer.Asked >= 0 || bUnnoticed))
			{
				return;
			}
			const FCents Before = WeekMoneyOf(Economy, Setup, Order.Customer, Day);
			const BiggerBagSim::FStep Step = BiggerBagSim::AfterBag(Rules, Setup.PackageSizes, BuyerOf(Customer), State.Bigger,
				bThin ? BiggerBagSim::EBagResult::NoticedThin : BiggerBagSim::EBagResult::Fair, Day);
			State.Bigger = Step.State;
			if (Step.bSteppedUp)
			{
				// The friends chip in at once, not on the next payday.
				State.BudgetLeft += std::max<FCents>(0, WeekMoneyOf(Economy, Setup, Order.Customer, Day) - Before);
			}
		}

		// A bigger bag they asked for and didn't get, whether you said no, never answered or left
		// them at the door: back one size, so somebody you can't fill isn't lost for good. Two
		// fair bags bring them up again. A haggle you couldn't agree on doesn't count.
		void CountTheMiss(FEconomy& Economy, const FSetup& Setup, const FOrder& Order)
		{
			const BiggerBagSim::FRules Rules = BiggerBagSim::RulesOf(Setup.Rules);
			const int Day = DayOf(Economy.Minute);
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
			FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
			const BiggerBagSim::FPerson Buyer = BuyerOf(Customer);
			if (!BiggerBagSim::IsOn(Rules, Day))
			{
				return;
			}
			// What they asked for, even where you offered a smaller one. It can be under the size
			// they're on, when their money was short of it: then they go back from what they asked for.
			const int Asked = Order.Offer.Asked >= 0 ? Order.Offer.Asked : Order.Package;
			const auto Grams = [&Setup](int Package) { return Setup.PackageSizes[static_cast<size_t>(Package)].Grams; };
			const int Now = BiggerBagSim::SizeNow(Setup.PackageSizes, Buyer, State.Bigger);
			if (!IsValidPackage(Setup, Asked) || !IsValidPackage(Setup, Customer.UsualOrder) || Grams(Asked) <= Grams(Customer.UsualOrder)
				|| Grams(Asked) > Grams(Now))
			{
				return; // their usual, or they've gone back further than this already
			}
			BiggerBagSim::FState From = State.Bigger;
			From.Package = Asked;
			State.Bigger = BiggerBagSim::AfterBag(Rules, Setup.PackageSizes, Buyer, From, BiggerBagSim::EBagResult::NoticedThin, Day).State;
		}

		// Their text just went into OutEvents. The first one for a bigger size says so.
		void SayBiggerBag(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvent& Text)
		{
			FBiggerBag& Bigger = Economy.Customers[static_cast<size_t>(Order.Customer)].Bigger;
			if (!Bigger.bToSay || Order.Package != Bigger.Package || Order.bOnCredit || Text.Line != ELine::Order)
			{
				return;
			}
			Bigger.bToSay = false;
			Text.MemoryLine = "OrderStepUp_" + Setup.PackageSizes[static_cast<size_t>(Order.Package)].Name;
		}

		// What a customer pays without haggling, and the most they'll pay after one round, for a
		// bag of this size whose bud is worth Scale times their usual (QualityPriceScale), in
		// whole dollars. From version 3, trust moves both, and a bag above their usual size goes for
		// less a gram where regulars order bigger bags.
		void CustomerPrices(const FEconomy& Economy, const FSetup& Setup, int CustomerIndex, int Package, float Scale,
			FCents& OutUsual, FCents& OutLimit)
		{
			const float Grams = Setup.PackageSizes[static_cast<size_t>(Package)].Grams;
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(CustomerIndex)];
			const double Multiplier = static_cast<double>(Scale) * TrustPay(Economy, Setup, CustomerIndex)
				* static_cast<double>(PriceShareFor(Setup, CustomerIndex, Package, DayOf(Economy.Minute)));
			const FCents UsualPerGram = static_cast<FCents>(std::llround(static_cast<double>(Customer.PaysPerGram) * Multiplier));
			const FCents LimitPerGram = static_cast<FCents>(std::llround(static_cast<double>(Customer.HaggleLimitPerGram) * Multiplier));
			OutUsual = BagPrice(UsualPerGram, Grams);
			OutLimit = std::max(OutUsual, BagPrice(LimitPerGram, Grams));
		}

		// What the label says: the scale's reading, or the true weight where nobody noted it.
		float ShownGrams(const FBag& Bag)
		{
			return Bag.ShownGrams > 0.f ? Bag.ShownGrams : Bag.Grams;
		}

		// A bag lighter than half way down to the next smaller size looks like the wrong bag.
		float SmallestAcceptableGrams(const FSetup& Setup, int Package)
		{
			const float Grams = Setup.PackageSizes[static_cast<size_t>(Package)].Grams;
			float Smaller = 0.f;
			for (const FPackageSize& Size : Setup.PackageSizes)
			{
				if (Size.Grams < Grams && Size.Grams > Smaller)
				{
					Smaller = Size.Grams;
				}
			}
			return 0.5f * (Grams + Smaller);
		}

		// The run's very first customer, when the rules bring their visit forward (FirstVisitHoursAfterText).
		bool IsEarlyFirst(const FSetup& Setup, const FOrder& Order)
		{
			return Setup.Rules.FirstVisitHoursAfterText > 0 && Order.Id == 1;
		}

		// When an unanswered text runs out: at the visit, but the early first customer keeps waiting for
		// an answer until the evening, when the knocks start for everybody else.
		FMinute ExpiryMinute(const FSetup& Setup, const FOrder& Order)
		{
			const FMinute Evening = StartOfDay(DayOf(Order.VisitMinute)) + Setup.Rules.VisitFirstHour * MinutesPerHour;
			return IsEarlyFirst(Setup, Order) ? std::max(Order.VisitMinute, Evening) : Order.VisitMinute;
		}

		// The deal, made when you say yes: your price now for the size they asked for. A new price on the phone waits for the next yes.
		void AgreePrice(const FEconomy& Economy, const FSetup& Setup, FOrder& Order)
		{
			if (IsValidPackage(Setup, Order.Package))
			{
				Order.AskPrice = AskingPriceFor(Economy, Setup, Order.Customer, Order.Package);
			}
		}

		// Your yes to the bag they asked for. Whatever an offer left on the order is over.
		void SayYes(const FEconomy& Economy, const FSetup& Setup, FOrder& Order)
		{
			Order.Status = EOrderStatus::Accepted;
			Order.Offer = FOrderOffer();
			AgreePrice(Economy, Setup, Order);
		}

		// A yes from a save made before the price was fixed at the yes has none yet, and gets it when you meet.
		void AgreeOlderPrice(const FEconomy& Economy, const FSetup& Setup, FOrder& Order)
		{
			if (Order.AskPrice <= 0)
			{
				AgreePrice(Economy, Setup, Order);
			}
		}

		// The very first customer's knock can come within the hour, so a yes that is close to it, or after it,
		// moves it: there is always an hour to weigh the bag.
		void KeepAnHourToWeigh(const FEconomy& Economy, const FSetup& Setup, FOrder& Order)
		{
			if (IsEarlyFirst(Setup, Order) && Order.VisitMinute < Economy.Minute + MinutesPerHour)
			{
				const FMinute Soon = Economy.Minute + MinutesPerHour + MinutesPerHour / 4 - 1;
				Order.VisitMinute = Soon - Soon % (MinutesPerHour / 4);
			}
		}

		// The smallest package that is anybody's usual order, or -1.
		int SmallestOrder(const FSetup& Setup)
		{
			int Smallest = -1;
			for (const FCustomer& Customer : Setup.Customers)
			{
				if (IsValidPackage(Setup, Customer.UsualOrder) && (Smallest < 0
					|| Setup.PackageSizes[static_cast<size_t>(Customer.UsualOrder)].Grams < Setup.PackageSizes[static_cast<size_t>(Smallest)].Grams))
				{
					Smallest = Customer.UsualOrder;
				}
			}
			return Smallest;
		}

		FMinute PendingMinute(const FSetup& Setup, const FOrder& Order)
		{
			switch (Order.Status)
			{
			case EOrderStatus::Planned: return Order.TextMinute;
			case EOrderStatus::Texted: return ExpiryMinute(Setup, Order);
			case EOrderStatus::Accepted: return Order.bBringIt ? Order.LeaveMinute : Order.VisitMinute;
			case EOrderStatus::AtDoor: return Regulars::NextDoorMinute(Setup, Order); // from version 3, a text from outside first
			case EOrderStatus::Haggling: return Order.LeaveMinute;
			case EOrderStatus::PushedByText: return Order.bBringIt ? Order.LeaveMinute : Order.VisitMinute;
			case EOrderStatus::Offered: return Order.Offer.AnswerMinute;
			}
			return Order.VisitMinute;
		}

		FMinute ReminderMinute(const FSetup& Setup, const FBillState& Bill)
		{
			return StartOfDay(Bill.NextDueDay - 1) + Setup.Rules.WakeUpHour * MinutesPerHour;
		}

		FEvent ReminderFor(const FEconomy& Economy, const FSetup& Setup, int Bill)
		{
			FEvent Event;
			Event.Type = EEventType::RentReminder;
			Event.Minute = Economy.Minute;
			Event.Bill = Bill;
			Event.Amount = Setup.Bills[static_cast<size_t>(Bill)].Amount;
			Event.Line = ELine::RentReminder;
			return Event;
		}

		bool HasOpenOrder(const FEconomy& Economy, int Customer)
		{
			for (const FOrder& Order : Economy.Orders)
			{
				if (Order.Customer == Customer)
				{
					return true;
				}
			}
			return false;
		}

		FOrder* FindOpenOrder(FEconomy& Economy, int OrderId)
		{
			for (FOrder& Order : Economy.Orders)
			{
				if (Order.Id == OrderId)
				{
					return &Order;
				}
			}
			return nullptr;
		}

		void RemoveOrder(FEconomy& Economy, int OrderId)
		{
			Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
				[OrderId](const FOrder& Order) { return Order.Id == OrderId; }), Economy.Orders.end());
		}

		// Turned down, unanswered or missed: they still want it and will text again,
		// but wants don't pile up while you keep saying no.
		void KeepOneWant(FEconomy& Economy, const FOrder& Order)
		{
			FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
			State.Urge = std::min(State.Urge, 1.0);
		}

		// From version 3, a line carries how the regular feels about you as they say it.
		FEvent EventFor(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order, EEventType Type, ELine Line)
		{
			FEvent Event;
			Event.Type = Type;
			Event.Minute = Economy.Minute;
			Event.OrderId = Order.Id;
			Event.Customer = Order.Customer;
			Event.Package = Order.Package;
			Event.VisitMinute = Order.VisitMinute;
			Event.Line = Line;
			Event.Asked = Order.AskPrice;
			Event.bAway = Order.bBringIt;
			Regulars::StampLevel(Economy, Setup, Event);
			return Event;
		}

		double UrgePerMinute(const FEconomy& Economy, const FSetup& Setup, int CustomerIndex)
		{
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(CustomerIndex)];
			const double Rate = std::max(0.0, static_cast<double>(Customer.OrdersPerWeek)) / static_cast<double>(DaysPerWeek * MinutesPerDay);
			return Setup.Trust.bEnabled ? Rate * Regulars::OrderRateScale(Economy, Setup, CustomerIndex) : Rate;
		}

		// Picks the hour a customer will knock: on the hour, at least an hour after the text,
		// from VisitFirstHour to the last hour before night, avoiding hours already taken today.
		FMinute PickVisitMinute(FEconomy& Economy, const FSetup& Setup, int Day, FMinute TextMinute)
		{
			const FRules& Rules = Setup.Rules;
			const FMinute DayStart = StartOfDay(Day);
			const FMinute EarliestAfterText = TextMinute + MinutesPerHour;
			int FirstHour = static_cast<int>((EarliestAfterText - DayStart + MinutesPerHour - 1) / MinutesPerHour);
			FirstHour = std::max(FirstHour, Rules.VisitFirstHour);
			const int LastHour = std::max(Rules.VisitFirstHour, Rules.NightStartHour - 1);
			FirstHour = std::min(FirstHour, LastHour);

			std::vector<int> FreeHours;
			for (int Hour = FirstHour; Hour <= LastHour; ++Hour)
			{
				bool bTaken = false;
				for (const FOrder& Order : Economy.Orders)
				{
					bTaken = bTaken || Order.VisitMinute == DayStart + Hour * MinutesPerHour;
				}
				if (!bTaken)
				{
					FreeHours.push_back(Hour);
				}
			}
			int Hour = FirstHour;
			if (!FreeHours.empty())
			{
				Hour = FreeHours[static_cast<size_t>(RandomBetween(Economy.RandomState, 0, static_cast<std::int64_t>(FreeHours.size())))];
			}
			else
			{
				Hour = static_cast<int>(RandomBetween(Economy.RandomState, FirstHour, LastHour + 1));
			}
			return DayStart + Hour * MinutesPerHour;
		}

		// Decides which regulars will text today, and when. From is when planning happens:
		// midnight, or the start of the run on day 1.
		void PlanDay(FEconomy& Economy, const FSetup& Setup, int Day, FMinute From)
		{
			const FRules& Rules = Setup.Rules;
			const FMinute WindowStart = std::max(From, StartOfDay(Day) + Rules.OrderTextFirstHour * MinutesPerHour);
			const FMinute WindowEnd = StartOfDay(Day) + Rules.VisitFirstHour * MinutesPerHour;
			for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Index)];
				FCustomerState& State = Economy.Customers[static_cast<size_t>(Index)];
				if (Day < Customer.FirstDay || !IsValidPackage(Setup, Customer.UsualOrder) || HasOpenOrder(Economy, Index)
					|| !Regulars::WillText(Economy, Setup, Index, Day))
				{
					continue;
				}
				if (!State.bHasTexted)
				{
					State.Urge = std::max(State.Urge, 1.0); // the first text comes on FirstDay
				}
				// They only text if they can afford their usual bag at their usual price.
				// From version 3, some ask to pay later instead (decided below, once they want to buy today).
				const FCents Usual = BagPrice(Customer.PaysPerGram, Setup.PackageSizes[static_cast<size_t>(Customer.UsualOrder)].Grams);
				const bool bShort = State.BudgetLeft < Usual;
				if (bShort && !Setup.Trust.bEnabled)
				{
					continue;
				}
				// When does the urge reach 1?
				FMinute Ready = WindowStart;
				if (State.Urge < 1.0)
				{
					const double Rate = UrgePerMinute(Economy, Setup, Index);
					if (Rate <= 0.0)
					{
						continue;
					}
					// A regular who orders almost never (a rate close to nothing in the table) can be
					// more minutes away than a whole number holds, and turning that into one is
					// undefined in C++: it came out as "long ago", so they texted every day. Any
					// wait that ends after today's texts is simply not today.
					const double Wait = std::ceil((1.0 - State.Urge) / Rate - WholeMinuteSlack);
					if (!(Wait < static_cast<double>(WindowEnd - From)))
					{
						continue;
					}
					Ready = From + static_cast<FMinute>(Wait);
				}
				Ready = std::max(Ready, WindowStart);
				if (Ready >= WindowEnd)
				{
					continue;
				}
				if (bShort && !Regulars::AsksForCredit(Economy, Setup, Index))
				{
					continue;
				}
				FOrder Order;
				Order.Id = Economy.NextOrderId++;
				Order.Customer = Index;
				Order.Package = SizeToAsk(Economy, Setup, Index, Day);
				Order.Status = EOrderStatus::Planned;
				Order.bFirstOrder = !State.bHasTexted;
				Order.bOnCredit = bShort;
				// A regular's first text ever can have an earlier end to its window, so the first days don't open with a long wait.
				FMinute TextsEnd = WindowEnd;
				if (Order.bFirstOrder && Rules.FirstTextBeforeHour > 0)
				{
					TextsEnd = std::clamp(StartOfDay(Day) + Rules.FirstTextBeforeHour * MinutesPerHour, Ready + 1, WindowEnd);
				}
				Order.TextMinute = RandomBetween(Economy.RandomState, Ready, TextsEnd);
				Order.VisitMinute = PickVisitMinute(Economy, Setup, Day, Order.TextMinute);
				if (Rules.bDiscountTries)
				{
					// One number for everything about the haggling, drawn whether or not it ends up used. 0 means
					// "an order from before haggling", so that one is drawn again.
					do
					{
						Order.Haggle.Dice = NextRandom(Economy.RandomState);
					}
					while (Order.Haggle.Dice == 0);
				}
				// The run's very first customer can knock soon after their text, so a new player sells something
				// in the first sitting. The evening hour above is still picked, so every other roll stays the same.
				if (IsEarlyFirst(Setup, Order))
				{
					const FMinute Soon = Order.TextMinute + Rules.FirstVisitHoursAfterText * MinutesPerHour;
					Order.VisitMinute = Soon - Soon % (MinutesPerHour / 4); // on a quarter hour, as a clock is read
				}
				Economy.Orders.push_back(Order);
			}
		}

		void AccumulateUrge(FEconomy& Economy, const FSetup& Setup, FMinute Minutes)
		{
			if (Minutes <= 0)
			{
				return;
			}
			const int Day = DayOf(Economy.Minute);
			for (size_t Index = 0; Index < Setup.Customers.size(); ++Index)
			{
				const FCustomer& Customer = Setup.Customers[Index];
				FCustomerState& State = Economy.Customers[Index];
				if (Day >= Customer.FirstDay)
				{
					State.Urge = std::min(MaxUrge, State.Urge + UrgePerMinute(Economy, Setup, static_cast<int>(Index)) * static_cast<double>(Minutes));
				}
			}
		}

		// How much of a want this bag fills. One of the size they asked for fills it; somebody who took less is
		// still partly short, so they text again sooner.
		double WantUsed(const FSetup& Setup, const FOrder& Order)
		{
			if (!IsValidPackage(Setup, Order.Offer.Asked) || !IsValidPackage(Setup, Order.Package))
			{
				return 1.0;
			}
			const double Used = OfferLessSim::UrgeUsed(OfferLessSim::EAnswer::Takes, Setup.PackageSizes[static_cast<size_t>(Order.Offer.Asked)].Grams,
				Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams);
			return Used > 0.0 ? Used : 1.0; // the sizes have changed in the tables since: an ordinary sale
		}

		// Whether this order haggles by those rules. One from before it was switched on keeps the old ones.
		bool PushesFor(const FSetup& Setup, const FOrder& Order)
		{
			return Setup.Rules.bDiscountTries && Order.Haggle.Dice != 0
				&& static_cast<size_t>(Order.Customer) < Setup.Haggle.People.size();
		}

		// Whether they held this bag up and saw it was short: their word about it, or a short bag at a
		// price of theirs that already takes the missing bud off.
		bool SawItWasThin(const FSetup& Setup, const FOrder& Order)
		{
			// A save can hold a last offer while the haggling tables are gone, so People is checked.
			return Order.Haggle.Open == HaggleSim::EOpenOffer::ThinBag
				|| (Order.Haggle.Open == HaggleSim::EOpenOffer::Final && !Order.Haggle.bByWeight
					&& static_cast<size_t>(Order.Customer) < Setup.Haggle.People.size()
					&& HaggleSim::ShowsThin(Setup.Haggle.Rules, Setup.Haggle.People[static_cast<size_t>(Order.Customer)],
						Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams, Order.Bag.Grams));
		}

		// What a sale leaves behind, asked before the order goes: whether they found the bag thin, what they
		// remember, and how soon they want more. Rule 6 of the price at the door.
		HaggleSim::FAftermath AftermathOf(const FSetup& Setup, const FOrder& Order, FCents Price, ELine Line)
		{
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
			const bool bSawItWasThin = SawItWasThin(Setup, Order);
			const bool bPaidWhatItWeighs = bSawItWasThin && Price < Order.AskPrice;
			HaggleSim::FHandover Sale;
			Sale.OrderedGrams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
			Sale.UsualGrams = IsValidPackage(Setup, Customer.UsualOrder)
				? Setup.PackageSizes[static_cast<size_t>(Customer.UsualOrder)].Grams : 0.f;
			Sale.ChargedGrams = Order.Haggle.bByWeight || bPaidWhatItWeighs ? ShownGrams(Order.Bag) : Sale.OrderedGrams;
			Sale.TrueGrams = Order.Bag.Grams;
			Sale.ToleranceGrams = Customer.LightBagToleranceGrams;
			Sale.bSawItWasThin = bSawItWasThin;
			Sale.bPaidWhatItWeighs = bPaidWhatItWeighs;
			// At the door, or by text before they came: then the price you agreed became theirs.
			Sale.bLetThemHaveIt = Line == ELine::GotDiscount
				|| (Order.Haggle.Text == HaggleSim::ETextPush::Settled && Order.Haggle.Reason >= 0 && Order.AskPrice == Order.OfferPrice);
			Sale.bReasonWasTrue = Order.Haggle.Reason >= 0 && Order.Haggle.bReasonTrue;
			Sale.bTurnedDownExtra = Order.Haggle.bTurnedDownExtra;
			return HaggleSim::AfterSale(Setup.Haggle.Rules, Setup.Haggle.People[static_cast<size_t>(Order.Customer)], Sale,
				HaggleSim::DiceFor(Order.Haggle.Dice));
		}

		void CompleteSale(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FCents Price, ELine Line, const FCharm& Charm,
			FEvents& OutEvents)
		{
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
			FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
			const float OrderedGrams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;

			if (Order.bOnCredit)
			{
				// Version 3: on the book, not in the jar.
				Economy.Regulars[static_cast<size_t>(Order.Customer)].Owed += Price;
				Economy.Today.CreditGiven += Price;
			}
			else
			{
				// Assumption: cash at their door goes straight in the jar, like a sale at yours.
				Economy.Cash += Price;
				State.BudgetLeft = std::max<FCents>(0, State.BudgetLeft - Price);
				Economy.Today.MoneyIn += Price;
			}
			const double Used = WantUsed(Setup, Order);
			const double Wanted = State.Urge;
			State.Urge = std::max(0.0, State.Urge - Used);
			const bool bPushes = PushesFor(Setup, Order);
			const HaggleSim::FAftermath After = bPushes ? AftermathOf(Setup, Order, Price, Line) : HaggleSim::FAftermath();
			if (bPushes)
			{
				// With trust on, trust does the thanking and the grudge. Extra they paid for fills them up either way.
				const double Change = (Setup.Trust.bEnabled ? 0.0 : static_cast<double>(After.Urge)) - static_cast<double>(After.ExtraWantUsed);
				// Buying never leaves them wanting more than before, and a thin bag can put off the next order.
				State.Urge = std::clamp(std::min(State.Urge + Change, std::max(0.0, Wanted)), -1.0, MaxUrge);
				if (After.ThinBag != HaggleSim::EThinBag::Unchanged)
				{
					State.Haggle.bRemembersThinBag = After.ThinBag == HaggleSim::EThinBag::Remembered;
				}
			}
			if (Setup.Rules.bDiscountTries)
			{
				State.Haggle.LastGrade = static_cast<int>(Order.Bag.Grade); // for "it's not as good as last time"
				State.Haggle.LastScore = Order.Bag.Score;
			}
			Economy.Today.BagsSold += 1;
			Economy.Today.GramsSold += Order.Bag.Grams;

			FEvent Event = EventFor(Economy, Setup, Order, EEventType::SaleCompleted, Line);
			Event.Offer = Order.Haggle.Open;
			Event.Amount = Price;
			Event.Grams = Order.Bag.Grams;
			const float Tolerance = std::max(0.f, Customer.LightBagToleranceGrams) + WeighingSlackGrams;
			bool bUnnoticed = false; // a short bag they know nothing about
			if (bPushes)
			{
				// Only what they know: what showed at the door, or what their own scales told them at home.
				const bool bFoundThin = SawItWasThin(Setup, Order) || After.bFoundOutAtHome;
				// Extra they paid for, or turned down, is no present.
				const bool bGift = !Order.Haggle.bByWeight && !Order.Haggle.bTurnedDownExtra && Order.Bag.Grams - OrderedGrams > Tolerance;
				Event.BagLine = bFoundThin ? ELine::LightBag : bGift ? ELine::HeavyBag : ELine::None;
				Event.bFoundAtHome = After.bFoundOutAtHome;
				bUnnoticed = After.ThinBag == HaggleSim::EThinBag::Unchanged;
			}
			else if (OrderedGrams - Order.Bag.Grams > Tolerance)
			{
				Event.BagLine = ELine::LightBag;
			}
			else if (Order.Bag.Grams - OrderedGrams > Tolerance)
			{
				Event.BagLine = ELine::HeavyBag;
			}
			Event.bOnCredit = Order.bOnCredit;
			Event.AskedPackage = Order.Offer.Asked;
			CountTheBag(Economy, Setup, Order, Event.BagLine == ELine::LightBag, bUnnoticed);
			OutEvents.push_back(Event);
			const size_t First = OutEvents.size();
			Regulars::OnSale(Economy, Setup, Order, Price, Used, Charm.ReferralBonus, OutEvents);
			for (size_t Index = First; Index < OutEvents.size(); ++Index) // a tip, what they owed, a friend: there too
			{
				OutEvents[Index].bAway = Order.bBringIt;
			}
			RemoveOrder(Economy, Order.Id);
		}

		void Walk(FEconomy& Economy, const FSetup& Setup, FOrder& Order, ELine Line, FEvents& OutEvents)
		{
			FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
			State.Urge = std::max(0.0, State.Urge - 1.0); // they've bought elsewhere
			Economy.Today.CustomersLost += 1;
			FEvent Event = EventFor(Economy, Setup, Order, EEventType::WalkedAway, Line);
			Event.Amount = PriceAsked(Setup, Order);
			OutEvents.push_back(Event);
			RemoveOrder(Economy, Order.Id);
		}

		// ---- Pushes for a discount, where bDiscountTries is on (Economy/Haggle.h).

		// Bigger bags move the week's money between paydays, so there a sale is remembered on its own.
		bool BoughtSincePayday(const FCustomer& Customer, const FCustomerState& State)
		{
			return State.Bigger.bBought || State.BudgetLeft < Customer.WeeklyBudget;
		}

		int DaysToPayday(const FEconomy& Economy, const FSetup& Setup, const FCustomer& Customer)
		{
			const int Today = static_cast<int>(WeekdayOf(Setup.Rules, DayOf(Economy.Minute)));
			return (static_cast<int>(Customer.PayDay) - Today + 7) % 7;
		}

		// Somebody who held up a thin bag at your door remembers it, whether or not they bought it.
		void RememberIfCaught(FEconomy& Economy, const FSetup& Setup, const FOrder& Order)
		{
			if (SawItWasThin(Setup, Order))
			{
				Economy.Customers[static_cast<size_t>(Order.Customer)].Haggle.bRemembersThinBag = true;
			}
		}

		// Their usual price and limit for the bag on this order: for as many grams as you're charging for.
		void BagPrices(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FCents& OutUsual, FCents& OutLimit)
		{
			CustomerPrices(Economy, Setup, Order.Customer, Order.Package, QualityPriceScale(Setup, Order.Bag), OutUsual, OutLimit);
			if (Order.Haggle.bByWeight)
			{
				const float Ordered = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
				OutUsual = HaggleSim::PriceByWeight(OutUsual, Ordered, ShownGrams(Order.Bag));
				OutLimit = HaggleSim::PriceByWeight(OutLimit, Ordered, ShownGrams(Order.Bag));
			}
		}

		// What the customer knows at the door, with your bag in their hand.
		HaggleSim::FMoment MomentAtTheDoor(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FCents Usual, FCents Limit)
		{
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
			const FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
			const float Ordered = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
			HaggleSim::FMoment Now;
			Now.Ask = PriceAsked(Setup, Order);
			Now.Usual = Usual;
			Now.Limit = Limit;
			Now.bFirstOrder = Order.bFirstOrder;
			Now.bOnCredit = Order.bOnCredit;
			Now.bAlreadyPushed = Order.Haggle.Text != HaggleSim::ETextPush::None;
			// Where the dice say "by text", it came on the phone or not at all. A price that was dear for
			// ordinary bud couldn't be pushed there, and neither could a bag you're bringing them or one
			// they settled for after your offer.
			FCents Ordinary = 0;
			FCents OrdinaryLimit = 0;
			CustomerPrices(Economy, Setup, Order.Customer, Order.Package, 1.f, Ordinary, OrdinaryLimit);
			Now.bCouldPushByText = !Order.bBringIt && Order.Offer.Asked < 0 && Order.AskPrice <= Ordinary;
			Now.bByWeight = Order.Haggle.bByWeight;
			Now.bFairBag = HaggleSim::BagLooks(Setup.Haggle.Rules, Ordered, ShownGrams(Order.Bag)) == HaggleSim::EBag::Fair;
			Now.bRemembersThinBag = State.Haggle.bRemembersThinBag;
			Now.bBoughtSincePayday = BoughtSincePayday(Customer, State);
			Now.DaysToPayday = DaysToPayday(Economy, Setup, Customer);
			Now.Visits = State.Visits;
			Now.Forced = Setup.Haggle.ForcedCustomer == Order.Customer ? Setup.Haggle.ForcedReason : -1;
			Now.Grade = static_cast<int>(Order.Bag.Grade);
			Now.LastGrade = State.Haggle.LastGrade;
			Now.Score = Order.Bag.Score;
			Now.LastScore = State.Haggle.LastScore;
			return Now;
		}

		// How hard the open offer pushes: worked out again from what the order keeps, so a loaded game gets the same.
		double WalkPushOf(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order)
		{
			switch (Order.Haggle.Open)
			{
			case HaggleSim::EOpenOffer::ThinBag:
				return static_cast<double>(Setup.Haggle.Rules.CaughtWalkPush);
			case HaggleSim::EOpenOffer::Discount:
				return HaggleSim::PushWith(Setup.Haggle, Order.Haggle.Reason, Order.Haggle.bReasonTrue, PriceAsked(Setup, Order)).WalkPush;
			case HaggleSim::EOpenOffer::OverUsual:
			{
				FCents Usual = 0;
				FCents Limit = 0;
				BagPrices(Economy, Setup, Order, Usual, Limit);
				return HaggleSim::IntoLimit(PriceAsked(Setup, Order), Usual, Limit);
			}
			case HaggleSim::EOpenOffer::Final:
			case HaggleSim::EOpenOffer::None:
				break;
			}
			return 0.0;
		}

		// Whether holding your price loses them, by the order's own roll.
		bool LeavesOnHold(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order, double WalkPush)
		{
			double AtLimit = static_cast<double>(Setup.Customers[static_cast<size_t>(Order.Customer)].WalkAwayChanceAtLimit);
			if (Setup.Trust.bEnabled)
			{
				double Pay = 1.0;
				double WalkAway = 1.0;
				Regulars::PriceScales(Economy, Setup, Order.Customer, Pay, WalkAway);
				AtLimit *= WalkAway; // version 3: trust makes them stay
			}
			return HaggleSim::DiceFor(Order.Haggle.Dice).Hold < HaggleSim::WalkChance(Setup.Haggle.Rules, AtLimit, WalkPush);
		}

		// You hold your price, or never answer, which comes to the same. The order ends here either way.
		EOfferResult HoldAgainstPush(FEconomy& Economy, const FSetup& Setup, FOrder& Order, const FCharm& Charm, FEvents& OutEvents)
		{
			if (Order.Haggle.Open == HaggleSim::EOpenOffer::Final // they had named their price
				|| LeavesOnHold(Economy, Setup, Order, WalkPushOf(Economy, Setup, Order)))
			{
				RememberIfCaught(Economy, Setup, Order);
				Walk(Economy, Setup, Order, ELine::HeldLeaves, OutEvents);
				return EOfferResult::WalkedAway;
			}
			CompleteSale(Economy, Setup, Order, PriceAsked(Setup, Order), ELine::HeldPays, Charm, OutEvents);
			return EOfferResult::Sold;
		}

		// ---- The push by text, right after your yes.

		void PushByText(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FEvents& OutEvents)
		{
			if (!PushesFor(Setup, Order) || Order.bBringIt || Order.Haggle.Text != HaggleSim::ETextPush::None)
			{
				return;
			}
			const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
			const FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
			HaggleSim::FMoment Now; // no bag yet: of ordinary bud, and a fair one
			Now.Ask = Order.AskPrice;
			CustomerPrices(Economy, Setup, Order.Customer, Order.Package, 1.f, Now.Usual, Now.Limit);
			Now.bByText = true;
			Now.bFirstOrder = Order.bFirstOrder;
			Now.bOnCredit = Order.bOnCredit;
			Now.bRemembersThinBag = State.Haggle.bRemembersThinBag;
			Now.bBoughtSincePayday = BoughtSincePayday(Customer, State);
			Now.DaysToPayday = DaysToPayday(Economy, Setup, Customer);
			Now.Visits = State.Visits;
			Now.Forced = Setup.Haggle.ForcedCustomer == Order.Customer ? Setup.Haggle.ForcedReason : -1;
			const HaggleSim::FPush Push = HaggleSim::PushNow(Setup.Haggle, Setup.Haggle.People[static_cast<size_t>(Order.Customer)], Now,
				HaggleSim::DiceFor(Order.Haggle.Dice));
			if (!Push.bPushes || Push.Reason < 0)
			{
				return;
			}
			Order.Status = EOrderStatus::PushedByText;
			Order.Haggle.Text = HaggleSim::ETextPush::Waiting;
			Order.Haggle.Reason = Push.Reason;
			Order.Haggle.bReasonTrue = Push.bTrue;
			Order.OfferPrice = Push.Offer;
			Order.MiddlePrice = MiddlePriceFor(Order.AskPrice, Push.Offer, 0.f);
			FEvent Event = EventFor(Economy, Setup, Order, EEventType::HaggleStarted, ELine::Haggle);
			Event.Amount = Push.Offer;
			Event.Offer = HaggleSim::EOpenOffer::Discount;
			Event.Reason = Push.Reason;
			Event.MemoryLine = "Push_" + Setup.Haggle.Reasons[static_cast<size_t>(Push.Reason)].Name + "Text";
			Event.bByText = true;
			OutEvents.push_back(Event);
		}

		// Your answer to it, or the hour they'd come with none, which is holding. Either way they won't push again.
		EOfferResult AnswerByText(FEconomy& Economy, const FSetup& Setup, FOrder& Order, EHaggleAnswer Answer, const FCharm& Charm,
			FEvents& OutEvents)
		{
			Order.Haggle.Text = HaggleSim::ETextPush::Settled;
			ELine Line = ELine::HeldPays;
			if (Answer == EHaggleAnswer::LetThemHaveIt)
			{
				Line = ELine::GotDiscount;
				Order.AskPrice = Order.OfferPrice;
			}
			else if (Answer == EHaggleAnswer::MeetInMiddle)
			{
				Line = ELine::MetInMiddle;
				Order.MiddlePrice = MiddlePriceFor(Order.AskPrice, Order.OfferPrice, Charm.BetterPriceShare);
				Order.AskPrice = Order.MiddlePrice;
			}
			else
			{
				const HaggleSim::FPush Push = HaggleSim::PushWith(Setup.Haggle, Order.Haggle.Reason, Order.Haggle.bReasonTrue, Order.AskPrice);
				if (static_cast<size_t>(Order.Customer) < Setup.Haggle.People.size() && LeavesOnHold(Economy, Setup, Order, Push.WalkPush))
				{
					const size_t First = OutEvents.size();
					Walk(Economy, Setup, Order, ELine::HeldLeaves, OutEvents);
					OutEvents[First].bByText = true;
					return EOfferResult::WalkedAway;
				}
			}
			Order.Status = EOrderStatus::Accepted;
			FEvent Event = EventFor(Economy, Setup, Order, EEventType::PushSettled, Line);
			Event.Amount = Order.AskPrice;
			Event.bByText = true;
			OutEvents.push_back(Event);
			return EOfferResult::Agreed;
		}

		// The door opens to a knock. From here on they've seen you, however it ends.
		void OpenTo(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FEvents& OutEvents)
		{
			if (!Order.bDoorAnswered)
			{
				Order.bDoorAnswered = true;
				Regulars::OnDoorAnswered(Economy, Setup, Order, OutEvents); // version 3: on time, or left knocking?
			}
		}

		// They've thought about the smaller bag. A yes makes it the order, at the price you told them. After a
		// no the order is off, and they text again another day.
		void AnswerOffer(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FEvents& OutEvents)
		{
			const FOrderOffer Offer = Order.Offer;
			OfferLessSim::EAnswer Answer = OfferLessSim::EAnswer::Waits;
			if (IsValidCustomer(Setup, Order.Customer) && IsValidPackage(Setup, Offer.Asked) && IsValidPackage(Setup, Offer.Offered))
			{
				const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
				if (Economy.OffersRandomState == 0)
				{
					Economy.OffersRandomState = Economy.RandomState ^ OffersStream;
				}
				Answer = OfferLessSim::Answer({ Customer.Name, Customer.TakesHalfChance }, Setup.PackageSizes[static_cast<size_t>(Offer.Asked)].Grams,
					Setup.PackageSizes[static_cast<size_t>(Offer.Offered)].Grams, RandomUnit(Economy.OffersRandomState));
			}
			const bool bTakes = Answer == OfferLessSim::EAnswer::Takes;
			if (bTakes)
			{
				Order.Status = EOrderStatus::Accepted;
				Order.Package = Offer.Offered;
				Order.AskPrice = Offer.Price;
				Order.Offer = FOrderOffer();
				Order.Offer.Asked = Offer.Asked;
				// Somebody who asked to pay later because the big bag was too dear pays now, if they can pay for this one.
				Order.bOnCredit = Order.bOnCredit && Economy.Customers[static_cast<size_t>(Order.Customer)].BudgetLeft < Offer.Price;
				KeepAnHourToWeigh(Economy, Setup, Order);
			}
			FEvent Event = EventFor(Economy, Setup, Order, EEventType::OfferAnswered, bTakes ? ELine::OfferTakes : ELine::OfferWaits);
			Event.Package = Offer.Offered;
			Event.AskedPackage = Offer.Asked;
			Event.Amount = Offer.Price;
			Event.bOnCredit = Order.bOnCredit;
			OutEvents.push_back(Event);
			if (!bTakes)
			{
				CountTheMiss(Economy, Setup, Order);
				KeepOneWant(Economy, Order);
				RemoveOrder(Economy, Order.Id);
			}
		}

		// Moves every order whose moment has come, until nothing more is due at this minute.
		void ProcessDueOrders(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents)
		{
			bool bChanged = true;
			while (bChanged)
			{
				bChanged = false;
				for (FOrder& Order : Economy.Orders)
				{
					if (PendingMinute(Setup, Order) > Economy.Minute)
					{
						continue;
					}
					FCustomerState& State = Economy.Customers[static_cast<size_t>(Order.Customer)];
					const int OrderId = Order.Id;
					switch (Order.Status)
					{
					case EOrderStatus::Planned:
					{
						if (!Regulars::WillText(Economy, Setup, Order.Customer, DayOf(Economy.Minute)))
						{
							RemoveOrder(Economy, OrderId); // version 3: they said goodbye, or got sick, after this text was planned
							break;
						}
						Order.Status = EOrderStatus::Texted;
						State.bHasTexted = true;
						Economy.Today.OrdersTexted += 1;
						OutEvents.push_back(EventFor(Economy, Setup, Order, EEventType::OrderTexted,
							Order.bFirstOrder ? ELine::FirstOrder : ELine::Order));
						SayBiggerBag(Economy, Setup, Order, OutEvents.back()); // before a memory would take the text
						Regulars::OnOrderTexted(Economy, Setup, Order, OutEvents);
						break;
					}
					case EOrderStatus::Texted:
						KeepOneWant(Economy, Order);
						OutEvents.push_back(EventFor(Economy, Setup, Order, EEventType::OrderExpired, ELine::None));
						Regulars::OnNoReply(Economy, Setup, Order, OutEvents);
						CountTheMiss(Economy, Setup, Order);
						RemoveOrder(Economy, OrderId);
						break;
					case EOrderStatus::Accepted:
					{
						if (Order.bBringIt) // they waited at home, and you never came
						{
							KeepOneWant(Economy, Order);
							Economy.Today.CustomersLost += 1;
							OutEvents.push_back(EventFor(Economy, Setup, Order, EEventType::VisitorLeft, ELine::None));
							Regulars::OnNeverBrought(Economy, Setup, Order, OutEvents);
							CountTheMiss(Economy, Setup, Order);
							RemoveOrder(Economy, OrderId);
							break;
						}
						Order.Status = EOrderStatus::AtDoor;
						Order.LeaveMinute = Economy.Minute + std::max(1, Setup.Rules.DoorWaitMinutes);
						AgreeOlderPrice(Economy, Setup, Order);
						// VisitorsAtDoor gives this event again, so whatever it says has to be worked out there too.
						FEvent Event = EventFor(Economy, Setup, Order, EEventType::VisitorArrived, ELine::DoorHello);
						Event.bFirstVisit = State.Visits == 0;
						State.Visits += 1;
						OutEvents.push_back(Event);
						Regulars::OnKnock(Economy, Setup, Order, OutEvents);
						break;
					}
					case EOrderStatus::AtDoor:
						if (Regulars::WaitingTextDue(Economy, Setup, Order))
						{
							Regulars::SendWaitingText(Economy, Setup, Order, OutEvents); // version 3: still knocking
							break;
						}
						[[fallthrough]];
					case EOrderStatus::Haggling:
					{
						if (Order.Haggle.Open != HaggleSim::EOpenOffer::None)
						{
							HoldAgainstPush(Economy, Setup, Order, FCharm(), OutEvents); // silence is holding your price
							break;
						}
						const bool bHaggling = Order.Status == EOrderStatus::Haggling;
						const bool bNeverOpened = !bHaggling && !Order.bDoorAnswered;
						KeepOneWant(Economy, Order);
						Economy.Today.CustomersLost += 1;
						OutEvents.push_back(EventFor(Economy, Setup, Order, EEventType::VisitorLeft,
							bNeverOpened ? ELine::NoAnswer : ELine::None));
						if (bNeverOpened)
						{
							Regulars::OnGaveUp(Economy, Setup, Order, OutEvents);
						}
						else if (!bHaggling)
						{
							Regulars::OnSentAway(Economy, Setup, Order, OutEvents); // you opened, and left them standing there
						}
						if (!bHaggling)
						{
							CountTheMiss(Economy, Setup, Order);
						}
						RemoveOrder(Economy, OrderId);
						break;
					}
					case EOrderStatus::PushedByText:
						if (PushesFor(Setup, Order))
						{
							AnswerByText(Economy, Setup, Order, EHaggleAnswer::Hold, FCharm(), OutEvents); // silence is holding
						}
						else
						{
							Order.Status = EOrderStatus::Accepted; // switched off since: they come at the price you agreed on
						}
						break;
					case EOrderStatus::Offered:
						AnswerOffer(Economy, Setup, Order, OutEvents);
						break;
					}
					bChanged = true;
					break; // the list may have changed: look again from the start
				}
			}
		}

		// Midnight: bills due on the day that ended, the day's summary, then the new day.
		void EndDay(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents)
		{
			const int EndedDay = DayOf(Economy.Minute) - 1;
			bool bEvictNow = false;
			for (int Index = 0; Index < static_cast<int>(Setup.Bills.size()); ++Index)
			{
				const FBill& Bill = Setup.Bills[static_cast<size_t>(Index)];
				FBillState& State = Economy.Bills[static_cast<size_t>(Index)];
				if (State.NextDueDay > EndedDay)
				{
					continue;
				}
				FEvent Event;
				Event.Minute = Economy.Minute;
				Event.Bill = Index;
				Event.Amount = Bill.Amount;
				if (Economy.Cash >= Bill.Amount)
				{
					Economy.Cash -= Bill.Amount;
					Economy.Today.MoneyOut += Bill.Amount;
					State.NextDueDay += std::max(1, Bill.IntervalDays);
					State.DaysLate = 0;
					Event.Type = EEventType::BillPaid;
					Event.Line = ELine::RentTaken;
				}
				else
				{
					State.DaysLate += 1;
					Event.Type = EEventType::BillMissed;
					bEvictNow = bEvictNow || State.DaysLate > Setup.Rules.EvictionDaysLate;
				}
				OutEvents.push_back(Event);
			}

			Economy.Today.CashAtEnd = Economy.Cash;
			Economy.Yesterday = Economy.Today;
			Economy.Today = FDayLedger();
			Economy.Today.Day = EndedDay + 1;
			FEvent DayEvent;
			DayEvent.Type = EEventType::DayEnded;
			DayEvent.Minute = Economy.Minute;
			DayEvent.Amount = Economy.Cash;
			OutEvents.push_back(DayEvent);

			if (bEvictNow)
			{
				Economy.bEvicted = true;
				Economy.Orders.clear();
				FEvent Evicted;
				Evicted.Type = EEventType::Evicted;
				Evicted.Minute = Economy.Minute;
				Evicted.Line = ELine::EvictedPlain;
				OutEvents.push_back(Evicted);
				return;
			}

			const int NewDay = EndedDay + 1;
			const EWeekday Weekday = WeekdayOf(Setup.Rules, NewDay);
			for (size_t Index = 0; Index < Setup.Customers.size(); ++Index)
			{
				if (Setup.Customers[Index].PayDay == Weekday)
				{
					Economy.Customers[Index].BudgetLeft = WeekMoneyOf(Economy, Setup, static_cast<int>(Index), NewDay);
					Economy.Customers[Index].Bigger.bBought = false;
				}
			}
			Regulars::OnNewDay(Economy, Setup, NewDay);
			PlanDay(Economy, Setup, NewDay, Economy.Minute);
		}
	}

	std::vector<std::string> ValidateSetup(const FSetup& Setup)
	{
		std::vector<std::string> Problems;
		const FRules& Rules = Setup.Rules;
		const auto Hour = [&Problems](const char* Column, int Value)
		{
			if (Value < 0 || Value > 23)
			{
				Problems.push_back(std::string(Column) + " must be an hour from 0 to 23, not " + std::to_string(Value));
			}
		};
		Hour("WakeUpHour", Rules.WakeUpHour);
		Hour("NightStartHour", Rules.NightStartHour);
		Hour("OrderTextFirstHour", Rules.OrderTextFirstHour);
		Hour("VisitFirstHour", Rules.VisitFirstHour);
		if (Rules.OrderTextFirstHour >= Rules.VisitFirstHour)
		{
			Problems.push_back("OrderTextFirstHour must come before VisitFirstHour: texts arrive before the knocks start");
		}
		if (Rules.FirstTextBeforeHour != 0
			&& (Rules.FirstTextBeforeHour <= Rules.OrderTextFirstHour || Rules.FirstTextBeforeHour > Rules.VisitFirstHour))
		{
			Problems.push_back("FirstTextBeforeHour must be later than OrderTextFirstHour and no later than VisitFirstHour, or 0 for not used");
		}
		if (Rules.VisitFirstHour >= Rules.NightStartHour)
		{
			Problems.push_back("VisitFirstHour must come before NightStartHour: visitors come in the evening, before night");
		}
		if (Rules.DoorWaitMinutes <= 0)
		{
			Problems.push_back("DoorWaitMinutes must be above 0, or customers leave before you can open the door");
		}
		const int LatestTextHour = Rules.FirstTextBeforeHour != 0 ? Rules.FirstTextBeforeHour : Rules.VisitFirstHour;
		if (Rules.FirstVisitHoursAfterText < 0
			|| (Rules.FirstVisitHoursAfterText > 0 && LatestTextHour + Rules.FirstVisitHoursAfterText > Rules.NightStartHour))
		{
			Problems.push_back("FirstVisitHoursAfterText must be 0 (off), or small enough that the first visit is before NightStartHour");
		}
		if (Rules.StartingCash < 0)
		{
			Problems.push_back("StartingCashUSD can't be negative");
		}
		if (Rules.PlayerMinPricePerGram <= 0 || Rules.PlayerMinPricePerGram > Rules.PlayerMaxPricePerGram)
		{
			Problems.push_back("PlayerMinPricePerGramUSD must be above 0 and no more than PlayerMaxPricePerGramUSD");
		}
		if (Rules.StartingPricePerGram < Rules.PlayerMinPricePerGram || Rules.StartingPricePerGram > Rules.PlayerMaxPricePerGram)
		{
			Problems.push_back("StartingPricePerGramUSD must be between PlayerMinPricePerGramUSD and PlayerMaxPricePerGramUSD");
		}
		if (Rules.EvictionDaysLate < 0)
		{
			Problems.push_back("EvictionDaysLate can't be negative");
		}
		if (!(Rules.RefuseBelowSafety >= 0.f && Rules.RefuseBelowSafety <= 100.f))
		{
			Problems.push_back("RefuseBelowSafety must be from 0 (never) to 100");
		}
		if (!(Rules.BranchGrams >= 0.f) || (Rules.BranchGrams > 0.f && !(Rules.BranchQuality > 0.f && Rules.BranchQuality <= 1.f)))
		{
			Problems.push_back("BranchGrams can't be negative, and a branch needs a BranchQuality above 0 and no more than 1");
		}

		if (Setup.Rules.BagsToStepUp > 0 && Setup.Rules.BagsAWeekCovered < 1)
		{
			Problems.push_back("BagsToStepUp is on, so BagsAWeekCovered must be at least 1, or nobody could pay for a bigger bag");
		}

		if (Setup.PackageSizes.empty())
		{
			Problems.push_back("DT_PackageSizes has no rows for this version");
		}
		for (const FPackageSize& Size : Setup.PackageSizes)
		{
			if (!(Size.Grams > 0.f))
			{
				Problems.push_back("DT_PackageSizes row " + Size.Name + ": Grams must be above 0");
			}
			if (!(Size.PriceShare > 0.f && Size.PriceShare <= 1.f)) // a bigger bag would go for nothing
			{
				Problems.push_back("DT_PackageSizes row " + Size.Name + ": PriceShare must be above 0 and no more than 1");
			}
		}
		for (const FCustomer& Customer : Setup.Customers)
		{
			const std::string Where = "DT_Customers row " + Customer.Name + ": ";
			if (!IsValidPackage(Setup, Customer.UsualOrder))
			{
				Problems.push_back(Where + "UsualOrder isn't a bag size loaded for this version");
			}
			if (Customer.FirstDay < 1)
			{
				Problems.push_back(Where + "FirstDay must be 1 or later");
			}
			if (!(Customer.OrdersPerWeek >= 0.f))
			{
				Problems.push_back(Where + "OrdersPerWeek can't be negative");
			}
			if (Customer.PaysPerGram <= 0)
			{
				Problems.push_back(Where + "PaysPerGramUSD must be above 0");
			}
			if (Customer.HaggleLimitPerGram < Customer.PaysPerGram)
			{
				Problems.push_back(Where + "HaggleLimitPerGramUSD must be at least PaysPerGramUSD");
			}
			if (!(Customer.LightBagToleranceGrams >= 0.f))
			{
				Problems.push_back(Where + "LightBagToleranceGrams can't be negative");
			}
			if (Customer.WeeklyBudget < 0)
			{
				Problems.push_back(Where + "WeeklyBudgetUSD can't be negative");
			}
			if (!(Customer.WalkAwayChanceAtLimit >= 0.f && Customer.WalkAwayChanceAtLimit <= 1.f))
			{
				Problems.push_back(Where + "WalkAwayChanceAtLimit must be from 0 to 1");
			}
			if (!(Customer.TakesHalfChance >= 0.f && Customer.TakesHalfChance <= 1.f))
			{
				Problems.push_back(Where + "TakesHalfChance must be from 0 to 1");
			}
			if (Customer.TopOrder != -1 && !IsValidPackage(Setup, Customer.TopOrder))
			{
				Problems.push_back(Where + "TopOrder isn't a bag size loaded for this version");
			}
		}
		for (const FBill& Bill : Setup.Bills)
		{
			const std::string Where = "DT_Bills row " + Bill.Name + ": ";
			if (Bill.Amount < 0)
			{
				Problems.push_back(Where + "the amount can't be negative");
			}
			// The top is the one Tools/check-data.py holds the table to. Past it, the day a bill is
			// next due leaves what a save can hold, and the run couldn't be loaded again.
			constexpr int MostDays = 365;
			if (Bill.IntervalDays < 1 || Bill.IntervalDays > MostDays)
			{
				Problems.push_back(Where + "IntervalDays must be 1 to 365");
			}
			if (Bill.FirstDueDay < 1 || Bill.FirstDueDay > MostDays)
			{
				Problems.push_back(Where + "FirstDueDay must be 1 to 365");
			}
		}
		for (float Multiplier : Setup.GradeMultiplier)
		{
			if (!(Multiplier >= 0.f))
			{
				Problems.push_back("DT_GradePrices: PriceMultiplier can't be negative");
			}
		}
		if (Setup.Rules.bDiscountTries && (Setup.Haggle.People.size() != Setup.Customers.size() || Setup.Haggle.Reasons.empty()))
		{
			Problems.push_back("DT_GameRules: bDiscountTries is on, so DT_HaggleReasons and the haggling columns of DT_Customers have to be loaded too");
		}
		if (Setup.Rules.bPriceFollowsScore)
		{
			float Last = -1.f;
			for (float At : Setup.GradeAtScore)
			{
				if (At < 0.f)
				{
					continue;
				}
				if (!(At > Last && At <= 100.f))
				{
					Problems.push_back("DT_GradePrices: AtScore must rise from grade to grade, and be 100 or less");
				}
				Last = At;
			}
			if (Last < 0.f)
			{
				Problems.push_back("DT_GradePrices: the price follows the score, so at least one row needs an AtScore");
			}
		}
		for (const std::string& Problem : Regulars::Validate(Setup))
		{
			Problems.push_back(Problem);
		}
		return Problems;
	}

	FEconomy NewEconomy(const FSetup& Setup, FMinute StartMinute, std::uint64_t Seed, FEvents& OutEvents)
	{
		FEconomy Economy;
		Economy.Minute = std::max<FMinute>(0, StartMinute);
		Economy.Cash = std::max<FCents>(0, Setup.Rules.StartingCash);
		Economy.RandomState = Seed;
		Economy.Customers.resize(Setup.Customers.size());
		for (size_t Index = 0; Index < Setup.Customers.size(); ++Index)
		{
			Economy.Customers[Index].BudgetLeft = Setup.Customers[Index].WeeklyBudget;
		}
		Regulars::Start(Economy, Setup, Seed);
		Economy.Bills.resize(Setup.Bills.size());
		for (size_t Index = 0; Index < Setup.Bills.size(); ++Index)
		{
			// A run that starts late, from a save with a clock and no money, may be past a bill's first day. Only a
			// run that starts on day 1 can owe a bill the same night, because then the table says so.
			const int Today = DayOf(Economy.Minute);
			Economy.Bills[Index].NextDueDay = Today > 1 ? FirstDueDayAfter(Setup.Bills[Index], Today) : Setup.Bills[Index].FirstDueDay;
			// A bill due tomorrow, in a run that starts at or after the reminder's time:
			// the clock never passes that minute, so the reminder comes now.
			if (Economy.Bills[Index].NextDueDay == DayOf(Economy.Minute) + 1 && ReminderMinute(Setup, Economy.Bills[Index]) <= Economy.Minute)
			{
				OutEvents.push_back(ReminderFor(Economy, Setup, static_cast<int>(Index)));
			}
		}
		SetPricePerGram(Economy, Setup, Setup.Rules.StartingPricePerGram);
		Economy.Today.Day = DayOf(Economy.Minute);
		PlanDay(Economy, Setup, Economy.Today.Day, Economy.Minute);
		return Economy;
	}

	void AdvanceTo(FEconomy& Economy, const FSetup& Setup, FMinute Minute, FEvents& OutEvents)
	{
		for (;;)
		{
			if (Economy.bEvicted)
			{
				Economy.Minute = std::max(Economy.Minute, Minute); // the clock still moves; nothing happens
				return;
			}
			ProcessDueOrders(Economy, Setup, OutEvents);
			Regulars::GetSick(Economy, Setup, OutEvents); // version 3: a bad bag catches up with somebody
			Regulars::TrySamples(Economy, Setup, OutEvents); // version 3: somebody makes up their mind about a free sample
			if (Economy.Minute >= Minute)
			{
				return;
			}

			// Jump to the next moment anything happens: an order's next step, somebody getting sick or trying a sample, a reminder, midnight or the target.
			const FMinute Midnight = StartOfDay(DayOf(Economy.Minute) + 1);
			FMinute Next = Regulars::NextHomeMinute(Economy, std::min(Minute, Midnight));
			for (const FOrder& Order : Economy.Orders)
			{
				const FMinute Due = PendingMinute(Setup, Order);
				if (Due > Economy.Minute)
				{
					Next = std::min(Next, Due);
				}
			}
			for (const FBillState& Bill : Economy.Bills)
			{
				const FMinute Reminder = ReminderMinute(Setup, Bill);
				if (Reminder > Economy.Minute)
				{
					Next = std::min(Next, Reminder);
				}
			}

			AccumulateUrge(Economy, Setup, Next - Economy.Minute);
			const FMinute Previous = Economy.Minute;
			Economy.Minute = Next;

			for (int Index = 0; Index < static_cast<int>(Economy.Bills.size()); ++Index)
			{
				const FMinute Reminder = ReminderMinute(Setup, Economy.Bills[static_cast<size_t>(Index)]);
				if (Reminder > Previous && Reminder <= Economy.Minute && Economy.Bills[static_cast<size_t>(Index)].NextDueDay > 1)
				{
					OutEvents.push_back(ReminderFor(Economy, Setup, Index));
				}
			}
			if (Economy.Minute == Midnight)
			{
				EndDay(Economy, Setup, OutEvents);
			}
		}
	}

	FCents SetPricePerGram(FEconomy& Economy, const FSetup& Setup, FCents PricePerGram)
	{
		const FRules& Rules = Setup.Rules;
		const FCents Low = std::max<FCents>(1, Rules.PlayerMinPricePerGram);
		const FCents High = std::max(Low, Rules.PlayerMaxPricePerGram);
		Economy.PricePerGram = std::clamp(PricePerGram, Low, High);
		return Economy.PricePerGram;
	}

	bool TextAhead(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents)
	{
		if (Economy.bEvicted)
		{
			return false;
		}
		ProcessDueOrders(Economy, Setup, OutEvents); // whatever is due has already been sent
		FOrder* Next = nullptr;
		for (FOrder& Order : Economy.Orders)
		{
			// A regular can go quiet after their text was planned (WillText): that one is never sent.
			if (Order.Status == EOrderStatus::Planned && DayOf(Order.TextMinute) == DayOf(Economy.Minute)
				&& Regulars::WillText(Economy, Setup, Order.Customer, DayOf(Economy.Minute))
				&& (Next == nullptr || Order.TextMinute < Next->TextMinute))
			{
				Next = &Order;
			}
		}
		if (Next == nullptr)
		{
			return false;
		}
		const int Sent = Next->Id;
		const FMinute Planned = Next->TextMinute;
		Next->TextMinute = Economy.Minute;
		ProcessDueOrders(Economy, Setup, OutEvents);
		// How quickly you answer still counts from the hour they would have written, so nobody
		// is slow for answering then.
		if (FOrder* Order = FindOpenOrder(Economy, Sent))
		{
			Order->TextMinute = Planned;
		}
		return true;
	}

	bool KeepsInTouch(const FEconomy& Economy, const FSetup& Setup, int Customer)
	{
		return !Economy.bEvicted && Customer >= 0 && Customer < static_cast<int>(Economy.Customers.size())
			&& Customer < static_cast<int>(Setup.Customers.size()) && Economy.Customers[static_cast<size_t>(Customer)].bHasTexted
			&& !HasOpenOrder(Economy, Customer) // nobody says "no order" while you're expecting them
			&& Regulars::WillText(Economy, Setup, Customer, DayOf(Economy.Minute));
	}

	bool AnswerOrder(FEconomy& Economy, const FSetup& Setup, int OrderId, bool bAccept, FEvents& OutEvents)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr || Order->Status != EOrderStatus::Texted)
		{
			return false;
		}
		if (bAccept)
		{
			SayYes(Economy, Setup, *Order);
			KeepAnHourToWeigh(Economy, Setup, *Order);
			Regulars::OnAnswered(Economy, Setup, *Order, true, OutEvents);
			PushByText(Economy, Setup, *Order, OutEvents);
			return true;
		}
		// They still want it: they'll try again tomorrow.
		KeepOneWant(Economy, *Order);
		OutEvents.push_back(EventFor(Economy, Setup, *Order, EEventType::OrderDeclined, ELine::Declined));
		Regulars::OnAnswered(Economy, Setup, *Order, false, OutEvents);
		CountTheMiss(Economy, Setup, *Order);
		RemoveOrder(Economy, OrderId);
		return true;
	}

	bool OfferLess(FEconomy& Economy, const FSetup& Setup, int OrderId, int Package, float SpareGrams, int ReplyMinutes, FEvents& OutEvents)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (!Setup.Rules.bCanOfferLess || Economy.bEvicted || Order == nullptr || Order->Status != EOrderStatus::Texted
			|| !IsValidPackage(Setup, Order->Package))
		{
			return false;
		}
		const std::vector<int> Sizes = OfferLessSim::SizesToOffer(Setup.PackageSizes, Order->Package, SpareGrams);
		if (std::find(Sizes.begin(), Sizes.end(), Package) == Sizes.end())
		{
			return false;
		}
		const float Asked = Setup.PackageSizes[static_cast<size_t>(Order->Package)].Grams;
		Order->Status = EOrderStatus::Offered;
		Order->Offer.Asked = Order->Package;
		Order->Offer.Offered = Package;
		Order->Offer.AnswerMinute = OfferLessSim::AnswerMinute(Economy.Minute, ReplyMinutes, Order->VisitMinute);
		Order->Offer.Price = OfferLessSim::OfferPrice(AskingPriceFor(Economy, Setup, Order->Customer, Order->Package), Asked, Setup.PackageSizes[static_cast<size_t>(Package)].Grams);
		FEvent Event = EventFor(Economy, Setup, *Order, EEventType::OfferedLess, ELine::None);
		Event.Package = Package;
		Event.AskedPackage = Order->Offer.Asked;
		Event.Amount = Order->Offer.Price;
		OutEvents.push_back(Event);
		// It costs no trust, but it is your reply to their text, so a slow one still counts as slow.
		Regulars::OnAnswered(Economy, Setup, *Order, true, OutEvents);
		ProcessDueOrders(Economy, Setup, OutEvents); // with the knock this close, they answer at once
		return true;
	}

	FCents MoneyToSpare(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order)
	{
		const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order.Customer)];
		const FCents Budget = std::max<FCents>(0, Economy.Customers[static_cast<size_t>(Order.Customer)].BudgetLeft);
		const BiggerBagSim::FRules Rules = BiggerBagSim::RulesOf(Setup.Rules);
		const int Day = DayOf(Economy.Minute);
		if (!BiggerBagSim::IsOn(Rules, Day))
		{
			const FCents Bag = BagPrice(Customer.PaysPerGram, Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams);
			return Bag > 0 ? Budget % Bag : Budget;
		}
		// The bag they came for first. Then every bag this week's money still buys, from the size they're on down
		// to their usual, at what your bud is worth to them (never less than Good, as AsksFor counts it).
		const FBiggerBag& Bigger = Economy.Customers[static_cast<size_t>(Order.Customer)].Bigger;
		const BiggerBagSim::FPerson Buyer = BuyerOf(Customer);
		const float Worth = std::max(1.f, LastWorth(Economy, Setup, Order.Customer));
		const auto Spare = [&](const FBiggerBag& State, FCents Left)
		{
			for (size_t Step = 0; Step <= Setup.PackageSizes.size(); ++Step) // each time round is a smaller size
			{
				const int Package = BiggerBagSim::AsksFor(Rules, Setup.PackageSizes, Buyer, State, Customer.PaysPerGram, Left, Worth, Day);
				const FCents Bag = BiggerBagSim::BagWorth(Rules, Setup.PackageSizes, Buyer, Customer.PaysPerGram, Package, Worth, Day);
				if (Bag <= 0 || Bag > Left)
				{
					break;
				}
				Left %= Bag;
			}
			return Left;
		};
		const FCents Now = Order.AskPrice > 0 ? Order.AskPrice : AskingPriceFor(Economy, Setup, Order.Customer, Order.Package);
		const FCents After = Order.bOnCredit ? Budget : std::max<FCents>(0, Budget - Now);
		const FCents Same = Spare(Bigger, After);
		if (Order.Offer.Asked >= 0)
		{
			return Same; // a smaller bag than they asked for brings nobody up a size
		}
		// This bag may be the one that takes them up, and then the next one costs more.
		const BiggerBagSim::FStep Step = BiggerBagSim::AfterBag(Rules, Setup.PackageSizes, Buyer, Bigger, BiggerBagSim::EBagResult::Fair, Day);
		if (!Step.bSteppedUp)
		{
			return Same;
		}
		const auto Week = [&](const FBiggerBag& State)
		{
			return BiggerBagSim::WeekMoney(Rules, Setup.PackageSizes, Buyer, State, Customer.PaysPerGram, Customer.WeeklyBudget, Worth, Day);
		};
		return std::min(Same, Spare(Step.State, After + std::max<FCents>(0, Week(Step.State) - Week(Bigger))));
	}

	bool AcceptToBring(FEconomy& Economy, const FSetup& Setup, int OrderId, FMinute GiveUpMinute, FEvents& OutEvents)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr || Order->Status != EOrderStatus::Texted || GiveUpMinute <= Economy.Minute)
		{
			return false;
		}
		Order->bBringIt = true;
		Order->LeaveMinute = GiveUpMinute;
		SayYes(Economy, Setup, *Order);
		Regulars::OnAnswered(Economy, Setup, *Order, true, OutEvents);
		return true;
	}

	bool ArrivedAtTheirs(FEconomy& Economy, const FSetup& Setup, int OrderId, FMinute MinutesLate, FEvents& OutEvents)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr || !Order->bBringIt || Order->Status != EOrderStatus::Accepted)
		{
			return false;
		}
		Order->Status = EOrderStatus::AtDoor;
		Order->KnockMinute = Economy.Minute;
		Order->LeaveMinute = Economy.Minute + std::max(1, Setup.Rules.DoorWaitMinutes);
		Order->bDoorAnswered = true; // you're face to face: nothing left to open, and no "I'm outside" text
		AgreeOlderPrice(Economy, Setup, *Order);
		// Visits stays: it counts knocks at your door, and they haven't seen it.
		Regulars::OnBroughtIt(Economy, Setup, *Order, MinutesLate, OutEvents);
		return true;
	}

	bool CallOffBringing(FEconomy& Economy, const FSetup& Setup, int OrderId, bool bTheyWereWaiting, FEvents& OutEvents)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr || !Order->bBringIt || Order->Status != EOrderStatus::Accepted)
		{
			return false;
		}
		KeepOneWant(Economy, *Order);
		if (bTheyWereWaiting)
		{
			Economy.Today.CustomersLost += 1;
			OutEvents.push_back(EventFor(Economy, Setup, *Order, EEventType::VisitorLeft, ELine::None));
			Regulars::OnNeverBrought(Economy, Setup, *Order, OutEvents);
		}
		else
		{
			OutEvents.push_back(EventFor(Economy, Setup, *Order, EEventType::OrderDeclined, ELine::Declined));
			if (Order->bOnCredit) // still a no to credit
			{
				RecordTrustEvent(Economy, Setup, Order->Customer, ETrustEvent::RefusedCredit, 0.f, OutEvents);
			}
		}
		CountTheMiss(Economy, Setup, *Order);
		RemoveOrder(Economy, OrderId);
		return true;
	}

	bool AnswerDoor(FEconomy& Economy, const FSetup& Setup, int OrderId, FEvents& OutEvents)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr || Order->Status != EOrderStatus::AtDoor || Order->bDoorAnswered)
		{
			return false;
		}
		OpenTo(Economy, Setup, *Order, OutEvents);
		return true;
	}

	FCents PriceAsked(const FSetup& Setup, const FOrder& Order)
	{
		return Order.Haggle.bByWeight && IsValidPackage(Setup, Order.Package)
			? HaggleSim::PriceByWeight(Order.AskPrice, Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams, ShownGrams(Order.Bag))
			: Order.AskPrice;
	}

	EOfferResult OfferBag(FEconomy& Economy, const FSetup& Setup, int OrderId, const FBag& Bag, FEvents& OutEvents,
		const FCharm& Charm, EBagPrice Price)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr || Order->Status != EOrderStatus::AtDoor
			|| !IsValidCustomer(Setup, Order->Customer) || !IsValidPackage(Setup, Order->Package))
		{
			return EOfferResult::NotAtDoor;
		}
		// A haggling customer is remembered by the bag's numbers, not the bag, so with two players
		// the same bag could go to the next one too, and both pay. Nothing moves until they're answered.
		if (std::any_of(Economy.Orders.begin(), Economy.Orders.end(),
			[OrderId](const FOrder& Other) { return Other.Id != OrderId && Other.Status == EOrderStatus::Haggling; }))
		{
			return EOfferResult::AnswerFirst;
		}
		OpenTo(Economy, Setup, *Order, OutEvents);
		if (!std::isfinite(Bag.Grams) || Bag.Grams > MaxBagGrams || Bag.Grams < SmallestAcceptableGrams(Setup, Order->Package))
		{
			return EOfferResult::BagTooLight;
		}
		// A moldy bag, where the rules have a line for it. A safety that isn't a number is under any line.
		if (Setup.Rules.RefuseBelowSafety > 0.f && !(Bag.Safety >= Setup.Rules.RefuseBelowSafety))
		{
			return EOfferResult::BagMoldy;
		}
		const float Grams = Setup.PackageSizes[static_cast<size_t>(Order->Package)].Grams;
		FCents Usual = 0;
		FCents Limit = 0;
		CustomerPrices(Economy, Setup, Order->Customer, Order->Package, QualityPriceScale(Setup, Bag), Usual, Limit);

		Order->Bag = Bag;
		// Priced by grade, or not a real score: there's nothing more to remember or save.
		Order->Bag.Score = Setup.Rules.bPriceFollowsScore && Bag.Score >= 0.f ? std::min(Bag.Score, 100.f) : -1.f;
		const bool bPushes = PushesFor(Setup, *Order);
		// The scale's reading only matters to a push. A scale that's broken or off its range counts as right.
		Order->Bag.ShownGrams = bPushes && std::isfinite(Bag.ShownGrams) && Bag.ShownGrams > 0.f && Bag.ShownGrams <= MaxBagGrams
			&& Bag.ShownGrams != Bag.Grams ? Bag.ShownGrams : 0.f;
		if (Order->AskPrice <= 0) // a save from before the order kept its price
		{
			Order->AskPrice = AskingPriceFor(Economy, Setup, Order->Customer, Order->Package);
		}
		// Asking by weight means something only for a bag your own scale says is off.
		const HaggleSim::EBag Looks = bPushes ? HaggleSim::BagLooks(Setup.Haggle.Rules, Grams, ShownGrams(Order->Bag)) : HaggleSim::EBag::Fair;
		Order->Haggle.bByWeight = Price == EBagPrice::ByWeight && Looks != HaggleSim::EBag::Fair;
		const FCents Ask = PriceAsked(Setup, *Order);
		if (Order->Haggle.bByWeight)
		{
			// Extra they've said no to once stays unpaid for. Another, lighter bag doesn't change their mind.
			if (Looks == HaggleSim::EBag::Fat && (Order->Haggle.bTurnedDownExtra
				|| !HaggleSim::TakesExtra(Setup.Haggle.Rules, Setup.Haggle.People[static_cast<size_t>(Order->Customer)], Grams,
					ShownGrams(Order->Bag), Ask, Economy.Customers[static_cast<size_t>(Order->Customer)].BudgetLeft, Order->bOnCredit,
					HaggleSim::DiceFor(Order->Haggle.Dice))))
			{
				if (!Order->Haggle.bTurnedDownExtra) // the first time, they wait while you fill another
				{
					Order->LeaveMinute = std::max(Order->LeaveMinute, Economy.Minute + std::max(1, Setup.Rules.DoorWaitMinutes));
				}
				Order->Haggle.bTurnedDownExtra = true;
				Order->Haggle.bByWeight = false;
				FEvent Event = EventFor(Economy, Setup, *Order, EEventType::ExtraTurnedDown, ELine::NoExtra);
				Event.Amount = Ask;
				OutEvents.push_back(Event);
				return EOfferResult::TurnedDownExtra;
			}
			BagPrices(Economy, Setup, *Order, Usual, Limit); // for the grams you're charging for
		}
		HaggleSim::EOpenOffer Open = HaggleSim::EOpenOffer::None;
		FCents Offer = Usual;
		ELine Line = ELine::Haggle;
		if (bPushes && Ask <= Limit)
		{
			const HaggleSim::FPerson& Person = Setup.Haggle.People[static_cast<size_t>(Order->Customer)];
			HaggleSim::FPush Push;
			if (!Order->Haggle.bByWeight && HaggleSim::ShowsThin(Setup.Haggle.Rules, Person, Grams, Bag.Grams))
			{
				// Of a price above their usual, the word starts at their usual. Otherwise a dear price on a
				// thin bag would pay better than the same price on a full one.
				Push = HaggleSim::ThinBagWord(Setup.Haggle.Rules, std::min(Ask, Usual), Grams, ShownGrams(Order->Bag));
			}
			if (Push.bPushes)
			{
				Open = HaggleSim::EOpenOffer::ThinBag;
				Line = ELine::ThinBag;
			}
			else
			{
				// Nothing to say about the bag, or the scale says there's nothing to take off.
				Push = HaggleSim::PushNow(Setup.Haggle, Person, MomentAtTheDoor(Economy, Setup, *Order, Usual, Limit),
					HaggleSim::DiceFor(Order->Haggle.Dice));
				Open = Push.Reason >= 0 ? HaggleSim::EOpenOffer::Discount : HaggleSim::EOpenOffer::OverUsual;
			}
			if (!Push.bPushes)
			{
				CompleteSale(Economy, Setup, *Order, Ask, ELine::Thanks, Charm, OutEvents);
				return EOfferResult::Sold;
			}
			Offer = Push.Offer;
			Order->Haggle.Reason = Push.Reason;
			Order->Haggle.bReasonTrue = Push.bTrue;
		}
		else if (Ask <= Usual)
		{
			CompleteSale(Economy, Setup, *Order, Ask, ELine::Thanks, Charm, OutEvents);
			return EOfferResult::Sold;
		}
		const bool bFinalOffer = Ask > Limit;
		bool bAskedTooMuch = false; // it's the price they can't stomach, not this bud
		if (bFinalOffer)
		{
			// Where the price follows the bud: a regular who would have paid this for their usual
			// finds this bud isn't worth it, and names their price once before walking.
			FCents UsualBudPrice = 0;
			FCents UsualBudLimit = 0;
			CustomerPrices(Economy, Setup, Order->Customer, Order->Package, 1.f, UsualBudPrice, UsualBudLimit);
			if (Order->Haggle.bByWeight)
			{
				UsualBudLimit = HaggleSim::PriceByWeight(UsualBudLimit, Grams, ShownGrams(Order->Bag));
			}
			if (!Setup.Rules.bPriceFollowsScore || Usual <= 0)
			{
				Walk(Economy, Setup, *Order, ELine::TooExpensive, OutEvents);
				return EOfferResult::WalkedAway;
			}
			// Past that, one who's asked too much says what they would pay, unless the ask is silly.
			if (Ask > UsualBudLimit)
			{
				const double MostAsk = static_cast<double>(std::max(Limit, UsualBudLimit))
					* (1.0 + static_cast<double>(Setup.Haggle.Rules.NamesPriceUpToShare));
				if (!(Setup.Haggle.Rules.NamesPriceUpToShare > 0.f) || static_cast<double>(Ask) > MostAsk)
				{
					Walk(Economy, Setup, *Order, ELine::TooExpensive, OutEvents);
					return EOfferResult::WalkedAway;
				}
				bAskedTooMuch = true;
				// Under their usual, in whole dollars: otherwise a silly price would be the safe way to get it.
				const double Named = static_cast<double>(Usual) * static_cast<double>(Setup.Haggle.Rules.NamedPriceShare);
				Offer = std::max<FCents>(CentsPerDollar, static_cast<FCents>(std::floor(Named / CentsPerDollar + 1e-6)) * CentsPerDollar);
			}
			Open = bPushes ? HaggleSim::EOpenOffer::Final : HaggleSim::EOpenOffer::None;
			// A bag that shows short still comes off their price, whether it's the price or the bud they mind.
			if (bPushes && !Order->Haggle.bByWeight
				&& HaggleSim::ShowsThin(Setup.Haggle.Rules, Setup.Haggle.People[static_cast<size_t>(Order->Customer)], Grams, Bag.Grams))
			{
				const HaggleSim::FPush Thin = HaggleSim::ThinBagWord(Setup.Haggle.Rules, Offer, Grams, ShownGrams(Order->Bag));
				Offer = Thin.bPushes ? Thin.Offer : Offer;
			}
		}
		Order->Status = EOrderStatus::Haggling;
		Order->Haggle.Open = Open;
		Order->OfferPrice = Offer;
		Order->MiddlePrice = bFinalOffer || Open == HaggleSim::EOpenOffer::ThinBag
			? Offer : MiddlePriceFor(Ask, Offer, Charm.BetterPriceShare);
		Order->LeaveMinute = std::max(Order->LeaveMinute, Economy.Minute + std::max(1, Setup.Rules.DoorWaitMinutes));
		FEvent Event = EventFor(Economy, Setup, *Order, EEventType::HaggleStarted, Line);
		Event.Asked = Ask;
		Event.Amount = Order->OfferPrice;
		Event.Offer = Open;
		if (bAskedTooMuch)
		{
			Event.MemoryLine = "AskedTooMuch"; // lines of their own: the bud isn't what's wrong
		}
		else if (Open == HaggleSim::EOpenOffer::Discount)
		{
			Event.Reason = Order->Haggle.Reason;
			Event.MemoryLine = "Push_" + Setup.Haggle.Reasons[static_cast<size_t>(Order->Haggle.Reason)].Name;
		}
		OutEvents.push_back(Event);
		return EOfferResult::Haggling;
	}

	EOfferResult AnswerHaggle(FEconomy& Economy, const FSetup& Setup, int OrderId, EHaggleAnswer Answer, FEvents& OutEvents,
		const FCharm& Charm)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr
			|| (Order->Status != EOrderStatus::Haggling && Order->Status != EOrderStatus::PushedByText)
			|| (Answer == EHaggleAnswer::LetThemHaveIt && !Setup.Rules.bDiscountTries))
		{
			return EOfferResult::NotAtDoor;
		}
		if (Order->Status == EOrderStatus::PushedByText)
		{
			return IsValidCustomer(Setup, Order->Customer) ? AnswerByText(Economy, Setup, *Order, Answer, Charm, OutEvents) : EOfferResult::NotAtDoor;
		}
		if (Answer == EHaggleAnswer::LetThemHaveIt)
		{
			CompleteSale(Economy, Setup, *Order, Order->OfferPrice, ELine::GotDiscount, Charm, OutEvents);
			return EOfferResult::Sold;
		}
		if (Answer == EHaggleAnswer::MeetInMiddle)
		{
			CompleteSale(Economy, Setup, *Order, Order->MiddlePrice, ELine::MetInMiddle, Charm, OutEvents);
			return EOfferResult::Sold;
		}
		if (Order->Haggle.Open != HaggleSim::EOpenOffer::None)
		{
			return HoldAgainstPush(Economy, Setup, *Order, Charm, OutEvents);
		}
		// Holding: almost sure just above their usual price, and up to WalkAwayChanceAtLimit
		// at their limit, in a straight line between.
		const FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order->Customer)];
		FCents Usual = 0;
		FCents Limit = 0;
		CustomerPrices(Economy, Setup, Order->Customer, Order->Package,
			QualityPriceScale(Setup, Order->Bag), Usual, Limit);
		if (IsFinalOffer(Economy, Setup, OrderId))
		{
			Walk(Economy, Setup, *Order, ELine::HeldLeaves, OutEvents); // they had named their price
			return EOfferResult::WalkedAway;
		}
		const double Into = Limit > Usual
			? static_cast<double>(Order->AskPrice - Usual) / static_cast<double>(Limit - Usual)
			: 1.0;
		double WalkChance = std::clamp(static_cast<double>(Customer.WalkAwayChanceAtLimit) * std::clamp(Into, 0.0, 1.0), 0.0, 1.0);
		if (Setup.Trust.bEnabled)
		{
			double Pay = 1.0;
			double WalkAway = 1.0;
			Regulars::PriceScales(Economy, Setup, Order->Customer, Pay, WalkAway);
			WalkChance = std::clamp(WalkChance * WalkAway, 0.0, 1.0); // version 3: trust makes them stay
		}
		if (RandomUnit(Economy.RandomState) < WalkChance)
		{
			Walk(Economy, Setup, *Order, ELine::HeldLeaves, OutEvents);
			return EOfferResult::WalkedAway;
		}
		CompleteSale(Economy, Setup, *Order, Order->AskPrice, ELine::HeldPays, Charm, OutEvents);
		return EOfferResult::Sold;
	}

	ESampleResult GiveSample(FEconomy& Economy, const FSetup& Setup, int OrderId, const FBag& Sample, FEvents& OutEvents)
	{
		if (!Setup.Trust.bEnabled)
		{
			return ESampleResult::Off;
		}
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr || !IsValidCustomer(Setup, Order->Customer)
			|| (Order->Status != EOrderStatus::AtDoor && Order->Status != EOrderStatus::Haggling))
		{
			return ESampleResult::NotAtDoor;
		}
		OpenTo(Economy, Setup, *Order, OutEvents);
		if (!std::isfinite(Sample.Grams) || Sample.Grams <= 0.f || Sample.Grams > MaxBagGrams || Sample.Grams < Setup.Trust.Rules.SampleMinGrams)
		{
			return ESampleResult::TooSmall;
		}
		return Regulars::TakeSample(Economy, Setup, Order->Customer, Sample) ? ESampleResult::Taken : ESampleResult::TooSoon;
	}

	bool SendAway(FEconomy& Economy, const FSetup& Setup, int OrderId, FEvents& OutEvents)
	{
		FOrder* Order = FindOpenOrder(Economy, OrderId);
		if (Economy.bEvicted || Order == nullptr
			|| (Order->Status != EOrderStatus::AtDoor && Order->Status != EOrderStatus::Haggling))
		{
			return false;
		}
		if (Order->Haggle.Open != HaggleSim::EOpenOffer::None)
		{
			// Closing the door in the middle of a push is holding your price, and they don't come back tomorrow for it.
			FCustomerState& State = Economy.Customers[static_cast<size_t>(Order->Customer)];
			State.Urge = std::max(0.0, State.Urge - 1.0);
			RememberIfCaught(Economy, Setup, *Order);
		}
		KeepOneWant(Economy, *Order);
		Economy.Today.CustomersLost += 1;
		OutEvents.push_back(EventFor(Economy, Setup, *Order, EEventType::VisitorLeft, ELine::None));
		Regulars::OnSentAway(Economy, Setup, *Order, OutEvents);
		if (Order->Status == EOrderStatus::AtDoor && Order->Haggle.Open == HaggleSim::EOpenOffer::None)
		{
			CountTheMiss(Economy, Setup, *Order); // shut on a haggle, it's the price that didn't suit
		}
		RemoveOrder(Economy, OrderId);
		return true;
	}

	FBag BagForSale(const CraftSim::FBag& Sealed)
	{
		FBag Bag;
		Bag.Grams = Sealed.TrueGrams;
		Bag.Grade = Sealed.Quality.Grade;
		Bag.Safety = Sealed.Quality.Safety;
		Bag.Score = Sealed.Quality.Overall;
		Bag.ShownGrams = Sealed.ShownGrams;
		return Bag;
	}

	bool SameBag(const FBag& One, const FBag& Other)
	{
		return One.Grams == Other.Grams && One.Grade == Other.Grade && One.Safety == Other.Safety
			&& One.Score == Other.Score && One.ShownGrams == Other.ShownGrams;
	}

	float QualityPriceScale(const FSetup& Setup, const FBag& Bag)
	{
		if (!Setup.Rules.bPriceFollowsScore || !(Bag.Score >= 0.f))
		{
			return GradeMultiplier(Setup, Bag.Grade);
		}
		// The two points nearest the score, one on each side.
		int Below = -1;
		int Above = -1;
		for (int Index = 0; Index < GradeCount; ++Index)
		{
			const float At = Setup.GradeAtScore[Index];
			if (At < 0.f)
			{
				continue;
			}
			if (At <= Bag.Score && (Below < 0 || At > Setup.GradeAtScore[Below]))
			{
				Below = Index;
			}
			if (At >= Bag.Score && (Above < 0 || At < Setup.GradeAtScore[Above]))
			{
				Above = Index;
			}
		}
		if (Below < 0 && Above < 0)
		{
			return GradeMultiplier(Setup, Bag.Grade);
		}
		const float Low = GradeMultiplier(Setup, static_cast<PlantSim::EGrade>(Below < 0 ? Above : Below));
		if (Below < 0 || Above < 0 || !(Setup.GradeAtScore[Above] > Setup.GradeAtScore[Below]))
		{
			return Low;
		}
		const float Share = (Bag.Score - Setup.GradeAtScore[Below]) / (Setup.GradeAtScore[Above] - Setup.GradeAtScore[Below]);
		return Low + (GradeMultiplier(Setup, static_cast<PlantSim::EGrade>(Above)) - Low) * Share;
	}

	float SmallestOrderGrams(const FSetup& Setup)
	{
		const int Package = SmallestOrder(Setup);
		return Package < 0 ? 0.f : Setup.PackageSizes[static_cast<size_t>(Package)].Grams;
	}

	float LightestBagTaken(const FSetup& Setup)
	{
		const int Package = SmallestOrder(Setup);
		return Package < 0 ? 0.f : SmallestAcceptableGrams(Setup, Package);
	}

	FCents PaysWithoutAWord(const FEconomy& Economy, const FSetup& Setup, int OrderId, const FBag& Bag)
	{
		const FOrder* Order = FindOrder(Economy, OrderId);
		if (Order == nullptr || !IsValidCustomer(Setup, Order->Customer) || !IsValidPackage(Setup, Order->Package))
		{
			return 0;
		}
		FCents Usual = 0;
		FCents Limit = 0;
		CustomerPrices(Economy, Setup, Order->Customer, Order->Package, QualityPriceScale(Setup, Bag), Usual, Limit);
		return Usual;
	}

	bool IsFinalOffer(const FEconomy& Economy, const FSetup& Setup, int OrderId)
	{
		// Meeting in the middle is always at least a dollar over their price, except in a final offer.
		const FOrder* Order = FindOrder(Economy, OrderId);
		if (Order != nullptr && Order->Haggle.Open != HaggleSim::EOpenOffer::None)
		{
			return Order->Status == EOrderStatus::Haggling && Order->Haggle.Open == HaggleSim::EOpenOffer::Final;
		}
		return Setup.Rules.bPriceFollowsScore && Order != nullptr && Order->Status == EOrderStatus::Haggling
			&& Order->MiddlePrice == Order->OfferPrice;
	}

	bool DollarsToCents(double Dollars, FCents& OutCents)
	{
		// Turning "not a number", infinity or an amount too big for 64 bits into a whole
		// number is undefined in C++, so those are refused before rounding.
		if (!std::isfinite(Dollars) || std::fabs(Dollars) > MaxDollars)
		{
			return false;
		}
		OutCents = static_cast<FCents>(std::llround(Dollars * static_cast<double>(CentsPerDollar)));
		return true;
	}

	float PriceShareFor(const FSetup& Setup, int Customer, int Package, int Day)
	{
		if (!IsValidCustomer(Setup, Customer))
		{
			return 1.f;
		}
		return BiggerBagSim::ShareOf(BiggerBagSim::RulesOf(Setup.Rules), Setup.PackageSizes, BuyerOf(Setup.Customers[static_cast<size_t>(Customer)]), Package, Day);
	}

	FCents AskingPriceFor(const FEconomy& Economy, const FSetup& Setup, int Customer, int Package)
	{
		if (!IsValidPackage(Setup, Package))
		{
			return 0;
		}
		const double Share = static_cast<double>(PriceShareFor(Setup, Customer, Package, DayOf(Economy.Minute)));
		return BagPrice(static_cast<FCents>(std::llround(static_cast<double>(Economy.PricePerGram) * Share)), Setup.PackageSizes[static_cast<size_t>(Package)].Grams);
	}

	float StreetShare(const FSetup& Setup, int Package)
	{
		if (Setup.Rules.BagsToStepUp <= 0 || !IsValidPackage(Setup, Package))
		{
			return 1.f;
		}
		const float Share = Setup.PackageSizes[static_cast<size_t>(Package)].PriceShare;
		return Share > 0.f && Share < 1.f ? Share : 1.f;
	}

	FCents StreetBagPrice(const FSetup& Setup, int Package)
	{
		if (!IsValidPackage(Setup, Package))
		{
			return 0;
		}
		const FPackageSize& Size = Setup.PackageSizes[static_cast<size_t>(Package)];
		const float Share = StreetShare(Setup, Package);
		return Share < 1.f ? BagPrice(static_cast<FCents>(std::llround(static_cast<double>(Setup.Rules.StartingPricePerGram) * static_cast<double>(Share))), Size.Grams)
			: Size.StreetPrice;
	}

	FCents BagPrice(FCents PricePerGram, float Grams)
	{
		if (!std::isfinite(Grams))
		{
			return 0;
		}
		const double Dollars = static_cast<double>(PricePerGram) / static_cast<double>(CentsPerDollar) * static_cast<double>(std::max(0.f, Grams));
		return RoundToDollar(ToCents(Dollars));
	}

	const FOrder* FindOrder(const FEconomy& Economy, int OrderId)
	{
		for (const FOrder& Order : Economy.Orders)
		{
			if (Order.Id == OrderId)
			{
				return &Order;
			}
		}
		return nullptr;
	}

	FEvents VisitorsAtDoor(const FEconomy& Economy, const FSetup& Setup)
	{
		FEvents Knocks;
		for (const FOrder& Order : Economy.Orders)
		{
			if ((Order.Status != EOrderStatus::AtDoor && Order.Status != EOrderStatus::Haggling) || Order.bBringIt // that's their own door
				|| !IsValidCustomer(Setup, Order.Customer) || static_cast<size_t>(Order.Customer) >= Economy.Customers.size())
			{
				continue;
			}
			FEvent Knock = EventFor(Economy, Setup, Order, EEventType::VisitorArrived, ELine::DoorHello);
			// A knock comes at the minute of the visit, so that stands in for one that was never saved.
			Knock.Minute = Order.KnockMinute > 0 ? Order.KnockMinute : Order.VisitMinute;
			Knock.bFirstVisit = Economy.Customers[static_cast<size_t>(Order.Customer)].Visits <= 1; // the knock itself was counted
			Regulars::RecallKnock(Economy, Setup, Knock);
			Knocks.push_back(Knock);
		}
		// The orders are in the order they were made. Two in the same minute knocked in that order too.
		std::stable_sort(Knocks.begin(), Knocks.end(), [](const FEvent& A, const FEvent& B) { return A.Minute < B.Minute; });
		return Knocks;
	}

	int FirstDueDayAfter(const FBill& Bill, int Today)
	{
		const int Interval = std::max(1, Bill.IntervalDays);
		return Bill.FirstDueDay > Today ? Bill.FirstDueDay : Bill.FirstDueDay + ((Today - Bill.FirstDueDay) / Interval + 1) * Interval;
	}

	int DaysUntilDue(const FEconomy& Economy, int Bill)
	{
		if (Bill < 0 || Bill >= static_cast<int>(Economy.Bills.size()))
		{
			return -1;
		}
		return Economy.Bills[static_cast<size_t>(Bill)].NextDueDay - DayOf(Economy.Minute);
	}

	int DayOf(FMinute Minute)
	{
		return static_cast<int>(std::max<FMinute>(0, Minute) / MinutesPerDay) + 1;
	}

	int HourOf(FMinute Minute)
	{
		return static_cast<int>((std::max<FMinute>(0, Minute) % MinutesPerDay) / MinutesPerHour);
	}

	FMinute StartOfDay(int Day)
	{
		return static_cast<FMinute>(std::max(1, Day) - 1) * MinutesPerDay;
	}

	EWeekday WeekdayOf(const FRules& Rules, int Day)
	{
		const int Index = (static_cast<int>(Rules.StartDayOfWeek) + std::max(1, Day) - 1) % DaysPerWeek;
		return static_cast<EWeekday>(Index);
	}
}
