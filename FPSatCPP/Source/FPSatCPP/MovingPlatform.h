// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SwitchInterface.h"
#include "MovingPlatform.generated.h"

class UBoxComponent;
class USceneComponent;
class USplineComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;

UENUM(BlueprintType)
enum class EMovingPlatformStart : uint8
{
	Signal UMETA(DisplayName="Button"),
	Trigger UMETA(DisplayName="Trigger"),
	WhileOn UMETA(DisplayName="MoveWhileOn"),
	TriggerIfOn UMETA(DisplayName="TriggerWhileOn")
};

UENUM(BlueprintType)
enum class EMovingPlatformMove : uint8
{
	StopAtEnd UMETA(DisplayName="StopAtEnd"),
	PingPong UMETA(DisplayName="GoInOut"),
	GoAndReturn UMETA(DisplayName="GoAndBackOnce"),
	SignalDirection UMETA(DisplayName="ToggleWithButton"),
	SnapBack UMETA(DisplayName="GoBackAtEnd")
};

UCLASS()
class FPSATCPP_API AMovingPlatform : public AActor, public ISwitchInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMovingPlatform();

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void OnSwitchCommand_Implementation(AActor* Source, EFloorSwitchMode Mode, bool bPressed) override;


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Move")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Move")
	TObjectPtr<UStaticMeshComponent> Platform;

	UPROPERTY(VisibleAnywhere, Category = "Move")
	TObjectPtr<UBoxComponent> StartTrigger;

	UPROPERTY(VisibleAnywhere, Category = "Move")
	TObjectPtr<USplineComponent> Path;

	UPROPERTY(EditAnywhere, Category = "Move", meta=(DisplayName="HowToStart"))
	EMovingPlatformStart StartType = EMovingPlatformStart::Signal;

	UPROPERTY(EditAnywhere, Category = "Move", meta=(DisplayName="HowToMove"))
	EMovingPlatformMove MoveStyle = EMovingPlatformMove::StopAtEnd;

	UPROPERTY(EditAnywhere, Category = "Move")
	float Speed = 300.f;

	UPROPERTY(EditAnywhere, Category = "Move", meta=(DisplayName="ReturnSec", ClampMin="0", ForceUnits="s", EditCondition="MoveStyle==EMovingPlatformMove::SnapBack"))
	float ReturnDelay = 5.f;

	UPROPERTY(EditAnywhere, Category = "Move")
	float MarkerDistance = 50.f;

	UPROPERTY(EditAnywhere, Category = "Move")
	float MarkerSize = 0.05f;

	UPROPERTY(EditAnywhere, Category = "Move")
	FLinearColor MarkerColor = FLinearColor(0.1f,0.8f,1.0f);


	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void PlacePlatformAtStart();

	void RebuildPathMarkers();

	void StartMoving();

	void UpdateMotionState();

	void ArriveAndSnapBack();

	void BeginReturnWait();

	bool TryStartFromTrigger();

	void CarryRiders(const FVector& Delta);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PathMarkers;

	FSwitchDriveState DriveState ;
	float DistanceAlongPath=0.0f;
	float TravelSign = 1.f;
	bool bMoving = false;
	bool bStarted = false;
	bool bFinished = false;
	bool bReturning = false;
	bool bHoldUntilOff = false;
	bool bWaitingToReturn = false;
	float ReturnWaitRemaining = 0.f;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
