// Saving, loading and the start of a session log. See Game.h.
//
// Everything the game itself will save goes through the simulation's own save sections,
// so the prototype also tries those out. What only the prototype has (the phone's texts,
// which tray came from the closet) goes in one section of its own, with a type number far
// above the game's. The whole save is one line of text, so a page can keep it anywhere.
//
// A save can hold more than this page reads: a newer page's sections, or the PC game's. Load
// keeps those as they are and SaveText gives them back, so a page never drops a section it
// doesn't know. (A section it does read is still written from what the page keeps of it.)

#include "Game.h"

#include "Saving/BulkBuyerSaveSections.h"
#include "Saving/CrossBookSave.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/LampSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <set>

namespace Proto
{
	namespace
	{
		using SaveSim::FBytes;
		using SaveSim::FFieldReader;
		using SaveSim::FFieldWriter;

		constexpr std::uint16_t ExtrasType = 60000; // this page's own kinds are 60000 to 60099; the PC game's stay below 100 (docs/proposals/save-plan.md, "Reserved numbers")
		// The most this page carries for a game that knows more: the keys and bytes of the sections it
		// doesn't read, and ten bytes for each. A whole run of today's is about 8,000 bytes, and a
		// browser lends a page a few million for everything it keeps. A save that asks for more is
		// refused whole: kept, it would fill the device, and the run would stop being saved.
		constexpr std::size_t MostCarriedBytes = 256 * 1024;
		// 1: VersionOne's rules. 2: any others, which a page from before them would have ignored. 3: a run
		// that has had another kind of seed than the starter's, which a page from before the second packet
		// would play as the starter's and save that way. Each run is written with the lowest that fits it,
		// so a run that doesn't need the newer page still opens in the older one.
		// 4: a run whose lamp is on a timer, or with seeds in the plant's buds: a page without a dial would
		// leave the one burning all night and lose the other.
		constexpr std::uint16_t ExtrasVersion = 4;

		// Field numbers of the extras. Written into saves: never change or reuse one.
		enum EExtra : std::uint16_t
		{
			Seed = 1,
			Tester = 2,
			Saves = 3,
			ClosetOpened = 4,
			Soil = 5,
			Watered = 6,
			StoryRandom = 7,
			TrayInUse = 8,
			SizeInUse = 9,
			DoorOpen = 10,
			// 11 was the customer who had been greeted. The order itself knows that now.
			OfferedBag = 12, // its place on the table, from 1
			PhoneLit = 13,
			LastContact = 14,
			TrayPlace = 15,  // one object per tray
			BagFrom = 16,    // one object per bag, in the shelf's order
			Text = 17,       // one object per text on the phone
			TextOnTheWay = 18,
			Card = 19,
			LastRow = 20,
			WokeDay = 21,
			TipBurnBefore = 22,
			LegginessBefore = 23,
			PlantDied = 24,
			Shorted = 25,
			RentPaid = 26,
			Nudged = 27,     // one text per nudge already played today
			WokeSoaked = 28,
			WateredToday = 29,
			// 261 to 279 are lamps and pots (docs/proposals/save-plan.md).
			OtherPot = 261, // one object for each pot after the first: its key, soil and first watering
			AwayDay = 30,    // one waiting text a game day (Away.cpp)
			// Save note: 31 and 32 arrived with what people tell you. A save from before has none of them and
			// opens with nothing told. A reader skips tags it doesn't know, so the version didn't change for them.
			Told = 31,          // one row name per line said, in the order they were said
			ToldDay = 32,
			// Save note: 33 and 34 arrived with the strip's lessons. A save from before has none of them and opens
			// with nothing taught, so the version stays as it was.
			Lesson = 33,        // one object per lesson
			OwnBudSeen = 34,
			// Save note: 370 arrived with the closet's door, the room's switch and the dial. It is left out while
			// it holds what a save without it gives (ClosetAsBefore), so those runs save the same bytes.
			Closet = 370,       // numbers 1 to 5: the door, the switch, lit this hour, the lamp's hour on and off
			// Breeding's block is 300 to 319 (docs/proposals/save-plan.md). Left out until somebody looks.
			JointSeen = 301,    // the close look at the joints of the plant now in the pot
			// Save note: 302 arrived with pollen in the closet. A save from before has none, and a page from
			// before skips it, so the version didn't change.
			PollenNews = 302,   // one text per pot pollen reached since the last morning card somebody read
		};

		// The closet of a run whose page had no door to shut, no switch and no dial: once opened it stays
		// open, the room is lit and the lamp never goes off.
		DaySim::FCloset ClosetAsBefore(const FRun& Run, const DaySim::FWindow& Window)
		{
			DaySim::FCloset Closet;
			DaySim::SetClosetDoor(Closet, Run.bClosetOpened, Run.Economy.Minute, Window);
			return Closet;
		}

		void WriteMessage(FFieldWriter& Out, std::uint16_t Tag, const FMessage& Message)
		{
			FFieldWriter Object;
			Object.WriteString(1, Message.Contact);
			Object.WriteInt64(2, Message.Minute);
			Object.WriteInt32(3, Message.Order);
			Object.WriteBool(4, Message.bRead);
			Object.WriteString(5, Message.Said.Row);
			for (const auto& [Token, Value] : Message.Said.Values)
			{
				FFieldWriter Field;
				Field.WriteString(1, Token);
				Field.WriteInt32(2, static_cast<std::int32_t>(Value.Kind));
				Field.WriteInt64(3, Value.Whole);
				Field.WriteFloat(4, Value.Grams);
				Field.WriteString(5, Value.Text);
				Object.WriteObject(6, Field);
			}
			if (!Message.About.empty())
			{
				Object.WriteString(7, Message.About);
			}
			Out.WriteObject(Tag, Object);
		}

		std::vector<FMessage> ReadMessages(const FFieldReader& In, std::uint16_t Tag, const FWorld& W)
		{
			std::vector<FMessage> Messages;
			for (const FFieldReader& Object : In.ReadObjects(Tag))
			{
				FMessage Message;
				Object.ReadString(1, Message.Contact);
				Object.ReadInt64(2, Message.Minute);
				Object.ReadInt32(3, Message.Order);
				Object.ReadBool(4, Message.bRead);
				Object.ReadString(5, Message.Said.Row);
				Object.ReadString(7, Message.About);
				for (const FFieldReader& Field : Object.ReadObjects(6))
				{
					std::string Token;
					FValue Value;
					std::int32_t Kind = 0;
					Field.ReadString(1, Token);
					Field.ReadInt32(2, Kind);
					Field.ReadInt64(3, Value.Whole);
					Field.ReadFloat(4, Value.Grams);
					Field.ReadString(5, Value.Text);
					if (Kind >= 0 && Kind <= static_cast<std::int32_t>(FValue::EKind::Text))
					{
						Value.Kind = static_cast<FValue::EKind>(Kind);
						Message.Said.Values.push_back({ Token, Value });
					}
				}
				// A line that has left the table since then has nothing to show.
				if (W.Bark(Message.Said.Row) != nullptr || W.SceneRow(Message.Said.Row) != nullptr)
				{
					Messages.push_back(Message);
				}
			}
			return Messages;
		}

		// ---- Bytes as plain text

		constexpr char Letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

		std::string ToText(const FBytes& Bytes)
		{
			std::string Text;
			std::uint32_t Held = 0;
			int Bits = 0;
			for (const std::uint8_t Byte : Bytes)
			{
				Held = (Held << 8) | Byte;
				Bits += 8;
				while (Bits >= 6)
				{
					Bits -= 6;
					Text += Letters[(Held >> Bits) & 63u];
				}
			}
			if (Bits > 0)
			{
				Text += Letters[(Held << (6 - Bits)) & 63u];
			}
			return Text;
		}

		bool FromText(const std::string& Text, FBytes& Out)
		{
			const std::string Alphabet = Letters;
			std::uint32_t Held = 0;
			int Bits = 0;
			for (const char Char : Text)
			{
				const std::size_t Value = Alphabet.find(Char);
				if (Value == std::string::npos)
				{
					return false;
				}
				Held = (Held << 6) | static_cast<std::uint32_t>(Value);
				Bits += 6;
				if (Bits >= 8)
				{
					Bits -= 8;
					Out.push_back(static_cast<std::uint8_t>((Held >> Bits) & 255u));
				}
			}
			return true;
		}

		std::string ToHex(const FBytes& Bytes)
		{
			constexpr char Digits[] = "0123456789abcdef";
			std::string Text;
			for (const std::uint8_t Byte : Bytes)
			{
				Text += Digits[Byte >> 4];
				Text += Digits[Byte & 15u];
			}
			return Text;
		}

		// The sections a session log starts from, and that its replay can be held against. The product's
		// name and the phone's texts stay out of logs: somebody typed that name. Val's dice and
		// phase stay out too: the replay doesn't play her, only what her tin took (Sale.Extra.Sold).
		bool BelongsInLog(std::uint16_t Type)
		{
			return Type != SaveSim::Section::RunInfo && Type != SaveSim::Section::Product && Type != ExtrasType
				&& Type != SaveSim::Section::BulkBuyer
				&& Type != StickersType; // it holds the names too
		}

		// What a save without the sticker book holds, worked out from what the save proves: the sales on
		// the phone, the trays, the name and the rent days gone by. The rest wasn't counted, so it starts
		// at nothing, and neither the plant in the pot nor this week can earn what only watching shows.
		FStickers StickersWhenMissing(const FRun& Run, const EconomySim::FSetup& Setup)
		{
			FStickers Book;
			Book.bFromOldSave = true;
			for (const FOrderCard& Card : Run.Cards)
			{
				if (Card.Ended == "Sold")
				{
					Book.Count("BagsSold", 1.0);
					Book.Count("MoneyEarned", static_cast<double>(Card.Price) / 100.0);
				}
			}
			for (const FTray& Tray : Run.Trays)
			{
				if (!Tray.bStash)
				{
					Book.Count("PlantsHarvested", 1.0);
				}
			}
			if (!Run.ProductName.empty())
			{
				Book.Named(Run.ProductName, 0.f);
			}
			for (std::size_t Index = 0; Index < Setup.Bills.size() && Index < Run.Economy.Bills.size(); ++Index)
			{
				const EconomySim::FBill& Bill = Setup.Bills[Index];
				if (Bill.Name == "Rent" && Bill.IntervalDays > 0 && !Run.Economy.bEvicted)
				{
					const int Paid = (Run.Economy.Bills[Index].NextDueDay - Bill.FirstDueDay) / Bill.IntervalDays;
					if (Paid > 0)
					{
						Book.Count("RentsPaidOnTime", static_cast<double>(Paid));
					}
				}
			}
			Book.bThirsty = Run.ThePot().bPlanted;
			Book.WeekLost = 1;
			return Book;
		}

		const char* SectionName(std::uint16_t Type)
		{
			switch (Type)
			{
			case SaveSim::Section::Clock: return "Clock";
			case SaveSim::Section::Plant: return "Plant";
			case SaveSim::Section::Batch: return "Batch";
			case SaveSim::Section::Supplies: return "Supplies";
			case SaveSim::Section::Bags: return "Bags";
			case SaveSim::Section::Scale: return "Scale";
			case SaveSim::Section::Money: return "Money";
			case SaveSim::Section::Orders: return "Orders";
			case SaveSim::Section::Bills: return "Bills";
			case SaveSim::Section::CrossBook: return "CrossBook";
			default: return "Other";
			}
		}
	}

	// ---- Writing

	SaveSim::FSections FGame::Sections() const
	{
		SaveSim::FSections Out;
		Out[{ SaveSim::Section::RunInfo, "" }] = SaveSim::WriteRunInfo({ W.Preset, BuildName });

		SaveSim::FClockSave Clock;
		Clock.GameMinutes = Now();
		Out[{ SaveSim::Section::Clock, "" }] = SaveSim::WriteClock(Clock);

		// Every pot under its own key. The lamp over it goes with each, as the plant model knows it.
		for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
		{
			const FRunPot& InPot = R.Pots[Index];
			SaveSim::FPlantSave Pot;
			Pot.bHasPlant = InPot.bPlanted;
			Pot.StrainRow = InPot.bPlanted ? InPot.Strain : W.Starter().StrainRow;
			Pot.RulesRow = W.PlantRulesRow;
			Pot.Plant = InPot.Plant;
			Pot.Genes = InPot.Genes;
			Pot.Line = InPot.Line;
			if (Held(SeatSim::EThing::Can) && static_cast<int>(Index) == R.PourPot)
			{
				// A pour in progress counts as poured, with the capful that went into the can.
				PlantSim::FeedCapfuls(Pot.Plant, *W.PlantRules, R.bCapfulInCan ? 1.f : 0.f);
				PlantSim::Water(Pot.Plant, *W.PlantRules, InPot.PouredShare);
			}
			Pot.LampLightOutput = W.Lamp.LightOutput;
			Pot.LampBestDistanceCm = W.Lamp.BestDistanceCm;
			Pot.LampBurnDistanceCm = W.Lamp.BurnDistanceCm;
			Pot.LampHeightAboveSoilCm = R.LampCm;
			Pot.bLampOn = true;
			Out[{ SaveSim::Section::Plant, InPot.Key }] = SaveSim::WritePlant(Pot);
		}

		// Two lamps have a section of their own: a pot's section knows only one.
		if (LampCount() > 1)
		{
			SaveSim::FLampsSave Lamps;
			Lamps.Lamps.push_back({ LampRow, LampHooks[0], R.LampCm, true });
			Lamps.Lamps.push_back({ LampRow, LampHooks[1], R.Lamp2Cm, true });
			Out[{ SaveSim::Section::Lamps, "" }] = SaveSim::WriteLamps(Lamps);
		}

		for (const FTray& Tray : R.Trays)
		{
			// Buds of another bought strain than the starter's are a product of their own, under the strain's row name.
			Out[{ SaveSim::Section::Batch, Tray.Key }] = SaveSim::WriteBatch({ true, W.PlantRulesRow, Tray.Batch, Tray.Strain });
			if (!Tray.Strain.empty())
			{
				Out[{ SaveSim::Section::Product, Tray.Strain }] = SaveSim::WriteProduct({ GivenName(Tray.Strain), RowOf(Tray.Strain) });
			}
		}
		// A cross keeps its name when no bud of it is left.
		for (const auto& [Cross, Name] : R.CrossNames)
		{
			Out[{ SaveSim::Section::Product, Cross }] = SaveSim::WriteProduct({ Name, RowOf(Cross) });
		}
		Out[{ SaveSim::Section::Product, SaveSim::FirstProductSaveKey }] = SaveSim::WriteProduct({ R.ProductName, W.Starter().StrainRow });

		SaveSim::FSuppliesSave Supplies;
		Supplies.Seeds = R.Seeds;
		Supplies.Items = R.Gear;
		Supplies.Items[BaggieRow] = R.Baggies;
		Out[{ SaveSim::Section::Supplies, "" }] = SaveSim::WriteSupplies(Supplies);

		SaveSim::FBagsSave Shelf;
		for (const FShelfBag& Bag : R.Bags)
		{
			Shelf.Bags.push_back({ Bag.Strain.empty() ? std::string(SaveSim::FirstProductSaveKey) : Bag.Strain, BaggieRow, Bag.Bag });
		}
		Out[{ SaveSim::Section::Bags, ShelfKey }] = SaveSim::WriteBags(Shelf);
		Out[{ SaveSim::Section::Scale, ScaleKey }] = SaveSim::WriteScale({ R.Pan, R.Hands });
		for (const SaveSim::FChange& Change : SaveSim::EconomyChanges(SaveSim::WriteEconomy(R.Economy, Setup())))
		{
			Out[Change.Id] = Change.Section;
		}
		SaveSim::KeepBulkBuyer(Out, W.Val, R.Val); // nothing where she is switched off

		FFieldWriter Extras;
		Extras.WriteUInt64(EExtra::Seed, R.Seed);
		Extras.WriteString(EExtra::Tester, R.Tester);
		Extras.WriteInt32(EExtra::Saves, R.Saves);
		Extras.WriteBool(EExtra::ClosetOpened, R.bClosetOpened);
		Extras.WriteBool(EExtra::Soil, R.ThePot().bSoil); // these two are the first pot's
		Extras.WriteBool(EExtra::Watered, R.ThePot().bWatered);
		for (std::size_t Index = 1; Index < R.Pots.size(); ++Index)
		{
			FFieldWriter Object;
			Object.WriteString(1, R.Pots[Index].Key);
			Object.WriteBool(2, R.Pots[Index].bSoil);
			Object.WriteBool(3, R.Pots[Index].bWatered);
			Object.WriteBool(4, R.Pots[Index].bJointSeen);
			Extras.WriteObject(EExtra::OtherPot, Object);
		}
		Extras.WriteInt64(EExtra::StoryRandom, R.Story.State);
		Extras.WriteString(EExtra::TrayInUse, R.Tray);
		Extras.WriteString(EExtra::SizeInUse, Setup().PackageSizes[static_cast<std::size_t>(R.Size)].Name);
		Extras.WriteBool(EExtra::DoorOpen, R.bDoorOpen);
		Extras.WriteBool(EExtra::PhoneLit, R.Phone.bLit);
		Extras.WriteString(EExtra::LastContact, R.LastContact);
		for (const FTray& Tray : R.Trays)
		{
			FFieldWriter Object;
			Object.WriteString(1, Tray.Key);
			Object.WriteBool(2, Tray.bStash);
			Object.WriteBool(3, Tray.bOnTable);
			if (Tray.HarvestGrams > 0.f)
			{
				Object.WriteFloat(4, Tray.HarvestGrams);
				Object.WriteFloat(5, Tray.SoldGrams);
				Object.WriteInt64(6, Tray.Made);
				Object.WriteBool(7, Tray.bToldLast);
				Object.WriteBool(9, Tray.bTelling);
				if (Tray.Cut > 0)
				{
					Object.WriteInt64(10, Tray.Cut);
				}
			}
			for (const std::string& Said : Tray.Heard)
			{
				Object.WriteString(8, Said);
			}
			Extras.WriteObject(EExtra::TrayPlace, Object);
		}
		for (std::size_t Index = 0; Index < R.Bags.size(); ++Index)
		{
			FFieldWriter Object;
			Object.WriteBool(1, R.Bags[Index].bStash);
			Object.WriteString(2, R.Bags[Index].From);
			Extras.WriteObject(EExtra::BagFrom, Object);
			if (R.Bags[Index].Number == R.OfferedBag)
			{
				Extras.WriteInt32(EExtra::OfferedBag, static_cast<std::int32_t>(Index) + 1);
			}
		}
		for (const FMessage& Message : R.Texts)
		{
			WriteMessage(Extras, EExtra::Text, Message);
		}
		for (const FMessage& Message : R.OnTheWay)
		{
			WriteMessage(Extras, EExtra::TextOnTheWay, Message);
		}
		for (const FOrderCard& Card : R.Cards)
		{
			FFieldWriter Object;
			Object.WriteInt32(1, Card.Id);
			Object.WriteString(2, Setup().Customers[static_cast<std::size_t>(Card.Customer)].Name);
			Object.WriteString(3, Setup().PackageSizes[static_cast<std::size_t>(Card.Package)].Name);
			Object.WriteInt64(4, Card.VisitMinute);
			Object.WriteBool(5, Card.bFirstVisit);
			Object.WriteInt64(6, Card.Price);
			Object.WriteString(7, Card.Ended);
			Extras.WriteObject(EExtra::Card, Object);
		}
		for (const auto& [About, Row] : R.LastRow)
		{
			FFieldWriter Object;
			Object.WriteString(1, About);
			Object.WriteString(2, Row);
			Extras.WriteObject(EExtra::LastRow, Object);
		}
		for (const std::string& Row : R.Told)
		{
			Extras.WriteString(EExtra::Told, Row);
		}
		Extras.WriteInt32(EExtra::ToldDay, R.ToldDay);
		if (TellsBuds())
		{
			for (const ELesson Lesson : { ELesson::Look, ELesson::Price })
			{
				const FLessonMark& Marked = Mark(Lesson);
				const auto Bag = std::find_if(R.Bags.begin(), R.Bags.end(), [&Marked](const FShelfBag& Any) { return Any.Number == Marked.Bag; });
				FFieldWriter Object;
				Object.WriteString(1, LessonName(Lesson));
				Object.WriteBool(2, Marked.bDone);
				Object.WriteBool(3, Marked.bUp);
				Object.WriteBool(4, Marked.bHalfway);
				Object.WriteInt64(5, Marked.Up);
				Object.WriteInt64(6, Marked.Shown);
				Object.WriteInt32(7, Bag == R.Bags.end() ? 0 : static_cast<std::int32_t>(Bag - R.Bags.begin()) + 1); // its place on the table, from 1
				Extras.WriteObject(EExtra::Lesson, Object);
			}
			Extras.WriteBool(EExtra::OwnBudSeen, R.bOwnBudSeen);
		}
		Extras.WriteInt32(EExtra::WokeDay, R.Today.WokeDay);
		Extras.WriteInt32(EExtra::AwayDay, R.AwayDay);
		Extras.WriteFloat(EExtra::TipBurnBefore, R.Today.TipBurnBefore);
		Extras.WriteFloat(EExtra::LegginessBefore, R.Today.LegginessBefore);
		Extras.WriteBool(EExtra::WokeSoaked, R.Today.bWokeSoaked);
		Extras.WriteBool(EExtra::WateredToday, R.Today.bWatered);
		Extras.WriteBool(EExtra::PlantDied, R.Today.bPlantDied);
		Extras.WriteBool(EExtra::Shorted, R.Today.bShorted);
		Extras.WriteBool(EExtra::RentPaid, R.Today.bRentPaid);
		FToday Today = R.Today;
		for (const auto& [Step, bDone] : Today.Nudges())
		{
			if (*bDone)
			{
				Extras.WriteString(EExtra::Nudged, Step);
			}
		}
		const DaySim::FCloset Before = ClosetAsBefore(R, W.Window);
		if (R.Closet.bDoorOpen != Before.bDoorOpen || R.Closet.bSwitchOn != Before.bSwitchOn || R.Closet.bLitThisHour != Before.bLitThisHour
			|| R.Closet.LampOnHour != Before.LampOnHour || R.Closet.LampOffHour != Before.LampOffHour)
		{
			FFieldWriter Closet;
			Closet.WriteBool(1, R.Closet.bDoorOpen);
			Closet.WriteBool(2, R.Closet.bSwitchOn);
			Closet.WriteBool(3, R.Closet.bLitThisHour);
			Closet.WriteInt32(4, R.Closet.LampOnHour);
			Closet.WriteInt32(5, R.Closet.LampOffHour);
			Extras.WriteObject(EExtra::Closet, Closet);
		}
		if (R.ThePot().bJointSeen)
		{
			Extras.WriteBool(EExtra::JointSeen, true);
		}
		for (const std::string& Key : R.SeededNews)
		{
			Extras.WriteString(EExtra::PollenNews, Key);
		}
		if (!PlantSim::IsEmpty(R.Book))
		{
			Out[{ SaveSim::Section::CrossBook, "" }] = SaveSim::WriteCrossBook(R.Book);
		}
		const bool bOtherSeeds = std::any_of(R.Seeds.begin(), R.Seeds.end(), [this](const auto& Kind) { return Kind.first != W.Starter().Row; });
		Out[{ ExtrasType, "" }] = SaveSim::FinishSection(R.Closet.LampOnHour != R.Closet.LampOffHour || std::any_of(R.Pots.begin(), R.Pots.end(), [](const FRunPot& Any) { return Any.Genes.bSeeded; }) ? ExtrasVersion
			: std::uint16_t(bOtherSeeds ? 3 : W.Preset == Presets[0] ? 1 : 2), Extras);
		Out[{ StickersType, "" }] = R.Stickers.Write();
		return Out;
	}

	// The save is this page's own sections and, beside them, the ones it carries for a game that
	// knows more. Only here do the two meet: Sections() stays this page's own, so nothing carried
	// reaches the session log or the state a sitting is held against. Where both have a section,
	// this page's is the one that was played, so it wins.
	std::string FGame::SaveText() const
	{
		SaveSim::FSections All = Sections();
		All.insert(R.Carried.begin(), R.Carried.end());
		return ToText(SaveSim::EncodeSnapshot(All, static_cast<std::uint64_t>(R.Saves)));
	}

	std::string FGame::BookText(const FStickers& Book)
	{
		SaveSim::FSections Out;
		Out[{ StickersType, "" }] = Book.Write();
		return ToText(SaveSim::EncodeSnapshot(Out, 0));
	}

	std::string FGame::BookOf(const std::string& Save) const
	{
		std::string Problem;
		FRun Loaded = Load(Save, Problem);
		if (!Problem.empty())
		{
			return "";
		}
		if (Loaded.Stickers.bFromOldSave)
		{
			Loaded.Stickers.EndOfDay(W.Jobs); // replaced, that run's day never ends: what it proves goes in now
		}
		return BookText(Loaded.Stickers);
	}

	std::string FGame::KeepBook(const std::string& Text, bool bNewRun)
	{
		FBytes Bytes;
		SaveSim::FSections Stored;
		std::uint64_t Sequence = 0;
		std::string Problem;
		FStickers Kept;
		if (Text.empty() || !FromText(Text, Bytes))
		{
			return "BadSave";
		}
		const SaveSim::EDecode Decoded = SaveSim::DecodeSnapshot(Bytes, Stored, Sequence);
		if (Decoded != SaveSim::EDecode::Ok)
		{
			return Decoded == SaveSim::EDecode::Damaged ? "BadSave" : "NewerSave";
		}
		const auto Found = Stored.find({ StickersType, "" });
		if (Found == Stored.end())
		{
			return "BadSave";
		}
		if (!FStickers::Read(Found->second, Kept, Problem))
		{
			return Found->second.Version > StickersVersion ? "NewerSave" : "BadSave";
		}
		R.Stickers.Keep(Kept, W.Jobs, bNewRun);
		return "";
	}

	std::string FGame::StateJson() const
	{
		FJson Json;
		Json.Object().Object("state");
		if (R.Phase != EPhase::Title)
		{
			for (const auto& [Id, Section] : Sections())
			{
				if (BelongsInLog(Id.Type))
				{
					const std::string Name = SectionName(Id.Type) + (Id.Key.empty() ? "" : ":" + Id.Key);
					Json.Str(Name.c_str(), ToHex(Section.Payload));
				}
			}
		}
		return Json.Close().Close().Text();
	}

	// The first lines of a sitting: a copy of the save, so the replay can begin from there.
	void FGame::StartLog()
	{
		R.Log.clear();
		R.SittingMs = 0;
		R.BagsNumbered = 0;
		for (FShelfBag& Bag : R.Bags)
		{
			Bag.Number = ++R.BagsNumbered;
		}
		Log(SessionSim::Started(BuildName, W.Preset, R.Tester), Now(), 0);
		for (const auto& [Id, Section] : Sections())
		{
			if (BelongsInLog(Id.Type))
			{
				Log(SessionSim::State(Id, Section), Now(), 0);
			}
		}
	}

	// ---- Reading

	std::string FGame::PresetOf(const std::string& SaveText)
	{
		FBytes Bytes;
		SaveSim::FSections Saved;
		std::uint64_t Sequence = 0;
		SaveSim::FRunInfoSave Info;
		std::string Problem;
		if (SaveText.empty() || !FromText(SaveText, Bytes) || SaveSim::DecodeSnapshot(Bytes, Saved, Sequence) != SaveSim::EDecode::Ok)
		{
			return "";
		}
		const auto Found = Saved.find({ SaveSim::Section::RunInfo, "" });
		return Found != Saved.end() && SaveSim::ReadRunInfo(Found->second, Info, Problem) ? Info.GameRulesRow : "";
	}

	FRun FGame::Load(const std::string& Text, std::string& OutWhy) const
	{
		FRun Loaded;
		FBytes Bytes;
		SaveSim::FSections Saved;
		std::uint64_t Sequence = 0;
		OutWhy = "BadSave";
		if (Text.empty() || !FromText(Text, Bytes))
		{
			return Loaded;
		}
		const SaveSim::EDecode Decoded = SaveSim::DecodeSnapshot(Bytes, Saved, Sequence);
		std::string Problem;
		if (Decoded != SaveSim::EDecode::Ok || !SaveSim::CheckVersions(Saved, Problem))
		{
			OutWhy = Decoded == SaveSim::EDecode::Damaged ? "BadSave" : "NewerSave";
			return Loaded;
		}
		// Every section this page asks for goes through Find, which keeps count: whatever is left
		// at the end belongs to a game that knows more than this one, and is carried along.
		std::set<SaveSim::FSectionId> Read;
		const auto Find = [&Saved, &Read](std::uint16_t Type, const std::string& Key) -> const SaveSim::FSection*
		{
			Read.insert({ Type, Key });
			const auto Found = Saved.find({ Type, Key });
			return Found == Saved.end() ? nullptr : &Found->second;
		};
		// The pots this run owns, each from its own key. The first is what makes it a save. A pot under any
		// other key isn't asked for, so it is carried below as it came: not lost, not changed and not grown
		// while the page has nowhere to show it.
		const SaveSim::FSection* PotSection = Find(SaveSim::Section::Plant, Loaded.ThePot().Key);
		const SaveSim::FSection* LampsSection = Find(SaveSim::Section::Lamps, "");
		const SaveSim::FSection* SuppliesSection = Find(SaveSim::Section::Supplies, "");
		const SaveSim::FSection* ShelfSection = Find(SaveSim::Section::Bags, ShelfKey);
		const SaveSim::FSection* ScaleSection = Find(SaveSim::Section::Scale, ScaleKey);
		const SaveSim::FSection* ProductSection = Find(SaveSim::Section::Product, SaveSim::FirstProductSaveKey);
		const SaveSim::FSection* ExtrasSection = Find(ExtrasType, "");
		SaveSim::FPlantSave Pot;
		SaveSim::FSuppliesSave Supplies;
		SaveSim::FBagsSave Shelf;
		SaveSim::FScaleSave Scale;
		SaveSim::FProductSave Product;
		FFieldReader Extras;
		if (!PotSection || !SuppliesSection || !ShelfSection || !ScaleSection || !ProductSection || !ExtrasSection
			|| !SaveSim::ReadPlant(*PotSection, Pot, Problem) || !SaveSim::ReadSupplies(*SuppliesSection, Supplies, Problem)
			|| !SaveSim::ReadBags(*ShelfSection, Shelf, Problem) || !SaveSim::ReadScale(*ScaleSection, Scale, Problem)
			|| !SaveSim::ReadProduct(*ProductSection, Product, Problem)
			|| !SaveSim::OpenSection(*ExtrasSection, ExtrasVersion, "prototype", Extras, Problem))
		{
			OutWhy = ExtrasSection != nullptr && ExtrasSection->Version > ExtrasVersion ? "NewerSave" : "BadSave";
			return Loaded;
		}

		EconomySim::FEvents Ignored;
		std::vector<std::string> Notes;
		Loaded.Economy = EconomySim::NewEconomy(Setup(), EconomySim::StartOfDay(1) + Setup().Rules.WakeUpHour * EconomySim::MinutesPerHour, 0, Ignored);
		if (!SaveSim::ReadEconomy(Find(SaveSim::Section::Money, ""), Find(SaveSim::Section::Orders, ""), Find(SaveSim::Section::Bills, ""),
				Setup(), Loaded.Economy, Notes, Problem))
		{
			return Loaded;
		}
		Loaded.LampCm = Pot.LampHeightAboveSoilCm;
		Loaded.Seeds = Supplies.Seeds; // every kind, also one this game has no plant for: it isn't its to throw away
		Loaded.Seeds.try_emplace(W.Starter().Row, 0);
		Loaded.Baggies = Supplies.Items[BaggieRow];
		Loaded.Gear = Supplies.Items;
		Loaded.Gear.erase(BaggieRow);
		Loaded.Pan = Scale.Pan;
		Loaded.Hands = Scale.Random;
		Loaded.ProductName = Product.Name;

		std::int64_t Story = 0;
		std::string Size;
		Extras.ReadUInt64(EExtra::Seed, Loaded.Seed);
		Extras.ReadString(EExtra::Tester, Loaded.Tester);
		Extras.ReadInt32(EExtra::Saves, Loaded.Saves);
		Extras.ReadBool(EExtra::ClosetOpened, Loaded.bClosetOpened);
		Loaded.Closet = ClosetAsBefore(Loaded, W.Window);
		for (const FFieldReader& Closet : Extras.ReadObjects(EExtra::Closet))
		{
			std::int32_t OnHour = 0;
			std::int32_t OffHour = 0;
			Closet.ReadBool(1, Loaded.Closet.bDoorOpen);
			Closet.ReadBool(2, Loaded.Closet.bSwitchOn);
			Closet.ReadInt32(4, OnHour);
			Closet.ReadInt32(5, OffHour);
			if (!DaySim::TurnDial(Loaded.Closet, OnHour, OffHour, Loaded.Economy.Minute))
			{
				OutWhy = "BadSave"; // hours no clock has
				return Loaded;
			}
			Closet.ReadBool(3, Loaded.Closet.bLitThisHour);
		}
		// What a pot's section says is in it. False for a plant this game can't grow.
		const auto PutIn = [this, &Loaded](FRunPot& InPot, const SaveSim::FPlantSave& Saved)
		{
			InPot.bPlanted = Saved.bHasPlant;
			InPot.Plant = Saved.bHasPlant ? Saved.Plant : PlantSim::FPlant();
			InPot.Strain = Saved.bHasPlant && !Saved.StrainRow.empty() ? Saved.StrainRow : W.Starter().StrainRow;
			if (W.KindOfStrain(InPot.Strain) == nullptr)
			{
				return false;
			}
			if (InPot.bPlanted)
			{
				InPot.Genes = Saved.Genes;
				if (!InPot.Genes.bHasGenome)
				{
					InPot.Genes = GenesFor(InPot.Strain, Loaded.Economy.Minute); // planted before this page gave it any
				}
				PlantSim::RestoreLine(InPot.Genes, W.Genetics.Line(InPot.Strain));
				InPot.Line = Saved.Line;
			}
			return true;
		};
		if (!PutIn(Loaded.ThePot(), Pot))
		{
			OutWhy = "NewerSave";
			return Loaded;
		}
		if (const SaveSim::FSection* BookSection = Find(SaveSim::Section::CrossBook, ""))
		{
			if (!SaveSim::ReadCrossBook(*BookSection, Loaded.Book, Problem))
			{
				OutWhy = BookSection->Version > SaveSim::CrossBookVersion ? "NewerSave" : "BadSave";
				return Loaded;
			}
		}
		// A cross is a product: its name is in the section under its key.
		for (const PlantSim::FCross& Cross : Loaded.Book.Crosses)
		{
			if (const SaveSim::FSection* Section = Find(SaveSim::Section::Product, Cross.Key))
			{
				SaveSim::FProductSave Named;
				if (!SaveSim::ReadProduct(*Section, Named, Problem))
				{
					OutWhy = "BadSave";
					return Loaded;
				}
				if (!Named.Name.empty())
				{
					Loaded.CrossNames[Cross.Key] = Named.Name;
				}
			}
		}
		Extras.ReadBool(EExtra::JointSeen, Loaded.ThePot().bJointSeen); // that one is the first pot's
		Extras.ReadBool(EExtra::Soil, Loaded.ThePot().bSoil);
		Extras.ReadBool(EExtra::Watered, Loaded.ThePot().bWatered);
		for (std::size_t Index = 1; Index < PotsOwned(Loaded); ++Index)
		{
			FRunPot InPot(("Pot" + std::to_string(Index + 1)).c_str());
			if (const SaveSim::FSection* Section = Find(SaveSim::Section::Plant, InPot.Key))
			{
				SaveSim::FPlantSave Saved;
				if (!SaveSim::ReadPlant(*Section, Saved, Problem))
				{
					OutWhy = "BadSave";
					return Loaded;
				}
				if (!PutIn(InPot, Saved))
				{
					OutWhy = "NewerSave";
					return Loaded;
				}
			}
			for (const FFieldReader& Object : Extras.ReadObjects(EExtra::OtherPot))
			{
				std::string Key;
				Object.ReadString(1, Key);
				if (Key == InPot.Key)
				{
					Object.ReadBool(2, InPot.bSoil);
					Object.ReadBool(3, InPot.bWatered);
					Object.ReadBool(4, InPot.bJointSeen);
				}
			}
			InPot.bSoil = InPot.bSoil || InPot.bPlanted;
			Loaded.Pots.push_back(InPot);
		}
		if (LampsSection != nullptr)
		{
			SaveSim::FLampsSave Lamps;
			if (!SaveSim::ReadLamps(*LampsSection, Lamps, Problem))
			{
				OutWhy = "BadSave";
				return Loaded;
			}
			// Only what this page writes: the two lamps it knows, each on its own hook. Anything else is a
			// later game's closet, and opening half of it would write the rest away.
			const bool bTwo = Lamps.Lamps.size() == 2 && LampCountOf(Loaded) == 2;
			bool bHung[2] = {};
			for (const SaveSim::FLampSave& Lamp : Lamps.Lamps)
			{
				const int Hook = Lamp.SpotRow == LampHooks[0] ? 0 : Lamp.SpotRow == LampHooks[1] ? 1 : -1;
				if (!bTwo || Hook < 0 || bHung[Hook] || Lamp.GearRow != LampRow || !Lamp.bOn)
				{
					OutWhy = "NewerSave";
					return Loaded;
				}
				bHung[Hook] = true;
				(Hook == 0 ? Loaded.LampCm : Loaded.Lamp2Cm) = Lamp.HeightCm;
			}
		}
		FitCloset(Loaded);
		Extras.ReadInt64(EExtra::StoryRandom, Story);
		Extras.ReadString(EExtra::TrayInUse, Loaded.Tray);
		Extras.ReadString(EExtra::SizeInUse, Size);
		Extras.ReadBool(EExtra::DoorOpen, Loaded.bDoorOpen);
		Extras.ReadInt32(EExtra::OfferedBag, Loaded.OfferedBag);
		Extras.ReadBool(EExtra::PhoneLit, Loaded.Phone.bLit);
		Extras.ReadString(EExtra::LastContact, Loaded.LastContact);
		Loaded.Story.State = static_cast<std::uint32_t>(Story);
		const auto IndexOf = [](const auto& Rows, const std::string& Name)
		{
			const auto Found = std::find_if(Rows.begin(), Rows.end(), [&Name](const auto& Row) { return Row.Name == Name; });
			return Found == Rows.end() ? -1 : static_cast<int>(Found - Rows.begin());
		};
		Loaded.Size = std::max(0, IndexOf(Setup().PackageSizes, Size));

		for (const FFieldReader& Object : Extras.ReadObjects(EExtra::TrayPlace))
		{
			FTray Tray;
			SaveSim::FBatchSave Batch;
			Object.ReadString(1, Tray.Key);
			Object.ReadBool(2, Tray.bStash);
			Object.ReadBool(3, Tray.bOnTable);
			Object.ReadFloat(4, Tray.HarvestGrams);
			Object.ReadFloat(5, Tray.SoldGrams);
			Object.ReadInt64(6, Tray.Made);
			Object.ReadBool(7, Tray.bToldLast);
			Tray.Heard = Object.ReadStrings(8);
			Object.ReadBool(9, Tray.bTelling);
			Object.ReadInt64(10, Tray.Cut);
			const SaveSim::FSection* Section = Find(SaveSim::Section::Batch, Tray.Key);
			if (Section == nullptr || !SaveSim::ReadBatch(*Section, Batch, Problem))
			{
				return Loaded;
			}
			Tray.Batch = Batch.Batch;
			Tray.Strain = Batch.ProductKey;
			if (!Tray.Strain.empty())
			{
				Find(SaveSim::Section::Product, Tray.Strain); // written again with the tray
				if (W.KindOfStrain(Tray.Strain) == nullptr && PlantSim::FindCross(Loaded.Book, Tray.Strain) == nullptr)
				{
					OutWhy = "NewerSave"; // buds of something this game doesn't know
					return Loaded;
				}
			}
			Loaded.Trays.push_back(Tray);
		}
		const std::vector<FFieldReader> Origins = Extras.ReadObjects(EExtra::BagFrom);
		for (std::size_t Index = 0; Index < Shelf.Bags.size(); ++Index)
		{
			FShelfBag Bag;
			Bag.Bag = Shelf.Bags[Index].Bag;
			if (Index < Origins.size())
			{
				Origins[Index].ReadBool(1, Bag.bStash);
				Origins[Index].ReadString(2, Bag.From);
			}
			if (Shelf.Bags[Index].ProductKey != SaveSim::FirstProductSaveKey)
			{
				Bag.Strain = Shelf.Bags[Index].ProductKey;
				if (W.KindOfStrain(Bag.Strain) == nullptr && PlantSim::FindCross(Loaded.Book, Bag.Strain) == nullptr)
				{
					OutWhy = "NewerSave";
					return Loaded;
				}
			}
			Loaded.Bags.push_back(Bag);
		}
		Loaded.Texts = ReadMessages(Extras, EExtra::Text, W);
		Loaded.OnTheWay = ReadMessages(Extras, EExtra::TextOnTheWay, W);
		for (const FFieldReader& Object : Extras.ReadObjects(EExtra::Card))
		{
			FOrderCard Card;
			std::string Customer;
			std::string Package;
			Object.ReadInt32(1, Card.Id);
			Object.ReadString(2, Customer);
			Object.ReadString(3, Package);
			Object.ReadInt64(4, Card.VisitMinute);
			Object.ReadBool(5, Card.bFirstVisit);
			Object.ReadInt64(6, Card.Price);
			Object.ReadString(7, Card.Ended);
			Card.Customer = IndexOf(Setup().Customers, Customer);
			Card.Package = IndexOf(Setup().PackageSizes, Package);
			if (Card.Customer >= 0 && Card.Package >= 0)
			{
				Loaded.Cards.push_back(Card);
			}
		}
		for (const FFieldReader& Object : Extras.ReadObjects(EExtra::LastRow))
		{
			std::string About;
			std::string Row;
			Object.ReadString(1, About);
			Object.ReadString(2, Row);
			Loaded.LastRow[About] = Row;
		}
		Loaded.Told = Extras.ReadStrings(EExtra::Told);
		Loaded.SeededNews = Extras.ReadStrings(EExtra::PollenNews);
		Extras.ReadInt32(EExtra::ToldDay, Loaded.ToldDay);
		for (const FFieldReader& Object : Extras.ReadObjects(EExtra::Lesson))
		{
			std::string Name;
			Object.ReadString(1, Name);
			for (const ELesson Lesson : { ELesson::Look, ELesson::Price })
			{
				if (Name == LessonName(Lesson))
				{
					FLessonMark& Marked = Loaded.Lessons[static_cast<std::size_t>(Lesson)];
					Object.ReadBool(2, Marked.bDone);
					Object.ReadBool(3, Marked.bUp);
					Object.ReadBool(4, Marked.bHalfway);
					Object.ReadInt64(5, Marked.Up);
					Object.ReadInt64(6, Marked.Shown);
					Object.ReadInt32(7, Marked.Bag);
				}
			}
		}
		Extras.ReadBool(EExtra::OwnBudSeen, Loaded.bOwnBudSeen);
		static_cast<DaySim::FDay&>(Loaded.Today) = DaySim::FirstDay(Loaded.Economy.Minute); // for a save from before the day was kept
		Extras.ReadInt32(EExtra::WokeDay, Loaded.Today.WokeDay);
		Extras.ReadInt32(EExtra::AwayDay, Loaded.AwayDay);
		Extras.ReadFloat(EExtra::TipBurnBefore, Loaded.Today.TipBurnBefore);
		Extras.ReadFloat(EExtra::LegginessBefore, Loaded.Today.LegginessBefore);
		Extras.ReadBool(EExtra::WokeSoaked, Loaded.Today.bWokeSoaked);
		Extras.ReadBool(EExtra::WateredToday, Loaded.Today.bWatered);
		Extras.ReadBool(EExtra::PlantDied, Loaded.Today.bPlantDied);
		Extras.ReadBool(EExtra::Shorted, Loaded.Today.bShorted);
		Extras.ReadBool(EExtra::RentPaid, Loaded.Today.bRentPaid);
		for (const std::string& Done : Extras.ReadStrings(EExtra::Nudged))
		{
			for (const auto& [Step, bDone] : Loaded.Today.Nudges())
			{
				*bDone = *bDone || Done == Step;
			}
		}

		if (const SaveSim::FSection* Section = Find(StickersType, ""))
		{
			if (!FStickers::Read(*Section, Loaded.Stickers, Problem))
			{
				OutWhy = Section->Version > StickersVersion ? "NewerSave" : "BadSave";
				return Loaded;
			}
		}
		else
		{
			Loaded.Stickers = StickersWhenMissing(Loaded, Setup());
		}
		Loaded.Stickers.RunId = Loaded.Seed;

		// A save made over the summary comes back in the morning it leads to.
		Loaded.Phase = Loaded.Economy.bEvicted ? EPhase::Evicted : EPhase::Awake;
		// What this page didn't ask for is not its to throw away: a newer page wrote it, or the PC
		// game did (the day's notes, the phone, the regulars). SaveText gives it back as it came, so
		// opening a run here loses none of those sections (docs/proposals/save-plan.md, "The one rule").
		// The run's own tag and the clock are left out: every save writes those fresh.
		Read.insert({ SaveSim::Section::RunInfo, "" });
		Read.insert({ SaveSim::Section::Clock, "" });
		// Val, who buys the extra. A save from before her: due the next time her day comes.
		if (W.Val.bEnabled)
		{
			if (!SaveSim::LoadBulkBuyer(Saved, W.Val, Setup().Rules, Loaded.Seed, Loaded.Economy.Minute, Loaded.Val, Problem))
			{
				const auto Hers = Saved.find({ SaveSim::Section::BulkBuyer, "" });
				OutWhy = Hers != Saved.end() && Hers->second.Version > SaveSim::BulkBuyerVersion ? "NewerSave" : "BadSave";
				return Loaded;
			}
			Read.insert({ SaveSim::Section::BulkBuyer, "" });
		}
		std::size_t CarriedBytes = 0;
		for (auto& [Id, Section] : Saved)
		{
			if (Read.count(Id) == 0)
			{
				CarriedBytes += 10 + Id.Key.size() + Section.Payload.size();
				Loaded.Carried.emplace(Id, std::move(Section));
			}
		}
		if (CarriedBytes > MostCarriedBytes)
		{
			OutWhy = "NewerSave"; // more than any page of today's would write: all of it or none
			return Loaded;
		}
		OutWhy.clear();
		return Loaded;
	}

	bool FGame::Resume(const std::string& Text, std::string& OutWhy)
	{
		FRun Loaded = Load(Text, OutWhy);
		if (!OutWhy.empty())
		{
			return false;
		}
		if (PresetOf(Text) != W.Preset)
		{
			OutWhy = "NewerSave"; // rules this page has never heard of: Main.cpp hands every other save to a game that plays by its own
			return false;
		}
		R = std::move(Loaded);
		RebuildBranches();
		PriceBy = 0;
		SeatSim::GetEveryoneUp(Roster); // who is here stays; a run opens with everybody up
		StartLog();
		UpdateDoor();
		if (DaySim::WokeUp(R.Phone, PhoneRules(), Now()))
		{
			Buzz(false);
		}
		return true;
	}
}
