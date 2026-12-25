// What the screens are told: the reply after every command, the rules once at the
// start, and the hidden numbers for a designer. See Game.h and Tools/prototype/interface.md.

#include "Game.h"

#include "Economy/OfferLess.h"

#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstdlib>

namespace Proto
{
	namespace
	{
		constexpr int LookPlaces = 3; // a thousandth is finer than any screen draws
		constexpr float LookBagGrams = 3.5f; // a tray is priced by the eighth, the bag most regulars buy

		const char* PhaseName(EPhase Phase)
		{
			switch (Phase)
			{
			case EPhase::Title: return "title";
			case EPhase::Awake: return "awake";
			case EPhase::Summary: return "summary";
			case EPhase::Evicted: return "evicted";
			}
			return "title";
		}
	}

	// Where the rules turn the hairs, ripeness is something to read, so the player is told how the
	// plant looks and not how ripe it is: it looks ready once enough hairs have turned, which is
	// before its resin is. Past its best shows on the whole bud, so that is told as it is.
	PlantSim::EStage FGame::LooksOf(const FRunPot& InPot) const
	{
		const PlantSim::EStage Stage = InPot.Plant.Stage;
		if (!InPot.bPlanted || PlantSim::IsMale(InPot.Genes) || !(W.PlantRules->HairsBrownRipeness > 0.f) // a male has no hairs to read
			|| (Stage != PlantSim::EStage::Flowering && Stage != PlantSim::EStage::Ripe))
		{
			return Stage;
		}
		const float Turned = PlantSim::LookOf(InPot.Plant, StrainOf(InPot), *W.PlantRules).BrownHairShare;
		return Turned >= static_cast<float>(W.Tune("LooksReadyHairShare")) ? PlantSim::EStage::Ripe : PlantSim::EStage::Flowering;
	}

	const char* FGame::StageRow(PlantSim::EStage Stage)
	{
		switch (Stage)
		{
		case PlantSim::EStage::Seed: return "Seed";
		case PlantSim::EStage::Seedling: return "Seedling";
		case PlantSim::EStage::Vegetative: return "Vegetative";
		case PlantSim::EStage::Flowering: return "Flowering";
		case PlantSim::EStage::Ripe: return "Ripe";
		case PlantSim::EStage::Overripe: return "Overripe";
		case PlantSim::EStage::Dead: return "Dead";
		}
		return "";
	}

	// ---- The reply

	// Only the parts of the view that changed since the last reply: the phone's texts alone can
	// be longer than everything else together, and the page asks ten times a second.
	std::string FGame::Reply()
	{
		FJson Json;
		Json.Object().Bool("ok", Why.empty()).Str("why", Why).Array("cues");
		for (const std::string& Cue : Cues)
		{
			Json.RawItem(Cue);
		}
		Json.Close().Object("view");
		for (const auto& [Part, Text] : ViewParts())
		{
			std::string& Last = Shown[Part];
			if (Last != Text)
			{
				Json.Raw(Part.c_str(), Text);
				Last = Text;
			}
		}
		return Json.Close().Close().Text();
	}

	std::string FGame::WholeView() const
	{
		FJson Json;
		Json.Object();
		for (const auto& [Part, Text] : ViewParts())
		{
			Json.Raw(Part.c_str(), Text);
		}
		return Json.Close().Text();
	}

	// ---- The view

	std::vector<std::pair<std::string, std::string>> FGame::ViewParts() const
	{
		std::vector<std::pair<std::string, std::string>> Parts;
		const auto Part = [&Parts](const char* Name, const std::string& Json) { Parts.push_back({ Name, Json }); };
		Part("phase", JsonQuote(PhaseName(R.Phase)));
		if (R.Phase == EPhase::Title)
		{
			return Parts; // there is no game yet to show
		}
		const EconomySim::FRules& Rules = Setup().Rules;
		const FMinute Minute = Now();
		const int Day = EconomySim::DayOf(Minute);
		const int Hour = EconomySim::HourOf(Minute);

		{
			const bool bDark = Hour >= static_cast<int>(W.Tune("WindowDarkHour")) || Hour < Rules.WakeUpHour;
			const bool bOrange = Hour >= static_cast<int>(W.Tune("WindowOrangeHour"));
			FJson Json;
			Json.Object().Int("minute", Minute).Int("day", Day).Int("weekday", static_cast<int>(EconomySim::WeekdayOf(Rules, Day)));
			Json.Int("hour", Hour).Int("minuteOfHour", Minute % EconomySim::MinutesPerHour);
			Json.Str("window", bDark ? "dark" : bOrange ? "orange" : "day").Bool("night", IsNight());
			Part("clock", Json.Close().Text());
		}

		Part("closet", FJson().Object().Bool("opened", R.Closet.bDoorOpen).Close().Text());
		Part("light", FJson().Object().Bool("switchOn", R.Closet.bSwitchOn).Bool("lit", RoomIsLit()).Close().Text());
		Part("dial", !OwnsTimer() ? std::string("null") : FJson().Object().Bool("alwaysOn", R.Closet.LampOnHour == R.Closet.LampOffHour)
			.Int("onHour", R.Closet.LampOnHour).Int("offHour", R.Closet.LampOffHour).Str("can", WhyNotSee("dial")).Close().Text());

		const auto PotText = [this](std::size_t Index)
		{
			const FRunPot& InPot = R.Pots[Index];
			const PlantSim::FLook Look = InPot.bPlanted ? PlantSim::LookOf(InPot.Plant, StrainOf(InPot), *W.PlantRules) : PlantSim::FLook();
			const float Water = WaterWithPour(Index);
			const float Shown = std::clamp(Water, 0.f, 1.f);
			const bool bMale = IsMalePlant(Index); // known from the first hour of flowering, never before
			const bool bCanCut = InPot.bPlanted && PlantSim::CanHarvest(InPot.Plant);
			const PlantSim::EStage Looks = LooksOf(InPot);
			const bool bReads = InPot.bPlanted && !bMale && W.PlantRules->HairsBrownRipeness > 0.f
				&& (Looks == PlantSim::EStage::Flowering || Looks == PlantSim::EStage::Ripe || Looks == PlantSim::EStage::Overripe);
			FJson Json;
			Json.Object().Bool("soil", InPot.bSoil).Bool("planted", InPot.bPlanted).Int("seeds", SeedsOf(W.Starter().Row));
			Json.Str("strain", InPot.bPlanted ? InPot.Strain : "");
			Json.Str("stage", InPot.bPlanted ? StageRow(Looks) : "");
			Json.Fixed("size", Look.Size, LookPlaces).Fixed("heightCm", Look.HeightCm, 1).Fixed("budFill", Look.BudFill, LookPlaces);
			Json.Fixed("droop", Look.Droop, LookPlaces).Fixed("yellowing", Look.Yellowing, LookPlaces);
			Json.Fixed("tipBurn", Look.TipBurn, LookPlaces).Fixed("legginess", Look.Legginess, LookPlaces);
			Json.Fixed("soilWater", InPot.bSoil ? Shown : 0.f, LookPlaces);
			Json.Str("soilLook", !InPot.bSoil ? "" : Shown < W.PlantRules->WaterComfortMin ? "pale" : Shown > W.PlantRules->WaterComfortMax ? "soaked" : "dark");
			Json.Bool("rootsSoaked", DaySim::RootsSoaked(Pot(Index), *W.PlantRules));
			Json.Bool("dripping", Held(SeatSim::EThing::Can) && static_cast<int>(Index) == R.PourPot && Water > 1.f);
			// Only where the rules let a plant go hungry is there a bottle. How much food the soil holds is not told: the leaves say it.
			Json.Bool("feeding", W.PlantRules->FeedUseMultiplier > 0.f).Bool("capful", R.bCapfulInCan);
			Json.Str("harvest", !bCanCut ? "no" : Looks == PlantSim::EStage::Ripe ? "ready" : Looks == PlantSim::EStage::Overripe ? "late" : "early");
			Json.Bool("nightLeaves", Look.bNightLeaves).Bool("maleFlowers", Look.bMaleFlowers).Fixed("malesOpen", Look.MaleFlowersOpen, LookPlaces);
			Json.Bool("waitingForNight", Look.bWaitingForNight);
			// What the loupe shows, only once there is a bud to hold it to.
			Json.Bool("loupe", bReads && Look.BudFill > 0.f);
			if (bReads)
			{
				std::uint32_t Shape = 0; // any whole number that stays with this plant, so its bud is drawn the same each time
				std::memcpy(&Shape, &InPot.Plant.RipenShift, sizeof(Shape));
				Json.Fixed("clearShare", Look.ClearShare, LookPlaces).Fixed("cloudyShare", Look.CloudyShare, LookPlaces);
				Json.Fixed("amberShare", Look.AmberShare, LookPlaces).Fixed("hairShare", Look.BrownHairShare, LookPlaces);
				Json.Int("budSeed", static_cast<int>((Shape ^ static_cast<std::uint32_t>(R.Seed)) & 0xffffffu));
			}
			if (InPot.bPlanted && !PlantSim::ProductOf(R.Book, InPot.Line).empty())
			{
				Json.Str("cross", StrainTitle(InPot.Line.Own.Strain)); // its strain row is only the plant it came off
			}
			if (HasLooseSeeds() && InPot.bPlanted && InPot.Genes.bSeeded)
			{
				// Dark only if they can sprout: those of a female's own pollen never do, however old (RipeSeedCount).
				const bool bCanSprout = !InPot.Genes.bFatherSexReversed || W.GeneticsRules->bPlayerBreeding;
				Json.Str("seeded", bCanSprout && PlantSim::SeedRipeness(InPot.Genes, InPot.Plant, *W.GeneticsRules) >= 1.f ? "dark" : "pale");
			}
			if (JointShows(Index))
			{
				Json.Object("joint").Bool("male", bMale).Bool("open", bMale && InPot.Plant.FlowerProgress >= W.GeneticsRules->PollenFromFlowerProgress)
					.Bool("looked", InPot.bJointSeen).Close();
			}
			return Json.Close().Text();
		};
		Part("pot", PotText(0));

		// The shelf of seed envelopes, in a run with loose seeds.
		if (HasLooseSeeds())
		{
			FJson Json;
			Json.Object().Int("shelf", W.Shelf.EnvelopesKept).Int("over", PlantSim::EnvelopesOver(R.Book, W.Shelf)).Array("list");
			for (const PlantSim::FEnvelope& Envelope : R.Book.Envelopes)
			{
				Json.Object().Int("lot", Envelope.Lot).Str("name", StrainTitle(Envelope.Line.Strain)).Int("seeds", Envelope.Seeds - Envelope.Planted);
				if (!GivenName(Envelope.Line.Strain).empty() && PlantSim::FindCross(R.Book, Envelope.Line.Strain) != nullptr)
				{
					Json.Str("of", ParentsOf(Envelope.Line.Strain)); // a named cross still says what it was bred from
				}
				if (Envelope.Line.Generation >= 2) // F2 and later, as breeders write it
				{
					Json.Int("generation", Envelope.Line.Generation);
				}
				Json.Close();
			}
			Part("envelopes", Json.Close().Close().Text());
		}
		else
		{
			Part("envelopes", "null"); // said when there is none too: the page keeps the last run's shelf otherwise
		}

		if (!W.SecondPacket.Strain.empty())
		{
			FJson Json;
			Json.Object();
			if (PacketAtDoor())
			{
				Json.Object("atDoor").Str("seed", W.SecondPacket.Strain).Int("seeds", W.SecondPacket.SeedCount).Str("gear", W.SecondPacket.Gear).Close();
			}
			else
			{
				Json.Null("atDoor");
			}
			Json.Array("kinds");
			for (const FSeedKind& Kind : W.SeedKinds)
			{
				if (R.Seeds.count(Kind.Row) != 0)
				{
					Json.Object().Str("seed", Kind.Row).Int("left", SeedsOf(Kind.Row)).Str("can", Can("seed", WhyNotSeed(Kind.Row))).Close();
				}
			}
			Json.Close().Array("gear");
			for (const auto& [Row, Count] : R.Gear)
			{
				if (Count > 0)
				{
					Json.StrItem(Row);
				}
			}
			Part("packets", Json.Close().Close().Text());
		}

		{
			const float Gap = std::max(0.f, R.LampCm - PlantHeight()); // a plant that grew into the lamp touches it
			FJson Json;
			Json.Object().Fixed("heightCm", R.LampCm, 1).Fixed("gapCm", Gap, 1).Fixed("intensity", LightNow().Intensity, LookPlaces);
			Json.Bool("harsh", Gap < W.Lamp.BurnDistanceCm).Bool("on", LampIsOn());
			Part("lamp", Json.Close().Text());
		}

		{
			FJson Json;
			Json.Array();
			for (const FTray& Tray : R.Trays)
			{
				Json.Object().Str("key", Tray.Key).Str("kind", Tray.bStash ? "stash" : "harvest").Str("product", Product(Tray));
				if (!Tray.bStash && !GivenName(Tray.Strain).empty())
				{
					Json.Bool("named", true); // the player's own name for it
				}
				// A harvest on the line or in the basket has nothing for the scale: its weight is on the drying screen.
				const bool bHanging = IsHanging(Tray);
				Json.Str("where", bHanging ? "drying" : Tray.bOnTable ? "table" : "closet").Fixed("grams", bHanging ? 0.f : LooseGrams(Tray), 1);
				if (CutsWet())
				{
					Json.Bool("damp", IsDamp(Tray)); // too wet to bag
				}
				Json.Raw("story", BudJson(Tray, W.PackageByGrams(LookBagGrams), true)).Close();
			}
			Part("trays", Json.Close().Text());
		}
		if (CutsWet()) // only rules that cut wet have a line and jars
		{
			Part("drying", DryingJson());
		}

		{
			const EconomySim::FPackageSize& Size = Setup().PackageSizes[static_cast<std::size_t>(R.Size)];
			const float Reading = CraftSim::ScaleReading(R.Pan.TrueGrams, W.ScaleStepGrams);
			FJson Json;
			Json.Object().Str("tray", TrayInUse() != nullptr ? R.Tray : "").Str("size", Size.Name).Fixed("targetGrams", Size.Grams, 1);
			Json.Fixed("reading", Reading, 1).Bool("exact", std::fabs(Reading - Size.Grams) < 0.5f * W.ScaleStepGrams).Int("baggies", R.Baggies);
			Part("scale", Json.Close().Text());
		}

		{
			FJson Json;
			Json.Array();
			for (const FShelfBag& Bag : R.Bags)
			{
				const int Package = W.PackageByGrams(Bag.Bag.TargetGrams);
				Json.Object().Int("number", Bag.Number).Str("product", Product(Bag));
				Json.Str("size", Package < 0 ? "" : Setup().PackageSizes[static_cast<std::size_t>(Package)].Name);
				Json.Str("from", TellsBuds() ? Bag.From : "").Str("grade", TellsBuds() ? GradeWord(Bag.Bag.Quality.Grade) : "");
				// As the door would judge it (EconomySim::OfferBag).
				if (Setup().Rules.RefuseBelowSafety > 0.f && !(Bag.Bag.Quality.Safety >= Setup().Rules.RefuseBelowSafety))
				{
					Json.Bool("moldy", true);
				}
				// The day you cut it, for your own harvest (not a jar or a branch somebody gave you).
				const FTray* Tray = TellsBuds() ? TrayOf(Bag) : nullptr;
				if (Tray != nullptr && !Tray->bStash && !IsGift(*Tray) && Tray->Cut > 0)
				{
					Json.Int("cutDay", EconomySim::DayOf(Tray->Cut));
				}
				Json.Fixed("grams", Bag.Bag.ShownGrams, 1).Close(); // what your scale said, which is all you know
			}
			Part("bags", Json.Close().Text());
		}

		const auto CardJson = [this](const FOrderCard& Card, FJson& Json)
		{
			Json.Str("package", Setup().PackageSizes[static_cast<std::size_t>(Card.Package)].Name).Int("visitMinute", Card.VisitMinute);
			Json.Str("status", StatusOf(Card)).Int("bagPriceCents", Card.Ended.empty() ? AskOf(Card) : Card.Price);
			const EconomySim::FOrder* Order = Card.Ended.empty() ? EconomySim::FindOrder(R.Economy, Card.Id) : nullptr;
			if (Order != nullptr && Order->Status == EconomySim::EOrderStatus::Offered && Order->Offer.Offered >= 0
				&& Order->Offer.Offered < static_cast<int>(Setup().PackageSizes.size()))
			{
				Json.Str("offered", Setup().PackageSizes[static_cast<std::size_t>(Order->Offer.Offered)].Name); // spoken for while they think
			}
			if (Order != nullptr && Order->Status == EconomySim::EOrderStatus::PushedByText)
			{
				// They want it for less: the three answers, on their thread.
				Json.Object("push").Int("askCents", Order->AskPrice).Int("offerCents", Order->OfferPrice).Int("middleCents", Order->MiddlePrice).Close();
			}
			const std::vector<int> Less = Order == nullptr ? std::vector<int>() : LessSizes(*Order);
			if (!Less.empty()) // you're short: a button for each smaller bag, at the same price a gram
			{
				const auto Grams = [this](int Package) { return Setup().PackageSizes[static_cast<std::size_t>(Package)].Grams; };
				Json.Array("less");
				for (const int Package : Less)
				{
					Json.Object().Str("size", Setup().PackageSizes[static_cast<std::size_t>(Package)].Name);
					Json.Int("priceCents", OfferLessSim::OfferPrice(EconomySim::AskingPriceFor(R.Economy, Setup(), Order->Customer, Order->Package), Grams(Order->Package), Grams(Package))).Close();
				}
				Json.Close();
			}
		};
		{
			FJson Json;
			Json.Array();
			for (const FOrderCard& Card : R.Cards)
			{
				if (Card.Ended.empty())
				{
					Json.Object().Int("id", Card.Id).Str("customer", Setup().Customers[static_cast<std::size_t>(Card.Customer)].Name);
					CardJson(Card, Json);
					Json.Close();
				}
			}
			Part("orders", Json.Close().Text());
		}

		{
			// Threads newest first, by their last text.
			std::vector<std::string> Contacts;
			for (auto Text = R.Texts.rbegin(); Text != R.Texts.rend(); ++Text)
			{
				if (std::find(Contacts.begin(), Contacts.end(), Text->Contact) == Contacts.end())
				{
					Contacts.push_back(Text->Contact);
				}
			}
			FJson Json;
			Json.Object().Bool("lit", R.Phone.bLit).Int("unread", Unread()).Int("priceCents", R.Economy.PricePerGram).Array("threads");
			for (const std::string& Contact : Contacts)
			{
				Json.Object().Str("contact", Contact);
				Json.Int("unread", std::count_if(R.Texts.begin(), R.Texts.end(), [&Contact](const FMessage& Text) { return Text.Contact == Contact && !Text.bRead; }));
				Json.Array("entries");
				for (const FMessage& Text : R.Texts)
				{
					if (Text.Contact != Contact)
					{
						continue;
					}
					Json.Object().Int("minute", Text.Minute).Raw("line", SpokenJson(Text.Said)).Str("about", Text.About);
					if (const FBarkRow* Row = W.Bark(Text.Said.Row); Row != nullptr && Row->Speaker == "Player")
					{
						Json.Bool("mine", true); // your own text, such as the offer of a smaller bag
					}
					// An order's card goes under the newest text about it, so it is never there twice.
					bool bLater = false;
					for (auto Other = R.Texts.rbegin(); Text.Order != 0 && Other != R.Texts.rend() && &*Other != &Text; ++Other)
					{
						bLater = bLater || Other->Order == Text.Order;
					}
					if (const FOrderCard* Card = Text.Order != 0 && !bLater ? FindCard(Text.Order) : nullptr)
					{
						Json.Object("order").Int("id", Card->Id);
						CardJson(*Card, Json);
						Json.Close();
					}
					Json.Close();
				}
				Json.Close().Close();
			}
			Part("phone", Json.Close().Close().Text());
			Part("lessons", LessonsJson());
		}

		{
			const EconomySim::FOrder* Order = EconomySim::FindOrder(R.Economy, R.Caller);
			const FOrderCard* Card = FindCard(R.Caller);
			const auto Waiting = std::count_if(R.Economy.Orders.begin(), R.Economy.Orders.end(), [](const EconomySim::FOrder& Other)
				{ return Other.Status == EconomySim::EOrderStatus::AtDoor || Other.Status == EconomySim::EOrderStatus::Haggling; });
			const bool bSeen = R.bDoorOpen && Order != nullptr && Card != nullptr;
			FJson Json;
			Json.Object().Bool("open", R.bDoorOpen).Bool("knocking", !R.bDoorOpen && (R.Caller != 0 || ValWaiting()));
			Json.Str("knock", R.bDoorOpen ? "" : R.Caller != 0 ? KnockOf(R.Caller) : ValWaiting() ? "Knock_Val" : "");
			if (bSeen)
			{
				const bool bHaggling = Order->Status == EconomySim::EOrderStatus::Haggling;
				Json.Object("caller").Str("customer", Setup().Customers[static_cast<std::size_t>(Order->Customer)].Name).Int("order", Order->Id);
				Json.Str("package", Setup().PackageSizes[static_cast<std::size_t>(Order->Package)].Name).Str("status", StatusOf(*Card));
				Json.Bool("firstVisit", Card->bFirstVisit).Int("bagPriceCents", AskOf(*Card));
				if (bHaggling)
				{
					Json.Int("askCents", EconomySim::PriceAsked(Setup(), *Order)).Int("offerCents", Order->OfferPrice).Int("middleCents", Order->MiddlePrice);
					Json.Int("bag", R.OfferedBag); // the one on offer is as good as gone
					Json.Bool("final", EconomySim::IsFinalOffer(R.Economy, Setup(), Order->Id));
					// What the third answer is for: "" where there is none, "thin" for a bag that shows it, or "push".
					Json.Str("push", Order->Haggle.Open == HaggleSim::EOpenOffer::ThinBag ? "thin"
						: Order->Haggle.Open == HaggleSim::EOpenOffer::Discount || Order->Haggle.Open == HaggleSim::EOpenOffer::OverUsual ? "push" : "");
					const auto Offered = std::find_if(R.Bags.begin(), R.Bags.end(), [this](const FShelfBag& Bag) { return Bag.Number == R.OfferedBag; });
					const FTray* From = Offered == R.Bags.end() ? nullptr : TrayOf(*Offered);
					Json.Raw("story", From == nullptr ? "null" : BudJson(*From, Order->Package, false));
				}
				else if (Order->Status == EconomySim::EOrderStatus::AtDoor && Setup().Rules.bDiscountTries)
				{
					// A bag the scale calls off can be charged for what it weighs. Once they've said no to
					// paying for extra, a fat one can't be again.
					const float Ordered = Setup().PackageSizes[static_cast<std::size_t>(Order->Package)].Grams;
					Json.Array("weighed");
					for (const FShelfBag& Bag : R.Bags)
					{
						const EconomySim::FBag Sale = EconomySim::BagForSale(Bag.Bag);
						const float Shown = Sale.ShownGrams > 0.f ? Sale.ShownGrams : Sale.Grams;
						const HaggleSim::EBag Looks = HaggleSim::BagLooks(Setup().Haggle.Rules, Ordered, Shown);
						if (Looks == HaggleSim::EBag::Fair || (Looks == HaggleSim::EBag::Fat && Order->Haggle.bTurnedDownExtra))
						{
							continue;
						}
						Json.Object().Int("bag", Bag.Number).Int("cents", HaggleSim::PriceByWeight(Order->AskPrice, Ordered, Shown)).Bool("thin", Looks == HaggleSim::EBag::Thin).Close();
					}
					Json.Close();
				}
				Json.Close();
			}
			else
			{
				Json.Null("caller");
			}
			Json.Int("behind", bSeen ? static_cast<long long>(Waiting) - 1 : 0);
			Part("door", Json.Close().Text());
		}
		Part("val", ValJson());

		Part("jar", FJson().Object().Int("cents", R.Economy.Cash).Close().Text());

		const int DueDay = R.Economy.Bills.empty() ? 0 : R.Economy.Bills[0].NextDueDay;
		const FCents Rent = Setup().Bills.empty() ? 0 : Setup().Bills[0].Amount;
		const int DueWeekday = static_cast<int>(EconomySim::WeekdayOf(Rules, std::max(1, DueDay)));
		Part("rent", FJson().Object().Int("cents", Rent).Int("dueDay", DueDay).Int("dueWeekday", DueWeekday)
			.Int("daysUntil", EconomySim::DaysUntilDue(R.Economy, 0)).Close().Text());

		{
			FJson Json;
			Json.Object().Str("prompt", IsNight() ? "Sleep" : "SleepUntilMorning").Bool("lit", MattressLit());
			const EconomySim::FOrder* Next = NextVisitor();
			// Val on her way counts as somebody coming, if nobody is due before her.
			if (W.Val.bEnabled && R.Val.Phase == BulkBuyerSim::EPhase::ToldYes && (!Next || R.Val.VisitMinute < Next->VisitMinute))
			{
				Json.Object("coming").Str("customer", "Val").Int("visitMinute", R.Val.VisitMinute).Close();
			}
			else if (Next)
			{
				Json.Object("coming").Str("customer", Setup().Customers[static_cast<std::size_t>(Next->Customer)].Name).Int("visitMinute", Next->VisitMinute).Close();
			}
			else
			{
				Json.Null("coming");
			}
			Part("mattress", Json.Close().Text());
		}

		{
			FJson Json;
			Json.Object().Bool("open", R.bNaming).Bool("refused", R.bNameRefused);
			const FTray* Naming = R.bNaming ? TrayInUse() : nullptr;
			if (Naming != nullptr)
			{
				Json.Str("of", ParentsOf(Naming->Strain)); // which cross is being named
			}
			Part("naming", Json.Close().Text());
		}
		{
			FJson Trimming;
			Trimming.Object().Bool("open", Held(SeatSim::EThing::Trim));
			// Whose plant the scissors are on, where there is more than one pot.
			if (R.Pots.size() > 1)
			{
				Trimming.Str("pot", R.Pots[static_cast<std::size_t>(R.TrimPot)].Key);
			}
			Part("trim", Trimming.Close().Text());
		}
		if (bShared) // a game alone is answered as it always was
		{
			Part("room", RoomJson());
		}
		Part("can", FJson().Object().Str("soil", Can("soil", WhyNotSoil())).Str("seed", Can("seed", WhyNotSeed(W.Starter().Row)))
			.Str("pour", Can("pour", WhyNotPour())).Str("feed", Can("feed", WhyNotFeed())).Str("cut", Can("cut", WhyNotCut())).Str("clear", Can("clear", WhyNotClear()))
			.Str("pick", Can("pick", R.ThePot().HasFlowersToPick() ? "" : "NoMaleFlowers"))
			.Str("stash", Can("stash", WhyNotStash())).Str("weigh", Can("add", WhyNotWeigh())).Str("seal", Can("seal", WhyNotSeal()))
			.Str("accept", WhyNotAccept()).Str("sleep", "").Close().Text());

		// Where there is more than one pot or lamp, every one of them: the parts above are the first pot's
		// and the first lamp's. A command names them by these keys.
		if (R.Pots.size() > 1 || LampCount() > 1)
		{
			FJson Pots;
			Pots.Array();
			for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
			{
				const FRunPot& InPot = R.Pots[Index];
				const std::string Can1 = FJson().Object().Str("soil", Can("soil", WhyNotSoil(Index))).Str("seed", Can("seed", WhyNotSeed(W.Starter().Row, Index)))
					.Str("pour", Can("pour", WhyNotPour(Index))).Str("cut", Can("cut", WhyNotCut(Index))).Str("clear", Can("clear", WhyNotClear(Index)))
					.Str("pick", Can("pick", InPot.HasFlowersToPick() ? "" : "NoMaleFlowers")).Close().Text();
				Pots.Object().Str("key", InPot.Key).Fixed("sideCm", PotSide(Index), 1).Fixed("intensity", LightOn(Index, LampIsOn()).Intensity, LookPlaces);
				Pots.Raw("pot", PotText(Index)).Raw("can", Can1);
				// Which of the owned packets would go into this pot. `can.seed` above is the starter's alone.
				Pots.Array("kinds");
				for (const FSeedKind& Kind : W.SeedKinds)
				{
					if (R.Seeds.count(Kind.Row) != 0)
					{
						Pots.Object().Str("seed", Kind.Row).Str("can", Can("seed", WhyNotSeed(Kind.Row, Index))).Close();
					}
				}
				Pots.Close().Close();
			}
			Part("pots", Pots.Close().Text());
			FJson Lamps;
			Lamps.Array();
			for (int Lamp = 0; Lamp < LampCount(); ++Lamp)
			{
				Lamps.Object().Str("key", "Lamp" + std::to_string(Lamp + 1)).Fixed("sideCm", LampSide(Lamp), 1).Fixed("heightCm", LampHeight(Lamp), 1).Close();
			}
			Part("lamps", Lamps.Close().Text());
		}
		else
		{
			// Said when there is one too: the page keeps what it was last told, and the second pot may be gone.
			Part("pots", "null");
			Part("lamps", "null");
		}

		Part("book", R.Stickers.BookJson(W.Jobs, BredHere()));

		if (R.Phase == EPhase::Summary || R.Phase == EPhase::Evicted)
		{
			const EconomySim::FDayLedger& Ended = R.Economy.Yesterday;
			float Loose = 0.f;
			for (const FTray& Tray : R.Trays)
			{
				Loose += IsDamp(Tray) ? DryWeight(Tray.Batch) : PlantSim::WeightGrams(Tray.Batch); // without the water nobody pays for
			}
			FJson Json;
			Json.Object().Int("day", Ended.Day).Int("weekday", static_cast<int>(EconomySim::WeekdayOf(Rules, std::max(1, Ended.Day))));
			Json.Bool("passedOut", R.Summary.bPassedOut);
			for (const auto& [Key, Line] : { std::pair<const char*, const FSpoken*>("moneyLine", &R.Summary.Money), std::pair<const char*, const FSpoken*>("plantLine", &R.Summary.Plant) })
			{
				Json.Raw(Key, Line->Row.empty() ? "null" : SpokenJson(*Line));
			}
			if (!R.SeededNews.empty())
			{
				Json.Object("pollen").Array("pots");
				for (const std::string& Key : R.SeededNews)
				{
					Json.StrItem(Key);
				}
				Json.Close().Raw("line", R.Summary.Pollen.Row.empty() ? "null" : SpokenJson(R.Summary.Pollen)).Close();
			}
			Json.Array("harvests");
			for (const std::vector<FSpoken>& Lines : R.Summary.Harvests)
			{
				Json.Array();
				for (const FSpoken& Line : Lines)
				{
					Json.RawItem(SpokenJson(Line));
				}
				Json.Close();
			}
			Json.Close();
			Json.Int("moneyInCents", Ended.MoneyIn).Int("moneyOutCents", Ended.MoneyOut).Int("cashCents", Ended.CashAtEnd);
			Json.Int("bagsSold", Ended.BagsSold).Fixed("gramsSold", Ended.GramsSold, 1).Int("bagsOnTable", static_cast<long long>(R.Bags.size()));
			Json.Fixed("gramsOnTrays", Loose, 1).Int("ordersTexted", Ended.OrdersTexted).Int("customersLost", Ended.CustomersLost);
			Json.Int("rentCents", Rent).Int("daysUntilRent", DueDay - Ended.Day).Int("rentWeekday", DueWeekday).Bool("saved", true);
			Part("summary", Json.Close().Text());
		}
		else
		{
			Part("summary", "null");
		}

		std::string Ending = "null";
		if (R.Phase == EPhase::Evicted)
		{
			const FBarkRow* Row = W.Bark("Narrator_EvictedPlain_01");
			Ending = FJson().Object().Raw("line", Row != nullptr ? SpokenJson(Fill(Row->Name, Row->Line, FMention())) : "null")
				.Int("day", R.Economy.Yesterday.Day).Close().Text();
		}
		Part("ending", Ending);
		Part("saves", std::to_string(R.Saves));
		return Parts;
	}

	// ---- Lines, as the table's row and its raw values

	std::string FGame::RoomJson() const
	{
		using SeatSim::EThing;
		FJson Json;
		Json.Object().Array("players");
		for (int Who = 1; Who <= SeatSim::MaxSeats; ++Who)
		{
			if (SeatSim::InRoom(Roster, Who))
			{
				Json.IntItem(Who);
			}
		}
		Json.Close().Array("asleep"); // lying down, or away long enough to count
		for (int Who = 1; Who <= SeatSim::MaxSeats; ++Who)
		{
			if (SeatSim::Asleep(Roster, Who, CountsAsleepMs()))
			{
				Json.IntItem(Who);
			}
		}
		Json.Close();
		Json.Int("can", SeatSim::Holder(R.Holds, EThing::Can)).Int("lamp", SeatSim::Holder(R.Holds, EThing::Lamp));
		Json.Int("trim", SeatSim::Holder(R.Holds, EThing::Trim)).Int("scale", SeatSim::Holder(R.Holds, EThing::Scale));
		Json.Int("door", SeatSim::Holder(R.Holds, EThing::Door)).Int("priceBy", PriceBy);
		return Json.Close().Text();
	}

	std::string FGame::SpokenJson(const FSpoken& Said) const
	{
		std::string Speaker;
		std::string Channel;
		std::string Line;
		if (const FBarkRow* Bark = W.Bark(Said.Row))
		{
			Speaker = Bark->Speaker;
			Channel = Bark->Channel;
			Line = Bark->Line;
		}
		else if (const FSceneRow* Scene = W.SceneRow(Said.Row))
		{
			Speaker = Scene->Speaker;
			Channel = Scene->Channel;
			Line = Scene->Line;
		}
		FJson Json;
		Json.Object().Str("row", Said.Row).Str("speaker", Speaker).Str("channel", Channel).Str("line", Line).Object("values");
		for (const auto& [Token, Value] : Said.Values)
		{
			Json.Object(Token.c_str());
			switch (Value.Kind)
			{
			case FValue::EKind::Cents: Json.Int("cents", Value.Whole); break;
			case FValue::EKind::Minute: Json.Int("minute", Value.Whole); break;
			case FValue::EKind::Weekday: Json.Int("weekday", Value.Whole); break;
			case FValue::EKind::Package: Json.Str("package", Value.Text); break;
			case FValue::EKind::Grams: Json.Fixed("grams", Value.Grams, 1); break;
			case FValue::EKind::Text: Json.Str("text", Value.Text); break;
			}
			Json.Close();
		}
		return Json.Close().Close().Text();
	}

	// ---- What never changes during a run

	std::string FGame::RulesJson() const
	{
		const EconomySim::FRules& Rules = Setup().Rules;
		FJson Json;
		Json.Object().Str("build", BuildName).Str("gameRules", W.Preset).Int("msPerGameMinute", W.MsPerGameMinute);
		JobsJson(Json, W.Jobs);
		Json.Int("wakeUpHour", Rules.WakeUpHour).Int("nightStartHour", Rules.NightStartHour).Int("visitFirstHour", Rules.VisitFirstHour).Int("startWeekday", static_cast<int>(Rules.StartDayOfWeek));
		Json.Object("tuning");
		for (const FTuningRow& Row : W.Tuning)
		{
			Json.Fixed(Row.Name.c_str(), Row.Value, 4);
		}
		Json.Close();
		Json.Object("lamp").Fixed("bestGapCm", W.Lamp.BestDistanceCm, 1).Fixed("burnGapCm", W.Lamp.BurnDistanceCm, 1).Close();
		Json.Object("water").Fixed("comfortMin", W.PlantRules->WaterComfortMin, 3).Fixed("comfortMax", W.PlantRules->WaterComfortMax, 3).Close();
		Json.Object("scale").Fixed("stepGrams", W.ScaleStepGrams, 3).Close();
		Json.Object("price").Int("minCents", Rules.PlayerMinPricePerGram).Int("maxCents", Rules.PlayerMaxPricePerGram).Int("startCents", Rules.StartingPricePerGram).Close();
		Json.Fixed("fairBagGrams", Setup().Haggle.Rules.FairBagGrams, 2); // this close to its size, a bag is simply right
		Json.Array("seeds"); // what each packet says
		for (const FSeedKind& Kind : W.SeedKinds)
		{
			Json.Object().Str("seed", Kind.Row).Str("strain", Kind.StrainRow).Str("displayName", Kind.DisplayName);
			Json.Str("flowersBy", Kind.Strain->FloweringType == PlantSim::EFloweringType::Photoperiod ? "light" : "age");
			Json.Str("lineage", Kind.Lineage).Str("peopleReport", Kind.PeopleReport).Str("blurb", Kind.Blurb).Close();
		}
		Json.Close();
		Json.Array("packages");
		const FCents Step = std::max<FCents>(1, static_cast<FCents>(W.Tune("PriceStepCents")));
		for (std::size_t Index = 0; Index < Setup().PackageSizes.size(); ++Index)
		{
			const EconomySim::FPackageSize& Size = Setup().PackageSizes[Index];
			Json.Object().Str("row", Size.Name).Str("displayName", W.PackageDisplayNames[Index]).Fixed("grams", Size.Grams, 2);
			// The share of your price a gram this size goes at: under 1 only for a half or an ounce,
			// and only where regulars order bigger bags (Economy/BiggerBags.h).
			const float Share = Rules.BagsToStepUp > 0 ? Size.PriceShare : 1.f;
			Json.Fixed("share", Share, 2).Int("streetCents", EconomySim::StreetBagPrice(Setup(), static_cast<int>(Index))).Object("bagCents");
			for (FCents Price = Rules.PlayerMinPricePerGram; Price <= Rules.PlayerMaxPricePerGram; Price += Step)
			{
				const FCents PerGram = static_cast<FCents>(std::llround(static_cast<double>(Price) * static_cast<double>(Share)));
				Json.Int(std::to_string(Price).c_str(), EconomySim::BagPrice(PerGram, Size.Grams));
			}
			Json.Close().Close();
		}
		Json.Close();

		Json.Array("contacts");
		std::vector<std::string> Contacts;
		for (const EconomySim::FCustomer& Customer : Setup().Customers)
		{
			Contacts.push_back(Customer.Name);
		}
		Contacts.push_back(LandlordRow);
		for (const std::string& Contact : Contacts)
		{
			const FCharacterRow* Row = W.Character(Contact);
			const std::string Shown = Row != nullptr ? Row->DisplayName : Contact;
			const std::string Knock = "Knock_" + Contact;
			const bool bKnocks = std::any_of(W.Captions.begin(), W.Captions.end(), [&Knock](const auto& Caption) { return Caption.first == Knock; });
			Json.Object().Str("row", Contact).Str("contactName", Row != nullptr && !Row->ContactName.empty() ? Row->ContactName : Shown);
			Json.Str("displayName", Shown).Str("knock", bKnocks ? Knock : "").Close();
		}
		Json.Close();

		Json.Object("captions");
		for (const auto& [Row, Caption] : W.Captions)
		{
			Json.Str(Row.c_str(), Caption);
		}
		Json.Close();

		const auto Line = [this, &Json](const char* Key, const std::string& Row, const std::string& Text)
		{
			Json.Raw(Key, Text.empty() ? "null" : SpokenJson(Fill(Row, Text, FMention())));
		};
		const FSceneRow* Note = W.SceneRow("Pruitt_Welcome_01");
		Line("note", "Pruitt_Welcome_01", Note != nullptr ? Note->Line : "");
		for (const auto& [Key, Name] : { std::pair<const char*, const char*>("namePrompt", "Narrator_NamePrompt_01"),
				 std::pair<const char*, const char*>("nameRefused", "Narrator_NameRefused_01"), std::pair<const char*, const char*>("stashNote", "Player_Inspect_StashJar_01") })
		{
			const FBarkRow* Row = W.Bark(Name);
			Line(Key, Name, Row != nullptr ? Row->Line : "");
		}
		return Json.Close().Text();
	}

	// ---- What the player isn't told

	std::string FGame::TruthJson() const
	{
		FJson Json;
		Json.Object().Str("seed", std::to_string(R.Seed)).Str("tester", R.Tester).Int("sittingMs", R.SittingMs);
		if (R.ThePot().bPlanted)
		{
			const PlantSim::FPlant& Plant = R.ThePot().Plant;
			Json.Object("plant").Str("strain", R.ThePot().Strain).Str("stage", StageRow(Plant.Stage)).Fixed("ageHours", Plant.AgeHours, 1);
			Json.Fixed("water", Plant.Water, 4).Fixed("rootWetness", Plant.RootWetness, 4).Fixed("health", Plant.Health, 4).Fixed("stress", Plant.Stress, 4);
			Json.Fixed("frame", Plant.Frame, 4).Fixed("flowerProgress", Plant.FlowerProgress, 4).Fixed("budGrams", Plant.BudGrams, 3);
			Json.Fixed("dailyLight", Plant.LastDailyLight, 4);
			// What it was bred from, mother first, and which generation it is. Nothing for a bought plant.
			Json.Str("parents", ParentsOf(R.ThePot().Line.Own.Strain)).Int("generation", R.ThePot().Line.Own.Generation);
			Json.Str("sex", PlantSim::IsMale(R.ThePot().Genes) ? "male" : "female").Close();
		}
		else
		{
			Json.Null("plant");
		}
		Json.Array("trays");
		for (const FTray& Tray : R.Trays)
		{
			const PlantSim::FQuality Quality = PlantSim::GradeBatch(Tray.Batch, *W.PlantRules);
			Json.Object().Str("key", Tray.Key).Fixed("grams", PlantSim::WeightGrams(Tray.Batch), 3).Fixed("quality", Quality.Overall, 1).Close();
		}
		Json.Close().Fixed("panGrams", R.Pan.TrueGrams, 3).Array("bags");
		for (const FShelfBag& Bag : R.Bags)
		{
			const char* Verdict = Bag.Bag.Verdict == CraftSim::EBagVerdict::Light ? "light" : Bag.Bag.Verdict == CraftSim::EBagVerdict::Heavy ? "heavy" : "exact";
			Json.Object().Int("number", Bag.Number).Fixed("grams", Bag.Bag.TrueGrams, 3).Fixed("shown", Bag.Bag.ShownGrams, 1);
			Json.Fixed("target", Bag.Bag.TargetGrams, 1).Str("verdict", Verdict).Close();
		}
		Json.Close().Array("regulars");
		for (std::size_t Index = 0; Index < R.Economy.Customers.size() && Index < Setup().Customers.size(); ++Index)
		{
			const EconomySim::FCustomer& Customer = Setup().Customers[Index];
			const EconomySim::FCustomerState& State = R.Economy.Customers[Index];
			Json.Object().Str("customer", Customer.Name).Int("paysPerGramCents", Customer.PaysPerGram).Int("limitPerGramCents", Customer.HaggleLimitPerGram);
			Json.Int("budgetLeftCents", State.BudgetLeft).Int("visits", State.Visits);
			// Who is on which step: what they have told, and the step that comes next.
			std::string Next;
			int Steps = 0;
			int Done = 0;
			for (const FBarkRow& Row : W.Barks)
			{
				if (Row.Speaker == Customer.Name && Row.Situation == PersonalSituation)
				{
					++Steps;
					Done += WasTold(Row.Name) ? 1 : 0;
					Next = Next.empty() && !WasTold(Row.Name) ? Row.Name : Next;
				}
			}
			Json.Int("steps", Steps).Int("stepsTold", Done).Str("nextStep", Next).Array("told");
			for (const std::string& Told : R.Told)
			{
				const FBarkRow* Row = W.Bark(Told);
				if (Row != nullptr && Row->Speaker == Customer.Name)
				{
					Json.StrItem(Told);
				}
			}
			Json.Close().Close();
		}
		return Json.Close().Int("toldDay", R.ToldDay).Close().Text();
	}
}
