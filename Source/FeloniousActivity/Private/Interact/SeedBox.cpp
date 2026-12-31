#include "Interact/SeedBox.h"

#include "Audio/RoomSoundsComponent.h"
#include "Growing/PlantDataRows.h"
#include "Net/UnrealNetwork.h"

ASeedBox::ASeedBox()
{
	bReplicates = true;
}

void ASeedBox::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASeedBox, bTall);
}

void ASeedBox::OnRep_Tall()
{
	RoomSounds::Play(this, TEXT("SeedPacketRattle"), GetActorLocation());
}

FText ASeedBox::NameOf(const FDataTableRowHandle& Seed)
{
	static const FString Context(TEXT("ASeedBox"));
	const FPlantStrainRow* Row = Seed.GetRow<FPlantStrainRow>(Context);
	return Row ? Row->DisplayName : FText::GetEmpty();
}

FText ASeedBox::UsePrompt(const FVector& HitAt) const
{
	return FText::Format(NSLOCTEXT("Felonious", "Seeds", "Seeds: {0}. Pick {1} instead"),
		NameOf(Picked()), NameOf(bTall ? QuickSeed : TallSeed));
}

void ASeedBox::Use(const FVector& HitAt)
{
	if (HasAuthority())
	{
		bTall = !bTall;
		OnRep_Tall();
	}
}
