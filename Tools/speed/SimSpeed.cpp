// Plays each part of the simulation at the size the game grows to, and prints how much
// work it was. Tools/sim-speed.sh builds and runs it, and compares the work with
// Tools/speed/simulation.csv.
//
// Every benchmark plays a busy version of its part, an in-game hour at a time, because that
// is how the game's clock calls the models. Only the work inside FMeter::Hour is measured.
// Getting the world ready isn't.
//
// The same benchmark always does exactly the same work: every die is a seeded one, and
// nothing reads a clock except to print milliseconds.
//
// To add one, for a new model or a new thing the game has many of:
//   1. Write a function like the ones below and add it to Benchmarks at the bottom.
//   2. Add its row to Tools/speed/simulation.csv, with 0 for the three recorded numbers.
//   3. Run: bash Tools/sim-speed.sh --record <its name>
//
// Usage (the script does this for you):
//   SIM_REPO_ROOT=/path/to/repo ./sim-speed <benchmark> <size> <days>
//   ./sim-speed list

#include "StepCounter.h"

#include "../balance/LongGameWorld.h"

#include "GeneticsData.h"
#include "GrowRoomData.h"
#include "HallwayData.h"
#include "RivalData.h"
#include "SaveSamples.h"

#include "Hallway/HallwayEconomy.h"
#include "Property/PropertyModel.h"
#include "Rivals/RivalStreet.h"
#include "Saving/BankSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>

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

	// Adds up the work, hour by hour, and keeps the busiest hour: a single slow hour is a
	// stutter in the game, however little the whole day costs.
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
			Busiest = std::max(Busiest, Tally.Work());
			Milliseconds += Took;
			Slowest = std::max(Slowest, Took);
			++Hours;
		}

		FTally Total;
		std::uint64_t Busiest = 0;
		double Milliseconds = 0.0;
		double Slowest = 0.0;
		int Hours = 0;
	};

	std::string DataFolder() { return std::string(std::getenv("SIM_REPO_ROOT")) + "/Data"; }
	int HourAt(FMinute Minute) { return HeatSim::HourOfDay(Minute); }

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
	struct FSeller
	{
		const EconomySim::FSetup& Setup;
		EconomySim::FEconomy Economy;
		EconomySim::FEvents Events;  // this hour's
		EconomySim::FEvents Answers; // what the seller's own answers led to
		std::vector<int> AtDoor;
		FDice Dice{ 11 };
		int Sales = 0;

		explicit FSeller(const EconomySim::FSetup& InSetup) : Setup(InSetup)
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
			Sales += Result == EconomySim::EOfferResult::Sold ? 1 : 0;
		}
	};

	int PlaySelling(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		const EconomySim::FSetup Setup = TownOf(World, Size);
		FSeller Seller(Setup);
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			Meter.Hour([&] { Seller.PlayHour(FirstMorning + Hour * MinutesPerHour); });
		}
		return Seller.Sales;
	}

	// ----- the rival crew: hears every sale and visit in the same town

	int PlayRivals(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		const SimTest::FRivalDataLoad Loaded = SimTest::LoadRivalData(DataFolder(), "Stage3");
		const RivalSim::FData& Data = Loaded.Data;
		const EconomySim::FSetup Setup = TownOf(World, Size);
		FSeller Seller(Setup);
		RivalSim::FResidents Residents(Setup.Customers.size());
		for (size_t Index = 0; Index < Residents.size(); ++Index)
		{
			// The street model asks about each regular by name, so everyone here has one.
			Residents[Index] = { static_cast<int>(Index) % (Data.BlockCount + 1) - 1, true };
		}
		RivalSim::FRivals Rivals = RivalSim::NewRivals(Data, 3, FirstMorning);
		RivalSim::TakeNewCustomers(Rivals, Data, true);
		RivalSim::FEvents Happened;
		int Heard = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			Seller.PlayHour(FirstMorning + Hour * MinutesPerHour);
			Heard += static_cast<int>(Seller.Answers.size());
			Meter.Hour([&]
			{
				Happened.clear();
				RivalSim::HearSales(Rivals, Data, Seller.Economy, Setup, Residents, Seller.Events, Happened);
				RivalSim::HearSales(Rivals, Data, Seller.Economy, Setup, Residents, Seller.Answers, Happened);
				RivalSim::AdvanceTo(Rivals, Data, RivalSim::LookAround(Seller.Economy, Setup, Residents, 1), Seller.Economy.Minute, Happened);
				RivalSim::TellRegulars(Seller.Economy, Setup, Happened);
				for (int Block = 0; Block < Data.BlockCount; ++Block) // the notebook's page
				{
					RivalSim::BlockPage(Rivals, Data, Block);
				}
			});
		}
		return Heard;
	}

	// ----- crew: shifts, paydays, thefts and people who talk

	int PlayCrew(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		CrewSim::FData Data = World.Crew.Data;
		Data.Rules.MaxCrew = std::min(Size, CrewSim::MaxWorkers / 2);
		CrewSim::FCrew Crew = CrewSim::NewCrew(Data, 5, FirstMorning);
		Crew.PolicePressure = 0.2f;
		CrewSim::FEvents Events;
		CrewSim::FSignals Signals;
		FDice Dice{ 13 };
		int Shifts = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			Meter.Hour([&]
			{
				Events.clear();
				Signals.clear();
				CrewSim::AdvanceTo(Crew, Data, Now, Events, Signals);
				if (HourAt(Now) != 20)
				{
					return;
				}
				// The boss's evening: everyone is paid, somebody is counted, and whoever left is replaced.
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
			});
			for (const CrewSim::FEvent& Event : Events)
			{
				Shifts += Event.Type == CrewSim::EEvent::ShiftDone ? 1 : 0;
			}
		}
		return Shifts;
	}

	// ----- heat: every place has its own, with callers all evening

	int PlayHeat(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		const HeatSim::FData& Data = World.Heat.Data;
		std::vector<HeatSim::FHeat> Places;
		for (int Place = 0; Place < Size; ++Place)
		{
			Places.push_back(HeatSim::NewHeat(Data, static_cast<std::uint64_t>(Place) + 1));
		}
		HeatSim::FHourConditions Conditions;
		Conditions.SmellInHallway = 2.f;
		Conditions.LightLeak = 0.2f;
		Conditions.NoiseDb = 60.f;
		int Visits = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const int Callers = HourAt(FirstMorning + Hour * MinutesPerHour) >= 16 ? 2 : 0;
			Meter.Hour([&]
			{
				for (HeatSim::FHeat& Heat : Places)
				{
					HeatSim::AdvanceGameHour(Heat, Data, Conditions);
					for (int Caller = 0; Caller < Callers; ++Caller)
					{
						HeatSim::RecordVisitor(Heat, Data, false);
						HeatSim::RecordSale(Heat, Data, false);
						++Visits;
					}
					HeatSim::Breakdown(Heat, Data); // the notebook's page
				}
			});
		}
		return Visits;
	}

	// ----- the case file: police hear from every place, the bank and the crew

	int PlayCase(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		using namespace CaseSim;
		const FData& Data = World.Police.Data;
		const FLink Person{ ELinkKind::Person, 1 };
		const auto PlaceNumber = [](int Place) { return FLink{ ELinkKind::Place, 10 + static_cast<std::uint32_t>(Place) }; };
		FCase Case = NewCase(Data, 7, Person, PlaceNumber(0), FirstMorning);
		struct FPlaceHeat
		{
			float Added[HeatSim::EventCount] = {};
			float Seen[HeatSim::EventCount] = {};
		};
		std::vector<FPlaceHeat> Places(static_cast<size_t>(Size));
		FDice Dice{ 17 };
		int Reports = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			for (FPlaceHeat& Place : Places)
			{
				Place.Added[Dice.Below(HeatSim::EventCount)] += 0.3f;
			}
			LaunderingSim::FSignal Money;
			Money.Signal = static_cast<LaunderingSim::ESignal>(Dice.Below(LaunderingSim::SignalCount));
			Money.Minute = Case.Minute;
			Money.AmountCents = Usd(500.0 + 100.0 * Dice.Below(100));
			CrewSim::FSignal Crew;
			Crew.Signal = static_cast<CrewSim::ESignal>(Dice.Below(CrewSim::SignalCount));
			Crew.Minute = Case.Minute;
			Crew.Size = 0.3f;
			Crew.Worker = 1 + Dice.Below(12);
			Crew.Post = 10 + static_cast<std::uint32_t>(Dice.Below(Size));
			Crew.Met = 1;
			const bool bNews = Hour % 4 == 0;
			const int Watched = Dice.Below(Size);
			Meter.Hour([&]
			{
				for (int Place = 0; Place < Size; ++Place)
				{
					// The case remembers what it has seen of one address: hand it each address's own.
					FPlaceHeat& Here = Places[static_cast<size_t>(Place)];
					std::copy(std::begin(Here.Seen), std::end(Here.Seen), std::begin(Case.HeatSeen));
					SyncHeat(Case, Data, Here.Added, PlaceNumber(Place));
					std::copy(std::begin(Case.HeatSeen), std::end(Case.HeatSeen), std::begin(Here.Seen));
				}
				if (bNews)
				{
					Reports += RecordMoneySignals(Case, Data, &Money, 1) > 0 ? 1 : 0;
					Reports += RecordCrewSignals(Case, Data, &Crew, 1, 0) > 0 ? 1 : 0;
					Reports += RecordUndercoverBuy(Case, Data, 3.5f, Usd(40.0), PlaceNumber(Watched)) > 0 ? 1 : 0;
				}
				const FHourReport Report = AdvanceGameHour(Case, Data);
				if (Report.bServeWarrant)
				{
					if (Report.ServeType == EWarrant::Search)
					{
						FSearch Search;
						Search.Place = Report.ServePlace;
						Search.ProductGrams = 200.f;
						Search.CashCents = Usd(4000.0);
						Search.bPackagingFound = true;
						ResolveSearch(Case, Data, Search);
					}
					else
					{
						Arrest(Case, Data);
					}
				}
				Breakdown(Case, Data); // the "what gave you away" screen
			});
		}
		return Reports;
	}

	// ----- fronts: customers at every till, cash through the books, deposits

	int PlayFronts(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		using namespace LaunderingSim;
		const FSetup& Setup = World.Money.Setup;
		FMoney Money = NewMoney(Setup, FirstMorning);
		Money.Bank = Usd(100000.0 * Size);
		for (int Front = 0; Front < Size; ++Front)
		{
			int Bought = -1;
			BuyFront(Money, Setup, 0, Bought);
		}
		FSignals Signals;
		FEvents Events;
		int Books = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			const int Clock = HourAt(Now);
			Meter.Hour([&]
			{
				Signals.clear();
				Events.clear();
				AdvanceTo(Money, Setup, Now, Signals, Events);
				for (int Front = 0; Front < Size; ++Front)
				{
					// About 300 visits a week (docs/fronts.md): three an hour while it's open.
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
			});
			for (const FEvent& Event : Events)
			{
				Books += Event.Type == EEventType::BooksClosed ? 1 : 0;
			}
		}
		return Books;
	}

	// ----- places: every one in the table rented or bought, with its bills

	int PlayPlaces(const FWorld&, int Size, int Days, FMeter& Meter)
	{
		using namespace PropertySim;
		FData Data = SimTest::SaveTables().Property.Data;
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
		FProperty Property = NewProperty(Data, FirstMorning);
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
		FEvents Events;
		int Bills = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			Meter.Hour([&]
			{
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
						Bills += Taken > 0 ? 1 : 0;
					}
				}
			});
		}
		return Bills;
	}

	// ----- the road: four players share the orders of a full evening

	int PlayRoad(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		using namespace RoadSim;
		const FData& Data = World.Road.Data;
		FRoad Road = NewRoad(Data, 19, FirstMorning);
		std::vector<int> Cars;
		for (int Index = 0; Index < MaxVehicles; ++Index)
		{
			int Bought = 0;
			AddVehicle(Road, Data, Index % MaxPlayers, Index % static_cast<int>(World.Road.VehicleNames.size()), Bought);
			Cars.push_back(Bought);
		}
		const int Orders = std::min(Size, MaxDeliveries);
		const int Answers[] = { World.Road.AnswerRow("Why_NameIt"), World.Road.AnswerRow("Where_Home"), World.Road.AnswerRow("Look_No") };
		FEvents Events;
		FDice Dice{ 23 };
		int NextOrder = 1;
		int Handed = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			const int Clock = HourAt(Now);
			Meter.Hour([&]
			{
				Events.clear();
				AdvanceTo(Road, Data, std::max(Now, Road.Minute), Events);
				if (Clock != 18)
				{
					return;
				}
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
						FLoad Load;
						Load.At[static_cast<int>(EPlace::Trunk)].ProofGrams = 7.f;
						FStopEnd End;
						OfficerArrives(Road, Data, Player, Load, false, End);
						for (int Question = 0; !End.bOver && Question < QuestionCount; ++Question)
						{
							const FStop& Stop = Road.Travelers[Player].Stop;
							Answer(Road, Data, Player, Answers[static_cast<int>(Stop.Step) - static_cast<int>(EStep::Why)], Stop.Reason, 3, Load, End);
						}
					}
					const EArrival Arrival = HandOver(Road, Data, Player, Order);
					Handed += Arrival == EArrival::OnTime || Arrival == EArrival::Late ? 1 : 0;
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
			});
		}
		return Handed;
	}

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

	struct FGarden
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
		int Harvests = 0;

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

		void PlayHour(int Clock)
		{
			PlantSim::FRoomGear Gear;
			Gear.bLampOn = Clock < 12;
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
					Harvests += Pot.Plant.Health > 0.f ? 1 : 0;
					Sow(Pot);
				}
			}
		}

		void Dry(FPot& Pot)
		{
			PlantSim::AdvanceBatchInRoom(Pot.Batch, Room.Air, Rules, RoomRules, 1.f);
			if (Pot.Batch.Stage == PlantSim::EBatchStage::Drying && Pot.Batch.DryProgress >= 1.f)
			{
				PlantSim::MoveToJar(Pot.Batch);
			}
			PlantSim::GradeBatch(Pot.Batch, Rules);
		}
	};

	int PlayPlants(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		FGarden Garden(World, Size);
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			Meter.Hour([&] { Garden.PlayHour(HourAt(FirstMorning + Hour * MinutesPerHour)); });
		}
		return Garden.Harvests;
	}

	// ----- the hallway: everyone who is around, minute by minute, on a busy evening

	int PlayHallway(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		using namespace HallwaySim;
		const SimTest::FHallwayData Loaded = SimTest::LoadHallwayData(DataFolder(), "FullDemo");
		const FSetup& Setup = Loaded.Setup;
		const EconomySim::FSetup Town = TownOf(World, Size);
		FSeller Seller(Town);
		const std::vector<int> Done;
		int Callers = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			// Everyone who wants the door this hour, before the seller answers it.
			const std::vector<FCaller> Waiting = CallersFromOrders(Setup, Seller.Economy, Town, MinutesPerHour);
			Callers += static_cast<int>(Waiting.size());
			Meter.Hour([&]
			{
				CallersFromOrders(Setup, Seller.Economy, Town, MinutesPerHour);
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
			});
			Seller.PlayHour(Now);
		}
		return Callers;
	}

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

	// A run with a town of customers, a warehouse of plants, a crew, a bank and a case file.
	struct FRun
	{
		EconomySim::FSetup Town;
		FSeller Seller;
		FGarden Garden;
		const SimTest::FSaveTables& Tables = SimTest::SaveTables();
		SaveSim::FHeatSave Heat = SimTest::SaveSample::Heat();
		CrewSim::FCrew Crew = SimTest::SaveSample::Crew();
		CaseSim::FCase Case = SimTest::SaveSample::Case();
		LaunderingSim::FMoney Bank = SimTest::SaveSample::Bank();
		SaveSim::FPlantSave Pot;
		std::vector<std::string> Keys;
		FMemoryFiles Files;
		SaveSim::FSaveStore Store{ Files, "Run" };

		// A save grows with its plants and its customers alike: three customers for every pot.
		FRun(const FWorld& World, int Size) : Town(TownOf(World, 3 * Size)), Seller(Town), Garden(World, Size)
		{
			Heat.Heat.MarkCount = 240; // ten busy days
			for (int Mark = 0; Mark < Heat.Heat.MarkCount; ++Mark)
			{
				Heat.Heat.Marks[Mark] = { HeatSim::EHeatEvent::SmellLeak, 1.f, Heat.Heat.Minute - (240 - Mark) * MinutesPerHour };
			}
			Pot.bHasPlant = true;
			Pot.StrainRow = "ShortNotice";
			Pot.RulesRow = "Standard";
			for (int Index = 0; Index < Size; ++Index)
			{
				Keys.push_back("Pot_" + std::to_string(Index));
			}
			Store.Load(&SaveSim::CheckVersions);
		}

		void PlayHour(FMinute Now)
		{
			Seller.PlayHour(Now);
			Garden.PlayHour(HourAt(Now));
			Heat.Heat.Minute = Now;
		}

		// Returns how many sections it wrote.
		int Write()
		{
			using namespace SaveSim;
			Store.Put(Section::Clock, "", WriteClock({ Heat.Heat.Minute }));
			for (size_t Index = 0; Index < Keys.size(); ++Index)
			{
				Pot.Plant = Garden.Pots[Index].Plant;
				Pot.Troubles = Garden.Pots[Index].Troubles;
				Pot.Genes = Garden.Pots[Index].Genes;
				Store.Put(Section::Plant, Keys[Index], WritePlant(Pot));
			}
			Store.Apply(EconomyChanges(WriteEconomy(Seller.Economy, Town)));
			Store.Put(Section::Heat, "Home", WriteHeat(Heat, Tables.Heat.LevelNames));
			Store.Put(Section::Crew, "", WriteCrew(Crew, Tables.Crew.HireNames));
			Store.Put(Section::Case, "", WriteCase(Case));
			Store.Put(Section::Bank, "", WriteBank(Bank, Tables.Money.Setup));
			return static_cast<int>(Keys.size()) + 6;
		}

		// The game opened again: the files, and then every plant and customer in them. Returns how
		// many of those came back.
		int Read()
		{
			using namespace SaveSim;
			FSaveStore Opened(Files, "Run");
			Opened.Load(&CheckVersions);
			std::string Problem;
			int Back = 0;
			for (const std::string& Key : Keys)
			{
				FPlantSave Loaded;
				const FSection* const Saved = Opened.Find(Section::Plant, Key);
				Back += Saved != nullptr && ReadPlant(*Saved, Loaded, Problem) ? 1 : 0;
			}
			EconomySim::FEvents Ignored;
			EconomySim::FEconomy Loaded = EconomySim::NewEconomy(Town, FirstMorning, 1, Ignored);
			std::vector<std::string> Notes;
			const bool bRead = ReadEconomy(Opened.Find(Section::Money, ""), Opened.Find(Section::Orders, ""), Opened.Find(Section::Bills, ""),
				Opened.Find(Section::Regulars, ""), Town, Loaded, Notes, Problem);
			return Back + (bRead ? static_cast<int>(Loaded.Regulars.size()) : 0);
		}
	};

	int PlaySave(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		FRun Run(World, Size);
		int Written = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			Run.PlayHour(Now);
			Meter.Hour([&]
			{
				Written += Run.Write();
				if (HourAt(Now) == 7) // the player has slept
				{
					Run.Store.Compact();
				}
			});
		}
		return Written;
	}

	// ----- loading: the game closed after a day and opened again, once for every day

	int PlayLoad(const FWorld& World, int Size, int Days, FMeter& Meter)
	{
		FRun Run(World, Size);
		int Back = 0;
		for (int Hour = 1; Hour <= Days * HoursPerDay; ++Hour)
		{
			const FMinute Now = FirstMorning + Hour * MinutesPerHour;
			Run.PlayHour(Now);
			if (HourAt(Now) == 7)
			{
				Run.Store.Compact();
			}
			else if (HourAt(Now) % 6 == 0)
			{
				Run.Write(); // what the day changed is still in the journal, behind the snapshot
			}
			if (HourAt(Now) == 6)
			{
				Meter.Hour([&] { Back += Run.Read(); });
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

	const FBenchmark Benchmarks[] = {
		{ "Selling", "sales", &PlaySelling },
		{ "Rivals", "things heard", &PlayRivals },
		{ "Crew", "shifts", &PlayCrew },
		{ "Heat", "visits", &PlayHeat },
		{ "Case", "reports", &PlayCase },
		{ "Fronts", "weeks of books", &PlayFronts },
		{ "Places", "bills paid", &PlayPlaces },
		{ "Road", "deliveries", &PlayRoad },
		{ "Plants", "harvests", &PlayPlants },
		{ "Hallway", "callers", &PlayHallway },
		{ "Save", "sections", &PlaySave },
		{ "Load", "plants and customers", &PlayLoad },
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
