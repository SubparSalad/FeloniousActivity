#include "Player/FeloniousGameState.h"

#include "Audio/RoomSoundsComponent.h"
#include "Day/GameClockComponent.h"
#include "Economy/EconomyComponent.h"
#include "Engine/DataTable.h"
#include "Phone/PhoneComponent.h"

AFeloniousGameState::AFeloniousGameState()
{
	Clock = CreateDefaultSubobject<UGameClockComponent>(TEXT("Clock"));
	Money = CreateDefaultSubobject<UEconomyComponent>(TEXT("Money"));
	Phone = CreateDefaultSubobject<UPhoneComponent>(TEXT("Phone"));
	Sounds = CreateDefaultSubobject<URoomSoundsComponent>(TEXT("Sounds"));
}

void AFeloniousGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// Set before Begin Play, when the clock reads it. The table is made by the clock's level
	// (Tools/studio/clock.py), and packaged builds always take Data (Config/DefaultGame.ini).
	if (Clock->GameRules.DataTable == nullptr)
	{
		Clock->GameRules.DataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_GameRules.DT_GameRules"));
		Clock->GameRules.RowName = TEXT("VersionOne");
	}
}
