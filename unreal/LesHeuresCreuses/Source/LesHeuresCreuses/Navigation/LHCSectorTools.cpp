#include "Navigation/LHCSectorTools.h"
#include "Navigation/LHCPlayerCharacter.h"
#include "Navigation/LHCSectors.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

ALHCSectorVolume* LHCFindSector(const TArray<ALHCSectorVolume*>& Volumes, FName PlaceId)
{
	for (ALHCSectorVolume* V : Volumes)
	{
		if (V && V->PlaceId == PlaceId) { return V; }
	}
	return nullptr;
}

bool LHCTeleportAboveSector(ACharacter* Character, const ALHCSectorVolume* Sector)
{
	if (!Character || !Sector || !Character->GetWorld()) { return false; }
	const FVector Center = Sector->GetActorLocation();
	FVector Dest = Center + FVector(0.f, 0.f, 150.f);
	FHitResult Hit;
	const FVector Top = Center + FVector(0.f, 0.f, 3000.f);
	const FVector Bottom = Center - FVector(0.f, 0.f, 3000.f);
	if (Character->GetWorld()->LineTraceSingleByChannel(Hit, Top, Bottom, ECC_Visibility))
	{
		Dest = Hit.ImpactPoint + FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight() + 20.f);
	}
	if (Character->TeleportTo(Dest, Character->GetActorRotation())) { return true; }
	return Character->TeleportTo(Dest, Character->GetActorRotation(), false, true);
}

FName LHCParseGotoArgument(const TArray<FString>& Args)
{
	return Args.Num() > 0 ? LHCSectors::Normalize(Args[0]) : NAME_None;
}

static void LHCGoto(const TArray<FString>& Args, UWorld* World)
{
	const FString Raw = Args.Num() > 0 ? Args[0] : FString();
	const FName Id = LHCParseGotoArgument(Args);
	auto Report = [&](const FString& Msg)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s"), *Msg);
		if (GEngine) { GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Red, Msg); }
	};
	if (!World || Id == NAME_None)
	{
		Report(FString::Printf(TEXT("Secteur inconnu : %s"), *Raw));
		return;
	}
	TArray<ALHCSectorVolume*> Volumes;
	for (TActorIterator<ALHCSectorVolume> It(World); It; ++It) { Volumes.Add(*It); }
	ALHCSectorVolume* Target = LHCFindSector(Volumes, Id);
	ALHCPlayerCharacter* Player = Cast<ALHCPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!Target)
	{
		Report(FString::Printf(TEXT("Aucun LHCSectorVolume %s dans le niveau"), *Id.ToString()));
		return;
	}
	if (!Player || !LHCTeleportAboveSector(Player, Target))
	{
		Report(FString::Printf(TEXT("Téléportation vers %s impossible"), *Id.ToString()));
	}
}

static FAutoConsoleCommandWithWorldAndArgs GLHCGotoCommand(
	TEXT("LHC.Goto"), TEXT("LHC.Goto <P1..P8> : se téléporter au centre d'un secteur"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LHCGoto));
