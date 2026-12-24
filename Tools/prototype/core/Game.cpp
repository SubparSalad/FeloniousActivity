// The player's commands, the clock, the phone, the door and the night. See Game.h.

#include "Game.h"

#include "Economy/OfferLess.h"

#include <algorithm>
#include <iterator>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <numeric>

namespace Proto
{
	namespace
	{
		std::vector<std::string> SplitWords(const std::string& Line)
		{
			std::vector<std::string> Words;
			std::string Word;
			for (const char Char : Line)
			{
				if (Char != ' ')
				{
					Word += Char;
				}
				else if (!Word.empty())
				{
					Words.push_back(Word);
					Word.clear();
				}
			}
			if (!Word.empty())
			{
				Words.push_back(Word);
			}
			return Words;
		}

		std::string WordAt(const std::vector<std::string>& Words, std::size_t Index)
		{
			return Index < Words.size() ? Words[Index] : std::string();
		}

		// A whole number of at most 15 digits, which JavaScript holds exactly.
		bool ReadWhole(const std::string& Text, std::int64_t& Out)
		{
			const bool bNegative = !Text.empty() && Text[0] == '-';
			const std::string Digits = bNegative ? Text.substr(1) : Text;
			if (Digits.empty() || Digits.size() > 15 || Digits.find_first_not_of("0123456789") != std::string::npos)
			{
				return false;
			}
			Out = std::strtoll(Text.c_str(), nullptr, 10);
			return true;
		}

		// A plain decimal such as 72.5. Nothing fancier: no exponents, no "nan".
		bool ReadDecimal(const std::string& Text, double& Out)
		{
			const std::size_t Dot = Text.find('.');
			std::int64_t Whole = 0;
			std::int64_t Fraction = 0;
			if (Dot == std::string::npos)
			{
				if (!ReadWhole(Text, Whole))
				{
					return false;
				}
				Out = static_cast<double>(Whole);
				return true;
			}
			const std::string After = Text.substr(Dot + 1);
			if (!ReadWhole(Text.substr(0, Dot), Whole) || After.empty() || After[0] == '-' || !ReadWhole(After, Fraction))
			{
				return false;
			}
			Out = std::strtod(Text.c_str(), nullptr);
			return true;
		}

		std::string Lower(std::string Text)
		{
			for (char& Char : Text)
			{
				Char = Char >= 'A' && Char <= 'Z' ? static_cast<char>(Char - 'A' + 'a') : Char;
			}
			return Text;
		}

		// A name as the player meant it: no control characters, and no spaces at the ends.
		std::string TidyName(const std::string& Typed)
		{
			std::string Name;
			for (const char Char : Typed)
			{
				const unsigned char Byte = static_cast<unsigned char>(Char);
				if (Byte >= 0x20 && Byte != 0x7F)
				{
					Name += Char;
				}
			}
			const std::size_t First = Name.find_first_not_of(' ');
			return First == std::string::npos ? "" : Name.substr(First, Name.find_last_not_of(' ') - First + 1);
		}

		// Phones type a curly apostrophe where the table has a straight one.
		std::string PlainApostrophes(std::string Text)
		{
			const std::string Curly = "\xE2\x80\x99";
			for (std::size_t At = Text.find(Curly); At != std::string::npos; At = Text.find(Curly, At + 1))
			{
				Text.replace(At, Curly.size(), "'");
			}
			return Text;
		}

		std::string SimpleCue(const char* Name)
		{
			return FJson().Object().Str("cue", Name).Close().Text();
		}

		// The situation in DT_Barks for a line the selling model asks for.
		const char* SituationOf(EconomySim::ELine Line)
		{
			using EconomySim::ELine;
			switch (Line)
			{
			case ELine::FirstOrder: return "FirstOrder";
			case ELine::Order: return "Order";
			case ELine::Declined: return "Declined";
			case ELine::DoorHello: return "DoorHello";
			case ELine::Haggle: return "Haggle";
			case ELine::MetInMiddle: return "MetInMiddle";
			case ELine::ThinBag: return "ThinBag";
			case ELine::GotDiscount: return "GotDiscount";
			case ELine::HeldPays: return "HeldPays";
			case ELine::HeldLeaves: return "HeldLeaves";
			case ELine::TooExpensive: return "TooExpensive";
			case ELine::Thanks: return "Thanks";
			case ELine::LightBag: return "LightBag";
			case ELine::HeavyBag: return "HeavyBag";
			case ELine::RentReminder: return "RentReminder";
			case ELine::RentTaken: return "RentTaken";
			case ELine::NoAnswer: return "NoAnswer";
			case ELine::OfferTakes: return "OfferTakes";
			case ELine::OfferWaits: return "OfferWaits";
			case ELine::NoExtra: return "NoExtra";
			default: return ""; // the rest belong to later versions, or to the ending
			}
		}
	}

	FGame::FGame(const FWorld& InWorld) : W(InWorld) {}

	// ---- One line in, one line out

	std::string FGame::Call(const std::string& Line)
	{
		if (!W.Problems.empty())
		{
			FJson Json;
			Json.Object().Bool("ok", false).Str("why", "BadTables").Array("problems");
			for (const std::string& Problem : W.Problems)
			{
				Json.StrItem(Problem);
			}
			return Json.Close().Array("cues").Close().Object("view").Close().Close().Text();
		}
		Seat = 1;
		std::vector<std::string> Words = SplitWords(Line);
		std::string Said = Line; // the line without "as N"
		if (WordAt(Words, 0) == "as")
		{
			std::int64_t Who = 0;
			const std::string Asked = WordAt(Words, 2);
			// Only what a player does in the run has a seat. The rest is the host's own.
			const bool bOwn = Asked.empty() || Asked == "as" || Asked == "new" || Asked == "resume" || Asked == "book" || Asked == "sandbox"
				|| Asked == "tick" || Asked == "ticks" || Asked == "back" || Asked == "join" || Asked == "leave" || Asked == "tables" || Asked == "rules";
			if (bOwn || !ReadWhole(WordAt(Words, 1), Who) || Who < 1 || Who > SeatSim::MaxSeats || !SeatSim::InRoom(Roster, static_cast<int>(Who)))
			{
				Why = bOwn ? "NotForSeat" : "NotInRoom";
				Cues.clear();
				return Reply();
			}
			Seat = static_cast<int>(Who);
			Words.erase(Words.begin(), Words.begin() + 2);
			std::size_t At = 0;
			for (int Word = 0; Word < 2; ++Word)
			{
				At = Said.find(' ', Said.find_first_not_of(' ', At));
			}
			Said.erase(0, Said.find_first_not_of(' ', At));
		}
		const std::string Verb = WordAt(Words, 0);
		if (Verb == "rules")
		{
			return RulesJson();
		}
		if (Verb == "view")
		{
			return WholeView();
		}
		if (Verb == "save")
		{
			return FJson().Object().Str("save", R.Saves > 0 ? SaveText() : "").Close().Text();
		}
		if (Verb == "book" && (Words.size() < 2 || Words[1] == "of")) // this run's, or the one a save holds
		{
			const std::string Book = Words.size() > 1 ? BookOf(WordAt(Words, 2)) : R.Phase == EPhase::Title ? "" : BookText(R.Stickers);
			return FJson().Object().Str("book", Book).Close().Text();
		}
		if (Verb == "log")
		{
			return FJson().Object().Str("log", R.Log).Close().Text();
		}
		if (Verb == "state")
		{
			return StateJson();
		}
		if (Verb == "truth")
		{
			return TruthJson();
		}
		if (Verb == "ticks") // "ticks 100 37": many clock steps with one answer, for a game catching up
		{
			std::int64_t Count = 0;
			Why.clear();
			const std::vector<std::string> One{ "tick", WordAt(Words, 1) };
			for (ReadWhole(WordAt(Words, 2), Count); Count > 0 && Why.empty(); --Count)
			{
				Cues.clear(); // nobody hears what a game catching up went past
				Play("tick", One, One[1]);
				UpdateLessons(); // as after any line, so that this is the same as that many ticks
			}
			return Reply();
		}
		Why.clear();
		Cues.clear();
		const std::size_t Space = Said.find(' ');
		Play(Verb, Words, Space == std::string::npos ? "" : Said.substr(Space + 1));
		UpdateLessons();
		return Reply();
	}

	std::string FGame::StaysOn(const FGame& Tried)
	{
		Why = Tried.W.Problems.empty() ? Tried.Why : "BadTables";
		Cues.clear();
		return Reply();
	}

	void FGame::Refuse(const std::string& Reason)
	{
		Why = Reason;
	}

	void FGame::Play(const std::string& Verb, const std::vector<std::string>& Words, const std::string& Rest)
	{
		if (Verb == "join" || Verb == "leave")
		{
			Comings(Verb, Words);
			return;
		}
		if (Verb == "new")
		{
			std::int64_t Seed = 0;
			if (!ReadWhole(WordAt(Words, 1), Seed) || Seed < 0)
			{
				Refuse("BadNumber");
				return;
			}
			NewRun(static_cast<std::uint64_t>(Seed), WordAt(Words, 2));
			return;
		}
		if (Verb == "resume")
		{
			std::string Problem;
			if (!Resume(Rest, Problem))
			{
				Refuse(Problem);
			}
			return;
		}
		if (R.Phase == EPhase::Title)
		{
			Refuse("NotStarted");
			return;
		}
		if (Verb == "book")
		{
			const bool bNewRun = Words[1] == "new";
			const std::string Problem = KeepBook(WordAt(Words, bNewRun ? 2 : 1), bNewRun);
			if (!Problem.empty())
			{
				Refuse(Problem);
			}
			return;
		}
		if (Verb == "sandbox")
		{
			if (R.Stickers.bFromOldSave)
			{
				R.Stickers = FStickers(); // what was worked out from this run doesn't count either
				R.Stickers.RunId = R.Seed;
			}
			R.Stickers.bCounts = false; // other numbers than the game's own: nothing goes in the book
			return;
		}
		if (Verb == "loose")
		{
			// The Sandbox's: which sex the next loose seed turns out to be.
			const std::string Sex = WordAt(Words, 1);
			if (R.Stickers.bCounts || (Sex != "male" && Sex != "female"))
			{
				Refuse("NotSandbox");
				return;
			}
			R.WantedSex = Sex;
			return;
		}
		if (Verb == "tick")
		{
			std::int64_t Ms = 0;
			if (!ReadWhole(WordAt(Words, 1), Ms) || Ms < 0)
			{
				Refuse("BadNumber");
				return;
			}
			Tick(Ms);
			return;
		}
		if (Verb == "back")
		{
			CameBack();
			return;
		}
		if (Verb == "wake")
		{
			if (R.Phase == EPhase::Summary)
			{
				Wake();
			}
			else
			{
				Refuse("NotAsleep");
			}
			return;
		}
		if (R.Phase != EPhase::Awake)
		{
			Refuse("NotAwake");
			return;
		}
		PlayAwake(Verb, Words, Rest);
	}

	void FGame::PlayAwake(const std::string& Verb, const std::vector<std::string>& Words, const std::string& Rest)
	{
		using SeatSim::EThing;
		if (Verb != "look") // the page says that by itself, while somebody stands at the plant
		{
			R.StillMs = std::min(R.StillMs, TunedMs("QuietThoughtSeconds") - TunedMs("QuietThoughtAfterTouchSeconds"));
		}
		const bool bScale = Verb == "tray" || Verb == "size" || Verb == "add" || Verb == "take" || Verb == "seal" || Verb == "name" || Verb == "suggest";
		const bool bDoor = Verb == "door" || Verb == "offer" || Verb == "hold" || Verb == "middle" || Verb == "theirs"
			|| (Verb == "val" && (WordAt(Words, 1) == "put" || WordAt(Words, 1) == "tip" || WordAt(Words, 1) == "close"));
		// Somebody walked away from the scale or the door. A naming box keeps the scale, and a
		// customer who is haggling keeps the door.
		const EconomySim::FOrder* AtDoor = R.bDoorOpen ? EconomySim::FindOrder(R.Economy, R.Caller) : nullptr;
		const bool bHaggling = AtDoor != nullptr && AtDoor->Status == EconomySim::EOrderStatus::Haggling;
		if (Verb == "letgo")
		{
			const std::string What = WordAt(Words, 1);
			if (What == "scale" && Mine(EThing::Scale) && !R.bNaming)
			{
				SeatSim::LetGo(R.Holds, EThing::Scale);
			}
			if (What == "door" && Mine(EThing::Door) && !bHaggling)
			{
				SeatSim::LetGo(R.Holds, EThing::Door);
			}
			return;
		}
		// What the page has just shown is no deed: it lets go of nothing and needs nothing free.
		if (Verb == "saw")
		{
			Saw(WordAt(Words, 1), WordAt(Words, 2));
			return;
		}
		if (R.bNaming && Mine(EThing::Scale) && Verb != "name" && Verb != "suggest")
		{
			Refuse("NameFirst");
			return;
		}
		if (Mine(EThing::Trim) && Verb != "trim")
		{
			Refuse("TrimFirst");
			return;
		}
		const auto Taken = [this](EThing Thing) { return SeatSim::AnotherHasIt(R.Holds, Thing, Seat); };
		if ((Verb == "pour" && Taken(EThing::Can)) || (Verb == "lamp" && Taken(EThing::Lamp)) || ((Verb == "cut" || Verb == "trim") && Taken(EThing::Trim))
			|| (bScale && Taken(EThing::Scale)) || (bDoor && Taken(EThing::Door)))
		{
			Refuse("Taken");
			return;
		}
		// With others in the room, looking is not doing: the phone, a text, a look at the plant
		// (the page sends one by itself) and the jar's count let go of nothing and get nobody
		// up. Alone they end a pour, as they always have.
		const bool bLooking = Verb == "read" || Verb == "phone" || Verb == "look" || Verb == "count";
		if (!bLooking || SeatSim::Players(Roster) == 1)
		{
			SeatSim::Acted(Roster, Seat);
			// Doing one thing lets go of the other, and walking off frees the scale and the door.
			if (Verb != "pour" && Mine(EThing::Can))
			{
				StopPouring();
			}
			if (Verb != "lamp" && Mine(EThing::Lamp))
			{
				LetGoOfLamp();
			}
			if (!bScale && Mine(EThing::Scale))
			{
				SeatSim::LetGo(R.Holds, EThing::Scale);
			}
			if (!bDoor && !bHaggling && Mine(EThing::Door))
			{
				SeatSim::LetGo(R.Holds, EThing::Door);
			}
		}

		if (Verb == "sleep")
		{
			SeatSim::LieDown(Roster, Seat);
			SleepIfAllAre();
		}
		else if (const std::string Unseen = WhyNotSee(Verb, WordAt(Words, 1)); !Unseen.empty())
		{
			Refuse(Unseen);
		}
		else if (Verb != "getup" && !PlayCloset(Verb, Words) && !PlayTable(Verb, Words, Rest) && !PlayPhone(Verb, Words) && !PlayDoor(Verb, Words)
			&& !PlayDrying(Verb, Words) && !PlayVal(Verb, Words))
		{
			Refuse("Unknown");
		}
		if (Why.empty() && R.Phase == EPhase::Awake)
		{
			// The scale stays yours until the bag is sealed, the door until you turn away from it.
			if ((bScale && Verb != "seal" && Verb != "name") || (Verb == "seal" && R.bNaming))
			{
				SeatSim::Take(R.Holds, EThing::Scale, Seat);
			}
			if (bDoor && R.bDoorOpen)
			{
				SeatSim::Take(R.Holds, EThing::Door, Seat);
			}
		}
	}

	std::int64_t FGame::CountsAsleepMs() const
	{
		return static_cast<std::int64_t>(W.Tune("AwayCountsAsleepMinutes") * 60000.0);
	}

	void FGame::Comings(const std::string& Verb, const std::vector<std::string>& Words)
	{
		std::int64_t Who = 0;
		if (!ReadWhole(WordAt(Words, 1), Who) || Who < 1 || Who > SeatSim::MaxSeats)
		{
			Refuse("BadNumber");
			return;
		}
		bShared = true;
		if (Verb == "join")
		{
			SeatSim::Join(Roster, static_cast<int>(Who));
			return;
		}
		LetGoOfSeat(static_cast<int>(Who));
		// The night waits a moment for them: a page that reloads is back before then.
		SeatSim::Leave(Roster, static_cast<int>(Who), static_cast<std::int64_t>(W.Tune("LeftStillCountsSeconds") * 1000.0));
	}

	void FGame::LetGoOfSeat(int Who)
	{
		using SeatSim::EThing;
		if (SeatSim::HasIt(R.Holds, EThing::Can, Who))
		{
			StopPouring();
		}
		if (SeatSim::HasIt(R.Holds, EThing::Lamp, Who))
		{
			LetGoOfLamp();
		}
		if (SeatSim::HasIt(R.Holds, EThing::Trim, Who))
		{
			SeatSim::LetGo(R.Holds, EThing::Trim); // the plant waits, uncut
		}
		if (SeatSim::HasIt(R.Holds, EThing::Scale, Who))
		{
			R.bNaming = false; // what is on the pan stays there
			R.bNameRefused = false;
			SeatSim::LetGo(R.Holds, EThing::Scale);
		}
		if (SeatSim::HasIt(R.Holds, EThing::Door, Who))
		{
			SeatSim::LetGo(R.Holds, EThing::Door); // still open: the next player at it takes over
		}
	}

	void FGame::SleepIfAllAre()
	{
		if (R.Phase == EPhase::Awake && SeatSim::EveryoneAsleep(Roster, CountsAsleepMs()))
		{
			Sleep(false);
		}
	}

	void FGame::NewRun(std::uint64_t Seed, const std::string& Tester)
	{
		R = FRun();
		PriceBy = 0;
		SeatSim::GetEveryoneUp(Roster);
		R.Phase = EPhase::Awake;
		R.Seed = Seed;
		R.Stickers.RunId = Seed;
		// A label, never a name: letters and digits only, whatever was sent. The session log has no way to quote the rest.
		R.Tester.clear();
		for (const char Letter : Tester)
		{
			if ((Letter >= '0' && Letter <= '9') || (Letter >= 'A' && Letter <= 'Z') || (Letter >= 'a' && Letter <= 'z'))
			{
				R.Tester += Letter;
			}
		}
		R.Seeds[W.Starter().Row] = W.Seeds;
		R.ThePot().Strain = W.Starter().StrainRow;
		R.Baggies = W.Baggies;
		R.LampCm = static_cast<float>(W.Tune("LampStartCm"));
		// One stream for the hands, one for which line somebody says. The selling model has its own.
		R.Hands = CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed * 2654435761u));
		R.Story = CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed * 2246822519u + 1u));

		// The jar in the closet: a carefully grown plant of the starter strain, cut down to size.
		FTray Stash;
		Stash.Key = StashKey;
		Stash.bStash = true;
		if (DaySim::StartingJar(*W.Starter().Strain, *W.PlantRules, W.Lamp, W.StashGrams, Stash.Batch))
		{
			R.Trays.push_back(Stash);
		}

		// The scale starts on the size the first regular buys.
		const EconomySim::FCustomer* First = nullptr;
		for (const EconomySim::FCustomer& Customer : Setup().Customers)
		{
			First = First == nullptr || Customer.FirstDay < First->FirstDay ? &Customer : First;
		}
		R.Size = First != nullptr ? std::max(0, First->UsualOrder) : 0;

		EconomySim::FEvents Start;
		R.Economy = EconomySim::NewEconomy(Setup(), EconomySim::StartOfDay(1) + Setup().Rules.WakeUpHour * EconomySim::MinutesPerHour, Seed, Start);
		R.Val = BulkBuyerSim::NewBuyer(W.Val, Setup().Rules, Seed, Now());
		static_cast<DaySim::FDay&>(R.Today) = DaySim::FirstDay(Now());
		StartLog();
		Handle(Start);
		Saved();
	}

	// ---- The closet

	// A seed goes into this pot's soil, whichever it came out of: a packet or an envelope.
	void FGame::PlantIn(std::size_t Chosen, const std::string& Strain, const PlantSim::FPlantGenes& Genes, const PlantSim::FPlantLine& Line)
	{
		FRunPot& InPot = R.Pots[Chosen];
		InPot.Strain = Strain;
		InPot.Plant = PlantSim::NewPlant(*W.PlantRules);
		InPot.Genes = Genes;
		// This seed's own hour: it ripens a little early or late, and its hairs run ahead or behind
		// its resin (nothing where the rules have no spread). Drawn from the run and the moment it
		// goes in, so there are no dice to save, and the plant keeps the result.
		CraftSim::FRandom Ripening = CraftSim::SeededRandom(
			static_cast<std::uint32_t>(R.Seed) ^ static_cast<std::uint32_t>(Now()) * 2654435761u
			^ static_cast<std::uint32_t>(Chosen) * 40503u); // two pots sown in one minute differ
		PlantSim::RollRipening(InPot.Plant, *W.PlantRules, CraftSim::NextUnit(Ripening));
		InPot.Line = Line;
		InPot.bJointSeen = false;
		InPot.bPlanted = true;
		InPot.bWatered = false;
		// A capful meant for the last plant doesn't wait for a seedling, unless another plant is standing.
		R.bCapfulInCan = R.bCapfulInCan && std::any_of(R.Pots.begin(), R.Pots.end(), [&InPot](const FRunPot& Any) { return &Any != &InPot && Any.bPlanted; });
		// What has already been said about the plants still standing isn't news because of this one.
		bool bOtherGrowing = false;
		for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
		{
			bOtherGrowing = bOtherGrowing || (&R.Pots[Index] != &InPot && !DaySim::NoPlant(Pot(Index)));
		}
		if (!bOtherGrowing)
		{
			DaySim::SeedPlanted(R.Today);
		}
		R.Stickers.Planted();
		Log(SessionSim::SeedPlanted(InPot.Key, InPot.Strain, W.PlantRulesRow, InPot.Plant.RipenShift));
		if (Chosen > 0)
		{
			Log(SessionSim::LampSet(InPot.Key, W.Lamp, R.LampCm, true)); // a replay hasn't seen this pot's lamp
		}
	}

	bool FGame::PlayCloset(const std::string& Verb, const std::vector<std::string>& Words)
	{
		// The pot a command is about: the one it names, or the first.
		const int Named = Numbered(Words, "Pot", R.Pots.size());
		if (Named < 0 && (Verb == "pick" || Verb == "look" || Verb == "soil" || Verb == "seed" || Verb == "pour" || Verb == "cut" || Verb == "clear" || Verb == "joint" || Verb == "pull" || Verb == "sow"))
		{
			Refuse("NoSuchPot");
			return true;
		}
		const std::size_t Chosen = static_cast<std::size_t>(std::max(0, Named));
		if (Verb == "closet")
		{
			const bool bOpen = WordAt(Words, 1) != "shut";
			if (bOpen && !R.bClosetOpened)
			{
				R.bClosetOpened = true;
				Log(SessionSim::ClosetOpened());
			}
			else if (bOpen == R.Closet.bDoorOpen)
			{
				return true; // it is already
			}
			DaySim::SetClosetDoor(R.Closet, bOpen, Now(), W.Window);
			Saved();
		}
		else if (Verb == "switch")
		{
			const std::string To = WordAt(Words, 1);
			DaySim::SetRoomSwitch(R.Closet, To == "on" || (To != "off" && !R.Closet.bSwitchOn), Now(), W.Window);
			Saved();
		}
		else if (Verb == "dial")
		{
			TurnDial(Words);
		}
		else if (Verb == "pick")
		{
			FRunPot& InPot = R.Pots[Chosen];
			if (!InPot.bPlanted || !PlantSim::PickMaleFlowers(InPot.Plant))
			{
				Refuse("NoMaleFlowers");
				return true;
			}
			Log(SessionSim::MaleFlowersPicked(InPot.Key));
			Saved();
		}
		else if (Verb == "look")
		{
			if (!R.Pots[Chosen].bPlanted)
			{
				Refuse("NothingPlanted");
				return true;
			}
			Log(SessionSim::PlantChecked(R.Pots[Chosen].Key));
		}
		else if (Verb == "breeding")
		{
			GiveLooseSeeds();
		}
		else if (Verb == "joint")
		{
			LookAtJoint(Chosen);
		}
		else if (Verb == "pull")
		{
			PullMale(Chosen);
		}
		else if (Verb == "tip")
		{
			TipEnvelope(WordAt(Words, 1));
		}
		else if (Verb == "soil")
		{
			Why = WhyNotSoil(Chosen);
			if (Why.empty())
			{
				R.Pots[Chosen].bSoil = true;
				Saved();
			}
		}
		else if (Verb == "seed")
		{
			// "seed", "seed RentParty", "seed Pot2", "seed RentParty Pot2".
			const std::string First = WordAt(Words, 1);
			const std::string Row = !First.empty() && First.rfind("Pot", 0) != 0 ? First : W.Starter().Row;
			Why = WhyNotSeed(Row, Chosen);
			if (Why.empty())
			{
				const FSeedKind& Kind = *W.KindOfSeed(Row);
				const PlantSim::FPlantGenes Genes = Kind.bMixed ? LooseSeed(Kind) : GenesFor(Kind.StrainRow, Now());
				R.Seeds[Row] -= 1;
				PlantIn(Chosen, Kind.StrainRow, Genes, PlantSim::FPlantLine());
				if (Kind.Row == "Bagseed" && !Texted("Plumber_Seeds_01"))
				{
					TextScene("Plumber_Seeds_01");
				}
				Saved();
			}
		}
		else if (Verb == "sow")
		{
			// "sow 3", "sow 3 Pot2": the next seed out of an envelope.
			SowEnvelope(WordAt(Words, 1), Chosen);
		}
		else if (Verb == "packet")
		{
			// It hangs on the door handle until somebody takes it in, so a page that has no picture of it changes nothing.
			if (!DaySim::TakeSecondPacket(W.SecondPacket, Now(), R.Seeds, R.Gear))
			{
				Refuse("NoPacket");
				return true;
			}
			Cue(FJson().Object().Str("cue", "Packet").Str("seed", W.SecondPacket.Strain).Close().Text());
			Saved();
		}
		else if (Verb == "pour")
		{
			if (Mine(SeatSim::EThing::Lamp))
			{
				LetGoOfLamp();
			}
			Pour(Words);
		}
		else if (Verb == "feed")
		{
			Why = WhyNotFeed();
			if (Why.empty())
			{
				R.bCapfulInCan = true;
			}
		}
		else if (Verb == "lamp")
		{
			if (Mine(SeatSim::EThing::Can))
			{
				StopPouring();
			}
			MoveLamp(Words);
		}
		else if (Verb == "cut")
		{
			Why = WhyNotCut(Chosen);
			if (Why.empty())
			{
				SeatSim::Take(R.Holds, SeatSim::EThing::Trim, Seat);
				R.TrimStartedMs = R.SittingMs;
				R.TrimPot = static_cast<int>(Chosen);
			}
		}
		else if (Verb == "trim")
		{
			Trim(Words);
		}
		else if (Verb == "clear")
		{
			Why = WhyNotClear(Chosen);
			if (Why.empty())
			{
				StopPouring();
				FRunPot& InPot = R.Pots[Chosen];
				InPot.bPlanted = false;
				R.bCapfulInCan = R.bCapfulInCan && R.Pots.size() > 1;
				InPot.Plant = PlantSim::FPlant();
				InPot.Genes = PlantSim::FPlantGenes();
				InPot.Line = PlantSim::FPlantLine();
				InPot.bJointSeen = false;
				Log(SessionSim::PotCleared(InPot.Key));
				Saved();
			}
		}
		else if (Verb == "own")
		{
			Own(Words);
		}
		else if (Verb == "stash")
		{
			Why = WhyNotStash();
			for (FTray& Tray : R.Trays)
			{
				if (Why.empty() && Tray.bStash)
				{
					Tray.bOnTable = true;
					R.Tray = R.Tray.empty() ? Tray.Key : R.Tray;
					if (const FBarkRow* Row = PickBark("Player", "Inspect_StashJar"))
					{
						SayCue(Fill(Row->Name, Row->Line, FMention()), "thought");
					}
					Saved();
				}
			}
		}
		else
		{
			return false;
		}
		return true;
	}

	void FGame::Pour(const std::vector<std::string>& Words)
	{
		if (WordAt(Words, 1) == "end")
		{
			StopPouring();
			return;
		}
		std::int64_t Ms = 0;
		const int Named = std::max(0, Numbered(Words, "Pot", R.Pots.size()));
		FRunPot& InPot = R.Pots[static_cast<std::size_t>(Named)];
		if (!InPot.bPlanted)
		{
			Refuse("NothingPlanted");
			return;
		}
		if (!ReadWhole(WordAt(Words, 1), Ms) || Ms <= 0)
		{
			Refuse("BadNumber");
			return;
		}
		Ms = std::min(Ms, static_cast<std::int64_t>(W.Tune("PourSliceMaxMs")));
		if (Named != R.PourPot)
		{
			StopPouring(); // the can moved on: what went into the other pot is one watering
		}
		R.PourPot = Named;
		const bool bWasDripping = Held(SeatSim::EThing::Can) && WaterWithPour() > 1.f;
		SeatSim::Take(R.Holds, SeatSim::EThing::Can, Seat);
		R.SincePourMs = 0;
		InPot.PouredShare += static_cast<float>(W.Tune("PourPotSharePerSecond") * static_cast<double>(Ms) / 1000.0);
		if (!bWasDripping && WaterWithPour() > 1.f)
		{
			Cue(SimpleCue("PotDrips"));
		}
	}

	void FGame::StopPouring()
	{
		if (!Held(SeatSim::EThing::Can))
		{
			return;
		}
		FRunPot& InPot = R.Pots[static_cast<std::size_t>(R.PourPot)];
		const float Capfuls = R.bCapfulInCan ? 1.f : 0.f;
		PlantSim::FeedCapfuls(InPot.Plant, *W.PlantRules, Capfuls);
		PlantSim::Water(InPot.Plant, *W.PlantRules, InPot.PouredShare);
		Log(SessionSim::Watered(InPot.Key, InPot.PouredShare, Capfuls));
		R.bCapfulInCan = false;
		DaySim::Watered(R.Today);
		SeatSim::LetGo(R.Holds, SeatSim::EThing::Can);
		InPot.PouredShare = 0.f;
		InPot.bWatered = true;
		Saved();
	}

	void FGame::MoveLamp(const std::vector<std::string>& Words)
	{
		if (WordAt(Words, 1) == "end")
		{
			LetGoOfLamp();
			return;
		}
		double Height = 0.0;
		if (!ReadDecimal(WordAt(Words, 1), Height))
		{
			Refuse("BadNumber");
			return;
		}
		const int Lamp = Numbered(Words, "Lamp", static_cast<std::size_t>(LampCount()));
		if (Lamp < 0)
		{
			Refuse("NoSuchLamp");
			return;
		}
		if (Lamp != R.HeldLamp && Mine(SeatSim::EThing::Lamp))
		{
			LetGoOfLamp();
		}
		R.HeldLamp = Lamp;
		// It stops on top of the tallest plant, never inside it. The chain's own end still wins over a plant taller than that.
		(Lamp == 0 ? R.LampCm : R.Lamp2Cm) = static_cast<float>(std::clamp(std::max(Height, static_cast<double>(PlantHeight())), W.Tune("LampMinCm"), W.Tune("LampMaxCm")));
		SeatSim::Take(R.Holds, SeatSim::EThing::Lamp, Seat);
	}

	void FGame::LetGoOfLamp()
	{
		if (!Held(SeatSim::EThing::Lamp))
		{
			return;
		}
		SeatSim::LetGo(R.Holds, SeatSim::EThing::Lamp);
		for (const FRunPot& InPot : R.Pots)
		{
			// The height in a pot's line and section is the first lamp's. Where there are two, each
			// hour's line says where both hang (HourPassed).
			Log(SessionSim::LampSet(InPot.Key, W.Lamp, R.LampCm, true));
		}
		Saved();
	}

	void FGame::Trim(const std::vector<std::string>& Words)
	{
		if (!Held(SeatSim::EThing::Trim))
		{
			Refuse("NotTrimming");
			return;
		}
		if (WordAt(Words, 1) == "cancel")
		{
			SeatSim::LetGo(R.Holds, SeatSim::EThing::Trim);
			return;
		}
		const std::int64_t Cuts = static_cast<std::int64_t>(W.Tune("TrimCuts"));
		std::int64_t Clean = 0;
		std::int64_t Of = 0;
		if (!ReadWhole(WordAt(Words, 1), Clean) || !ReadWhole(WordAt(Words, 2), Of) || Of != Cuts || Clean < 0 || Clean > Of)
		{
			Refuse("BadNumber");
			return;
		}
		if (R.SittingMs - R.TrimStartedMs < Cuts * static_cast<std::int64_t>(W.Tune("TrimMinMsPerCut")))
		{
			Refuse("TooFast");
			return;
		}
		const float CleanShare = static_cast<float>(Clean) / static_cast<float>(Of);
		const CraftSim::FCraftResult Done = CraftSim::Craft(*W.Trim, W.CraftRules, CraftSim::FCrafter(), &CleanShare, 1, 0.f);
		FTray Tray;
		// The Plumber's branch has a name of its own, so it takes no number from your harvests.
		const auto Gifts = std::count_if(R.Trays.begin(), R.Trays.end(), [](const FTray& Any) { return IsGift(Any); });
		Tray.Key = "Tray" + std::to_string(R.Trays.size() + 1 - static_cast<std::size_t>(Gifts));
		Tray.bOnTable = !CutsWet(); // wet buds go in the basket, to be hung (Drying.cpp)
		SeatSim::LetGo(R.Holds, SeatSim::EThing::Trim);
		StopPouring(); // somebody else's pour lands on the plant before it is cut
		FRunPot& InPot = R.Pots[static_cast<std::size_t>(R.TrimPot)];
		if (!PlantSim::Harvest(InPot.Plant, StrainOf(InPot), *W.PlantRules, Done.Finish, Tray.Batch))
		{
			Refuse("NothingToCut");
			return;
		}
		// A cross's bud is that cross's product; a bought strain's is its own, and the starter's the run's.
		const std::string Cross = PlantSim::ProductOf(R.Book, InPot.Line);
		Tray.Strain = !Cross.empty() ? Cross : InPot.Strain == W.Starter().StrainRow ? "" : InPot.Strain;
		Tray.HarvestGrams = DryWeight(Tray.Batch); // the harvest is what it comes to dry, which is what gets sold
		Tray.Cut = TellsBuds() ? Now() : 0;
		Log(SessionSim::Harvested(InPot.Key, Tray.Key, CleanShare, Done.Finish, PlantSim::WeightGrams(Tray.Batch)));
		R.Stickers.Harvested(Done.Finish, Tray.HarvestGrams, GivenName(Tray.Strain));
		KeepSeeds(InPot); // in the same action as the empty pot, so one save holds both
		BookFamily(Tray.Strain); // after the seeds, which may take the cross a generation on
		InPot.bPlanted = false;
		R.bCapfulInCan = R.bCapfulInCan && R.Pots.size() > 1;
		InPot.Plant = PlantSim::FPlant();
		InPot.Genes = PlantSim::FPlantGenes();
		InPot.Line = PlantSim::FPlantLine();
		InPot.bJointSeen = false;
		if (Tray.bOnTable && !(R.Pan.TrueGrams > 0.f) && !SeatSim::AnotherHasIt(R.Holds, SeatSim::EThing::Scale, Seat))
		{
			R.Tray = Tray.Key;
		}
		R.Trays.push_back(Tray);
		AddBranches(Tray);
		Saved();
	}

	// ---- The table

	bool FGame::PlayTable(const std::string& Verb, const std::vector<std::string>& Words, const std::string& Rest)
	{
		if (Verb == "tray")
		{
			const FTray* Wanted = FindTray(WordAt(Words, 1));
			if (Wanted == nullptr)
			{
				Refuse("NoSuchTray");
			}
			else if (!Wanted->bOnTable)
			{
				Refuse(IsHanging(*Wanted) ? "StillHanging" : "TrayInCloset");
			}
			else if (Wanted->Key != R.Tray)
			{
				if (CraftSim::ScaleReading(R.Pan.TrueGrams, W.ScaleStepGrams) > 0.f)
				{
					Refuse("PanNotEmpty");
					return true;
				}
				const FTray* Old = FindTray(R.Tray);
				if (R.Pan.TrueGrams > 0.f && Old != nullptr)
				{
					// Dust the display doesn't show goes back where it came from.
					const float Dust = CraftSim::TakeFromPan(R.Pan, Old->Batch, W.CraftRules, CraftSim::EGrab::Handful, R.Hands);
					Log(SessionSim::Grabbed(ScaleKey, R.Tray, CraftSim::EGrab::Handful, false, Dust));
				}
				R.Tray = Wanted->Key;
				Saved();
			}
		}
		else if (Verb == "size")
		{
			const std::vector<EconomySim::FPackageSize>& Sizes = Setup().PackageSizes;
			const auto Found = std::find_if(Sizes.begin(), Sizes.end(), [&Words](const EconomySim::FPackageSize& Size) { return Size.Name == WordAt(Words, 1); });
			if (Found == Sizes.end())
			{
				Refuse("NoSuchSize");
				return true;
			}
			R.Size = static_cast<int>(Found - Sizes.begin());
		}
		else if (Verb == "add" || Verb == "take")
		{
			const bool bAdd = Verb == "add";
			CraftSim::EGrab Grab = CraftSim::EGrab::Pinch;
			if (!SessionSim::FindGrab(WordAt(Words, 1), Grab))
			{
				Refuse("NoSuchGrab");
				return true;
			}
			Why = bAdd ? WhyNotAdd() : R.Pan.TrueGrams > 0.f ? "" : "PanEmpty";
			const FTray* Tray = TrayInUse();
			if (!Why.empty() || Tray == nullptr)
			{
				return true;
			}
			const float Target = Setup().PackageSizes[static_cast<std::size_t>(R.Size)].Grams;
			const auto AtTarget = [this, Target]()
			{
				return std::fabs(CraftSim::ScaleReading(R.Pan.TrueGrams, W.ScaleStepGrams) - Target) < 0.5f * W.ScaleStepGrams;
			};
			const bool bWasAtTarget = AtTarget();
			const float Moved = bAdd ? CraftSim::AddToPan(R.Pan, Tray->Batch, W.CraftRules, Grab, R.Hands)
				: CraftSim::TakeFromPan(R.Pan, Tray->Batch, W.CraftRules, Grab, R.Hands);
			Log(SessionSim::Grabbed(ScaleKey, Tray->Key, Grab, bAdd, Moved));
			if (AtTarget() && !bWasAtTarget)
			{
				Cue(SimpleCue("ScaleBeep"));
			}
			Saved();
		}
		else if (Verb == "seal")
		{
			Why = WhyNotSeal();
			if (!Why.empty())
			{
				return true;
			}
			if (DaySim::WaitsForName(GivenName(TrayInUse()->Strain), PlantSim::FindCross(R.Book, TrayInUse()->Strain) != nullptr && !TrayInUse()->bStash))
			{
				R.bNaming = true; // it goes on every bag of the cross, so the first one waits for it
				R.bNameRefused = false;
				return true;
			}
			Seal();
		}
		else if (Verb == "name")
		{
			Name(Rest);
		}
		else if (Verb == "suggest")
		{
			if (!R.bNaming)
			{
				Refuse("NotNaming");
				return true;
			}
			std::vector<std::string> Free; // none that another cross of theirs has taken
			std::copy_if(W.NameSuggestions.begin(), W.NameSuggestions.end(), std::back_inserter(Free),
				[this](const std::string& Each) { return !NameIsTaken(Each); });
			if (!Free.empty())
			{
				const std::size_t Count = Free.size();
				const std::size_t Pick = std::min(Count - 1, static_cast<std::size_t>(CraftSim::NextUnit(R.Story) * static_cast<float>(Count)));
				Cue(FJson().Object().Str("cue", "NameSuggested").Str("text", Free[Pick]).Close().Text());
			}
		}
		else if (Verb == "count")
		{
			Cue(FJson().Object().Str("cue", "JarCount").Int("cents", R.Economy.Cash).Close().Text());
		}
		else
		{
			return false;
		}
		return true;
	}

	void FGame::Seal()
	{
		FTray* Tray = FindTray(R.Tray);
		FShelfBag Sealed;
		if (Tray == nullptr
			|| !CraftSim::SealBag(R.Pan, Tray->Batch, *W.PlantRules, W.Bag->Steps[0], Setup().PackageSizes[static_cast<std::size_t>(R.Size)].Grams,
				W.ScaleStepGrams, W.BaggieSmellCut, Sealed.Bag))
		{
			Refuse("PanEmpty");
			return;
		}
		Sealed.Number = ++R.BagsNumbered;
		Sealed.bStash = Tray->bStash;
		Sealed.From = Tray->Key;
		Sealed.Strain = Tray->Strain;
		R.Baggies -= 1;
		SeatSim::LetGo(R.Holds, SeatSim::EThing::Scale);
		Log(SessionSim::BagSealed(ScaleKey, Tray->Key, Sealed.Number, Sealed.Bag));
		R.Bags.push_back(Sealed);
		if (!Sealed.bStash && !IsGift(*Tray))
		{
			OwnBagSealed(Sealed.Number);
		}
		Cue(FJson().Object().Str("cue", "BagSealed").Int("number", Sealed.Number).Close().Text());
		ClampPour(*Tray);
		Saved();
	}

	// Whether a strain in the shop or another cross already goes by this name. Two products of one
	// name couldn't be told apart on the table.
	bool FGame::NameIsTaken(const std::string& Name) const
	{
		const std::string Wanted = Lower(PlainApostrophes(Name));
		const auto Same = [&Wanted](const std::string& Other) { return Lower(PlainApostrophes(Other)) == Wanted; };
		return Same(R.ProductName) || std::any_of(R.CrossNames.begin(), R.CrossNames.end(), [&Same](const auto& Cross) { return Same(Cross.second); })
			|| std::any_of(W.SeedKinds.begin(), W.SeedKinds.end(), [&Same](const FSeedKind& Kind) { return Same(Kind.DisplayName); });
	}

	void FGame::Name(const std::string& Text)
	{
		// The label's own check (Naming/ProductName.h): letters, numbers, spaces and - ', no longer than
		// the rules allow, and nothing on DT_RefusedNames. Somebody else's screen may show it.
		const NameSim::FChecked Checked = NameSim::Check(TidyName(Text), W.RefusedNames, static_cast<int>(W.Tune("NameMaxLength")));
		const FTray* Tray = FindTray(R.Tray);
		R.bNameRefused = false;
		if (!R.bNaming || Tray == nullptr || PlantSim::FindCross(R.Book, Tray->Strain) == nullptr)
		{
			Refuse("NotNaming");
		}
		else if (Checked.Verdict == NameSim::EVerdict::Empty)
		{
			Refuse("NameEmpty");
		}
		else if (Checked.Verdict == NameSim::EVerdict::TooLong)
		{
			Refuse("NameTooLong");
		}
		else if (Checked.Verdict == NameSim::EVerdict::BadCharacter)
		{
			Refuse("NameCharacters");
		}
		else if (Checked.Verdict == NameSim::EVerdict::Refused || Lower(Checked.Name) == Lower(W.StashName))
		{
			R.bNameRefused = true;
			Refuse("NameRefused");
		}
		else if (NameIsTaken(Checked.Name))
		{
			Refuse("NameTaken");
		}
		else
		{
			R.CrossNames[Tray->Strain] = Checked.Name; // never written to the session log: it is what somebody typed
			R.bNaming = false;
			// The book's best harvest of it: it may have been cut more than once before its first bag.
			float Best = 0.f;
			for (const FTray& Each : R.Trays)
			{
				Best = Each.Strain == Tray->Strain ? std::max(Best, Each.HarvestGrams) : Best;
			}
			R.Stickers.Named(Checked.Name, Best);
			BookFamily(Tray->Strain);
			Seal();
		}
	}

	// ---- The phone

	bool FGame::PlayPhone(const std::string& Verb, const std::vector<std::string>& Words)
	{
		if (Verb == "phone")
		{
			DaySim::PickedUp(R.Phone);
		}
		else if (Verb == "read")
		{
			const std::string Contact = WordAt(Words, 1);
			bool bFound = false;
			bool bAboutBag = false;
			for (FMessage& Text : R.Texts)
			{
				if (Text.Contact == Contact)
				{
					bFound = true;
					bAboutBag = bAboutBag || (!Text.bRead && !Text.About.empty());
					Text.bRead = true;
				}
			}
			if (!bFound)
			{
				Refuse("NoSuchThread");
				return true;
			}
			if (bAboutBag)
			{
				BagTextRead();
			}
			DaySim::ThreadRead(R.Phone, Unread());
			Saved();
		}
		else if (Verb == "reply") // your answer to a push by text: "reply <order> hold|middle|theirs"
		{
			const std::string How = WordAt(Words, 2);
			std::int64_t Id = 0;
			const EconomySim::FOrder* Order = ReadWhole(WordAt(Words, 1), Id) && Id > 0 && Id < 1000000000 ? EconomySim::FindOrder(R.Economy, static_cast<int>(Id)) : nullptr;
			if (Order == nullptr || Order->Status != EconomySim::EOrderStatus::PushedByText || (How != "hold" && How != "middle" && How != "theirs"))
			{
				Refuse("NoSuchOrder");
				return true;
			}
			AnswerText(Order->Id, How == "hold" ? EconomySim::EHaggleAnswer::Hold
				: How == "middle" ? EconomySim::EHaggleAnswer::MeetInMiddle : EconomySim::EHaggleAnswer::LetThemHaveIt);
		}
		else if (Verb == "accept" || Verb == "decline")
		{
			const bool bAccept = Verb == "accept";
			std::int64_t Id = 0;
			const EconomySim::FOrder* Order = ReadWhole(WordAt(Words, 1), Id) && Id > 0 && Id < 1000000000 ? EconomySim::FindOrder(R.Economy, static_cast<int>(Id)) : nullptr;
			if (Order == nullptr || Order->Status != EconomySim::EOrderStatus::Texted)
			{
				Refuse("NoSuchOrder");
				return true;
			}
			Why = bAccept ? WhyNotAccept() : "";
			if (!Why.empty())
			{
				return true;
			}
			Log(SessionSim::OrderAnswered(static_cast<int>(Id), bAccept));
			EconomySim::FEvents Events;
			EconomySim::AnswerOrder(R.Economy, Setup(), static_cast<int>(Id), bAccept, Events);
			// A yes fixes the price, and can move the knock (the early first customer). The phone says both.
			FOrderCard* Card = FindCard(static_cast<int>(Id));
			const EconomySim::FOrder* Answered = EconomySim::FindOrder(R.Economy, static_cast<int>(Id)); // gone if declined
			if (Card != nullptr && Answered != nullptr)
			{
				Card->VisitMinute = Answered->VisitMinute;
				Card->Price = Answered->AskPrice;
			}
			Handle(Events);
			Saved();
		}
		else if (Verb == "less")
		{
			// Offering less: a smaller bag than they asked for, by text (Economy/OfferLess.h).
			std::int64_t Id = 0;
			const EconomySim::FOrder* Order = ReadWhole(WordAt(Words, 1), Id) && Id > 0 && Id < 1000000000 ? EconomySim::FindOrder(R.Economy, static_cast<int>(Id)) : nullptr;
			const std::string Size = WordAt(Words, 2);
			const std::vector<int> Sizes = Order == nullptr ? std::vector<int>() : LessSizes(*Order);
			const auto Package = std::find_if(Sizes.begin(), Sizes.end(), [this, &Size](int Index) { return Setup().PackageSizes[static_cast<std::size_t>(Index)].Name == Size; });
			if (Package == Sizes.end())
			{
				Refuse("NoSuchOrder"); // answered already, or the bud for that bag has gone
				return true;
			}
			const int Reply = W.ReplyMinutes(Setup().Customers[static_cast<std::size_t>(Order->Customer)].Name);
			Log(SessionSim::LessOffered(static_cast<int>(Id), Size, Reply));
			EconomySim::FEvents Events;
			EconomySim::OfferLess(R.Economy, Setup(), static_cast<int>(Id), *Package, Setup().PackageSizes[static_cast<std::size_t>(*Package)].Grams, Reply, Events);
			Handle(Events);
			Saved();
		}
		else if (Verb == "price")
		{
			std::int64_t Cents = 0;
			if (!ReadWhole(WordAt(Words, 1), Cents) || Cents < 0)
			{
				Refuse("BadNumber");
				return true;
			}
			const std::int64_t Step = std::max<std::int64_t>(1, static_cast<std::int64_t>(W.Tune("PriceStepCents")));
			const FCents Set = EconomySim::SetPricePerGram(R.Economy, Setup(), (Cents + Step / 2) / Step * Step);
			PriceBy = Seat;
			Log(SessionSim::PriceSet(Set));
			Saved();
		}
		else
		{
			return false;
		}
		return true;
	}

	// ---- The door

	bool FGame::PlayDoor(const std::string& Verb, const std::vector<std::string>& Words)
	{
		std::int64_t Number = 0;
		if (Verb == "door" && WordAt(Words, 1) == "open")
		{
			OpenDoor();
		}
		else if (Verb == "door" && WordAt(Words, 1) == "close")
		{
			CloseDoor();
		}
		else if (Verb == "offer")
		{
			Offer(ReadWhole(WordAt(Words, 1), Number) ? Number : 0, WordAt(Words, 2) == "weighed" && Setup().Rules.bDiscountTries);
		}
		else if (Verb == "hold" || Verb == "middle" || (Verb == "theirs" && Setup().Rules.bDiscountTries))
		{
			Answer(Verb == "hold" ? EconomySim::EHaggleAnswer::Hold : Verb == "middle" ? EconomySim::EHaggleAnswer::MeetInMiddle : EconomySim::EHaggleAnswer::LetThemHaveIt);
		}
		else
		{
			return false;
		}
		return true;
	}

	void FGame::OpenDoor()
	{
		if (!R.bDoorOpen)
		{
			R.bDoorOpen = true;
			Cue(SimpleCue("Chain"));
			UpdateDoor();
			GreetVal();
			SettleVal();
		}
	}

	void FGame::CloseDoor()
	{
		if (!R.bDoorOpen)
		{
			return;
		}
		R.bDoorOpen = false;
		SeatSim::LetGo(R.Holds, SeatSim::EThing::Door);
		if (R.Caller != 0)
		{
			const int OrderId = R.Caller;
			Log(SessionSim::SentAway(OrderId));
			if (FOrderCard* Card = FindCard(OrderId))
			{
				Card->Ended = "SentAway";
			}
			EconomySim::FEvents Events;
			EconomySim::SendAway(R.Economy, Setup(), OrderId, Events);
			R.OfferedBag = 0;
			Handle(Events);
			Saved();
		}
	}

	void FGame::Offer(std::int64_t Number, bool bWeighed)
	{
		const EconomySim::FOrder* Order = EconomySim::FindOrder(R.Economy, R.Caller);
		const FShelfBag* Bag = Number > 0 && Number <= R.BagsNumbered ? FindBag(static_cast<int>(Number)) : nullptr;
		if (!R.bDoorOpen)
		{
			Refuse("DoorShut");
			return;
		}
		if (Order == nullptr)
		{
			Refuse("NobodyThere");
			return;
		}
		if (Order->Status == EconomySim::EOrderStatus::Haggling)
		{
			Refuse("AnswerFirst");
			return;
		}
		if (Bag == nullptr)
		{
			Refuse("NoSuchBag");
			return;
		}
		Log(SessionSim::BagOffered(R.Caller, Bag->Number, bWeighed));
		const int Held = R.OfferedBag;
		R.OfferedBag = Bag->Number;
		EconomySim::FEvents Events;
		// Only a price nobody pushed on can be one they'd have paid more than. Nor from somebody who has
		// just said their money is spoken for, or who is paying later.
		WouldPay = !bWeighed && !Order->bOnCredit && !Order->Haggle.bTurnedDownExtra && Order->Haggle.Text == HaggleSim::ETextPush::None
			? EconomySim::PaysWithoutAWord(R.Economy, Setup(), R.Caller, EconomySim::BagForSale(Bag->Bag)) : 0;
		const EconomySim::EOfferResult Result = EconomySim::OfferBag(R.Economy, Setup(), R.Caller, EconomySim::BagForSale(Bag->Bag), Events,
			EconomySim::FCharm(), bWeighed ? EconomySim::EBagPrice::ByWeight : EconomySim::EBagPrice::Agreed);
		if (Result == EconomySim::EOfferResult::BagTooLight)
		{
			Refuse("BagTooLight");
		}
		else if (Result == EconomySim::EOfferResult::BagMoldy)
		{
			Refuse("BagMoldy"); // the bag stays theirs to keep
		}
		else if (Result == EconomySim::EOfferResult::AnswerFirst)
		{
			R.OfferedBag = Held; // the other customer still holds theirs
			WouldPay = 0;
			Refuse("AnswerFirst");
			return;
		}
		Handle(Events);
		WouldPay = 0; // only a sale made as the bag was held out, never one argued over after
		SettleBag(Result);
	}

	void FGame::Answer(EconomySim::EHaggleAnswer How)
	{
		const EconomySim::FOrder* Order = EconomySim::FindOrder(R.Economy, R.Caller);
		if (!R.bDoorOpen || Order == nullptr || Order->Status != EconomySim::EOrderStatus::Haggling)
		{
			Refuse("NotHaggling");
			return;
		}
		Log(SessionSim::HaggleAnswered(R.Caller, How));
		HaggledFrom = EconomySim::PriceAsked(Setup(), *Order); // the phone's price may have changed since they named theirs
		EconomySim::FEvents Events;
		const EconomySim::EOfferResult Result = EconomySim::AnswerHaggle(R.Economy, Setup(), R.Caller, How, Events);
		Handle(Events);
		HaggledFrom = 0;
		SettleBag(Result);
	}

	void FGame::AnswerText(int OrderId, EconomySim::EHaggleAnswer How)
	{
		Log(SessionSim::HaggleAnswered(OrderId, How));
		EconomySim::FEvents Events;
		EconomySim::AnswerHaggle(R.Economy, Setup(), OrderId, How, Events);
		Handle(Events);
		Saved();
	}

	void FGame::SettleBag(EconomySim::EOfferResult Result)
	{
		if (Result == EconomySim::EOfferResult::Sold)
		{
			const int Number = R.OfferedBag;
			R.Bags.erase(std::remove_if(R.Bags.begin(), R.Bags.end(), [Number](const FShelfBag& Bag) { return Bag.Number == Number; }), R.Bags.end());
		}
		if (Result != EconomySim::EOfferResult::Haggling)
		{
			R.OfferedBag = 0;
		}
		Saved();
	}

	// ---- The clock

	void FGame::Tick(std::int64_t Ms)
	{
		Ms = std::min(Ms, static_cast<std::int64_t>(W.Tune("TickMaxMs")));
		R.SittingMs += Ms;
		if (R.Phase != EPhase::Awake)
		{
			return;
		}
		SeatSim::Pass(Roster, Ms);
		if (SeatSim::Players(Roster) > 1) // alone, nobody is waiting for what you hold
		{
			for (int Who = 1; Who <= SeatSim::MaxSeats; ++Who)
			{
				if (SeatSim::Idle(Roster, Who, CountsAsleepMs()))
				{
					LetGoOfSeat(Who);
				}
			}
		}
		if (bShared)
		{
			SleepIfAllAre(); // the others may only have been waiting for one who left or walked off
			if (R.Phase != EPhase::Awake)
			{
				return;
			}
		}
		if (Held(SeatSim::EThing::Can))
		{
			R.SincePourMs += Ms;
			if (R.SincePourMs > static_cast<std::int64_t>(W.Tune("PourForgetMs")))
			{
				StopPouring();
			}
		}
		R.CarryMs += Ms;
		while (R.CarryMs >= W.MsPerGameMinute && R.Phase == EPhase::Awake)
		{
			R.CarryMs -= W.MsPerGameMinute;
			StepMinute();
		}
		if (R.Phase == EPhase::Awake)
		{
			Nudge(Ms);
			ThinkAloud(Ms);
		}
	}

	void FGame::StepMinute()
	{
		Advance(Now() + 1);
		if (R.Economy.bEvicted)
		{
			EndRun();
			return;
		}
		if (Now() % EconomySim::MinutesPerHour == 0)
		{
			HourPassed();
		}
		UpdateDoor();
		if (DaySim::BuzzesAgain(R.Phone, PhoneRules(), Now()))
		{
			Buzz(true);
		}
		if (DaySim::PassesOut(Now(), R.Today.WokeDay, Hours()))
		{
			Sleep(true);
		}
	}

	// Runs the selling side to this minute, and lets the texts that were on their way arrive.
	void FGame::Advance(FMinute Minute)
	{
		const FMinute Was = Now();
		EconomySim::FEvents Events;
		EconomySim::AdvanceTo(R.Economy, Setup(), Minute, Events);
		Handle(Events);
		AdvanceVal();
		// A push nobody answered counts as holding, so it can end in a sale: that bag leaves the table too.
		if (R.OfferedBag != 0 && std::none_of(R.Economy.Orders.begin(), R.Economy.Orders.end(),
			[](const EconomySim::FOrder& Order) { return Order.Status == EconomySim::EOrderStatus::Haggling; }))
		{
			const bool bSold = std::any_of(Events.begin(), Events.end(),
				[](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::SaleCompleted; });
			SettleBag(bSold ? EconomySim::EOfferResult::Sold : EconomySim::EOfferResult::WalkedAway);
		}
		if (Was < BranchMinute() && Now() >= BranchMinute())
		{
			GiveBranch(); // passing that minute is what gives it, once
		}
		for (std::size_t Index = 0; Index < R.OnTheWay.size();)
		{
			if (R.OnTheWay[Index].Minute > Now())
			{
				++Index;
				continue;
			}
			const FMessage Arrived = R.OnTheWay[Index];
			R.OnTheWay.erase(R.OnTheWay.begin() + static_cast<std::ptrdiff_t>(Index));
			Deliver(Arrived, false);
		}
	}

	// Every plant lives an hour under the lamp as it hangs now.
	void FGame::HourPassed()
	{
		LetGo();
		// The dial, the door and the switch decide the light of the hour that just ended. One closet, so once for all pots.
		const DaySim::FClosetHour Hour = DaySim::TakeHour(R.Closet, Now(), W.Window);
		PlantSim::FSurroundings Around;
		Around.bRoomLight = Hour.bRoomLight;
		for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
		{
			FRunPot& InPot = R.Pots[Index];
			if (!InPot.bPlanted)
			{
				continue;
			}
			const PlantSim::FLight Light = LightOn(Index, Hour.bLampOn);
			const std::uint32_t Happened = InPot.Genes.bHasGenome
				? PlantSim::AdvancePlantHour(InPot.Plant, InPot.Genes, *W.GeneticsRules, *W.PlantRules, Light, Around)
				: PlantSim::AdvanceGameHour(InPot.Plant, *SeedKind(InPot.Strain).Strain, *W.PlantRules, Light, Around);
			SessionSim::FLine Grew = SessionSim::PlantHours(InPot.Key, 1, Hour.bLampOn, Hour.bRoomLight && (InPot.Genes.bHasGenome || !Hour.bLampOn));
			if (LampCount() > 1 || PotSide(Index) != 0.f)
			{
				SessionSim::PlacedHours(Grew, PotSide(Index), W.LampSpreadPercent, LampSide(0), R.LampCm);
				if (LampCount() > 1)
				{
					SessionSim::SecondLamp(Grew, LampSide(1), R.Lamp2Cm);
				}
			}
			Log(std::move(Grew), Now(), 0);
			if ((Happened & PlantSim::Event::StageChanged) != 0)
			{
				Log(SessionSim::StageChanged(InPot.Key, InPot.Plant.Stage), Now(), 0);
				if (!R.bAsleep && InPot.Plant.Stage == PlantSim::EStage::Seedling)
				{
					Cue(SimpleCue("Sprout"));
				}
				if (!R.bAsleep)
				{
					FJson Stage;
					Stage.Object().Str("cue", "Stage").Str("stage", StageRow(InPot.Plant.Stage));
					if (R.Pots.size() > 1)
					{
						Stage.Str("pot", InPot.Key);
					}
					Cue(Stage.Close().Text());
				}
			}
			if (!R.bAsleep && (Happened & PlantSim::Event::NightBroken) != 0)
			{
				Cue(SimpleCue("NightBroken"));
			}
			if (!R.bAsleep && (Happened & PlantSim::Event::GrewMaleFlowers) != 0)
			{
				Cue(SimpleCue("MaleFlowers"));
			}
			DaySim::PlantHourPassed(R.Today, Happened);
			if ((Happened & PlantSim::Event::BecameThirsty) != 0)
			{
				R.Stickers.Thirsty();
			}
			if (static_cast<int>(Index) == R.TrimPot && !PlantSim::CanHarvest(InPot.Plant))
			{
				SeatSim::LetGo(R.Holds, SeatSim::EThing::Trim);
			}
		}
		PollenHour(); // after every plant has had its hour
		for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
		{
			MaleAfterHour(Index);
		}
		DryHour();
		Saved();
	}

	void FGame::Sleep(bool bPassedOut)
	{
		LetGo();
		R.bNaming = false;
		CloseDoor();
		R.Holds = SeatSim::FHolds();
		Log(SessionSim::SleepStarted(), Now(), bPassedOut ? 0 : 1);
		R.bAsleep = true;
		R.Summary = FSummary();
		WritePlantLine();
		WriteHarvestLines();

		// Lying down puts the room's light out. In the morning the switch is back where it was.
		const bool bSwitchWasOn = R.Closet.bSwitchOn;
		DaySim::SetRoomSwitch(R.Closet, false, Now(), W.Window);
		DaySim::SleepUntil(Now(), DaySim::NextMorning(Now(), Hours()),
			[this](FMinute Minute)
			{
				Advance(Minute);
				return !R.Economy.bEvicted;
			},
			[this] { HourPassed(); });
		DaySim::SetRoomSwitch(R.Closet, bSwitchWasOn, Now(), W.Window);
		UpdateDoor();
		if (R.Economy.bEvicted)
		{
			EndRun();
			return;
		}
		if (R.Today.bPlantDied)
		{
			// It died in the night. The line from bedtime may promise a harvest, and the summary is read in the morning.
			WritePlantLine();
		}
		WriteMoneyLine(bPassedOut);
		if (const FBarkRow* Row = R.SeededNews.empty() ? nullptr : PickBark(DaySim::SummarySpeaker, SeededSituation))
		{
			R.Summary.Pollen = Fill(Row->Name, Row->Line, FMention());
		}
		if (!R.Summary.Plant.Row.empty())
		{
			// The summary's plant line is what sends the player to the pot in the morning.
			std::string Name = R.Summary.Plant.Row;
			const std::size_t At = Name.find("Summary_");
			Log(SessionSim::Nudged(At == std::string::npos ? Name : Name.substr(At)), Now(), 0);
		}
		FToday Tomorrow; // no nudge has played yet
		static_cast<DaySim::FDay&>(Tomorrow) = DaySim::NextDay(R.Today, EconomySim::DayOf(Now()), RootsSoaked());
		R.Today = Tomorrow;
		R.Phase = EPhase::Summary;
		R.Stickers.EndOfDay(W.Jobs);
		Saved();
		Cue(SimpleCue("Saved"));
	}

	void FGame::Wake()
	{
		Log(SessionSim::Woke());
		R.bAsleep = false;
		R.Phase = EPhase::Awake;
		R.SeededNews.clear(); // the card has been read
		SeatSim::GetEveryoneUp(Roster);
		for (FTray& Tray : R.Trays)
		{
			Tray.bToldLast = Tray.bToldLast || Tray.bTelling;
			Tray.bTelling = false;
		}
		R.CarryMs = 0;
		R.TeachingStep = -1;
		R.StepMs = 0;
		R.QuietMs = 0;
		R.bQuietNudged = false;
		R.StillMs = 0;
		if (DaySim::WokeUp(R.Phone, PhoneRules(), Now()))
		{
			Buzz(false);
		}
		UpdateDoor();
		Saved();
	}

	void FGame::EndRun()
	{
		R.Phase = EPhase::Evicted;
		R.bAsleep = false;
		R.Holds = SeatSim::FHolds();
		R.bNaming = false;
		R.bDoorOpen = false;
		R.Phone.bLit = false;
		for (FOrderCard& Card : R.Cards)
		{
			Card.Ended = Card.Ended.empty() ? "Missed" : Card.Ended;
		}
		UpdateDoor();
		R.Stickers.EndOfDay(W.Jobs); // losing the flat earns nothing, but what was done that day still counts
		Saved();
		Cue(SimpleCue("Saved"));
	}

	// ---- What the models say happened

	void FGame::Handle(const EconomySim::FEvents& Events)
	{
		for (const EconomySim::FEvent& Event : Events)
		{
			HandleOne(Event);
		}
		UpdateDoor();
	}

	void FGame::HandleOne(const EconomySim::FEvent& Event)
	{
		using EconomySim::EEventType;
		Log(SessionSim::Happened(Event, Setup()), Event.Minute, 0);
		DaySim::Heard(R.Today, Event); // a light bag or the rent, for the summary
		// Exact for the size that was ordered, whatever size the bag was sealed as.
		const bool bExact = Event.Package >= 0 && Event.Package < static_cast<int>(Setup().PackageSizes.size())
			&& CraftSim::VerdictFor(Event.Grams, Setup().PackageSizes[static_cast<std::size_t>(Event.Package)].Grams, W.Bag->Steps[0].PerfectBand)
				== CraftSim::EBagVerdict::Exact;
		R.Stickers.Heard(Event, bExact,
			Event.Bill >= 0 && Event.Bill < static_cast<int>(Setup().Bills.size()) && Setup().Bills[static_cast<std::size_t>(Event.Bill)].Name == "Rent",
			R.Economy.Cash, static_cast<int>(W.Tune("WeekNobodyLostMinBags")));

		const std::string Speaker = Event.Customer >= 0 && Event.Customer < static_cast<int>(Setup().Customers.size())
			? Setup().Customers[static_cast<std::size_t>(Event.Customer)].Name
			: LandlordRow;
		FMention Mention;
		Mention.Package = Event.Package;
		Mention.Visit = Event.VisitMinute;
		Mention.Grams = Event.Grams;
		Mention.Product = ProductOnSale();
		if (const FShelfBag* Bag = FindBag(R.OfferedBag))
		{
			Mention.Product = Product(*Bag);
		}
		if (Event.Type == EEventType::OrderTexted)
		{
			FOrderCard Card;
			Card.Id = Event.OrderId;
			Card.Customer = Event.Customer;
			Card.Package = Event.Package;
			Card.VisitMinute = Event.VisitMinute;
			R.Cards.push_back(Card);
		}
		FOrderCard Unknown; // an order this phone never saw
		FOrderCard* Known = FindCard(Event.OrderId);
		FOrderCard& Card = Known != nullptr ? *Known : Unknown;
		const auto End = [&Card](const char* How, FCents Price)
		{
			Card.Ended = Card.Ended.empty() ? How : Card.Ended;
			Card.Price = Price;
		};
		const auto Left = [this, &Speaker, &Card]()
		{
			Cue(FJson().Object().Str("cue", "CallerLeft").Str("customer", Speaker).Str("how", Card.Ended).Close().Text());
		};
		const std::string Situation = SituationOf(Event.Line);

		switch (Event.Type)
		{
		case EEventType::OrderTexted:
		{
			// The first order for a bigger bag has words of its own (Economy/BiggerBags.h).
			const bool bStepUp = Event.MemoryLine.rfind("OrderStepUp_", 0) == 0 && std::any_of(W.Barks.begin(), W.Barks.end(),
				[&](const FBarkRow& Row) { return Row.Speaker == Speaker && Row.Situation == Event.MemoryLine; });
			Say(Speaker, bStepUp ? Event.MemoryLine : Situation, Mention, Event.OrderId);
			break;
		}
		case EEventType::OrderDeclined:
			End("Declined", PriceOf(Event.Customer, Event.Package));
			if (const FBarkRow* Row = PickBark(Speaker, Situation))
			{
				Deliver({ Speaker, Now(), Fill(Row->Name, Row->Line, Mention), 0, false, "" }, true); // the player is looking at this thread
			}
			break;
		case EEventType::OrderExpired:
			End("Missed", PriceOf(Event.Customer, Event.Package));
			break;
		case EEventType::OfferedLess:
			if (const FBarkRow* Row = PickBark("Player", "OfferLess")) // your own text, in their thread
			{
				Deliver({ Speaker, Now(), Fill(Row->Name, Row->Line, Mention), 0, false, "" }, true);
			}
			break;
		case EEventType::OfferAnswered:
			if (Event.Line == EconomySim::ELine::OfferTakes) // the order goes on, with the smaller bag
			{
				Card.Package = Event.Package;
				Card.Price = Event.Amount;
				if (const EconomySim::FOrder* Order = EconomySim::FindOrder(R.Economy, Event.OrderId))
				{
					Card.VisitMinute = Order->VisitMinute;
				}
			}
			else
			{
				End("TheyWait", PriceOf(Event.Customer, Event.AskedPackage));
			}
			Say(Speaker, Situation, Mention);
			break;
		case EEventType::VisitorArrived:
			Card.bFirstVisit = Event.bFirstVisit;
			if (const EconomySim::FOrder* Order = EconomySim::FindOrder(R.Economy, Event.OrderId))
			{
				Card.Price = Order->AskPrice; // the same as at the yes, except in a save from before the yes fixed it
			}
			break;
		case EEventType::VisitorLeft:
			End("GaveUp", AskOf(Card));
			if (Situation.empty())
			{
				Left();
			}
			else
			{
				Say(Speaker, Situation, Mention); // nobody opened, so they text
			}
			break;
		case EEventType::HaggleStarted:
			if (const EconomySim::FOrder* Order = EconomySim::FindOrder(R.Economy, Event.OrderId))
			{
				Mention.Offer = Order->OfferPrice;
				Mention.Middle = Order->MiddlePrice;
				Mention.Price = Order->AskPrice;
			}
			if (Event.bByText)
			{
				Say(Speaker, Event.MemoryLine, Mention, Event.OrderId); // on the phone, right after your yes
				break;
			}
			RemarkAtDoor(Speaker, Mention);
			Say(Speaker, Event.MemoryLine == "AskedTooMuch" ? Event.MemoryLine
				: EconomySim::IsFinalOffer(R.Economy, Setup(), Event.OrderId) ? "BudWorthLess"
				: Event.MemoryLine.rfind("Push_", 0) == 0 ? Event.MemoryLine : Situation, Mention); // a push with a reason has lines of its own
			break;
		case EEventType::PushSettled:
			Card.Price = Event.Amount;
			Mention.Price = Event.Amount;
			Mention.Middle = Event.Amount;
			if (Event.Line != EconomySim::ELine::GotDiscount) // they got what they asked for, and leave it at that
			{
				Say(Speaker, Event.Line == EconomySim::ELine::MetInMiddle ? "PushMetInMiddle" : "PushHeldPays", Mention, Event.OrderId);
			}
			break;
		case EEventType::ExtraTurnedDown:
			Say(Speaker, Situation, Mention);
			break;
		case EEventType::SaleCompleted:
		{
			const FCents Asked = HaggledFrom > 0 ? HaggledFrom : Card.Price > 0 ? Card.Price : PriceOf(Event.Customer, Event.Package); // before the card ends with what they paid
			End("Sold", Event.Amount);
			Mention.Middle = Event.Amount;
			Mention.Price = Event.Amount;
			Cue(FJson().Object().Str("cue", "Cash").Int("cents", Event.Amount).Close().Text());
			PricedCue(Speaker, "Sold", Event.Package, Asked, Event.Amount);
			// Two lines at most: after a word about the bud, what they tell about themselves takes the place of the thanks.
			const bool bFair = !Card.bFirstVisit && Event.BagLine != EconomySim::ELine::LightBag;
			// One who'd have paid more says that instead of how it looks.
			const bool bRemarked = (Event.BagLine == EconomySim::ELine::None && RemarkUnderpriced(Speaker, Mention, Event.Amount))
				|| RemarkAtDoor(Speaker, Mention);
			if (!(bRemarked && bFair && Situation == "Thanks" && OpenUp(Speaker, Mention)))
			{
				Say(Speaker, Situation, Mention);
			}
			// Whoever paid for what a thin bag weighs has had their say about it at the door.
			const bool bPaidByWeight = Event.Offer == HaggleSim::EOpenOffer::ThinBag && Event.Line != EconomySim::ELine::HeldPays;
			if (Event.BagLine != EconomySim::ELine::None && !bPaidByWeight)
			{
				// Found on their own scale at home, it's a text, from whoever has one for that.
				const bool bHomeLine = Event.bFoundAtHome && std::any_of(W.Barks.begin(), W.Barks.end(),
					[&Speaker](const FBarkRow& Row) { return Row.Speaker == Speaker && Row.Situation == "LightBagHome"; });
				Say(Speaker, bHomeLine ? "LightBagHome" : SituationOf(Event.BagLine), Mention);
			}
			RemarkLater(Speaker, Mention, Event.BagLine == EconomySim::ELine::LightBag);
			BudSold(Event.Grams, Event.Amount);
			if (bFair && !bRemarked)
			{
				OpenUp(Speaker, Mention);
			}
			Left();
			break;
		}
		case EEventType::WalkedAway:
			End("WalkedAway", Event.Amount);
			Mention.Price = Event.Amount;
			if (Event.bByText) // nobody is at the door: they call it off on the phone
			{
				Say(Speaker, "PushHeldLeaves", Mention, Event.OrderId);
				break;
			}
			PricedCue(Speaker, "WalkedAway", Event.Package, Event.Amount, 0);
			RemarkAtDoor(Speaker, Mention);
			Say(Speaker, Situation, Mention);
			Left();
			break;
		case EEventType::RentReminder:
			Say(Speaker, Situation, Mention);
			break;
		case EEventType::BillPaid:
			Say(Speaker, Situation, Mention);
			break;
		default:
			break; // the day's end shows in the summary; the rest belong to later versions
		}
	}

	// Who is at the door, and what they do about it.
	void FGame::UpdateDoor()
	{
		const std::vector<HallwaySim::FCaller> Callers = HallwaySim::CallersFromOrders(W.Hall.Setup, R.Economy, Setup(), 0);
		const int First = HallwaySim::AtTheDoor(Callers, Now());
		const int OrderId = First < 0 ? 0 : Callers[static_cast<std::size_t>(First)].Id;
		if (OrderId != R.Caller)
		{
			R.Caller = OrderId;
			R.Knocks.clear();
			R.NextKnock = 0;
			if (OrderId != 0)
			{
				const HallwaySim::FCaller& Caller = Callers[static_cast<std::size_t>(First)];
				R.Knocks = HallwaySim::PlanKnocks(W.Hall.Setup, Caller.Person, std::max(Caller.VisitMinute, Now()), Caller.LeaveMinute, 0.0);
			}
		}
		if (OrderId == 0 || R.bAsleep)
		{
			return;
		}
		if (R.bDoorOpen)
		{
			// Only the first look counts: whoever has seen you already isn't greeted again.
			EconomySim::FEvents Events;
			if (EconomySim::AnswerDoor(R.Economy, Setup(), OrderId, Events))
			{
				Log(SessionSim::DoorAnswered(OrderId));
				Handle(Events);
				Greet(OrderId);
			}
			return;
		}
		for (; R.NextKnock < R.Knocks.size() && R.Knocks[R.NextKnock].Minute <= Now(); ++R.NextKnock)
		{
			const HallwaySim::ECue Knock = R.Knocks[R.NextKnock].Cue;
			if (Knock == HallwaySim::ECue::Knocks || Knock == HallwaySim::ECue::KnocksAgain)
			{
				Cue(FJson().Object().Str("cue", "Knock").Str("knock", KnockOf(OrderId)).Bool("again", Knock == HallwaySim::ECue::KnocksAgain).Close().Text());
			}
		}
	}

	// The first words through the gap: the customer's own scene on their first visit, a hello after that.
	void FGame::Greet(int OrderId)
	{
		const FOrderCard* Card = FindCard(OrderId);
		if (Card == nullptr || Card->Customer < 0)
		{
			return;
		}
		const std::string& Name = Setup().Customers[static_cast<std::size_t>(Card->Customer)].Name;
		FMention Mention;
		Mention.Package = Card->Package;
		Mention.Visit = Card->VisitMinute;
		Mention.Product = ProductOnSale();
		if (Card->bFirstVisit)
		{
			const FSceneRow* Row = nullptr;
			for (const FSceneRow& Candidate : W.Scenes)
			{
				Row = Row == nullptr && Candidate.Scene == Name + "_FirstDoor" ? &Candidate : Row;
			}
			// The rows name the one after them. No scene is longer than the table.
			std::size_t Steps = 0;
			for (; Row != nullptr && Steps < W.Scenes.size(); Row = W.SceneRow(Row->Next), ++Steps)
			{
				SayCue(Fill(Row->Name, Row->Line, Mention), "door");
			}
			if (Steps > 0)
			{
				return;
			}
		}
		Say(Name, "DoorHello", Mention);
	}

	void FGame::Deliver(FMessage Message, bool bQuietly)
	{
		Message.bRead = bQuietly;
		R.Texts.push_back(Message);
		if (bQuietly)
		{
			return;
		}
		R.LastContact = Message.Contact;
		if (DaySim::TextArrived(R.Phone, PhoneRules(), Now(), R.bAsleep))
		{
			Buzz(false);
		}
	}

	void FGame::Buzz(bool bAgain)
	{
		Cue(FJson().Object().Str("cue", "PhoneBuzz").Str("contact", R.LastContact).Bool("again", bAgain).Close().Text());
	}

	// ---- Nudges: the room asks, once a day each, when the player seems stuck (docs/demo/first-ten-minutes.md)

	void FGame::Nudge(std::int64_t Ms)
	{
		// The first lesson not learned yet, and the row of tuning.csv that says how long to wait for it.
		struct FLesson
		{
			const char* Step;
			const char* After;
			bool* bDone;
		};
		const FLesson Lessons[] = {
			{ "OpenCloset", "NudgeClosetSeconds", &R.Today.bNudgedCloset },
			{ "FillPot", "NudgeSoilSeconds", &R.Today.bNudgedSoil },
			{ "PlantSeed", "NudgeSeedSeconds", &R.Today.bNudgedSeed },
			{ "FirstWatering", "NudgeWaterSeconds", &R.Today.bNudgedWater },
		};
		const auto MsOf = [this](const char* Row) { return static_cast<std::int64_t>(W.Tune(Row) * 1000.0); };

		int Step = -1;
		if (!R.bClosetOpened)
		{
			Step = 0;
		}
		else if (!R.ThePot().bSoil)
		{
			Step = 1;
		}
		else if (!R.ThePot().bPlanted)
		{
			Step = SeedsLeft() > 0 ? 2 : -1;
		}
		else if (!R.ThePot().bWatered && R.ThePot().Plant.Stage != PlantSim::EStage::Dead)
		{
			Step = 3;
		}
		if (Step != R.TeachingStep)
		{
			R.TeachingStep = Step;
			R.StepMs = 0;
		}
		R.StepMs += Ms;
		if (Step >= 0 && !*Lessons[Step].bDone && R.StepMs >= MsOf(Lessons[Step].After))
		{
			*Lessons[Step].bDone = true;
			PlayNudge(Lessons[Step].Step);
		}

		if (!IsNight() && NothingPending())
		{
			R.QuietMs += Ms;
			if (!R.bQuietNudged && R.QuietMs >= MsOf("NudgeQuietSeconds"))
			{
				R.bQuietNudged = true;
				PlayNudge("SkipQuiet");
			}
		}
		else
		{
			R.QuietMs = 0;
			R.bQuietNudged = false;
		}

		const FMinute BedTime = EconomySim::StartOfDay(R.Today.WokeDay) + Setup().Rules.NightStartHour * EconomySim::MinutesPerHour
			+ static_cast<FMinute>(W.Tune("NudgeBedGameMinutes"));
		if (!R.Today.bNudgedBed && Now() >= BedTime)
		{
			R.Today.bNudgedBed = true;
			PlayNudge("GoToBed");
		}
	}

	void FGame::PlayNudge(const char* Step)
	{
		Log(SessionSim::Nudged(Step), Now(), 0);
		Cue(FJson().Object().Str("cue", "Nudge").Str("step", Step).Close().Text());
	}

	// ---- Thoughts: a quiet room is still somewhere. It changes nothing but the silence, and it rolls no dice.

	void FGame::ThinkAloud(std::int64_t Ms)
	{
		// The closet, the soil and the seed wait for you. The first watering doesn't yet: fresh soil is moist.
		const bool bToPlant = R.TeachingStep >= 0 && !R.ThePot().bPlanted;
		const bool bWaitsForYou = bToPlant || Unread() > 0 || R.Caller != 0 || R.bNaming || Held(SeatSim::EThing::Trim) || MattressLit();
		R.StillMs = bWaitsForYou ? 0 : R.StillMs + Ms;
		if (R.StillMs < TunedMs("QuietThoughtSeconds"))
		{
			return;
		}
		// Saying it starts the wait over (Cue). With nothing left to think, the next part of the day speaks as it begins.
		const int Hour = EconomySim::HourOf(Now());
		if (const FBarkRow* Row = NextThought(Hour < 12 ? "Quiet_Morning" : Hour < 17 ? "Quiet_Afternoon" : "Quiet_Evening"))
		{
			SayCue(Fill(Row->Name, Row->Line, FMention()), "thought");
		}
	}

	// In the table's order, each once in a run. After the last one that part of the day stays silent, because a joke
	// heard twice is worse than none. The save already keeps the last row of every Situation, so it needs nothing new.
	const FBarkRow* FGame::NextThought(const std::string& Situation)
	{
		const std::string About = "Player " + Situation;
		const auto Found = R.LastRow.find(About);
		const std::string Last = Found == R.LastRow.end() ? "" : Found->second;
		bool bPassed = Last.empty();
		for (const FBarkRow& Row : W.Barks)
		{
			if (Row.Speaker != "Player" || Row.Situation != Situation)
			{
				continue;
			}
			if (bPassed)
			{
				R.LastRow[About] = Row.Name;
				return &Row;
			}
			bPassed = Row.Name == Last;
		}
		return nullptr;
	}

	// ---- The night's two lines

	void FGame::WritePlantLine()
	{
		std::vector<DaySim::FPot> Closet;
		std::vector<PlantSim::FStrain> Strains;
		for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
		{
			Closet.push_back(Pot(Index));
			Closet.back().Plant.Stage = LooksOf(R.Pots[Index]); // the narrator sees what you see: only the loupe says it is ripe
			Strains.push_back(StrainOf(R.Pots[Index]));
		}
		const bool bFeedBurnLine = std::any_of(W.Barks.begin(), W.Barks.end(),
			[](const FBarkRow& Row) { return Row.Situation == DaySim::Situation(DaySim::EPlantLine::FeedBurned); });
		std::size_t About = 0;
		const DaySim::EPlantLine Line = DaySim::TakeClosetLine(R.Today, Closet, Strains, *W.PlantRules, W.Lamp, bFeedBurnLine, About);
		R.Summary.bNoPlant = std::all_of(Closet.begin(), Closet.end(), [](const DaySim::FPot& InPot) { return DaySim::NoPlant(InPot); });
		const FBarkRow* Row = nullptr;
		if (const char* Fixed = DaySim::FixedRow(Line, R.Today.WokeDay))
		{
			Row = W.Bark(Fixed);
		}
		else if (Line != DaySim::EPlantLine::None)
		{
			Row = PickBark(DaySim::SummarySpeaker, DaySim::Situation(Line));
		}
		if (Row != nullptr)
		{
			R.Summary.Plant = Fill(Row->Name, Row->Line, FMention());
		}
	}

	void FGame::WriteMoneyLine(bool bPassedOut)
	{
		R.Summary.bPassedOut = bPassedOut;
		const DaySim::EMoneyLine Line = DaySim::MoneyLine(R.Today, bPassedOut, R.Summary.bNoPlant, R.Economy, Setup());
		if (const FBarkRow* Row = PickBark(DaySim::SummarySpeaker, DaySim::Situation(Line)))
		{
			R.Summary.Money = Fill(Row->Name, Row->Line, FMention());
		}
	}

	// ---- Lines

	const FBarkRow* FGame::PickBark(const std::string& Speaker, const std::string& Situation)
	{
		if (Situation == PersonalSituation || Situation.rfind(RareSituation, 0) == 0)
		{
			return nullptr; // said once each, in order: OpenUp picks them
		}
		// "<Situation>_Again" rows only make sense from somebody who has been before: they join in from the second knock.
		bool bBeenBefore = false;
		for (std::size_t Index = 0; Index < std::min(Setup().Customers.size(), R.Economy.Customers.size()); ++Index)
		{
			bBeenBefore = bBeenBefore || (Setup().Customers[Index].Name == Speaker && R.Economy.Customers[Index].Visits > 1);
		}
		std::vector<const FBarkRow*> Rows;
		for (const FBarkRow& Row : W.Barks)
		{
			if (Row.Speaker == Speaker && (Row.Situation == Situation || (bBeenBefore && Row.Situation == Situation + "_Again")))
			{
				Rows.push_back(&Row);
			}
		}
		if (Rows.empty())
		{
			return nullptr;
		}
		std::string& Last = R.LastRow[Speaker + " " + Situation];
		if (Rows.size() > 1)
		{
			Rows.erase(std::remove_if(Rows.begin(), Rows.end(), [&Last](const FBarkRow* Row) { return Row->Name == Last; }), Rows.end());
		}
		const std::size_t Pick = Rows.size() < 2 ? 0
			: std::min(Rows.size() - 1, static_cast<std::size_t>(CraftSim::NextUnit(R.Story) * static_cast<float>(Rows.size())));
		Last = Rows[Pick]->Name;
		return Rows[Pick];
	}

	FSpoken FGame::Fill(const std::string& Row, const std::string& Text, const FMention& Mention) const
	{
		FSpoken Said;
		Said.Row = Row;
		for (std::size_t At = Text.find('{'); At != std::string::npos; At = Text.find('{', At + 1))
		{
			const std::size_t End = Text.find('}', At);
			if (End == std::string::npos)
			{
				break;
			}
			const std::string Token = Text.substr(At + 1, End - At - 1);
			FValue Value;
			if ((Token == "Amount" || Token == "BagWeight") && Mention.Package >= 0 && Mention.Package < static_cast<int>(Setup().PackageSizes.size()))
			{
				Value.Kind = FValue::EKind::Package;
				Value.Text = Setup().PackageSizes[static_cast<std::size_t>(Mention.Package)].Name;
			}
			else if (Token == "Time")
			{
				Value.Kind = FValue::EKind::Minute;
				Value.Whole = Mention.Visit;
			}
			else if (Token == "OnDay")
			{
				Value.Text = std::to_string(EconomySim::DayOf(Mention.Visit));
			}
			else if (Token == "OfferPrice" || Token == "MiddlePrice" || Token == "Price")
			{
				Value.Kind = FValue::EKind::Cents;
				Value.Whole = Token == "OfferPrice" ? Mention.Offer : Token == "MiddlePrice" ? Mention.Middle : Mention.Price;
			}
			else if (Token == "Weight")
			{
				Value.Kind = FValue::EKind::Grams;
				Value.Grams = Mention.Grams;
			}
			else if (Token == "HarvestGrams")
			{
				Value.Text = FixedText(Mention.HarvestGrams, 1); // the line writes the g itself
			}
			else if (Token == "PerGram")
			{
				Value.Kind = FValue::EKind::Cents;
				Value.Whole = Mention.PerGram;
			}
			else if (Token == "ProductName")
			{
				Value.Text = Mention.Product;
			}
			else if (Token == "Rent" && !Setup().Bills.empty())
			{
				Value.Kind = FValue::EKind::Cents;
				Value.Whole = Setup().Bills[0].Amount;
			}
			else if (Token == "RentDay" && !Setup().Bills.empty())
			{
				const int DueDay = R.Economy.Bills.empty() ? Setup().Bills[0].FirstDueDay : R.Economy.Bills[0].NextDueDay;
				Value.Kind = FValue::EKind::Weekday;
				Value.Whole = static_cast<std::int64_t>(EconomySim::WeekdayOf(Setup().Rules, DueDay));
			}
			else
			{
				continue;
			}
			const bool bTwice = std::any_of(Said.Values.begin(), Said.Values.end(), [&Token](const auto& Pair) { return Pair.first == Token; });
			if (!bTwice)
			{
				Said.Values.push_back({ Token, Value });
			}
		}
		return Said;
	}

	void FGame::Say(const std::string& Speaker, const std::string& Situation, const FMention& Mention, int OrderId)
	{
		const FBarkRow* Row = PickBark(Speaker, Situation);
		if (Row == nullptr)
		{
			return;
		}
		const FSpoken Said = Fill(Row->Name, Row->Line, Mention);
		if (Row->Channel != "Text")
		{
			SayCue(Said, "door");
			return;
		}
		FMessage Message;
		Message.Contact = Speaker;
		Message.Said = Said;
		Message.Order = OrderId;
		Message.Minute = Now();
		if (Situation == "LightBag" || Situation == "LightBagHome" || Situation == "HeavyBag" || Situation.compare(0, 3, "Bud") == 0)
		{
			// They weigh it and try it at home, so what they think of it comes a little later.
			Message.Minute += static_cast<FMinute>(W.Tune("BagTextDelayGameMinutes"));
			const FShelfBag* Bag = TellsBuds() ? FindBag(R.OfferedBag) : nullptr;
			const FTray* Tray = Bag == nullptr ? nullptr : TrayOf(*Bag);
			Message.About = Tray == nullptr ? "" : Tray->Key;
			R.OnTheWay.push_back(Message);
			return;
		}
		Deliver(Message, false);
	}

	void FGame::SayCue(const FSpoken& Said, const char* Where)
	{
		Cue(FJson().Object().Str("cue", "Say").Str("where", Where).Raw("line", SpokenJson(Said)).Close().Text());
	}

	// ---- What people tell you

	// One line a day over everybody, never on a first visit or with a light bag
	// (docs/story/characters.md, "How you find things out").
	bool FGame::OpenUp(const std::string& Speaker, const FMention& Mention)
	{
		const int Today = EconomySim::DayOf(Now());
		const FBarkRow* Row = R.ToldDay == Today ? nullptr : NextPersonal(Speaker);
		if (Row == nullptr)
		{
			return false;
		}
		R.Told.push_back(Row->Name);
		R.ToldDay = Today;
		SayCue(Fill(Row->Name, Row->Line, Mention), "door");
		return true;
	}

	const FBarkRow* FGame::NextPersonal(const std::string& Speaker)
	{
		// The table's order is the order they open up in. A line that waits for its moment can be said
		// from the step above it on, so nobody mentions the record before they've told you about it.
		const FBarkRow* Waiting = nullptr;
		for (const FBarkRow& Row : W.Barks)
		{
			if (Row.Speaker != Speaker || WasTold(Row.Name))
			{
				continue;
			}
			if (Row.Situation == PersonalSituation)
			{
				return Waiting != nullptr ? Waiting : &Row;
			}
			if (Waiting == nullptr && Row.Situation.rfind(RareSituation, 0) == 0
				&& IsTheMoment(Row.Situation.substr(std::strlen(RareSituation))))
			{
				Waiting = &Row;
			}
		}
		return Waiting;
	}

	bool FGame::IsTheMoment(const std::string& When)
	{
		const int Hour = EconomySim::HourOf(Now());
		const auto Tuned = [this](const char* Row) { return static_cast<int>(W.Tune(Row)); };
		if (When == "OwnHarvest")
		{
			const FShelfBag* Bag = FindBag(R.OfferedBag); // still on the table: SettleBag takes it off afterwards
			return Bag != nullptr && !Bag->bStash;
		}
		if (When == "RecordPlaying")
		{
			return Hour >= Tuned("PersonalRecordFromHour") && Hour < Tuned("PersonalRecordToHour");
		}
		if (When == "LateNight")
		{
			return Hour >= Tuned("PersonalLateHour") || Hour < Setup().Rules.WakeUpHour; // past midnight is still late
		}
		if (When == "RentDay")
		{
			// Due today (or overdue), or taken at the midnight that started today.
			return (!R.Economy.Bills.empty() && R.Economy.Bills[0].NextDueDay <= EconomySim::DayOf(Now())) || R.Economy.Yesterday.MoneyOut > 0;
		}
		return false;
	}

	// ---- What is true right now

	DaySim::FPot FGame::Pot(std::size_t Index) const
	{
		DaySim::FPot Now;
		Now.bPlanted = R.Pots[Index].bPlanted;
		Now.Plant = R.Pots[Index].Plant;
		Now.LampCm = R.LampCm;
		Now.SeedsLeft = SeedsLeft();
		return Now;
	}

	DaySim::FHours FGame::Hours() const
	{
		return DaySim::HoursOf(Setup().Rules, static_cast<int>(W.Tune("PassOutHour")));
	}

	DaySim::FPhoneRules FGame::PhoneRules() const
	{
		return { static_cast<int>(W.Tune("PhoneRebuzzTimes")), static_cast<FMinute>(W.Tune("PhoneRebuzzGameMinutes")) };
	}

	bool FGame::RootsSoaked() const
	{
		// Any pot: the morning's words about too much water are about the one that had it.
		for (std::size_t Index = 0; Index < R.Pots.size(); ++Index)
		{
			if (DaySim::RootsSoaked(Pot(Index), *W.PlantRules))
			{
				return true;
			}
		}
		return false;
	}

	PlantSim::FLight FGame::LightNow() const
	{
		return LightOn(0, LampIsOn());
	}

	float FGame::WaterWithPour(std::size_t Pot) const
	{
		const FRunPot& InPot = R.Pots[Pot];
		return (InPot.bPlanted ? InPot.Plant.Water : W.PlantRules->StartWater) + InPot.PouredShare;
	}

	const FTray* FGame::TrayInUse() const
	{
		for (const FTray& Tray : R.Trays)
		{
			if (Tray.Key == R.Tray && Tray.bOnTable)
			{
				return &Tray;
			}
		}
		return nullptr;
	}

	FTray* FGame::FindTray(const std::string& Key)
	{
		for (FTray& Tray : R.Trays)
		{
			if (Tray.Key == Key)
			{
				return &Tray;
			}
		}
		return nullptr;
	}

	float FGame::LooseGrams(const FTray& Tray) const
	{
		return Tray.Key == R.Tray ? CraftSim::GramsLeftOffPan(Tray.Batch, R.Pan) : PlantSim::WeightGrams(Tray.Batch);
	}

	const FShelfBag* FGame::FindBag(int Number) const
	{
		const auto Found = std::find_if(R.Bags.begin(), R.Bags.end(), [Number](const FShelfBag& Bag) { return Bag.Number == Number; });
		return Found == R.Bags.end() ? nullptr : &*Found;
	}

	FShelfBag* FGame::FindBag(int Number)
	{
		return const_cast<FShelfBag*>(static_cast<const FGame*>(this)->FindBag(Number));
	}

	FOrderCard* FGame::FindCard(int OrderId)
	{
		for (FOrderCard& Card : R.Cards)
		{
			if (Card.Id == OrderId)
			{
				return &Card;
			}
		}
		return nullptr;
	}

	const FOrderCard* FGame::FindCard(int OrderId) const
	{
		for (const FOrderCard& Card : R.Cards)
		{
			if (Card.Id == OrderId)
			{
				return &Card;
			}
		}
		return nullptr;
	}

	std::string FGame::StatusOf(const FOrderCard& Card) const
	{
		if (!Card.Ended.empty())
		{
			return Card.Ended;
		}
		const EconomySim::FOrder* Order = EconomySim::FindOrder(R.Economy, Card.Id);
		switch (Order != nullptr ? Order->Status : EconomySim::EOrderStatus::Planned)
		{
		case EconomySim::EOrderStatus::Offered: return "Offered"; // they're thinking about the smaller bag
		case EconomySim::EOrderStatus::Texted: return "Texted";
		case EconomySim::EOrderStatus::PushedByText: // at the door it is an accepted order, whose price still waits
		case EconomySim::EOrderStatus::Accepted: return "Accepted";
		case EconomySim::EOrderStatus::AtDoor: return "AtDoor";
		case EconomySim::EOrderStatus::Haggling: return "Haggling";
		case EconomySim::EOrderStatus::Planned: break;
		}
		return "Missed";
	}

	std::string FGame::KnockOf(int OrderId) const
	{
		const FOrderCard* Card = FindCard(OrderId);
		const std::string Row = Card != nullptr && Card->Customer >= 0 ? "Knock_" + Setup().Customers[static_cast<std::size_t>(Card->Customer)].Name : "";
		const bool bOwn = std::any_of(W.Captions.begin(), W.Captions.end(), [&Row](const auto& Caption) { return Caption.first == Row; });
		return bOwn ? Row : "Knock_Generic";
	}

	FCents FGame::AskOf(const FOrderCard& Card) const
	{
		return Card.Price > 0 ? Card.Price : PriceOf(Card.Customer, Card.Package); // none until you say yes
	}

	// A half or an ounce goes cheaper a gram (Economy/BiggerBags.h), which the selling model knows.
	FCents FGame::PriceOf(int Customer, int Package) const
	{
		return Customer >= 0 && Customer < static_cast<int>(Setup().Customers.size())
			? EconomySim::AskingPriceFor(R.Economy, Setup(), Customer, Package)
			: 0;
	}

	int FGame::Unread() const
	{
		return static_cast<int>(std::count_if(R.Texts.begin(), R.Texts.end(), [](const FMessage& Text) { return !Text.bRead; }));
	}

	bool FGame::IsNight() const
	{
		return DaySim::IsNight(Now(), Hours());
	}

	// Nothing in the room, on the phone or at the door needs the player.
	bool FGame::NothingPending() const
	{
		// Every pot: its plant is fine, or it has soil and there is no seed left to put in it.
		const bool bPotsAreFine = std::all_of(R.Pots.begin(), R.Pots.end(), [this](const FRunPot& InPot)
		{
			const bool bMale = IsMalePlant(static_cast<std::size_t>(&InPot - R.Pots.data())); // ripe or not, there is nothing to cut on him
			const PlantSim::FPlant& Plant = InPot.Plant;
			const PlantSim::EStage Looks = LooksOf(InPot);
			return InPot.bPlanted ? Plant.Water >= W.PlantRules->WaterComfortMin && Plant.Stage != PlantSim::EStage::Dead
					&& (bMale || (Looks != PlantSim::EStage::Ripe && Looks != PlantSim::EStage::Overripe)) && !InPot.HasFlowersToPick()
				: InPot.bSoil && SeedsLeft() == 0;
		});
		const bool bNoOrders = std::none_of(R.Economy.Orders.begin(), R.Economy.Orders.end(),
			[](const EconomySim::FOrder& Order) { return Order.Status != EconomySim::EOrderStatus::Planned; });
		// Texts come until the first knocks. With something to sell it's worth staying up for them, so nobody is
		// sent to bed before that: the pacing work's "sleeps when idle" player keeps to the same rule.
		const bool bTextsAreOver = EconomySim::HourOf(Now()) >= Setup().Rules.VisitFirstHour || !HasEnoughForAnOrder();
		return bPotsAreFine && bNoOrders && !ValExpected() && bTextsAreOver && Unread() == 0 && !R.bNaming && !Held(SeatSim::EThing::Trim);
	}

	// A sealed bag, or loose buds enough for the smallest bag a regular asks for, in whichever tray.
	// A gram left in the jar sells to nobody.
	bool FGame::HasEnoughForAnOrder() const
	{
		float Smallest = std::numeric_limits<float>::max();
		for (const EconomySim::FCustomer& Customer : Setup().Customers)
		{
			if (Customer.UsualOrder >= 0 && Customer.UsualOrder < static_cast<int>(Setup().PackageSizes.size()))
			{
				Smallest = std::min(Smallest, Setup().PackageSizes[static_cast<std::size_t>(Customer.UsualOrder)].Grams);
			}
		}
		return !R.Bags.empty()
			|| std::any_of(R.Trays.begin(), R.Trays.end(),
				[this, Smallest](const FTray& Tray) { return !IsDamp(Tray) && PlantSim::WeightGrams(Tray.Batch) >= Smallest; });
	}

	const EconomySim::FOrder* FGame::NextVisitor() const
	{
		const EconomySim::FOrder* Next = nullptr;
		for (const EconomySim::FOrder& Order : R.Economy.Orders)
		{
			if (Order.Status == EconomySim::EOrderStatus::Accepted && (Next == nullptr || Order.VisitMinute < Next->VisitMinute))
			{
				Next = &Order;
			}
		}
		return Next;
	}

	bool FGame::MattressLit() const
	{
		return (R.bQuietNudged && NothingPending()) || (R.Today.bNudgedBed && IsNight());
	}

	bool FGame::RoomIsLit() const
	{
		return (R.Closet.bSwitchOn && !R.bAsleep) || DaySim::IsDaylight(Now(), W.Window);
	}

	bool FGame::OwnsTimer() const
	{
		const auto Timer = R.Gear.find(W.SecondPacket.Gear);
		return !W.SecondPacket.Gear.empty() && Timer != R.Gear.end() && Timer->second > 0;
	}

	// ClosetShut or Dark, or nothing when they can get at it and see it. The lamp lights the closet in
	// its own hours. A closet nobody ever opened refuses nothing, as before it had a door to shut.
	std::string FGame::WhyNotSee(const std::string& Verb, const std::string& What) const
	{
		const auto IsOneOf = [&Verb](std::initializer_list<const char*> Verbs) { return std::find(Verbs.begin(), Verbs.end(), Verb) != Verbs.end(); };
		const bool bByFeel = (Verb == "pour" || Verb == "lamp") && What != "end";
		const bool bInCloset = IsOneOf({ "look", "soil", "seed", "feed", "cut", "clear", "pick", "dial", "stash", "joint", "pull", "sow" });
		if (bByFeel || bInCloset)
		{
			return R.bClosetOpened && !R.Closet.bDoorOpen ? "ClosetShut" : bInCloset && !RoomIsLit() && !LampIsOn() ? "Dark" : "";
		}
		const bool bInRoom = IsOneOf({ "tray", "add", "take", "seal", "packet", "clip", "weigh", "down", "fill", "lid" }) || (Verb == "door" && What == "open");
		return bInRoom && !RoomIsLit() ? "Dark" : "";
	}

	void FGame::TurnDial(const std::vector<std::string>& Words)
	{
		if (!OwnsTimer())
		{
			Refuse("NoTimer");
			return;
		}
		std::int64_t On = 0;
		std::int64_t Off = 0;
		const bool bAlwaysOn = WordAt(Words, 1) == "off";
		if ((!bAlwaysOn && (!ReadWhole(WordAt(Words, 1), On) || !ReadWhole(WordAt(Words, 2), Off))) || On < 0 || On >= PlantSim::HoursPerDay || Off < 0
			|| Off >= PlantSim::HoursPerDay)
		{
			Refuse("BadNumber");
			return;
		}
		DaySim::TurnDial(R.Closet, static_cast<int>(On), static_cast<int>(Off), Now());
		Saved();
	}

	PlantSim::FStrain FGame::StrainOf(const FRunPot& InPot) const
	{
		return InPot.Genes.bHasGenome ? PlantSim::Express(InPot.Genes, *W.GeneticsRules) : *SeedKind(InPot.Strain).Strain;
	}

	// The minute it is planted is its number. Packets come true to type here, so no seed differs from the next.
	PlantSim::FPlantGenes FGame::GenesFor(const std::string& Strain, FMinute PlantedAt) const
	{
		return PlantSim::NightGenes(W.Genetics.Line(Strain), *W.GeneticsRules, static_cast<std::uint64_t>(PlantedAt));
	}

	std::string FGame::WhyNotSoil(std::size_t Pot) const
	{
		return R.Pots[Pot].bSoil ? "HasSoil" : "";
	}

	std::string FGame::WhyNotSeed(const std::string& Row, std::size_t Pot) const
	{
		return R.Pots[Pot].bPlanted ? "AlreadyPlanted" : !R.Pots[Pot].bSoil ? "NeedsSoil" : W.KindOfSeed(Row) == nullptr || SeedsOf(Row) < 1 ? "NoSeeds" : "";
	}

	std::string FGame::WhyNotPour(std::size_t Pot) const
	{
		return R.Pots[Pot].bPlanted ? "" : "NothingPlanted";
	}

	std::string FGame::WhyNotFeed() const
	{
		if (!(W.PlantRules->FeedUseMultiplier > 0.f))
		{
			return "NoFood"; // rules without hunger, as an old run's, have no bottle
		}
		if (std::none_of(R.Pots.begin(), R.Pots.end(), [](const FRunPot& InPot) { return InPot.bPlanted; }))
		{
			return "NothingPlanted";
		}
		return R.bCapfulInCan ? "CapfulInCan" : "";
	}

	std::string FGame::WhyNotCut(std::size_t Pot) const
	{
		if (IsMalePlant(Pot))
		{
			return "IsMale"; // he makes no buds: pull him or leave him
		}
		return R.Pots[Pot].bPlanted && PlantSim::CanHarvest(R.Pots[Pot].Plant) ? "" : "NothingToCut";
	}

	std::string FGame::WhyNotClear(std::size_t Pot) const
	{
		return R.Pots[Pot].bPlanted && R.Pots[Pot].Plant.Stage == PlantSim::EStage::Dead ? "" : "NotDead";
	}

	std::string FGame::WhyNotStash() const
	{
		const bool bThere = R.bClosetOpened && std::any_of(R.Trays.begin(), R.Trays.end(), [](const FTray& Tray) { return Tray.bStash && !Tray.bOnTable; });
		return bThere ? "" : "NoStash";
	}

	std::string FGame::WhyNotWeigh() const
	{
		// Buds on the pan or on another tray are reason enough to walk up to the scale.
		const bool bBuds = R.Pan.TrueGrams > 0.f
			|| std::any_of(R.Trays.begin(), R.Trays.end(), [this](const FTray& Tray) { return Tray.bOnTable && LooseGrams(Tray) > 0.f; });
		return bBuds ? "" : WhyNotAdd();
	}

	std::string FGame::WhyNotAdd() const
	{
		const FTray* Tray = TrayInUse();
		if (Tray == nullptr)
		{
			const bool bHanging = std::any_of(R.Trays.begin(), R.Trays.end(), [this](const FTray& Any) { return IsHanging(Any); });
			return WhyNotStash().empty() ? "TrayInCloset" : bHanging ? "StillHanging" : "NothingToWeigh";
		}
		return IsDamp(*Tray) ? "Damp" : LooseGrams(*Tray) > 0.f ? "" : "TrayEmpty";
	}

	std::string FGame::WhyNotSeal() const
	{
		const FTray* Tray = TrayInUse();
		return Tray != nullptr && IsDamp(*Tray) ? "Damp" : !(CraftSim::ScaleReading(R.Pan.TrueGrams, W.ScaleStepGrams) > 0.f) ? "PanEmpty" : R.Baggies < 1 ? "NoBaggies" : "";
	}

	// The bags you could offer instead of the one they asked for: smaller ones that what's in hand can
	// still fill on top of every yes already given. Empty when you can fill what they asked for, since
	// then you aren't short, and where the rules have no such offer. The same counting as canFill in
	// web/goals.js, which puts "Not enough bud" on the card: a sealed bag counts as the size written on
	// it, a promise that can't be kept takes nothing, and each bag still to make comes out of one tray.
	std::vector<int> FGame::LessSizes(const EconomySim::FOrder& Order) const
	{
		const std::vector<EconomySim::FPackageSize>& Sizes = Setup().PackageSizes;
		if (!Setup().Rules.bCanOfferLess || Order.Status != EconomySim::EOrderStatus::Texted || Order.Package < 0 || Order.Package >= static_cast<int>(Sizes.size()))
		{
			return {};
		}
		constexpr float Slack = 0.05f; // the page gets weights rounded to a tenth
		const auto Fits = [](const std::vector<float>& List, float Want)
		{
			int Best = -1; // the smallest that's big enough, so a bigger one is left for a bigger order
			for (std::size_t Index = 0; Index < List.size(); ++Index)
			{
				if (List[Index] >= Want - Slack && (Best < 0 || List[Index] < List[static_cast<std::size_t>(Best)]))
				{
					Best = static_cast<int>(Index);
				}
			}
			return Best;
		};

		const bool bHaggling = std::any_of(R.Economy.Orders.begin(), R.Economy.Orders.end(),
			[](const EconomySim::FOrder& Other) { return Other.Status == EconomySim::EOrderStatus::Haggling; });
		std::vector<float> Sealed;
		for (const FShelfBag& Bag : R.Bags)
		{
			const int Package = W.PackageByGrams(Bag.Bag.TargetGrams);
			const bool bMoldy = Setup().Rules.RefuseBelowSafety > 0.f && !(Bag.Bag.Quality.Safety >= Setup().Rules.RefuseBelowSafety);
			if (Package >= 0 && !bMoldy && !(bHaggling && Bag.Number == R.OfferedBag))
			{
				Sealed.push_back(Sizes[static_cast<std::size_t>(Package)].Grams);
			}
		}
		std::vector<float> Loose;
		for (const FTray& Tray : R.Trays)
		{
			const bool bNothing = IsHanging(Tray) || (CutsWet() && IsDamp(Tray));
			const float Grams = bNothing ? 0.f : std::round(LooseGrams(Tray) * 10.f) / 10.f; // as the page is told it
			Loose.push_back(Grams + (Tray.Key == R.Tray ? CraftSim::ScaleReading(R.Pan.TrueGrams, W.ScaleStepGrams) : 0.f));
		}
		std::vector<float> Promised;
		for (const EconomySim::FOrder& Other : R.Economy.Orders)
		{
			// The bag being haggled over is already the haggler's: neither it nor their order is counted.
			// The smaller bag somebody is still thinking about is spoken for: they may well say yes.
			const bool bThinking = Other.Status == EconomySim::EOrderStatus::Offered;
			const bool bPromised = bThinking || Other.Status == EconomySim::EOrderStatus::Accepted || Other.Status == EconomySim::EOrderStatus::PushedByText
				|| Other.Status == EconomySim::EOrderStatus::AtDoor;
			const int Package = bThinking ? Other.Offer.Offered : Other.Package;
			if (bPromised && Package >= 0 && Package < static_cast<int>(Sizes.size()))
			{
				Promised.push_back(Sizes[static_cast<std::size_t>(Package)].Grams);
			}
		}

		// Which of these can be filled together, the biggest first. Gives back how many, and whether the
		// one at Watched is among them.
		const auto Filled = [&](const std::vector<float>& Wants, std::size_t Watched, bool& bWatched)
		{
			std::vector<std::size_t> InTurn(Wants.size());
			std::iota(InTurn.begin(), InTurn.end(), std::size_t{ 0 });
			std::stable_sort(InTurn.begin(), InTurn.end(), [&Wants](std::size_t A, std::size_t B) { return Wants[A] > Wants[B]; });
			std::vector<float> Bags = Sealed;
			std::vector<float> Trays = Loose;
			int Baggies = R.Baggies;
			int Count = 0;
			bWatched = false;
			for (const std::size_t One : InTurn)
			{
				const int Bag = Fits(Bags, Wants[One]);
				const int Tray = Bag >= 0 ? -1 : Fits(Trays, Wants[One]);
				if (Bag >= 0)
				{
					Bags.erase(Bags.begin() + Bag);
				}
				else if (Tray >= 0 && Baggies > 0)
				{
					Trays[static_cast<std::size_t>(Tray)] -= Wants[One];
					--Baggies;
				}
				else
				{
					continue;
				}
				++Count;
				bWatched = bWatched || One == Watched;
			}
			return Count;
		};
		bool bUnused = false;
		const int Kept = Filled(Promised, Promised.size(), bUnused);
		const auto CanFill = [&](float Grams)
		{
			std::vector<float> Wants = Promised;
			Wants.push_back(Grams);
			bool bNew = false;
			const int Both = Filled(Wants, Promised.size(), bNew);
			return bNew && Both == Kept + 1;
		};

		const float Asked = Sizes[static_cast<std::size_t>(Order.Package)].Grams;
		float Spare = CanFill(Asked) ? Asked : 0.f;
		for (const EconomySim::FPackageSize& Size : Sizes)
		{
			if (Size.Grams > Spare && Size.Grams < Asked && CanFill(Size.Grams))
			{
				Spare = Size.Grams;
			}
		}
		return OfferLessSim::SizesToOffer(Sizes, Order.Package, Spare);
	}

	std::string FGame::WhyNotAccept() const
	{
		return HasEnoughForAnOrder() ? "" : "NothingToSell";
	}

	// ---- The session log

	void FGame::Log(SessionSim::FLine Line, FMinute Minute, int Player)
	{
		Line.RealMs = R.SittingMs;
		Line.GameMinute = Minute;
		Line.Player = Player;
		R.Log += SessionSim::Format(Line);
	}
}
