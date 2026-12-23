// The goal strip's lessons: two steps with a bud that are taught once in a run, by a line on the
// strip and a light on the thing to touch. See Game.h, and docs/mobile-game.md, "The strip in the grower's cut".
//
// Which line shows is the page's to pick (web/goals.js), because a knock or a text goes before a
// lesson. What a run remembers is kept here, so that a save has it: which lesson's moment has
// come, when its line was first read, and which are learned.

#include "Game.h"

#include <algorithm>

namespace Proto
{
	namespace
	{
		constexpr float Crumbs = 0.05f; // less than this is written as 0.0 g: nothing left to look at

		// The first morning after this minute, when a line that has been read goes.
		FMinute MorningAfter(FMinute Minute, int WakeUpHour)
		{
			const FMinute Wake = WakeUpHour * EconomySim::MinutesPerHour;
			return ((Minute - Wake) / EconomySim::MinutesPerDay + 1) * EconomySim::MinutesPerDay + Wake;
		}
	}

	const char* FGame::LessonName(ELesson Lesson)
	{
		return Lesson == ELesson::Look ? "Look" : "Price";
	}

	// Looked at after everything that happens. A lesson goes up when its moment begins, never because
	// the moment is still there: a line that went without being followed waits for the next one.
	void FGame::UpdateLessons()
	{
		if (!TellsBuds() || R.Phase != EPhase::Awake)
		{
			return;
		}
		// They have read what somebody thinks of a bag, and there is some of what everybody is used to left to
		// compare with. What is on the pan counts: it isn't bagged yet, and it can go back.
		FLessonMark& Look = Mark(ELesson::Look);
		const bool bHeard = std::any_of(R.Texts.begin(), R.Texts.end(), [](const FMessage& Text) { return Text.bRead && !Text.About.empty(); });
		const bool bJar = std::any_of(R.Trays.begin(), R.Trays.end(),
			[](const FTray& Tray) { return Tray.bStash && Tray.bOnTable && PlantSim::WeightGrams(Tray.Batch) >= Crumbs; });
		const bool bMoment = bHeard && bJar;
		if (bMoment && !Look.bMoment && !Look.bDone)
		{
			Look.bUp = true;
			Look.Up = Now();
			Look.Shown = -1;
		}
		Look.bMoment = bMoment;
		Look.bUp = Look.bUp && bMoment;

		// The bag it is about has been sold.
		FLessonMark& Price = Mark(ELesson::Price);
		Price.bUp = Price.bUp && FindBag(Price.Bag) != nullptr;

		for (FLessonMark& Lesson : R.Lessons)
		{
			Lesson.bUp = Lesson.bUp && (Lesson.Shown < 0 || Now() < MorningAfter(Lesson.Shown, Setup().Rules.WakeUpHour));
		}
	}

	void FGame::OwnBagSealed(int Number)
	{
		FLessonMark& Price = Mark(ELesson::Price);
		if (!TellsBuds() || Price.bDone || Price.bUp)
		{
			return;
		}
		Price.bUp = true;
		Price.bHalfway = false;
		Price.Up = Now();
		Price.Shown = -1;
		Price.Bag = Number;
	}

	// A step counts once its line has been read. Taken before that, the line still comes.
	void FGame::LessonDone(ELesson Lesson)
	{
		FLessonMark& Learned = Mark(Lesson);
		if (Learned.bUp && Learned.Shown >= 0)
		{
			Learned.bDone = true;
			Learned.bUp = false;
			Saved();
		}
	}

	// "saw line Look", "saw bud stash", "saw bud own" and "saw prices". Nothing in the room changes by it.
	void FGame::Saw(const std::string& What, const std::string& Which)
	{
		if (What == "line" && (Which == LessonName(ELesson::Look) || Which == LessonName(ELesson::Price)))
		{
			FLessonMark& Lesson = Mark(Which == LessonName(ELesson::Look) ? ELesson::Look : ELesson::Price);
			if (Lesson.bUp && Lesson.Shown < 0)
			{
				Lesson.Shown = Now();
			}
		}
		else if (What == "bud" && (Which == "stash" || Which == "own"))
		{
			if (Which == "own")
			{
				FLessonMark& Price = Mark(ELesson::Price);
				Price.bHalfway = Price.bHalfway || (Price.bUp && Price.Shown >= 0);
				R.bOwnBudSeen = true;
			}
			LessonDone(ELesson::Look);
		}
		else if (What == "prices")
		{
			if (R.bOwnBudSeen)
			{
				LessonDone(ELesson::Price);
			}
		}
		else
		{
			Refuse("Unknown");
		}
	}

	std::string FGame::LessonsJson() const
	{
		FJson Json;
		Json.Object().Array("up");
		std::vector<ELesson> Up;
		for (const ELesson Lesson : { ELesson::Price, ELesson::Look })
		{
			if (Mark(Lesson).bUp)
			{
				Up.push_back(Lesson);
			}
		}
		// The newer one first: the older has had its time on the strip.
		std::stable_sort(Up.begin(), Up.end(), [this](ELesson A, ELesson B) { return Mark(A).Up > Mark(B).Up; });
		for (const ELesson Lesson : Up)
		{
			const FLessonMark& Marked = Mark(Lesson);
			// The bud to look at: the jar, or what the bag was filled from. Once it has been looked at, or when it's all bagged, none.
			std::string Tray;
			if (Lesson == ELesson::Look)
			{
				Tray = StashKey;
			}
			else if (const FShelfBag* Bag = Marked.bHalfway ? nullptr : FindBag(Marked.Bag))
			{
				const FTray* From = TrayOf(*Bag);
				Tray = From != nullptr && PlantSim::WeightGrams(From->Batch) >= Crumbs ? From->Key : "";
			}
			Json.Object().Str("name", LessonName(Lesson)).Str("tray", Tray).Bool("shown", Marked.Shown >= 0).Close();
		}
		Json.Close().Array("done");
		for (const ELesson Lesson : { ELesson::Look, ELesson::Price })
		{
			if (Mark(Lesson).bDone)
			{
				Json.StrItem(LessonName(Lesson));
			}
		}
		return Json.Close().Close().Text();
	}
}
