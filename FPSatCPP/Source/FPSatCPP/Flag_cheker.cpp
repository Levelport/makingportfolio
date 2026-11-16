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

void AFlag_cheker::OnSwitchCommand_Implementation(AActor* Source, EFloorSwitchMode Mode, bool bPressed)
{
	if (FlagManager)
	{
		FlagManager->Appllyflag(FlagId, Source, Mode, bPressed);
	}
}

void AFlag_cheker::OnFlagChanged(bool bOn)
{
	for (AActor* TargetActor : TargetActors)
	{
		if (IsValid(TargetActor) && TargetActor->GetClass()->ImplementsInterface(USwitchInterface::StaticClass()))
		{
			ISwitchInterface::Execute_OnSwitchCommand(TargetActor, this, EFloorSwitchMode::WhilePressed, bOn);
		}
	}
}