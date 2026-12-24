// Plays the whole game, months at a time, for several kinds of simulated
// player, and prints what happened as JSON for Tools/long-game.sh.
//
// Real code: plants, drying and curing, grades, selling and regulars, heat,
// the case file, washing money, crew, deliveries and stops, skills, places
// around town, and what getting caught takes. Stand-ins, where only a design
// exists: off-map buyers, strangers shopping around, rival crews, the week on
// bail and the sentence. Tools/balance/long-game.csv lists every one.
//
// It reads the tables under SIM_REPO_ROOT and never writes to them.
//
// Usage (the script does this for you):
//   SIM_REPO_ROOT=/path/to/repo ./long-game <games> [Name=value | player:Column=value | only=player]...

#include "LongGameWorld.h"

#include <algorithm>
#include <cstdio>

namespace LongGame
{
	constexpr int MinutesPerHour = 60;
	constexpr int MinutesPerDay = 24 * MinutesPerHour;
	constexpr int Player = 0;
	const CaseSim::FLink Suspect{ CaseSim::ELinkKind::Person, 1 };
	constexpr std::uint32_t StreetPost = 90;

	CaseSim::FLink PlaceLink(int Place) { return { CaseSim::ELinkKind::Place, static_cast<std::uint32_t>(10 + Place) }; }
	FMinute At(int Day, int Hour) { return static_cast<FMinute>(Day - 1) * MinutesPerDay + Hour * MinutesPerHour; }

	enum EPlaceIndex { Home, House, GrowHouse, Warehouse, PlaceCount };

	// Where the money comes from and goes. Every cent of cash passes through here.
	enum EFlow
	{
		InStreet, InOffMap, InDayWork,
		OutRent, OutPower, OutGear, OutSeeds, OutProduct, OutPlaces, OutCar, OutTickets, OutWages, OutCrewBail,
		OutLaw, OutTax, OutTurf, OutBank, OutTill, OutSeized, OutRobbed,
		FlowCount
	};
	const char* const FlowNames[FlowCount] = {
		"street", "off_map", "day_work",
		"rent", "power", "gear", "seeds", "contact_product", "places", "car", "tickets", "wages", "crew_bail",
		"law", "rival_tax", "block_upkeep", "to_bank", "to_till", "seized", "robbed",
	};

	enum ERung { Closet, Corner, Delivery, Supplier, Operator, Boss, WayOut, RungCount };

	struct FLot
	{
		enum EStage { Growing, Drying, Curing } Stage = Growing;
		int Count = 0;            // identical plants: one is simulated for all of them
		int LightHours = 18;
		int CureHours = 0;
		const PlantSim::FStrain* Strain = nullptr;
		PlantSim::FPlant Plant;
		PlantSim::FBatch Batch;
	};

	struct FSite
	{
		bool bOpen = false;
		int Room = 0;             // plants it has room for
		int Slots = 0;            // plants it has gear for
		int Filters = 0;
		std::vector<FLot> Lots;
		HeatSim::FHeat Heat;
		float HeatSeen[HeatSim::EventCount] = {};
		double WeekKWh = 0.0;
	};

	struct FRival
	{
		double Grudge = 0.0;
		double Allowed = 0.0;     // percent of its blocks it puts up with
		int Step = 0;
		int DaysOnStep = 0;
		int WarUntil = 0;
		int LastMoveDay = -99;
		std::vector<int> LastDone;
		double WeekSales = 0.0;   // yours, on its blocks, for its tax
	};

	struct FWeekLog
	{
		int Day = 0;
		FCents Cash = 0;
		FCents Bank = 0;
		double Street = 0.0;
		double OffMap = 0.0;
		int Customers = 0;
		int Slots = 0;
		int Crew = 0;
		double Heat = 0.0;
		double Case = 0.0;
		double Washed = 0.0;
		double Costs = 0.0;
	};

	struct FResult
	{
		int RungDay[RungCount];
		int FirstThousandDay = -1;
		int FirstCropDay = -1;
		int FrontDay = -1;
		int SecondFrontDay = -1;
		int SellerDoneDay = -1;     // the front's seller has been paid off
		int CarDay = -1;
		int CaseOpenedDay = -1;
		int FirstSearchDay = -1;
		int FirstArrestDay = -1;
		int FirstHireDay = -1;
		int Searches = 0;
		int Arrests = 0;
		int RoadArrests = 0;
		int DaysInside = 0;
		int Convictions = 0;
		int WorkersArrested = 0;
		int WorkersLeft = 0;
		int RivalMoves = 0;
		int Stops = 0;
		int Inspections = 0;
		int Knocks = 0;
		int Whispers = 0;
		int FalseWhispers = 0;
		int DemoRaids = 0;          // times heat reached the demo's own raid ending
		int LateRentDays = 0;
		int EvictedDay = -1;
		int PlacesLost = 0;         // past the first home
		int MortgageDay = -1;       // a bank would lend on the house, and the down payment is there
		int StashHouseDay = -1;     // the stash house could be bought, clean or for cash
		int DaysHeld[RungCount] = {};
		double Flow[FlowCount] = {};
		double Washed = 0.0;        // clean money that reached the bank from fronts
		double Deposited = 0.0;
		double GramsGrown = 0.0;
		double GramsWasted = 0.0;   // seized, robbed or lost by crew
		double Orders = 0.0;
		double Declined = 0.0;
		double DeclinedStock = 0.0;
		double DeclinedHands = 0.0;
		double Missed = 0.0;
		double WorkMinutes = 0.0;
		double UsedMinutes = 0.0;   // of those, how many the player's own hands were busy
		double DaysFree = 0.0;
		int Skill[SkillSim::SkillCount] = {};
		FCents BooksGap = 0;        // must be 0: every cent accounted for
		double Evidence[CaseSim::EvidenceCount] = {}; // what the case file held at each arrest
		std::vector<FWeekLog> Weeks;
	};

	class FGame
	{
	public:
		FGame(const FWorld& InWorld, const FStyle& InStyle, std::uint64_t Seed)
			: World(InWorld), Style(InStyle), Setup(InWorld.Selling.Setup), Dice{ Seed * 0x9E3779B97F4A7C15ull }
		{
			std::fill(std::begin(Result.RungDay), std::end(Result.RungDay), -1);
			Result.RungDay[Closet] = 1;
			const FMinute Start = At(1, Setup.Rules.WakeUpHour);
			EconomySim::FEvents Events;
			Economy = EconomySim::NewEconomy(Setup, Start, Dice.Next(), Events);
			StartCash = Economy.Cash;
			Money = LaunderingSim::NewMoney(World.Money.Setup, Start);
			Crew = CrewSim::NewCrew(World.Crew.Data, Dice.Next(), Start);
			Road = RoadSim::NewRoad(World.Road.Data, Dice.Next(), Start);
			Property = PropertySim::NewProperty(World.Property.Data, Start);
			Case = CaseSim::NewCase(World.Police.Data, Dice.Next(), Suspect, PlaceLink(Home), Start);
			for (FSite& Site : Sites)
			{
				Site.Heat = HeatSim::NewHeat(World.Heat.Data, Dice.Next());
			}
			Sites[Home].bOpen = true;
			Sites[Home].Room = RoomAt(Home);
			Sites[Home].Slots = 1;
			Rivals.resize(World.Rivals.size());
			FLot First; // the seed on the table on day one
			First.Count = 1;
			First.Strain = &World.Plants.Strain("ShortNotice");
			First.Plant = PlantSim::NewPlant(*World.PlantRules);
			Sites[Home].Lots.push_back(First);
			for (FRival& Rival : Rivals)
			{
				Rival.Allowed = World.Tolerated;
				Rival.LastDone.assign(World.Moves.size(), -999);
			}
			BlockSales.assign(World.Blocks.size(), 0.0);
			BlockKnownSince.assign(World.Blocks.size(), 0);
			BlockKnownSince[0] = 1;
			Fresh[static_cast<int>(PlantSim::EGrade::Good)] = World.FrontedGrams;
			Debt = World.FrontedDebt;
			Ounce = World.OuncePrice;
			HandleEconomy(Events);
		}

		FResult Play()
		{
			const int Days = static_cast<int>(World.Get("Days"));
			FMinute Now = Economy.Minute;
			while (Now < At(Days + 1, 0))
			{
				Hour = HeatSim::HourOfDay(Now);
				Day = HeatSim::DayOf(Now);
				PlayHour(Now);
				Now += MinutesPerHour;
			}
			Finish();
			return Result;
		}

	private:
		const FWorld& World;
		const FStyle& Style;
		const EconomySim::FSetup& Setup;
		FDice Dice;
		FResult Result;
		int Day = 1;
		int Hour = 7;

		EconomySim::FEconomy Economy;
		LaunderingSim::FMoney Money;
		CrewSim::FCrew Crew;
		RoadSim::FRoad Road;
		CaseSim::FCase Case;
		PropertySim::FProperty Property;
		SkillSim::FSkills Skills;
		SkillSim::FPractices Practices;
		FSite Sites[PlaceCount];
		std::vector<FRival> Rivals;

		double Fresh[EconomySim::GradeCount] = {}; // grams ready to sell, by grade
		double Promised = 0.0;                     // grams for orders taken today
		std::vector<int> DoorOrders;
		std::vector<int> RunOrders;
		std::vector<int> CrewOrders;
		std::vector<double> BlockSales;            // a fading two weeks of sales, by block
		std::vector<int> BlockKnownSince;
		std::vector<bool> Bought;
		FCents StartCash = 0;
		FCents Earned = 0;                         // all sales so far
		FCents Debt = 0;                           // the fronted ounce
		FCents Ounce = 0;
		double Minutes = 0.0;                      // left to work today
		double MinutesToday = 0.0;                 // and what today started with
		int Car = 0;
		double TrimmedByCrew = 0.0;                // grams of trimming crew can still do today
		double TendedByCrew = 0.0;                 // plants crew looked after today
		double RunnersCan = 0.0;
		double WeekStreet = 0.0;
		double WeekOffMap = 0.0;
		double WeekCosts = 0.0;
		double WeekWashed = 0.0;
		double WeekPeakHeat = 0.0;
		double WeekPeakCase = 0.0;
		double LastWeekSales = 0.0;
		double RecentStreet = 0.0;                 // a fading week of street sales
		double NoHands = 0.0;                      // orders turned away for want of somebody to bring them, fading by half a week
		double NoStock = 0.0;                      // and for want of anything to sell
		bool bLearned = false;                     // an arrest teaches everyone but the careless
		int NextHireDay = 0;                       // nobody answers before then
		std::vector<double> FrontBusy;
		FCents SellerOwed = 0;                     // what's left to pay for a front bought on terms
		FCents SellerPaid = 0;
		int InsideUntil = 0;
		int WorkWeek = 0; // the week the shifts below were in
		int WorkShifts = 0;
		int CourtDay = 0;
		FCents BondOwed = 0;
		bool bLawyer = false;
		int LastTroubleDay = -999;
		int StoryUntil = 0;                        // a rival's story about you is going round
		int QuietUntil = 0;                        // neighbors are talking: fewer callers
		int LowUntil = 0;                          // police are asking about you: nothing on foot either
		double TurnedAway = 0.0;                   // dollars of orders a week there was product for and nobody to bring
		double TurnedToday = 0.0;                  // grams of them today
		double RunnerSales = 0.0;                  // dollars a week the runners bring in
		double DayFull = 0.0;                      // how full your days have been lately, 0 to 1
		int LastHireDay = 0;
		std::vector<double> Texted;                // by bag size, texts in the last week or so
		bool bConnect = false;

		// ----- money

		void Earn(EFlow Flow, FCents Amount)
		{
			Economy.Cash += Amount;
			Count(Flow, Amount);
		}

		// Money the selling code already put in the jar, or took out of it.
		void Count(EFlow Flow, FCents Amount)
		{
			Result.Flow[Flow] += static_cast<double>(Amount) / 100.0;
			if (Flow > InDayWork && Flow != OutBank && Flow != OutTill)
			{
				WeekCosts += static_cast<double>(Amount) / 100.0;
			}
		}

		bool Spend(EFlow Flow, FCents Amount, FCents Keep = 0)
		{
			if (Amount <= 0 || Economy.Cash - Keep < Amount)
			{
				return Amount <= 0;
			}
			Economy.Cash -= Amount;
			Count(Flow, Amount);
			return true;
		}

		// The rent and the debt stay in the jar whatever else tempts.
		FCents Reserve() const
		{
			FCents Due = DaysToRent() < 4 ? World.Places[Home].RentPerWeek + Debt + Usd(40.0) : Usd(60.0);
			for (int Place = House; Place < PlaceCount; ++Place)
			{
				Due += BillAt(Place);
			}
			return Due + CrewSim::WeeklyWages(Crew);
		}

		FCents StashHolds() const
		{
			double Holds = 0.0;
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				if (Sites[Place].bOpen)
				{
					const std::string Name = "StashCash" + std::to_string(std::clamp(World.Places[static_cast<size_t>(Place)].StashLevel, 1, 3));
					Holds = std::max(Holds, World.Get(Name.c_str()));
				}
			}
			return Usd(Holds);
		}

		// ----- people

		bool IsRegular(int Customer) const
		{
			const size_t Index = static_cast<size_t>(Customer);
			return Economy.Regulars[Index].bIntroduced && Economy.Regulars[Index].bHasBought
				&& Economy.Regulars[Index].Trust >= static_cast<double>(Setup.Trust.Rules.StopsOrderingBelowTrust);
		}

		int Customers() const
		{
			int Number = 0;
			for (int Index = 0; Index < static_cast<int>(Economy.Regulars.size()); ++Index)
			{
				Number += IsRegular(Index) ? 1 : 0;
			}
			return Number;
		}

		void Forget(int Customer) { Economy.Regulars[static_cast<size_t>(Customer)].bIntroduced = false; }

		bool Inside() const { return Day < InsideUntil; }

		// ----- one hour

		void PlayHour(FMinute Now)
		{
			if (Hour == 0)
			{
				NewDay();
			}
			LaunderingSim::FSignals MoneySignals;
			LaunderingSim::FEvents MoneyEvents;
			LaunderingSim::AdvanceTo(Money, World.Money.Setup, Now, MoneySignals, MoneyEvents);
			TellMoney(MoneySignals);
			for (const LaunderingSim::FEvent& Event : MoneyEvents)
			{
				if (Event.Type == LaunderingSim::EEventType::BooksClosed)
				{
					// What the bank counts is the pay less the soap the owner bought, not the whole payout.
					PropertySim::RecordPay(Property, World.Property.Data, LaunderingSim::CleanPay(Money.Fronts[static_cast<size_t>(Event.Front)].LastWeek));
					Result.Washed += static_cast<double>(Event.Amount) / 100.0;
					WeekWashed += static_cast<double>(Event.Amount) / 100.0;
				}
			}
			if (Hour == 18)
			{
				SplitOrders();
			}
			AdvanceCrew(Now);
			if (Hour == 18 && !Inside())
			{
				Deliver();
			}
			if (Inside() && !Economy.Bills.empty())
			{
				// The design's rule for coming home: one week's rent, with three days before it is late.
				Economy.Bills[0].NextDueDay = InsideUntil + World.GraceAfterRelease;
				Economy.Bills[0].DaysLate = 0;
			}
			EconomySim::FEvents Events;
			EconomySim::AdvanceTo(Economy, Setup, Now, Events);
			HandleEconomy(Events);
			if (!Inside())
			{
				if (Hour == 8)
				{
					Morning();
				}
				if (Hour == 8 || Hour == 20)
				{
					Tend();
				}
			}
			AdvancePlaces();
			AdvancePolice();
		}

		void NewDay()
		{
			Result.UsedMinutes += MinutesToday - std::max(0.0, Minutes); // yesterday's
			DayFull += ((MinutesToday > 0.0 ? 1.0 - std::max(0.0, Minutes) / MinutesToday : 0.0) - DayFull) / 7.0;
			Minutes = 60.0 * Style.Get("WorkHours") * (CourtDay > 0 ? World.Get("BailWeekWork") : 1.0);
			MinutesToday = Minutes;
			if (!Inside())
			{
				Result.WorkMinutes += Minutes;
				Result.DaysFree += 1.0;
			}
			DoorOrders.clear();
			RunOrders.clear();
			CrewOrders.clear();
			Promised = 0.0;
			SkillSim::AdvanceTo(Skills, World.Skills.Data, At(Day, 0));
			for (size_t Block = 0; Block < BlockSales.size(); ++Block)
			{
				BlockSales[Block] *= 1.0 - 1.0 / World.SalesWindowDays;
			}
			RecentStreet *= 1.0 - 1.0 / 7.0;
			TurnedAway *= 1.0 - 1.0 / 7.0;
			RunnerSales *= 1.0 - 1.0 / 7.0;
			TurnedToday = 0.0;
			for (double& Texts : Texted)
			{
				Texts *= 1.0 - 1.0 / 7.0;
			}
			PayRents();
			if (World.On("UseShopAround"))
			{
				ShopAround();
			}
			if (World.On("UseRivals"))
			{
				PlayRivals();
			}
			if (CourtDay > 0 && Day >= CourtDay)
			{
				GoToCourt();
			}
			if (Inside())
			{
				++Result.DaysInside;
			}
			if (Day % 7 == 1 && Day > 1)
			{
				EndWeek();
			}
			CheckRungs();
		}

		void PayRents()
		{
			PropertySim::FEvents Events;
			PropertySim::AdvanceTo(Property, World.Property.Data, At(Day, 0), Events);
			// The first home's rent stays in the jar: losing that one ends the game.
			const FCents Aside = std::clamp<FCents>(World.Places[Home].RentPerWeek, 0, std::max<FCents>(0, Economy.Cash));
			Economy.Cash -= Aside;
			for (int Place = House; Place < PlaceCount; ++Place)
			{
				if (BillAt(Place) > 0)
				{
					const int Row = World.Places[static_cast<size_t>(Place)].Row;
					const bool bBank = PropertySim::BillMoney(Property, Row) == PropertySim::EMoney::Clean;
					FCents Taken = 0;
					LaunderingSim::FSignals Signals;
					PropertySim::PayBill(Property, World.Property.Data, Row, bBank ? PropertySim::EFrom::Bank : PropertySim::EFrom::Jar, Purse(Signals), Taken);
					Count(OutRent, bBank ? 0 : Taken);
					TellMoney(Signals);
				}
			}
			Economy.Cash += Aside;
			HandlePlaces(Events);
			if (Day % 7 != 0)
			{
				return;
			}
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				FSite& Site = Sites[Place];
				if (!Site.bOpen)
				{
					continue;
				}
				const double Living = Place == Home ? 7.0 * World.PowerBaseline : 0.0;
				const double Used = Living + Site.WeekKWh;
				Site.WeekKWh = 0.0;
				const FCents Bill = Usd(Used * World.PowerPrice);
				if (Bill > 0)
				{
					Spend(OutPower, std::min(Bill, Economy.Cash));
				}
				if (World.On("UseHeat"))
				{
					HeatSim::RecordPowerBill(Site.Heat, World.Heat.Data, static_cast<float>(Used), static_cast<float>(7.0 * World.PowerBaseline));
				}
			}
			if (BondOwed > 0 && Spend(OutLaw, BondOwed))
			{
				BondOwed = 0;
			}
		}

		void EndWeek()
		{
			FWeekLog Log;
			Log.Day = Day - 1;
			Log.Cash = Economy.Cash;
			Log.Bank = Money.Bank;
			Log.Street = WeekStreet;
			Log.OffMap = WeekOffMap;
			Log.Customers = Customers();
			for (const FSite& Site : Sites)
			{
				Log.Slots += Site.Slots;
			}
			Log.Crew = CrewSim::CrewSize(Crew);
			Log.Heat = WeekPeakHeat;
			Log.Case = WeekPeakCase;
			Log.Washed = WeekWashed;
			Log.Costs = WeekCosts;
			Result.Weeks.push_back(Log);
			LastWeekSales = WeekStreet + WeekOffMap;
			WeekStreet = WeekOffMap = WeekCosts = WeekWashed = WeekPeakHeat = WeekPeakCase = 0.0;
			NoHands *= 0.5;
			NoStock *= 0.5;
			Ounce = World.OuncePrice; // the Plumber's price settles again

			// Each front fills up, or doesn't, a step a week.
			for (double& Busy : FrontBusy)
			{
				const double Target = Style.Get("FrontVisits") > 0.0 && !Inside() ? World.Get("FrontBusyVisits") : World.Get("FrontBusyAlone");
				Busy += World.Get("FrontBusyStep") * (Target - Busy);
			}
		}

		void CheckRungs()
		{
			const auto Reach = [this](ERung Rung)
			{
				if (Result.RungDay[Rung] < 0)
				{
					Result.RungDay[Rung] = Day;
				}
			};
			const int Regulars = Customers();
			if (Economy.Cash - Debt >= Usd(300.0))
			{
				Reach(Corner);
			}
			if (Car != 0)
			{
				Reach(Delivery);
			}
			if (!bConnect && Regulars >= World.MentorCustomers && Usd(LastWeekSales) >= World.WholesaleWeeklySales)
			{
				bConnect = true;
				Reach(Supplier);
			}
			if (Regulars >= World.CrewCustomers)
			{
				Reach(Operator); // from here a runner will work for you
			}
			if (PostedBlocks(World.HoldingShare) > 0 && Economy.Cash - Debt + Money.Bank >= World.BossSavings)
			{
				Reach(Boss);
			}
			if (Money.Bank >= World.LicensePrice)
			{
				if (Result.Convictions == 0)
				{
					Reach(WayOut);
				}
				else if (Money.Bank >= World.LicensePrice + World.RecordPrice && Day - LastTroubleDay >= World.RecordDays)
				{
					Reach(WayOut); // the lawyer clears the record first
				}
			}
			for (int Rung = 0; Rung < RungCount; ++Rung)
			{
				Result.DaysHeld[Rung] += Result.RungDay[Rung] >= 0 ? 1 : 0;
			}
			if (Result.FirstThousandDay < 0 && Earned - Usd(Result.Flow[OutProduct]) - Debt >= Usd(1000.0))
			{
				Result.FirstThousandDay = Day;
			}
		}

		// ----- growing

		void Plant(FSite& Site)
		{
			int Growing = 0;
			for (const FLot& Lot : Site.Lots)
			{
				Growing += Lot.Stage == FLot::Growing ? Lot.Count : 0;
			}
			int Free = Site.Slots - Growing;
			const int LotSize = std::max(1, Site.Slots / 8);
			const FCents Each = World.SeedPrice + World.SoilPrice;
			while (Free > 0)
			{
				const int Size = std::min({ Free, LotSize, static_cast<int>(std::max<FCents>(0, Economy.Cash - Debt - RentSoon()) / Each) });
				if (Size <= 0 || !Spend(OutSeeds, Each * Size))
				{
					return;
				}
				FLot Lot;
				Lot.Count = Size;
				Lot.Strain = &World.Plants.Strain("RentParty");
				Lot.Plant = PlantSim::NewPlant(*World.PlantRules);
				Site.Lots.push_back(Lot);
				Free -= Size;
			}
		}

		void Tend()
		{
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				FSite& Site = Sites[Place];
				if (!Site.bOpen)
				{
					continue;
				}
				if (Place != Home && !Site.Lots.empty() && Hour == 8)
				{
					Minutes -= World.Get("SiteMinutes");
				}
				for (FLot& Lot : Site.Lots)
				{
					if (Lot.Stage != FLot::Growing)
					{
						continue;
					}
					// Twice a day, half the day's care each time. Growers do theirs first.
					double Needs = 0.5 * Lot.Count;
					const double ByCrew = std::min(Needs, TendedByCrew);
					TendedByCrew -= ByCrew;
					Needs -= ByCrew;
					const double Cost = Needs * World.Get("PlantMinutes");
					if (Cost > Minutes)
					{
						continue; // no time for these today
					}
					Minutes -= Cost;
					const float Below = static_cast<float>(Style.Get("WaterBelow")) + 0.1f;
					if (Lot.Plant.Water < Below)
					{
						PlantSim::Water(Lot.Plant, *World.PlantRules, 0.8f);
					}
					if (Lot.Plant.Stage != PlantSim::EStage::Seed && Lot.Plant.Feed < Below)
					{
						PlantSim::Feed(Lot.Plant, 0.3f);
					}
				}
				Cut(Site);
				Plant(Site);
			}
		}

		void Cut(FSite& Site)
		{
			std::vector<FLot> Dried;
			for (FLot& Lot : Site.Lots)
			{
				if (Lot.Stage != FLot::Growing || Lot.Plant.Stage < PlantSim::EStage::Ripe)
				{
					continue;
				}
				if (Lot.Plant.Stage == PlantSim::EStage::Dead)
				{
					Lot.Count = 0;
					continue;
				}
				// Post-harvest practice makes a steadier hand: a stand-in for the bench's own score.
				const int Level = SkillSim::LevelOf(Skills, World.Skills.Data, SkillSim::ESkill::PostHarvest);
				const float Trim = std::min(0.95f, 0.6f + 0.04f * static_cast<float>(Level));
				FLot Batch = Lot;
				if (!PlantSim::Harvest(Lot.Plant, *Lot.Strain, *World.PlantRules, Trim, Batch.Batch))
				{
					continue;
				}
				const double PerPlant = std::max(1.0, static_cast<double>(Batch.Batch.DryGrams));
				const int ByCrew = std::min(Lot.Count, static_cast<int>(TrimmedByCrew / PerPlant));
				const int ByHand = std::min(Lot.Count - ByCrew, static_cast<int>(std::max(0.0, Minutes) / World.TrimMinutes));
				TrimmedByCrew -= ByCrew * PerPlant;
				Minutes -= ByHand * World.TrimMinutes;
				Batch.Count = ByCrew + ByHand;
				if (Batch.Count <= 0)
				{
					continue;
				}
				for (int Index = 0; Index < std::min(ByHand, 5); ++Index)
				{
					SkillSim::PracticeRecipe(Skills, World.Skills.Data, "Trim_Hand", static_cast<float>(World.TrimXp), Economy.Minute, Practices);
				}
				if (World.On("UseHeat") && !bLearned && Dice.Roll(Style.Get("TrashShare")))
				{
					HeatSim::RecordEvent(Site.Heat, World.Heat.Data, HeatSim::EHeatEvent::GrowWasteInTrash); // leaves in the building's bin
				}
				Batch.Stage = FLot::Drying;
				Lot.Count -= Batch.Count;
				Dried.push_back(Batch);
			}
			Site.Lots.insert(Site.Lots.end(), Dried.begin(), Dried.end());
			Site.Lots.erase(std::remove_if(Site.Lots.begin(), Site.Lots.end(), [](const FLot& Lot) { return Lot.Count <= 0; }), Site.Lots.end());
		}

		// Every address for an hour: its plants, its batches, its smell and its heat.
		void AdvancePlaces()
		{
			for (int Place = 0; Place < PlaceCount; ++Place)
			{
				FSite& Site = Sites[Place];
				if (!Site.bOpen)
				{
					continue;
				}
				double Smell = 0.0;
				double Watts = Site.Filters * World.FilterWatts;
				// At home the first plant growing stands in the middle, under a lamp of its own. Every
				// other plant, at home or anywhere else, shares a tent's big lamp with the rest of its tent.
				bool bOwnLampFree = Place == Home;
				for (FLot& Lot : Site.Lots)
				{
					switch (Lot.Stage)
					{
					case FLot::Growing:
					{
						if (Lot.Plant.Stage == PlantSim::EStage::Vegetative && Lot.Plant.StageHours >= Lot.Strain->VegDays * 24.f)
						{
							Lot.LightHours = 12;
						}
						const bool bOwnLamp = bOwnLampFree && Lot.Count == 1; // home lots are one plant each
						bOwnLampFree = bOwnLampFree && !bOwnLamp;
						const bool bBigLamp = Site.Slots > 1 || bHomeLamp;
						const bool bOn = Hour < Lot.LightHours;
						const PlantSim::FLight& Alone = bBigLamp ? World.BigAlone : World.StarterAlone;
						const double OwnWatts = bBigLamp ? World.BigWatts : World.StarterWatts;
						Watts += bOn ? (bOwnLamp ? OwnWatts : Lot.Count * World.BigWatts / World.TentSlots) : 0.0;
						const PlantSim::FPlant Before = Lot.Plant;
						const std::uint32_t Happened = PlantSim::AdvanceGameHour(Lot.Plant, *Lot.Strain, *World.PlantRules,
							bOn ? (bOwnLamp ? Alone : World.BigShared) : PlantSim::FLight{});
						if (!Inside())
						{
							SkillSim::PracticePlantHour(Skills, World.Skills.Data, Before, Lot.Plant, Happened, *World.PlantRules, Economy.Minute, Practices);
						}
						Smell += Lot.Count * static_cast<double>(PlantSim::SmellOf(Lot.Plant, *Lot.Strain, *World.PlantRules));
						break;
					}
					case FLot::Drying:
						PlantSim::AdvanceBatchGameHour(Lot.Batch, *World.PlantRules, 1.f);
						Smell += Lot.Count * static_cast<double>(PlantSim::SmellOf(Lot.Batch, *World.PlantRules));
						if (Lot.Batch.DryProgress >= 1.f)
						{
							PlantSim::MoveToJar(Lot.Batch, *World.PlantRules);
							Lot.Stage = FLot::Curing;
						}
						break;
					case FLot::Curing:
						if (Lot.CureHours % 24 == 0)
						{
							PlantSim::Burp(Lot.Batch, *World.PlantRules);
						}
						PlantSim::AdvanceBatchGameHour(Lot.Batch, *World.PlantRules, 1.f);
						if (++Lot.CureHours >= 48)
						{
							const PlantSim::FQuality Quality = PlantSim::GradeBatch(Lot.Batch, *World.PlantRules);
							const double Grams = Lot.Count * static_cast<double>(Quality.WeightGrams);
							Fresh[static_cast<int>(Quality.Grade)] += Grams;
							Result.GramsGrown += Grams;
							Result.FirstCropDay = Result.FirstCropDay < 0 ? Day : Result.FirstCropDay;
							Lot.Count = 0;
						}
						break;
					}
				}
				Site.Lots.erase(std::remove_if(Site.Lots.begin(), Site.Lots.end(), [](const FLot& Lot) { return Lot.Count <= 0; }), Site.Lots.end());
				Site.WeekKWh += Watts / 1000.0;
				if (!World.On("UseHeat"))
				{
					continue;
				}
				const float Cuts[2] = { World.SpaceCut, Site.Filters > 0 ? World.FilterCut : 0.f };
				HeatSim::FHourConditions Conditions;
				Conditions.SmellInHallway = HeatSim::SmellReachingHallway(static_cast<float>(Smell), Cuts, 2)
					* static_cast<float>(World.Places[static_cast<size_t>(Place)].SmellShare);
				if (Watts > 100.0 && !bLearned)
				{
					Conditions.LightLeak = static_cast<float>(Style.Get("LightLeak"));
				}
				const HeatSim::FHourReport Report = HeatSim::AdvanceGameHour(Site.Heat, World.Heat.Data, Conditions);
				WeekPeakHeat = std::max(WeekPeakHeat, static_cast<double>(Report.Heat));
				AnswerHeat(Place, Site, Report, Conditions.SmellInHallway);
			}
		}

		void AnswerHeat(int Place, FSite& Site, const HeatSim::FHourReport& Report, float Smell)
		{
			const bool bTidy = Style.Get("QuietAtHeat") < 100.0; // puts things away when told somebody is coming
			if (Report.bInspectionNow)
			{
				++Result.Inspections;
				HeatSim::ResolveInspection(Site.Heat, World.Heat.Data, !bTidy && !Site.Lots.empty(), Smell);
			}
			if (Report.Response == HeatSim::EResponse::PoliceKnock)
			{
				++Result.Knocks;
				const HeatSim::EKnockResult Knock = HeatSim::ResolveKnock(Site.Heat, World.Heat.Data, !Inside(), !bTidy && !Site.Lots.empty());
				if (Knock == HeatSim::EKnockResult::Passed)
				{
					SkillSim::PracticeEvent(Skills, World.Skills.Data, SkillSim::GameEvent::KnockPassed, Economy.Minute, Practices);
				}
				else if (Knock == HeatSim::EKnockResult::Caught)
				{
					Search(Place, CaseSim::EBasis::PlainView);
				}
			}
			Result.DemoRaids += Report.Response == HeatSim::EResponse::WarningEnding ? 1 : 0;
			if (Report.bNewDay && Place == Home && static_cast<double>(Report.Heat) >= Style.Get("QuietAtHeat"))
			{
				QuietUntil = std::max(QuietUntil, Day + 3);
			}
		}

		// ----- the morning: what to buy, who to hire, what to pay in

		bool bHomeLamp = false;

		void Morning()
		{
			Minutes = std::max(0.0, Minutes);
			// The Plumber's money goes back on the day it is due, or once there is plenty.
			if (Debt > 0 && Economy.Cash >= (Day >= World.FrontedDue ? Debt : Debt + Ounce + World.Places[Home].RentPerWeek))
			{
				Spend(OutProduct, Debt);
				Debt = 0;
			}
			else if (Debt > 0 && Day == World.FrontedDue + 7)
			{
				LoseRegular(0); // a week late with the Plumber costs you a customer they sent
			}
			TakeOutRent();
			WorkForRent();
			if (Stock() < 14.0)
			{
				BuyOunces(); // something to sell comes first, then better gear, then more to sell
			}
			Grow();
			BuyOunces();
			if (World.On("UseCrew"))
			{
				RunCrew();
			}
			LookAtBuying();
			SellOffMap();
			if (World.On("UseFronts"))
			{
				RunFronts();
			}
			PayIn();
		}

		double Stock() const
		{
			double Grams = 0.0;
			for (const double Grade : Fresh)
			{
				Grams += Grade;
			}
			return Grams;
		}

		// The rent, in the days before it is due: nothing but the rent may touch it.
		FCents RentSoon() const { return DaysToRent() < 3 || (!Economy.Bills.empty() && Economy.Bills[0].DaysLate > 0) ? World.Places[Home].RentPerWeek : 0; }
		int DaysToRent() const { return Economy.Bills.empty() ? 7 : std::max(0, Economy.Bills[0].NextDueDay - Day); }

		// Rent due and the jar is short, after a search say, with money in the bank: the cash machine.
		void TakeOutRent()
		{
			const FCents Short = World.Places[Home].RentPerWeek + Usd(20.0) - Economy.Cash;
			if (Short > 0 && (DaysToRent() == 0 || Economy.Bills[0].DaysLate > 0))
			{
				const FCents Before = Economy.Cash;
				LaunderingSim::TakeOutCash(Money, World.Money.Setup, std::min(Short, Money.Bank), Economy.Cash);
				Count(OutBank, Before - Economy.Cash);
			}
		}

		// Short of the rent with days to go: honest work, for the whole of the day. The rules offer
		// so many shifts a week, and only to somebody who's broke.
		void WorkForRent()
		{
			const int Week = (Day - 1) / 7 + 1;
			if (Week != WorkWeek)
			{
				WorkWeek = Week;
				WorkShifts = 0;
			}
			const int ShiftsLeft = World.DayWorkPerWeek - WorkShifts;
			if (!World.On("UseDayWork") || ShiftsLeft <= 0 || Economy.Cash + Money.Bank >= World.DayWorkBelow)
			{
				return;
			}
			const FCents Rent = World.Places[Home].RentPerWeek;
			const bool bLate = !Economy.Bills.empty() && Economy.Bills[0].DaysLate > 0;
			const int DaysLeft = bLate ? 0 : DaysToRent();
			const bool bRentAtRisk = (Stock() < 28.0 || DaysLeft == 0) && Economy.Cash < Rent + Usd(20.0) - std::min<FCents>(DaysLeft, 2 * ShiftsLeft) * World.DayWorkPays / 2;
			const bool bNothingToSell = Stock() < 7.0 && Economy.Cash < Ounce + Usd(10.0) + (DaysLeft < 3 ? Rent : 0);
			if (bRentAtRisk || bNothingToSell)
			{
				++WorkShifts;
				Earn(InDayWork, World.DayWorkPays);
				Minutes *= 0.4; // the evening is still yours
			}
		}

		// The Plumber's ounces keep a new dealer going until the first crop.
		void BuyOunces()
		{
			const double Wanted = std::min(3.0 * RecentStreet / 7.0 / 10.0 + 14.0, 84.0);
			while (Customers() >= World.PlumberCustomers && Stock() < Wanted && static_cast<double>(Ounce) / 100.0 / 28.0 < 8.5
				&& Spend(OutProduct, Ounce, RentSoon() + Usd(10.0)))
			{
				Fresh[static_cast<int>(PlantSim::EGrade::Good)] += 28.0;
				Ounce = Usd(static_cast<double>(Ounce) / 100.0 * (1.0 + World.OunceRise));
			}
		}

		void AddSlots(FSite& Site, int Most)
		{
			while (Site.Slots < Most && Spend(OutGear, World.SlotPrice, Reserve()))
			{
				++Site.Slots;
				if (Style.Get("Filters") > 0.0 && Site.Slots > Site.Filters * World.Get("PlantsPerFilter") && Spend(OutGear, World.FilterPrice))
				{
					++Site.Filters;
				}
			}
		}

		// ----- places around town, by the game's own rules (Property/PropertyModel.h)

		PropertySim::FPurse Purse(LaunderingSim::FSignals& Signals) { return { Economy.Cash, Money, World.Money.Setup, Signals }; }

		int RoomAt(int Place) const { return PropertySim::Gives(Property, World.Property.Data, World.Places[static_cast<size_t>(Place)].Row).PlantSpots; }
		FCents BillAt(int Place) const { return PropertySim::BillPerWeek(Property, World.Property.Data, World.Places[static_cast<size_t>(Place)].Row); }

		// Everybody in this playthrough knows the electrician and the realtor by the time they need them.
		PropertySim::FStanding Standing() const
		{
			PropertySim::FStanding Out;
			Out.Customers = Customers();
			Out.Contacts = 0xff;
			return Out;
		}

		// Moves into a place if there is Keep left after paying for it. A dollar over ten thousand
		// in cash and the landlord has to report it.
		bool Rent(int Place, FCents Keep)
		{
			const int Row = World.Places[static_cast<size_t>(Place)].Row;
			PropertySim::FQuote Bill;
			LaunderingSim::FSignals Signals;
			if (PropertySim::Quote(Property, World.Property.Data, Standing(), Row, PropertySim::EDeal::Rent, Bill) != PropertySim::EResult::Done
				|| Economy.Cash < Bill.Now + Keep
				|| PropertySim::TakeAndPay(Property, World.Property.Data, Standing(), Row, PropertySim::EDeal::Rent, PropertySim::EFrom::Jar, Purse(Signals), Bill) != PropertySim::EResult::Done)
			{
				return false;
			}
			Count(OutPlaces, Bill.Now);
			TellMoney(Signals);
			Sites[Place].bOpen = true;
			Sites[Place].Room = RoomAt(Place);
			// The place's heat starts now, not on day 1, with the dice it was given then.
			const std::uint64_t OwnDice = Sites[Place].Heat.RandomState;
			Sites[Place].Heat = HeatSim::NewHeat(World.Heat.Data, 0, Economy.Minute);
			Sites[Place].Heat.RandomState = OwnDice;
			CaseSim::TieLink(Case, PlaceLink(Place));
			CrewSim::SetQuietWorkers(Crew, World.Crew.Data, static_cast<std::uint32_t>(10 + Place), PropertySim::Gives(Property, World.Property.Data, Row).CrewSlots);
			return true;
		}

		bool WireHouse()
		{
			const int Row = World.Places[House].Row;
			PropertySim::FQuote Bill;
			LaunderingSim::FSignals Signals;
			if (PropertySim::QuoteRoom(Property, World.Property.Data, Standing(), Row, PropertySim::ERoom::GrowRoom, false, Bill) != PropertySim::EResult::Done
				|| Economy.Cash < Bill.Now + Reserve()
				|| PropertySim::FitAndPay(Property, World.Property.Data, Standing(), Row, PropertySim::ERoom::GrowRoom, false, PropertySim::EFrom::Jar, Purse(Signals), Bill) != PropertySim::EResult::Done)
			{
				return false;
			}
			Count(OutPlaces, Bill.Now);
			TellMoney(Signals);
			Sites[House].Room = RoomAt(House);
			return true;
		}

		// What a landlord, a bank or police did to the places.
		void HandlePlaces(const PropertySim::FEvents& Events)
		{
			for (const PropertySim::FEvent& Event : Events)
			{
				for (int Place = House; Place < PlaceCount; ++Place)
				{
					if (World.Places[static_cast<size_t>(Place)].Row != Event.Row || !Sites[Place].bOpen)
					{
						continue;
					}
					FSite& Site = Sites[Place];
					Site.Room = RoomAt(Place);
					if (Event.Type == PropertySim::EEvent::PlaceLost)
					{
						Site.bOpen = false; // and everything in it
						Site.Lots.clear();
						Site.Slots = 0;
						Site.Filters = 0;
						++Result.PlacesLost;
						LaunderingSim::FSignals Signals;
						const FCents Before = Economy.Cash;
						PropertySim::TakeBack(Event.Cents, Event.Money, Purse(Signals));
						Count(InDayWork, Economy.Cash - Before);
					}
				}
			}
		}

		// When a place could first be bought. With BuyHouse on, the house is, on a mortgage.
		void LookAtBuying()
		{
			const int Row = World.Places[House].Row;
			const int Stash = World.Property.Row("Kilnside_StashHouse");
			PropertySim::FQuote Bill;
			if (Result.StashHouseDay < 0
				&& ((PropertySim::Quote(Property, World.Property.Data, Standing(), Stash, PropertySim::EDeal::Buy, Bill) == PropertySim::EResult::Done && Money.Bank >= Bill.Now)
					|| (PropertySim::Quote(Property, World.Property.Data, Standing(), Stash, PropertySim::EDeal::BuyCash, Bill) == PropertySim::EResult::Done && Economy.Cash >= Bill.Now + Reserve())))
			{
				Result.StashHouseDay = Day;
			}
			if (Result.MortgageDay < 0 && PropertySim::Quote(Property, World.Property.Data, Standing(), Row, PropertySim::EDeal::Mortgage, Bill) == PropertySim::EResult::Done
				&& Money.Bank >= Bill.Now + 4 * Bill.PerWeek)
			{
				Result.MortgageDay = Day;
				LaunderingSim::FSignals Signals;
				if (World.On("BuyHouse"))
				{
					if (PropertySim::TakeAndPay(Property, World.Property.Data, Standing(), Row, PropertySim::EDeal::Mortgage, PropertySim::EFrom::Bank, Purse(Signals), Bill) == PropertySim::EResult::Done)
					{
						Result.Flow[OutPlaces] -= static_cast<double>(Bill.Back) / 100.0; // the old deposit, back in the jar
					}
				}
			}
		}

		void Grow()
		{
			FSite& First = Sites[Home];
			if (!bHomeLamp && Spend(OutGear, World.FirstLampPrice, Reserve()))
			{
				bHomeLamp = true;
			}
			if (Style.Get("Filters") > 0.0 && First.Filters == 0)
			{
				First.Filters += Spend(OutGear, World.FilterPrice, Reserve()) ? 1 : 0;
			}
			const int Want = static_cast<int>(Style.Get("GearTo"));
			int Have = First.Slots;
			if (bHomeLamp)
			{
				AddSlots(First, std::min(First.Room, Want));
				Have = First.Slots;
			}
			if (Car == 0 && Customers() >= 8 && First.Slots >= std::min(First.Room, Want) && Economy.Cash >= World.CarPrice + Reserve())
			{
				Spend(OutCar, World.CarPrice);
				RoadSim::AddVehicle(Road, World.Road.Data, Player, World.Road.VehicleRow("Sedan_Private"), Car);
				Result.CarDay = Day;
				ShowOff(World.CarPrice);
			}
			const auto Expand = [&](int Place)
			{
				FSite& Site = Sites[Place];
				if (!Site.bOpen && Have < Want)
				{
					Rent(Place, 2 * World.SlotPrice + Reserve());
				}
				if (Site.bOpen)
				{
					AddSlots(Site, std::min(Site.Room, Want - Have));
				}
				Have += Site.Slots;
				return Site.bOpen && Site.Slots >= std::min(Site.Room, Want - Have + Site.Slots);
			};
			if (First.Slots < First.Room || Want <= First.Room)
			{
				return;
			}
			bool bFull = Expand(House);
			const bool bWired = PropertySim::HasRoom(Property, World.Places[House].Row, PropertySim::ERoom::GrowRoom);
			bFull = bFull && (bWired || (Have < Want && WireHouse()));
			// The bigger rooms are only worth it with somebody to sell weight to, or more orders than product.
			if (bFull && (bConnect || NoStock > 5.0) && Expand(GrowHouse))
			{
				Expand(Warehouse);
			}
		}

		void ShowOff(FCents Amount)
		{
			LaunderingSim::FCashPurchase Purchase;
			Purchase.Amount = Amount;
			Purchase.bVisible = true;
			LaunderingSim::FSignals Signals;
			LaunderingSim::PayCash(Money, World.Money.Setup, Purchase, Signals);
			TellMoney(Signals);
		}

		void TellMoney(const LaunderingSim::FSignals& Signals)
		{
			if (!Signals.empty())
			{
				CaseSim::RecordMoneySignals(Case, World.Police.Data, Signals.data(), static_cast<int>(Signals.size()));
			}
		}

		// Weight goes to the truck stop when there is more than the town will want this week.
		void SellOffMap()
		{
			if (!bConnect || !World.On("UseOffMap") || Style.Get("OffMap") <= 0.0 || Car == 0 || Day % 7 != 3)
			{
				return;
			}
			double Spare = Stock() - 1.2 * RecentStreet / 10.0;
			if (Spare < 112.0 || Minutes < World.Get("BulkMinutes"))
			{
				return;
			}
			Minutes -= World.Get("BulkMinutes");
			double Worth = 0.0; // at the first gram's price
			for (int Grade = 0; Grade < EconomySim::GradeCount && Spare > 0.0; ++Grade) // the worst first
			{
				const double Grams = std::min(Spare, Fresh[Grade]);
				Fresh[Grade] -= Grams;
				Spare -= Grams;
				Worth += Grams * World.Get("OffMapPricePerGram") * static_cast<double>(Setup.GradeMultiplier[Grade]);
			}
			const double Ceiling = World.Get("OffMapCeiling");
			const double Paid = Worth / (1.0 + Worth / Ceiling); // each gram fetches less than the last
			Earn(InOffMap, Usd(Paid));
			Earned += Usd(Paid);
			WeekOffMap += Paid;
		}

		// Monday morning, for a front bought on terms: the seller's share of last week, and the machines fixed since.
		void AfterTheBooks(LaunderingSim::FFront& Front, bool bFirst, const LaunderingSim::FFrontType& Row)
		{
			if (!bFirst || Style.Get("FrontVisits") <= 0.0)
			{
				return PaySeller(Front, bFirst);
			}
			const int Fixed = std::min(Row.StandardMachines - Front.Machines, static_cast<int>(World.Get("FrontFixesPerWeek")));
			if (Fixed > 0)
			{
				Front.Machines += Fixed;
				SellerOwed = std::max<FCents>(0, SellerOwed - Fixed * World.FrontOffPerMachine);
			}
			PaySeller(Front, bFirst);
		}

		void PaySeller(const LaunderingSim::FFront& Front, bool bFirst)
		{
			const FCents Clean = Front.LastWeek.PaidToOwner - Front.LastWeek.ExtraSupplies;
			if (!bFirst || SellerOwed <= 0 || Clean <= 0)
			{
				return;
			}
			const FCents Share = std::min({ SellerOwed, Money.Bank, static_cast<FCents>(static_cast<double>(Clean) * World.FrontSellerShare) });
			Money.Bank -= Share;
			SellerOwed -= Share;
			SellerPaid += Share;
			Result.SellerDoneDay = SellerOwed == 0 ? Day : -1;
		}

		void RunFronts()
		{
			const LaunderingSim::FSetup& Rules = World.Money.Setup;
			const int Type = World.Money.FrontType("Laundromat");
			if (Type < 0)
			{
				return;
			}
			const LaunderingSim::FFrontType& Row = Rules.FrontTypes[static_cast<size_t>(Type)];
			if (static_cast<double>(Money.Fronts.size()) < World.Get("MaxFronts"))
			{
				const bool bFirst = Money.Fronts.empty();
				const FCents Down = bFirst && World.On("FrontOnTerms") ? World.FrontDown : Row.Price;
				const FCents Asked = bFirst ? Down : std::max(Row.Price, World.SecondFrontPrice);
				if (Money.Bank >= Asked)
				{
					int Front = -1;
					Money.Bank += Row.Price - Asked; // the code takes the type's own price: settle the difference first
					if (LaunderingSim::BuyFront(Money, Rules, Type, Front) == LaunderingSim::EResult::Done)
					{
						if (bFirst && Down < Row.Price)
						{
							// Bought on terms, broken machines and all: the seller is paid out of each week's clean money.
							SellerOwed = Row.Price - Down;
							Money.Fronts[static_cast<size_t>(Front)].Machines = Row.StandardMachines - World.FrontBroken;
						}
						FrontBusy.push_back(World.Get("FrontBusyStart"));
						CaseSim::TieLink(Case, CaseSim::FrontLink(Front));
						(bFirst ? Result.FrontDay : Result.SecondFrontDay) = Day;
					}
				}
			}
			for (size_t Index = 0; Index < Money.Fronts.size(); ++Index)
			{
				const int Front = static_cast<int>(Index);
				if (Style.Get("FrontVisits") > 0.0)
				{
					Minutes -= World.Get("FrontMinutes") / 7.0;
				}
				if (Day % 7 == 1)
				{
					AfterTheBooks(Money.Fronts[Index], Index == 0, Row);
				}
				LaunderingSim::RecordRealSales(Money, Rules, Front, static_cast<FCents>(static_cast<double>(Row.TypicalWeeklySales) * FrontBusy[Index] / 7.0));
				if (Day % 7 != 0)
				{
					continue;
				}
				// The Sunday page: soap for customers who don't exist, then the cash.
				const double Real = static_cast<double>(Money.Fronts[Index].ThisWeek.RealSales);
				const double Extra = std::max(0.0, std::min(static_cast<double>(Row.TypicalWeeklySales) - Real, Real * static_cast<double>(Row.UncountedTradePercent) / 100.0))
					* static_cast<double>(Row.SupplyCostPercent) / 100.0;
				if (Economy.Cash <= Reserve())
				{
					continue;
				}
				if (Extra >= 1.0)
				{
					if (LaunderingSim::BuySupplies(Money, Rules, Front, static_cast<FCents>(Extra)) == LaunderingSim::EResult::Done)
					{
						Result.Washed -= Extra / 100.0; // the soap comes out of the clean money
						WeekWashed -= Extra / 100.0;
					}
				}
				const FCents Room = static_cast<FCents>(static_cast<double>(LaunderingSim::FrontLimit(Money, Rules, Front).Room) * Style.Get("TillTimes"));
				const FCents Cash = std::min(Room, SpareToWash(Economy.Cash - Reserve()));
				if (Cash > 0 && LaunderingSim::PutCashThroughTill(Money, Rules, Front, Cash) == LaunderingSim::EResult::Done)
				{
					Spend(OutTill, Cash);
				}
			}
		}

		// Somebody still saving for the car or a bigger room keeps most of the week's money for that.
		FCents SpareToWash(FCents Spare) const
		{
			int Plants = 0;
			for (const FSite& Site : Sites)
			{
				Plants += Site.Slots;
			}
			const bool bSaving = Car == 0 || Plants < static_cast<int>(Style.Get("GearTo"));
			return bSaving ? std::min(Spare, Usd(RecentStreet * World.Get("WashWhileSaving"))) : Spare;
		}

		// Cash the Cover meter can explain goes to the bank on Mondays.
		void PayIn()
		{
			if (Day % 7 != 1)
			{
				return;
			}
			const LaunderingSim::FCoverMeter Meter = LaunderingSim::CoverMeter(Money, World.Money.Setup);
			const FCents Room = static_cast<FCents>(static_cast<double>(Meter.Explained) * Style.Get("CoverTimes")) - Meter.Visible;
			const FCents Amount = std::min({ Room, SpareToWash(Economy.Cash - Reserve() - Usd(300.0)), World.Money.Setup.Laws.CashDepositReportLimit });
			if (Amount <= Usd(20.0))
			{
				return;
			}
			LaunderingSim::FSignals Signals;
			if (LaunderingSim::DepositCash(Money, World.Money.Setup, Amount, Signals) == LaunderingSim::EResult::Done)
			{
				Spend(OutBank, Amount);
				Result.Deposited += static_cast<double>(Amount) / 100.0;
			}
			TellMoney(Signals);
		}

		// ----- crew

		int Working(CrewSim::ERole Role) const
		{
			int Number = 0;
			for (const CrewSim::FWorker& Worker : Crew.Workers)
			{
				Number += Worker.Status == CrewSim::EStatus::Working && Worker.Role == Role ? 1 : 0;
			}
			return Number;
		}

		void Hire(const char* Name, std::uint32_t Post)
		{
			int Worker = 0;
			if (Day < NextHireDay)
			{
				return; // somebody just walked out over pay, and people heard
			}
			const int Row = World.Crew.HireRow(Name);
			const FCents UpFront = CrewSim::PayToStart(World.Crew.Data, Row);
			if (Economy.Cash < UpFront || CrewSim::Hire(Crew, World.Crew.Data, Row, 1, Post, UpFront, Worker) != CrewSim::EResult::Done)
			{
				return;
			}
			Spend(OutWages, UpFront);
			const CrewSim::FWorker* Hired = CrewSim::FindWorker(Crew, Worker);
			const FCents Wage = std::max<FCents>(Dollar, static_cast<FCents>(static_cast<double>(CrewSim::AskedWage(World.Crew.Data, *Hired)) * Style.Get("WagePercent") / 100.0));
			CrewSim::SetWage(Crew, World.Crew.Data, Worker, Wage);
			LastHireDay = Day;
			Result.FirstHireDay = Result.FirstHireDay < 0 ? Day : Result.FirstHireDay;
			if (Hired->Role == CrewSim::ERole::Runner)
			{
				CrewSim::SetSchedule(Crew, World.Crew.Data, Worker, 12, Hired->WorkDays); // done by 6, so the evening's orders are settled
			}
		}

		void RunCrew()
		{
			if (Customers() < World.CrewCustomers && CrewSim::CrewSize(Crew) == 0)
			{
				return;
			}
			int Plants = 0;
			for (const FSite& Site : Sites)
			{
				Plants += Site.Slots;
			}
			const int Big = Sites[Warehouse].bOpen ? Warehouse : (Sites[GrowHouse].bOpen ? GrowHouse : (Sites[House].bOpen ? House : Home));
			const std::uint32_t Post = static_cast<std::uint32_t>(10 + Big);
			// Somebody is hired when what they'd bring in is a quarter more than they cost, and let go
			// after three weeks of bringing in less. An hour of yours is only worth money once your days are full.
			const double Kept = World.Get("KeptOfSale");
			const auto Weekly = [this](CrewSim::ERole Role)
			{
				return 5.0 * static_cast<double>(World.Crew.Data.Roles[static_cast<int>(Role)].WagePerShift) / 100.0 * Style.Get("WagePercent") / 100.0;
			};
			const auto Does = [this](CrewSim::ERole Role) { return 5.0 * static_cast<double>(World.Crew.Data.Roles[static_cast<int>(Role)].WorkPerShift); };
			const double MinuteWorth = DayFull > 0.9 && MinutesToday > 0.0 ? RecentStreet * Kept / (7.0 * MinutesToday) : 0.0;
			const int Runners = Working(CrewSim::ERole::Runner);
			const int Growers = Working(CrewSim::ERole::Grower);
			const int Trimmers = Working(CrewSim::ERole::Trimmer);
			const double GrowerSaves = std::min(Does(CrewSim::ERole::Grower), std::max(0.0, 7.0 * Plants - Growers * Does(CrewSim::ERole::Grower))) * World.Get("PlantMinutes");
			const double CutPerWeek = Plants / 4.0 * 70.0; // a plant takes about four weeks and weighs about 70 g
			const double TrimmerSaves = std::min(Does(CrewSim::ERole::Trimmer), std::max(0.0, CutPerWeek - Trimmers * Does(CrewSim::ERole::Trimmer))) / 70.0 * World.TrimMinutes;
			const auto Pays = [&](CrewSim::ERole Role, double Brings)
			{
				return Brings >= 1.25 * Weekly(Role) && Economy.Cash > Reserve() + Usd(2.0 * Weekly(Role));
			};
			if (World.On("HireRunners") && Pays(CrewSim::ERole::Runner, TurnedAway * Kept))
			{
				Hire("StreetHand", StreetPost);
				TurnedAway = 0.0;
			}
			else if (World.On("HireGrowers") && Pays(CrewSim::ERole::Grower, GrowerSaves * MinuteWorth))
			{
				Hire("GardenHand", Post);
			}
			else if (World.On("HireTrimmers") && Pays(CrewSim::ERole::Trimmer, TrimmerSaves * MinuteWorth))
			{
				Hire("TrimHand", Post);
			}
			else if (Runners > 0 && Day >= LastHireDay + 21 && RunnerSales * Kept < 0.8 * Runners * Weekly(CrewSim::ERole::Runner))
			{
				LetGo(CrewSim::ERole::Runner);
			}
		}

		// The newest one goes, with a week's pay so nobody leaves angry.
		void LetGo(CrewSim::ERole Role)
		{
			int Newest = 0;
			FCents Severance = 0;
			for (const CrewSim::FWorker& Worker : Crew.Workers)
			{
				if (Worker.Status == CrewSim::EStatus::Working && Worker.Role == Role && Worker.Id > Newest)
				{
					Newest = Worker.Id;
					Severance = CrewSim::FullSeverance(World.Crew.Data, Worker);
				}
			}
			if (Newest == 0 || Economy.Cash < Severance)
			{
				return;
			}
			CrewSim::FEvents Events;
			if (CrewSim::Fire(Crew, World.Crew.Data, Newest, Severance, Events) == CrewSim::EResult::Done)
			{
				Spend(OutWages, Severance);
				LastHireDay = Day; // see how the rest do before deciding again
			}
		}

		void AdvanceCrew(FMinute Now)
		{
			if (Hour == 0)
			{
				TrimmedByCrew = TendedByCrew = 0.0;
			}
			Crew.bBossAway = Inside();
			CrewSim::FEvents Events;
			CrewSim::FSignals Signals;
			CrewSim::AdvanceTo(Crew, World.Crew.Data, Now, Events, Signals);
			if (World.On("UseHeat"))
			{
				for (int Place = 0; Place < PlaceCount; ++Place)
				{
					CrewSim::ApplyHeat(Sites[Place].Heat, World.Heat.Data, Events, static_cast<std::uint32_t>(10 + Place));
				}
			}
			for (const CrewSim::FEvent& Event : Events)
			{
				switch (Event.Type)
				{
				case CrewSim::EEvent::ShiftDone:
					if (Event.Role == CrewSim::ERole::Grower)
					{
						TendedByCrew += static_cast<double>(Event.Amount);
					}
					else if (Event.Role == CrewSim::ERole::Trimmer)
					{
						TrimmedByCrew += static_cast<double>(Event.Amount);
						LoseGrams(static_cast<double>(Event.Lost));
					}
					else if (Event.Role == CrewSim::ERole::Runner)
					{
						RunnersCan += static_cast<double>(Event.Amount);
						LoseGrams(4.5 * static_cast<double>(Event.Lost)); // an order is about 4.5 g
					}
					break;
				case CrewSim::EEvent::Payday:
				{
					const FCents Can = std::min(Event.Cents, Economy.Cash - RentSoon());
					FCents Paid = 0;
					FCents Tax = 0;
					if (Can > 0 && CrewSim::Pay(Crew, World.Crew.Data, Event.Worker, Can, CrewSim::EPay::Cash, Paid, Tax) == CrewSim::EResult::Done)
					{
						Spend(OutWages, Paid);
					}
					break;
				}
				case CrewSim::EEvent::AsksForRaise:
					if (Style.Get("WagePercent") >= 100.0)
					{
						CrewSim::SetWage(Crew, World.Crew.Data, Event.Worker, Event.Cents);
					}
					break;
				case CrewSim::EEvent::Arrested:
				{
					++Result.WorkersArrested;
					const FCents Bond = static_cast<FCents>(static_cast<double>(World.Crew.Data.Roles[static_cast<int>(Event.Role)].Bail) * World.Get("CrewBailPercent") / 100.0);
					if (!Inside() && Style.Get("WagePercent") >= 100.0 && Spend(OutCrewBail, Bond, Reserve()))
					{
						CrewSim::FEvents Out;
						CrewSim::PostBail(Crew, World.Crew.Data, Event.Worker, Out);
					}
					break;
				}
				case CrewSim::EEvent::Left:
					++Result.WorkersLeft;
					NextHireDay = std::max(NextHireDay, Day + static_cast<int>(World.Get("HireWaitAfterQuit")));
					break;
				default:
					break;
				}
			}
			if (!Signals.empty())
			{
				CaseSim::RecordCrewSignals(Case, World.Police.Data, Signals.data(), static_cast<int>(Signals.size()), Player);
			}
		}

		void LoseGrams(double Grams)
		{
			for (double& Grade : Fresh)
			{
				const double Gone = std::min(Grams, Grade);
				Grade -= Gone;
				Grams -= Gone;
				Result.GramsWasted += Gone;
			}
		}

		// ----- selling

		bool LyingLow() const { return Day <= LowUntil; }
		bool Quiet() const { return Day <= QuietUntil || LyingLow(); } // fewer callers, and nobody new, until talk dies down
		double DoorRoom() const { return Quiet() ? std::max(2.0, std::floor(Style.Get("DoorPerDay") / 2.0)) : Style.Get("DoorPerDay"); }
		// Doors on the evening's run: by car, or on foot before there is one. Someone who hears police are
		// asking about them doesn't walk around with it in their backpack.
		double RunRoom() const { return std::min(Car != 0 ? 12.0 : (LyingLow() ? 0.0 : World.Get("FootDoors")), Style.Get("WorkHours")); }
		double CrewRoom() const { return 5.0 / 7.0 * static_cast<double>(World.Crew.Data.Roles[static_cast<int>(CrewSim::ERole::Runner)].WorkPerShift) * Working(CrewSim::ERole::Runner); } // five days in seven

		void HandleEconomy(const EconomySim::FEvents& First)
		{
			EconomySim::FEvents Waiting = First;
			Bought.resize(Setup.Customers.size(), false);
			while (!Waiting.empty())
			{
				EconomySim::FEvents Next;
				for (const EconomySim::FEvent& Event : Waiting)
				{
					HandleEvent(Event, Next);
				}
				SkillSim::PracticeSelling(Skills, World.Skills.Data, Waiting, Practices);
				Practices.clear();
				Waiting = std::move(Next);
			}
		}

		// With more texts than evenings, the small bags are the ones to turn down.
		bool WorthATrip(size_t Package)
		{
			Texted.resize(Setup.PackageSizes.size(), 0.0);
			Texted[Package] += 1.0;
			double Bigger = 0.0;
			for (size_t Other = 0; Other < Texted.size(); ++Other)
			{
				Bigger += Setup.PackageSizes[Other].Grams > Setup.PackageSizes[Package].Grams ? Texted[Other] / 7.0 : 0.0;
			}
			return Bigger < DoorRoom() + RunRoom() + CrewRoom();
		}

		// Bud they said yes to and named a price for, until that order is handed over or gone.
		struct FPromisedBud
		{
			int OrderId = 0;
			int Grade = 0;
			double Grams = 0.0;
		};
		std::vector<FPromisedBud> PromisedBud;

		// The best grade with this much bud ready to sell, or -1. For a new yes, what other
		// orders were promised is set aside, or two buyers would be told the price of the same bud.
		int BestGradeWith(double Wanted, bool bForANewYes = false) const
		{
			double SetAside[EconomySim::GradeCount] = {};
			for (const FPromisedBud& Promise : PromisedBud)
			{
				SetAside[Promise.Grade] += bForANewYes ? Promise.Grams : 0.0;
			}
			int Grade = EconomySim::GradeCount - 1;
			while (Grade >= 0 && Fresh[Grade] - SetAside[Grade] < Wanted)
			{
				--Grade;
			}
			return Grade;
		}

		// Takes the order off the list and returns the grade it was promised, or -1.
		int TakePromisedGrade(int OrderId)
		{
			for (size_t Index = 0; Index < PromisedBud.size(); ++Index)
			{
				if (PromisedBud[Index].OrderId == OrderId)
				{
					const int Grade = PromisedBud[Index].Grade;
					PromisedBud.erase(PromisedBud.begin() + static_cast<std::ptrdiff_t>(Index));
					return Grade;
				}
			}
			return -1;
		}

		void HandleEvent(const EconomySim::FEvent& Event, EconomySim::FEvents& Next)
		{
			using EconomySim::EEventType;
			switch (Event.Type)
			{
			case EEventType::OrderTexted:
			{
				if (Inside())
				{
					return; // the phone is in a locker
				}
				const double Grams = static_cast<double>(Setup.PackageSizes[static_cast<size_t>(Event.Package)].Grams);
				const double Taken = static_cast<double>(DoorOrders.size());
				const bool bWorth = WorthATrip(static_cast<size_t>(Event.Package));
				bool bTake = Taken < DoorRoom() + RunRoom() + CrewRoom() && bWorth && Stock() - Promised >= Grams;
				if (Event.Customer == World.Undercover)
				{
					bTake = bTake && !Quiet() && !bLearned && Dice.Roll(Style.Get("Undercover"));
				}
				Result.Orders += 1.0;
				Result.Declined += bTake ? 0.0 : 1.0;
				const bool bHands = Taken < DoorRoom() + RunRoom() + CrewRoom() && bWorth;
				if (!bHands && Stock() - Promised - TurnedToday >= Grams)
				{
					TurnedToday += Grams;
					TurnedAway += Grams * static_cast<double>(Setup.Rules.StartingPricePerGram) / 100.0 * Style.Get("PriceTimes");
				}
				if (!bTake)
				{
					(bHands ? NoStock : NoHands) += 1.0;
					(bHands ? Result.DeclinedStock : Result.DeclinedHands) += 1.0;
				}
				PromisedBud.erase(std::remove_if(PromisedBud.begin(), PromisedBud.end(), [this](const FPromisedBud& Promise)
					{ return EconomySim::FindOrder(Economy, Promise.OrderId) == nullptr; }), PromisedBud.end()); // they gave up
				const double InTheBag = Grams - Style.Get("GramsShort");
				const int Grade = BestGradeWith(InTheBag, true);
				if (bTake && Grade >= 0) // the yes fixes the price, so it is set for the bud they have now
				{
					PromisedBud.push_back({ Event.OrderId, Grade, InTheBag });
					EconomySim::SetPricePerGram(Economy, Setup, Usd(static_cast<double>(Setup.Rules.StartingPricePerGram) / 100.0
						* Style.Get("PriceTimes") * static_cast<double>(Setup.GradeMultiplier[Grade])));
				}
				EconomySim::AnswerOrder(Economy, Setup, Event.OrderId, bTake, Next);
				if (bTake)
				{
					Promised += Grams;
					DoorOrders.push_back(Event.OrderId); // who brings it is decided at 6
				}
				return;
			}
			case EEventType::VisitorArrived:
				HandOver(Event, Next);
				return;
			case EEventType::SaleCompleted:
			{
				const double Dollars = static_cast<double>(Event.Amount) / 100.0;
				if (!Event.bOnCredit)
				{
					Count(InStreet, Event.Amount);
				}
				Earned += Event.Amount;
				WeekStreet += Dollars;
				RecentStreet += Dollars;
				const size_t Block = static_cast<size_t>(World.CustomerBlock[static_cast<size_t>(Event.Customer)]);
				BlockSales[Block] += Dollars;
				if (BlockKnownSince[Block] == 0)
				{
					BlockKnownSince[Block] = Day;
				}
				if (World.Blocks[Block].Crew >= 0)
				{
					Rivals[static_cast<size_t>(World.Blocks[Block].Crew)].WeekSales += Dollars;
				}
				return;
			}
			case EEventType::Tipped:
			case EEventType::CreditRepaid:
				Count(InStreet, Event.Amount);
				return;
			case EEventType::BillPaid:
				Count(OutRent, Event.Amount);
				return;
			case EEventType::Evicted:
				Result.EvictedDay = Day; // the selling code ends the run here, and so does this
				return;
			case EEventType::BillMissed:
				++Result.LateRentDays;
				return;
			case EEventType::VisitorLeft:
			case EEventType::OrderExpired:
				Result.Missed += 1.0;
				return;
			default:
				return;
			}
		}

		// At 6 the evening's orders are shared out: your run first, then your door, then runners.
		void SplitOrders()
		{
			std::vector<int> Taken = DoorOrders;
			if (Car == 0)
			{
				// On foot you bring the ones who live near, and the rest come to you.
				const auto Far = [this](int Id)
				{
					const EconomySim::FOrder* Order = EconomySim::FindOrder(Economy, Id);
					const size_t Block = Order == nullptr ? 0 : static_cast<size_t>(World.CustomerBlock[static_cast<size_t>(Order->Customer)]);
					return Meters(0, Block);
				};
				std::stable_sort(Taken.begin(), Taken.end(), [&Far](int A, int B) { return Far(A) < Far(B); });
			}
			DoorOrders.clear();
			const size_t ByRun = Inside() ? 0 : static_cast<size_t>(RunRoom());
			const size_t ByDoor = Inside() ? 0 : static_cast<size_t>(DoorRoom());
			for (const int Order : Taken)
			{
				if (RunOrders.size() < ByRun)
				{
					RunOrders.push_back(Order);
				}
				else if (DoorOrders.size() < ByDoor)
				{
					DoorOrders.push_back(Order);
				}
				else
				{
					CrewOrders.push_back(Order);
				}
			}
			RunnersCan = 0.0;
			int Runners = Working(CrewSim::ERole::Runner);
			for (const CrewSim::FWorker& Worker : Crew.Workers)
			{
				if (Runners > 0 && Worker.Status == CrewSim::EStatus::Working && Worker.Role == CrewSim::ERole::Runner)
				{
					CrewSim::SetWork(Crew, World.Crew.Data, Worker.Id, static_cast<float>(CrewOrders.size()) / static_cast<float>(Runners));
				}
			}
		}

		bool Drops(std::vector<int>& Orders, int Order)
		{
			const auto Found = std::find(Orders.begin(), Orders.end(), Order);
			if (Found == Orders.end())
			{
				return false;
			}
			Orders.erase(Found);
			return true;
		}

		void HandOver(const EconomySim::FEvent& Event, EconomySim::FEvents& Next)
		{
			const int PromisedGrade = TakePromisedGrade(Event.OrderId);
			const bool bCar = Drops(RunOrders, Event.OrderId);
			const bool bDoor = !bCar && Drops(DoorOrders, Event.OrderId);
			bool bRunner = false;
			if (!bCar && !bDoor && RunnersCan >= 0.5)
			{
				RunnersCan -= 1.0;
				bRunner = true;
			}
			if (Inside() || !(bCar || bDoor || bRunner))
			{
				return; // nobody comes: they give up and remember it
			}
			const double Wanted = static_cast<double>(Setup.PackageSizes[static_cast<size_t>(Event.Package)].Grams) - Style.Get("GramsShort");
			const int Grade = PromisedGrade >= 0 && Fresh[PromisedGrade] >= Wanted ? PromisedGrade : BestGradeWith(Wanted);
			if (Grade < 0)
			{
				return;
			}
			if (bDoor)
			{
				Minutes -= World.Get("DoorMinutes");
				if (World.On("UseHeat"))
				{
					HeatSim::RecordVisitor(Sites[Home].Heat, World.Heat.Data, Event.bFirstVisit);
				}
			}
			Minutes -= bRunner ? 0.0 : World.BagMinutes;
			const EconomySim::FCharm Charm = bRunner ? EconomySim::FCharm() : SkillSim::CharmFor(Skills, World.Skills.Data);
			EconomySim::AnswerDoor(Economy, Setup, Event.OrderId, Next);
			const EconomySim::FBag Bag{ static_cast<float>(Wanted), static_cast<PlantSim::EGrade>(Grade) };
			const FCents Before = Economy.Cash;
			EconomySim::EOfferResult Offer = EconomySim::OfferBag(Economy, Setup, Event.OrderId, Bag, Next, Charm);
			if (Offer == EconomySim::EOfferResult::Haggling)
			{
				Offer = EconomySim::AnswerHaggle(Economy, Setup, Event.OrderId, EconomySim::EHaggleAnswer::MeetInMiddle, Next, Charm);
			}
			if (Offer != EconomySim::EOfferResult::Sold)
			{
				return;
			}
			Fresh[Grade] -= Wanted;
			RunnerSales += bRunner ? static_cast<double>(Economy.Cash - Before) / 100.0 : 0.0;
			SkillSim::PracticeRecipe(Skills, World.Skills.Data, "Bag_Zip", static_cast<float>(World.BagXp), Economy.Minute, Practices);
			const bool bOfficer = Event.Customer == World.Undercover;
			if (bDoor && World.On("UseHeat"))
			{
				HeatSim::RecordSale(Sites[Home].Heat, World.Heat.Data, bOfficer);
			}
			if (bOfficer)
			{
				CaseSim::RecordUndercoverBuy(Case, World.Police.Data, Bag.Grams, Economy.Cash - Before, PlaceLink(Home));
			}
		}

		// ----- the run: the road test's, with this evening's orders, on foot until there is a car

		// Along the streets from one block to another.
		double Meters(size_t From, size_t To) const
		{
			return std::fabs(World.Blocks[From].X - World.Blocks[To].X) + std::fabs(World.Blocks[From].Y - World.Blocks[To].Y) + 40.0;
		}

		void Deliver()
		{
			if (RunOrders.empty())
			{
				return;
			}
			using namespace RoadSim;
			const FData& Data = World.Road.Data;
			FEvents Events;
			RoadSim::AdvanceTo(Road, Data, At(Day, Hour), Events);
			const bool bCareful = Style.Drives == "Careful" || bLearned;
			const bool bCareless = Style.Drives == "Careless";
			if (Car != 0 && (bCareful || (!bCareless && Dice.Roll(0.33))))
			{
				for (const EReason What : { EReason::ExpiredTag, EReason::BrokenTailLight, EReason::BrokenHeadlight })
				{
					FCents Cost = 0;
					int Took = 0;
					if (Fix(Road, Data, Player, Car, What, Cost, Took) == EResult::Done)
					{
						Spend(OutTickets, std::min(Cost, Economy.Cash));
						Minutes -= Took;
					}
				}
			}
			struct FCall
			{
				int Order = 0;
				int Customer = 0;
				size_t Block = 0;
			};
			std::vector<FCall> Calls;
			double Carrying = 0.0;
			for (const int Id : RunOrders)
			{
				if (const EconomySim::FOrder* Order = EconomySim::FindOrder(Economy, Id))
				{
					const float Window = World.Windows[static_cast<size_t>(Order->Customer) % World.Windows.size()];
					AddDelivery(Road, Data, Id, Order->Customer, static_cast<std::uint32_t>(World.CustomerBlock[static_cast<size_t>(Order->Customer)]), Road.Minute, Window);
					Calls.push_back({ Id, Order->Customer, static_cast<size_t>(World.CustomerBlock[static_cast<size_t>(Order->Customer)]) });
					Carrying += static_cast<double>(Setup.PackageSizes[static_cast<size_t>(Order->Package)].Grams);
				}
			}
			if (Calls.empty() || LeaveHome(Road, Data, Player) != EResult::Done)
			{
				return;
			}
			const FVehicle* Driven = FindVehicle(Road, Car); // none on foot
			const float Speed = Driven != nullptr ? Data.Vehicles[Driven->Row].SpeedMps : Data.WalkSpeedMps;
			const EPlace Place = Driven == nullptr ? EPlace::Bag : bCareful ? EPlace::Trunk : (bCareless ? EPlace::Loose : EPlace::Bag);
			const FMinute Left = Road.Minute;
			size_t Here = 0;
			const double Each = Carrying / static_cast<double>(Calls.size());
			bool bArrested = false;
			std::vector<int> Kept;
			while (!bArrested)
			{
				const auto Next = std::min_element(Calls.begin(), Calls.end(), [&](const FCall& A, const FCall& B) { return Meters(Here, A.Block) < Meters(Here, B.Block); });
				const bool bHomeward = Next == Calls.end();
				const size_t From = Here;
				Here = bHomeward ? 0 : Next->Block;
				const double Leg = Meters(From, Here);
				if (Driven != nullptr)
				{
					Drive(Road, Data, Player, Car, static_cast<float>(Leg), Events);
				}
				const double Stop = Driven != nullptr ? static_cast<double>(Data.Vehicles[Driven->Row].ParkSeconds) : World.Get("FootStopSeconds");
				const double Seconds = Leg / static_cast<double>(Speed) + Stop;
				RoadSim::AdvanceTo(Road, Data, Road.Minute + std::llround(Seconds * static_cast<double>(Data.Rules.MinutesPerRealSecond)), Events);
				const float Looks = PatrolsMet(Data, (World.Blocks[From].Patrols + World.Blocks[Here].Patrols) / 2.f, static_cast<float>(Leg), Speed);
				FSeen Seen;
				Seen.Vehicle = Car;
				Seen.bLightsOn = bCareful || !Dice.Roll(bCareless ? 0.25 : 0.1);
				Seen.bPhoneInHand = !bCareful && Dice.Roll(bCareless ? 0.3 : 0.1);
				Seen.bSpeeding = !bCareful && Dice.Roll(bCareless ? 0.6 : 0.25);
				LookUp(Case, World.Police.Data, Road, Player, Seen);
				if (Dice.Roll(static_cast<double>(Looks)) && MeetPatrol(Road, Data, Player, Seen))
				{
					bArrested = Stopped(bHomeward ? 0.0 : Each * static_cast<double>(Calls.size()), Place, bCareful, bCareless, Calls.empty());
				}
				if (bHomeward || bArrested)
				{
					break;
				}
				RoadSim::AdvanceTo(Road, Data, Road.Minute + std::llround((static_cast<double>(Data.Places[static_cast<int>(Place)].HandOverSeconds) + static_cast<double>(Data.Rules.TalkSeconds))
					* static_cast<double>(Data.Rules.MinutesPerRealSecond)), Events);
				const EArrival Arrival = RoadSim::HandOver(Road, Data, Player, Next->Order);
				EconomySim::ETrustEvent Trust = EconomySim::ETrustEvent::None;
				if (Arrival != EArrival::OnTime && EconomySim::FindTrustEvent(TrustEventName(Arrival), Trust))
				{
					EconomySim::FEvents Told;
					EconomySim::RecordTrustEvent(Economy, Setup, Next->Customer, Trust, 0.f, Told);
				}
				if (Arrival == EArrival::OnTime || Arrival == EArrival::Late)
				{
					Kept.push_back(Next->Order);
				}
				Calls.erase(Next);
			}
			const FRunEnd Run = ComeHome(Road, Data, Player, false);
			Minutes -= static_cast<double>(Road.Minute - Left);
			if (Run.bClean && Run.bDrove)
			{
				SkillSim::PracticeEvent(Skills, World.Skills.Data, CleanRunPractice, Economy.Minute, Practices);
			}
			for (const FCall& Call : Calls)
			{
				EArrival Missed = EArrival::Count;
				CallOff(Road, Data, Call.Order, Missed);
			}
			RunOrders = Kept; // the selling code settles each one at the hour the customer named
			if (bArrested)
			{
				++Result.RoadArrests;
				Arrested();
			}
		}

		// One traffic stop, to its end. Returns true if it ends in handcuffs.
		bool Stopped(double Grams, RoadSim::EPlace Place, bool bCareful, bool bCareless, bool bEmpty)
		{
			using namespace RoadSim;
			const FData& Data = World.Road.Data;
			++Result.Stops;
			FLoad Load;
			(bCareful ? Load.At[static_cast<int>(Place)].ProofGrams : Load.At[static_cast<int>(Place)].Grams) = bEmpty ? 0.f : static_cast<float>(Grams);
			FStopEnd End;
			OfficerArrives(Road, Data, Player, Load, bCareless && Dice.Roll(0.5), End);
			const char* Why = bCareful ? "Why_NameIt" : (bCareless ? "Why_Argue" : "Why_NoIdea");
			const char* Where = bCareless ? "Where_Story" : "Where_Home";
			const char* Look = !bCareful && Dice.Roll(bCareless ? 0.5 : 0.3) ? "Look_Yes" : "Look_No";
			const int Level = SkillSim::LevelOf(Skills, World.Skills.Data, SkillSim::ESkill::Driving);
			for (int Question = 0; !End.bOver && Question < QuestionCount; ++Question)
			{
				const FStop& Stop = Road.Travelers[Player].Stop;
				const char* Say = Stop.Step == EStep::Why ? Why : (Stop.Step == EStep::Where ? Where : Look);
				Answer(Road, Data, Player, World.Road.AnswerRow(Say), Stop.Reason, Level, End);
			}
			FEvents Events;
			RoadSim::AdvanceTo(Road, Data, Road.Minute + End.Minutes, Events);
			Spend(OutTickets, std::min(End.Ticket, Economy.Cash));
			LoseGrams(static_cast<double>(End.Grams));
			const bool bArrest = TellCase(Case, World.Police.Data, End).bArrest;
			for (const char* Practice : { DriveStopPractice, AnyStopPractice })
			{
				if (!bArrest)
				{
					SkillSim::PracticeEvent(Skills, World.Skills.Data, Practice, Economy.Minute, Practices);
				}
			}
			return bArrest;
		}

		// ----- strangers, regulars who drift, and rival crews (the rivals design's rules)

		double PullOf(size_t Block) const
		{
			const FBlock& Here = World.Blocks[Block];
			if (BlockKnownSince[Block] == 0)
			{
				return 0.0;
			}
			const double Known = std::min(1.0, World.Get("ReachStart") + (1.0 - World.Get("ReachStart")) * (Day - BlockKnownSince[Block]) / World.Get("ReachDays"));
			const double Reliable = World.Get("Reliability") * (Day < StoryUntil ? 0.9 : 1.0) * (Style.Get("GramsShort") > 0.0 ? 0.9 : 1.0);
			const double Mine = Known * std::pow(Reliable, World.ReliabilityPower) * std::pow(Style.Get("PriceTimes"), -World.PricePower);
			const bool bWar = Here.Crew >= 0 && Day < Rivals[static_cast<size_t>(Here.Crew)].WarUntil;
			const double Theirs = Here.CrewShare * (bWar ? std::pow(0.75, -World.PricePower) : 1.0) + 1.0 - Here.CrewShare;
			return Mine / (Mine + Theirs);
		}

		/** Blocks where you make at least this share of the sales and have a runner to post. */
		int PostedBlocks(double Share)
		{
			int Blocks = 0;
			for (size_t Block = 0; Block < World.Blocks.size(); ++Block)
			{
				const double Demand = World.Blocks[Block].Buyers * World.Blocks[Block].Spend * World.SalesWindowDays / 7.0;
				Blocks += Demand > 0.0 && BlockSales[Block] / Demand >= Share ? 1 : 0;
			}
			return std::min(Blocks, Working(CrewSim::ERole::Runner));
		}

		double ShareOf(int Crew) const
		{
			double Sales = 0.0;
			for (size_t Block = 0; Block < World.Blocks.size(); ++Block)
			{
				Sales += World.Blocks[Block].Crew == Crew ? BlockSales[Block] : 0.0;
			}
			const double Demand = World.Rivals[static_cast<size_t>(Crew)].Demand * World.SalesWindowDays / 7.0;
			return Demand > 0.0 ? Sales / Demand : 0.0;
		}

		void ShopAround()
		{
			const int Most = static_cast<int>(Style.Get("MaxCustomers"));
			int Have = Customers();
			EconomySim::FEvents Events;
			std::vector<double> Pull(World.Blocks.size());
			std::vector<bool> Capped(World.Blocks.size(), false);
			for (size_t Block = 0; Block < World.Blocks.size(); ++Block)
			{
				Pull[Block] = PullOf(Block);
				const int CrewHere = World.Blocks[Block].Crew;
				Capped[Block] = CrewHere >= 0 && Style.RivalAnswer == "Small" && 100.0 * ShareOf(CrewHere) >= World.Tolerated;
			}
			for (int Index = World.NamedCustomers; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				const size_t Block = static_cast<size_t>(World.CustomerBlock[static_cast<size_t>(Index)]);
				const EconomySim::FRegular& Regular = Economy.Regulars[static_cast<size_t>(Index)];
				const bool bMine = Regular.bIntroduced && Regular.Trust >= static_cast<double>(Setup.Trust.Rules.StopsOrderingBelowTrust);
				if (bMine)
				{
					if (Dice.Roll(World.ShopAround * (1.0 - Pull[Block])))
					{
						Forget(Index);
					}
				}
				else if (!Inside() && !Capped[Block] && Have < Most && Dice.Roll(World.ShopAround * Pull[Block]))
				{
					Forget(Index); // someone who had stopped texting gives you another try
					Have += EconomySim::IntroduceFriend(Economy, Setup, Index, Events) ? 1 : 0;
				}
			}
			SkillSim::PracticeSelling(Skills, World.Skills.Data, Events, Practices);
			Practices.clear();
		}

		void LoseRegular(size_t Block)
		{
			for (int Index = World.NamedCustomers; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				if (static_cast<size_t>(World.CustomerBlock[static_cast<size_t>(Index)]) == Block && Economy.Regulars[static_cast<size_t>(Index)].bIntroduced)
				{
					Forget(Index);
					return;
				}
			}
		}

		void PlayRivals()
		{
			for (size_t Index = 0; Index < Rivals.size(); ++Index)
			{
				const FRivalCrew& Row = World.Rivals[Index];
				FRival& Rival = Rivals[Index];
				const double Share = 100.0 * ShareOf(static_cast<int>(Index));
				const bool bPays = Style.RivalAnswer == "Tax" && Rival.Step >= 2;
				double Gain = std::max(0.0, Share - Rival.Allowed) * World.GrudgePerPoint * Row.GrudgeScale;
				Gain = bPays ? Gain / 2.0 - 1.5 : Gain; // DT_RivalDeals PayTheTax
				Rival.Grudge = std::clamp(Rival.Grudge + Gain - World.GrudgeFade, 0.0, 100.0);
				Rival.Allowed += Rival.Step >= 1 ? World.ToleranceRise / 7.0 : 0.0;
				++Rival.DaysOnStep;
				if (Rival.Step + 1 < static_cast<int>(World.Steps.size()) && Rival.Step < Row.MaxStep)
				{
					const FRivalStep& Above = World.Steps[static_cast<size_t>(Rival.Step + 1)];
					if (Rival.Grudge >= Above.MinGrudge && Rival.DaysOnStep >= Above.MinDaysBefore)
					{
						++Rival.Step;
						Rival.DaysOnStep = 0;
					}
				}
				if (Rival.Step > 0 && Rival.Grudge < World.Steps[static_cast<size_t>(Rival.Step)].MinGrudge - 10.0)
				{
					--Rival.Step;
					Rival.DaysOnStep = 0;
				}
				if (Day % 7 == 5)
				{
					if (bPays)
					{
						Spend(OutTax, std::min(Economy.Cash, Usd(Rival.WeekSales * Row.TaxShare)));
					}
					Rival.WeekSales = 0.0;
				}
				if (!bPays && World.Steps[static_cast<size_t>(Rival.Step)].bHostile && Day - Rival.LastMoveDay >= 7 && Dice.Roll(Row.Boldness / 2.0))
				{
					MoveAgainst(Row, Rival, static_cast<int>(Index));
				}
			}
			// Leading a block costs upkeep once there is crew to hold it.
			if (Day % 7 == 5 && CrewSim::CrewSize(Crew) > 0)
			{
				const int Leads = PostedBlocks(0.35);
				if (Leads > 0)
				{
					Spend(OutTurf, std::min(Economy.Cash, Usd(World.UpkeepPerBlock * std::pow(Leads, World.UpkeepPower))));
				}
			}
		}

		void MoveAgainst(const FRivalCrew& Row, FRival& Rival, int CrewIndex)
		{
			std::vector<size_t> Choices;
			for (size_t Index = 0; Index < World.Moves.size(); ++Index)
			{
				const FRivalMove& Move = World.Moves[Index];
				if (Move.MinStep <= Rival.Step && (!Move.bOnlySignature || Row.Signature == Move.Name) && Day - Rival.LastDone[Index] >= Move.CooldownDays)
				{
					Choices.push_back(Index);
				}
			}
			if (Choices.empty())
			{
				return;
			}
			const size_t Chosen = Choices[static_cast<size_t>(Dice.Below(static_cast<int>(Choices.size())))];
			const FRivalMove& Move = World.Moves[Chosen];
			Rival.LastDone[Chosen] = Day;
			Rival.LastMoveDay = Day;
			++Result.RivalMoves;
			if (Move.Name == "SpreadWord")
			{
				StoryUntil = Day + Move.LastsDays;
			}
			else if (Move.Name == "LeanOnRegular")
			{
				for (size_t Block = 0; Block < World.Blocks.size(); ++Block)
				{
					if (World.Blocks[Block].Crew == CrewIndex && BlockSales[Block] > 0.0)
					{
						LoseRegular(Block);
						break;
					}
				}
			}
			else if (Move.Name == "UndercutBlock")
			{
				Rival.WarUntil = Day + Move.LastsDays;
			}
			else if (Move.Name == "StashRobbery")
			{
				const FCents Loose = std::max<FCents>(0, Economy.Cash - StashHolds());
				Spend(OutRobbed, static_cast<FCents>(static_cast<double>(Loose) * Move.VictimLoses));
				LoseGrams(Stock() * Move.VictimLoses);
			}
			else
			{
				// A word to the landlord, a complaint or a tip: the case file has no row for a
				// rival's tip yet, so it goes in as a neighbor's with the move's strength.
				float Seen[HeatSim::EventCount] = {};
				std::copy(std::begin(Case.HeatSeen), std::end(Case.HeatSeen), std::begin(Seen));
				float Tip[HeatSim::EventCount] = {};
				std::fill(std::begin(Case.HeatSeen), std::end(Case.HeatSeen), 0.f);
				const int Talk = static_cast<int>(HeatSim::EHeatEvent::ExtraVisitor);
				const float PerUnit = std::max(0.01f, World.Police.Data.HeatFeeds[Talk].StrengthPerUnit);
				Tip[Talk] = static_cast<float>(Move.VictimStrength) / PerUnit;
				CaseSim::SyncHeat(Case, World.Police.Data, Tip, PlaceLink(Home));
				std::copy(std::begin(Seen), std::end(Seen), std::begin(Case.HeatSeen));
			}
		}

		// ----- police

		void AdvancePolice()
		{
			if (World.On("UseHeat"))
			{
				for (int Place = 0; Place < PlaceCount; ++Place)
				{
					// The case remembers what it has seen of one address: hand it each address's own.
					std::copy(std::begin(Sites[Place].HeatSeen), std::end(Sites[Place].HeatSeen), std::begin(Case.HeatSeen));
					CaseSim::SyncHeat(Case, World.Police.Data, Sites[Place].Heat.LifetimeAdded, PlaceLink(Place));
					std::copy(std::begin(Case.HeatSeen), std::end(Case.HeatSeen), std::begin(Sites[Place].HeatSeen));
				}
			}
			const CaseSim::FHourReport Report = CaseSim::AdvanceGameHour(Case, World.Police.Data);
			WeekPeakCase = std::max(WeekPeakCase, static_cast<double>(Report.Strength));
			if (Report.bCaseOpened && Result.CaseOpenedDay < 0)
			{
				Result.CaseOpenedDay = Day;
			}
			// Players who listen go quiet when they hear someone is asking around.
			if (Report.Whisper != CaseSim::EWhisper::None && Style.Get("QuietAtHeat") < 100.0)
			{
				LowUntil = std::max(LowUntil, Day + 2);
			}
			Result.Whispers += Report.Whisper != CaseSim::EWhisper::None ? 1 : 0;
			Result.FalseWhispers += Report.Whisper != CaseSim::EWhisper::None && !Report.bWhisperTrue ? 1 : 0;
			if (!Report.bServeWarrant)
			{
				return;
			}
			if (Report.ServeType == CaseSim::EWarrant::Search)
			{
				int Place = Home;
				for (int Index = 0; Index < PlaceCount; ++Index)
				{
					Place = CaseSim::SameLink(Report.ServePlace, PlaceLink(Index)) ? Index : Place;
				}
				Search(Place, CaseSim::EBasis::Warrant);
			}
			else
			{
				Arrested();
			}
		}

		void Search(int Place, CaseSim::EBasis Basis)
		{
			++Result.Searches;
			Result.FirstSearchDay = Result.FirstSearchDay < 0 ? Day : Result.FirstSearchDay;
			FSite& Site = Sites[Place];
			// Product and cash are kept where you live.
			const int Lives = Sites[House].bOpen ? House : Home;
			const FCents Loose = Place == Lives ? std::max<FCents>(0, Economy.Cash - StashHolds()) : 0;
			CaseSim::FSearch Found;
			Found.Basis = Basis;
			Found.Place = PlaceLink(Place);
			Found.ProductGrams = Place == Lives ? static_cast<float>(Stock()) : 0.f;
			Found.CashCents = Loose;
			Found.bGrowFound = !Site.Lots.empty();
			Found.bPackagingFound = Place == Lives;
			const CaseSim::FSearchResult Outcome = CaseSim::ResolveSearch(Case, World.Police.Data, Found);
			const auto Keep = [this](SkillSim::EHolding Holding) { return SkillSim::KeptShare(World.Carryover, Holding, SkillSim::EOutcome::Raid); };
			Spend(OutSeized, static_cast<FCents>(static_cast<double>(Loose) * (1.0 - static_cast<double>(Keep(SkillSim::EHolding::DirtyCash)))));
			if (Place == Lives)
			{
				LoseGrams(Stock() * (1.0 - static_cast<double>(Keep(SkillSim::EHolding::Product))));
			}
			Site.Lots.clear();
			const double Gear = static_cast<double>(Keep(SkillSim::EHolding::RoomsAndGear));
			Site.Slots = std::max(Place == Home ? 1 : 0, static_cast<int>(Site.Slots * Gear));
			Site.Filters = static_cast<int>(Site.Filters * Gear);
			bHomeLamp = bHomeLamp && Place != Home;
			PropertySim::FEvents Lost;
			PropertySim::Searched(Property, World.Property.Data, World.Places[static_cast<size_t>(Place)].Row, Found.bGrowFound, Lost);
			HandlePlaces(Lost);
			Site.Slots = std::min(Site.Slots, std::max(Site.Room, Place == Home ? 1 : 0));
			CrewSim::FEvents Events;
			CrewSim::FSignals Signals;
			CrewSim::RaidPost(Crew, World.Crew.Data, static_cast<std::uint32_t>(10 + Place), Events, Signals);
			if (!Signals.empty())
			{
				CaseSim::RecordCrewSignals(Case, World.Police.Data, Signals.data(), static_cast<int>(Signals.size()), Player);
			}
			LoseShare(static_cast<double>(Keep(SkillSim::EHolding::Regulars)));
			if (Outcome.bCanArrest)
			{
				Arrested();
			}
		}

		void LoseShare(double Kept)
		{
			for (int Index = World.NamedCustomers; Index < static_cast<int>(Setup.Customers.size()); ++Index)
			{
				if (Economy.Regulars[static_cast<size_t>(Index)].bIntroduced && !Dice.Roll(Kept))
				{
					Forget(Index);
				}
			}
		}

		void Arrested()
		{
			if (Inside() || CourtDay > 0)
			{
				return; // already answering for it
			}
			const CaseSim::FBreakdown Held = CaseSim::Breakdown(Case, World.Police.Data);
			const CaseSim::FArrestReport Report = CaseSim::Arrest(Case, World.Police.Data);
			if (!Report.bHeld)
			{
				return;
			}
			++Result.Arrests;
			bLearned = bLearned || Style.Get("QuietAtHeat") < 100.0;
			Result.FirstArrestDay = Result.FirstArrestDay < 0 ? Day : Result.FirstArrestDay;
			for (int Kind = 0; Kind < CaseSim::EvidenceCount; ++Kind)
			{
				Result.Evidence[Kind] += static_cast<double>(Held.ByKind[Kind]);
			}
			LastTroubleDay = Day;
			int Severity = 0;
			for (int Index = 0; Index < Report.ChargeCount; ++Index)
			{
				Severity = std::max(Severity, Report.Charges[Index].Severity);
			}
			LoseShare(static_cast<double>(SkillSim::KeptShare(World.Carryover, SkillSim::EHolding::Regulars, SkillSim::EOutcome::Bail)));
			// Out through a bondsman if the cash is there and the charge allows it, otherwise on
			// supervised release: the design's free way out, for any charge.
			const FCents Now = static_cast<FCents>(static_cast<double>(Report.BailCents) * World.BondNow);
			const bool bBond = Severity <= World.BondMaxSeverity && Spend(OutLaw, Now);
			BondOwed += bBond ? static_cast<FCents>(static_cast<double>(Report.BailCents) * World.BondLater) : 0;
			CourtDay = Day + World.BailWeekDays;
			LowUntil = bBond ? LowUntil : CourtDay;
			if (Style.Get("Lawyer") > 0.0 && !bLawyer && Spend(OutLaw, World.LawyerPrice, Usd(300.0)))
			{
				bLawyer = true;
			}
			LowUntil = std::max(LowUntil, CourtDay + 7);
		}

		void GoToCourt()
		{
			CourtDay = 0;
			++Result.Convictions;
			const std::string Name = "Sentence" + std::to_string(std::min(Result.Convictions, 4));
			const int Rung = std::clamp(static_cast<int>(World.Get(Name.c_str())) - (bLawyer ? 1 : 0), 0, static_cast<int>(World.LadderDays.size()) - 1);
			const int Days = World.LadderDays[static_cast<size_t>(Rung)];
			LastTroubleDay = Day + Days;
			if (Days <= 0)
			{
				return;
			}
			InsideUntil = Day + Days;
			const SkillSim::EOutcome Outcome = World.LadderPrison[static_cast<size_t>(Rung)] ? SkillSim::EOutcome::Prison : SkillSim::EOutcome::Jail;
			LoseShare(static_cast<double>(SkillSim::KeptShare(World.Carryover, SkillSim::EHolding::Regulars, Outcome)));
			Money.Bank = SkillSim::Keep(World.Carryover, SkillSim::EHolding::CleanMoney, Outcome, Money.Bank);
			SkillSim::ApplyOutcome(Skills, World.Carryover, Outcome);
			PropertySim::FEvents Lost;
			PropertySim::LockedUp(Property, World.Property.Data, InsideUntil, Outcome == SkillSim::EOutcome::Prison, Lost);
			HandlePlaces(Lost);
			CrewSim::FEvents Events;
			CrewSim::BossCaught(Crew, World.Crew.Data, 100.f * SkillSim::KeptShare(World.Carryover, SkillSim::EHolding::Crew, Outcome), Events);
		}

		void Finish()
		{
			double In = 0.0;
			double Out = 0.0;
			for (int Flow = 0; Flow < FlowCount; ++Flow)
			{
				(Flow <= InDayWork ? In : Out) += Result.Flow[Flow];
			}
			Result.BooksGap = StartCash + Usd(In) - Usd(Out) - Economy.Cash;
			for (int Skill = 0; Skill < SkillSim::SkillCount; ++Skill)
			{
				Result.Skill[Skill] = SkillSim::LevelOf(Skills, World.Skills.Data, static_cast<SkillSim::ESkill>(Skill));
			}
		}
	};

	// ----- JSON

	void PrintNumber(double Value)
	{
		if (Value == std::floor(Value) && std::fabs(Value) < 1e15)
		{
			std::printf("%lld", static_cast<long long>(Value));
		}
		else
		{
			std::printf("%.2f", Value);
		}
	}

	template <typename TValues>
	void PrintList(const char* Name, const TValues& Values)
	{
		std::printf("\"%s\":[", Name);
		bool bFirst = true;
		for (const auto Value : Values)
		{
			std::printf(bFirst ? "" : ",");
			PrintNumber(static_cast<double>(Value));
			bFirst = false;
		}
		std::printf("]");
	}

	template <typename TNames>
	void PrintNames(const char* Name, const TNames& Names)
	{
		std::printf("\"%s\":[", Name);
		bool bFirst = true;
		for (const auto& Text : Names)
		{
			std::printf(bFirst ? "\"%s\"" : ",\"%s\"", std::string(Text).c_str());
			bFirst = false;
		}
		std::printf("]");
	}

	void Print(const FResult& Result)
	{
		std::printf("{");
		PrintList("rungs", Result.RungDay);
		std::printf(",");
		PrintList("days_held", Result.DaysHeld);
		std::printf(",");
		PrintList("flow", Result.Flow);
		std::printf(",");
		PrintList("skills", Result.Skill);
		std::printf(",");
		PrintList("evidence", Result.Evidence);
		const std::pair<const char*, double> Numbers[] = {
			{ "first_thousand", Result.FirstThousandDay }, { "first_crop", Result.FirstCropDay }, { "front", Result.FrontDay },
			{ "second_front", Result.SecondFrontDay }, { "seller_done", Result.SellerDoneDay }, { "car", Result.CarDay }, { "case_opened", Result.CaseOpenedDay },
			{ "first_search", Result.FirstSearchDay }, { "first_arrest", Result.FirstArrestDay }, { "first_hire", Result.FirstHireDay }, { "searches", Result.Searches },
			{ "arrests", Result.Arrests }, { "road_arrests", Result.RoadArrests }, { "days_inside", Result.DaysInside },
			{ "convictions", Result.Convictions }, { "workers_arrested", Result.WorkersArrested }, { "workers_left", Result.WorkersLeft },
			{ "rival_moves", Result.RivalMoves }, { "stops", Result.Stops }, { "inspections", Result.Inspections }, { "knocks", Result.Knocks }, { "whispers", Result.Whispers }, { "false_whispers", Result.FalseWhispers },
			{ "demo_raids", Result.DemoRaids }, { "late_rent_days", Result.LateRentDays }, { "evicted", Result.EvictedDay }, { "places_lost", Result.PlacesLost }, { "mortgage", Result.MortgageDay }, { "stash_house", Result.StashHouseDay }, { "washed", Result.Washed }, { "used_minutes", Result.UsedMinutes }, { "work_minutes", Result.WorkMinutes },
			{ "deposited", Result.Deposited }, { "grams_grown", Result.GramsGrown }, { "grams_wasted", Result.GramsWasted },
			{ "orders", Result.Orders }, { "declined", Result.Declined }, { "declined_no_stock", Result.DeclinedStock }, { "declined_no_hands", Result.DeclinedHands }, { "missed", Result.Missed }, { "books_gap", static_cast<double>(Result.BooksGap) },
		};
		for (const auto& [Name, Value] : Numbers)
		{
			std::printf(",\"%s\":", Name);
			PrintNumber(Value);
		}
		std::printf(",\"weeks\":[");
		for (size_t Index = 0; Index < Result.Weeks.size(); ++Index)
		{
			const FWeekLog& Week = Result.Weeks[Index];
			const double Row[] = { static_cast<double>(Week.Day), std::round(static_cast<double>(Week.Cash) / 100.0), std::round(static_cast<double>(Week.Bank) / 100.0),
				std::round(Week.Street), std::round(Week.OffMap), static_cast<double>(Week.Customers), static_cast<double>(Week.Slots), static_cast<double>(Week.Crew),
				std::round(Week.Heat), std::round(Week.Case), std::round(Week.Washed), std::round(Week.Costs) };
			std::printf(Index > 0 ? ",[" : "[");
			for (size_t Cell = 0; Cell < std::size(Row); ++Cell)
			{
				std::printf(Cell > 0 ? "," : "");
				PrintNumber(Row[Cell]);
			}
			std::printf("]");
		}
		std::printf("]}");
	}
}

int main(int ArgCount, char** Args)
{
	using namespace LongGame;
	const int Games = ArgCount > 1 ? std::atoi(Args[1]) : 20;
	std::map<std::string, double> Scenario;
	std::map<std::string, double> Styles;
	std::string Only;
	for (int Index = 2; Index < ArgCount; ++Index)
	{
		const std::string Text = Args[Index];
		const size_t Equals = Text.find('=');
		if (Equals == std::string::npos)
		{
			std::fprintf(stderr, "long-game: '%s' should look like Name=value\n", Text.c_str());
			return 2;
		}
		const std::string Name = Text.substr(0, Equals);
		const std::string Value = Text.substr(Equals + 1);
		if (Name == "only")
		{
			Only = Value;
		}
		else if (Name.rfind("player:", 0) == 0)
		{
			Styles[Name.substr(7)] = std::strtod(Value.c_str(), nullptr);
		}
		else
		{
			Scenario[Name] = std::strtod(Value.c_str(), nullptr);
		}
	}
	const char* Root = std::getenv("SIM_REPO_ROOT");
	if (Games < 1 || Root == nullptr)
	{
		std::fprintf(stderr, "Usage: SIM_REPO_ROOT=<repository> long-game <games per player> [Name=value]...\n");
		return 2;
	}
	FWorld World = LoadWorld(Root, Scenario);
	const std::vector<FStyle> Players = LoadStyles(World, Root, Styles);
	if (!World.Problems.empty())
	{
		for (const std::string& Problem : World.Problems)
		{
			std::fprintf(stderr, "long-game: %s\n", Problem.c_str());
		}
		return 3;
	}

	std::printf("{\"games\":%d,\"days\":%d,\"town_customers\":%zu,", Games, static_cast<int>(World.Get("Days")), World.Selling.Setup.Customers.size());
	std::vector<std::string> RungNames;
	std::vector<int> RungTargets;
	for (const FRungRow& Rung : World.Rungs)
	{
		RungNames.push_back(Rung.Name);
		RungTargets.push_back(Rung.TargetDay);
	}
	PrintNames("rung_names", RungNames);
	std::printf(",");
	PrintList("rung_targets", RungTargets);
	std::printf(",");
	PrintNames("flow_names", FlowNames);
	std::printf(",");
	PrintNames("skill_names", SkillSim::SkillNames);
	std::printf(",");
	PrintNames("evidence_names", CaseSim::EvidenceNames);
	std::printf(",");
	PrintNames("week_fields", std::vector<std::string>{ "day", "cash", "bank", "street", "off_map", "customers", "plants", "crew", "heat", "case", "washed", "costs" });
	std::printf(",\"players\":{");
	bool bFirst = true;
	for (const FStyle& Style : Players)
	{
		if (!Only.empty() && Style.Name != Only)
		{
			continue;
		}
		std::printf(bFirst ? "\"%s\":[" : ",\"%s\":[", Style.Name.c_str());
		bFirst = false;
		for (int Game = 1; Game <= Games; ++Game)
		{
			std::printf(Game > 1 ? "," : "");
			Print(FGame(World, Style, static_cast<std::uint64_t>(Game)).Play());
		}
		std::printf("]");
	}
	std::printf("}}\n");
	return 0;
}
