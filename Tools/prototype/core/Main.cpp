// The one door into the game, for the browser and for the terminal alike. See Main.h.

#include "Main.h"

#include "Game.h"

#include <cstdlib>
#include <memory>
#include <string>
#include <utility>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace
{
	// The folder that holds Data/ and Tools/, found the way the simulation's tests find it.
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment != nullptr ? FromEnvironment : ".";
	}
}

extern "C" EMSCRIPTEN_KEEPALIVE const char* proto_call(const char* Line)
{
	// Loaded on the first call and kept. "tables" loads them again, for a run whose numbers the
	// page has just changed in its own copy, and answers as "rules" does. The game that was
	// going on by the old numbers is over. "tables <row>" plays by that row of DT_GameRules from
	// then on, and "resume" loads the row its save was played by.
	static std::unique_ptr<const Proto::FWorld> World;
	static std::unique_ptr<Proto::FGame> Game;
	static std::string Answer;
	static std::string Row = Proto::DefaultGameRulesRow;
	std::string Asked = Line != nullptr ? Line : "";
	const auto Load = [](const std::string& Preset)
	{
		return std::make_unique<const Proto::FWorld>(Proto::LoadWorld(RepoRoot(), Preset));
	};
	const auto PlayBy = [](std::unique_ptr<const Proto::FWorld> Other, std::unique_ptr<Proto::FGame> With, const std::string& Preset)
	{
		Game = std::move(With); // the old game goes first: it points into the old world
		World = std::move(Other);
		Row = Preset;
	};

	if (Asked == "tables" || Asked.compare(0, 7, "tables ") == 0)
	{
		const std::string Wanted = Asked.size() > 7 ? Asked.substr(7) : Row;
		auto Other = Load(Wanted);
		auto With = std::make_unique<Proto::FGame>(*Other);
		if (!Other->Problems.empty() && Game != nullptr)
		{
			// Tables that don't load (a row that isn't there) leave the game that is on as it was.
			Answer = With->Call("rules"); // says what is wrong
			return Answer.c_str();
		}
		PlayBy(std::move(Other), std::move(With), Wanted);
		Asked = "rules";
	}
	else if (Asked.compare(0, 7, "resume ") == 0)
	{
		const std::string Save = Asked.substr(7);
		const std::string Saved = Proto::RowOfSave(Save);
		if (!Saved.empty() && (World == nullptr || Saved != World->GameRulesRow))
		{
			auto Other = Load(Saved);
			if (!Other->Problems.empty())
			{
				// Its row has left the tables, so it can't be played as it was: refused, like a damaged save.
				Asked = "resume !";
			}
			else
			{
				// Only a save that opens takes over: a damaged one leaves the game in memory as it was.
				auto With = std::make_unique<Proto::FGame>(*Other);
				if (Game == nullptr || With->Opens(Save))
				{
					PlayBy(std::move(Other), std::move(With), Saved);
				}
			}
		}
	}
	if (Game == nullptr)
	{
		auto Other = Load(Row);
		auto With = std::make_unique<Proto::FGame>(*Other);
		PlayBy(std::move(Other), std::move(With), Row);
	}
	Answer = Game->Call(Asked);
	return Answer.c_str();
}
