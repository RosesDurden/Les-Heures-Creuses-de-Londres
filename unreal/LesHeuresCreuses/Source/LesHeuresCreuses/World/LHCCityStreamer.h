#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LHCCityStreamer.generated.h"

class ALHCDistrict;

/** Charge/décharge les tuiles de 500 m (Content/Londres/T_i_j.json) autour du joueur. */
UCLASS()
class LESHEURESCREUSES_API ALHCCityStreamer : public AActor
{
	GENERATED_BODY()

public:
	ALHCCityStreamer();

	/** Rayon de chargement en tuiles (2 = 5 x 5 tuiles, environ 1,2 km autour du joueur). */
	UPROPERTY(EditAnywhere, Category = "Londres", meta = (ClampMin = "1", ClampMax = "6")) int32 RadiusTiles = 2;

	/** Tuile (i, j) contenant une position en cm. */
	static FIntPoint TileOf(const FVector& LocationCm);
	/** Nom de fichier T_i_j.json -> tuile ; faux si le nom est invalide. */
	static bool ParseTileName(const FString& FileName, FIntPoint& Out);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	TSet<FIntPoint> Available;
	TMap<FIntPoint, TObjectPtr<ALHCDistrict>> Loaded;
};
