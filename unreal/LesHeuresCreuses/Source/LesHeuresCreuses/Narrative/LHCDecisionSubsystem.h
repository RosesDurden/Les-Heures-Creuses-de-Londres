#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LHCDecisions.h"
#include "LHCDecisionSubsystem.generated.h"

UCLASS()
class LESHEURESCREUSES_API ULHCSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame) TMap<FName, FName> Decisions;
	UPROPERTY(SaveGame) TSet<FName> Traces;
};

UCLASS()
class LESHEURESCREUSES_API ULHCDecisionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Valeurs autorisées d'une décision (miroir du registre de 14-choix-consequences.md),
	 *  nullptr si la clé est inconnue. */
	static const TArray<FName>* AllowedValues(FName Key);

	/** Chapitre (1 à 6) où la décision est prise. 0 si la clé est inconnue. */
	static int32 ChapterOf(FName Key);

	/** Enregistre une décision. Faux, sans effet, si la clé est inconnue, la valeur hors liste,
	 *  ou si un choix différent est déjà confirmé (il faut d'abord RewindToChapter). */
	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	bool SetDecision(FName Key, FName Value);

	/** NAME_None si la décision n'a pas été prise. */
	UFUNCTION(BlueprintPure, Category = "LesHeuresCreuses")
	FName GetDecision(FName Key) const;

	/** Efface les décisions des chapitres strictement postérieurs à Chapter. */
	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	void RewindToChapter(int32 Chapter);

	/** Drapeaux des histoires secondaires (FACADE, LACETS, ATELIER, CADRE). Mise en scène seulement :
	 *  ils n'entrent jamais dans la résolution de la fin. Faux si le nom est inconnu. */
	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	bool MarkTrace(FName Trace);

	UFUNCTION(BlueprintPure, Category = "LesHeuresCreuses")
	bool HasTrace(FName Trace) const;

	/** Faux tant que les neuf décisions, H comprise, ne sont pas confirmées. */
	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	bool TryResolveEnding(ELHCEnding& OutEnding) const;

	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	bool SaveToSlot(const FString& SlotName) const;

	UFUNCTION(BlueprintCallable, Category = "LesHeuresCreuses")
	bool LoadFromSlot(const FString& SlotName);

private:
	UPROPERTY() TMap<FName, FName> Values;
	UPROPERTY() TSet<FName> Traces;
};
