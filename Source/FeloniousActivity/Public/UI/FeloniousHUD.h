// What is on the screen: a dot to aim with, what the E key would do, and the keys.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FeloniousHUD.generated.h"

UCLASS()
class FELONIOUSACTIVITY_API AFeloniousHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Write(const FText& Text, float CenterX, float Y, float Scale, const FLinearColor& Ink = FLinearColor::White);
};
