// Places around town. See PropertyModel.h for how it works.

#include "Property/PropertyModel.h"

#include <algorithm>
#include <cmath>

namespace PropertySim
{
	namespace
	{
		constexpr FCents MostPay = 100'000'000'000'000; // in a week: far past any player, and only keeps sums from overflowing

		FCents Share(FCents Whole, float Percent)
		{
			return static_cast<FCents>(std::llround(static_cast<double>(Whole) * static_cast<double>(Percent) / 100.0));
		}

		const FPlaceRow* RowAt(const FData& Data, int Row)
		{
			const bool bThere = Row >= 0 && static_cast<std::size_t>(Row) < Data.Places.size() && Data.Places[static_cast<std::size_t>(Row)].bActive;
			return bThere ? &Data.Places[static_cast<std::size_t>(Row)] : nullptr;
		}

		FPlace* FindPlace(FProperty& Property, int Row)
		{
			for (FPlace& Place : Property.Places)
			{
				if (Place.Row == Row)
				{
					return &Place;
				}
			}
			return nullptr;
		}

		// The place as you have it, or null: not one you had, and not the studio, which nothing here touches.
		FPlace* Yours(FProperty& Property, const FData& Data, int Row)
		{
			FPlace* const Place = FindPlace(Property, Row);
			const FPlaceRow* const Table = RowAt(Data, Row);
			return Place != nullptr && Place->Hold != EHold::None && Table != nullptr && !Table->bStarter ? Place : nullptr;
		}

		EResult WhyNot(const FData& Data, int Row)
		{
			const FPlaceRow* const Table = RowAt(Data, Row);
			if (!Data.Rules.bEnabled || Table == nullptr)
			{
				return !Data.Rules.bEnabled ? EResult::Off : EResult::NoSuchPlace;
			}
			return Table->bStarter ? EResult::NotOffered : EResult::DontHaveIt;
		}

		// A place that comes with its wiring gains nothing from more of it.
		bool AlreadyWired(const FPlaceRow& Table, ERoom Room)
		{
			return Room == ERoom::GrowRoom && Table.PlantSpotsWired <= Table.PlantSpots;
		}

		EResult Meets(const FRoute& Route, const FStanding& Standing)
		{
			if (Standing.Customers < Route.Customers)
			{
				return EResult::MoreCustomers;
			}
			if (Route.Contact != EContact::Count && (Standing.Contacts & Bit(Route.Contact)) == 0)
			{
				return EResult::NeedsContact;
			}
			return Standing.Engineering < Route.Engineering ? EResult::NeedsSkill : EResult::Done;
		}

		double InterestPerWeek(const FRules& Rules)
		{
			return static_cast<double>(Rules.LoanInterestPercent) / 100.0 / WeeksPerYear;
		}

		// The same amount every week for the whole loan, as a bank works it out.
		FCents LoanPayment(const FRules& Rules, FCents Loan)
		{
			const double Rate = InterestPerWeek(Rules);
			const double Weeks = static_cast<double>(Rules.LoanYears) * WeeksPerYear;
			const double Part = Rate > 0.0 ? Rate / (1.0 - std::pow(1.0 + Rate, -Weeks)) : 1.0 / Weeks;
			return static_cast<FCents>(std::ceil(static_cast<double>(Loan) * Part));
		}

		// What this week's bill pays, and takes off, the loan. The last one is what is left.
		FCents PayLoan(const FRules& Rules, FPlace& Place)
		{
			const FCents Interest = static_cast<FCents>(std::llround(static_cast<double>(Place.LoanLeft) * InterestPerWeek(Rules)));
			const FCents Payment = std::min(std::max(Place.LoanPerWeek, Interest + 1), Place.LoanLeft + Interest);
			Place.LoanLeft -= Payment - Interest;
			return Payment;
		}

		// The last day whose BillHour has passed.
		std::int64_t BilledDay(const FRules& Rules, FMinute Minute)
		{
			const FMinute Since = Minute - static_cast<FMinute>(Rules.BillHour) * MinutesPerHour;
			return Since < 0 ? 0 : 1 + Since / MinutesPerDay;
		}

		void Lose(FProperty& Property, const FData& Data, FPlace& Place, ELost Why, FMinute Minute, FEvents& OutEvents)
		{
			const FPlaceRow& Table = Data.Places[static_cast<std::size_t>(Place.Row)];
			const FCents Left = Share(Table.Price, Data.Rules.ForeclosurePercent) - Place.LoanLeft - Place.Owed;
			const FCents Back = Why == ELost::Debt && Place.Hold == EHold::Owned ? std::max<FCents>(0, Left) : 0;
			const EMoney Money = Place.bStreetMoney ? EMoney::Dirty : EMoney::Clean;
			const int Row = Place.Row;
			// Losing the lease some other way doesn't make police forget the address either.
			const int Searches = Why == ELost::Search ? 0 : Place.Searches;
			Place = FPlace{};
			Place.Row = Row;
			Place.Searches = Searches;
			// A lease that ended while you were away is nobody's quarrel.
			Place.NotBeforeDay = Why == ELost::Sentence ? 0 : DayOf(Minute) + Data.Rules.RefusedWeeks * DaysPerWeek;
			OutEvents.push_back({ EEvent::PlaceLost, Minute, Row, Back, 0, Why, Money });
			if (Property.Home == Row)
			{
				Property.Home = -1;
				OutEvents.push_back({ EEvent::HomeMoved, Minute, Row, 0, 0, Why });
			}
		}

		void LeaveBehind(FProperty& Property, FPlace& Place, FEvents& OutEvents)
		{
			const int Row = Place.Row;
			const int Searches = Place.Searches; // moving out and back in doesn't make police forget
			Place = FPlace{};
			Place.Row = Row;
			Place.Searches = Searches;
			if (Property.Home == Row)
			{
				Property.Home = -1;
				OutEvents.push_back({ EEvent::HomeMoved, Property.Minute, Row, 0, 0 });
			}
		}

		// Everybody has the studio, also in a run that was saved before places had rules.
		void AddStudio(FProperty& Property, const FData& Data)
		{
			for (std::size_t Row = 0; Data.Rules.bEnabled && Row < Data.Places.size(); ++Row)
			{
				if (Data.Places[Row].bActive && Data.Places[Row].bStarter && FindPlace(Property, static_cast<int>(Row)) == nullptr)
				{
					FPlace Studio;
					Studio.Row = static_cast<int>(Row);
					Studio.Hold = EHold::Rented;
					Studio.SinceDay = DayOf(Property.Minute);
					Property.Places.push_back(Studio);
				}
			}
		}

		// A notice counts only the days you're home. What it had left to run from From stops there and
		// runs from To: never less than Least days, so nobody is thrown out while they're inside, and
		// never more than its whole wait.
		void MoveDates(FProperty& Property, const FData& Data, int From, int To, int Least = 1)
		{
			for (FPlace& Place : Property.Places)
			{
				if (Place.OutDay > 0)
				{
					const int Wait = Place.Hold == EHold::Rented ? Data.Rules.RentOutAfterDays : Data.Rules.LoanOutAfterDays;
					Place.OutDay = To + std::clamp(Place.OutDay - From, std::min(Least, Wait), Wait);
				}
			}
		}

		void PlayDay(FProperty& Property, const FData& Data, int Day, FEvents& OutEvents)
		{
			const FRules& Rules = Data.Rules;
			const FMinute Now = static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(Rules.BillHour) * MinutesPerHour;
			if (Day % DaysPerWeek == 0)
			{
				Property.ProvenPay.push_back(Property.PayThisWeek);
				Property.PayThisWeek = 0;
				while (static_cast<int>(Property.ProvenPay.size()) > Rules.ProvenWeeks)
				{
					Property.ProvenPay.erase(Property.ProvenPay.begin());
				}
			}
			for (FPlace& Place : Property.Places)
			{
				const FPlaceRow* const Table = RowAt(Data, Place.Row);
				if (Table == nullptr || Table->bStarter || Place.Hold == EHold::None)
				{
					continue;
				}
				if (Day >= Place.NextBillDay)
				{
					const bool bLoan = Place.LoanLeft > 0;
					const FCents Bill = Place.Hold == EHold::Rented ? Table->RentPerWeek : Table->UpkeepPerWeek + (bLoan ? PayLoan(Rules, Place) : 0);
					Place.NextBillDay = std::max(Place.NextBillDay, Day) + DaysPerWeek;
					if (Bill > 0)
					{
						Place.Owed += Bill;
						Place.LateSinceDay = Place.LateSinceDay == 0 ? Day : Place.LateSinceDay;
						OutEvents.push_back({ EEvent::BillDue, Now, Place.Row, Bill, Day });
					}
					if (bLoan && Place.LoanLeft == 0)
					{
						OutEvents.push_back({ EEvent::LoanPaidOff, Now, Place.Row, 0, 0 });
					}
				}
				if (Place.Owed <= 0)
				{
					continue;
				}
				const int Late = Day - Place.LateSinceDay;
				if (!Place.bFeeAdded && Late > Rules.LateFeeAfterDays && Rules.LateFee > 0)
				{
					Place.bFeeAdded = true;
					Place.Owed += Rules.LateFee;
					OutEvents.push_back({ EEvent::FeeAdded, Now, Place.Row, Rules.LateFee });
				}
				const bool bRented = Place.Hold == EHold::Rented;
				if (Place.OutDay == 0 && Late >= (bRented ? Rules.RentNoticeAfterDays : Rules.LoanNoticeAfterDays))
				{
					Place.OutDay = std::max(Day, Property.InsideUntilDay) + (bRented ? Rules.RentOutAfterDays : Rules.LoanOutAfterDays);
					OutEvents.push_back({ EEvent::NoticeServed, Now, Place.Row, 0, Place.OutDay });
				}
				else if (Place.OutDay > 0 && Day >= Place.OutDay)
				{
					Lose(Property, Data, Place, ELost::Debt, Now, OutEvents);
				}
			}
		}
	}

	int DayOf(FMinute Minute)
	{
		return static_cast<int>(1 + Minute / MinutesPerDay);
	}

	FProperty NewProperty(const FData& Data, FMinute Minute)
	{
		FProperty Property;
		Property.Minute = std::max<FMinute>(0, Minute);
		AddStudio(Property, Data);
		return Property;
	}

	EResult Quote(const FProperty& Property, const FData& Data, const FStanding& Standing, int Row, EDeal Deal, FQuote& Out)
	{
		Out = FQuote{};
		const FRules& Rules = Data.Rules;
		const FPlaceRow* const Table = RowAt(Data, Row);
		if (!Rules.bEnabled || Table == nullptr)
		{
			return WhyNot(Data, Row);
		}
		FRoute Way;
		switch (Deal)
		{
		case EDeal::Rent: Way = Table->Rent; break;
		case EDeal::Buy: Way = Table->Buy; break;
		case EDeal::BuyCash: Way = Table->BuyCash; break;
		case EDeal::Mortgage:
			Way = Table->Buy;
			Way.bActive = Table->bMortgage;
			Way.Cost = Table->Price;
			Way.Money = EMoney::Clean;
			Way.Contact = Rules.LoanContact;
			break;
		default: break;
		}
		if (!Way.bActive || Table->bStarter)
		{
			return EResult::NotOffered;
		}
		const FPlace* const Had = Find(Property, Row);
		const bool bRenting = Had != nullptr && Had->Hold == EHold::Rented;

		Out.Now = Way.Cost;
		Out.Money = Way.Money;
		if (Deal == EDeal::Rent)
		{
			Out.PerWeek = Table->RentPerWeek;
			Out.Deposit = Share(Way.Cost, Rules.DepositPercent);
			Out.PaidAheadWeeks = static_cast<int>(std::llround(static_cast<double>(Way.Cost - Out.Deposit) / static_cast<double>(std::max<FCents>(1, Table->RentPerWeek))));
		}
		else
		{
			Out.PaidAheadWeeks = 1; // the first bill comes a week later
			Out.PerWeek = Table->UpkeepPerWeek;
			if (Deal == EDeal::Mortgage)
			{
				Out.Loan = Way.Cost - Share(Way.Cost, Rules.DownPaymentPercent);
				Out.Now = Way.Cost - Out.Loan;
				Out.PerWeek += LoanPayment(Rules, Out.Loan);
				FCents Owning = Out.PerWeek;
				for (const FPlace& Place : Property.Places)
				{
					Owning += Place.Hold == EHold::Owned ? BillPerWeek(Property, Data, Place.Row) : 0;
				}
				Out.PayNeeded = static_cast<FCents>(std::ceil(static_cast<double>(Owning) * 100.0 / static_cast<double>(Rules.LoanPaymentPercent)));
			}
			Out.Back = bRenting && !Had->bHoles ? Had->Deposit : 0;
		}

		if (Had != nullptr && (Had->Hold == EHold::Owned || (bRenting && Deal == EDeal::Rent)))
		{
			return EResult::HaveIt;
		}
		if (bRenting && Had->Owed > 0)
		{
			return EResult::PayFirst;
		}
		if (Had != nullptr && DayOf(Property.Minute) < Had->NotBeforeDay)
		{
			return EResult::Refused;
		}
		const EResult Met = Meets(Way, Standing);
		if (Met != EResult::Done || Deal != EDeal::Mortgage)
		{
			return Met;
		}
		if (static_cast<int>(Property.ProvenPay.size()) < Rules.ProvenWeeks)
		{
			return EResult::NeedsHistory;
		}
		return ProvenPerWeek(Property, Data) < Out.PayNeeded ? EResult::NeedsMorePay : EResult::Done;
	}

	EResult Take(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, EDeal Deal, FQuote& Out)
	{
		const EResult Result = Quote(Property, Data, Standing, Row, Deal, Out);
		if (Result != EResult::Done)
		{
			return Result;
		}
		FPlace* Place = FindPlace(Property, Row);
		if (Place == nullptr)
		{
			Property.Places.push_back(FPlace{});
			Place = &Property.Places.back();
			Place->Row = Row;
		}
		// What you built, and what police remember, stay when you buy the place you rent.
		Place->Hold = Deal == EDeal::Rent ? EHold::Rented : EHold::Owned;
		Place->SinceDay = DayOf(Property.Minute);
		Place->Deposit = Out.Deposit;
		Place->NextBillDay = Place->SinceDay + std::max(1, Out.PaidAheadWeeks) * DaysPerWeek;
		Place->LoanLeft = Out.Loan;
		Place->LoanPerWeek = Out.Loan > 0 ? LoanPayment(Data.Rules, Out.Loan) : 0;
		Place->bStreetMoney = Out.Money == EMoney::Dirty;
		Place->NotBeforeDay = 0;
		return EResult::Done;
	}

	EResult MoveOut(FProperty& Property, const FData& Data, int Row, FCents& OutBack, FEvents& OutEvents)
	{
		OutBack = 0;
		FPlace* const Place = Yours(Property, Data, Row);
		if (!Data.Rules.bEnabled || Place == nullptr)
		{
			return WhyNot(Data, Row);
		}
		if (Place->Hold != EHold::Rented)
		{
			return EResult::NotOffered;
		}
		const FCents Deposit = Place->bHoles ? 0 : Place->Deposit;
		if (Place->Owed > Deposit)
		{
			return EResult::PayFirst;
		}
		OutBack = Deposit - Place->Owed;
		LeaveBehind(Property, *Place, OutEvents);
		return EResult::Done;
	}

	EResult Sell(FProperty& Property, const FData& Data, int Row, FCents& OutBack, EMoney& OutMoney, FEvents& OutEvents)
	{
		OutBack = 0;
		OutMoney = EMoney::Clean;
		FPlace* const Place = Yours(Property, Data, Row);
		if (!Data.Rules.bEnabled || Place == nullptr)
		{
			return WhyNot(Data, Row);
		}
		if (Place->Hold != EHold::Owned)
		{
			return EResult::NotOffered;
		}
		if (DayOf(Property.Minute) < Place->SinceDay + Data.Rules.SellAfterWeeks * DaysPerWeek)
		{
			return EResult::TooSoon;
		}
		const FCents Price = Data.Places[static_cast<std::size_t>(Row)].Price;
		const FCents Left = Price - Share(Price, Data.Rules.SellFeePercent) - Place->LoanLeft - Place->Owed;
		if (Left < 0)
		{
			return EResult::PayFirst;
		}
		OutBack = Left;
		OutMoney = Place->bStreetMoney ? EMoney::Dirty : EMoney::Clean;
		LeaveBehind(Property, *Place, OutEvents);
		return EResult::Done;
	}

	EResult QuoteRoom(const FProperty& Property, const FData& Data, const FStanding& Standing, int Row, ERoom Room, bool bYourself, FQuote& Out)
	{
		Out = FQuote{};
		const FPlaceRow* const Table = RowAt(Data, Row);
		if (!Data.Rules.bEnabled || Table == nullptr)
		{
			return WhyNot(Data, Row);
		}
		if (Room >= ERoom::Count || !Table->bFits[static_cast<int>(Room)])
		{
			return EResult::NotOffered;
		}
		const FRoomRow& Ways = Data.Rooms[static_cast<int>(Room)];
		const FRoute& Way = bYourself ? Ways.Yourself : Ways.Hired;
		if (!Way.bActive)
		{
			return EResult::NotOffered;
		}
		Out.Now = Way.Cost;
		Out.Money = Way.Money;
		if (!Has(Property, Row))
		{
			return EResult::DontHaveIt;
		}
		return HasRoom(Property, Row, Room) || AlreadyWired(*Table, Room) ? EResult::HaveIt : Meets(Way, Standing);
	}

	EResult Fit(FProperty& Property, const FData& Data, const FStanding& Standing, int Row, ERoom Room, bool bYourself, FQuote& Out)
	{
		const EResult Result = QuoteRoom(Property, Data, Standing, Row, Room, bYourself, Out);
		FPlace* const Place = FindPlace(Property, Row);
		if (Result == EResult::Done && Place != nullptr)
		{
			Place->Rooms = static_cast<std::uint8_t>(Place->Rooms | Bit(Room));
			Place->bHoles = true;
		}
		return Result;
	}

	EResult MoveHome(FProperty& Property, const FData& Data, int Row)
	{
		const FPlaceRow* const Table = RowAt(Data, Row);
		if (!Data.Rules.bEnabled || Table == nullptr || !Has(Property, Row))
		{
			return WhyNot(Data, Row);
		}
		if (!Table->bHome)
		{
			return EResult::NotOffered;
		}
		Property.Home = Table->bStarter ? -1 : Row;
		return EResult::Done;
	}

	void AdvanceTo(FProperty& Property, const FData& Data, FMinute Minute, FEvents& OutEvents)
	{
		AddStudio(Property, Data);
		if (Minute <= Property.Minute)
		{
			return;
		}
		const std::int64_t From = BilledDay(Data.Rules, Property.Minute);
		const std::int64_t To = BilledDay(Data.Rules, Minute);
		for (std::int64_t Day = From + 1; Data.Rules.bEnabled && Day <= To; ++Day)
		{
			PlayDay(Property, Data, static_cast<int>(Day), OutEvents);
		}
		Property.Minute = Minute;
	}

	EResult Pay(FProperty& Property, const FData& Data, int Row, FCents Cents, FCents& OutTaken)
	{
		OutTaken = 0;
		FPlace* const Place = Yours(Property, Data, Row);
		if (!Data.Rules.bEnabled || Place == nullptr)
		{
			return WhyNot(Data, Row);
		}
		OutTaken = std::clamp<FCents>(Cents, 0, Place->Owed);
		Place->Owed -= OutTaken;
		if (Place->Owed == 0)
		{
			Place->LateSinceDay = 0;
			Place->bFeeAdded = false;
			Place->OutDay = 0;
			Place->LoanPerWeek = Place->LoanLeft > 0 ? Place->LoanPerWeek : 0;
		}
		return EResult::Done;
	}

	void RecordPay(FProperty& Property, const FData& Data, FCents Cents)
	{
		if (Data.Rules.bEnabled && Cents > 0)
		{
			Property.PayThisWeek = std::min(MostPay, Property.PayThisWeek + std::min(MostPay, Cents));
		}
	}

	EResult Searched(FProperty& Property, const FData& Data, int Row, bool bFoundGrow, FEvents& OutEvents)
	{
		FPlace* const Place = Yours(Property, Data, Row);
		if (!Data.Rules.bEnabled || Place == nullptr)
		{
			return WhyNot(Data, Row);
		}
		if (!bFoundGrow)
		{
			return EResult::Done;
		}
		if (Place->Rooms != 0)
		{
			OutEvents.push_back({ EEvent::RoomsTornOut, Property.Minute, Row, 0, 0, ELost::Search });
		}
		Place->Rooms = 0;
		Place->bHoles = true;
		++Place->Searches;
		if (Place->Searches >= Data.Rules.SearchesToLose)
		{
			Lose(Property, Data, *Place, ELost::Search, Property.Minute, OutEvents);
		}
		return EResult::Done;
	}

	void LockedUp(FProperty& Property, const FData& Data, int HomeDay, bool bLong, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		HomeDay = std::min(HomeDay, LastHomeDay); // a stay with no end is the last day there is, not a date that wraps around
		const int Today = DayOf(Property.Minute);
		const int From = std::max(Property.InsideUntilDay, Today); // where the counts would have gone on from
		Property.InsideUntilDay = std::max(Property.InsideUntilDay, HomeDay);
		for (FPlace& Place : Property.Places)
		{
			if (bLong && Place.Hold == EHold::Rented && Yours(Property, Data, Place.Row) != nullptr)
			{
				Lose(Property, Data, Place, ELost::Sentence, Property.Minute, OutEvents);
			}
		}
		// At a booking nobody knows yet when you'll be out, and the cell may run into tomorrow's bills.
		MoveDates(Property, Data, From, std::max(Property.InsideUntilDay, Today), HomeDay <= Today ? 2 : 1);
	}

	void CameHome(FProperty& Property, const FData& Data)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		const int Today = DayOf(Property.Minute);
		const int From = std::max(Property.InsideUntilDay, Today); // the day you were due, when that's still ahead
		Property.InsideUntilDay = std::min(Property.InsideUntilDay, Today);
		MoveDates(Property, Data, From, Today);
	}

	const FPlace* Find(const FProperty& Property, int Row)
	{
		for (const FPlace& Place : Property.Places)
		{
			if (Place.Row == Row)
			{
				return &Place;
			}
		}
		return nullptr;
	}

	bool Has(const FProperty& Property, int Row)
	{
		const FPlace* const Place = Find(Property, Row);
		return Place != nullptr && Place->Hold != EHold::None;
	}

	bool HasRoom(const FProperty& Property, int Row, ERoom Room)
	{
		const FPlace* const Place = Find(Property, Row);
		return Place != nullptr && Place->Hold != EHold::None && (Place->Rooms & Bit(Room)) != 0;
	}

	FGives Gives(const FProperty& Property, const FData& Data, int Row)
	{
		FGives Out;
		const FPlaceRow* const Table = RowAt(Data, Row);
		if (!Data.Rules.bEnabled || Table == nullptr || !Has(Property, Row))
		{
			return Out;
		}
		Out.PlantSpots = HasRoom(Property, Row, ERoom::GrowRoom) ? Table->PlantSpotsWired : Table->PlantSpots;
		Out.CrewSlots = Table->CrewSlots;
		Out.StashLevel = Table->StashLevel;
		Out.PowerLimitWatts = Table->PowerLimitWatts;
		Out.ParkingSpaces = Table->ParkingSpaces;
		Out.Rooms = Find(Property, Row)->Rooms;
		for (int Room = 0; Room < RoomCount; ++Room)
		{
			const FRoomRow& Ways = Data.Rooms[Room];
			const bool bFits = Table->bFits[Room] && (Ways.Hired.bActive || Ways.Yourself.bActive) && !AlreadyWired(*Table, static_cast<ERoom>(Room));
			Out.RoomsToFit = static_cast<std::uint8_t>(Out.RoomsToFit | (bFits ? Bit(static_cast<ERoom>(Room)) & ~Out.Rooms : 0));
		}
		return Out;
	}

	int HomeRow(const FProperty& Property, const FData& Data)
	{
		if (Property.Home >= 0)
		{
			return Property.Home;
		}
		for (const FPlace& Place : Property.Places)
		{
			const FPlaceRow* const Table = RowAt(Data, Place.Row);
			if (Table != nullptr && Table->bStarter)
			{
				return Place.Row;
			}
		}
		return -1;
	}

	int DaysLate(const FProperty& Property, const FData& Data, int Row)
	{
		const FPlace* const Place = Find(Property, Row);
		return Data.Rules.bEnabled && Place != nullptr && Place->Owed > 0 ? std::max(0, DayOf(Property.Minute) - Place->LateSinceDay) : 0;
	}

	int PlacesHeld(const FProperty& Property, const FData& Data)
	{
		int Number = 0;
		for (const FPlace& Place : Property.Places)
		{
			const FPlaceRow* const Table = RowAt(Data, Place.Row);
			Number += Data.Rules.bEnabled && Place.Hold != EHold::None && Table != nullptr && !Table->bStarter ? 1 : 0;
		}
		return Number;
	}

	FCents BillPerWeek(const FProperty& Property, const FData& Data, int Row)
	{
		const FPlaceRow* const Table = RowAt(Data, Row);
		const FPlace* const Place = Find(Property, Row);
		if (!Data.Rules.bEnabled || Table == nullptr || Table->bStarter || Place == nullptr || Place->Hold == EHold::None)
		{
			return 0;
		}
		return Place->Hold == EHold::Rented ? Table->RentPerWeek : Table->UpkeepPerWeek + (Place->LoanLeft > 0 ? Place->LoanPerWeek : 0);
	}

	EMoney BillMoney(const FProperty& Property, int Row)
	{
		const FPlace* const Place = Find(Property, Row);
		return Place != nullptr && Place->LoanPerWeek > 0 ? EMoney::Clean : EMoney::Either;
	}

	FCents BillsPerWeek(const FProperty& Property, const FData& Data)
	{
		FCents Sum = 0;
		for (const FPlace& Place : Property.Places)
		{
			Sum += BillPerWeek(Property, Data, Place.Row);
		}
		return Sum;
	}

	FCents ProvenPerWeek(const FProperty& Property, const FData& Data)
	{
		if (!Data.Rules.bEnabled || Property.ProvenPay.empty())
		{
			return 0;
		}
		FCents Sum = 0;
		for (const FCents Week : Property.ProvenPay)
		{
			Sum += std::min(MostPay, Week);
		}
		return Sum / std::max(1, Data.Rules.ProvenWeeks);
	}
}
