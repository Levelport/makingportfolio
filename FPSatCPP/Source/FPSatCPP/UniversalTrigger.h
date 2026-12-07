// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SwitchInterface.h"
#include "UniversalTrigger.generated.h"

class UBoxComponent;

UENUM(BlueprintType)
enum class EUniversalTriggerMode : uint8
{
	WhileInside UMETA(DisplayName="WhenInside"),
	OnEnter UMETA(DisplayName="WhenGoIn")
};

UENUM(BlueprintType)
enum class EUniversalTriggerPulse : uint8
{
	TurnOn UMETA(DisplayName="On"),
	TurnOff UMETA(DisplayName="Off")
};

UCLASS()
class FPSATCPP_API AUniversalTrigger : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AUniversalTrigger();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Trigger")
	TObjectPtr<UBoxComponent> TriggerVolume;

	UPROPERTY(EditAnywhere, Category="Trigger", meta=(MustImplement="/Script/FPSatCPP.SwitchInterface"))
	TArray<TObjectPtr<AActor>> Targets;

	UPROPERTY(EditAnywhere, Category="Trigger", meta=(DisplayName="TriggerMode"))
	EUniversalTriggerMode TriggerMode = EUniversalTriggerMode::WhileInside;

	UPROPERTY(EditAnywhere, Category="Trigger", meta=(DisplayName="EnterSignal", EditCondition="TriggerMode==EUniversalTriggerMode::OnEnter"))
	EUniversalTriggerPulse EnterPulse = EUniversalTriggerPulse::TurnOn;

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	bool CountsAsInside(AActor* OtherActor) const;
	void SendInside(bool bInside);
	void SendEnterPulse();
	int32 NumInside() const;

	TSet<TWeakObjectPtr<AActor>> Inside;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
