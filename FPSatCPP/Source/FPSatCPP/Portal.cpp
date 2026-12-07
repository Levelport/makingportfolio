// Fill out your copyright notice in the Description page of Project Settings.


#include "Portal.h"
#include "GimmikCube.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

// Sets default values
APortal::APortal()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(SceneRoot);
	Frame->SetMobility(EComponentMobility::Movable);
	Frame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Frame->SetRelativeLocation(FVector(0.f, 0.f, 125.f));
	Frame->SetRelativeScale3D(FVector(0.15f, 1.5f, 2.5f));
	Frame->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Frame->SetStaticMesh(CubeMesh.Object);
	}

	Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	Arrow->SetupAttachment(SceneRoot);
	Arrow->SetRelativeLocation(FVector(0.f, 0.f, 125.f));
	Arrow->SetHiddenInGame(true);
	Arrow->ArrowColor = FColor(25, 217, 255);
	Arrow->ArrowSize = 1.0f;
	Arrow->ArrowLength = 90.f;

	Passage = CreateDefaultSubobject<UBoxComponent>(TEXT("Passage"));
	Passage->SetupAttachment(SceneRoot);
	Passage->SetBoxExtent(FVector(40.f, 70.f, 110.f));
	Passage->SetRelativeLocation(FVector(0.f, 0.f, 110.f));

	Passage->SetHiddenInGame(true);
	Passage->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Passage->SetCollisionResponseToAllChannels(ECR_Ignore);
	Passage->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Passage->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	Passage->SetGenerateOverlapEvents(true);

	ExitPoint = CreateDefaultSubobject<USceneComponent>(TEXT("ExitPoint"));
	ExitPoint->SetupAttachment(SceneRoot);
	ExitPoint->SetRelativeLocation(FVector(150.f, 0.f, 90.f));
}

void APortal::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SetOpen(bStartOpen);
}

// Called when the game starts or when spawned
void APortal::BeginPlay()
{
	Super::BeginPlay();

	if (!bHasReceivedCommand)
	{
		SetOpen(bStartOpen);
	}

	if (Passage)
	{
		Passage->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		Passage->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
		Passage->OnComponentBeginOverlap.AddDynamic(this, &APortal::OnPassageBeginOverlap);
	}
}

// Called every frame
void APortal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void APortal::OnSwitchCommand_Implementation(AActor* Source, EFloorSwitchMode Mode, bool bPressed)
{
	bHasReceivedCommand = true;
	DriveState.Apply(Source, Mode, bPressed);
	ApplyFromSignal();
}

void APortal::OnPassageBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bOpen || !IsOnActiveSide(OtherActor) || !CanTeleport(OtherActor) || IsCoolingDown(OtherActor))
	{
		return;
	}

	TeleportActor(OtherActor);
}

void APortal::ApplyFromSignal()
{
	const bool bSignalOn = DriveState.IsOn();
	SetOpen(bReverseSignal ? !bSignalOn : bSignalOn);
}

void APortal::SetOpen(bool bNewOpen)
{
	bOpen = bNewOpen;

	if (Frame)
	{
		Frame->SetVisibility(bOpen);
		Frame->SetHiddenInGame(!bOpen);

		if (!FrameMaterial)
		{
			if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, 
				TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
			{
				FrameMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
				Frame->SetMaterial(0, FrameMaterial);
			}
		}

		if (FrameMaterial)
		{
			const FLinearColor Color = bOpen ? PortalColor : FLinearColor::Black;
			FrameMaterial->SetVectorParameterValue(TEXT("Color"), Color);
			FrameMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
		}
	}

	if (Passage)
	{
		Passage->SetCollisionEnabled(bOpen ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
}

APortal* APortal::FindOpenDestination() const
{
	for (APortal* Destination : Destinations)
	{
		if (IsValid(Destination) && Destination != this && Destination->IsOpen())
		{
			return Destination;
		}
	}

	return nullptr;
}

bool APortal::IsOnActiveSide(const AActor* Actor) const
{
	if (!IsValid(Actor))
	{
		return false;
	}

	const FVector Local = GetActorTransform().InverseTransformPosition(Actor->GetActorLocation());
	if (Local.X <= 0.f)
	{
		return false;
	}

	const AGimmikCube* Cube = Cast<AGimmikCube>(Actor);
	UPrimitiveComponent* Body = Cube ? Cast<UPrimitiveComponent>(Cube->GetRootComponent()) : nullptr;
	if (Body && Body->IsSimulatingPhysics())
	{
		const FVector LocalVelocity = GetActorTransform().InverseTransformVectorNoScale(Body->GetPhysicsLinearVelocity());
		if (LocalVelocity.X > 30.f)
		{
			return false;
		}
	}

	return true;
}

bool APortal::CanTeleport(AActor* Actor) const
{
	if (!IsValid(Actor) || Actor == this)
	{
		return false;
	}

	const bool bPlayer = Cast<APawn>(Actor) != nullptr;
	const bool bCube = Cast<AGimmikCube>(Actor) != nullptr;

	if (!bPlayer && !bCube)
	{
		return false;
	}

	const bool bAllowPlayer = bPlayerOnly || !bCubeOnly;
	const bool bAllowCube = bCubeOnly || !bPlayerOnly;

	if (bPlayer && !bAllowPlayer)
	{
		return false;
	}

	if (bCube && !bAllowCube)
	{
		return false;
	}

	return true;
}

bool APortal::IsCoolingDown(AActor* Actor) const
{
	const UWorld* World = GetWorld();
	const float* Until = CooldownUntil.Find(Actor);
	return World && Until && World->GetTimeSeconds() < *Until;
}

void APortal::RememberTeleport(AActor* Actor)
{
	if (UWorld* World = GetWorld())
	{
		CooldownUntil.Add(Actor, World->GetTimeSeconds() + CooldownSeconds);
	}
}

void APortal::TeleportActor(AActor* Actor)
{
	APortal* Destination = FindOpenDestination();

	if (!Destination || !Destination->ExitPoint || !CanTeleport(Actor))
	{
		return;
	}

	const FVector Exit = Destination->ExitPoint->GetComponentLocation();
	const FRotator Face = FRotator(0.f, Destination->ExitPoint->GetComponentRotation().Yaw, 0.f);

	RememberTeleport(Actor);
	Destination->RememberTeleport(Actor);

	if (ACharacter* Character = Cast<ACharacter>(Actor))
	{
		if (!Character->TeleportTo(Exit, Face, false, true))
		{
			return;
		}

		if (AController* Controller = Character->GetController())
		{
			Controller->SetControlRotation(Face);
		}

		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}

		return;
	}

	AGimmikCube* Cube = Cast<AGimmikCube>(Actor);

	if (!Cube)
	{
		return;
	}

	UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Cube->GetRootComponent());
	const float HalfExtent = Body ? Body->Bounds.BoxExtent.GetMax() : 50.f;
	const float PassageHalfX = Destination->Passage ? Destination->Passage->GetUnscaledBoxExtent().X : 40.f;
	const FVector LocalExit(PassageHalfX + HalfExtent + 15.f, 0.f, HalfExtent + 10.f);
	const FTransform DestTransform = Destination->GetActorTransform();
	const FVector CubeExit = DestTransform.TransformPosition(LocalExit);
	const FRotator PortalRotation = DestTransform.Rotator();
	const FVector OutDirection = DestTransform.GetUnitAxis(EAxis::X);
	const float IncomingSpeed = Body && Body->IsSimulatingPhysics() ? Body->GetPhysicsLinearVelocity().Size() : 0.f;
	const float ExitSpeed = FMath::Min(IncomingSpeed, FMath::Max(Destination->CubeExitSpeed, 0.f));

	Cube->TeleportTo(CubeExit, PortalRotation, false, true);

	if (Body && Body->IsSimulatingPhysics())
	{
		Body->SetWorldRotation(PortalRotation, false, nullptr, ETeleportType::TeleportPhysics);
		Body->SetPhysicsLinearVelocity(OutDirection * ExitSpeed);
		Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		Body->WakeAllRigidBodies();
	}

}