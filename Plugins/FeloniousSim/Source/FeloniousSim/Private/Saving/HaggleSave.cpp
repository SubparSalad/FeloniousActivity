// What haggling adds to the save. See HaggleSave.h, which lists the value numbers.

#include "Saving/HaggleSave.h"

#include "RowNames.h"
#include "SaveLimits.h"

namespace SaveSim
{
	namespace
	{
		namespace OrderHaggleField
		{
			constexpr std::uint16_t Dice = 1;
			constexpr std::uint16_t Reason = 2;
			constexpr std::uint16_t Open = 3;
			constexpr std::uint16_t Text = 4;
			constexpr std::uint16_t ReasonTrue = 5;
			constexpr std::uint16_t ByWeight = 6;
			constexpr std::uint16_t TurnedDownExtra = 7;
			constexpr std::uint16_t ShownGrams = 8;
		}

		namespace CustomerHaggleField
		{
			constexpr std::uint16_t RemembersThinBag = 1;
			constexpr std::uint16_t LastGrade = 2;
			constexpr std::uint16_t LastScore = 3;
		}
	}

	void WriteOrderHaggle(FFieldWriter& Out, const EconomySim::FOrder& Order, const EconomySim::FSetup& Setup)
	{
		const HaggleSim::FOrderHaggle& Haggle = Order.Haggle;
		FFieldWriter Object;
		if (Haggle.Dice != 0)
		{
			Object.WriteUInt64(OrderHaggleField::Dice, Haggle.Dice);
		}
		if (Haggle.Reason >= 0 && Haggle.Reason < static_cast<int>(Setup.Haggle.Reasons.size()))
		{
			Object.WriteString(OrderHaggleField::Reason, Setup.Haggle.Reasons[static_cast<size_t>(Haggle.Reason)].Name);
		}
		if (Haggle.Open != HaggleSim::EOpenOffer::None)
		{
			Object.WriteInt32(OrderHaggleField::Open, static_cast<std::int32_t>(Haggle.Open));
		}
		if (Haggle.Text != HaggleSim::ETextPush::None)
		{
			Object.WriteInt32(OrderHaggleField::Text, static_cast<std::int32_t>(Haggle.Text));
		}
		if (Haggle.bReasonTrue)
		{
			Object.WriteBool(OrderHaggleField::ReasonTrue, true);
		}
		if (Haggle.bByWeight)
		{
			Object.WriteBool(OrderHaggleField::ByWeight, true);
		}
		if (Haggle.bTurnedDownExtra)
		{
			Object.WriteBool(OrderHaggleField::TurnedDownExtra, true);
		}
		if (Order.Bag.ShownGrams != EconomySim::FBag{}.ShownGrams)
		{
			Object.WriteFloat(OrderHaggleField::ShownGrams, Order.Bag.ShownGrams);
		}
		if (!Object.Bytes().empty())
		{
			Out.WriteObject(HaggleObjectField, Object);
		}
	}

	void WriteCustomerHaggle(FFieldWriter& Out, const HaggleSim::FCustomerHaggle& Haggle)
	{
		const HaggleSim::FCustomerHaggle Fresh;
		FFieldWriter Object;
		if (Haggle.bRemembersThinBag)
		{
			Object.WriteBool(CustomerHaggleField::RemembersThinBag, true);
		}
		if (Haggle.LastGrade != Fresh.LastGrade)
		{
			Object.WriteInt32(CustomerHaggleField::LastGrade, Haggle.LastGrade);
		}
		if (Haggle.LastScore != Fresh.LastScore)
		{
			Object.WriteFloat(CustomerHaggleField::LastScore, Haggle.LastScore);
		}
		if (!Object.Bytes().empty())
		{
			Out.WriteObject(HaggleObjectField, Object);
		}
	}

	bool ReadOrderHaggle(const FFieldReader& In, const EconomySim::FSetup& Setup, EconomySim::EOrderStatus Status, EconomySim::FOrder& InOut,
		std::vector<std::string>& OutNotes)
	{
		if (!In.Has(HaggleObjectField))
		{
			return true; // nothing haggled: everything keeps its default
		}
		FFieldReader Object;
		if (!In.ReadObject(HaggleObjectField, Object) || !Object.IsValid())
		{
			return false;
		}
		HaggleSim::FOrderHaggle Haggle = InOut.Haggle;
		float ShownGrams = InOut.Bag.ShownGrams;
		std::string Reason;
		std::int32_t Open = static_cast<std::int32_t>(Haggle.Open);
		std::int32_t Text = static_cast<std::int32_t>(Haggle.Text);
		Object.ReadUInt64(OrderHaggleField::Dice, Haggle.Dice);
		Object.ReadString(OrderHaggleField::Reason, Reason);
		Object.ReadInt32(OrderHaggleField::Open, Open);
		Object.ReadInt32(OrderHaggleField::Text, Text);
		Object.ReadBool(OrderHaggleField::ReasonTrue, Haggle.bReasonTrue);
		Object.ReadBool(OrderHaggleField::ByWeight, Haggle.bByWeight);
		Object.ReadBool(OrderHaggleField::TurnedDownExtra, Haggle.bTurnedDownExtra);
		Object.ReadFloat(OrderHaggleField::ShownGrams, ShownGrams);
		if (Open < 0 || Open > static_cast<std::int32_t>(HaggleSim::EOpenOffer::ThinBag)
			|| Text < 0 || Text > static_cast<std::int32_t>(HaggleSim::ETextPush::Settled)
			|| !Limits::IsAmount(ShownGrams))
		{
			return false;
		}
		Haggle.Open = static_cast<HaggleSim::EOpenOffer>(Open);
		Haggle.Text = static_cast<HaggleSim::ETextPush>(Text);
		for (size_t Index = 0; !Reason.empty() && Index < Setup.Haggle.Reasons.size() && Haggle.Reason < 0; ++Index)
		{
			if (SameRowName(Setup.Haggle.Reasons[Index].Name, Reason))
			{
				Haggle.Reason = static_cast<int>(Index);
			}
		}
		if (!Reason.empty() && Haggle.Reason < 0)
		{
			OutNotes.push_back("The save's haggling reason " + Reason + " is no longer in DT_HaggleReasons, so the order goes on without it.");
		}
		if (Status != EconomySim::EOrderStatus::Haggling)
		{
			Haggle.Open = HaggleSim::EOpenOffer::None;
		}
		// Without its reason there is no discount to hold out against. The offer they made stands, and
		// holding your price is judged like any price over their usual one.
		if (Haggle.Open == HaggleSim::EOpenOffer::Discount && Haggle.Reason < 0)
		{
			Haggle.Open = HaggleSim::EOpenOffer::OverUsual;
		}
		InOut.Haggle = Haggle;
		InOut.Bag.ShownGrams = ShownGrams;
		return true;
	}

	bool ReadCustomerHaggle(const FFieldReader& In, HaggleSim::FCustomerHaggle& InOut)
	{
		if (!In.Has(HaggleObjectField))
		{
			return true;
		}
		FFieldReader Object;
		if (!In.ReadObject(HaggleObjectField, Object) || !Object.IsValid())
		{
			return false;
		}
		HaggleSim::FCustomerHaggle Haggle = InOut;
		Object.ReadBool(CustomerHaggleField::RemembersThinBag, Haggle.bRemembersThinBag);
		Object.ReadInt32(CustomerHaggleField::LastGrade, Haggle.LastGrade);
		Object.ReadFloat(CustomerHaggleField::LastScore, Haggle.LastScore);
		if (Haggle.LastGrade < -1 || Haggle.LastGrade >= EconomySim::GradeCount || !Limits::IsNumber(Haggle.LastScore))
		{
			return false;
		}
		InOut = Haggle;
		return true;
	}

	EconomySim::FEconomy BeforeTheOffer(EconomySim::FEconomy Economy)
	{
		for (EconomySim::FOrder& Order : Economy.Orders)
		{
			if (Order.Status != EconomySim::EOrderStatus::Haggling || Order.bBringIt) // that's their door, and you have the bag with you
			{
				continue;
			}
			Order.Status = EconomySim::EOrderStatus::AtDoor;
			Order.Bag = EconomySim::FBag{};
			Order.OfferPrice = 0;
			Order.MiddlePrice = 0;
			if (Order.Haggle.Open == HaggleSim::EOpenOffer::Discount) // any other reason is one they gave by text
			{
				Order.Haggle.Reason = -1;
				Order.Haggle.bReasonTrue = false;
			}
			Order.Haggle.Open = HaggleSim::EOpenOffer::None;
			Order.Haggle.bByWeight = false;
		}
		return Economy;
	}
}
