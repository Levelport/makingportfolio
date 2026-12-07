// Fill out your copyright notice in the Description page of Project Settings.


#include "Flag_Manager.h"
#include "Flag_cheker.h"

// Sets default values
AFlag_Manager::AFlag_Manager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AFlag_Manager::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AFlag_Manager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AFlag_Manager::Registerslot(AFlag_cheker* Slot)
{
	if (!IsValid(Slot)|| Slot->GetFlagId().IsNone())
	{
		return;
	}

	FFlagRecord& Record = FlagRecords.FindOrAdd(Slot->GetFlagId());
	Record.Slots.AddUnique(Slot);

	if (Record.State.IsOn())
	{
		Slot->OnFlagChanged(true);
	}
}

void AFlag_Manager::Unregisterslot(AFlag_cheker* Slot)
{
	if (!IsValid(Slot))
	{
		return;
	}
	
	if (FFlagRecord* Record = FlagRecords.Find(Slot->GetFlagId()))
	{
		Record->Slots.Remove(Slot);
	}
	
}

void AFlag_Manager::Appllyflag(FName FlagId, AActor* Source, EFloorSwitchMode Mode, bool bPressed)
{
	if (FlagId.IsNone())
	{
		return;
	}
	
	FFlagRecord& Record = FlagRecords.FindOrAdd(FlagId);
	const bool bWasOn = Record.State.IsOn();
	Record.State.Apply(Source,Mode, bPressed);
	const bool bNowOn = Record.State.IsOn();
	const bool bExplicitOff = Mode == EFloorSwitchMode::TurnOff;

	if (bWasOn == bNowOn && !bExplicitOff)
	{
		return;
	}

	if (bNotifying)
	{
		bNotifyAgain = true;
		PendingFlagId = FlagId;
		return;
	}

	bNotifying = true;
	NotifySlots(FlagId, bNowOn);
	bNotifying = false;

	if (bNotifyAgain)
	{
		bNotifyAgain = false;
		const FName AgainId = PendingFlagId;
		const bool bAgainOn = IsFlagOn(AgainId);
		bNotifying = true;
		NotifySlots(AgainId, bAgainOn);
		bNotifying = false;
	}
}


bool AFlag_Manager::IsFlagOn(FName FlagId)
{
	if (FFlagRecord* Record = FlagRecords.Find(FlagId))
	{
		return Record->State.IsOn();
	}
	return false;
}

void AFlag_Manager::NotifySlots(FName FlagId, bool bOn)
{
	FFlagRecord* Record = FlagRecords.Find(FlagId);
	if (!Record)
	{
		return;
	}

	for (const TWeakObjectPtr<AFlag_cheker> SlotPtr : Record->Slots)
	{
		if (AFlag_cheker* Slot = SlotPtr.Get())
		{
			Slot->OnFlagChanged(bOn);
		}
	}
	
}

