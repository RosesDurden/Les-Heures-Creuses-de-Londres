#include "World/LHCCityStreamer.h"
#include "World/LHCDistrict.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

namespace
{
	constexpr double TileCm = 500.0 * 100.0;
}

ALHCCityStreamer::ALHCCityStreamer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

FIntPoint ALHCCityStreamer::TileOf(const FVector& L)
{
	return FIntPoint(FMath::FloorToInt(L.X / TileCm), FMath::FloorToInt(L.Y / TileCm));
}

bool ALHCCityStreamer::ParseTileName(const FString& FileName, FIntPoint& Out)
{
	FString Base = FPaths::GetBaseFilename(FileName);
	if (!Base.StartsWith(TEXT("T_"))) { return false; }
	TArray<FString> Parts;
	Base.RightChop(2).ParseIntoArray(Parts, TEXT("_"), false);
	if (Parts.Num() != 2 || !Parts[0].IsNumeric() || !Parts[1].IsNumeric()) { return false; }
	Out = FIntPoint(FCString::Atoi(*Parts[0]), FCString::Atoi(*Parts[1]));
	return true;
}

void ALHCCityStreamer::BeginPlay()
{
	Super::BeginPlay();
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *FPaths::Combine(FPaths::ProjectDir(), TEXT("Data"), TEXT("Londres"), TEXT("T_*.json")), true, false);
	for (const FString& F : Files)
	{
		FIntPoint T;
		if (ParseTileName(F, T)) { Available.Add(T); }
	}
	if (Available.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("ALHCCityStreamer : aucune tuile dans Data/Londres. Lancez Scripts/setup_londres.py."));
	}
}

void ALHCCityStreamer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn) { return; }
	const FIntPoint Center = TileOf(Pawn->GetActorLocation());

	// Décharge les tuiles trop éloignées
	for (auto It = Loaded.CreateIterator(); It; ++It)
	{
		const FIntPoint D = It.Key() - Center;
		if (FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)) > RadiusTiles + 1)
		{
			if (It.Value()) { It.Value()->Destroy(); }
			It.RemoveCurrent();
		}
	}

	// Charge la tuile manquante la plus proche (une par tick pour éviter les saccades)
	FIntPoint Best(0, 0);
	int32 BestDist = MAX_int32;
	for (int32 DX = -RadiusTiles; DX <= RadiusTiles; ++DX)
	{
		for (int32 DY = -RadiusTiles; DY <= RadiusTiles; ++DY)
		{
			const FIntPoint T = Center + FIntPoint(DX, DY);
			const int32 Dist = DX * DX + DY * DY;
			if (Available.Contains(T) && !Loaded.Contains(T) && Dist < BestDist) { Best = T; BestDist = Dist; }
		}
	}
	if (BestDist == MAX_int32) { return; }

	ALHCDistrict* Tile = GetWorld()->SpawnActorDeferred<ALHCDistrict>(ALHCDistrict::StaticClass(), FTransform::Identity);
	if (!Tile) { return; }
	Tile->DataFile = FString::Printf(TEXT("T_%d_%d.json"), Best.X, Best.Y);
	Tile->FinishSpawning(FTransform::Identity);
	Loaded.Add(Best, Tile);
}
