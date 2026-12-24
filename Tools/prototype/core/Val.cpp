// Val, who buys the bud nobody ordered (docs/proposals/cheap-buyer-and-offers.md, part 2).
//
// The rule is the plugin's BulkBuyerSim. This file is what the server does around it: her
// Saturday text, her trolley at the door, what each jar has put in her tin, and the sale.
//
// The tin is kept here as "grams by jar", never in the save, and BulkBuyerSim's tin is made
// from it when it is needed. So a jar that changed since you poured (bagged from, at the
// table) only ever holds less, and nothing can be sold twice.
//
// Commands:  val yes | val no | val put <tray> <grams> | val tip | val close | val now

#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Proto
{
	namespace
	{
		constexpr const char* ValRow = "Val"; // her DT_Characters row, and DT_BulkBuyers'
		constexpr float Crumbs = 0.05f;       // too little to show as a jar with anything in it
		constexpr float MostGramsAsked = 100000.f;

		std::string WordAt(const std::vector<std::string>& Words, std::size_t Index)
		{
			return Index < Words.size() ? Words[Index] : std::string();
		}

		// An amount such as 12.3: digits and one dot, nothing else.
		bool ReadGrams(const std::string& Text, float& Out)
		{
			if (Text.empty() || Text.size() > 12 || Text.find_first_not_of("0123456789.") != std::string::npos
				|| Text.find('.') != Text.rfind('.') || Text.find_first_of("0123456789") == std::string::npos)
			{
				return false;
			}
			Out = static_cast<float>(std::strtod(Text.c_str(), nullptr));
			return true;
		}

		// Cut, never rounded: a jar never offers more than it holds.
		float Tenths(float Grams) { return std::floor(Grams * 10.f + 0.001f) / 10.f; }
	}

	// Jars she can be offered: dry buds, off the branch and off the pan.
	bool FGame::ValCanBuy(const FTray& Tray) const
	{
		return !IsBranchy(Tray) && !IsDamp(Tray) && LooseGrams(Tray) >= Crumbs;
	}

	bool FGame::ValAtDoor() const
	{
		return W.Val.bEnabled && !R.Economy.bEvicted && R.Val.Phase == BulkBuyerSim::EPhase::AtDoor;
	}

	bool FGame::ValExpected() const
	{
		return ValAtDoor() || (W.Val.bEnabled && !R.Economy.bEvicted && R.Val.Phase == BulkBuyerSim::EPhase::ToldYes);
	}

	// A regular at your door is served first: she waits on the stairs.
	bool FGame::ValWaiting() const { return ValAtDoor() && R.Caller == 0; }

	// Dry bud you hold that no accepted order is waiting for. Sealed bags count towards the orders.
	float FGame::ValSpareGrams() const
	{
		float Loose = 0.f;
		for (const FTray& Tray : R.Trays)
		{
			if (ValCanBuy(Tray) && PlantSim::GradeBatch(Tray.Batch, *W.PlantRules).Safety >= W.Val.Rules.RefuseBelowSafety)
			{
				Loose += LooseGrams(Tray);
			}
		}
		float Promised = 0.f;
		for (const EconomySim::FOrder& Order : R.Economy.Orders)
		{
			if (Order.Status == EconomySim::EOrderStatus::Accepted || Order.Status == EconomySim::EOrderStatus::AtDoor
				|| Order.Status == EconomySim::EOrderStatus::Haggling)
			{
				Promised += Setup().PackageSizes[static_cast<std::size_t>(Order.Package)].Grams;
			}
		}
		for (const FShelfBag& Bag : R.Bags)
		{
			Promised -= Bag.Bag.TrueGrams;
		}
		return std::max(0.f, Loose - std::max(0.f, Promised));
	}

	// Which of her lines: one after the other by the week, so the story's dice never move for her.
	void FGame::ValSays(const std::string& Situation, bool bAsText)
	{
		std::vector<const FBarkRow*> Rows;
		for (const FBarkRow& Row : W.Barks)
		{
			if (Row.Speaker == ValRow && Row.Situation == Situation)
			{
				Rows.push_back(&Row);
			}
		}
		if (Rows.empty())
		{
			return;
		}
		const FBarkRow& Row = *Rows[static_cast<std::size_t>(EconomySim::DayOf(Now()) / 7) % Rows.size()];
		FMention Mention;
		Mention.PerGram = W.Val.PaysPerGram;
		const FSpoken Said = Fill(Row.Name, Row.Line, Mention);
		if (!bAsText)
		{
			SayCue(Said, "door");
			return;
		}
		FMessage Message;
		Message.Contact = ValRow;
		Message.Said = Said;
		Message.Minute = Now();
		Deliver(Message, false);
	}

	void FGame::ValEvents(const BulkBuyerSim::FEvents& Events)
	{
		for (const BulkBuyerSim::FEvent& Event : Events)
		{
			if (Event.Type == BulkBuyerSim::EEventType::Texted)
			{
				ValSays("BulkText", true);
				Saved();
			}
			else if (Event.Type == BulkBuyerSim::EEventType::Knocked)
			{
				R.ValTin.clear();
				R.ValGreeted = 0;
				if (!R.bAsleep && !R.bDoorOpen && R.Caller == 0)
				{
					Cue(FJson().Object().Str("cue", "Knock").Str("knock", "Knock_Val").Bool("again", false).Close().Text());
				}
				Saved();
			}
			else
			{
				R.ValTin.clear();
				Saved();
			}
		}
	}

	// After the selling side has reached this minute.
	void FGame::AdvanceVal()
	{
		if (!W.Val.bEnabled)
		{
			return;
		}
		BulkBuyerSim::FEvents Events;
		BulkBuyerSim::AdvanceTo(R.Val, R.Economy, Setup(), W.Val, ValSpareGrams(), Events);
		ValEvents(Events);
		GreetVal();
		SettleVal();
	}

	// Her first words through the gap, once a visit.
	void FGame::GreetVal()
	{
		if (R.bDoorOpen && !R.bAsleep && ValWaiting() && R.ValGreeted != R.Val.VisitMinute)
		{
			R.ValGreeted = R.Val.VisitMinute;
			ValSays("BulkDoor", false);
		}
	}

	// BulkBuyerSim's tin, made from what each jar has put in. False if a jar no longer takes it.
	bool FGame::MakeTin(BulkBuyerSim::FTin& Tin, std::vector<BulkBuyerSim::FJar>& Jars)
	{
		Jars.clear();
		for (FTray& Tray : R.Trays)
		{
			Jars.push_back({ &Tray.Batch, W.PlantRules });
		}
		bool bAll = true;
		for (std::size_t Index = 0; Index < R.Trays.size(); ++Index)
		{
			const auto Put = R.ValTin.find(R.Trays[Index].Key);
			if (Put != R.ValTin.end())
			{
				bAll = BulkBuyerSim::Pour(Tin, R.Val, R.Economy, W.Val, Jars, static_cast<int>(Index), Put->second) == BulkBuyerSim::EResult::Done && bAll;
			}
		}
		return bAll;
	}

	// No jar is in the tin for more than it has loose now.
	void FGame::SettleVal()
	{
		if (!ValAtDoor())
		{
			R.ValTin.clear();
		}
		for (auto Put = R.ValTin.begin(); Put != R.ValTin.end();)
		{
			const FTray* Tray = FindTray(Put->first);
			Put->second = Tray != nullptr && ValCanBuy(*Tray) ? std::min(Put->second, Tenths(LooseGrams(*Tray))) : 0.f;
			Put = Put->second > 0.f ? std::next(Put) : R.ValTin.erase(Put);
		}
		BulkBuyerSim::FTin Tin;
		std::vector<BulkBuyerSim::FJar> Jars;
		R.ValCents = 0;
		if (ValWaiting() && !R.ValTin.empty())
		{
			MakeTin(Tin, Jars);
			R.ValCents = BulkBuyerSim::ValueOf(Tin, Setup(), W.Val, Jars);
		}
	}

	bool FGame::PlayVal(const std::string& Verb, const std::vector<std::string>& Words)
	{
		if (Verb != "val" || !W.Val.bEnabled)
		{
			return false;
		}
		const std::string What = WordAt(Words, 1);
		if (What == "yes" || What == "no")
		{
			if (R.Val.Phase != BulkBuyerSim::EPhase::Texted)
			{
				Refuse("ValNotAsking");
			}
			else if (!BulkBuyerSim::Answer(R.Val, R.Economy, Setup(), W.Val, What == "yes"))
			{
				Refuse("ValTooLate");
			}
			else
			{
				Saved();
			}
		}
		else if (What == "now")
		{
			// For testing, from the playtest page: she texts this minute, whatever the day and however little you have.
			R.Val.Phase = BulkBuyerSim::EPhase::Texted;
			R.Val.TextMinute = Now();
			R.Val.VisitMinute = (Now() / BulkBuyerSim::KnockStepMinutes + 2) * BulkBuyerSim::KnockStepMinutes;
			ValSays("BulkText", true);
			Saved();
		}
		else if (What == "put" || What == "tip" || What == "close")
		{
			if (!R.bDoorOpen)
			{
				Refuse("DoorShut");
			}
			else if (!ValWaiting())
			{
				Refuse("NobodyThere");
			}
			else if (What == "tip")
			{
				R.ValTin.clear();
				SettleVal();
			}
			else if (What == "put")
			{
				ValPut(WordAt(Words, 2), WordAt(Words, 3));
			}
			else
			{
				ValClose();
			}
		}
		else
		{
			return false;
		}
		return true;
	}

	// How much of one jar is in her tin from now on. More than it has, or than the tin takes, is that much.
	void FGame::ValPut(const std::string& Key, const std::string& Amount)
	{
		const FTray* Tray = FindTray(Key);
		float Grams = 0.f;
		if (Tray == nullptr || !ValCanBuy(*Tray))
		{
			Refuse("ValNoJar");
			return;
		}
		if (!ReadGrams(Amount, Grams) || Grams > MostGramsAsked)
		{
			Refuse("BadNumber");
			return;
		}
		if (Grams > 0.f && PlantSim::GradeBatch(Tray->Batch, *W.PlantRules).Safety < W.Val.Rules.RefuseBelowSafety)
		{
			ValSays("BulkMoldy", false);
			Refuse("ValMoldy");
			return;
		}
		float Others = 0.f;
		for (const auto& [Other, Put] : R.ValTin)
		{
			Others += Other == Key ? 0.f : Put;
		}
		const float Room = std::max(0.f, W.Val.Rules.MostGramsPerVisit - Others);
		const float Put = Tenths(std::min({ Grams, Room, LooseGrams(*Tray) }));
		const bool bFills = Put > 0.f && Grams > Put && Put >= Tenths(Room);
		const bool bWasFull = R.ValTin.count(Key) != 0 && R.ValTin[Key] >= Put;
		if (Put > 0.f)
		{
			R.ValTin[Key] = Put;
		}
		else
		{
			R.ValTin.erase(Key);
		}
		if (bFills && !bWasFull)
		{
			ValSays("BulkFull", false);
		}
		SettleVal();
	}

	void FGame::ValClose()
	{
		BulkBuyerSim::FTin Tin;
		std::vector<BulkBuyerSim::FJar> Jars;
		BulkBuyerSim::FEvents Events;
		if (!MakeTin(Tin, Jars))
		{
			Refuse("ValNoJar");
			return;
		}
		const bool bEmpty = Tin.Pours.empty();
		const std::vector<BulkBuyerSim::FPour> Pours = Tin.Pours;
		std::vector<EconomySim::FCents> Worth;
		for (const BulkBuyerSim::FPour& Pour : Pours)
		{
			BulkBuyerSim::FTin One;
			One.Pours = { Pour };
			Worth.push_back(BulkBuyerSim::ValueOf(One, Setup(), W.Val, Jars));
		}
		const EconomySim::FCents Before = R.Economy.Cash;
		const BulkBuyerSim::EResult Result = BulkBuyerSim::Close(Tin, R.Val, R.Economy, Setup(), W.Val, Jars, Events);
		if (Result != BulkBuyerSim::EResult::Done)
		{
			Refuse(Result == BulkBuyerSim::EResult::TooLittle ? "ValTooLittle" : "ValNoJar");
			return;
		}
		R.ValTin.clear();
		R.ValCents = 0;
		if (bEmpty)
		{
			ValSays("BulkEmpty", false);
			Saved();
			return;
		}
		// The log and each harvest's last line get every jar's share of the whole dollars, the last one what is left.
		const EconomySim::FCents Paid = R.Economy.Cash - Before;
		EconomySim::FCents Sum = 0;
		for (const EconomySim::FCents Cents : Worth)
		{
			Sum += Cents;
		}
		EconomySim::FCents Left = Paid;
		float Grams = 0.f;
		for (std::size_t Index = 0; Index < Pours.size(); ++Index)
		{
			FTray& Tray = R.Trays[static_cast<std::size_t>(Pours[Index].Jar)];
			const float Out = static_cast<float>(Pours[Index].Grams);
			const EconomySim::FCents Share = Index + 1 == Pours.size() ? Left : Sum > 0 ? Paid * Worth[Index] / Sum : 0;
			Left -= Share;
			Grams += Out;
			Tray.SoldGrams += Out;
			Tray.Made += Share;
			Log(SessionSim::BulkSold(Tray.Key, Out, Share));
			ClampPour(Tray);
		}
		SettlePanNow();
		Cue(FJson().Object().Str("cue", "ValPaid").Int("cents", Paid).Fixed("grams", Grams, 1).Close().Text());
		ValSays("BulkPaid", false);
		Saved();
	}

	std::string FGame::ValJson() const
	{
		if (!W.Val.bEnabled)
		{
			return "null";
		}
		const bool bHere = ValWaiting() && !R.Economy.bEvicted;
		float InTin = 0.f;
		for (const auto& [Key, Put] : R.ValTin)
		{
			InTin += Put;
		}
		FJson Json;
		Json.Object().Bool("asking", R.Val.Phase == BulkBuyerSim::EPhase::Texted).Bool("coming", R.Val.Phase == BulkBuyerSim::EPhase::ToldYes);
		Json.Int("visitMinute", R.Val.VisitMinute).Bool("here", bHere).Int("perGramCents", W.Val.PaysPerGram);
		Json.Fixed("most", W.Val.Rules.MostGramsPerVisit, 1).Fixed("grams", InTin, 1).Int("cents", R.ValCents);
		Json.Fixed("left", std::max(0.f, ValSpareGrams() - InTin), 1);
		// The regular you have seen most, for the line under the tin: what you'd be keeping the rest for.
		const EconomySim::FCustomer* Best = nullptr;
		int BestVisits = 0;
		for (std::size_t Index = 0; Index < std::min(Setup().Customers.size(), R.Economy.Customers.size()); ++Index)
		{
			if (R.Economy.Customers[Index].Visits > BestVisits)
			{
				Best = &Setup().Customers[Index];
				BestVisits = R.Economy.Customers[Index].Visits;
			}
		}
		if (Best == nullptr)
		{
			Json.Null("regular");
		}
		else
		{
			const float Usual = Setup().PackageSizes[static_cast<std::size_t>(Best->UsualOrder)].Grams;
			Json.Object("regular").Str("name", Best->Name).Fixed("grams", Usual, 1).Close();
		}
		Json.Array("jars");
		for (const FTray& Tray : R.Trays)
		{
			if (!bHere || !ValCanBuy(Tray))
			{
				continue;
			}
			const PlantSim::FQuality Quality = PlantSim::GradeBatch(Tray.Batch, *W.PlantRules);
			const auto Put = R.ValTin.find(Tray.Key);
			Json.Object().Str("key", Tray.Key).Str("kind", Tray.bStash ? "stash" : IsGift(Tray) ? "gift" : "harvest");
			Json.Str("name", Product(Tray)).Int("number", Tray.bStash || IsGift(Tray) ? 0 : HarvestNumber(Tray));
			Json.Fixed("has", Tenths(LooseGrams(Tray)), 1).Fixed("put", Put == R.ValTin.end() ? 0.f : Put->second, 1);
			Json.Str("grade", GradeWord(Quality.Grade)).Bool("moldy", Quality.Safety < W.Val.Rules.RefuseBelowSafety).Close();
		}
		return Json.Close().Close().Text();
	}
}
