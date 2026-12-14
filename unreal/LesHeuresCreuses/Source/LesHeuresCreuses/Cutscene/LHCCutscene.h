#pragma once

#include "CoreMinimal.h"

class UDataTable;

struct FLHCCutsceneLine
{
	FString Speaker;
	FText Text;
	bool bStage = false;
};

/** Durée de lecture : 15 caractères par seconde, bornée à 2,5..12 s. */
LESHEURESCREUSES_API float LHCLineDuration(const FText& Text);

/** Lignes `line` et `stage` de la scène, dans l'ordre. Table nulle ou scène inconnue : vide. */
LESHEURESCREUSES_API TArray<FLHCCutsceneLine> LHCBuildCutsceneLines(UDataTable* Table, const FString& SceneId, const FString& Condition);

/** Déroulé d'une cinématique : avance au temps ou à la demande. */
struct LESHEURESCREUSES_API FLHCCutsceneState
{
	void Begin(TArray<FLHCCutsceneLine> InLines);
	void Tick(float DeltaSeconds);
	void Advance();
	void Skip();
	bool IsActive() const { return bActive; }
	const FLHCCutsceneLine* Current() const { return bActive && Lines.IsValidIndex(Index) ? &Lines[Index] : nullptr; }

private:
	TArray<FLHCCutsceneLine> Lines;
	int32 Index = 0;
	float Elapsed = 0.f;
	bool bActive = false;
};
