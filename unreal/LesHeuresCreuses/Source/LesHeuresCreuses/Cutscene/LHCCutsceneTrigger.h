#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LHCCutsceneTrigger.generated.h"

class UBoxComponent;

/** Joue une scène de DT_Dialogues quand Gabriel entre dans la zone. */
UCLASS()
class LESHEURESCREUSES_API ALHCCutsceneTrigger : public AActor
{
	GENERATED_BODY()

public:
	ALHCCutsceneTrigger();

	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Trigger;
	/** Identifiant de scène (D01..D18). */
	UPROPERTY(EditAnywhere, Category = "Cinématique") FString SceneId;
	UPROPERTY(EditAnywhere, Category = "Cinématique") bool bPlayOnce = true;
	/** Caméra de plan facultative (CameraActor). Sans elle, la caméra à l'épaule reste en place. */
	UPROPERTY(EditAnywhere, Category = "Cinématique") TObjectPtr<AActor> ShotCamera;

protected:
	UFUNCTION() void OnBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Idx, bool bSweep, const FHitResult& Hit);

private:
	bool bPlayed = false;
};
