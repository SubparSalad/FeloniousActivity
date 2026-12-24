// Plays eight shops behind their fronts (Fronts/FrontModel.h) for Tools/speed/SimSpeed.cpp,
// which includes this file inside namespace SimSpeed, after HourAt. It needs FrontData.h
// included first.

#pragma once

// ----- shops: eight laundromats run as shops, busy day and night

// One player's fronts, played the way the shop model sees them: customers by the hour, machines,
// the mop, the soap, the Sunday page and Mr. Ledbetter's questions.
//
// Only the laundromat has shop rules yet (DT_FrontRules), so all of them are laundromats. Nobody
// sells you a second one on terms, so one is bought that way and the rest outright, each with a
// shop copied from the first, as the save tests do (PlayFronts in Tests/SavePlays.h). Each shop
// has all the tables let it have: every machine, every upgrade of this release, open day and
// night, the town's talk at its best and the busiest kind of week.
struct FShopFronts : FPart
{
	const SimTest::FFrontDataLoad Tables; // Data/Fronts, as the tests load it
	const LaunderingSim::FSetup& Setup;
	LaunderingSim::FMoney Money;
	FrontSim::FFronts Fronts;
	LaunderingSim::FSignals Signals;
	LaunderingSim::FEvents MoneyEvents;
	FrontSim::FEvents Events;
	int BusiestNews = -1;
	double Served = 0.0;   // customers, which count only once the shops have done everything below
	unsigned Happened = 0; // a bit for each kind of thing they have said happened
	bool bAnswered = false;
	bool bMopped = false;
	bool bWrote = false;
	bool bFullSize = false;

	FShopFronts(const FWorld& World, int Size)
		: Tables(SimTest::LoadFrontData(DataFolder(), "Stage3", World.Money)), Setup(World.Money.Setup),
		  Money(LaunderingSim::NewMoney(Setup, FirstMorning)), Fronts(FrontSim::NewFronts(Tables.Data, 29, FirstMorning))
	{
		using namespace FrontSim;
		Money.Bank = Usd(100000.0 * Size);
		const FrontSim::FWorld Here = ShopWorld();
		const int Type = World.Money.FrontType("Laundromat");
		int Front = -1;
		if (Buy(Fronts, Here, Type, Front) != EResult::Done)
		{
			return; // nobody is served, so the check says this part has stopped working
		}
		for (int Number = 1; Number < Size; ++Number)
		{
			if (LaunderingSim::BuyFront(Money, Setup, Type, Front) != LaunderingSim::EResult::Done)
			{
				return;
			}
			FShop Another = Fronts.Shops.front();
			Another.Front = Front;
			Fronts.Shops.push_back(Another);
		}
		for (const FShop& Shop : Fronts.Shops)
		{
			const int Machines = Money.Fronts[static_cast<size_t>(Shop.Front)].Machines;
			LaunderingSim::BuyMachines(Money, Setup, Shop.Front, Setup.FrontTypes[static_cast<size_t>(Type)].MaxMachines - Machines);
			for (int Upgrade = 0; Upgrade < static_cast<int>(Tables.Data.Upgrades.size()); ++Upgrade)
			{
				BuyUpgrade(Fronts, Here, Shop.Front, Upgrade); // one from a later release says no
			}
			LaunderingSim::SetOpenHours(Money, Setup, Shop.Front, LaunderingSim::HoursPerWeek); // at once: the week just opened
		}
		bFullSize = AtFullSize(static_cast<size_t>(Size), Setup.FrontTypes[static_cast<size_t>(Type)].MaxMachines);
		for (size_t Row = 0; Row < Tables.Data.News.size(); ++Row)
		{
			const FNewsRow& News = Tables.Data.News[Row];
			if (News.bActive && (BusiestNews < 0 || News.VisitsPercent > Tables.Data.News[static_cast<size_t>(BusiestNews)].VisitsPercent))
			{
				BusiestNews = static_cast<int>(Row);
			}
		}
	}

	// Every shop, with every machine, every hour and every upgrade of this release. Anything short
	// of that would be a quieter part that still passes.
	bool AtFullSize(size_t Count, int Machines) const
	{
		if (Fronts.Shops.size() != Count)
		{
			return false;
		}
		for (const FrontSim::FShop& Shop : Fronts.Shops)
		{
			const LaunderingSim::FFront& Books = Money.Fronts[static_cast<size_t>(Shop.Front)];
			if (Books.Machines != Machines || Books.OpenHoursPerWeek != LaunderingSim::HoursPerWeek)
			{
				return false;
			}
			for (size_t Upgrade = 0; Upgrade < Tables.Data.Upgrades.size(); ++Upgrade)
			{
				if (Tables.Data.Upgrades[Upgrade].bActive && ((Shop.Upgrades >> Upgrade) & 1u) == 0)
				{
					return false;
				}
			}
		}
		return true;
	}

	FrontSim::FWorld ShopWorld() { return FrontSim::FWorld{ Tables.Data, Money, Setup }; }

	// How the town talks and what the week brings, both as busy as they get.
	void GetReady(FMinute)
	{
		for (FrontSim::FShop& Shop : Fronts.Shops)
		{
			Shop.WordPercent = 100.f;
			Shop.News = BusiestNews;
		}
	}

	void PlayHour(FMinute Now)
	{
		using namespace FrontSim;
		const FrontSim::FWorld Here = ShopWorld();
		Signals.clear();
		MoneyEvents.clear();
		Events.clear();
		AdvanceTo(Fronts, Here, Now, Signals, MoneyEvents, Events);
		for (const LaunderingSim::FEvent& Event : MoneyEvents)
		{
			if (Event.Type == LaunderingSim::EEventType::BooksClosed) // everyone who paid in the week
			{
				const LaunderingSim::FFront& Books = Money.Fronts[static_cast<size_t>(Event.Front)];
				Served += static_cast<double>(Books.LastWeek.RealSales / Tables.Data.Kinds[static_cast<size_t>(Books.Type)].SpendPerVisit);
			}
		}
		for (FShop& Shop : Fronts.Shops)
		{
			LookAfter(Here, Shop, Now);
		}
		Did = bFullSize && AllStillGoing() ? Served : 0.0;
	}

	// Customers alone would not notice a page, a truck, a repair, a chore, a find or a visit that
	// stopped: none of them moves the count by half. So Did is nothing until each has happened.
	bool AllStillGoing()
	{
		using namespace FrontSim;
		constexpr auto Bit = [](EEvent Type) { return 1u << static_cast<int>(Type); };
		constexpr unsigned All = Bit(EEvent::PageClosed) | Bit(EEvent::SoapCame) | Bit(EEvent::MachineBroke) | Bit(EEvent::MachineFixed)
			| Bit(EEvent::FindReturned) | Bit(EEvent::VisitAnswered);
		for (const FEvent& Event : Events)
		{
			// An empty truck doesn't count, and neither does the attendant's own repair.
			const bool bCounts = (Event.Type != EEvent::SoapCame || Event.Count > 0) && (Event.Type != EEvent::MachineFixed || Event.bByYou);
			Happened |= bCounts ? Bit(Event.Type) : 0u;
		}
		return bAnswered && bMopped && bWrote && (Happened & All) == All;
	}

	// Somebody is in every shop: what there is to do gets done, and every question is answered.
	void LookAfter(const FrontSim::FWorld& Here, const FrontSim::FShop& Shop, FMinute Now)
	{
		using namespace FrontSim;
		const int Front = Shop.Front;
		int Found = -1;
		RoomOf(Fronts, Here, Front); // what everyone in the shop sees
		int Replies = 0;
		for (int Question = QuestionNow(Fronts, Front); Question >= 0; Question = QuestionNow(Fronts, Front))
		{
			const FQuestionRow& Row = Tables.Data.Questions[static_cast<size_t>(Question)];
			const bool bStory = !Holds(Fronts, Here, Front, Row.TrueHelpsWhen) && Holds(Fronts, Here, Front, Row.StoryHoldsWhen);
			EAnswered Answered;
			if (Answer(Fronts, Here, Front, bStory ? EReply::Story : EReply::Truth, Answered, Signals, Events) != EResult::Done)
			{
				break;
			}
			bAnswered = true;
			if (++Replies > 3) // he never asks you more than three things (ValidateData)
			{
				std::fprintf(stderr, "Mr. Ledbetter's question doesn't go away when it's answered.\n");
				std::exit(1);
			}
		}
		for (int Regular = 0; Regular < static_cast<int>(Tables.Data.Regulars.size()); ++Regular)
		{
			if (IsIn(Fronts, Here, Front, Regular))
			{
				Fold(Fronts, Here, Front, Regular, true, Found);
			}
		}
		if (HourAt(Now) == 18)
		{
			EWords Words;
			FCents Cost = 0;
			SayHello(Fronts, Here, Front, Words);
			bMopped |= Mop(Fronts, Here, Front) == EResult::Done;
			ClearLint(Fronts, Here, Front, true, Found);
			if (!Shop.Broken.empty())
			{
				FixMachine(Fronts, Here, Front, Shop.Broken.back().Machine, true, Cost, Found, Events);
			}
			FillTable(Fronts, Here, Front);
		}
		for (int Find = 0; Find < static_cast<int>(Tables.Data.Finds.size()); ++Find)
		{
			FCents Cash = 0;
			if ((Shop.FindsHeld >> Find & 1u) != 0 && ReturnFind(Fronts, Here, Front, Find, Events) == EResult::NothingToDo)
			{
				KeepFind(Fronts, Here, Front, Find, Cash); // nobody to give it back to
			}
		}
		if (LaunderingSim::DayOf(Now) == LaunderingSim::DayOf(Money.NextBooksMinute))
		{
			const FPage Page = PageOf(Fronts, Here, Front, true); // the page on the screen, line and all
			if (Page.bCanWrite)
			{
				// Every other shop has put cash through the till past anything the week could hide,
				// so letters come, and visits.
				if (Front % 2 == 1)
				{
					LaunderingSim::PutCashThroughTill(Money, Setup, Front, Usd(5000.0));
				}
				bWrote |= WritePage(Fronts, Here, Front, std::min(Page.Line, Page.SoapFor), Page.MostBoxes) == EResult::Done;
			}
		}
	}
};
