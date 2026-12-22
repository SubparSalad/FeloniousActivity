// The one door into the game, for the browser and for the terminal alike. See Main.h.

#include "Main.h"

#include "Game.h"

#include <cstdlib>
#include <memory>
#include <string>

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
	// going on by the old numbers is over.
	static std::unique_ptr<const Proto::FWorld> World;
	static std::unique_ptr<Proto::FGame> Game;
	static std::string Answer;
	const std::string Asked = Line != nullptr ? Line : "";
	const bool bAgain = Asked == "tables";
	if (Game == nullptr || bAgain)
	{
		Game.reset(); // it plays by the old ones
		World = std::make_unique<const Proto::FWorld>(Proto::LoadWorld(RepoRoot()));
		Game = std::make_unique<Proto::FGame>(*World);
	}
	Answer = Game->Call(bAgain ? "rules" : Asked);
	return Answer.c_str();
}
