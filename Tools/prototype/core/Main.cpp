// The one door into the game, for the browser and for the terminal alike. See Main.h.

#include "Main.h"

#include "Game.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <map>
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
	// Loaded when a run first plays by them and kept, one for each preset: a new run plays by the
	// newest rules, and a save goes on by the ones it was started with. "tables" loads them again,
	// for a run whose numbers the page has just changed in its own copy, and answers as "rules"
	// does. The game that was going on by the old numbers is over.
	static std::map<std::string, std::unique_ptr<const Proto::FWorld>> Worlds;
	static std::unique_ptr<Proto::FGame> Game;
	static std::string Preset;
	static std::string Answer;
	const std::string Asked = Line != nullptr ? Line : "";
	const bool bAgain = Asked == "tables";
	const auto NewGame = [](const std::string& Row)
	{
		std::unique_ptr<const Proto::FWorld>& World = Worlds[Row];
		if (World == nullptr)
		{
			World = std::make_unique<const Proto::FWorld>(Proto::LoadWorld(RepoRoot(), Row));
		}
		return std::make_unique<Proto::FGame>(*World);
	};
	if (Game == nullptr || bAgain)
	{
		Game.reset(); // it plays by the old ones
		Worlds.clear();
		Preset = Proto::NewRunPreset;
		Game = NewGame(Preset);
	}

	const std::string Resume = "resume ";
	const bool bResume = Asked.compare(0, Resume.size(), Resume) == 0;
	std::string Wanted = bResume ? Proto::FGame::PresetOf(Asked.substr(Resume.size())) : Asked.compare(0, 4, "new ") == 0 ? Proto::NewRunPreset : Preset;
	if (bResume && Wanted != Preset && std::find(std::begin(Proto::Presets), std::end(Proto::Presets), Wanted) != std::end(Proto::Presets))
	{
		// The run that was on stays on, unless this save opens.
		std::unique_ptr<Proto::FGame> Next = NewGame(Wanted);
		Answer = Next->Call(Asked);
		if (Next->Playing())
		{
			Game = std::move(Next);
			Preset = Wanted;
		}
		else
		{
			Answer = Game->StaysOn(*Next);
		}
		return Answer.c_str();
	}
	if (!bResume && Wanted != Preset)
	{
		Game = NewGame(Wanted);
		Preset = Wanted;
	}
	Answer = Game->Call(bAgain ? "rules" : Asked);
	return Answer.c_str();
}
