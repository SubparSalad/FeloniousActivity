// The goal strip's lessons: two steps with a bud that are taught once in a run, by a line on the
// strip and a light on the thing to touch. See Game.h, and docs/browser/mobile-game.md, "The strip in the grower's cut".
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

	bool FGame::JarHasBud() const
	{
		// What is on the pan counts: it isn't bagged yet, and it can go back.
		return std::any_of(R.Trays.begin(), R.Trays.end(),
			[](const FTray& Tray) { return Tray.bStash && Tray.bOnTable && PlantSim::WeightGrams(Tray.Batch) >= Crumbs; });
	}

	// Looked at after everything that happens: a line goes when its thing is gone, and in the morning once it has been read.
	void FGame::UpdateLessons()
	{
		FLessonMark& Look = Mark(ELesson::Look);
		Look.bUp = Look.bUp && JarHasBud();
		FLessonMark& Price = Mark(ELesson::Price);
		Price.bUp = Price.bUp && FindBag(Price.Bag) != nullptr;
		for (FLessonMark& Lesson : R.Lessons)
		{
			Lesson.bUp = Lesson.bUp && (Lesson.Shown < 0 || Now() < MorningAfter(Lesson.Shown, Setup().Rules.WakeUpHour));
		}
	}

	// A lesson's moment has come. One that went without being followed gets another chance at its next.
	void FGame::LessonUp(ELesson Lesson, int Bag)
	{
		FLessonMark& Next = Mark(Lesson);
		if (!TellsBuds() || Next.bDone || Next.bUp)
		{
			return;
		}
		Next = FLessonMark();
		Next.bUp = true;
		Next.Up = Now();
		Next.Bag = Bag;
	}

	// They have just read what somebody thinks of a bag. There has to be some left of what everybody is used to, to compare with.
	void FGame::BagTextRead()
	{
		if (JarHasBud())
		{
			LessonUp(ELesson::Look, 0);
		}
	}

	void FGame::OwnBagSealed(int Number)
	{
		LessonUp(ELesson::Price, Number);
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
			else
			{
				LessonDone(ELesson::Look); // the line is about the jar: a card that opened by itself over a harvest isn't it
			}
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
			// The bud to look at: the jar, or what the bag was filled from. Once it has been looked at, none, and none when
			// it's all bagged either, unless they have never seen a harvest up close: then the price page isn't enough yet.
			std::string Tray;
			if (Lesson == ELesson::Look)
			{
				Tray = StashKey;
			}
			else if (const FShelfBag* Bag = Marked.bHalfway ? nullptr : FindBag(Marked.Bag))
			{
				const FTray* From = TrayOf(*Bag);
				Tray = From != nullptr && (PlantSim::WeightGrams(From->Batch) >= Crumbs || !R.bOwnBudSeen) ? From->Key : "";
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
