// Automated tests for the settings rules, played on the real DT_Settings and
// DT_SettingOptions. Run them with: bash Tools/test-sim.sh

#include "EconomyData.h" // the table reader
#include "TestFramework.h"

#include "UI/SettingsModel.h"

#include <cstdlib>
#include <string>
#include <vector>

using namespace SettingsSim;

namespace
{
	template <typename TEnum, int Count>
	TEnum Named(const char* const (&Names)[Count], const std::string& Text, std::vector<std::string>& Problems)
	{
		for (int Index = 0; Index < Count; ++Index)
		{
			if (Text == Names[Index])
			{
				return static_cast<TEnum>(Index);
			}
		}
		Problems.push_back("the settings rules don't know '" + Text + "'");
		return static_cast<TEnum>(0);
	}

	struct FLoaded
	{
		FSetup Setup;
		std::vector<std::string> Problems;
	};

	FSetup Tables(int DemoVersion = 1)
	{
		static const FLoaded Loaded = []
		{
			FLoaded Out;
			const char* Root = std::getenv("SIM_REPO_ROOT");
			const std::string Data = std::string(Root ? Root : ".") + "/Data";
			const SimTest::FTableReader Settings = SimTest::OpenTable(Data, "UI/DT_Settings.csv", Out.Problems);
			for (const std::vector<std::string>& Row : Settings.Table.Rows)
			{
				FSetting Setting;
				Setting.Name = Row[0];
				Setting.Version = Settings.Whole(Row, "Version");
				Setting.Tab = Named<ETab>(TabNames, Settings.Text(Row, "Tab"), Out.Problems);
				Setting.Kind = Named<EKind>(KindNames, Settings.Text(Row, "Kind"), Out.Problems);
				Setting.Min = Settings.Number(Row, "MinValue");
				Setting.Max = Settings.Number(Row, "MaxValue");
				Setting.Step = Settings.Number(Row, "Step");
				Setting.Default = Settings.Text(Row, "DefaultValue");
				Setting.Unit = Named<EUnit>(UnitNames, Settings.Text(Row, "Unit"), Out.Problems);
				Setting.Store = Named<EStore>(StoreNames, Settings.Text(Row, "Store"), Out.Problems);
				Out.Setup.Settings.push_back(Setting);
			}
			const SimTest::FTableReader Options = SimTest::OpenTable(Data, "UI/DT_SettingOptions.csv", Out.Problems);
			for (const std::vector<std::string>& Row : Options.Table.Rows)
			{
				Out.Setup.Options.push_back({ Options.Text(Row, "Setting"), Options.Text(Row, "Value"), Options.Whole(Row, "Version") });
			}
			return Out;
		}();
		for (const std::string& Problem : Loaded.Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		FSetup Setup = Loaded.Setup;
		Setup.DemoVersion = DemoVersion;
		return Setup;
	}
}

SIM_TEST("Settings: a new player gets every default in the table")
{
	const FSetup Setup = Tables(6);
	const FValues Nothing;
	EXPECT_GE(Setup.Settings.size(), 20u, "rows read from DT_Settings");
	for (const FSetting& Setting : Setup.Settings)
	{
		// A default the rules would not accept would show up here as something else.
		EXPECT_TRUE(Get(Setup, Nothing, Setting.Name) == Setting.Default,
			Setting.Name + " reads as '" + Get(Setup, Nothing, Setting.Name) + "', not its default " + Setting.Default);
	}
	EXPECT_TRUE(Get(Setup, Nothing, "NoSuchSetting").empty(), "a setting the table doesn't have has no value");
}

SIM_TEST("Settings: a saved value that no longer fits gives way, and stays in the save")
{
	const FSetup Setup = Tables();
	const FValues Saved = {
		{ "FieldOfView", "500" }, { "LookSpeed", "-2" }, { "MasterVolume", "47" }, { "CuesVolume", "loud" },
		{ "EffectsVolume", "" }, { "InvertLook", "yes" }, { "HoldToUse", "Sometimes" }, { "Resolution", "" },
	};
	const FValues Before = Saved;
	EXPECT_TRUE(Get(Setup, Saved, "FieldOfView") == "110", "past the top is the top");
	EXPECT_TRUE(Get(Setup, Saved, "LookSpeed") == "0.1", "below the bottom is the bottom");
	EXPECT_TRUE(Get(Setup, Saved, "MasterVolume") == "45", "between two steps is the nearer one");
	EXPECT_TRUE(Get(Setup, Saved, "CuesVolume") == "100", "not a number is the default");
	EXPECT_TRUE(Get(Setup, Saved, "EffectsVolume") == "100", "an empty value is the default");
	EXPECT_TRUE(Get(Setup, Saved, "InvertLook") == "False", "a switch takes only True or False");
	EXPECT_TRUE(Get(Setup, Saved, "HoldToUse") == "Hold", "an answer that isn't offered is the default");
	EXPECT_TRUE(Get(Setup, Saved, "Resolution") == "Native", "an empty resolution is the default");
	EXPECT_TRUE(Saved == Before, "reading changes nothing");
}

SIM_TEST("Settings: rows and answers from a later version don't count yet")
{
	const FSetup One = Tables(1);
	const FSetup Six = Tables(6);
	const FValues Saved = { { "FrameLimit", "40" }, { "VoicesVolume", "20" } };
	EXPECT_TRUE(!IsShown(One, "VoicesVolume"), "no voices slider in version one");
	EXPECT_TRUE(IsShown(Six, "VoicesVolume"), "a voices slider by version six");
	EXPECT_TRUE(Get(One, Saved, "VoicesVolume") == "100", "a slider nobody can see can't turn anything down");
	EXPECT_TRUE(Get(Six, Saved, "VoicesVolume") == "20", "and counts once it arrives");
	EXPECT_TRUE(Get(One, Saved, "FrameLimit") == "60", "40 isn't offered yet");
	EXPECT_TRUE(Get(Six, Saved, "FrameLimit") == "40", "and is in version six");
	EXPECT_TRUE(Choices(One, "FrameLimit").size() == 4u, "frame limits in version one");
	EXPECT_TRUE(Choices(Six, "FrameLimit").size() == 5u, "frame limits in version six");
}

SIM_TEST("Settings: only a value that fits can be set")
{
	const FSetup Setup = Tables();
	FValues Values;
	EXPECT_TRUE(Set(Setup, Values, "TextSize", "130"), "an offered answer");
	EXPECT_TRUE(!Set(Setup, Values, "TextSize", "200"), "an answer not offered");
	EXPECT_TRUE(Get(Setup, Values, "TextSize") == "130", "a refusal leaves it as it was");
	EXPECT_TRUE(Set(Setup, Values, "FieldOfView", "300") && Values["FieldOfView"] == "110", "a slider is kept inside its ends");
	EXPECT_TRUE(Set(Setup, Values, "LookSpeed", "1.26") && Values["LookSpeed"] == "1.3", "and on its steps");
	EXPECT_TRUE(!Set(Setup, Values, "LookSpeed", "nan"), "not a number");
	EXPECT_TRUE(!Set(Setup, Values, "NoSuchSetting", "1"), "no such setting");
	EXPECT_TRUE(!Set(Setup, Values, "VoicesVolume", "50"), "not in this version");
	EXPECT_TRUE(Values.size() == 3u, "only what was accepted is kept");
}

SIM_TEST("Settings: one press moves a slider a step and takes a choice round")
{
	const FSetup Setup = Tables();
	FValues Values;
	FTrial Trial;
	for (int Press = 0; Press < 7; ++Press)
	{
		Nudge(Setup, Values, Trial, "LookSpeed", 1, 0.0);
	}
	EXPECT_TRUE(Values["LookSpeed"] == "1.7", "seven steps of 0.1 from 1, without drifting: " + Values["LookSpeed"]);
	for (int Press = 0; Press < 40; ++Press)
	{
		Nudge(Setup, Values, Trial, "FieldOfView", 1, 0.0);
	}
	EXPECT_TRUE(Values["FieldOfView"] == "110", "a slider stops at its end");
	Nudge(Setup, Values, Trial, "TextSize", -1, 0.0);
	EXPECT_TRUE(Values["TextSize"] == "160", "left of the first answer is the last");
	Nudge(Setup, Values, Trial, "TextSize", 1, 0.0);
	EXPECT_TRUE(Values["TextSize"] == "100", "and round again");
	Nudge(Setup, Values, Trial, "InvertLook", 1, 0.0);
	EXPECT_TRUE(IsOn(Setup, Values, "InvertLook"), "a switch turns on");
	Nudge(Setup, Values, Trial, "InvertLook", 1, 0.0);
	EXPECT_TRUE(!IsOn(Setup, Values, "InvertLook"), "and off");
	EXPECT_TRUE(!Nudge(Setup, Values, Trial, "Resolution", 1, 0.0), "the PC's own list is moved by the screen");
}

SIM_TEST("Settings: a slider's number is written with its unit")
{
	const FSetup Setup = Tables();
	FValues Values;
	EXPECT_TRUE(NumberText(Setup, Values, "FieldOfView") == "90\xC2\xB0", NumberText(Setup, Values, "FieldOfView"));
	EXPECT_TRUE(NumberText(Setup, Values, "MasterVolume") == "100%", NumberText(Setup, Values, "MasterVolume"));
	EXPECT_TRUE(NumberText(Setup, Values, "LookSpeed") == "1.0\xC3\x97", NumberText(Setup, Values, "LookSpeed"));
	Set(Setup, Values, "LookSpeed", "2.5");
	EXPECT_TRUE(NumberText(Setup, Values, "LookSpeed") == "2.5\xC3\x97", NumberText(Setup, Values, "LookSpeed"));
	EXPECT_TRUE(NumberText(Setup, Values, "TextSize").empty(), "a choice has no number to write");
}

SIM_TEST("Settings: Defaults forgets one tab, and our save holds only what is ours")
{
	const FSetup Setup = Tables();
	FValues Values = { { "SomethingFromVersionSeven", "3" } };
	FTrial Trial;
	Set(Setup, Values, "TextSize", "160");
	Set(Setup, Values, "MasterVolume", "50");
	Set(Setup, Values, "VSync", "False");
	const FValues Ours = ForSettingsSave(Setup, Values);
	EXPECT_TRUE(Ours.count("VSync") == 0, "Unreal saves vsync itself");
	EXPECT_TRUE(Ours.size() == 3u, "ours, and what we don't know, go in our save");
	ResetTab(Setup, Values, Trial, ETab::Sound);
	EXPECT_TRUE(Get(Setup, Values, "MasterVolume") == "100", "the sound tab is back to its defaults");
	EXPECT_TRUE(Get(Setup, Values, "TextSize") == "160", "the other tabs are left alone");
	EXPECT_TRUE(Values.count("SomethingFromVersionSeven") == 1, "and so is what this build doesn't know");
}

SIM_TEST("Settings: a window change goes back by itself unless it's kept")
{
	const FSetup Setup = Tables();
	FValues Values;
	FTrial Trial;
	EXPECT_TRUE(!IsEnabled(Setup, Values, "Resolution"), "greyed out while Borderless");
	EXPECT_TRUE(Change(Setup, Values, Trial, "WindowMode", "Windowed", 100.0), "a new window mode");
	EXPECT_TRUE(IsEnabled(Setup, Values, "Resolution"), "a window has a resolution to pick");
	EXPECT_TRUE(Change(Setup, Values, Trial, "Resolution", "1280x720", 105.0), "a new resolution");
	EXPECT_TRUE(!Tick(Values, Trial, 114.9), "the countdown starts again with each change");
	EXPECT_TRUE(Tick(Values, Trial, 115.0), "ten seconds with no answer");
	EXPECT_TRUE(Values.empty(), "both are back as they were before the first change");
	EXPECT_TRUE(!Trial.bActive, "and the question is gone");

	Change(Setup, Values, Trial, "WindowMode", "Windowed", 200.0);
	Keep(Trial);
	EXPECT_TRUE(!Tick(Values, Trial, 300.0) && Get(Setup, Values, "WindowMode") == "Windowed", "a kept change stays");
	Change(Setup, Values, Trial, "WindowMode", "Fullscreen", 300.0);
	Undo(Values, Trial);
	EXPECT_TRUE(Get(Setup, Values, "WindowMode") == "Windowed", "undo goes back to the last one kept");
	Change(Setup, Values, Trial, "TextSize", "130", 400.0);
	EXPECT_TRUE(!Trial.bActive, "nothing else is asked about");
	Change(Setup, Values, Trial, "WindowMode", "Fullscreen", 400.0);
	ResetTab(Setup, Values, Trial, ETab::Display);
	EXPECT_TRUE(!Tick(Values, Trial, 500.0) && Get(Setup, Values, "WindowMode") == "Borderless", "Defaults drops the question");
}

SIM_TEST("Settings: holding stops when the button comes up")
{
	const FSetup Setup = Tables();
	const FValues Values;
	FHold Hold;
	EXPECT_TRUE(Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 0.0) == EHoldResult::Started && Hold.bUsing, "down starts, even a safety hold");
	EXPECT_TRUE(Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 0.1) == EHoldResult::Nothing, "it's already going");
	EXPECT_TRUE(Release(Setup, Values, Hold) == EHoldResult::Stopped && !Hold.bUsing, "up stops");
	Press(Setup, Values, Hold, "Pot", EHoldKind::Long, 1.0);
	EXPECT_TRUE(LetGo(Hold) == EHoldResult::Stopped && !Hold.bUsing, "looking away stops too");
	EXPECT_TRUE(LetGo(Hold) == EHoldResult::Nothing, "nothing left to stop");
}

SIM_TEST("Settings: press on and off starts a pour with one press and stops it with the next")
{
	const FSetup Setup = Tables();
	const FValues Values = { { "HoldToUse", "Toggle" } };
	FHold Hold;
	EXPECT_TRUE(Press(Setup, Values, Hold, "Pot", EHoldKind::Long, 0.0) == EHoldResult::Started, "one press starts");
	EXPECT_TRUE(Release(Setup, Values, Hold) == EHoldResult::Nothing && Hold.bUsing, "letting the button up changes nothing");
	EXPECT_TRUE(Press(Setup, Values, Hold, "Pot", EHoldKind::Long, 5.0) == EHoldResult::Stopped && !Hold.bUsing, "the next stops");
	Press(Setup, Values, Hold, "Pot", EHoldKind::Long, 6.0);
	EXPECT_TRUE(LetGo(Hold) == EHoldResult::Stopped && !Hold.bUsing, "walking off stops it, so nobody floods a pot");
}

SIM_TEST("Settings: press on and off asks for a second press to seal or sleep")
{
	const FSetup Setup = Tables();
	const FValues Values = { { "HoldToUse", "Toggle" } };
	FHold Hold;
	EXPECT_TRUE(Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 10.0) == EHoldResult::Armed && !Hold.bUsing, "the first press only asks");
	EXPECT_TRUE(IsArmed(Hold, 12.9) && !IsArmed(Hold, 13.0), "for three seconds");
	EXPECT_TRUE(Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 13.0) == EHoldResult::Armed, "too late asks again");
	EXPECT_TRUE(Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 14.0) == EHoldResult::Confirmed, "in time does it");
	EXPECT_TRUE(Hold.bUsing && !IsArmed(Hold, 14.0), "and the server is told until it's done");
	LetGo(Hold);
	Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 20.0);
	EXPECT_TRUE(LetGo(Hold) == EHoldResult::Nothing && !IsArmed(Hold, 20.0), "looking away takes the question back");
	EXPECT_TRUE(Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 21.0) == EHoldResult::Armed, "so the next press asks again");
}

SIM_TEST("Settings: speech always shows, sounds only with sound captions on")
{
	const FSetup Setup = Tables();
	FValues Values;
	EXPECT_TRUE(ShowsCaption(Setup, Values, true), "speech, with captions off");
	EXPECT_TRUE(!ShowsCaption(Setup, Values, false), "no sounds with captions off");
	Set(Setup, Values, "SoundCaptions", "True");
	EXPECT_TRUE(ShowsCaption(Setup, Values, true) && ShowsCaption(Setup, Values, false), "both with captions on");
}

SIM_TEST("Settings: a caption stays long enough to read")
{
	const FSetup Setup = Tables();
	FValues Values;
	const std::string Line(90, 'a');
	EXPECT_NEAR(CaptionSeconds(Setup, Values, Line, true), 7.0, 0.001, "a second, and one per 15 characters");
	EXPECT_NEAR(CaptionSeconds(Setup, Values, "Caf\xC3\xA9 ol\xC3\xA9!\xE2\x80\xA6", true), 1.0 + 10.0 / 15.0, 0.001, "characters, not bytes");
	EXPECT_NEAR(CaptionSeconds(Setup, Values, "[Phone buzzes]", false), 2.6, 0.001, "a sound");
	Set(Setup, Values, "CaptionTime", "200");
	EXPECT_NEAR(CaptionSeconds(Setup, Values, Line, true), 14.0, 0.001, "twice as long at Longest");
	EXPECT_NEAR(CaptionSeconds(Setup, Values, "[Phone buzzes]", false), 5.2, 0.001, "sounds too");
	EXPECT_NEAR(CaptionBoxOpacity(Setup, Values), 0.75, 0.001, "the box behind it");
}

SIM_TEST("Settings: text grows with Text size, and nothing small is left behind")
{
	const FSetup One = Tables(1);
	const FSetup Six = Tables(6);
	FValues Values;
	EXPECT_NEAR(TextPixels(One, Values, ETextRole::Small), 20.0, 0.001, "small at Normal");
	EXPECT_NEAR(TextPixels(One, Values, ETextRole::Title), 40.0, 0.001, "title at Normal");
	Set(One, Values, "TextSize", "160");
	EXPECT_NEAR(TextPixels(One, Values, ETextRole::Body), 38.4, 0.001, "Steam asks for 38");
	EXPECT_NEAR(TextPixels(One, Values, ETextRole::Small), 38.4, 0.001, "small joins body above Normal");
	EXPECT_NEAR(TextPixels(One, Values, ETextRole::Caption), 44.8, 0.001, "captions follow Text size until version six");
	Set(Six, Values, "CaptionSize", "130");
	EXPECT_NEAR(TextPixels(Six, Values, ETextRole::Caption), 36.4, 0.001, "caption size");
}

SIM_TEST("Settings: a first-time hint goes after three uses")
{
	const FSetup Setup = Tables();
	FValues Values;
	FHintsSeen Seen;
	for (int Use = 0; Use < 10; ++Use)
	{
		CountUse(Setup, Seen, "Water");
	}
	EXPECT_TRUE(Seen["Water"] == 3, "counting stops once it's learned");
	EXPECT_TRUE(ShowsHint(Setup, Values, Seen, "Water"), "Always shows it anyway");
	Set(Setup, Values, "InteractionHints", "FirstTime");
	EXPECT_TRUE(!ShowsHint(Setup, Values, Seen, "Water"), "learned");
	EXPECT_TRUE(ShowsHint(Setup, Values, Seen, "Seal"), "not learned");
	Set(Setup, Values, "InteractionHints", "Off");
	EXPECT_TRUE(!ShowsHint(Setup, Values, Seen, "Seal"), "off");
}

SIM_TEST("Settings: reduced camera movement cuts and holds still")
{
	const FSetup Setup = Tables();
	FValues Values;
	EXPECT_NEAR(CameraBlendSeconds(Setup, Values, 0.4), 0.4, 0.001, "full glides");
	EXPECT_TRUE(AllowsSwayAndShake(Setup, Values), "full sways");
	Set(Setup, Values, "CameraMovement", "Reduced");
	EXPECT_NEAR(CameraBlendSeconds(Setup, Values, 0.4), 0.0, 0.001, "reduced cuts");
	EXPECT_TRUE(!AllowsSwayAndShake(Setup, Values), "reduced holds still");
}

SIM_TEST("Settings: each volume group is its own slider under the one for everything")
{
	const FSetup Setup = Tables();
	FValues Values;
	EXPECT_NEAR(Volume(Setup, Values, EVolume::Cues), 1.0, 0.001, "full to begin with");
	Set(Setup, Values, "MasterVolume", "50");
	Set(Setup, Values, "EffectsVolume", "60");
	EXPECT_NEAR(Volume(Setup, Values, EVolume::Effects), 0.3, 0.001, "half of 60%");
	EXPECT_NEAR(Volume(Setup, Values, EVolume::Music), 0.5, 0.001, "music only follows Everything");
	EXPECT_NEAR(Volume(Setup, Values, EVolume::Voices), 0.5, 0.001, "no voices slider yet");
	Set(Setup, Values, "MasterVolume", "0");
	EXPECT_NEAR(Volume(Setup, Values, EVolume::Cues), 0.0, 0.001, "silence");
}

SIM_TEST("Settings: a window picked with the arrows is asked about too")
{
	const FSetup Setup = Tables();
	FValues Values;
	FTrial Trial;
	EXPECT_TRUE(Nudge(Setup, Values, Trial, "WindowMode", 1, 10.0) && Trial.bActive, "the question comes up");
	EXPECT_TRUE(Tick(Values, Trial, 20.0) && Get(Setup, Values, "WindowMode") == "Borderless", "and undoes it unanswered");
	EXPECT_TRUE(!Change(Setup, Values, Trial, "Resolution", "1280x720", 30.0) && !Trial.bActive, "a greyed out row can't be changed");
}

SIM_TEST("Settings: a new start shows what the PC is running")
{
	const FSetup Setup = Tables();
	const FValues Saved = { { "TextSize", "130" }, { "WindowMode", "Fullscreen" } };
	const FValues FromPc = { { "WindowMode", "Windowed" }, { "Resolution", "1280x720" }, { "MasterVolume", "5" } };
	FValues Values = Load(Setup, Saved, FromPc);
	EXPECT_TRUE(Get(Setup, Values, "WindowMode") == "Windowed", "Unreal knows the window, not our save");
	EXPECT_TRUE(Get(Setup, Values, "Resolution") == "1280x720", "and the resolution");
	EXPECT_TRUE(Get(Setup, Values, "TextSize") == "130", "ours comes from our save");
	EXPECT_TRUE(Get(Setup, Values, "MasterVolume") == "100", "the PC has no say in ours");
	FTrial Trial;
	Change(Setup, Values, Trial, "WindowMode", "Borderless", 0.0);
	Undo(Values, Trial);
	EXPECT_TRUE(Get(Setup, Values, "WindowMode") == "Windowed", "undo goes back to the real window");
}

SIM_TEST("Settings: a third press doesn't call off a confirmed seal")
{
	const FSetup Setup = Tables();
	const FValues Values = { { "HoldToUse", "Toggle" } };
	FHold Hold;
	Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 0.0);
	Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 0.5);
	EXPECT_TRUE(Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 0.8) == EHoldResult::Nothing && Hold.bUsing, "it carries on");
	LetGo(Hold);
	Press(Setup, Values, Hold, "Seal", EHoldKind::Safety, 1.0);
	EXPECT_TRUE(Press(Setup, Values, Hold, "Bed", EHoldKind::Safety, 1.5) == EHoldResult::Armed, "seal's question doesn't confirm sleep");
}

SIM_TEST("Settings: Defaults leaves alone what this version hides")
{
	const FSetup Setup = Tables();
	FValues Values = { { "VoicesVolume", "20" }, { "MasterVolume", "50" } };
	FTrial Trial;
	ResetTab(Setup, Values, Trial, ETab::Sound);
	EXPECT_TRUE(Values.count("VoicesVolume") == 1 && Values.count("MasterVolume") == 0, "a later version's slider keeps its value");
}

SIM_TEST("Settings: captions keep their size when they get a setting of their own")
{
	const FSetup Six = Tables(6);
	FValues Values = { { "TextSize", "160" } };
	EXPECT_TRUE(Get(Six, Values, "CaptionSize") == "160", "the row shows the size they were");
	EXPECT_NEAR(TextPixels(Six, Values, ETextRole::Caption), 44.8, 0.001, "and they stay it");
	Set(Six, Values, "CaptionSize", "100");
	EXPECT_NEAR(TextPixels(Six, Values, ETextRole::Caption), 28.0, 0.001, "until picked");
}
