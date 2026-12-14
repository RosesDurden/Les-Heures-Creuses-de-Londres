#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LHCDistrict.generated.h"

class UProceduralMeshComponent;

/** Quartier de Londres : lit Content/Londres/<DataFile> (généré depuis OpenStreetMap) et construit
 *  bâtiments (collision), rues et fleuve (sans collision) au lancement du jeu. */
UCLASS()
class LESHEURESCREUSES_API ALHCDistrict : public AActor
{
	GENERATED_BODY()

public:
	ALHCDistrict();

	/** Nom de fichier dans Content/Londres, par exemple « P3.json » ou « Thames.json ». */
	UPROPERTY(EditAnywhere, Category = "Londres") FString DataFile;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Mesh;

protected:
	virtual void BeginPlay() override;

private:
	bool Build();
};
