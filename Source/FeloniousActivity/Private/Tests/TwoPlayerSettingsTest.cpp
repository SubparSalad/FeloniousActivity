// The two-player test's settings part: a menu never stops the other player's room, and one player's settings change
// nothing for the other. `bash Tools/two-player-test.sh` runs it with the rest and starts the host with
// -TwoPlayerSettings, which opens the host's pause menu before anybody joins, so the room stands still until the
// second player comes in. The host also writes its own text size to its log, and the script checks it never moved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Pause/PauseUserComponent.h"
#include "UI/PlayerSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogSettingsTest, Log, All);

namespace TwoPlayerSettings
{
	UWorld* WorldAs(ENetMode Mode)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World() && Context.World()->GetNetMode() == Mode)
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	// The host's part, every second.
	bool TickHost(float)
	{
		UWorld* World = FParse::Param(FCommandLine::Get(), TEXT("TwoPlayerSettings")) ? WorldAs(NM_ListenServer) : nullptr;
		APlayerController* Host = World ? World->GetFirstPlayerController() : nullptr;
		if (!Host || !Host->GetPawn() || !World->GetGameState())
		{
			return true;
		}
		static bool bOpened = false;
		if (!bOpened)
		{
			bOpened = true;
			UPlayerSettings::Get(World)->Change(TEXT("TextSize"), TEXT("130"));
			UPauseUserComponent::Open(Host);
		}
		UE_LOG(LogSettingsTest, Log, TEXT("host text %s, menu %s, room %s, players %d"), *UPlayerSettings::Get(World)->ValueOf(TEXT("TextSize")),
			UPauseUserComponent::IsOpenFor(Host) ? TEXT("up") : TEXT("closed"),
			UGameplayStatics::IsGamePaused(World) ? TEXT("stopped") : TEXT("running"), World->GetGameState()->PlayerArray.Num());
		return true;
	}

	const FTSTicker::FDelegateHandle Ticking = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&TickHost), 1.f);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTwoPlayerSettingsTest, "FeloniousActivity.TwoPlayer.Settings",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTwoPlayerSettingsTest::RunTest(const FString&)
{
	struct FSeen
	{
		double Since = FPlatformTime::Seconds();
		double ServerTime = 0.0;
		bool bOpened = false;
	};
	const TSharedRef<FSeen> Seen = MakeShared<FSeen>();

	TFunction<bool()> Run = [this, Seen]
	{
		UWorld* World = TwoPlayerSettings::WorldAs(NM_Client);
		APlayerController* Guest = World ? World->GetFirstPlayerController() : nullptr;
		const AGameStateBase* Game = World ? World->GetGameState() : nullptr;
		if (!Guest || !Guest->GetPawn() || !Game)
		{
			if (FPlatformTime::Seconds() - Seen->Since < 180.0)
			{
				return false;
			}
			AddError(TEXT("the second player never got into the room"));
			return true;
		}
		if (!Seen->bOpened)
		{
			Seen->bOpened = true;
			Seen->Since = FPlatformTime::Seconds();
			Seen->ServerTime = Game->GetServerWorldTimeSeconds();
			TestNull(TEXT("nobody has the room stopped"), World->GetWorldSettings()->GetPauserPlayerState());
			UPlayerSettings::Get(World)->Change(TEXT("TextSize"), TEXT("160"));
			UPauseUserComponent::Open(Guest);
			TestTrue(TEXT("the second player's menu is up"), UPauseUserComponent::IsOpenFor(Guest));
			return false;
		}
		if (FPlatformTime::Seconds() - Seen->Since < 3.0)
		{
			return false;
		}
		TestNull(TEXT("their menu doesn't stop the host's room"), World->GetWorldSettings()->GetPauserPlayerState());
		TestTrue(TEXT("time goes on behind it"), Game->GetServerWorldTimeSeconds() - Seen->ServerTime > 2.0);
		TestEqual(TEXT("their text is their own"), UPlayerSettings::Get(World)->ValueOf(TEXT("TextSize")), FString(TEXT("160")));
		UPauseUserComponent::CloseFor(Guest);
		TestFalse(TEXT("and it closes"), UPauseUserComponent::IsOpenFor(Guest));
		UPlayerSettings::Get(World)->Change(TEXT("TextSize"), TEXT("100"));
		return true;
	};
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand(MoveTemp(Run)));
	return true;
}

#endif
