#include "Cash/CashJar.h"

#include "Audio/RoomSoundsComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Economy/EconomyComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogCashJar, Log, All);

namespace
{
	UEconomyComponent* CashJarMoney(const UWorld* World)
	{
		const AGameStateBase* State = World->GetGameState();
		return State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
	}
}

ACashJar::ACashJar()
{
	Fill = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fill"));
	Fill->SetupAttachment(GetStaticMeshComponent());
	Fill->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Fill->SetVisibility(false);
}

void ACashJar::BeginPlay()
{
	Super::BeginPlay();
	Fill->SetStaticMesh(FillMesh);
	if (UEconomyComponent* Money = CashJarMoney(GetWorld()))
	{
		Money->OnViewChanged.AddDynamic(this, &ACashJar::Draw);
		Money->OnEconomyEvent.AddDynamic(this, &ACashJar::Heard);
		// What is there already. Before the money has started, this draws nothing.
		Draw(Money->GetView());
	}
}

void ACashJar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UEconomyComponent* Money = CashJarMoney(GetWorld()))
	{
		Money->OnViewChanged.RemoveAll(this);
		Money->OnEconomyEvent.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ACashJar::Draw(const FEconomyView& View)
{
	// The view changes every game minute, the cash only now and then.
	if (!View.bReady || View.CashCents == ShownCents)
	{
		return;
	}
	ShownCents = View.CashCents;
	const float Full = FMath::Clamp(View.CashUSD / FMath::Max(FullAtUSD, 1.f), 0.f, 1.f);
	Fill->SetVisibility(Full > 0.f);
	Fill->SetRelativeScale3D(FVector(1.f, 1.f, Full));
	// The two-player test compares these lines from the two games.
	UE_LOG(LogCashJar, Display, TEXT("%s: %lld cents, %.3f full"),
		GetNetMode() == NM_Client ? TEXT("guest") : TEXT("server"), ShownCents, Full);
}

void ACashJar::Heard(const FEconomyEvent& Event)
{
	if (Event.Type == EEconomyEventType::SaleCompleted && !CountSounds.IsEmpty())
	{
		if (USoundBase* Sound = CountSounds[FMath::RandHelper(CountSounds.Num())])
		{
			RoomSounds::PlayWave(this, Sound, GetActorLocation());
		}
	}
}
