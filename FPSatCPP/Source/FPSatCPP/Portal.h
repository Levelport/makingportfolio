// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SwitchInterface.h"
#include "Portal.generated.h"

class UArrowComponent;
class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class FPSATCPP_API APortal : public AActor, public ISwitchInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	APortal();

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void OnSwitchCommand_Implementation(AActor* Source, EFloorSwitchMode Mode, bool bPressed) override;

	UFUNCTION(BlueprintPure, Category="Portal")
	bool IsOpen() const
	{
		return bOpen;
	}

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<UStaticMeshComponent> Frame;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<UArrowComponent> Arrow;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<UBoxComponent> Passage;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<USceneComponent> ExitPoint;

	UPROPERTY(EditAnywhere, Category = "Portal")
	TArray<TObjectPtr<APortal>> Destinations;

	UPROPERTY(EditAnywhere, Category = "Portal")
	bool bStartOpen = true;

	UPROPERTY(EditAnywhere, Category = "Portal", meta = (DisplayName = "ReverseSignal"))
	bool bReverseSignal = false;

	UPROPERTY(EditAnywhere, Category = "Portal")
	FLinearColor PortalColor = FLinearColor(0.1f, 0.85f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Portal", meta = (ClampMin = "0.1"))
	float CooldownSeconds = 0.75f;

	UPROPERTY(EditAnywhere, Category = "Portal", meta = (DisplayName = "PlayerOnly"))
	bool bPlayerOnly = false;

	UPROPERTY(EditAnywhere, Category = "Portal", meta = (DisplayName = "CubeOnly"))
	bool bCubeOnly = false;

	UPROPERTY(EditAnywhere, Category = "Portal", meta = (DisplayName = "CubeExitSpeed", ClampMin = "0.0", ForceUnits = "cm/s"))
	float CubeExitSpeed = 300.f;

	UFUNCTION()
	void OnPassageBeginOverlap(UPrimitiveComponent* OverlappedComponent, 
		AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, 
		bool bFromSweep, const FHitResult& SweepResult);

	void ApplyFromSignal();
	void SetOpen(bool bNewOpen);
	APortal* FindOpenDestination() const;

	bool CanTeleport(AActor* Actor) const;
	bool IsOnActiveSide(const AActor* Actor) const;
	bool IsCoolingDown(AActor* Actor) const;
	void RememberTeleport(AActor* Actor);
	void TeleportActor(AActor* Actor);

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FrameMaterial;

	FSwitchDriveState DriveState;
	TMap<TWeakObjectPtr<AActor>, float> CooldownUntil;

	bool bOpen = true;
	bool bHasReceivedCommand = false;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
