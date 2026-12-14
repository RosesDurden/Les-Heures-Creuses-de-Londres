#pragma once

#include "CoreMinimal.h"
#include "Navigation/LHCSectorVolume.h"

/** Volume portant cet identifiant, nullptr si absent. */
LESHEURESCREUSES_API ALHCSectorVolume* LHCFindSector(const TArray<ALHCSectorVolume*>& Volumes, FName PlaceId);

class ACharacter;
/** Téléporte au-dessus du centre du secteur (trace vers le sol si possible, sinon sans test de collision). */
LESHEURESCREUSES_API bool LHCTeleportAboveSector(ACharacter* Character, const ALHCSectorVolume* Sector);

/** Argument de LHC.Goto : P1..P8 (casse et espaces ignorés), sinon NAME_None. */
LESHEURESCREUSES_API FName LHCParseGotoArgument(const TArray<FString>& Args);
