#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LHCNavigationSettings.generated.h"

/** Réglages de la balade (Project Settings > Game). */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Les Heures creuses - Balade"))
class LESHEURESCREUSES_API ULHCNavigationSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Vitesses", meta = (ClampMin = "50", ClampMax = "600")) float WalkSpeed = 200.f;
	UPROPERTY(Config, EditAnywhere, Category = "Vitesses", meta = (ClampMin = "100", ClampMax = "1200")) float RunSpeed = 450.f;
	/** Sous cette altitude (cm), Gabriel est ramené au dernier secteur visité. */
	UPROPERTY(Config, EditAnywhere, Category = "Vitesses") float FallResetZ = -2000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Données") FSoftObjectPath PlacesTable = FSoftObjectPath(TEXT("/Game/Data/DT_Places.DT_Places"));
	UPROPERTY(Config, EditAnywhere, Category = "Données") FSoftObjectPath DialoguesTable = FSoftObjectPath(TEXT("/Game/Data/DT_Dialogues.DT_Dialogues"));

	/** Marche bornée à 50..600, course au moins 50 au-dessus de la marche. */
	static void ClampSpeeds(float& Walk, float& Run);
	static float GetWalkSpeed();
	static float GetRunSpeed();
};
