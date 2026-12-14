#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Data/LHCRows.h"
#include "LHCDialogueRunner.generated.h"

class UDataTable;

/** Parcourt une scène de DT_Dialogues dans l'ordre. Les lignes d'une branche
 *  (Condition non vide) ne sont servies que si cette condition est active. */
UCLASS(BlueprintType)
class LESHEURESCREUSES_API ULHCDialogueRunner : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	void Start(UDataTable* Table, const FString& SceneId);

	/** Choisit la branche active. Chaîne vide : tronc commun seulement. */
	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	void SetActiveCondition(const FString& Condition);

	/** Ligne suivante servie (les en-têtes de branche sont ignorés). Faux à la fin de la scène. */
	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	bool Next(FLHCDialogueRow& Out);

	UFUNCTION(BlueprintPure, Category = "LesHeuresCreuses")
	bool IsFinished() const;

private:
	int32 FindEligible(int32 From) const;

	TArray<FLHCDialogueRow> Rows;
	FString ActiveCondition;
	int32 Cursor = 0;
};
