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
	const std::string Asked = Line != nullptr ? Line : "";
	const bool bAgain = Asked == "tables" || Asked.compare(0, 7, "tables ") == 0;
	if (bAgain && Asked.size() > 7)
	{
		Row = Asked.substr(7);
	}
	if (Asked.compare(0, 7, "resume ") == 0)
	{
		const std::string Save = Asked.substr(7);
		const std::string Saved = Proto::RowOfSave(Save);
		if (!Saved.empty() && (World == nullptr || Saved != World->GameRulesRow))
		{
			// A save that doesn't open by its own row (damaged, or a row that has left the tables)
			// leaves the game in memory as it was.
			auto Other = std::make_unique<const Proto::FWorld>(Proto::LoadWorld(RepoRoot(), Saved));
			if (Other->Problems.empty())
			{
				auto Probe = std::make_unique<Proto::FGame>(*Other);
				if (Game == nullptr || Probe->Opens(Save))
				{
					Game = std::move(Probe);
					World = std::move(Other);
					Row = Saved;
				}
			}
		}
	}
	if (Game == nullptr || bAgain)
	{
		Game.reset(); // it plays by the old ones
		World = std::make_unique<const Proto::FWorld>(Proto::LoadWorld(RepoRoot(), Row));
		Game = std::make_unique<Proto::FGame>(*World);
	}
	Answer = Game->Call(bAgain ? "rules" : Asked);
	return Answer.c_str();
}
