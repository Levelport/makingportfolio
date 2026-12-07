// Fill out your copyright notice in the Description page of Project Settings.


#include "MovingPlatform.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

// Sets default values
AMovingPlatform::AMovingPlatform()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Path = CreateDefaultSubobject<USplineComponent>(TEXT("Path"));
	Path->SetupAttachment(SceneRoot);

	Platform = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Platform"));
	Platform->SetupAttachment(SceneRoot);
	Platform->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Platform->SetMobility(EComponentMobility::Movable);
	Platform->SetSimulatePhysics(false);
	Platform->SetRelativeScale3D(FVector(1.f, 1.f, 0.2f));
	Platform->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Platform->CanCharacterStepUpOn = ECB_Yes;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Platform->SetStaticMesh(CubeMesh.Object);
	}

	StartTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("StartTrigger"));
	StartTrigger->SetupAttachment(SceneRoot);
	StartTrigger->SetBoxExtent(FVector(120.f, 120.f, 80.f));
	StartTrigger->SetHiddenInGame(true);
	StartTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	StartTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	StartTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	StartTrigger->SetGenerateOverlapEvents(true);

}

void AMovingPlatform::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PlacePlatformAtStart();
	RebuildPathMarkers();
	
}

// Called when the game starts or when spawned
void AMovingPlatform::BeginPlay()
{
	Super::BeginPlay();

	PlacePlatformAtStart();
	RebuildPathMarkers();

	if (StartTrigger)
	{
		StartTrigger->OnComponentBeginOverlap.AddDynamic(this, &AMovingPlatform::OnTriggerBeginOverlap);

		if (StartType == EMovingPlatformStart::Trigger || StartType == EMovingPlatformStart::TriggerIfOn)
		{
			TArray<AActor*> Overlapping;
			StartTrigger->GetOverlappingActors(Overlapping, APawn::StaticClass());
			if (Overlapping.Num() > 0)
			{
				TryStartFromTrigger();
			}
		}
	}
	
}

// Called every frame
void AMovingPlatform::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!Path || !Platform)
	{
		return;
	}

	const float Length = Path->GetSplineLength();
	if (Length <= 1.0f)
	{
		bMoving = false;
		return;
	}

	UpdateMotionState();

	if (bWaitingToReturn)
	{
		ReturnWaitRemaining -= DeltaTime;
		if (ReturnWaitRemaining <= 0.f)
		{
			ArriveAndSnapBack();
		}
		return;
	}

	if (!bMoving)
	{
		return;
	}

	float NewDistance = DistanceAlongPath + TravelSign * Speed * DeltaTime;

	if (MoveStyle == EMovingPlatformMove::PingPong)
	{
		if (NewDistance >= Length)
		{
			NewDistance = Length;
			TravelSign = -1.f;
		}
		else if (NewDistance <= 0.f)
		{
			NewDistance = 0.f;
			TravelSign = 1.f;
		}
	}
	else if (MoveStyle == EMovingPlatformMove::GoAndReturn)
	{
		if (!bReturning && NewDistance >= Length)
		{
			NewDistance = Length;
			TravelSign = -1.f;
			bReturning = true;
		}
		else if (bReturning && NewDistance <= 0.f)
		{
			NewDistance = 0.f;
			bMoving = false;
			bFinished = true;
		}
	}
	else if (MoveStyle == EMovingPlatformMove::SignalDirection)
	{
		NewDistance = FMath::Clamp(NewDistance, 0.f, Length);
	}
	else if (MoveStyle == EMovingPlatformMove::SnapBack)
	{
		if (NewDistance >= Length)
		{
			NewDistance = Length;
			const FVector EndLocation = Path->GetLocationAtDistanceAlongSpline(NewDistance, ESplineCoordinateSpace::World);
			const FVector EndDelta = EndLocation - Platform->GetComponentLocation();
			Platform->SetWorldLocation(EndLocation);
			CarryRiders(EndDelta);
			DistanceAlongPath = NewDistance;
			BeginReturnWait();
			return;
		}
	}
	else if (NewDistance >= Length)
	{
		NewDistance = Length;
		bMoving = false;
		bFinished = true;
	}

	NewDistance = FMath::Clamp(NewDistance, 0.f, Length);
	const FVector NewLocation = Path->GetLocationAtDistanceAlongSpline(NewDistance, ESplineCoordinateSpace::World);
	const FVector Delta = NewLocation - Platform->GetComponentLocation();
	Platform->SetWorldLocation(NewLocation);
	CarryRiders(Delta);
	DistanceAlongPath = NewDistance;
}

void AMovingPlatform::OnSwitchCommand_Implementation(AActor* Source, EFloorSwitchMode Mode, bool bPressed)
{
	DriveState.Apply(Source, Mode, bPressed);

	if (MoveStyle == EMovingPlatformMove::SignalDirection)
	{
		bStarted = true;
		bFinished = false;
		return;
	}

	if (StartType == EMovingPlatformStart::WhileOn || StartType == EMovingPlatformStart::TriggerIfOn)
	{
		return;
	}

	if (StartType == EMovingPlatformStart::Signal && !bStarted && !bFinished && DriveState.IsOn())
	{
		StartMoving();
	}
}

void AMovingPlatform::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp,int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<APawn>(OtherActor))
	{
		TryStartFromTrigger();
	}
}

void AMovingPlatform::PlacePlatformAtStart()
{
	if (!Path || !Platform)
	{
		return;
	}
	const FVector StartLocation = Path->GetLocationAtDistanceAlongSpline(0.f, ESplineCoordinateSpace::World);
	Platform->SetWorldLocation(StartLocation);
	DistanceAlongPath = 0.f;
	TravelSign = 1.f;
	bMoving = false;
	bStarted = false;
	bFinished = false;
	bReturning = false;
	bHoldUntilOff = false;
	bWaitingToReturn = false;
	ReturnWaitRemaining = 0.f;
}

void AMovingPlatform::RebuildPathMarkers()
{
	for (UStaticMeshComponent* Marker : PathMarkers)
	{
		if (IsValid(Marker))
		{
			Marker->DestroyComponent();
		}
	}

	PathMarkers.Reset();
	TArray<UStaticMeshComponent*> Existing;
	GetComponents(Existing);

	for (UStaticMeshComponent* Mesh : Existing)
	{
		if (IsValid(Mesh) && Mesh != Platform && Mesh->ComponentHasTag(TEXT("RouteMarker")))
		{
			Mesh->DestroyComponent();
		}
	}

	if (!Path)
	{
		return;
	}

	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (!SphereMesh)
	{
		return;
	}

	const float Length = Path->GetSplineLength();
	const float Step = FMath::Max(MarkerDistance, 50.f);

	for (float Distance = 0.f; Distance <= Length; Distance += Step)
	{
		UStaticMeshComponent* Marker = NewObject<UStaticMeshComponent>(this);
		Marker->SetStaticMesh(SphereMesh);
		Marker->SetMobility(EComponentMobility::Movable);
		Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Marker->SetCastShadow(false);
		Marker->SetWorldScale3D(FVector(MarkerSize));
		Marker->ComponentTags.Add(TEXT("RouteMarker"));
		Marker->SetupAttachment(Path);
		Marker->RegisterComponent();
		Marker->SetWorldLocation(Path->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World));

		if (BaseMaterial)
		{
			UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Material->SetVectorParameterValue(TEXT("Color"), MarkerColor);
			Material->SetVectorParameterValue(TEXT("BaseColor"), MarkerColor);
			Marker->SetMaterial(0, Material);

		}
		PathMarkers.Add(Marker);
	}
}

void AMovingPlatform::StartMoving()
{
	if (bStarted || bFinished || !Path || !Platform || Path->GetSplineLength() <= 1.f)
	{
		return;
	}

	bMoving = true;
	bStarted = true;
	TravelSign = 1.f;
}

void AMovingPlatform::UpdateMotionState()
{
	if (bWaitingToReturn)
	{
		bMoving = false;
		return;
	}

	if (MoveStyle == EMovingPlatformMove::SignalDirection)
	{
		TravelSign = DriveState.IsOn() ? 1.f : -1.f;
		bMoving = bStarted && !bFinished;
		return;
	}

	if (bFinished)
	{
		bMoving = false;
		return;
	}

	if (StartType == EMovingPlatformStart::WhileOn)
	{
		if (bHoldUntilOff)
		{
			if (!DriveState.IsOn())
			{
				bHoldUntilOff = false;
			}
			bMoving = false;
			return;
		}

		bMoving = DriveState.IsOn();
		return;
	}

	bMoving = bStarted;
}

void AMovingPlatform::BeginReturnWait()
{
	if (ReturnDelay <= 0.f)
	{
		ArriveAndSnapBack();
		return;
	}

	bWaitingToReturn = true;
	ReturnWaitRemaining = ReturnDelay;
	bMoving = false;
}

void AMovingPlatform::ArriveAndSnapBack()
{
	if (!Path || !Platform)
	{
		return;
	}

	const FVector From = Platform->GetComponentLocation();
	const FVector Start = Path->GetLocationAtDistanceAlongSpline(0.f, ESplineCoordinateSpace::World);
	Platform->SetWorldLocation(Start);
	CarryRiders(Start - From);
	DistanceAlongPath = 0.f;
	TravelSign = 1.f;
	bMoving = false;
	bStarted = false;
	bFinished = false;
	bReturning = false;
	bWaitingToReturn = false;
	ReturnWaitRemaining = 0.f;

	if (StartType == EMovingPlatformStart::WhileOn && DriveState.IsOn())
	{
		bHoldUntilOff = true;
	}
}

bool AMovingPlatform::TryStartFromTrigger()
{
	if (bStarted || bFinished)
	{
		return false;
	}

	if (StartType == EMovingPlatformStart::Trigger
		|| (StartType == EMovingPlatformStart::TriggerIfOn && DriveState.IsOn()))
	{
		StartMoving();
		return bStarted;
	}

	return false;
}

void AMovingPlatform::CarryRiders(const FVector& Delta)
{
	if (!Platform||Delta.IsNearlyZero())
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	Platform->GetOverlappingActors(OverlappingActors, ACharacter::StaticClass());

	for (AActor* Actor : OverlappingActors)
	{
		ACharacter* Character = Cast<ACharacter>(Actor);
		UCharacterMovementComponent * Movement = Character ? Character->GetCharacterMovement() : nullptr;
		UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;

		if (!Movement || !Capsule)
		{
			continue;
		}

		Capsule->IgnoreActorWhenMoving(this, true);
		Movement->MoveUpdatedComponent(Delta, Character->GetActorRotation(), true);
		Capsule->IgnoreActorWhenMoving(this, false);
	}
}
