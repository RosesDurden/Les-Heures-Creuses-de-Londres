#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LHCSectorVolume.generated.h"

class UBoxComponent;

/** Zone d'un secteur de Londres. PlaceId = P1..P8 (clé de DT_Places). */
UCLASS()
class LESHEURESCREUSES_API ALHCSectorVolume : public AActor
{
	GENERATED_BODY()

public:
	ALHCSectorVolume();

	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Trigger;
	UPROPERTY(EditAnywhere, Category = "Secteur") FName PlaceId;

	static bool IsPlaceIdValid(FName Id);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

protected:
	UFUNCTION() void OnBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Idx, bool bSweep, const FHitResult& Hit);
	UFUNCTION() void OnEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Idx);
};
