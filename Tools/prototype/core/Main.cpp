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
	// does. The game that was going on by the old numbers is over. "new <seed> <tester> phone"
	// starts a run by the newest rules at a phone's pace.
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
	const std::string Phone = " phone";
	const bool bResume = Asked.compare(0, Resume.size(), Resume) == 0;
	const bool bNew = Asked.compare(0, 4, "new ") == 0;
	const bool bPhone = bNew && Asked.size() > Phone.size() + 4 && Asked.compare(Asked.size() - Phone.size(), Phone.size(), Phone) == 0;
	const std::string Said = bPhone ? Asked.substr(0, Asked.size() - Phone.size()) : Asked;
	std::string Wanted = bResume ? Proto::FGame::PresetOf(Asked.substr(Resume.size()))
		: bNew ? (bPhone ? Proto::PhonePreset : Proto::NewRunPreset) : Preset;
	if (Wanted != Preset && std::find(std::begin(Proto::Presets), std::end(Proto::Presets), Wanted) != std::end(Proto::Presets))
	{
		// The run that was on stays on, unless this save opens or this new one starts.
		std::unique_ptr<Proto::FGame> Next = NewGame(Wanted);
		Answer = Next->Call(Said);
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
	Answer = Game->Call(bAgain ? "rules" : Said);
	return Answer.c_str();
}
