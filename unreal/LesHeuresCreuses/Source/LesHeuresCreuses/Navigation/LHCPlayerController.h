#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Cutscene/LHCCutscene.h"
#include "LHCPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/** Entrées créées à l'exécution (aucun asset d'entrée à fabriquer) + lecture des cinématiques. */
UCLASS()
class LESHEURESCREUSES_API ALHCPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Joue une scène de DT_Dialogues. Faux si déjà en cinématique ou scène introuvable. */
	bool StartCutscene(const FString& SceneId, AActor* ShotCamera);
	bool IsInCutscene() const { return bInCutscene; }
	const FLHCCutsceneState& GetCutscene() const { return Cutscene; }

protected:
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnRunStarted();
	void OnRunStopped();
	void OnAdvance();
	void OnSkip();
	void EndCutsceneIfFinished();

	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> LookAction;
	UPROPERTY() TObjectPtr<UInputAction> RunAction;
	UPROPERTY() TObjectPtr<UInputAction> AdvanceAction;
	UPROPERTY() TObjectPtr<UInputAction> SkipAction;
	UPROPERTY() TObjectPtr<UInputMappingContext> Mapping;

	FLHCCutsceneState Cutscene;
	bool bInCutscene = false;
};
