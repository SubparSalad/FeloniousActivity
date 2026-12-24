// Plays each part of the simulation at the size the game grows to, and prints how much
// work it was. Tools/sim-speed.sh builds and runs it, and compares the work with
// Tools/speed/simulation.csv.
//
// Every benchmark plays a busy version of its part, an in-game hour at a time, because that
// is how the game's clock calls the models. Only PlayHour is measured. GetReady is what other
// parts of the game would have done before it, and isn't. Did counts what the models got done,
// never what the benchmark asked them to do, so one that stopped working is noticed.
//
// The same benchmark always does exactly the same work: every die is a seeded one, and
// nothing reads a clock except to print milliseconds.
//
// To add one, for a new model or a new thing the game has many of:
//   1. Write a part like the ones below and add it to Benchmarks at the bottom.
//   2. Add its row to Tools/speed/simulation.csv, with 0 for the three recorded numbers, and
//      its models to Tools/speed/models.csv.
//   3. Run: bash Tools/sim-speed.sh --record <its name>
//   4. If the game saves it, add it to FRun too.
//
// Usage (the script does this for you):
//   SIM_REPO_ROOT=/path/to/repo ./sim-speed <benchmark> <size> <days>
//   ./sim-speed list

#include "StepCounter.h"

#include "../balance/LongGameWorld.h"

#include "CraftData.h"
#include "GeneticsData.h"
#include "GrowRoomData.h"
#include "HallwayData.h"
#include "RivalData.h"
#include "SaveExamples.h"
#include "StashData.h"

#include "Hallway/HallwayEconomy.h"
#include "Property/PropertyModel.h"
#include "Rivals/RivalStreet.h"
#include "Saving/BankSaveSections.h"
#include "Saving/BrickSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/FrontSaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/PropertySaveSections.h"
#include "Saving/RivalSaveSections.h"
#include "Saving/RoadSaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>

namespace SimSpeed
{
	using LongGame::FCents;
	using LongGame::FDice;
	using LongGame::FMinute;
	using LongGame::FWorld;
	using LongGame::Usd;

	constexpr int MinutesPerHour = 60;
	constexpr int HoursPerDay = 24;
	constexpr FMinute FirstMorning = 7 * MinutesPerHour;
	constexpr int HoursToSettle = 2 * HoursPerDay;

	// Adds up the work, hour by hour, and keeps the busiest hour: a single slow hour is a
	// stutter in the game, however little the whole day costs. The first two days don't count
	// for the busiest one, because nobody's first day has 600 customers who all text at once.
	class FMeter
	{
	public:
		template <typename TPlay>
		void Hour(TPlay&& Play)
		{
			const auto Began = std::chrono::steady_clock::now();
			StartCounting();
			Play();
			const FTally Tally = StopCounting();
			const double Took = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Began).count();
			Total.Steps += Tally.Steps;
			Total.Allocations += Tally.Allocations;
			Total.BytesMoved += Tally.BytesMoved;
			Milliseconds += Took;
			++Hours;
			if (Hours > SettleHours)
			{
				Busiest = std::max(Busiest, Tally.Work());
				Slowest = std::max(Slowest, Took);
			}
		}

		FTally Total;
		std::uint64_t Busiest = 0;
		double Milliseconds = 0.0;
		double Slowest = 0.0;
		int Hours = 0;
		int SettleHours = HoursToSettle;
	};

	struct FPart
	{
		double Did = 0.0;
		void GetReady(FMinute) {}
	};

	template <typename TPart>
	int Play(TPart&& Part, int Days, FMeter& Meter)
	{
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			Part.GetReady(Now);
			Meter.Hour([&Part, Now] { Part.PlayHour(Now); });
		}
		return static_cast<int>(Part.Did);
	}

	std::string DataFolder() { return std::string(std::getenv("SIM_REPO_ROOT")) + "/Data"; }
	int HourAt(FMinute Minute) { return HeatSim::HourOfDay(Minute); }

#include "ShopSpeed.h"

	// ----- selling: the whole town texts, knocks, haggles and remembers

	// The town of the long game, cut or repeated until it has exactly this many customers.
	EconomySim::FSetup TownOf(const FWorld& World, int Size)
	{
		EconomySim::FSetup Setup = World.Selling.Setup;
		const size_t Town = Setup.Customers.size();
		while (Setup.Customers.size() < static_cast<size_t>(Size))
		{
			EconomySim::FCustomer Another = Setup.Customers[Setup.Customers.size() - Town];
			Another.Name += "_again";
			Another.ReferredBy += Another.ReferredBy >= 0 ? static_cast<int>(Town) : 0;
			Setup.Customers.push_back(Another);
		}
		Setup.Customers.resize(static_cast<size_t>(Size));
		return Setup;
	}

	// A seller who says yes to everyone and is always home, so nobody in town stays away.
	struct FSeller : FPart
	{
		const EconomySim::FSetup Setup;
		EconomySim::FEconomy Economy;
		EconomySim::FEvents Events;  // this hour's
		EconomySim::FEvents Answers; // what the seller's own answers led to
		std::vector<int> AtDoor;
		FDice Dice{ 11 };

		FSeller(const FWorld& World, int Size) : Setup(TownOf(World, Size))
		{
			Economy = EconomySim::NewEconomy(Setup, FirstMorning, 1, Events);
			// Nine in ten already know you. Somebody still has to send the rest.
			for (size_t Index = 0; Index < Economy.Regulars.size(); ++Index)
			{
				Economy.Regulars[Index].bIntroduced = Index % 10 != 9;
			}
		}

		void PlayHour(FMinute Now)
		{
			Events.clear();
			Answers.clear();
			EconomySim::AdvanceTo(Economy, Setup, Now, Events);
			for (const EconomySim::FEvent& Event : Events)
			{
				if (Event.Type == EconomySim::EEventType::OrderTexted)
				{
					EconomySim::AnswerOrder(Economy, Setup, Event.OrderId, !Dice.Roll(0.02), Answers);
				}
			}
			AtDoor.clear();
			for (const EconomySim::FOrder& Order : Economy.Orders)
			{
				if (Order.Status == EconomySim::EOrderStatus::AtDoor)
				{
					AtDoor.push_back(Order.Id);
				}
			}
			for (const int Id : AtDoor)
			{
				Serve(Id);
			}
		}

		void Serve(int Id)
		{
			const EconomySim::FOrder* Order = EconomySim::FindOrder(Economy, Id);
			if (Order == nullptr || !EconomySim::AnswerDoor(Economy, Setup, Id, Answers))
			{
				return;
			}
			EconomySim::FBag Bag;
			Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Order->Package)].Grams * (Dice.Roll(0.1) ? 0.9f : 1.f);
			Bag.Grade = static_cast<PlantSim::EGrade>(1 + Dice.Below(3));
			Bag.Safety = Dice.Roll(0.01) ? 5.f : 100.f;
			if (Dice.Roll(0.1))
			{
				EconomySim::FBag Sample = Bag;
				Sample.Grams = 0.5f;
				EconomySim::GiveSample(Economy, Setup, Id, Sample, Answers);
			}
			EconomySim::EOfferResult Result = EconomySim::OfferBag(Economy, Setup, Id, Bag, Answers);
			if (Result == EconomySim::EOfferResult::Haggling)
			{
				Result = EconomySim::AnswerHaggle(Economy, Setup, Id, Dice.Roll(0.5) ? EconomySim::EHaggleAnswer::MeetInMiddle : EconomySim::EHaggleAnswer::Hold, Answers);
			}
			Did += Result == EconomySim::EOfferResult::Sold ? 1 : 0;
		}
	};

	// ----- the rival crew: hears every sale and visit in the same town

	struct FRivalCrew : FPart
	{
		const RivalSim::FData& Data = SimTest::SaveTables().Rivals.Data;
		FSeller& Seller;
		RivalSim::FResidents Residents;
		RivalSim::FRivals Rivals = RivalSim::NewRivals(Data, 3, FirstMorning);
		RivalSim::FEvents Happened;

		explicit FRivalCrew(FSeller& InSeller) : Seller(InSeller), Residents(Seller.Setup.Customers.size())
		{
			for (size_t Index = 0; Index < Residents.size(); ++Index)
			{
				// The street model asks about each regular by name, so everyone here has one.
				Residents[Index] = { static_cast<int>(Index) % (Data.BlockCount + 1) - 1, true };
			}
			RivalSim::TakeNewCustomers(Rivals, Data, true);
		}

		void GetReady(FMinute Now) { Seller.PlayHour(Now); }

		void PlayHour(FMinute)
		{
			Happened.clear();
			RivalSim::HearSales(Rivals, Data, Seller.Economy, Seller.Setup, Residents, Seller.Events, Happened);
			RivalSim::HearSales(Rivals, Data, Seller.Economy, Seller.Setup, Residents, Seller.Answers, Happened);
			RivalSim::AdvanceTo(Rivals, Data, RivalSim::LookAround(Seller.Economy, Seller.Setup, Residents, 1), Seller.Economy.Minute, Happened);
			RivalSim::TellRegulars(Seller.Economy, Seller.Setup, Happened);
			for (int Block = 0; Block < Data.BlockCount; ++Block) // the notebook's page
			{
				RivalSim::BlockPage(Rivals, Data, Block);
			}
			Did += static_cast<double>(Happened.size());
		}
	};

	// ----- crew: shifts, paydays, thefts and people who talk

	struct FCrewAtWork : FPart
	{
		CrewSim::FData Data;
		int Size;
		CrewSim::FCrew Crew;
		CrewSim::FEvents Events;
		CrewSim::FSignals Signals;
		FDice Dice{ 13 };

		FCrewAtWork(const FWorld& World, int InSize) : Data(World.Crew.Data), Size(InSize)
		{
			Data.Rules.MaxCrew = std::min(Size, CrewSim::MaxWorkers / 2);
			Crew = CrewSim::NewCrew(Data, 5, FirstMorning);
			Crew.PolicePressure = 0.2f;
		}

		void PlayHour(FMinute Now)
		{
			Events.clear();
			Signals.clear();
			CrewSim::AdvanceTo(Crew, Data, Now, Events, Signals);
			for (const CrewSim::FEvent& Event : Events)
			{
				Did += Event.Type == CrewSim::EEvent::ShiftDone ? 1 : 0;
			}
			if (HourAt(Now) == 20)
			{
				SpendEvening();
			}
		}

		// Everyone is paid, somebody is counted, and whoever left is replaced.
		void SpendEvening()
		{
			for (const CrewSim::FWorker& Worker : Crew.Workers)
			{
				FCents Paid = 0;
				FCents Tax = 0;
				if (Worker.Status == CrewSim::EStatus::Working && Worker.Due > 0)
				{
					CrewSim::Pay(Crew, Data, Worker.Id, Worker.Due, CrewSim::EPay::Cash, Paid, Tax);
				}
			}
			CrewSim::CountStock(Crew, Data, Crew.Workers[Dice.Below(CrewSim::MaxWorkers)].Id);
			for (int Try = 0; Try < 4 && CrewSim::CrewSize(Crew) < Size; ++Try)
			{
				const int Row = Dice.Below(Data.HireCount);
				int Hired = 0;
				CrewSim::Hire(Crew, Data, Row, 1, 40 + static_cast<std::uint32_t>(Dice.Below(8)), CrewSim::PayToStart(Data, Row), Hired);
			}
		}
	};

	// ----- heat: every place has its own, with callers all evening

	struct FHotPlaces : FPart
	{
		const HeatSim::FData& Data;
		std::vector<HeatSim::FHeat> Places;
		HeatSim::FHourConditions Conditions;

		FHotPlaces(const FWorld& World, int Size) : Data(World.Heat.Data)
		{
			for (int Place = 0; Place < Size; ++Place)
			{
				Places.push_back(HeatSim::NewHeat(Data, static_cast<std::uint64_t>(Place) + 1));
			}
			Conditions.SmellInHallway = 2.f;
			Conditions.LightLeak = 0.2f;
			Conditions.NoiseDb = 60.f;
		}

		void PlayHour(FMinute Now)
		{
			const int Callers = HourAt(Now) >= 16 ? 2 : 0;
			for (HeatSim::FHeat& Heat : Places)
			{
				HeatSim::AdvanceGameHour(Heat, Data, Conditions);
				for (int Caller = 0; Caller < Callers; ++Caller)
				{
					Did += static_cast<double>(HeatSim::RecordVisitor(Heat, Data, false));
					Did += static_cast<double>(HeatSim::RecordSale(Heat, Data, false));
				}
				HeatSim::Breakdown(Heat, Data); // the notebook's page
			}
		}
	};

	// ----- the case file: police hear from every place, the bank and the crew

	struct FPoliceWork : FPart
	{
		struct FPlaceHeat
		{
			float Added[HeatSim::EventCount] = {};
			float Seen[HeatSim::EventCount] = {};
		};

		const CaseSim::FData& Data;
		std::vector<FPlaceHeat> Places;
		CaseSim::FCase Case;
		FDice Dice{ 17 };
		int Hour = 0;
		LaunderingSim::FSignal Money;
		CrewSim::FSignal Crew;
		int Watched = 0;

		FPoliceWork(const FWorld& World, int Size)
			: Data(World.Police.Data), Places(static_cast<size_t>(Size)), Case(CaseSim::NewCase(Data, 7, { CaseSim::ELinkKind::Person, 1 }, Address(0), FirstMorning)) {}

		static CaseSim::FLink Address(int Place) { return { CaseSim::ELinkKind::Place, 10 + static_cast<std::uint32_t>(Place) }; }

		void GetReady(FMinute)
		{
			++Hour;
			const int Size = static_cast<int>(Places.size());
			for (FPlaceHeat& Place : Places)
			{
				Place.Added[Dice.Below(HeatSim::EventCount)] += 0.3f;
			}
			Money.Signal = static_cast<LaunderingSim::ESignal>(Dice.Below(LaunderingSim::SignalCount));
			Money.Minute = Case.Minute;
			Money.AmountCents = Usd(500.0 + 100.0 * Dice.Below(100));
			Crew.Signal = static_cast<CrewSim::ESignal>(Dice.Below(CrewSim::SignalCount));
			Crew.Minute = Case.Minute;
			Crew.Size = 0.3f;
			Crew.Worker = 1 + Dice.Below(12);
			Crew.Post = 10 + static_cast<std::uint32_t>(Dice.Below(Size));
			Crew.Met = 1;
			Watched = Dice.Below(Size);
		}

		void PlayHour(FMinute)
		{
			using namespace CaseSim;
			for (size_t Place = 0; Place < Places.size(); ++Place)
			{
				// The case remembers what it has seen of one address: hand it each address's own.
				FPlaceHeat& Here = Places[Place];
				std::copy(std::begin(Here.Seen), std::end(Here.Seen), std::begin(Case.HeatSeen));
				SyncHeat(Case, Data, Here.Added, Address(static_cast<int>(Place)));
				std::copy(std::begin(Case.HeatSeen), std::end(Case.HeatSeen), std::begin(Here.Seen));
			}
			// News of the bank and the crew, and a buy by an undercover officer: every four hours
			// for all the places in town, every three days for one.
			if (Hour % std::max(1, 76 / static_cast<int>(Places.size())) == 0)
			{
				Did += RecordMoneySignals(Case, Data, &Money, 1) > 0 ? 1 : 0;
				Did += RecordCrewSignals(Case, Data, &Crew, 1, 0) > 0 ? 1 : 0;
				Did += RecordUndercoverBuy(Case, Data, 3.5f, Usd(40.0), Address(Watched)) > 0 ? 1 : 0;
			}
			if (Hour % (7 * HoursPerDay) == 0)
			{
				SearchPlace(Address(Watched), EBasis::Consent); // somebody lets them in, once a week
			}
			const FHourReport Report = AdvanceGameHour(Case, Data);
			if (Report.bServeWarrant && Report.ServeType == EWarrant::Search)
			{
				SearchPlace(Report.ServePlace, EBasis::Warrant);
			}
			else if (Report.bServeWarrant)
			{
				Arrest(Case, Data);
			}
			Breakdown(Case, Data); // the "what gave you away" screen
		}

		void SearchPlace(CaseSim::FLink Place, CaseSim::EBasis Basis)
		{
			CaseSim::FSearch Search;
			Search.Basis = Basis;
			Search.Place = Place;
			Search.ProductGrams = 200.f;
			Search.CashCents = Usd(4000.0);
			Search.bPackagingFound = true;
			CaseSim::ResolveSearch(Case, Data, Search);
		}
	};

	// ----- fronts: customers at every till, cash through the books, deposits

	struct FShops : FPart
	{
		const LaunderingSim::FSetup& Setup;
		int Size;
		LaunderingSim::FMoney Money;
		LaunderingSim::FSignals Signals;
		LaunderingSim::FEvents Events;

		FShops(const FWorld& World, int InSize) : Setup(World.Money.Setup), Size(InSize), Money(LaunderingSim::NewMoney(Setup, FirstMorning))
		{
			Money.Bank = Usd(100000.0 * Size);
			for (int Front = 0; Front < Size; ++Front)
			{
				int Bought = -1;
				LaunderingSim::BuyFront(Money, Setup, 0, Bought);
			}
		}

		void PlayHour(FMinute Now)
		{
			using namespace LaunderingSim;
			const int Clock = HourAt(Now);
			Signals.clear();
			Events.clear();
			AdvanceTo(Money, Setup, Now, Signals, Events);
			for (const FEvent& Event : Events)
			{
				Did += Event.Type == EEventType::BooksClosed ? 1 : 0;
			}
			for (int Front = 0; Front < Size; ++Front)
			{
				// About 300 visits a week (docs/design/fronts.md): three an hour while it's open.
				for (int Visit = 0; Visit < 3 && Clock >= 8 && Clock < 22; ++Visit)
				{
					RecordRealSales(Money, Setup, Front, Usd(8.0));
				}
				if (Clock == 21)
				{
					BuySupplies(Money, Setup, Front, Usd(20.0));
					PutCashThroughTill(Money, Setup, Front, Usd(80.0));
					DepositCash(Money, Setup, Usd(60.0), Signals);
				}
				FrontLimit(Money, Setup, Front); // the ledger screen
			}
			if (Clock == 12)
			{
				PayCash(Money, Setup, { Usd(200.0), 1, true, true }, Signals);
			}
			CoverMeter(Money, Setup);
		}
	};

	// ----- places: every one in the table rented or bought, with its bills

	struct FAddresses : FPart
	{
		PropertySim::FData Data = SimTest::SaveTables().Property.Data;
		PropertySim::FProperty Property;
		PropertySim::FEvents Events;

		explicit FAddresses(int Size)
		{
			using namespace PropertySim;
			for (FPlaceRow& Row : Data.Places)
			{
				// The later releases' places and the shops as well, which can't be had here yet.
				if (!Row.bActive || (!Row.Rent.bActive && !Row.Buy.bActive && !Row.BuyCash.bActive))
				{
					Row.bActive = true;
					Row.Rent.bActive = true;
					Row.RentPerWeek = std::max(Row.RentPerWeek, Usd(200.0));
				}
			}
			FStanding Standing;
			Standing.Customers = 1000;
			Standing.Contacts = static_cast<std::uint8_t>(Bit(EContact::Realtor) | Bit(EContact::Electrician) | Bit(EContact::OldCook));
			Standing.Engineering = 100;
			Property = NewProperty(Data, FirstMorning);
			for (int Row = 0; Row < std::min(Size, static_cast<int>(Data.Places.size())); ++Row)
			{
				FQuote Price;
				for (const EDeal Deal : { EDeal::Buy, EDeal::BuyCash, EDeal::Rent })
				{
					if (Take(Property, Data, Standing, Row, Deal, Price) == EResult::Done)
					{
						break;
					}
				}
				for (int Room = 0; Room < RoomCount; ++Room)
				{
					Fit(Property, Data, Standing, Row, static_cast<ERoom>(Room), true, Price);
				}
			}
		}

		void PlayHour(FMinute Now)
		{
			using namespace PropertySim;
			Events.clear();
			AdvanceTo(Property, Data, Now, Events);
			RecordPay(Property, Data, Usd(100.0));
			for (const FPlace& Place : Property.Places) // the notebook's page of places
			{
				Gives(Property, Data, Place.Row);
				BillPerWeek(Property, Data, Place.Row);
				DaysLate(Property, Data, Place.Row);
			}
			if (HourAt(Now) == 20)
			{
				for (const FPlace& Place : Property.Places)
				{
					FCents Taken = 0;
					Pay(Property, Data, Place.Row, Usd(1000000.0), Taken);
					Did += Taken > 0 ? 1 : 0;
				}
			}
		}
	};

	// ----- the road: four players share the orders of a full evening

	struct FDrivers : FPart
	{
		const RoadSim::FData& Data;
		int Orders;
		int Answers[3];
		RoadSim::FRoad Road = RoadSim::NewRoad(Data, 19, FirstMorning);
		std::vector<int> Cars;
		RoadSim::FEvents Events;
		FDice Dice{ 23 };
		int NextOrder = 1;

		FDrivers(const FWorld& World, int Size)
			: Data(World.Road.Data), Orders(std::min(Size, RoadSim::MaxDeliveries)),
			  Answers{ World.Road.AnswerRow("Why_NameIt"), World.Road.AnswerRow("Where_Home"), World.Road.AnswerRow("Look_No") }
		{
			for (int Index = 0; Index < RoadSim::MaxVehicles; ++Index)
			{
				int Bought = 0;
				RoadSim::AddVehicle(Road, Data, Index % RoadSim::MaxPlayers, Index % static_cast<int>(World.Road.VehicleNames.size()), Bought);
				Cars.push_back(Bought);
			}
		}

		void PlayHour(FMinute Now)
		{
			Events.clear();
			RoadSim::AdvanceTo(Road, Data, std::max(Now, Road.Minute), Events);
			if (HourAt(Now) == 18)
			{
				DriveOut();
			}
		}

		void DriveOut()
		{
			using namespace RoadSim;
			const int First = NextOrder;
			for (int Index = 0; Index < Orders; ++Index)
			{
				AddDelivery(Road, Data, NextOrder++, Index, static_cast<std::uint32_t>(Index), Road.Minute, 6.f);
			}
			for (int Player = 0; Player < MaxPlayers; ++Player)
			{
				LeaveHome(Road, Data, Player);
			}
			for (int Order = First; Order < NextOrder; ++Order)
			{
				const int Player = Order % MaxPlayers;
				const int Car = Cars[static_cast<size_t>(Order % MaxVehicles)];
				Drive(Road, Data, Player, Car, 400.f, Events);
				AdvanceTo(Road, Data, Road.Minute + 2, Events);
				FSeen Seen;
				Seen.Vehicle = Car;
				Seen.bSpeeding = Dice.Roll(0.2);
				if (MeetPatrol(Road, Data, Player, Seen))
				{
					Talk(Player);
				}
				const EArrival Arrival = HandOver(Road, Data, Player, Order);
				Did += Arrival == EArrival::OnTime || Arrival == EArrival::Late ? 1 : 0;
			}
			for (int Player = 0; Player < MaxPlayers; ++Player)
			{
				ComeHome(Road, Data, Player, false);
			}
			for (const int Car : Cars)
			{
				for (const EReason What : { EReason::ExpiredTag, EReason::BrokenTailLight, EReason::BrokenHeadlight })
				{
					FCents Cost = 0;
					int Took = 0;
					Fix(Road, Data, Dice.Below(MaxPlayers), Car, What, Cost, Took);
				}
			}
		}

		void Talk(int Player)
		{
			using namespace RoadSim;
			FLoad Load;
			Load.At[static_cast<int>(EPlace::Trunk)].ProofGrams = 7.f;
			FStopEnd End;
			OfficerArrives(Road, Data, Player, Load, false, End);
			for (int Question = 0; !End.bOver && Question < QuestionCount; ++Question)
			{
				const FStop& Stop = Road.Travelers[Player].Stop;
				Answer(Road, Data, Player, Answers[static_cast<int>(Stop.Step) - static_cast<int>(EStep::Why)], Stop.Reason, 3, End);
			}
		}
	};

	// ----- plants: a warehouse with every pot in one room

	struct FPot
	{
		PlantSim::FPlant Plant;
		PlantSim::FPlantTroubles Troubles;
		PlantSim::FPlantGenes Genes;
		PlantSim::FStrain Strain;
		PlantSim::FBatch Batch; // the last crop, drying and then curing
		bool bBatch = false;
	};

	struct FGarden : FPart
	{
		std::string Data = DataFolder();
		const PlantSim::FRules& Rules;
		SimTest::FGrowRoomData RoomRows = SimTest::LoadGrowRoomData(Data + "/Growing");
		SimTest::FGeneticsData Breeding;
		PlantSim::FRoomRules RoomRules = RoomRows.Room("Standard");
		PlantSim::FProblemRules Problems = PlantSim::PlayedProblems(RoomRows.Troubles, 5);
		PlantSim::FGrowRoom Room = PlantSim::NewGrowRoom(RoomRules, Problems);
		std::vector<FPot> Pots;
		std::vector<PlantSim::FRoomPot> InRoom;
		PlantSim::FLamp Lamp;
		std::uint64_t NextSeed = 1;

		FGarden(const FWorld& World, int Size)
			: Rules(*World.PlantRules), Breeding(SimTest::LoadGeneticsData(Data, World.Plants)), Pots(static_cast<size_t>(Size)), Lamp(World.BigLamp)
		{
			for (FPot& Pot : Pots)
			{
				Sow(Pot);
			}
		}

		void Sow(FPot& Pot)
		{
			const char* const Lines[] = { "ShortNotice", "RentParty" };
			const PlantSim::FGeneticsRules& Genetics = Breeding.RulesRow(Breeding.RulesOrder.back());
			Pot.Plant = PlantSim::NewPlant(Rules);
			Pot.Troubles = PlantSim::NewTroubles(RoomRules);
			Pot.Genes = PlantSim::SeedFromStrain(Breeding.Line(Lines[NextSeed % 2]), Genetics, PlantSim::SeedIdFor(NextSeed, 0));
			Pot.Strain = PlantSim::Express(Pot.Genes, Genetics);
			++NextSeed;
		}

		void PlayHour(FMinute Now)
		{
			PlantSim::FRoomGear Gear;
			Gear.bLampOn = HourAt(Now) < 12;
			Gear.LampWatts = 200.f * static_cast<float>(Pots.size());
			Gear.CoolingWatts = Gear.LampWatts;
			Gear.Airflow = 1.f;
			InRoom.clear();
			for (FPot& Pot : Pots)
			{
				PlantSim::FRoomPot Entry;
				Entry.Plant = &Pot.Plant;
				Entry.Troubles = &Pot.Troubles;
				Entry.Strain = &Pot.Strain;
				Entry.Light = PlantSim::LightAtCanopy(Lamp, Gear.bLampOn, Lamp.BestDistanceCm);
				InRoom.push_back(Entry);
			}
			PlantSim::AdvanceGrowRoom(Room, InRoom.data(), static_cast<int>(InRoom.size()), Gear, Rules, RoomRules, Problems);
			for (FPot& Pot : Pots)
			{
				if (Pot.Plant.Water < 0.4f)
				{
					PlantSim::WaterPot(Pot.Plant, Pot.Troubles, Rules, RoomRules, 0.5f, 100.f);
				}
				if (Pot.Plant.Feed < 0.5f)
				{
					PlantSim::FeedPot(Pot.Plant, Pot.Troubles, RoomRules, 0.3f);
				}
				PlantSim::LookOf(Pot.Plant, Pot.Strain, Rules); // what every player sees
				PlantSim::SignsOf(Pot.Troubles, Problems);
				PlantSim::SmellOf(Pot.Plant, Pot.Strain, Rules);
				if (Pot.bBatch)
				{
					Dry(Pot);
				}
				if (Pot.Plant.FlowerProgress >= 1.f || Pot.Plant.Health <= 0.f)
				{
					Pot.bBatch = PlantSim::HarvestFromRoom(Pot.Plant, Pot.Troubles, Pot.Strain, Rules, RoomRules, Problems, 0.8f, Pot.Batch) || Pot.bBatch;
					Did += Pot.Plant.Health > 0.f ? 1 : 0;
					Sow(Pot);
				}
			}
		}

		void Dry(FPot& Pot)
		{
			PlantSim::AdvanceBatchInRoom(Pot.Batch, Room.Air, Rules, RoomRules, 1.f);
			if (Pot.Batch.Stage == PlantSim::EBatchStage::Drying && Pot.Batch.DryProgress >= 1.f)
			{
				PlantSim::MoveToJar(Pot.Batch, Rules);
			}
			PlantSim::GradeBatch(Pot.Batch, Rules);
		}
	};

	// ----- the hallway: everyone who is around, minute by minute, on a busy evening

	struct FCallersAtDoor : FPart
	{
		const SimTest::FHallwayData Loaded = SimTest::LoadHallwayData(DataFolder(), "FullDemo");
		const HallwaySim::FSetup& Setup = Loaded.Setup;
		FSeller Seller;
		std::vector<HallwaySim::FCaller> Waiting;
		const std::vector<int> Done;

		FCallersAtDoor(const FWorld& World, int Size) : Seller(World, Size) {}

		void GetReady(FMinute Now)
		{
			if (Now > FirstMorning + MinutesPerHour)
			{
				Seller.PlayHour(Now - MinutesPerHour); // who answers the door after the callers have waited
			}
		}

		void PlayHour(FMinute Now)
		{
			using namespace HallwaySim;
			Waiting = CallersFromOrders(Setup, Seller.Economy, Seller.Setup, MinutesPerHour);
			Did += static_cast<double>(Waiting.size());
			if (HourAt(Now) == 0)
			{
				PlanDay(Setup, DayOf(Now), 2, 29);
				PlanVisits(Setup, ECause::StoryDay, Now, EMood::Friendly, 29);
			}
			for (int Minute = 0; Minute < MinutesPerHour; ++Minute)
			{
				const FMinute At = Now - MinutesPerHour + Minute;
				AtTheDoor(Waiting, At);
				for (size_t Caller = 0; Caller < Waiting.size(); ++Caller)
				{
					WaitsWhere(Setup, Waiting, static_cast<int>(Caller), At);
				}
				for (int Person = 0; Person < static_cast<int>(Setup.People.size()); ++Person)
				{
					FScene Scene;
					Scene.WaitedMinutes = static_cast<float>(Minute);
					Scene.Smell = 3.f;
					React(Setup, Person, WhereIs(Setup, Person, At, 2, 29), Scene, Done);
				}
			}
			for (const FCaller& Caller : Waiting)
			{
				PlanKnocks(Setup, Caller.Person, Caller.VisitMinute, Caller.VisitMinute + 30, 900.0);
			}
		}
	};

	// ----- the save: everything above, written every hour, tidied every night

	class FMemoryFiles : public SaveSim::IStorage
	{
	public:
		bool Exists(const std::string& Name) override { return Files.count(Name) > 0; }
		bool Read(const std::string& Name, SaveSim::FBytes& Out) override
		{
			const auto Found = Files.find(Name);
			if (Found == Files.end())
			{
				return false;
			}
			Out = Found->second;
			return true;
		}
		bool Write(const std::string& Name, const SaveSim::FBytes& Bytes) override
		{
			Files[Name] = Bytes;
			return true;
		}
		bool Append(const std::string& Name, const SaveSim::FBytes& Bytes) override
		{
			SaveSim::FBytes& File = Files[Name];
			File.insert(File.end(), Bytes.begin(), Bytes.end());
			return true;
		}
		bool Rename(const std::string& From, const std::string& To) override
		{
			Files[To] = std::move(Files[From]);
			Files.erase(From);
			return true;
		}
		bool Remove(const std::string& Name) override
		{
			Files.erase(Name);
			return true;
		}

	private:
		std::map<std::string, SaveSim::FBytes> Files;
	};

	// The whole game at the size the parts above have. Everything it saves is in here: what has
	// a part above as that part left it, a full warehouse's stock (StockUp), and the rest as the
	// examples the save's own tests use (EverySection in SaveExamples.h), so a new kind of section
	// is written and read here as well.
	struct FRun
	{
		static constexpr int WeeksBefore = 2;

		const SimTest::FSaveTables& Tables = SimTest::SaveTables();
		const std::set<std::uint16_t> Played = { SaveSim::Section::Clock, SaveSim::Section::Plant, SaveSim::Section::Heat, SaveSim::Section::Bank,
			SaveSim::Section::Case, SaveSim::Section::Crew, SaveSim::Section::Road, SaveSim::Section::Rivals, SaveSim::Section::Property,
			SaveSim::Section::Batch, SaveSim::Section::Supplies, SaveSim::Section::Bags, SaveSim::Section::Stash, SaveSim::Section::Bricks, SaveSim::Section::Fronts };
		FSeller Seller;
		FGarden Garden;
		FRivalCrew Rivals{ Seller };
		FCrewAtWork Crew;
		FHotPlaces Hot;
		FPoliceWork Police;
		FShops Shops;
		FShopFronts Counters; // the same eight businesses run as shops, for their part of the save
		FAddresses Addresses;
		FDrivers Drivers;
		SaveSim::FRoadNames RoadNames;
		SaveSim::FRivalNames RivalNames;
		SaveSim::FPlantSave Pot;
		FMemoryFiles Files;
		SaveSim::FSaveStore Store{ Files, "Run" };
		FMinute Clock = FirstMorning;

		std::vector<PlantSim::FBatch> Jars; // what StockUp puts by
		SaveSim::FBagsSave Shelf;
		SaveSim::FStashSave Stash;
		SaveSim::FSuppliesSave Supplies;
		CashSim::FBricks Bricks;

		// A save grows with its plants and its customers alike: three customers for every pot.
		FRun(const FWorld& World, int Size)
			: Seller(World, 3 * Size), Garden(World, Size), Crew(World, 12), Hot(World, 19), Police(World, 19), Shops(World, 8), Counters(World, 8), Addresses(19), Drivers(World, 48)
		{
			RoadNames.Vehicles = World.Road.VehicleNames;
			RivalNames.Blocks = Tables.Rivals.BlockNames;
			for (const EconomySim::FCustomer& Customer : Seller.Setup.Customers)
			{
				RoadNames.Customers.push_back(Customer.Name);
			}
			RivalNames.Customers = RoadNames.Customers;
			Pot.bHasPlant = true;
			Pot.StrainRow = "ShortNotice";
			Pot.RulesRow = "Standard";
			Store.Load(&SaveSim::CheckVersions);
			while (Clock < FirstMorning + WeeksBefore * 7 * HoursPerDay * MinutesPerHour)
			{
				PlayHour(Clock + MinutesPerHour);
			}
			StockUp();
		}

		// Stocks the warehouse as a grower who has been at it a while would, one harvest at each
		// stage, every crop its strain's full yield (DT_PlantStrains MaxDryYieldGrams):
		//   - the last one is in the pots' batches, half on the line and half cured
		//   - the one before is in 1 L jars (DT_Equipment Jars_Cure: CureCapacityGrams 170 in six)
		//   - the one before that is bagged in eighths (DT_PackageSizes) in Baggies_100: the floorboard
		//     stash full (Stash_Floorboard, 4 L at DT_StashRules LitersPer100Grams 1), the shelf the rest
		// And the jar's cash all banded (Band_Cash, $100 a brick), every seed and every supply.
		void StockUp()
		{
			const std::string Data = DataFolder();
			std::vector<std::string> Problems;
			const SimTest::FTextRows Equipment = SimTest::ReadTextRows(Data + "/Growing/DT_Equipment.csv", Problems);
			const SimTest::FStashDataLoad Floor = SimTest::LoadStashData(Data, "FullGame");
			Problems.insert(Problems.end(), Floor.Problems.begin(), Floor.Problems.end());
			const float PerJar = SimTest::FCraftData::Number(Equipment, "Jars_Cure", "EffectAmount")
				/ SimTest::FCraftData::Number(Equipment, "Jars_Cure", "SizeLiters");
			float Eighth = 0.f;
			for (const EconomySim::FPackageSize& Package : Seller.Setup.PackageSizes)
			{
				Eighth = Package.Name == "Eighth" ? Package.Grams : Eighth;
			}
			const CashSim::FCents Brick = Floor.Data.Bricks.BrickCash;
			if (!Problems.empty() || !(PerJar > 0.f) || !(Eighth > 0.f) || Brick <= 0)
			{
				std::fprintf(stderr, "The tables don't say how much a warehouse holds. %s\n", Problems.empty() ? "" : Problems.front().c_str());
				std::exit(1);
			}

			Stash.Stash.bBuilt = true;
			Stash.Stash.Finish = 0.75f;
			Stash.Stash.BuiltAtMinute = FirstMorning;
			CraftSim::FBag Bag;
			Bag.TrueGrams = Bag.ShownGrams = Bag.TargetGrams = Eighth;
			Bag.SmellReductionPercent = SimTest::FCraftData::Number(Equipment, "Baggies_100", "SmellReductionPercent");
			const auto Keep = [this](PlantSim::FBatch Batch, int Hours)
			{
				for (int Hour = 0; Hour < Hours; ++Hour)
				{
					PlantSim::AdvanceBatchGameHour(Batch, Garden.Rules, 1.f);
				}
				return Batch;
			};
			for (size_t Index = 0; Index < Garden.Pots.size(); ++Index)
			{
				FPot& Each = Garden.Pots[Index];
				PlantSim::FPlant Ripe = Each.Plant;
				Ripe.Stage = PlantSim::EStage::Ripe;
				Ripe.FlowerProgress = 1.f;
				Ripe.BudGrams = Each.Strain.MaxDryYieldGrams;
				PlantSim::FBatch Cut;
				PlantSim::Harvest(Ripe, Each.Strain, Garden.Rules, 0.8f, Cut);
				PlantSim::FBatch Cured = Cut;
				for (int Hour = 0; Hour < 30 * HoursPerDay && Cured.DryProgress < 1.f; ++Hour) // bounded, whatever the tables say
				{
					Cured = Keep(Cured, 1);
				}
				PlantSim::MoveToJar(Cured, Garden.Rules);
				Cured = Keep(Cured, 7 * HoursPerDay); // a week in the jar

				Each.Batch = Index < Garden.Pots.size() / 2 ? Keep(Cut, HoursPerDay) : Cured; // first half: a day on the line
				Each.bBatch = true;

				const int Full = static_cast<int>(std::ceil(PlantSim::WeightGrams(Cured) / PerJar));
				for (int Jar = 0; Jar < Full; ++Jar)
				{
					Jars.push_back(Cured);
					Jars.back().DryGrams = Cured.DryGrams / static_cast<float>(Full);
				}

				Bag.Quality = PlantSim::GradeBatch(Cured, Garden.Rules);
				Bag.Quality.WeightGrams = Eighth;
				for (int Left = static_cast<int>(PlantSim::WeightGrams(Cured) / Eighth); Left > 0; --Left)
				{
					int Id = 0;
					if (StashSim::PutBag(Stash.Stash, Floor.Data, Bag, Id) == StashSim::EResult::Done)
					{
						Stash.Labels[Id] = { SaveSim::FirstProductSaveKey, "Baggies_100" };
					}
					else
					{
						Shelf.Bags.push_back({ SaveSim::FirstProductSaveKey, "Baggies_100", Bag });
					}
				}
			}
			Bricks.assign(static_cast<size_t>(std::max<CashSim::FCents>(Seller.Economy.Cash, 0) / Brick), { Brick, 0.9f });
			for (const auto& [Strain, Line] : Garden.Breeding.Lines)
			{
				Supplies.Seeds[Strain] = static_cast<std::int32_t>(Garden.Pots.size()); // enough for the next planting
			}
			for (const auto& [Row, Cells] : Equipment)
			{
				if (SimTest::FCraftData::Text(Equipment, Row, "Kind") == "Consumable")
				{
					Supplies.Items[Row] = static_cast<std::int32_t>(SimTest::FCraftData::Number(Equipment, Row, "Uses"));
				}
			}
		}

		void PlayHour(FMinute Now)
		{
			const auto Hour = [Now](auto& Part)
			{
				Part.GetReady(Now);
				Part.PlayHour(Now);
			};
			Hour(Rivals); // and the seller, whose customers they are after
			Hour(Garden);
			Hour(Crew);
			Hour(Hot);
			Hour(Police);
			Hour(Shops);
			Hour(Counters);
			Hour(Addresses);
			Hour(Drivers);
			for (PlantSim::FBatch& Jar : Jars) // they cure on, as the pots' batches do in the garden
			{
				PlantSim::AdvanceBatchGameHour(Jar, Garden.Rules, 1.f);
			}
			Clock = Now;
		}

		void Write()
		{
			using namespace SaveSim;
			Store.Put(Section::Clock, "", WriteClock({ Clock }));
			for (size_t Index = 0; Index < Garden.Pots.size(); ++Index)
			{
				Pot.Plant = Garden.Pots[Index].Plant;
				Pot.Troubles = Garden.Pots[Index].Troubles;
				Pot.Genes = Garden.Pots[Index].Genes;
				Store.Put(Section::Plant, Key(Index), WritePlant(Pot));
				Store.Put(Section::Batch, Key(Index), WriteBatch({ Garden.Pots[Index].bBatch, Pot.RulesRow, Garden.Pots[Index].Batch }));
			}
			for (size_t Index = 0; Index < Jars.size(); ++Index)
			{
				Store.Put(Section::Batch, "Jar_" + std::to_string(Index), WriteBatch({ true, Pot.RulesRow, Jars[Index] }));
			}
			Store.Put(Section::Bags, "Shelf", WriteBags(Shelf));
			Store.Put(Section::Stash, FloorStashSaveKey, WriteStash(Stash));
			Store.Put(Section::Bricks, "Jar", WriteBricks(Bricks));
			Store.Put(Section::Supplies, "", WriteSupplies(Supplies));
			for (size_t Index = 0; Index < Hot.Places.size(); ++Index)
			{
				Store.Put(Section::Heat, Key(Index), WriteHeat({ "Demo", Hot.Places[Index] }, Tables.Heat.LevelNames));
			}
			Store.Apply(EconomyChanges(WriteEconomy(Seller.Economy, Seller.Setup)));
			Store.Put(Section::Crew, "", WriteCrew(Crew.Crew, Tables.Crew.HireNames));
			Store.Put(Section::Case, "", WriteCase(Police.Case));
			Store.Put(Section::Bank, "", WriteBank(Shops.Money, Shops.Setup));
			Store.Put(Section::Fronts, "", WriteFronts(Counters.Fronts, Tables.FrontNames));
			Store.Put(Section::Road, "", WriteRoad(Drivers.Road, RoadNames));
			Store.Put(Section::Rivals, "", WriteRivals(Rivals.Rivals, RivalNames));
			Store.Put(Section::Property, "", WriteProperty(Addresses.Property, Tables.Property.PlaceNames));
			SimTest::EverySection([this](const std::string& Name, std::uint16_t Kind, const auto& Example, auto&& WriteOne, auto&&)
			{
				if (Played.count(Kind) == 0)
				{
					Store.Put(Kind, Name, WriteOne(Example));
				}
			});
		}

		// The game opened again: the files, and then everything in them. Returns how many sections,
		// customers and things in stock came back, or 0 if one is missing, the stock is short or
		// the save isn't this hour's.
		// It gets a copy of the files: once a save is open a second time, the first can't write it.
		int Read(FMemoryFiles Copy)
		{
			using namespace SaveSim;
			FSaveStore Opened(Copy, "Run");
			Opened.Load(&CheckVersions);
			std::string Problem;
			int Back = 0;
			bool bAll = true;
			const auto Take = [&Opened, &Problem, &Back, &bAll](std::uint16_t Kind, const std::string& Name, auto Loaded, auto&& ReadOne)
			{
				const FSection* const Saved = Opened.Find(Kind, Name);
				bAll = Saved != nullptr && ReadOne(*Saved, Loaded, Problem) && bAll;
				++Back;
				return Loaded;
			};
			if (Take(Section::Clock, "", FClockSave{}, &ReadClock).GameMinutes != Clock)
			{
				return 0;
			}
			for (size_t Index = 0; Index < Garden.Pots.size(); ++Index)
			{
				Take(Section::Plant, Key(Index), FPlantSave{}, &ReadPlant);
				bAll = Take(Section::Batch, Key(Index), FBatchSave{}, &ReadBatch).bHasBatch && bAll;
			}
			for (size_t Index = 0; Index < Jars.size(); ++Index)
			{
				bAll = Take(Section::Batch, "Jar_" + std::to_string(Index), FBatchSave{}, &ReadBatch).bHasBatch && bAll;
			}
			const size_t Shelved = Take(Section::Bags, "Shelf", FBagsSave{}, &ReadBags).Bags.size();
			const size_t Stashed = Take(Section::Stash, FloorStashSaveKey, FStashSave{}, &ReadStash).Stash.Bags.size();
			const size_t Banded = Take(Section::Bricks, "Jar", CashSim::FBricks{}, &ReadBricks).size();
			const FSuppliesSave Had = Take(Section::Supplies, "", FSuppliesSave{}, &ReadSupplies);
			// No jars, bags or bricks at all would read back fine, and be a stop all the same.
			bAll = bAll && !Jars.empty() && Shelved > 0 && Shelved == Shelf.Bags.size() && Stashed > 0 && Stashed == Stash.Stash.Bags.size()
				&& Banded > 0 && Banded == Bricks.size() && !Had.Seeds.empty() && Had.Seeds == Supplies.Seeds && !Had.Items.empty() && Had.Items == Supplies.Items;
			Back += static_cast<int>(Shelved + Stashed + Banded + Had.Seeds.size() + Had.Items.size());
			const auto With = [](auto Function, const auto& Names)
			{
				return [Function, &Names](const FSection& Saved, auto& Out, std::string& Why) { return Function(Saved, Names, Out, Why); };
			};
			for (size_t Index = 0; Index < Hot.Places.size(); ++Index)
			{
				Take(Section::Heat, Key(Index), FHeatSave{}, With(&ReadHeat, Tables.Heat.LevelNames));
			}
			Take(Section::Crew, "", CrewSim::FCrew{}, With(&ReadCrew, Tables.Crew.HireNames));
			Take(Section::Case, "", CaseSim::FCase{}, &ReadCase);
			Take(Section::Bank, "", LaunderingSim::FMoney{}, With(&ReadBank, Shops.Setup));
			const size_t Shopped = Take(Section::Fronts, "", FrontSim::FFronts{}, With(&ReadFronts, Tables.FrontNames)).Shops.size();
			bAll = bAll && Shopped > 0 && Shopped == Counters.Fronts.Shops.size();
			Back += static_cast<int>(Shopped);
			Take(Section::Road, "", RoadSim::FRoad{}, With(&ReadRoad, RoadNames));
			Take(Section::Rivals, "", RivalSim::FRivals{}, With(&ReadRivals, RivalNames));
			Take(Section::Property, "", PropertySim::FProperty{}, With(&ReadProperty, Tables.Property.PlaceNames));
			SimTest::EverySection([this, &Take](const std::string& Name, std::uint16_t Kind, const auto& Example, auto&&, auto&& ReadOne)
			{
				if (Played.count(Kind) == 0)
				{
					Take(Kind, Name, std::remove_cvref_t<decltype(Example)>{}, ReadOne);
				}
			});
			EconomySim::FEvents Ignored;
			EconomySim::FEconomy Loaded = EconomySim::NewEconomy(Seller.Setup, FirstMorning, 1, Ignored);
			std::vector<std::string> Notes;
			const bool bRead = ReadEconomy(Opened.Find(Section::Money, ""), Opened.Find(Section::Orders, ""), Opened.Find(Section::Bills, ""),
				Opened.Find(Section::Regulars, ""), Seller.Setup, Loaded, Notes, Problem);
			// The customers read back are a whole town even with no section for them, so look for it.
			bAll = bAll && Opened.Find(Section::Regulars, "") != nullptr;
			return bAll && bRead ? Back + static_cast<int>(Loaded.Regulars.size()) : 0;
		}

		static std::string Key(size_t Index) { return "Place_" + std::to_string(Index); }
	};

	struct FSaving : FPart
	{
		FRun Run;

		FSaving(const FWorld& World, int Size) : Run(World, Size) {}

		void GetReady(FMinute)
		{
			// What the hour before this one wrote, as the game would find it.
			Did += HourAt(Run.Clock) == 6 ? Run.Read(Run.Files) : 0;
			Run.PlayHour(Run.Clock + MinutesPerHour);
		}

		void PlayHour(FMinute)
		{
			Run.Write();
			if (HourAt(Run.Clock) == 7) // the player has slept
			{
				Run.Store.Compact();
			}
		}
	};

	// ----- loading: the game closed every morning, before the save is tidied, and opened again

	int PlayLoad(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		FRun Run(World, Size);
		Meter.SettleHours = 0; // the town is two weeks old, and an hour here is one time it's opened
		int Back = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			Run.PlayHour(Run.Clock + MinutesPerHour);
			const int Clock = HourAt(Run.Clock);
			if (Clock % 6 == 0)
			{
				Run.Write(); // what the day changed is still in the journal, behind the snapshot
			}
			if (Clock == 6)
			{
				FMemoryFiles Copy = Run.Files;
				Meter.Hour([&] { Back += Run.Read(std::move(Copy)); });
				Run.Store.Compact();
			}
		}
		return Back;
	}

	struct FBenchmark
	{
		const char* Name;
		const char* Did; // what the number it returns counts
		int (*Play)(const FWorld& World, int Size, int Days, FMeter& Meter);
	};

	template <typename TPart>
	int PlayPart(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		return Play(TPart(World, Size), Days, Meter);
	}

	const FBenchmark Benchmarks[] = {
		{ "Selling", "sales", &PlayPart<FSeller> },
		{ "Rivals", "things the crew did", [](const FWorld& World, int Size, int Days, FMeter& Meter) { FSeller Seller(World, Size); return Play(FRivalCrew(Seller), Days, Meter); } },
		{ "Crew", "shifts", &PlayPart<FCrewAtWork> },
		{ "Heat", "points of heat", &PlayPart<FHotPlaces> },
		{ "Case", "reports", &PlayPart<FPoliceWork> },
		{ "Fronts", "weeks of books", &PlayPart<FShops> },
		{ "Shops", "customers served", &PlayPart<FShopFronts> },
		{ "Places", "bills paid", [](const FWorld&, int Size, int Days, FMeter& Meter) { return Play(FAddresses(Size), Days, Meter); } },
		{ "Road", "deliveries", &PlayPart<FDrivers> },
		{ "Plants", "harvests", &PlayPart<FGarden> },
		{ "Hallway", "callers", &PlayPart<FCallersAtDoor> },
		{ "Save", "sections, customers and stock read back", &PlayPart<FSaving> },
		{ "Load", "sections, customers and stock", &PlayLoad },
	};
}

int main(int ArgumentCount, char** Arguments)
{
	using namespace SimSpeed;
	const std::string Name = ArgumentCount > 1 ? Arguments[1] : "";
	if (Name == "list")
	{
		for (const FBenchmark& Benchmark : Benchmarks)
		{
			std::printf("%s\n", Benchmark.Name);
		}
		return 0;
	}
	const char* const Root = std::getenv("SIM_REPO_ROOT");
	const auto Found = std::find_if(std::begin(Benchmarks), std::end(Benchmarks), [&Name](const FBenchmark& Benchmark) { return Name == Benchmark.Name; });
	const int Size = ArgumentCount > 3 ? std::atoi(Arguments[2]) : 0;
	const int Days = ArgumentCount > 3 ? std::atoi(Arguments[3]) : 0;
	if (Root == nullptr || Found == std::end(Benchmarks) || Size < 1 || Days < 1)
	{
		std::fprintf(stderr, "Use: SIM_REPO_ROOT=<the repository> %s <benchmark> <size> <days>, or %s list\n", Arguments[0], Arguments[0]);
		return 2;
	}
	const FWorld World = LongGame::LoadWorld(Root, {});
	for (const std::string& Problem : World.Problems)
	{
		std::fprintf(stderr, "%s\n", Problem.c_str());
	}
	if (!World.Problems.empty())
	{
		return 1;
	}
	FMeter Meter;
	const int Did = Found->Play(World, Size, Days, Meter);
	std::printf("{\"work\": %llu, \"busiest\": %llu, \"steps\": %llu, \"allocations\": %llu, \"bytes\": %llu, \"did\": %d, \"what\": \"%s\", \"hours\": %d, \"ms\": %.3f, \"slowest\": %.3f}\n",
		static_cast<unsigned long long>(Meter.Total.Work()), static_cast<unsigned long long>(Meter.Busiest), static_cast<unsigned long long>(Meter.Total.Steps),
		static_cast<unsigned long long>(Meter.Total.Allocations), static_cast<unsigned long long>(Meter.Total.BytesMoved), Did, Found->Did, Meter.Hours,
		Meter.Milliseconds, Meter.Slowest);
	return 0;
}
