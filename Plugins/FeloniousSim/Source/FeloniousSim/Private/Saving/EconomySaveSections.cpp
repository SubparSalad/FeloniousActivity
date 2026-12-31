// The money side in the save. See EconomySaveSections.h.
//
// Each section lists its field numbers once, here. They are written into save
// files: never change or reuse a number. A field that is no longer needed keeps
// its number, commented as retired.

#include "Saving/EconomySaveSections.h"

#include "RowNames.h"
#include "SaveLimits.h"
#include "Saving/HaggleSave.h"
#include "Saving/RegularsSave.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <set>
#include <string>

namespace SaveSim
{
	// If one of these fails to compile, a field was added to the selling model's state.
	// Add it to the matching Write and Read below with a new field number, then update
	// the size here. That keeps every field in the save. (FEconomy itself holds lists,
	// whose size differs between compilers; the round-trip test covers its fields.)
	static_assert(sizeof(EconomySim::FCustomerState) == 56, "EconomySim::FCustomerState changed: save its new field in EconomySaveSections.cpp, then update this size.");
	static_assert(sizeof(EconomySim::FBiggerBag) == 16, "EconomySim::FBiggerBag changed: save its new field in EconomySaveSections.cpp, then update this size.");
	static_assert(sizeof(EconomySim::FBag) == 20, "EconomySim::FBag changed: save its new field in EconomySaveSections.cpp, then update this size.");
	static_assert(sizeof(EconomySim::FOrder) == 152, "EconomySim::FOrder changed: save its new field in EconomySaveSections.cpp, then update this size.");
	static_assert(sizeof(EconomySim::FOrderOffer) == 24, "EconomySim::FOrderOffer changed: save its new field in EconomySaveSections.cpp, then update this size.");
	static_assert(sizeof(EconomySim::FBillState) == 8, "EconomySim::FBillState changed: save its new field in EconomySaveSections.cpp, then update this size.");
	static_assert(sizeof(EconomySim::FDayLedger) == 80, "EconomySim::FDayLedger changed: save its new field in EconomySaveSections.cpp, then update this size.");

	namespace
	{
		namespace MoneyField
		{
			constexpr std::uint16_t Minute = 1;       // the in-game minute the economy has reached
			constexpr std::uint16_t Cash = 2;
			constexpr std::uint16_t PricePerGram = 3;
			constexpr std::uint16_t Today = 4;        // ledger object
			constexpr std::uint16_t Yesterday = 5;    // ledger object
		}

		// Inside a ledger object.
		namespace LedgerField
		{
			constexpr std::uint16_t Day = 1;
			constexpr std::uint16_t MoneyIn = 2;
			constexpr std::uint16_t MoneyOut = 3;
			constexpr std::uint16_t BagsSold = 4;
			constexpr std::uint16_t GramsSold = 5;
			constexpr std::uint16_t OrdersTexted = 6;
			constexpr std::uint16_t CustomersLost = 7;
			constexpr std::uint16_t CashAtEnd = 8;
			constexpr std::uint16_t Tips = 9;          // version 3 from here
			constexpr std::uint16_t CreditGiven = 10;
			constexpr std::uint16_t CreditRepaid = 11;
			constexpr std::uint16_t CustomersSick = 12;
			constexpr std::uint16_t PreRollsSold = 13; // version 4
		}

		namespace OrdersField
		{
			constexpr std::uint16_t Customer = 1;    // one object per regular, repeated
			constexpr std::uint16_t Order = 2;       // one object per open order, repeated, oldest first
			constexpr std::uint16_t NextOrderId = 3;
			constexpr std::uint16_t RandomState = 4;
			constexpr std::uint16_t OffersRandomState = 220; // only once somebody was offered less
		}

		// Inside a customer object.
		namespace CustomerField
		{
			constexpr std::uint16_t Name = 1;        // DT_Customers row
			constexpr std::uint16_t Urge = 2;
			constexpr std::uint16_t BudgetLeft = 3;
			constexpr std::uint16_t HasTexted = 4;
			constexpr std::uint16_t Visits = 5;
			constexpr std::uint16_t Bigger = 260;    // object: only once they've bought while regulars order bigger bags (docs/proposals/save-plan.md)
		}

		// Inside a customer's bigger-bag object. Each value is left out while it is as it starts.
		namespace BiggerField
		{
			constexpr std::uint16_t Package = 1;     // DT_PackageSizes row: the size they're on
			constexpr std::uint16_t FairBags = 2;
			constexpr std::uint16_t LastScale = 3;
			constexpr std::uint16_t ToSay = 4;
			constexpr std::uint16_t Bought = 5;
		}

		// Inside an order object.
		namespace OrderField
		{
			constexpr std::uint16_t Id = 1;
			constexpr std::uint16_t Customer = 2;    // DT_Customers row
			constexpr std::uint16_t Package = 3;     // DT_PackageSizes row
			constexpr std::uint16_t Status = 4;      // EconomySim::EOrderStatus as a number
			constexpr std::uint16_t FirstOrder = 5;
			constexpr std::uint16_t TextMinute = 6;
			constexpr std::uint16_t VisitMinute = 7;
			constexpr std::uint16_t LeaveMinute = 8;
			constexpr std::uint16_t BagGrams = 9;
			constexpr std::uint16_t BagGrade = 10;   // PlantSim::EGrade as a number
			constexpr std::uint16_t AskPrice = 11;
			constexpr std::uint16_t OfferPrice = 12;
			constexpr std::uint16_t MiddlePrice = 13;
			constexpr std::uint16_t OnCredit = 14;     // version 3 from here
			constexpr std::uint16_t KnockMinute = 15;
			constexpr std::uint16_t WaitingSent = 16;
			constexpr std::uint16_t DoorAnswered = 17;
			constexpr std::uint16_t BagSafety = 18;    // a save from before it reads as 100, a clean bag
			constexpr std::uint16_t PreRolls = 19;     // version 4
			constexpr std::uint16_t BagScore = 20;     // only where the price follows the score
			constexpr std::uint16_t BringIt = 21;      // only for one you take to them
			constexpr std::uint16_t Offer = 220;       // object: only for one you offered less on. 220 to 239 are offering less's (docs/proposals/save-plan.md)
		}

		// Inside an order's offer object.
		namespace OfferField
		{
			constexpr std::uint16_t Asked = 1;         // DT_PackageSizes row: what they first asked for
			// Only while they're thinking about it:
			constexpr std::uint16_t Offered = 2;       // DT_PackageSizes row
			constexpr std::uint16_t AnswerMinute = 3;
			constexpr std::uint16_t Price = 4;
		}

		namespace BillsField
		{
			constexpr std::uint16_t Bill = 1;        // one object per bill, repeated
			constexpr std::uint16_t Evicted = 2;
		}

		// Inside a bill object.
		namespace BillField
		{
			constexpr std::uint16_t Name = 1;        // DT_Bills row
			constexpr std::uint16_t NextDueDay = 2;
			constexpr std::uint16_t DaysLate = 3;
		}

		// The shared OpenSection, plus a check that the section is there at all: the
		// money side is three sections that only make sense together.
		bool Open(const FSection* Section, std::uint16_t CurrentVersion, const char* What, FFieldReader& OutReader, std::string& OutProblem)
		{
			if (Section == nullptr)
			{
				OutProblem = std::string("The save has no ") + What + ", so the money side is incomplete.";
				return false;
			}
			return OpenSection(*Section, CurrentVersion, What, OutReader, OutProblem);
		}

		template <typename RowType>
		int IndexByName(const std::vector<RowType>& Rows, const std::string& Name)
		{
			for (size_t Index = 0; Index < Rows.size(); ++Index)
			{
				if (SameRowName(Rows[Index].Name, Name))
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}

		template <typename RowType>
		std::string NameOf(const std::vector<RowType>& Rows, int Index)
		{
			return Index >= 0 && Index < static_cast<int>(Rows.size()) ? Rows[static_cast<size_t>(Index)].Name : std::string();
		}

		// How far a regular has come with bigger bags, if they have.
		void WriteBigger(FFieldWriter& Out, const EconomySim::FSetup& Setup, const EconomySim::FBiggerBag& Bigger)
		{
			const std::string Package = NameOf(Setup.PackageSizes, Bigger.Package);
			if (Package.empty() && Bigger.FairBags == 0 && !(Bigger.LastScale > 0.f) && !Bigger.bToSay && !Bigger.bBought)
			{
				return; // so a save without bigger bags stays byte for byte as it was
			}
			FFieldWriter Object;
			if (!Package.empty())
			{
				Object.WriteString(BiggerField::Package, Package);
			}
			if (Bigger.FairBags != 0)
			{
				Object.WriteInt32(BiggerField::FairBags, Bigger.FairBags);
			}
			if (Bigger.LastScale > 0.f)
			{
				Object.WriteFloat(BiggerField::LastScale, Bigger.LastScale);
			}
			if (Bigger.bToSay)
			{
				Object.WriteBool(BiggerField::ToSay, true);
			}
			if (Bigger.bBought)
			{
				Object.WriteBool(BiggerField::Bought, true);
			}
			Out.WriteObject(CustomerField::Bigger, Object);
		}

		// False when the values are damaged. A size that has left the tables puts them back on their usual one.
		bool ReadBigger(const FFieldReader& In, const EconomySim::FSetup& Setup, const std::string& Customer, EconomySim::FBiggerBag& Out,
			std::vector<std::string>& OutNotes)
		{
			Out = EconomySim::FBiggerBag();
			if (!In.Has(CustomerField::Bigger))
			{
				return true;
			}
			FFieldReader Object;
			std::string Package;
			if (!In.ReadObject(CustomerField::Bigger, Object) || !Object.IsValid())
			{
				return false;
			}
			Object.ReadString(BiggerField::Package, Package);
			Object.ReadInt32(BiggerField::FairBags, Out.FairBags);
			Object.ReadFloat(BiggerField::LastScale, Out.LastScale);
			Object.ReadBool(BiggerField::ToSay, Out.bToSay);
			Object.ReadBool(BiggerField::Bought, Out.bBought);
			if (!Limits::IsCount(Out.FairBags) || !std::isfinite(Out.LastScale) || Out.LastScale < 0.f || Out.LastScale > EconomySim::MostScale)
			{
				return false;
			}
			Out.Package = IndexByName(Setup.PackageSizes, Package);
			if (Out.Package < 0 && !Package.empty())
			{
				OutNotes.push_back(Customer + " was ordering a bag called " + Package + ", which is no longer in the data tables, so they're back on their usual one.");
				Out.FairBags = 0;
				Out.bToSay = false;
			}
			return true;
		}

		// What an order remembers about being offered less, if it was.
		void WriteOffer(FFieldWriter& Out, const EconomySim::FSetup& Setup, const EconomySim::FOrder& Order)
		{
			const std::string Asked = NameOf(Setup.PackageSizes, Order.Offer.Asked);
			if (Asked.empty())
			{
				return;
			}
			FFieldWriter Object;
			Object.WriteString(OfferField::Asked, Asked);
			if (Order.Status == EconomySim::EOrderStatus::Offered)
			{
				Object.WriteString(OfferField::Offered, NameOf(Setup.PackageSizes, Order.Offer.Offered));
				Object.WriteInt64(OfferField::AnswerMinute, Order.Offer.AnswerMinute);
				Object.WriteInt64(OfferField::Price, Order.Offer.Price);
			}
			Out.WriteObject(OrderField::Offer, Object);
		}

		// Reads it back into an order whose status and size are already read. False when it is damaged.
		// An offer that can't be answered any more, because a size is no longer in the tables or the
		// offer is missing, is taken back: the order waits for your answer again.
		bool ReadOffer(const FFieldReader& In, const EconomySim::FSetup& Setup, EconomySim::FOrder& InOut, std::vector<std::string>& OutNotes)
		{
			const bool bThinking = InOut.Status == EconomySim::EOrderStatus::Offered;
			EconomySim::FOrderOffer Offer;
			if (In.Has(OrderField::Offer))
			{
				FFieldReader Object;
				if (!In.ReadObject(OrderField::Offer, Object) || !Object.IsValid())
				{
					return false;
				}
				std::string Asked;
				std::string Offered;
				Object.ReadString(OfferField::Asked, Asked);
				Object.ReadString(OfferField::Offered, Offered);
				Object.ReadInt64(OfferField::AnswerMinute, Offer.AnswerMinute);
				Object.ReadInt64(OfferField::Price, Offer.Price);
				if (!Limits::IsMinute(Offer.AnswerMinute) || !Limits::IsCents(Offer.Price))
				{
					return false;
				}
				Offer.Asked = IndexByName(Setup.PackageSizes, Asked);
				Offer.Offered = IndexByName(Setup.PackageSizes, Offered);
			}
			if (!bThinking)
			{
				InOut.Offer.Asked = Offer.Asked; // nothing else is left of an offer they took
				return true;
			}
			if (Offer.Asked != InOut.Package || Offer.Offered < 0)
			{
				OutNotes.push_back("The smaller bag offered on order " + std::to_string(InOut.Id) + " no longer matches the data tables, so the order waits for your answer again.");
				InOut.Status = EconomySim::EOrderStatus::Texted;
				return true;
			}
			// Never past their knock, or a damaged number would keep them thinking for good.
			Offer.AnswerMinute = std::min(Offer.AnswerMinute, InOut.VisitMinute);
			InOut.Offer = Offer;
			return true;
		}

		void WriteLedger(FFieldWriter& Out, std::uint16_t Tag, const EconomySim::FDayLedger& Ledger)
		{
			FFieldWriter Object;
			Object.WriteInt32(LedgerField::Day, Ledger.Day);
			Object.WriteInt64(LedgerField::MoneyIn, Ledger.MoneyIn);
			Object.WriteInt64(LedgerField::MoneyOut, Ledger.MoneyOut);
			Object.WriteInt32(LedgerField::BagsSold, Ledger.BagsSold);
			Object.WriteFloat(LedgerField::GramsSold, Ledger.GramsSold);
			Object.WriteInt32(LedgerField::OrdersTexted, Ledger.OrdersTexted);
			Object.WriteInt32(LedgerField::CustomersLost, Ledger.CustomersLost);
			Object.WriteInt64(LedgerField::CashAtEnd, Ledger.CashAtEnd);
			Object.WriteInt64(LedgerField::Tips, Ledger.Tips);
			Object.WriteInt64(LedgerField::CreditGiven, Ledger.CreditGiven);
			Object.WriteInt64(LedgerField::CreditRepaid, Ledger.CreditRepaid);
			if (Ledger.CustomersSick != 0) // left out on a good day, so version one's save stays as it was
			{
				Object.WriteInt32(LedgerField::CustomersSick, Ledger.CustomersSick);
			}
			if (Ledger.PreRollsSold != 0) // the same way
			{
				Object.WriteInt32(LedgerField::PreRollsSold, Ledger.PreRollsSold);
			}
			Out.WriteObject(Tag, Object);
		}

		bool ReadLedger(const FFieldReader& In, std::uint16_t Tag, EconomySim::FDayLedger& Out)
		{
			if (!In.Has(Tag))
			{
				return true; // not saved: keeps its fresh value
			}
			FFieldReader Object;
			if (!In.ReadObject(Tag, Object) || !Object.IsValid())
			{
				return false;
			}
			EconomySim::FDayLedger Ledger = Out;
			Object.ReadInt32(LedgerField::Day, Ledger.Day);
			Object.ReadInt64(LedgerField::MoneyIn, Ledger.MoneyIn);
			Object.ReadInt64(LedgerField::MoneyOut, Ledger.MoneyOut);
			Object.ReadInt32(LedgerField::BagsSold, Ledger.BagsSold);
			Object.ReadFloat(LedgerField::GramsSold, Ledger.GramsSold);
			Object.ReadInt32(LedgerField::OrdersTexted, Ledger.OrdersTexted);
			Object.ReadInt32(LedgerField::CustomersLost, Ledger.CustomersLost);
			Object.ReadInt64(LedgerField::CashAtEnd, Ledger.CashAtEnd);
			Object.ReadInt64(LedgerField::Tips, Ledger.Tips);
			Object.ReadInt64(LedgerField::CreditGiven, Ledger.CreditGiven);
			Object.ReadInt64(LedgerField::CreditRepaid, Ledger.CreditRepaid);
			Object.ReadInt32(LedgerField::CustomersSick, Ledger.CustomersSick);
			Object.ReadInt32(LedgerField::PreRollsSold, Ledger.PreRollsSold);
			const bool bSensible = Limits::IsDay(Ledger.Day) && Limits::IsCents(Ledger.MoneyIn) && Limits::IsCents(Ledger.MoneyOut)
				&& Limits::IsCount(Ledger.BagsSold) && Limits::IsAmount(Ledger.GramsSold) && Limits::IsCount(Ledger.OrdersTexted)
				&& Limits::IsCount(Ledger.CustomersLost) && Limits::IsCents(Ledger.CashAtEnd)
				&& Limits::IsCents(Ledger.Tips) && Limits::IsCents(Ledger.CreditGiven) && Limits::IsCents(Ledger.CreditRepaid)
				&& Limits::IsCount(Ledger.CustomersSick) && Limits::IsCount(Ledger.PreRollsSold);
			if (!bSensible)
			{
				return false;
			}
			Out = Ledger;
			return true;
		}
	}

	FEconomySave WriteEconomy(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup)
	{
		FEconomySave Save;

		FFieldWriter Money;
		Money.WriteInt64(MoneyField::Minute, Economy.Minute);
		Money.WriteInt64(MoneyField::Cash, Economy.Cash);
		Money.WriteInt64(MoneyField::PricePerGram, Economy.PricePerGram);
		WriteLedger(Money, MoneyField::Today, Economy.Today);
		WriteLedger(Money, MoneyField::Yesterday, Economy.Yesterday);
		Save.Money = FinishSection(MoneyVersion, Money);

		FFieldWriter Orders;
		for (size_t Index = 0; Index < Economy.Customers.size() && Index < Setup.Customers.size(); ++Index)
		{
			const EconomySim::FCustomerState& State = Economy.Customers[Index];
			Orders.WriteObjectWith(OrdersField::Customer, [&](FFieldWriter& Customer)
			{
				Customer.WriteString(CustomerField::Name, Setup.Customers[Index].Name);
				Customer.WriteDouble(CustomerField::Urge, State.Urge);
				Customer.WriteInt64(CustomerField::BudgetLeft, State.BudgetLeft);
				Customer.WriteBool(CustomerField::HasTexted, State.bHasTexted);
				Customer.WriteInt32(CustomerField::Visits, State.Visits);
				WriteCustomerHaggle(Customer, State.Haggle); // value 200, see HaggleSave.h
				WriteBigger(Customer, Setup, State.Bigger);
			});
		}
		for (const EconomySim::FOrder& Order : Economy.Orders)
		{
			FFieldWriter Object;
			Object.WriteInt32(OrderField::Id, Order.Id);
			Object.WriteString(OrderField::Customer, NameOf(Setup.Customers, Order.Customer));
			Object.WriteString(OrderField::Package, NameOf(Setup.PackageSizes, Order.Package));
			Object.WriteInt32(OrderField::Status, static_cast<std::int32_t>(Order.Status));
			Object.WriteBool(OrderField::FirstOrder, Order.bFirstOrder);
			Object.WriteInt64(OrderField::TextMinute, Order.TextMinute);
			Object.WriteInt64(OrderField::VisitMinute, Order.VisitMinute);
			Object.WriteInt64(OrderField::LeaveMinute, Order.LeaveMinute);
			Object.WriteFloat(OrderField::BagGrams, Order.Bag.Grams);
			Object.WriteInt32(OrderField::BagGrade, static_cast<std::int32_t>(Order.Bag.Grade));
			Object.WriteInt64(OrderField::AskPrice, Order.AskPrice);
			Object.WriteInt64(OrderField::OfferPrice, Order.OfferPrice);
			Object.WriteInt64(OrderField::MiddlePrice, Order.MiddlePrice);
			Object.WriteBool(OrderField::OnCredit, Order.bOnCredit);
			Object.WriteInt64(OrderField::KnockMinute, Order.KnockMinute);
			Object.WriteBool(OrderField::WaitingSent, Order.bWaitingSent);
			Object.WriteBool(OrderField::DoorAnswered, Order.bDoorAnswered);
			if (Order.Bag.Safety != EconomySim::FBag{}.Safety) // left out for a clean bag, the same way
			{
				Object.WriteFloat(OrderField::BagSafety, Order.Bag.Safety);
			}
			if (Order.PreRolls != 0) // the same way
			{
				Object.WriteInt32(OrderField::PreRolls, Order.PreRolls);
			}
			if (Order.Bag.Score != EconomySim::FBag{}.Score) // the same way
			{
				Object.WriteFloat(OrderField::BagScore, Order.Bag.Score);
			}
			if (Order.bBringIt) // the same way
			{
				Object.WriteBool(OrderField::BringIt, true);
			}
			WriteOrderHaggle(Object, Order, Setup); // value 200, see HaggleSave.h
			WriteOffer(Object, Setup, Order);
			Orders.WriteObject(OrdersField::Order, Object);
		}
		Orders.WriteInt32(OrdersField::NextOrderId, Economy.NextOrderId);
		Orders.WriteUInt64(OrdersField::RandomState, Economy.RandomState);
		if (Economy.OffersRandomState != 0) // left out until somebody was offered less, so every other save stays as it was
		{
			Orders.WriteUInt64(OrdersField::OffersRandomState, Economy.OffersRandomState);
		}
		Save.Orders = FinishSection(OrdersVersion, Orders);

		FFieldWriter Bills;
		for (size_t Index = 0; Index < Economy.Bills.size() && Index < Setup.Bills.size(); ++Index)
		{
			FFieldWriter Bill;
			Bill.WriteString(BillField::Name, Setup.Bills[Index].Name);
			Bill.WriteInt32(BillField::NextDueDay, Economy.Bills[Index].NextDueDay);
			Bill.WriteInt32(BillField::DaysLate, Economy.Bills[Index].DaysLate);
			Bills.WriteObject(BillsField::Bill, Bill);
		}
		Bills.WriteBool(BillsField::Evicted, Economy.bEvicted);
		Save.Bills = FinishSection(BillsVersion, Bills);

		if (Setup.Trust.bEnabled)
		{
			Save.Regulars = WriteRegulars(CaptureRegulars(Economy, Setup));
			Save.bHasRegulars = true;
		}

		return Save;
	}

	std::vector<FChange> EconomyChanges(const FEconomySave& Save)
	{
		std::vector<FChange> Changes(Save.bHasRegulars ? 4 : 3);
		Changes[0].Id = FSectionId{ Section::Money, "" };
		Changes[0].Section = Save.Money;
		Changes[1].Id = FSectionId{ Section::Orders, "" };
		Changes[1].Section = Save.Orders;
		Changes[2].Id = FSectionId{ Section::Bills, "" };
		Changes[2].Section = Save.Bills;
		if (Save.bHasRegulars)
		{
			Changes[3].Id = FSectionId{ Section::Regulars, "" };
			Changes[3].Section = Save.Regulars;
		}
		return Changes;
	}

	bool ReadEconomyMinute(const FSection& MoneySection, std::int64_t& OutMinute)
	{
		FFieldReader Money;
		std::string Problem;
		std::int64_t Minute = 0;
		if (!Open(&MoneySection, MoneyVersion, "cash jar", Money, Problem) || !Money.ReadInt64(MoneyField::Minute, Minute) || !Limits::IsMinute(Minute))
		{
			return false;
		}
		OutMinute = Minute;
		return true;
	}

	bool ReadEconomy(const FSection* MoneySection, const FSection* OrdersSection, const FSection* BillsSection, const EconomySim::FSetup& Setup,
		EconomySim::FEconomy& InOut, std::vector<std::string>& OutNotes, std::string& OutProblem)
	{
		return ReadEconomy(MoneySection, OrdersSection, BillsSection, nullptr, Setup, InOut, OutNotes, OutProblem);
	}

	bool ReadEconomy(const FSection* MoneySection, const FSection* OrdersSection, const FSection* BillsSection, const FSection* RegularsSection,
		const EconomySim::FSetup& Setup, EconomySim::FEconomy& InOut, std::vector<std::string>& OutNotes, std::string& OutProblem)
	{
		FFieldReader Money;
		FFieldReader Orders;
		FFieldReader Bills;
		if (!Open(MoneySection, MoneyVersion, "cash jar", Money, OutProblem)
			|| !Open(OrdersSection, OrdersVersion, "customers and orders", Orders, OutProblem)
			|| !Open(BillsSection, BillsVersion, "rent and bills", Bills, OutProblem))
		{
			return false;
		}

		FRegularsSave SavedRegulars;
		if (RegularsSection != nullptr && !ReadRegulars(*RegularsSection, SavedRegulars, OutProblem))
		{
			return false;
		}

		if (InOut.Customers.size() != Setup.Customers.size() || InOut.Regulars.size() != Setup.Customers.size() || InOut.Bills.size() != Setup.Bills.size())
		{
			OutProblem = "The money side can only be loaded into a fresh economy made from the same data tables.";
			return false;
		}

		// Read into a copy, so a refused save leaves the fresh economy untouched.
		EconomySim::FEconomy Economy = InOut;
		std::vector<std::string> Notes;

		// ---- Money ----
		// Every save has the time and the cash. Without them these bytes are something
		// else, and must not load as a fresh jar.
		const bool bIsMoney = Money.ReadInt64(MoneyField::Minute, Economy.Minute) && Money.ReadInt64(MoneyField::Cash, Economy.Cash);
		EconomySim::FCents Price = Economy.PricePerGram;
		Money.ReadInt64(MoneyField::PricePerGram, Price);
		if (!bIsMoney || !Limits::IsMinute(Economy.Minute) || !Limits::IsCents(Economy.Cash) || !Limits::IsCents(Price)
			|| !ReadLedger(Money, MoneyField::Today, Economy.Today) || !ReadLedger(Money, MoneyField::Yesterday, Economy.Yesterday))
		{
			OutProblem = "The cash jar in the save is damaged.";
			return false;
		}
		// The price limits are tuning, so a patch that moves them reaches the saved price too.
		EconomySim::SetPricePerGram(Economy, Setup, Price);

		// ---- Customers ----
		for (const FFieldReader& Object : Orders.ReadObjects(OrdersField::Customer))
		{
			std::string Name;
			if (!Object.IsValid() || !Object.ReadString(CustomerField::Name, Name) || Name.empty())
			{
				OutProblem = "A customer in the save is damaged.";
				return false;
			}
			const int Index = IndexByName(Setup.Customers, Name);
			if (Index < 0)
			{
				Notes.push_back("The save's customer " + Name + " is no longer in DT_Customers, so they were left out.");
				continue;
			}
			EconomySim::FCustomerState State = Economy.Customers[static_cast<size_t>(Index)];
			Object.ReadDouble(CustomerField::Urge, State.Urge);
			Object.ReadInt64(CustomerField::BudgetLeft, State.BudgetLeft);
			Object.ReadBool(CustomerField::HasTexted, State.bHasTexted);
			Object.ReadInt32(CustomerField::Visits, State.Visits);
			if (!Limits::IsNumber(State.Urge) || State.Urge < -1.0 // extra they paid for puts it below 0
				|| !Limits::IsCents(State.BudgetLeft) || !Limits::IsCount(State.Visits) || !ReadCustomerHaggle(Object, State.Haggle)
				|| !ReadBigger(Object, Setup, Name, State.Bigger, Notes))
			{
				OutProblem = "A customer in the save is damaged.";
				return false;
			}
			Economy.Customers[static_cast<size_t>(Index)] = State;
		}

		// ---- Open orders ----
		Economy.Orders.clear();
		std::set<int> Ids;
		int HighestId = 0;
		for (const FFieldReader& Object : Orders.ReadObjects(OrdersField::Order))
		{
			EconomySim::FOrder Order;
			std::string Customer;
			std::string Package;
			std::int32_t Status = -1;
			std::int32_t Grade = static_cast<std::int32_t>(Order.Bag.Grade);
			Object.ReadInt32(OrderField::Id, Order.Id);
			Object.ReadString(OrderField::Customer, Customer);
			Object.ReadString(OrderField::Package, Package);
			Object.ReadInt32(OrderField::Status, Status);
			Object.ReadBool(OrderField::FirstOrder, Order.bFirstOrder);
			Object.ReadInt64(OrderField::TextMinute, Order.TextMinute);
			Object.ReadInt64(OrderField::VisitMinute, Order.VisitMinute);
			Object.ReadInt64(OrderField::LeaveMinute, Order.LeaveMinute);
			Object.ReadFloat(OrderField::BagGrams, Order.Bag.Grams);
			Object.ReadInt32(OrderField::BagGrade, Grade);
			Object.ReadInt64(OrderField::AskPrice, Order.AskPrice);
			Object.ReadInt64(OrderField::OfferPrice, Order.OfferPrice);
			Object.ReadInt64(OrderField::MiddlePrice, Order.MiddlePrice);
			Object.ReadBool(OrderField::OnCredit, Order.bOnCredit);
			Object.ReadInt64(OrderField::KnockMinute, Order.KnockMinute);
			Object.ReadBool(OrderField::WaitingSent, Order.bWaitingSent);
			Object.ReadBool(OrderField::DoorAnswered, Order.bDoorAnswered);
			Object.ReadFloat(OrderField::BagSafety, Order.Bag.Safety);
			Object.ReadInt32(OrderField::PreRolls, Order.PreRolls);
			Object.ReadFloat(OrderField::BagScore, Order.Bag.Score); // missing: not known, -1
			Object.ReadBool(OrderField::BringIt, Order.bBringIt);
			const bool bSensible = Object.IsValid() && Order.Id > 0 && Order.Id < Limits::HighestCount && Ids.count(Order.Id) == 0
				&& Status >= static_cast<std::int32_t>(EconomySim::EOrderStatus::Planned)
				&& Status <= static_cast<std::int32_t>(EconomySim::EOrderStatus::Offered)
				&& Grade >= 0 && Grade < EconomySim::GradeCount
				&& Limits::IsAmount(Order.Bag.Grams) && Limits::IsAmount(Order.Bag.Safety)
				&& Limits::IsMinute(Order.TextMinute) && Limits::IsMinute(Order.VisitMinute)
				&& Limits::IsMinute(Order.LeaveMinute) && Limits::IsMinute(Order.KnockMinute)
				&& Limits::IsCents(Order.AskPrice) && Limits::IsCents(Order.OfferPrice) && Limits::IsCents(Order.MiddlePrice)
				&& Limits::IsCount(Order.PreRolls)
				&& Limits::IsNumber(Order.Bag.Score) // the shelf lets a report card hold any number, and the price is level past the ends
				&& ReadOrderHaggle(Object, Setup, static_cast<EconomySim::EOrderStatus>(Status), Order, Notes);
			if (!bSensible)
			{
				OutProblem = "An order in the save is damaged.";
				return false;
			}
			Ids.insert(Order.Id);
			HighestId = std::max(HighestId, Order.Id);
			Order.Customer = IndexByName(Setup.Customers, Customer);
			Order.Package = IndexByName(Setup.PackageSizes, Package);
			if (Order.Customer < 0 || Order.Package < 0)
			{
				Notes.push_back("An order from " + Customer + " for " + Package + " no longer matches the data tables, so it was left out.");
				continue;
			}
			Order.Status = static_cast<EconomySim::EOrderStatus>(Status);
			Order.bBringIt = Order.bBringIt && Order.Status >= EconomySim::EOrderStatus::Accepted && Order.Status != EconomySim::EOrderStatus::Offered;
			Order.Bag.Grade = static_cast<PlantSim::EGrade>(Grade);
			if (!ReadOffer(Object, Setup, Order, Notes))
			{
				OutProblem = "An order in the save is damaged.";
				return false;
			}
			Economy.Orders.push_back(Order);
		}
		// Every save has the next order's number and the random stream, orders or not.
		if (!Orders.ReadInt32(OrdersField::NextOrderId, Economy.NextOrderId) || !Limits::IsCount(Economy.NextOrderId)
			|| !Orders.ReadUInt64(OrdersField::RandomState, Economy.RandomState))
		{
			OutProblem = "The customers and orders in the save are damaged.";
			return false;
		}
		Orders.ReadUInt64(OrdersField::OffersRandomState, Economy.OffersRandomState); // missing: nobody was offered less yet
		Economy.NextOrderId = std::max(Economy.NextOrderId, HighestId + 1); // a new order never reuses an id

		// ---- Bills ----
		const int Today = EconomySim::DayOf(Economy.Minute);
		std::vector<bool> FromSave(Setup.Bills.size(), false);
		for (const FFieldReader& Object : Bills.ReadObjects(BillsField::Bill))
		{
			std::string Name;
			if (!Object.IsValid() || !Object.ReadString(BillField::Name, Name) || Name.empty())
			{
				OutProblem = "A bill in the save is damaged.";
				return false;
			}
			const int Index = IndexByName(Setup.Bills, Name);
			if (Index < 0)
			{
				Notes.push_back("The save's bill " + Name + " is no longer in DT_Bills, so it was left out.");
				continue;
			}
			EconomySim::FBillState State = Economy.Bills[static_cast<size_t>(Index)];
			Object.ReadInt32(BillField::NextDueDay, State.NextDueDay);
			Object.ReadInt32(BillField::DaysLate, State.DaysLate);
			if (State.NextDueDay < 1 || !Limits::IsDay(State.NextDueDay) || !Limits::IsDay(State.DaysLate))
			{
				OutProblem = "A bill in the save is damaged.";
				return false;
			}
			Economy.Bills[static_cast<size_t>(Index)] = State;
			FromSave[static_cast<size_t>(Index)] = true;
		}
		// A bill added to the tables since this run began, as rent was, starts at its next due day after today:
		// due tonight, it could end a run whose player never had a day to save up for it.
		for (size_t Index = 0; Index < Setup.Bills.size(); ++Index)
		{
			if (!FromSave[Index])
			{
				Economy.Bills[Index].NextDueDay = EconomySim::FirstDueDayAfter(Setup.Bills[Index], Today);
			}
		}
		if (!Bills.ReadBool(BillsField::Evicted, Economy.bEvicted)) // every save says it, evicted or not
		{
			OutProblem = "The rent and bills in the save are damaged.";
			return false;
		}

		// ---- Regulars (version 3) ----
		if (RegularsSection != nullptr)
		{
			const int Dropped = RestoreRegulars(SavedRegulars, Setup, Economy);
			if (Dropped > 0)
			{
				Notes.push_back(std::to_string(Dropped) + " of the save's regulars are no longer in DT_Customers, so what they remembered was left out.");
			}
		}

		InOut = Economy;
		OutNotes.insert(OutNotes.end(), Notes.begin(), Notes.end());
		return true;
	}
}
