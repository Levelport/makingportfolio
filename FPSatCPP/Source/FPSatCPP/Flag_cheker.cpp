// Fill out your copyright notice in the Description page of Project Settings.


#include "Flag_cheker.h"
#include "Flag_Manager.h"

// Sets default values
AFlag_cheker::AFlag_cheker()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AFlag_cheker::BeginPlay()
{
	Super::BeginPlay();

	if (FlagManager)
	{
		FlagManager->Registerslot(this);
	}
	
}

// Called every frame
void AFlag_cheker::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AFlag_cheker::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (FlagManager)
	{
		FlagManager->Unregisterslot(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AFlag_cheker::ReceiveOn(AActor* Source)
{
	if (FlagManager)
	{
		FlagManager->Appllyflag(FlagId, Source ? Source : this, EFloorSwitchMode::StayOn, true);
	}
}

void AFlag_cheker::ReceiveOff(AActor* Source)
{
	const bool bGuardOff = !bPushingOff;
	if (bGuardOff)
	{
		bPushingOff = true;
	}

	if (FlagManager)
	{
		FlagManager->Appllyflag(FlagId, Source ? Source : this, EFloorSwitchMode::TurnOff, true);
	}

	if (bGuardOff)
	{
		PushOffSignals();
		bPushingOff = false;
	}
}

void AFlag_cheker::OnSwitchCommand_Implementation(AActor* Source, EFloorSwitchMode Mode, bool bPressed)
{
	if (Mode == EFloorSwitchMode::TurnOff)
	{
		ReceiveOff(Source);
		return;
	}

	if (Mode == EFloorSwitchMode::StayOn && bPressed)
	{
		ReceiveOn(Source);
		return;
	}

	if (FlagManager)
	{
		FlagManager->Appllyflag(FlagId, Source, Mode, bPressed);
	}
}

void AFlag_cheker::PushOffSignals()
{
	for (const FFlagTargetSlot& Slot : TargetActors)
	{
		AActor* TargetActor = Slot.Target;
		if (!IsValid(TargetActor) || TargetActor == this)
		{
			continue;
		}

		if (TargetActor->GetClass()->ImplementsInterface(USwitchInterface::StaticClass()))
		{
			ISwitchInterface::Execute_OnSwitchCommand(TargetActor, this, EFloorSwitchMode::TurnOff, true);
		}
	}
}

void AFlag_cheker::OnFlagChanged(bool bOn)
{
	for (const FFlagTargetSlot& Slot : TargetActors)
	{
		AActor* TargetActor = Slot.Target;
		if (IsValid(TargetActor) && TargetActor->GetClass()->ImplementsInterface(USwitchInterface::StaticClass()))
		{
			ISwitchInterface::Execute_OnSwitchCommand(TargetActor, this, EFloorSwitchMode::WhilePressed, bOn);
			if (!bOn && Slot.bSendOffSignal)
			{
				ISwitchInterface::Execute_OnSwitchCommand(TargetActor, this, EFloorSwitchMode::TurnOff, true);
			}
		}
	}
}