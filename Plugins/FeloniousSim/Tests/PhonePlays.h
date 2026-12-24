// The phone played by scripts, for its own tests, its save tests and the save stress tool
// (Tools/stress-saves).
//
//   - Play is weeks of the real selling model with somebody at the door and on the phone who does
//     everything a player can do, sensible or not. It also works out how each order must have
//     ended, from what the player did and what the model had just before, never from its events.
//   - Step is the phone alone, hearing made-up events. A step looks only at the log and its own
//     number, so it can go on from any log, a damaged save's too.

#pragma once

#include "CraftData.h"
#include "EconomyData.h"
#include "PreRollData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"

#include "Day/DayModel.h"
#include "Economy/EconomyModel.h"
#include "Economy/OfferLess.h"
#include "Economy/PreRolls.h"
#include "Phone/PhoneLog.h"
#include "Saving/DaySaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/PhoneSaveSections.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace SimTest::PlayPhone
{
	using EconomySim::ELine;
	using EconomySim::FCents;
	using EconomySim::FMinute;
	using PhoneSim::EEnding;
	using PhoneSim::EValueKind;

	inline constexpr const char* Landlord = "Pruitt"; // MGMT on the phone

	// ---- Weeks of selling

	// What one demo version plays by.
	struct FTables
	{
		EconomySim::FSetup Selling;
		PreRollSim::FData PreRolls;
		DaySim::FPhoneRules Light;
		FMinute BagTextDelay = 0;
		std::vector<std::string> Problems;
	};

	inline const FTables& Tables(int Version)
	{
		static std::map<int, FTables> Loaded;
		const auto Found = Loaded.find(Version);
		if (Found != Loaded.end())
		{
			return Found->second;
		}
		FTables& T = Loaded[Version];
		const std::string Preset = Version == 1 ? "VersionOne" : "FullDemo";
		const SimTest::FEconomyData Economy = SimTest::LoadEconomyData(DataFolder(), Preset, Version);
		for (const std::string& Problem : Economy.Problems)
		{
			// The one thing the selling model says it can't do yet. Nobody here pays an electric bill.
			if (Problem.find("bills by the unit") == std::string::npos)
			{
				T.Problems.push_back(Problem);
			}
		}
		T.Selling = Economy.Setup;
		T.Selling.Rules.bCanOfferLess = true; // not every preset has the button
		const SimTest::FPreRollDataLoad PreRolls = SimTest::LoadPreRollData(DataFolder(), Preset, Version);
		T.Problems.insert(T.Problems.end(), PreRolls.Problems.begin(), PreRolls.Problems.end());
		T.PreRolls = PreRolls.Data;
		const SimTest::FCraftData Crafts = SimTest::LoadCraftData(DataFolder());
		const auto Rule = [&Crafts, &Preset](const char* Name) { return std::atoi(SimTest::FCraftData::Text(Crafts.GameRules, Preset, Name).c_str()); };
		T.Light = { Rule("PhoneRebuzzTimes"), Rule("PhoneRebuzzGameMinutes") };
		T.BagTextDelay = Rule("BagTextDelayGameMinutes");
		return T;
	}

	// A run as the server has it, as far as the phone is concerned.
	struct FRun
	{
		EconomySim::FEconomy Economy;
		DaySim::FPhone Light;
		PhoneSim::FLog Log;
	};

	// How an order must have ended.
	struct FEnds
	{
		EEnding Ended = EEnding::Open;
		FCents Price = 0;
	};
	using FEndings = std::map<int, FEnds>;

	// What came of it all, to see that the weeks were worth playing.
	struct FCounts
	{
		std::map<EconomySim::EEventType, int> Events;
		std::map<EEnding, int> Endings;
		std::size_t MostTexts = 0;
		int MostUnread = 0;
	};

	// The DT_Barks situation of a line that comes by text, or null for one that is said at the door.
	inline const char* TextSituation(ELine Line)
	{
		switch (Line)
		{
		case ELine::FirstOrder: return "FirstOrder";
		case ELine::Order: return "Order";
		case ELine::Declined: return "Declined";
		case ELine::LightBag: return "LightBag";
		case ELine::HeavyBag: return "HeavyBag";
		case ELine::RentReminder: return "RentReminder";
		case ELine::RentTaken: return "RentTaken";
		case ELine::Waiting: return "Waiting";
		case ELine::GaveUp: return "GaveUp";
		case ELine::AsksCredit: return "AsksCredit";
		case ELine::CreditRefused: return "CreditRefused";
		case ELine::Referral: return "Referral";
		case ELine::StopsTexting: return "StopsTexting";
		case ELine::NoAnswer: return "NoAnswer";
		case ELine::BadBatch: return "BadBatch";
		case ELine::OfferTakes: return "OfferTakes";
		case ELine::OfferWaits: return "OfferWaits";
		default: return nullptr;
		}
	}

	// Writes the text a line of an event comes as, with the values its {Tokens} would need.
	inline void Write(FRun& Run, const FTables& T, const EconomySim::FEvent& Event, ELine Line, bool bAsleep)
	{
		const char* const Situation = TextSituation(Line);
		if (Situation == nullptr)
		{
			return;
		}
		const EconomySim::FSetup& Setup = T.Selling;
		const auto Name = [&Setup](int Customer) { return Setup.Customers[static_cast<std::size_t>(Customer)].Name; };
		PhoneSim::FText Text;
		Text.Thread = Event.Customer >= 0 ? Name(Event.Customer) : Landlord;
		Text.Minute = Event.Minute;
		Text.Table = "DT_Barks";
		Text.Row = Text.Thread + "_" + Situation + "_0" + std::to_string(1 + Event.Minute % 7);
		if (Event.Package >= 0)
		{
			Text.Values.push_back({ "Amount", EValueKind::Package, 0, 0.f, Setup.PackageSizes[static_cast<std::size_t>(Event.Package)].Name });
			Text.Values.push_back({ "ProductName", EValueKind::Typed, 0, 0.f, "Hallway Haze" });
			Text.Values.push_back({ "Time", EValueKind::Minute, Event.VisitMinute, 0.f, "" });
		}
		if (Event.Bill >= 0)
		{
			Text.Values.push_back({ "Rent", EValueKind::Cents, Event.Amount, 0.f, "" });
			Text.Values.push_back({ "RentDay", EValueKind::Day, EconomySim::DayOf(Event.Minute) + 1, 0.f, "" });
		}
		if (Event.MemoryDetail > 0.f)
		{
			Text.Values.push_back({ "MemoryMinutes", EValueKind::Count, static_cast<std::int64_t>(Event.MemoryDetail), 0.f, "" });
		}
		const bool bAboutOrder = Event.Type == EconomySim::EEventType::OrderTexted || Event.Type == EconomySim::EEventType::WaitingAtDoor;
		Text.Order = bAboutOrder ? Event.OrderId : 0;
		if (Line == ELine::LightBag || Line == ELine::HeavyBag)
		{
			Text.Values.push_back({ "Weight", EValueKind::Grams, 0, Event.Grams, "" });
			Text.Minute += T.BagTextDelay; // they weigh it at home first
			PhoneSim::SendLater(Run.Log, Text);
			return;
		}
		Text.bRead = Event.Type == EconomySim::EEventType::OrderDeclined; // the player is looking at this thread
		PhoneSim::AddText(Run.Log, Text);
		if (!Text.bRead)
		{
			DaySim::TextArrived(Run.Light, T.Light, Run.Economy.Minute, bAsleep);
		}
	}

	// The game closed and opened again: the money side, the light and the texts from their sections,
	// and then the match with the orders. False if one of them is refused.
	inline bool Reload(const FRun& In, FRun& Out, const EconomySim::FSetup& Setup)
	{
		using namespace SaveSim;
		const FEconomySave Selling = WriteEconomy(In.Economy, Setup);
		const FSection Day = WriteDay({ DaySim::FDay(), In.Light });
		const FSection Phone = WritePhone(In.Log);
		EconomySim::FEvents Ignored;
		Out.Economy = EconomySim::NewEconomy(Setup, 0, 1, Ignored);
		FDaySave Read;
		std::vector<std::string> Notes;
		std::string Problem;
		if (!ReadEconomy(&Selling.Money, &Selling.Orders, &Selling.Bills, Selling.bHasRegulars ? &Selling.Regulars : nullptr, Setup, Out.Economy, Notes, Problem)
			|| !Notes.empty() || !ReadDay(Day, Read, Problem) || !ReadPhone(Phone, Out.Log, Problem))
		{
			return false;
		}
		Out.Light = Read.Phone;
		PhoneSim::MatchOrders(Out.Log, Out.Economy, Setup);
		return true;
	}

	// Who plays.
	enum class EPlayer : std::uint8_t
	{
		Anybody, // does every kind of thing, sensible or not
		Broke,   // the same, and never has the rent, so the run ends
		Liked,   // trusted already, says yes, opens at once and is fair, so regulars tip, borrow and send friends
	};

	inline FRun Start(const FTables& T, std::uint64_t Seed, EPlayer Who = EPlayer::Anybody)
	{
		FRun Run;
		EconomySim::FEvents Events;
		Run.Economy = EconomySim::NewEconomy(T.Selling, T.Selling.Rules.WakeUpHour * EconomySim::MinutesPerHour, Seed, Events);
		for (EconomySim::FRegular& Regular : Run.Economy.Regulars)
		{
			Regular.Trust = Who == EPlayer::Liked ? 85.0 : Regular.Trust;
		}
		return Run;
	}

	// Half an hour or so, or a night, with whatever the player does about the orders in it. Number
	// chooses, so the same number always does the same to the same run. Expected gets how each
	// order must have ended, and Counts what happened.
	inline void Play(FRun& Run, const FTables& T, int Number, EPlayer Who, std::string& Out, FEndings* Expected = nullptr, FCounts* Counts = nullptr)
	{
		using namespace EconomySim;
		const FSetup& Setup = T.Selling;
		FEconomy& Economy = Run.Economy;
		FScriptDice Dice(Number);
		const bool bLiked = Who == EPlayer::Liked;
		if (Economy.bEvicted)
		{
			return;
		}
		const auto Today = [&Economy, &Setup](const FOrder& Order) { return BagPrice(Economy.PricePerGram, Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams); };
		// What the card says you asked: the price you agreed on, or before your yes, today's.
		const auto Asking = [&Today](const FOrder& Order) { return Order.AskPrice > 0 ? Order.AskPrice : Today(Order); };

		// One call of the selling model. The phone hears everything it says, and Ends says how an
		// order that is gone afterwards must have ended.
		const auto Do = [&](bool bAsleep, auto&& Call, auto&& Ends)
		{
			const FEconomy Before = Economy;
			FEvents Events;
			Call(Events);
			for (const FEvent& Event : Events)
			{
				PhoneSim::Heard(Run.Log, Event, Setup, Economy.PricePerGram);
				Write(Run, T, Event, Event.Line, bAsleep);
				Write(Run, T, Event, Event.BagLine, bAsleep);
				if (Counts != nullptr)
				{
					++Counts->Events[Event.Type];
				}
			}
			for (const FOrder& Order : Before.Orders)
			{
				if (Expected != nullptr && FindOrder(Economy, Order.Id) == nullptr)
				{
					// Somebody who took a smaller bag in this call goes on with that one, and whoever would rather wait is gone.
					FOrder Then = Order;
					bool bWaits = false;
					for (const FEvent& Event : Events)
					{
						if (Event.Type == EEventType::OfferAnswered && Event.OrderId == Order.Id)
						{
							bWaits = Event.Line == ELine::OfferWaits;
							Then.Status = EOrderStatus::Accepted;
							Then.Package = Event.Package;
							Then.AskPrice = Event.Amount;
						}
					}
					const FEnds How = bWaits ? FEnds{ EEnding::TheyWait, Today(Order) } : Ends(Then, Before);
					(*Expected)[Order.Id] = How;
				}
			}
		};

		// Time passes: to the next morning at night, and otherwise up to 40 minutes. Whoever is liked is up late, and near the door when somebody is due.
		const int Hour = HourOf(Economy.Minute);
		const bool bSleeps = Hour < Setup.Rules.WakeUpHour ? !bLiked || Hour >= 1 : !bLiked && Hour >= Setup.Rules.NightStartHour;
		const FMinute Morning = StartOfDay(DayOf(Economy.Minute) + (Hour < Setup.Rules.WakeUpHour ? 0 : 1)) + Setup.Rules.WakeUpHour * MinutesPerHour;
		const bool bNearDoor = bLiked && std::any_of(Economy.Orders.begin(), Economy.Orders.end(), [&Economy](const FOrder& Order) { return Order.VisitMinute < Economy.Minute + 45; });
		const FMinute Target = bSleeps ? Morning : Economy.Minute + 5 + Dice.Below(bNearDoor ? 6 : 36);
		Economy.Cash = Who == EPlayer::Broke ? 0 : std::max(Economy.Cash, 400 * CentsPerDollar);
		Do(bSleeps, [&](FEvents& Events) { AdvanceTo(Economy, Setup, Target, Events); }, [&](const FOrder& Order, const FEconomy& Before) -> FEnds
		{
			// Whoever nobody answered never knocks. The others stand at the door until they've had enough.
			const bool bAnswered = Order.Status != EOrderStatus::Planned && Order.Status != EOrderStatus::Texted;
			const bool bAtDoor = Order.Status == EOrderStatus::AtDoor || Order.Status == EOrderStatus::Haggling;
			const FMinute Gone = bAtDoor ? Order.LeaveMinute : bAnswered ? Order.VisitMinute + Setup.Rules.DoorWaitMinutes : Order.VisitMinute;
			const FMinute Sick = Setup.Trust.bEnabled ? Before.Regulars[static_cast<std::size_t>(Order.Customer)].SickMinute : 0;
			const bool bSick = Sick > 0 && Sick <= Target && !bAtDoor && Sick < Order.VisitMinute;
			const bool bRunOver = Economy.bEvicted && std::min(Gone, bSick ? Sick : Gone) >= StartOfDay(DayOf(Before.Minute) + 1);
			const bool bOpened = Order.Status == EOrderStatus::Haggling || (Order.Status == EOrderStatus::AtDoor && Order.bDoorAnswered);
			return { bRunOver ? EEnding::Missed : bSick ? EEnding::CalledOff : !bAnswered ? EEnding::Missed : bOpened ? EEnding::SentAway : EEnding::GaveUp,
				bRunOver ? Today(Order) : Asking(Order) }; // an eviction ends every card at once, and has no order's price
		});
		for (int Arrived = PhoneSim::Arrive(Run.Log, Economy.Minute); Arrived > 0; --Arrived)
		{
			DaySim::TextArrived(Run.Light, T.Light, Economy.Minute, bSleeps);
		}

		// The player deals with every order, or doesn't.
		if (Dice.OneIn(12))
		{
			Put(Out, "price", SetPricePerGram(Economy, Setup, bLiked ? 800 : 600 + 25 * Dice.Below(40)));
		}
		const std::vector<FOrder> Open = Economy.Orders;
		for (const FOrder& Order : Open)
		{
			if (Setup.Trust.bEnabled && Dice.OneIn(500))
			{
				Economy.Regulars[static_cast<std::size_t>(Order.Customer)].SickMinute = Economy.Minute + 30; // something they bought last night wasn't good
			}
			const auto Never = [&](const FOrder& Other, const FEconomy&) -> FEnds { return { EEnding::Open, -Other.Id }; };
			if (Order.Status == EOrderStatus::Texted && Number % 5 == 3) // short this evening
			{
				const float Asked = Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams;
				const std::vector<int> Sizes = OfferLessSim::SizesToOffer(Setup.PackageSizes, Order.Package, 0.9f * Asked);
				if (!Sizes.empty())
				{
					Do(false, [&](FEvents& Events) { OfferLess(Economy, Setup, Order.Id, Sizes.front(), 0.9f * Asked, Number % 3 * 6, Events); }, Never);
				}
			}
			else if (Order.Status == EOrderStatus::Texted && (bLiked || Dice.OneIn(5)))
			{
				const bool bAccept = bLiked || !Dice.OneIn(4);
				Do(false, [&](FEvents& Events) { AnswerOrder(Economy, Setup, Order.Id, bAccept, Events); },
					[&](const FOrder& Gone, const FEconomy&) -> FEnds { return { EEnding::Declined, Asking(Gone) }; });
			}
			else if (Order.Status == EOrderStatus::AtDoor)
			{
				const int Choice = bLiked ? 4 : Dice.Below(10);
				if (Choice == 0)
				{
					Do(false, [&](FEvents& Events) { SendAway(Economy, Setup, Order.Id, Events); },
						[&](const FOrder& Gone, const FEconomy&) -> FEnds { return { EEnding::SentAway, Asking(Gone) }; });
				}
				else if (Choice == 1)
				{
					Do(false, [&](FEvents& Events) { AnswerDoor(Economy, Setup, Order.Id, Events); }, Never);
				}
				else if (Choice == 2)
				{
					FBag Sample;
					Sample.Grams = 0.5f;
					Do(false, [&](FEvents& Events) { GiveSample(Economy, Setup, Order.Id, Sample, Events); }, Never);
				}
				else if (Choice == 3)
				{
					PreRollSim::FPile Pile{ 4, 100.f };
					Do(false, [&](FEvents& Events) { PreRollSim::SellAtDoor(Economy, Setup, Order.Id, Pile, 3, T.PreRolls, Events); }, Never);
				}
				else if (Choice < 8)
				{
					FBag Bag;
					Bag.Grams = Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams * (!bLiked && Dice.OneIn(3) ? 0.8f + 0.4f * Dice.Unit() : 1.f);
					Bag.Safety = Dice.OneIn(bLiked ? 9 : 6) ? 20.f : 100.f;
					EOfferResult Result = EOfferResult::NotAtDoor;
					Do(false, [&](FEvents& Events) { Result = OfferBag(Economy, Setup, Order.Id, Bag, Events); },
						[&](const FOrder& Gone, const FEconomy&) -> FEnds { return { Result == EOfferResult::Sold ? EEnding::Sold : EEnding::WalkedAway, Gone.AskPrice }; }); // the price from the yes
				}
			}
			else if (Order.Status == EOrderStatus::Haggling && (bLiked || !Dice.OneIn(4)))
			{
				if (!bLiked && Dice.OneIn(6))
				{
					Do(false, [&](FEvents& Events) { SendAway(Economy, Setup, Order.Id, Events); },
						[&](const FOrder& Gone, const FEconomy&) -> FEnds { return { EEnding::SentAway, Asking(Gone) }; });
				}
				else
				{
					const bool bHold = !bLiked && Dice.OneIn(2);
					EOfferResult Result = EOfferResult::NotAtDoor;
					Do(false, [&](FEvents& Events) { Result = AnswerHaggle(Economy, Setup, Order.Id, bHold ? EHaggleAnswer::Hold : EHaggleAnswer::MeetInMiddle, Events); },
						[&](const FOrder& Gone, const FEconomy&) -> FEnds { return { Result == EOfferResult::Sold ? EEnding::Sold : EEnding::WalkedAway, bHold ? Gone.AskPrice : Gone.MiddlePrice }; });
				}
			}
		}

		// Somebody looks at a thread now and then, and for weeks at a time nobody does.
		if (Number % 2000 < 1000 && Dice.OneIn(6) && !Run.Log.Texts.empty())
		{
			const std::string Thread = Run.Log.Texts[static_cast<std::size_t>(Dice.Below(static_cast<int>(Run.Log.Texts.size())))].Thread;
			const int Left = PhoneSim::ReadThread(Run.Log, Thread);
			DaySim::ThreadRead(Run.Light, Left);
			Put(Out, "left", Left);
		}
		Put(Out, "now", Economy.Minute, Economy.Cash, PhoneSim::Unread(Run.Log), Run.Light.bLit, Run.Log.Texts.size(), Run.Log.OnTheWay.size(), Run.Log.Cards.size());
		if (Counts != nullptr)
		{
			Counts->MostTexts = std::max(Counts->MostTexts, Run.Log.Texts.size());
			Counts->MostUnread = std::max(Counts->MostUnread, PhoneSim::Unread(Run.Log));
		}
	}

	// ---- The phone alone

	// Four regulars and three bag sizes.
	inline const EconomySim::FSetup& People()
	{
		static const EconomySim::FSetup Made = []
		{
			EconomySim::FSetup Setup;
			for (const char* Name : { "Lenny", "Kai", "Nadia", "Referral" })
			{
				Setup.Customers.emplace_back();
				Setup.Customers.back().Name = Name;
			}
			Setup.PackageSizes = { { "Gram", 1.f, 1000 }, { "Eighth", 3.5f, 3500 }, { "Quarter", 7.f, 6500 } };
			return Setup;
		}();
		return Made;
	}

	inline bool ReloadLog(const PhoneSim::FLog& In, PhoneSim::FLog& Out)
	{
		std::string Problem;
		return SaveSim::ReadPhone(SaveSim::WritePhone(In), Out, Problem);
	}

	// One thing the phone hears, and now and then somebody who looks at it.
	inline void Step(PhoneSim::FLog& Log, int Number, std::string& Out)
	{
		using EconomySim::EEventType;
		const EconomySim::FSetup& Setup = People();
		FScriptDice Dice(Number);
		const FMinute Now = 420 + static_cast<FMinute>(Number) * 23;
		const FCents Price = 700 + 50 * Dice.Below(9);
		Put(Out, "arrived", PhoneSim::Arrive(Log, Now));

		PhoneSim::FText Text;
		Text.Thread = Setup.Customers[static_cast<std::size_t>(Dice.Below(4))].Name;
		Text.Minute = Now;
		Text.Table = "DT_Barks";
		Text.Row = Text.Thread + "_Line_" + std::to_string(Dice.Below(9));
		Text.bRead = Dice.OneIn(5);

		EconomySim::FEvent Event;
		Event.Minute = Now;
		Event.Customer = Dice.Below(4);
		Event.Package = Dice.Below(3);
		if (Dice.OneIn(6))
		{
			// Somebody orders.
			Event.Type = EEventType::OrderTexted;
			Event.OrderId = Number;
			Event.VisitMinute = Now + 60 * Dice.Below(9);
			Event.bOnCredit = Dice.OneIn(8);
			PhoneSim::Heard(Log, Event, Setup, Price);
			Text.Thread = Setup.Customers[static_cast<std::size_t>(Event.Customer)].Name;
			Text.Order = Number;
			Text.Values = { { "Amount", EValueKind::Package, 0, 0.f, Setup.PackageSizes[static_cast<std::size_t>(Event.Package)].Name },
				{ "Time", EValueKind::Minute, Event.VisitMinute, 0.f, "" }, { "ProductName", EValueKind::Typed, 0, 0.f, "Hallway Haze" } };
			PhoneSim::AddText(Log, Text);
		}
		else if (!Log.Cards.empty() && !Dice.OneIn(3))
		{
			// One of the orders ends, or something else happens to it.
			constexpr EEventType Kinds[] = { EEventType::OrderDeclined, EEventType::OrderExpired, EEventType::VisitorLeft, EEventType::SaleCompleted,
				EEventType::WalkedAway, EEventType::GotSick, EEventType::VisitorArrived, EEventType::HaggleStarted, EEventType::Tipped };
			Event.OrderId = Log.Cards[static_cast<std::size_t>(Dice.Below(static_cast<int>(Log.Cards.size())))].Order;
			Event.Type = Kinds[Dice.Below(static_cast<int>(std::size(Kinds)))];
			Event.Line = Dice.OneIn(2) ? ELine::NoAnswer : ELine::None;
			Event.Amount = 100 * Dice.Below(90);
			PhoneSim::Heard(Log, Event, Setup, Price);
			if (Event.Type == EEventType::SaleCompleted && Dice.OneIn(2))
			{
				Text.Minute += 20;
				Text.Order = Event.OrderId;
				Text.Values = { { "Weight", EValueKind::Grams, 0, 3.f + Dice.Unit(), "" }, { "Price", EValueKind::Cents, Event.Amount, 0.f, "" } };
				PhoneSim::SendLater(Log, Text);
			}
		}
		else if (Dice.OneIn(4))
		{
			Text.Thread = Landlord;
			Text.Values = { { "RentDay", EValueKind::Day, EconomySim::DayOf(Now) + 1, 0.f, "" }, { "DaysLate", EValueKind::Count, Dice.Below(4), 0.f, "" } };
			PhoneSim::AddText(Log, Text);
		}
		else if (Dice.OneIn(60))
		{
			Event.Type = EEventType::Evicted;
			PhoneSim::Heard(Log, Event, Setup, Price);
		}
		else if (Dice.OneIn(12))
		{
			// The game was just loaded, or an arrest is over: some orders are gone without a word, and one is new to the phone.
			EconomySim::FEconomy Economy;
			Economy.PricePerGram = Price;
			Economy.bEvicted = Dice.OneIn(9);
			const auto Add = [&Economy, &Dice, Now](int Order, int Customer, int Package, FMinute Visit)
			{
				EconomySim::FOrder New;
				New.Id = Order;
				New.Customer = Customer;
				New.Package = Package;
				New.Status = Dice.OneIn(3) ? EconomySim::EOrderStatus::Texted : EconomySim::EOrderStatus::Accepted;
				New.TextMinute = Now;
				New.VisitMinute = Visit;
				Economy.Orders.push_back(New);
			};
			for (const PhoneSim::FCard& Card : Log.Cards)
			{
				const auto Customer = std::find_if(Setup.Customers.begin(), Setup.Customers.end(), [&Card](const EconomySim::FCustomer& Row) { return Row.Name == Card.Customer; });
				const auto Package = std::find_if(Setup.PackageSizes.begin(), Setup.PackageSizes.end(), [&Card](const EconomySim::FPackageSize& Row) { return Row.Name == Card.Package; });
				if (!Dice.OneIn(4) && Card.Ended == EEnding::Open && Customer != Setup.Customers.end() && Package != Setup.PackageSizes.end())
				{
					Add(Card.Order, static_cast<int>(Customer - Setup.Customers.begin()), static_cast<int>(Package - Setup.PackageSizes.begin()), Card.VisitMinute);
				}
			}
			Add(Number, Event.Customer, Event.Package, Now + 240);
			PhoneSim::MatchOrders(Log, Economy, Setup);
		}
		else if (Number % 1000 < 700 && Dice.OneIn(2))
		{
			Put(Out, "left", PhoneSim::ReadThread(Log, Text.Thread));
		}
		Put(Out, "now", PhoneSim::Unread(Log), PhoneSim::UnreadIn(Log, "Lenny"), Log.Texts.size(), Log.OnTheWay.size(), Log.Cards.size());
	}
}
