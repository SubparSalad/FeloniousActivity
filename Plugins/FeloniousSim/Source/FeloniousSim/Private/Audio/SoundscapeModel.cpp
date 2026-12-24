#include "Audio/SoundscapeModel.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace AudioSim
{
	namespace
	{
		constexpr const char* RadioPlace = "Radio";
		constexpr const char* RoomPlace = "Room";
		constexpr const char* LampHumRow = "LampHum";
		constexpr const char* HallwayRow = "Hallway";
		constexpr const char* FanHumRow = "FanHum";
		constexpr const char* PoliceRadioRow = "PoliceRadio";
		constexpr int TopTension = 3; // where the score wins over the radio

		bool IsMusicThatRuns(const FSound& Sound)
		{
			return Sound.Group == EGroup::Music && Sound.Kind != EKind::Cue;
		}

		bool IsRadio(const FSound& Sound)
		{
			return Sound.Place == RadioPlace;
		}

		// Music that comes from nowhere.
		bool IsScore(const FSound& Sound)
		{
			return IsMusicThatRuns(Sound) && Sound.Place == RoomPlace;
		}
	}

	bool InHours(float Hour, float From, float To)
	{
		float Clock = std::fmod(Hour, 24.f);
		if (Clock < 0.f)
		{
			Clock += 24.f;
		}
		return From < To ? Clock >= From && Clock < To : Clock >= From || Clock < To;
	}

	bool IsUnder(std::string_view Event, std::string_view Name)
	{
		if (Name.empty() || Event.substr(0, Name.size()) != Name)
		{
			return false;
		}
		return Event.size() == Name.size() || Event[Name.size()] == '.';
	}

	const FCaption* FindCaption(const FSetup& Setup, std::string_view Name)
	{
		for (const FCaption& Caption : Setup.Captions)
		{
			if (Caption.Name == Name && Caption.Version <= Setup.DemoVersion)
			{
				return &Caption;
			}
		}
		return nullptr;
	}

	const FCaption* KnockFor(const FSetup& Setup, std::string_view Customer)
	{
		const FCaption* Own = FindCaption(Setup, "Knock_" + std::string(Customer));
		return Own != nullptr ? Own : FindCaption(Setup, "Knock_Generic");
	}

	const FCaption* PoliceKnockAt(const FSetup& Setup, float SecondsSinceKnock)
	{
		const FRules& Rules = Setup.Rules;
		if (!(SecondsSinceKnock >= 0.f && SecondsSinceKnock < Rules.KnockHideSeconds))
		{
			return nullptr;
		}
		if (SecondsSinceKnock >= Rules.KnockHideSeconds - Rules.KnockLastSeconds)
		{
			return FindCaption(Setup, "Knock_PoliceLast");
		}
		return FindCaption(Setup, SecondsSinceKnock >= Rules.KnockLouderAfterSeconds ? "Knock_PoliceLouder" : "Knock_Police");
	}

	bool FCaptionStack::Show(const FSetup& Setup, const FCaption& Caption, bool bSoundCaptionsOn, float TimeTimes, double Now)
	{
		if (!bSoundCaptionsOn)
		{
			return false;
		}
		Lines(Now); // drops what has run out
		for (const FLine& Line : Shown)
		{
			if (Line.Text == Caption.Caption)
			{
				return false;
			}
		}
		Shown.push_back({ Caption.Caption, Now + static_cast<double>(Setup.Rules.CaptionSeconds * TimeTimes) });
		const size_t Most = static_cast<size_t>(std::max(1.f, Setup.Rules.CaptionLines));
		while (Shown.size() > Most)
		{
			Shown.erase(Shown.begin());
		}
		return true;
	}

	std::vector<std::string> FCaptionStack::Lines(double Now)
	{
		Shown.erase(std::remove_if(Shown.begin(), Shown.end(), [Now](const FLine& Line) { return Line.Until <= Now; }), Shown.end());
		std::vector<std::string> Text;
		for (const FLine& Line : Shown)
		{
			Text.push_back(Line.Text);
		}
		return Text;
	}

	FSoundscape::FSoundscape(FSetup InSetup, std::uint32_t Seed)
		: Data(std::move(InSetup))
		, Rows(Data.Sounds.size())
		, Random(CraftSim::SeededRandom(Seed))
	{
	}

	bool FSoundscape::IsOn(std::string_view Event) const
	{
		return std::find(On.begin(), On.end(), Event) != On.end();
	}

	bool FSoundscape::Fits(const FSound& Sound, const FMoment& Moment) const
	{
		return InHours(Moment.Hour, Sound.FromHour, Sound.ToHour) && Allowed(Sound, Moment);
	}

	bool FSoundscape::Allowed(const FSound& Sound, const FMoment& Moment) const
	{
		return Sound.Version <= Data.DemoVersion
			&& (Sound.Weather == EWeather::Any || Sound.Weather == Moment.Weather)
			&& Moment.Tension >= Sound.MinTension && Moment.Tension <= Sound.MaxTension
			&& !(Sound.bNeedsPower && IsOn(PowerOutageEvent))
			&& !(Sound.Name == FanHumRow && !Moment.bFanOn);
	}

	// The row's volume with what is open, before anything silences it.
	float FSoundscape::Level(int Index, const FMoment& Moment) const
	{
		const FSound& Sound = Data.Sounds[static_cast<size_t>(Index)];
		float Volume = Sound.Volume * Rows[static_cast<size_t>(Index)].Times;
		if (Sound.Name == LampHumRow && Moment.bClosetOpen)
		{
			Volume *= Data.Rules.LampHumOpenTimes;
		}
		if (Sound.Name == HallwayRow && Moment.bFrontDoorOpen)
		{
			Volume *= Data.Rules.HallwayOpenTimes;
		}
		return std::clamp(Volume, 0.f, 1.f);
	}

	int FSoundscape::PickTake(int Index)
	{
		const int Takes = Data.Sounds[static_cast<size_t>(Index)].Takes;
		int& Last = Rows[static_cast<size_t>(Index)].LastTake;
		if (Takes <= 1)
		{
			return Last = 1;
		}
		// One of the others, so the same take never plays twice in a row.
		const int Choices = Last > 0 ? Takes - 1 : Takes;
		int Take = 1 + std::min(Choices - 1, static_cast<int>(CraftSim::NextUnit(Random) * static_cast<float>(Choices)));
		if (Last > 0 && Take >= Last)
		{
			++Take;
		}
		return Last = Take;
	}

	void FSoundscape::Step(const FMoment& Moment, double Now, std::vector<FLoopState>& OutLoops, std::vector<FPlay>& OutPlays)
	{
		OutLoops.clear();
		const int Count = static_cast<int>(Data.Sounds.size());

		// Whether nothing stops a sound from being heard right now, whatever the hour.
		const auto Free = [this, &Moment, Now](int Index)
		{
			const FSound& Sound = Data.Sounds[static_cast<size_t>(Index)];
			return !Moment.bQuiet && Allowed(Sound, Moment) && (Sound.StartsOn.empty() || IsOn(Sound.StartsOn))
				&& Now >= Rows[static_cast<size_t>(Index)].HushedUntil && !(IsMusicThatRuns(Sound) && Now < MusicQuietUntil);
		};
		// Whether it would be heard, or could start, if nothing else took its place.
		const auto Wanted = [this, &Moment, &Free](int Index)
		{
			const FSound& Sound = Data.Sounds[static_cast<size_t>(Index)];
			return InHours(Moment.Hour, Sound.FromHour, Sound.ToHour) && Free(Index);
		};

		// The score and the radio never play together. The radio wins, except at the top step.
		bool bRadio = false;
		bool bScore = false;
		for (int Index = 0; Index < Count; ++Index)
		{
			const FSound& Sound = Data.Sounds[static_cast<size_t>(Index)];
			if (Sound.Kind == EKind::Loop && Wanted(Index))
			{
				bRadio = bRadio || IsRadio(Sound);
				bScore = bScore || IsScore(Sound);
			}
		}
		const bool bScoreWins = bScore && Moment.Tension >= TopTension;

		for (int Index = 0; Index < Count; ++Index)
		{
			const FSound& Sound = Data.Sounds[static_cast<size_t>(Index)];
			FRow& Row = Rows[static_cast<size_t>(Index)];
			if (Sound.Version > Data.DemoVersion || Sound.Kind == EKind::Cue)
			{
				continue;
			}
			const bool bGivesWay = (IsRadio(Sound) && bScoreWins) || (IsScore(Sound) && bRadio && !bScoreWins);

			// A loop goes on while it's wanted. A piece of music that has started may finish past its
			// hours, but not under anything else that would stop it.
			const bool bMusicSpot = Sound.Kind == EKind::Spot && IsMusicThatRuns(Sound);
			if (Sound.Kind == EKind::Loop || bMusicSpot)
			{
				const bool bHeard = (bMusicSpot ? Free(Index) : Wanted(Index)) && !bGivesWay;
				float Fade = Sound.FadeSeconds;
				if (!bHeard && Sound.bNeedsPower && IsOn(PowerOutageEvent))
				{
					Fade = 0.f; // the power goes all at once
				}
				else if (!bHeard && (Moment.bQuiet || bGivesWay || Now < Row.HushedUntil || (IsMusicThatRuns(Sound) && Now < MusicQuietUntil)))
				{
					Fade = std::min(Fade, Data.Rules.HushFadeSeconds);
				}
				OutLoops.push_back({ Index, bHeard ? Level(Index, Moment) : 0.f, Fade });
			}
			if (Sound.Kind == EKind::Loop)
			{
				continue;
			}

			const float Gap = std::max(0.f, Sound.MaxGapSeconds - Sound.MinGapSeconds);
			if (Row.NextAt < 0.0)
			{
				Row.NextAt = Now + static_cast<double>(CraftSim::NextUnit(Random) * Sound.MaxGapSeconds);
				continue;
			}
			if (Now < Row.NextAt)
			{
				continue;
			}
			// Due. One that doesn't fit right now is skipped, not saved up.
			Row.NextAt = Now + static_cast<double>(Sound.MinGapSeconds + CraftSim::NextUnit(Random) * Gap);
			if (Wanted(Index) && !bGivesWay && !Moment.bCallerAtDoor)
			{
				OutPlays.push_back({ Index, PickTake(Index), Level(Index, Moment), 0.f });
			}
		}
	}

	void FSoundscape::Happened(std::string_view Event, const FMoment& Moment, double Now, std::vector<FPlay>& OutPlays)
	{
		if (Event == PowerOutageEvent && !IsOn(Event))
		{
			On.emplace_back(Event);
		}
		if (Event == PowerRestoredEvent)
		{
			Ended(PowerOutageEvent);
		}
		// No music while you hide from the police: you need to hear the hallway.
		if (Event == PoliceKnockEvent)
		{
			MusicQuietUntil = Now + static_cast<double>(Data.Rules.KnockHideSeconds);
		}
		for (int Index = 0; Index < static_cast<int>(Data.Sounds.size()); ++Index)
		{
			const FSound& Sound = Data.Sounds[static_cast<size_t>(Index)];
			if (IsUnder(Event, Sound.HushedBy))
			{
				Rows[static_cast<size_t>(Index)].HushedUntil = Now + static_cast<double>(Sound.HushSeconds);
			}
			if (Sound.Kind == EKind::Cue && Sound.StartsOn == Event && Fits(Sound, Moment))
			{
				const float Delay = Sound.Name == PoliceRadioRow ? Data.Rules.PoliceRadioDelaySeconds : 0.f;
				OutPlays.push_back({ Index, PickTake(Index), Level(Index, Moment), Delay });
			}
		}
	}

	void FSoundscape::Began(std::string_view Event, const FMoment& Moment, double Now, std::vector<FPlay>& OutPlays)
	{
		const auto StartsStation = [this](std::string_view Name)
		{
			return std::any_of(Data.Sounds.begin(), Data.Sounds.end(),
				[Name](const FSound& Sound) { return IsRadio(Sound) && Sound.StartsOn == Name; });
		};
		if (StartsStation(Event))
		{
			On.erase(std::remove_if(On.begin(), On.end(), StartsStation), On.end());
		}
		if (!IsOn(Event))
		{
			On.emplace_back(Event);
		}
		Happened(Event, Moment, Now, OutPlays);
	}

	void FSoundscape::Ended(std::string_view Event)
	{
		On.erase(std::remove(On.begin(), On.end(), Event), On.end());
		if (Event == PoliceKnockEvent)
		{
			MusicQuietUntil = 0.0; // the door was answered, so the hiding is over
		}
	}

	void FSoundscape::Scale(std::string_view Row, float Times)
	{
		for (size_t Index = 0; Index < Data.Sounds.size(); ++Index)
		{
			if (Data.Sounds[Index].Name == Row)
			{
				Rows[Index].Times = Times > 0.f ? Times : 0.f;
			}
		}
	}
}
