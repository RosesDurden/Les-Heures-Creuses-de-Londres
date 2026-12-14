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
	UPROPERTY(Config, EditAnywhere, Category = "Vitesses") float WalkSpeed = 200.f;
	UPROPERTY(Config, EditAnywhere, Category = "Vitesses") float RunSpeed = 450.f;
	UPROPERTY(Config, EditAnywhere, Category = "Données") FSoftObjectPath PlacesTable = FSoftObjectPath(TEXT("/Game/Data/DT_Places.DT_Places"));
	UPROPERTY(Config, EditAnywhere, Category = "Données") FSoftObjectPath DialoguesTable = FSoftObjectPath(TEXT("/Game/Data/DT_Dialogues.DT_Dialogues"));

	/** Marche bornée à 50..600, course au moins 50 au-dessus de la marche. */
	static void ClampSpeeds(float& Walk, float& Run);
	static float GetWalkSpeed();
	static float GetRunSpeed();
};
