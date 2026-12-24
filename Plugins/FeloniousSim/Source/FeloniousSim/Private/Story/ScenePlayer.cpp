// The scripted conversations. See ScenePlayer.h.

#include "Story/ScenePlayer.h"

#include <algorithm>

namespace StorySim
{
	namespace
	{
		bool Contains(const std::vector<std::string>& Names, std::string_view Name)
		{
			return std::find(Names.begin(), Names.end(), Name) != Names.end();
		}

		template <typename TStory>
		auto FindRunning(TStory& Story, int Conversation)
		{
			return std::find_if(Story.Running.begin(), Story.Running.end(), [Conversation](const FRunningScene& Running) { return Running.Id == Conversation; });
		}
	}

	bool FSceneLine::HasChoices() const
	{
		return std::any_of(Choices.begin(), Choices.end(), [](const FSceneChoice& Choice) { return !Choice.Text.empty(); });
	}

	FSceneBook::FSceneBook(const std::vector<FSceneLine>& All, int DemoVersion, std::vector<std::string> VisitScenes)
		: Visits(std::move(VisitScenes))
	{
		std::copy_if(All.begin(), All.end(), std::back_inserter(Lines), [DemoVersion](const FSceneLine& Line) { return Line.Version <= DemoVersion; });
	}

	const FSceneLine* FSceneBook::Find(std::string_view Row) const
	{
		const auto Found = std::find_if(Lines.begin(), Lines.end(), [Row](const FSceneLine& Line) { return Line.Row == Row; });
		return Found == Lines.end() ? nullptr : &*Found;
	}

	const FSceneLine* FSceneBook::FirstOf(std::string_view Scene) const
	{
		const auto Found = std::find_if(Lines.begin(), Lines.end(), [Scene](const FSceneLine& Line) { return Line.Scene == Scene; });
		return Found == Lines.end() ? nullptr : &*Found;
	}

	bool FSceneBook::CanStart(const FStoryState& Story, std::string_view Scene, const FHasFlag& HasFlag) const
	{
		const FSceneLine* First = FirstOf(Scene);
		if (First == nullptr || Contains(Story.Played, Scene))
		{
			return false;
		}
		return First->OnlyIf.empty() || Contains(Story.Flags, First->OnlyIf) || (HasFlag && HasFlag(First->OnlyIf));
	}

	int FSceneBook::Open(FStoryState& Story, const std::vector<const FSceneLine*>& Firsts) const
	{
		if (Firsts.empty())
		{
			return 0;
		}
		FRunningScene Running;
		Running.Id = ++Story.ScenesStarted;
		Running.Row = Firsts.front()->Row;
		for (const FSceneLine* First : Firsts)
		{
			Story.Played.push_back(First->Scene);
			if (First != Firsts.front())
			{
				Running.Then.push_back(First->Scene);
			}
		}
		Story.Running.push_back(Running);
		return Running.Id;
	}

	int FSceneBook::Start(FStoryState& Story, std::string_view Scene, const FHasFlag& HasFlag) const
	{
		return CanStart(Story, Scene, HasFlag) ? Open(Story, { FirstOf(Scene) }) : 0;
	}

	int FSceneBook::OnEvent(FStoryState& Story, std::string_view Event, int Day, const FHasFlag& HasFlag) const
	{
		// Every OnlyIf is read now, before any of these scenes plays a line.
		std::vector<const FSceneLine*> Firsts;
		for (const FSceneLine& Line : Lines)
		{
			// StartsOn is on a scene's first row only.
			if (!Line.StartsOn.empty() && Line.StartsOn == Event && Line.Day <= Day && !Contains(Visits, Line.Scene) && CanStart(Story, Line.Scene, HasFlag))
			{
				Firsts.push_back(&Line);
			}
		}
		return Open(Story, Firsts);
	}

	const FSceneLine* FSceneBook::Peek(const FStoryState& Story, int Conversation) const
	{
		const auto Running = FindRunning(Story, Conversation);
		if (Running == Story.Running.end())
		{
			return nullptr;
		}
		FRunningScene Copy = *Running;
		const FSceneLine* Line = Find(Copy.Row);
		// A row the tables no longer have: what Step would play instead.
		return Line != nullptr ? Line : MoveOn(Copy, "") ? Find(Copy.Row) : nullptr;
	}

	bool FSceneBook::MoveOn(FRunningScene& Running, const std::string& NextRow) const
	{
		Running.bAwaitingAnswer = false;
		if (!NextRow.empty() && Find(NextRow) != nullptr)
		{
			Running.Row = NextRow;
			return true;
		}
		while (!Running.Then.empty())
		{
			const FSceneLine* First = FirstOf(Running.Then.front());
			Running.Then.erase(Running.Then.begin());
			if (First != nullptr)
			{
				Running.Row = First->Row;
				return true;
			}
		}
		return false;
	}

	const FSceneLine* FSceneBook::Step(FStoryState& Story, int Conversation) const
	{
		const auto Running = FindRunning(Story, Conversation);
		if (Running == Story.Running.end())
		{
			return nullptr;
		}
		const FSceneLine* Line = Find(Running->Row);
		if (Line != nullptr && Running->bAwaitingAnswer)
		{
			if (Line->HasChoices())
			{
				return nullptr;
			}
			// The choices left the table since this was saved: go on.
			if (!MoveOn(*Running, Line->Next))
			{
				Story.Running.erase(Running);
				return nullptr;
			}
			Line = Find(Running->Row);
		}
		if (Line == nullptr)
		{
			if (!MoveOn(*Running, ""))
			{
				Story.Running.erase(Running);
				return nullptr;
			}
			Line = Find(Running->Row);
		}

		if (!Line->Event.empty() && !Contains(Story.Flags, Line->Event))
		{
			Story.Flags.push_back(Line->Event);
		}
		if (Line->HasChoices())
		{
			Running->bAwaitingAnswer = true;
		}
		else if (!MoveOn(*Running, Line->Next))
		{
			Story.Running.erase(Running);
		}
		return Line;
	}

	bool FSceneBook::Choose(FStoryState& Story, int Conversation, int Choice) const
	{
		const auto Running = FindRunning(Story, Conversation);
		if (Running == Story.Running.end() || !Running->bAwaitingAnswer || Choice < 0 || Choice >= ChoiceCount)
		{
			return false;
		}
		const FSceneLine* Line = Find(Running->Row);
		if (Line == nullptr || Line->Choices[static_cast<std::size_t>(Choice)].Text.empty())
		{
			return false;
		}
		if (!MoveOn(*Running, Line->Choices[static_cast<std::size_t>(Choice)].Next))
		{
			Story.Running.erase(Running);
		}
		return true;
	}
}
