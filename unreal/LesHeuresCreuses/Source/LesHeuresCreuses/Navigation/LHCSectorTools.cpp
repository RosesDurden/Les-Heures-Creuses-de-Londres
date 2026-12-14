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
	if (!Target || !Player)
	{
		Report(FString::Printf(TEXT("Secteur inconnu : %s"), *Raw));
		return;
	}
	Player->TeleportTo(Target->GetActorLocation() + FVector(0.f, 0.f, 100.f), Player->GetActorRotation());
}

static FAutoConsoleCommandWithWorldAndArgs GLHCGotoCommand(
	TEXT("LHC.Goto"), TEXT("LHC.Goto <P1..P8> : se téléporter au centre d'un secteur"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LHCGoto));
