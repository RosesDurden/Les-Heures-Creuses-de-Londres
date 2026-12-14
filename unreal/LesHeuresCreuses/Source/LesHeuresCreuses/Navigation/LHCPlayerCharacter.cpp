#include "Navigation/LHCPlayerCharacter.h"
#include "Navigation/LHCNavigationSettings.h"
#include "Navigation/LHCSectorTools.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Navigation/LHCSectorVolume.h"
#include "UObject/ConstructorHelpers.h"

ALHCPlayerCharacter::ALHCPlayerCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);
	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 540.f, 0.f);
	Move->MaxWalkSpeed = ULHCNavigationSettings::GetWalkSpeed();

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(RootComponent);
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderBody->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	PlaceholderBody->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.8f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylinder.Succeeded()) { PlaceholderBody->SetStaticMesh(Cylinder.Object); }

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 250.f;
	CameraBoom->SocketOffset = FVector(0.f, 60.f, 60.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void ALHCPlayerCharacter::SetRunning(bool bRun)
{
	bRunning = bRun;
	GetCharacterMovement()->MaxWalkSpeed = bRun ? ULHCNavigationSettings::GetRunSpeed() : ULHCNavigationSettings::GetWalkSpeed();
}

void ALHCPlayerCharacter::NotifySectorEntered(FName Id)
{
	const FName Before = SectorTracker.Current();
	SectorTracker.Enter(Id);
	if (SectorTracker.Current() != Before) { OnSectorChanged.Broadcast(SectorTracker.Current()); }
}

void ALHCPlayerCharacter::NotifySectorLeft(FName Id)
{
	const FName Before = SectorTracker.Current();
	SectorTracker.Leave(Id);
	if (SectorTracker.Current() != Before && SectorTracker.Current() != NAME_None)
	{
		OnSectorChanged.Broadcast(SectorTracker.Current());
	}
}

void ALHCPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	SetRunning(bRunning);

	// Secteur de départ : les débuts de chevauchement ne sont pas toujours émis au spawn.
	TArray<AActor*> Overlapping;
	GetOverlappingActors(Overlapping, ALHCSectorVolume::StaticClass());
	for (AActor* A : Overlapping)
	{
		if (const ALHCSectorVolume* V = Cast<ALHCSectorVolume>(A)) { NotifySectorEntered(V->PlaceId); }
	}
}

void ALHCPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetActorLocation().Z < GetDefault<ULHCNavigationSettings>()->FallResetZ) { RespawnAtLastSector(); }
}

void ALHCPlayerCharacter::FellOutOfWorld(const UDamageType& DmgType)
{
	RespawnAtLastSector();
}

void ALHCPlayerCharacter::RespawnAtLastSector()
{
	UWorld* World = GetWorld();
	if (!World) { return; }
	TArray<ALHCSectorVolume*> Volumes;
	for (TActorIterator<ALHCSectorVolume> It(World); It; ++It) { Volumes.Add(*It); }

	ALHCSectorVolume* Target = LHCFindSector(Volumes, SectorTracker.LastVisited());
	if (!Target && Volumes.Num() > 0) { Target = Volumes[0]; }
	if (!Target)
	{
		UE_LOG(LogTemp, Warning, TEXT("Aucun LHCSectorVolume dans le niveau : retour impossible"));
		return;
	}
	GetCharacterMovement()->StopMovementImmediately();
	LHCTeleportAboveSector(this, Target);
}
