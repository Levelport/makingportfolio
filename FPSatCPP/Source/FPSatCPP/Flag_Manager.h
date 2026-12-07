// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SwitchInterface.h"
#include "Flag_Manager.generated.h"


class AFlag_cheker;

UCLASS()
class FPSATCPP_API AFlag_Manager : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AFlag_Manager();

	void Registerslot(AFlag_cheker* Slot);
	void Unregisterslot(AFlag_cheker* Slot);
	void Appllyflag(FName FlagId,AActor* Source,EFloorSwitchMode Mode,bool bPressed);

	UFUNCTION(BlueprintCallable, Category = "FlagManager")
	bool IsFlagOn(FName FlagId);


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;


private:
	struct FFlagRecord
	{
		FSwitchDriveState State;
		TArray<TWeakObjectPtr<AFlag_cheker>> Slots;

	};

	TMap<FName, FFlagRecord> FlagRecords;

	bool bNotifying = false;
	bool bNotifyAgain = false;
	FName PendingFlagId;

	void NotifySlots(FName FlagId, bool bOn);

};
