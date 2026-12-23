// Texts while you were out (docs/mobile-game.md, step 5). The page says when somebody is back
// after a real day away, and the game decides what was waiting.
//
// The page reads the phone's clock, which anybody can set, so what waits is worth nothing: an
// order that was coming today anyway, or a hello. One a game day, however often the page asks.

#include "Game.h"

namespace Proto
{
	void FGame::CameBack()
	{
		const int Day = EconomySim::DayOf(Now());
		if (R.Phase != EPhase::Awake || R.Economy.bEvicted || R.AwayDay == Day)
		{
			return; // nothing to say, and no toast to say it with
		}
		R.AwayDay = Day;
		Saved();

		EconomySim::FEvents Events;
		Log(SessionSim::CameBack(), Now(), 0); // before what it causes, so a replay sends the same text
		if (EconomySim::TextAhead(R.Economy, W.Setup(), Events))
		{
			Handle(Events);
			return;
		}
		Handle(Events);

		// Nobody was going to order. Somebody who has written before says hello, in turns.
		std::vector<std::string> Known;
		for (std::size_t Index = 0; Index < W.Setup().Customers.size(); ++Index)
		{
			if (EconomySim::KeepsInTouch(R.Economy, W.Setup(), static_cast<int>(Index)))
			{
				Known.push_back(W.Setup().Customers[Index].Name);
			}
		}
		if (!Known.empty())
		{
			Say(Known[static_cast<std::size_t>(Day) % Known.size()], "WhileOut", FMention{});
		}
	}
}
