// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SwitchInterface.h"
#include "Flag_cheker.generated.h"


class AFlag_Manager;

UCLASS()
class FPSATCPP_API AFlag_cheker : public AActor, public ISwitchInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AFlag_cheker();

	virtual void OnSwitchCommand_Implementation(AActor* Source, EFloorSwitchMode Mode, bool bPressed) override;

	void OnFlagChanged(bool bOn);
	
	FName GetFlagId() const { return FlagId; }


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlagChecker")
	FName FlagId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlagChecker")
	TObjectPtr<AFlag_Manager> FlagManager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FlagChecker",meta=(MustImplement="/Script/FPSatCPP.SwitchInterface"))
	TArray<TObjectPtr<AActor>> TargetActors;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
