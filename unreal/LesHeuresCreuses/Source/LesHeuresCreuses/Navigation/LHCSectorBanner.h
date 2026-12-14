#pragma once

#include "CoreMinimal.h"

class UDataTable;

struct FLHCSectorBanner
{
	FText Title;
	FText Body;
	bool bError = false;
};

/** Titre = secteur, corps = action, lus dans DT_Places. Table nulle ou ligne absente : bandeau d'erreur. */
LESHEURESCREUSES_API FLHCSectorBanner LHCBuildBanner(FName PlaceId, const UDataTable* Table);
