#include "Interact/LightToggle.h"

#include "Components/LightComponent.h"
#include "Engine/Light.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

ALightToggle::ALightToggle()
{
	bReplicates = true;
}

void ALightToggle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALightToggle, bOn);
}

FText ALightToggle::UsePrompt(const FVector& HitAt) const
{
	return bOn ? TurnOffPrompt : TurnOnPrompt;
}

void ALightToggle::Use(const FVector& HitAt)
{
	bOn = !bOn;
	OnRep_On();
	OnThrown.Broadcast();
}

void ALightToggle::SetOn(bool bNewOn)
{
	if (HasAuthority() && bNewOn != bOn)
	{
		Use(FVector::ZeroVector);
	}
}

void ALightToggle::OnRep_On()
{
	for (ALight* Light : Lights)
	{
		if (Light && Light->GetLightComponent())
		{
			Light->GetLightComponent()->SetVisibility(bOn);
		}
	}
	if (USoundBase* Sound = bOn ? OnSound : OffSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}
