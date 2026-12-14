#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Navigation/LHCSectorBanner.h"
#include "LHCHUD.generated.h"

class UDataTable;

/** Bandeau de secteur (4 s), bandes noires et sous-titres des cinématiques. */
UCLASS()
class LESHEURESCREUSES_API ALHCHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBanner();
	void DrawDebug();
	void DrawCutscene();

	UPROPERTY() TObjectPtr<UDataTable> Places;
	FName ShownSector = NAME_None;
	FLHCSectorBanner Banner;
	double BannerUntil = 0.0;
};
