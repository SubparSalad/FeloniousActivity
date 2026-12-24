// Texts while you were out (docs/browser/mobile-game.md, step 5). The page says when somebody is back
// after a real day away, and the game decides what was waiting.
//
// The page reads the phone's clock, which anybody can set, so what waits is worth nothing: an
// order that was coming today anyway, or a hello. One a game day, however often the page asks.

#include "Game.h"

#include <algorithm>

namespace Proto
{
	void FGame::CameBack()
	{
		const int Day = EconomySim::DayOf(Now());
		if (R.Phase != EPhase::Awake || R.Economy.bEvicted || R.AwayDay == Day || EconomySim::HourOf(Now()) < W.Setup().Rules.WakeUpHour)
		{
			return; // nothing to say, and no toast to say it with. Before waking, the day's text waits
		}
		EconomySim::FEvents Events;
		const bool bSent = EconomySim::TextAhead(R.Economy, W.Setup(), Events);

		// Nobody was going to order. Somebody who has written before says hello, in turns.
		std::vector<std::string> Known;
		for (std::size_t Index = 0; !bSent && Index < W.Setup().Customers.size(); ++Index)
		{
			const std::string& Name = W.Setup().Customers[Index].Name;
			const bool bHasLines = std::any_of(W.Barks.begin(), W.Barks.end(),
				[&Name](const FBarkRow& Row) { return Row.Speaker == Name && Row.Situation == "WhileOut"; });
			if (bHasLines && EconomySim::KeepsInTouch(R.Economy, W.Setup(), static_cast<int>(Index)))
			{
				Known.push_back(Name);
			}
		}
		if (!bSent && Known.empty() && Events.empty())
		{
			return; // nobody to hear from: the day's text is still to come
		}

		R.AwayDay = Day;
		Log(SessionSim::CameBack(), Now(), 0); // before what it causes, so a replay sends the same text
		Handle(Events);
		if (!bSent && !Known.empty())
		{
			Say(Known[static_cast<std::size_t>(Day) % Known.size()], "WhileOut", FMention{});
		}
		Saved();
	}
}
