#pragma once

#include "CoreMinimal.h"
#include "LHCDecisions.generated.h"

UENUM(BlueprintType)
enum class ELHCEnding : uint8
{
	Solitude,
	Illusion,
	Boucle,
	Renaissance,
	Acceptation
};

/** Les neuf décisions persistantes (voir docs/histoire/14-choix-consequences.md). */
USTRUCT(BlueprintType)
struct FLHCDecisions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName A; // collectif | trajet
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName B; // kit | course
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName C; // joint | calcul
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName D; // parler | report
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName S; // rendre | garder
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName E; // frere | hotel
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName F; // entrer | sortir
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName G; // refus | poste | argent
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName H; // tribune | loge | retrait
};
