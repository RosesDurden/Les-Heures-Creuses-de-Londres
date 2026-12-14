#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LHCDecisions.h"
#include "LHCEndingResolver.generated.h"

UCLASS()
class LESHEURESCREUSES_API ULHCEndingResolver : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Traduction de la fonction `fin` de docs/histoire/14-choix-consequences.md.
	 *  Première règle satisfaite : Solitude, Illusion, Boucle, Renaissance, sinon Acceptation. */
	UFUNCTION(BlueprintPure, Category = "LesHeuresCreuses")
	static ELHCEnding Resolve(const FLHCDecisions& Decisions);
};
