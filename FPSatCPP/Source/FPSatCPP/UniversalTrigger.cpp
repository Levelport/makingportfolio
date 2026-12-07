// Fill out your copyright notice in the Description page of Project Settings.


#include "UniversalTrigger.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

// Sets default values
AUniversalTrigger::AUniversalTrigger()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	TriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerVolume"));
	SetRootComponent(TriggerVolume);
	TriggerVolume->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	TriggerVolume->SetHiddenInGame(true);
	TriggerVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerVolume->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerVolume->SetGenerateOverlapEvents(true);
}

// Called when the game starts or when spawned
void AUniversalTrigger::BeginPlay()
{
	Super::BeginPlay();

	if (!TriggerVolume)
	{
		return;
	}

	TriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &AUniversalTrigger::OnTriggerBeginOverlap);
	TriggerVolume->OnComponentEndOverlap.AddDynamic(this, &AUniversalTrigger::OnTriggerEndOverlap);

	TArray<AActor*> Overlapping;
	TriggerVolume->GetOverlappingActors(Overlapping);
	for (AActor* Actor : Overlapping)
	{
		if (CountsAsInside(Actor))
		{
			Inside.Add(Actor);
		}
	}

	if (NumInside() > 0)
	{
		if (TriggerMode == EUniversalTriggerMode::OnEnter)
		{
			SendEnterPulse();
		}
		else
		{
			SendInside(true);
		}
	}
}

// Called every frame
void AUniversalTrigger::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AUniversalTrigger::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!CountsAsInside(OtherActor))
	{
		return;
	}

	const bool bWasEmpty = NumInside() == 0;
	Inside.Add(OtherActor);
	if (!bWasEmpty)
	{
		return;
	}

	if (TriggerMode == EUniversalTriggerMode::OnEnter)
	{
		SendEnterPulse();
	}
	else
	{
		SendInside(true);
	}
}

void AUniversalTrigger::OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!Inside.Contains(OtherActor))
	{
		return;
	}

	TArray<AActor*> StillOverlapping;
	if (TriggerVolume)
	{
		TriggerVolume->GetOverlappingActors(StillOverlapping);
	}
	if (StillOverlapping.Contains(OtherActor))
	{
		return;
	}

	Inside.Remove(OtherActor);
	if (TriggerMode == EUniversalTriggerMode::WhileInside && NumInside() == 0)
	{
		SendInside(false);
	}
}

bool AUniversalTrigger::CountsAsInside(AActor* OtherActor) const
{
	return IsValid(OtherActor) && OtherActor != this && Cast<APawn>(OtherActor) != nullptr;
}

void AUniversalTrigger::SendEnterPulse()
{
	const EFloorSwitchMode Mode = EnterPulse == EUniversalTriggerPulse::TurnOff
		? EFloorSwitchMode::TurnOff
		: EFloorSwitchMode::StayOn;

	for (AActor* Target : Targets)
	{
		if (IsValid(Target) && Target->GetClass()->ImplementsInterface(USwitchInterface::StaticClass()))
		{
			ISwitchInterface::Execute_OnSwitchCommand(Target, this, Mode, true);
		}
	}
}

void AUniversalTrigger::SendInside(bool bInside)
{
	for (AActor* Target : Targets)
	{
		if (IsValid(Target) && Target->GetClass()->ImplementsInterface(USwitchInterface::StaticClass()))
		{
			ISwitchInterface::Execute_OnSwitchCommand(Target, this, EFloorSwitchMode::WhilePressed, bInside);
		}
	}
}

int32 AUniversalTrigger::NumInside() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Actor : Inside)
	{
		if (Actor.IsValid())
		{
			++Count;
		}
	}
	return Count;
}
