#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Navigation/LHCSectors.h"
#include "LHCPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;

/** Gabriel : marche/course, caméra à l'épaule, suivi du secteur courant. */
UCLASS()
class LESHEURESCREUSES_API ALHCPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ALHCPlayerCharacter();

	void SetRunning(bool bRun);
	bool IsRunning() const { return bRunning; }

	void NotifySectorEntered(FName Id);
	void NotifySectorLeft(FName Id);
	FName GetCurrentSector() const { return SectorTracker.Current(); }

	/** Chute hors du monde : retour au dernier secteur visité au lieu de la destruction. */
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Chute hors du monde : retour au dernier secteur visité au lieu de la destruction. */
	void RespawnAtLastSector();
	virtual void FellOutOfWorld(const UDamageType& DmgType) override;

	FLHCSectorTracker SectorTracker;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> FollowCamera;
	/** Silhouette provisoire de Gabriel (cylindre), en attendant un vrai modèle. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	/** Appelé quand le secteur courant change (HUD). */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnSectorChanged, FName);
	FOnSectorChanged OnSectorChanged;

private:
	bool bRunning = false;
};
