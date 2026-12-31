// A stand-in for Unreal's Components/ActorComponent.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "UObject/ObjectMacros.h"

class AActor;

class UActorComponent : public UObject
{
public:
	typedef UActorComponent ThisClass;
	enum class ENetFields_Private : uint16 { NETFIELD_REP_START = 0, bReplicates = 0, bIsActive, NETFIELD_REP_END = bIsActive };

	UActorComponent();
	static UClass* StaticClass();

	FActorComponentTickFunction PrimaryComponentTick;
	TArray<FName> ComponentTags;
	uint8 bReplicateUsingRegisteredSubObjectList : 1;
	uint8 bAutoActivate : 1;
	uint8 bWantsInitializeComponent : 1;

	AActor* GetOwner() const;
	template <class T>
	T* GetOwner() const;
	virtual UWorld* GetWorld() const override final;
	ENetMode GetNetMode() const;
	bool IsRegistered() const;
	ENetRole GetOwnerRole() const;

	void SetIsReplicated(bool ShouldReplicate);
	void SetIsReplicatedByDefault(const bool bInShouldReplicate);
	bool GetIsReplicated() const;

	void RegisterComponent();
	bool HasBegunPlay() const;

	virtual void InitializeComponent();
	virtual void BeginPlay();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason);
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction);
	virtual void OnRegister();
	virtual void OnUnregister();
	virtual void Activate(bool bReset = false);
	virtual void Deactivate();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	uint8 bRegistered : 1;

private:
	uint8 bReplicates : 1;
	uint8 bIsActive : 1;
	mutable AActor* OwnerPrivate;
	UWorld* WorldPrivate;
};
