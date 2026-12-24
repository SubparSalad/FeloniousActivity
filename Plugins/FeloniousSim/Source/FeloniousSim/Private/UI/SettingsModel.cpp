#include "UI/SettingsModel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace SettingsSim
{
	namespace
	{
		// The rows these rules treat by name.
		constexpr const char* WindowMode = "WindowMode";
		constexpr const char* Resolution = "Resolution";

		// Reads "-1", "0.1" or "130". Written out so the computer's language settings, which can
		// make the decimal point a comma, never change what a save means.
		bool ReadNumber(const std::string& Text, double& Out)
		{
			const std::size_t Start = !Text.empty() && Text[0] == '-' ? 1 : 0;
			double Value = 0.0;
			double Place = 1.0;
			bool bPoint = false;
			bool bDigit = false;
			for (std::size_t Index = Start; Index < Text.size(); ++Index)
			{
				const char Letter = Text[Index];
				if (Letter == '.' && !bPoint)
				{
					bPoint = true;
				}
				else if (Letter >= '0' && Letter <= '9')
				{
					bDigit = true;
					Value = Value * 10.0 + static_cast<double>(Letter - '0');
					Place *= bPoint ? 10.0 : 1.0;
				}
				else
				{
					return false;
				}
			}
			Out = (Start == 1 ? -Value : Value) / Place;
			return bDigit && std::isfinite(Out);
		}

		// Up to three decimals, without the zeros at the end: "1", "1.3".
		std::string WriteNumber(double Value)
		{
			const long long Thousandths = std::llround(Value * 1000.0);
			const long long Size = Thousandths < 0 ? -Thousandths : Thousandths;
			std::string Text = (Thousandths < 0 ? "-" : "") + std::to_string(Size / 1000);
			if (Size % 1000 != 0)
			{
				std::string Decimals = std::to_string(1000 + Size % 1000).substr(1);
				Decimals.erase(Decimals.find_last_not_of('0') + 1);
				Text += "." + Decimals;
			}
			return Text;
		}

		double Stop(const FSetting& Setting, double Value)
		{
			Value = std::clamp(Value, Setting.Min, Setting.Max);
			if (Setting.Step > 0.0)
			{
				Value = Setting.Min + std::round((Value - Setting.Min) / Setting.Step) * Setting.Step;
			}
			return std::min(Value, Setting.Max);
		}

		// Whether the text is a value this setting can take, and how it's written if so.
		bool Accept(const FSetup& Setup, const FSetting& Setting, const std::string& Text, std::string& Out)
		{
			switch (Setting.Kind)
			{
			case EKind::Slider:
			{
				double Number = 0.0;
				if (!ReadNumber(Text, Number))
				{
					return false;
				}
				Out = WriteNumber(Stop(Setting, Number));
				return true;
			}
			case EKind::Switch:
				Out = Text;
				return Text == "True" || Text == "False";
			case EKind::Choice:
			{
				const std::vector<std::string> Offered = Choices(Setup, Setting.Name);
				Out = Text;
				return std::find(Offered.begin(), Offered.end(), Text) != Offered.end();
			}
			case EKind::ChoiceFromPC: // only the PC knows its list
				Out = Text;
				return !Text.empty();
			default: // a page holds no value
				return false;
			}
		}

		// A value of this row's, or the fallback when the table has no such row.
		double NumberOr(const FSetup& Setup, const FValues& Values, const char* Name, double Fallback)
		{
			return IsShown(Setup, Name) ? GetNumber(Setup, Values, Name) : Fallback;
		}

		bool IsToggle(const FSetup& Setup, const FValues& Values)
		{
			return Get(Setup, Values, "HoldToUse") == "Toggle";
		}

		bool NeedsKeeping(const std::string& Name)
		{
			return Name == WindowMode || Name == Resolution;
		}
	}

	const FSetting* Find(const FSetup& Setup, const std::string& Name)
	{
		for (const FSetting& Setting : Setup.Settings)
		{
			if (Setting.Name == Name)
			{
				return &Setting;
			}
		}
		return nullptr;
	}

	bool IsShown(const FSetup& Setup, const std::string& Name)
	{
		const FSetting* Setting = Find(Setup, Name);
		return Setting != nullptr && Setting->Version <= Setup.DemoVersion;
	}

	std::vector<std::string> Choices(const FSetup& Setup, const std::string& Name)
	{
		std::vector<std::string> Offered;
		for (const FOption& Option : Setup.Options)
		{
			if (Option.Setting == Name && Option.Version <= Setup.DemoVersion)
			{
				Offered.push_back(Option.Value);
			}
		}
		return Offered;
	}

	std::string Get(const FSetup& Setup, const FValues& Values, const std::string& Name)
	{
		const FSetting* Setting = Find(Setup, Name);
		if (Setting == nullptr)
		{
			return std::string();
		}
		const auto Saved = Values.find(Name);
		std::string Fits;
		if (Saved != Values.end() && IsShown(Setup, Name) && Accept(Setup, *Setting, Saved->second, Fits))
		{
			return Fits;
		}
		// Captions were Text size's until they got a row of their own, and stay so until it's picked.
		if (Name == "CaptionSize" && Accept(Setup, *Setting, Get(Setup, Values, "TextSize"), Fits))
		{
			return Fits;
		}
		return Setting->Default;
	}

	double GetNumber(const FSetup& Setup, const FValues& Values, const std::string& Name)
	{
		double Number = 0.0;
		return ReadNumber(Get(Setup, Values, Name), Number) ? Number : 0.0;
	}

	bool IsOn(const FSetup& Setup, const FValues& Values, const std::string& Name)
	{
		return Get(Setup, Values, Name) == "True";
	}

	bool Set(const FSetup& Setup, FValues& Values, const std::string& Name, const std::string& Value)
	{
		std::string Fits;
		if (!IsShown(Setup, Name) || !Accept(Setup, *Find(Setup, Name), Value, Fits))
		{
			return false;
		}
		Values[Name] = Fits;
		return true;
	}

	bool Nudge(const FSetup& Setup, FValues& Values, FTrial& Trial, const std::string& Name, int Direction, double NowSeconds)
	{
		if (!IsShown(Setup, Name) || Direction == 0)
		{
			return false;
		}
		const FSetting& Setting = *Find(Setup, Name);
		const int Way = Direction > 0 ? 1 : -1;
		if (Setting.Kind == EKind::Slider)
		{
			return Change(Setup, Values, Trial, Name, WriteNumber(GetNumber(Setup, Values, Name) + Way * Setting.Step), NowSeconds);
		}
		if (Setting.Kind == EKind::Switch)
		{
			return Change(Setup, Values, Trial, Name, IsOn(Setup, Values, Name) ? "False" : "True", NowSeconds);
		}
		if (Setting.Kind != EKind::Choice)
		{
			return false;
		}
		const std::vector<std::string> Offered = Choices(Setup, Name);
		if (Offered.empty())
		{
			return false;
		}
		const int Count = static_cast<int>(Offered.size());
		const int Now = static_cast<int>(std::find(Offered.begin(), Offered.end(), Get(Setup, Values, Name)) - Offered.begin());
		return Change(Setup, Values, Trial, Name, Offered[static_cast<std::size_t>((Now + Way + Count) % Count)], NowSeconds);
	}

	std::string NumberText(const FSetup& Setup, const FValues& Values, const std::string& Name)
	{
		const FSetting* Setting = Find(Setup, Name);
		if (Setting == nullptr || Setting->Kind != EKind::Slider)
		{
			return std::string();
		}
		std::string Number = Get(Setup, Values, Name);
		switch (Setting->Unit)
		{
		case EUnit::Percent:
			return Number + "%";
		case EUnit::Degrees:
			return Number + "\xC2\xB0"; // the degree sign
		case EUnit::Times:
			if (Number.find('.') == std::string::npos)
			{
				Number += ".0";
			}
			return Number + "\xC3\x97"; // the times sign
		default:
			return Number;
		}
	}

	FValues Load(const FSetup& Setup, const FValues& Saved, const FValues& FromPc)
	{
		FValues Values;
		const auto IsThePcs = [&Setup](const std::string& Name)
		{
			const FSetting* Setting = Find(Setup, Name);
			return Setting != nullptr && Setting->Store == EStore::GameUserSettings;
		};
		for (const auto& Entry : Saved)
		{
			if (!IsThePcs(Entry.first))
			{
				Values.insert(Entry);
			}
		}
		for (const auto& Entry : FromPc)
		{
			if (IsThePcs(Entry.first))
			{
				Set(Setup, Values, Entry.first, Entry.second);
			}
		}
		return Values;
	}

	bool IsEnabled(const FSetup& Setup, const FValues& Values, const std::string& Name)
	{
		return IsShown(Setup, Name) && !(Name == Resolution && Get(Setup, Values, WindowMode) == "Borderless");
	}

	FValues ForSettingsSave(const FSetup& Setup, const FValues& Values)
	{
		FValues Ours;
		for (const auto& Entry : Values)
		{
			const FSetting* Setting = Find(Setup, Entry.first);
			// A name this build doesn't know is a later build's, and is kept.
			if (Setting == nullptr || Setting->Store == EStore::SettingsSave)
			{
				Ours.insert(Entry);
			}
		}
		return Ours;
	}

	bool Change(const FSetup& Setup, FValues& Values, FTrial& Trial, const std::string& Name, const std::string& Value, double NowSeconds)
	{
		const FValues Before = Values;
		const std::string Was = Get(Setup, Values, Name);
		if (!IsEnabled(Setup, Values, Name) || !Set(Setup, Values, Name, Value))
		{
			return false;
		}
		if (!NeedsKeeping(Name) || Get(Setup, Values, Name) == Was)
		{
			return true;
		}
		if (!Trial.bActive)
		{
			Trial.Before.clear();
			for (const char* Window : { WindowMode, Resolution })
			{
				const auto Saved = Before.find(Window);
				if (Saved != Before.end())
				{
					Trial.Before.insert(*Saved);
				}
			}
			Trial.bActive = true;
		}
		Trial.UndoAt = NowSeconds + Setup.Tuning.KeepSettingsSeconds;
		return true;
	}

	void Keep(FTrial& Trial)
	{
		Trial = FTrial();
	}

	void Undo(FValues& Values, FTrial& Trial)
	{
		if (!Trial.bActive)
		{
			return;
		}
		for (const char* Window : { WindowMode, Resolution })
		{
			Values.erase(Window);
		}
		Values.insert(Trial.Before.begin(), Trial.Before.end());
		Trial = FTrial();
	}

	bool Tick(FValues& Values, FTrial& Trial, double NowSeconds)
	{
		if (!Trial.bActive || NowSeconds < Trial.UndoAt)
		{
			return false;
		}
		Undo(Values, Trial);
		return true;
	}

	void ResetTab(const FSetup& Setup, FValues& Values, FTrial& Trial, ETab Tab)
	{
		for (const FSetting& Setting : Setup.Settings)
		{
			// A row this version hides keeps what a later build saved for it.
			if (Setting.Tab == Tab && Setting.Version <= Setup.DemoVersion)
			{
				Values.erase(Setting.Name);
			}
		}
		if (Tab == ETab::Display)
		{
			Trial = FTrial();
		}
	}

	EHoldResult Press(const FSetup& Setup, const FValues& Values, FHold& Hold, const std::string& Target, EHoldKind Kind, double NowSeconds)
	{
		const bool bToggle = IsToggle(Setup, Values);
		if (Hold.Target != Target)
		{
			Hold = FHold(); // another thing: what was asked or used before is over
		}
		if (Hold.bUsing)
		{
			// A long hold stops on the next press. A confirmed seal or sleep is left to finish.
			return bToggle && Hold.Kind == EHoldKind::Long ? LetGo(Hold) : EHoldResult::Nothing;
		}
		Hold.Target = Target;
		Hold.Kind = Kind;
		if (bToggle && Kind == EHoldKind::Safety && !IsArmed(Hold, NowSeconds))
		{
			Hold.bArmed = true;
			Hold.ArmedUntil = NowSeconds + Setup.Tuning.ArmedSeconds;
			return EHoldResult::Armed;
		}
		const bool bSecondPress = Hold.bArmed && bToggle && Kind == EHoldKind::Safety;
		Hold.bArmed = false;
		Hold.bUsing = true;
		return bSecondPress ? EHoldResult::Confirmed : EHoldResult::Started;
	}

	EHoldResult Release(const FSetup& Setup, const FValues& Values, FHold& Hold)
	{
		return IsToggle(Setup, Values) ? EHoldResult::Nothing : LetGo(Hold);
	}

	EHoldResult LetGo(FHold& Hold)
	{
		const bool bWasUsing = Hold.bUsing;
		Hold = FHold();
		return bWasUsing ? EHoldResult::Stopped : EHoldResult::Nothing;
	}

	bool IsArmed(const FHold& Hold, double NowSeconds)
	{
		return Hold.bArmed && NowSeconds < Hold.ArmedUntil;
	}

	bool ShowsCaption(const FSetup& Setup, const FValues& Values, bool bSpeech)
	{
		return bSpeech || IsOn(Setup, Values, "SoundCaptions");
	}

	double CaptionSeconds(const FSetup& Setup, const FValues& Values, const std::string& Text, bool bSpeech)
	{
		double Seconds = Setup.Tuning.SoundCaptionSeconds;
		if (bSpeech)
		{
			// UTF-8: every byte but the follow-on ones starts a character.
			const auto Characters = std::count_if(Text.begin(), Text.end(),
				[](char Byte) { return (static_cast<unsigned char>(Byte) & 0xC0) != 0x80; });
			Seconds = Setup.Tuning.ReadBaseSeconds + static_cast<double>(Characters) / Setup.Tuning.ReadCharactersPerSecond;
		}
		return Seconds * NumberOr(Setup, Values, "CaptionTime", 100.0) / 100.0;
	}

	double CaptionBoxOpacity(const FSetup& Setup, const FValues& Values)
	{
		return NumberOr(Setup, Values, "CaptionBackground", 100.0) / 100.0;
	}

	double TextPixels(const FSetup& Setup, const FValues& Values, ETextRole Role)
	{
		const FTuning& Sizes = Setup.Tuning;
		double Percent = NumberOr(Setup, Values, "TextSize", 100.0);
		int Pixels = Sizes.BodyPixels;
		switch (Role)
		{
		case ETextRole::Small:
			Pixels = Percent > 100.0 ? Sizes.BodyPixels : Sizes.SmallPixels;
			break;
		case ETextRole::Caption:
			Pixels = Sizes.CaptionPixels;
			Percent = NumberOr(Setup, Values, "CaptionSize", Percent); // its own size once that row arrives
			break;
		case ETextRole::Title:
			Pixels = Sizes.TitlePixels;
			break;
		case ETextRole::Body:
			break;
		}
		return Pixels * Percent / 100.0;
	}

	bool ShowsHint(const FSetup& Setup, const FValues& Values, const FHintsSeen& Seen, const std::string& Action)
	{
		const std::string Mode = Get(Setup, Values, "InteractionHints");
		if (Mode != "FirstTime")
		{
			return Mode != "Off";
		}
		const auto Uses = Seen.find(Action);
		return Uses == Seen.end() || Uses->second < Setup.Tuning.HintLearnedAfter;
	}

	void CountUse(const FSetup& Setup, FHintsSeen& Seen, const std::string& Action)
	{
		int& Uses = Seen[Action];
		Uses = std::min(Uses + 1, Setup.Tuning.HintLearnedAfter);
	}

	double CameraBlendSeconds(const FSetup& Setup, const FValues& Values, double FullSeconds)
	{
		return AllowsSwayAndShake(Setup, Values) ? FullSeconds : 0.0;
	}

	bool AllowsSwayAndShake(const FSetup& Setup, const FValues& Values)
	{
		return Get(Setup, Values, "CameraMovement") != "Reduced";
	}

	double Volume(const FSetup& Setup, const FValues& Values, EVolume Group)
	{
		const char* Slider = "";
		switch (Group)
		{
		case EVolume::Music: Slider = "MusicVolume"; break;
		case EVolume::Background: Slider = "BackgroundVolume"; break;
		case EVolume::Effects: Slider = "EffectsVolume"; break;
		case EVolume::Cues: Slider = "CuesVolume"; break;
		case EVolume::Voices: Slider = "VoicesVolume"; break;
		}
		return NumberOr(Setup, Values, "MasterVolume", 100.0) * NumberOr(Setup, Values, Slider, 100.0) / 10000.0;
	}
}
