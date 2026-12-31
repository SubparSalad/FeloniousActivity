#include "Products/Baggie.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Crafting/WeighingComponent.h"
#include "Net/UnrealNetwork.h"
#include "Products/Lettering.h"

namespace
{
	// SM_Baggie_Filled's label is 5 by 3.2 cm on top of the bag, a little toward its zip.
	const FVector LabelMiddle(0.f, -1.2f, 1.66f);
	constexpr float LabelWideCm = 4.6f;
	constexpr float BagLetterCm = 0.8f;
}

ABaggie::ABaggie()
{
	HandOffset = FVector(38.f, 14.f, 50.f);
	Writing = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Writing"));
	Writing->SetupAttachment(GetStaticMeshComponent());
	Lettering::LayFlat(*Writing, LabelMiddle, BagLetterCm);
}

void ABaggie::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABaggie, Label);
}

void ABaggie::Fill(UWeighingComponent* InScale, int32 InBagId, const FBagLabel& InLabel)
{
	Scale = InScale;
	BagId = InBagId;
	Label = InLabel;
	OnRep_Label();
}

const SaveSim::FBagSave* ABaggie::GetContents() const
{
	return Scale.IsValid() ? Scale->FindBag(BagId) : nullptr;
}

bool ABaggie::CanHandOver() const
{
	return HasAuthority() && Scale.IsValid() && Scale->CanTakeBag(BagId);
}

bool ABaggie::HandOver(SaveSim::FBagSave& OutContents)
{
	if (!CanHandOver() || !Scale->TakeBag(BagId, OutContents))
	{
		return false;
	}
	Destroy(); // a hand that held it is empty from here on, on every PC
	return true;
}

void ABaggie::OnRep_Label()
{
	Name = FText::Format(NSLOCTEXT("Felonious", "BagOf", "bag of {0}"), Label.Product);
	GetStaticMeshComponent()->SetStaticMesh(Label.Mesh);
	Lettering::Write(*Writing, FText::Format(NSLOCTEXT("Felonious", "BagLabel", "{0}\n{1}"), Label.Product, Label.Size), LabelWideCm);
}
