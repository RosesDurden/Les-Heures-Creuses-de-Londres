#include "Navigation/LHCSectorBanner.h"
#include "Engine/DataTable.h"
#include "Data/LHCRows.h"

FLHCSectorBanner LHCBuildBanner(FName PlaceId, const UDataTable* Table)
{
	FLHCSectorBanner Banner;
	const FLHCPlaceRow* Row = (Table && Table->GetRowStruct() == FLHCPlaceRow::StaticStruct())
		? Table->FindRow<FLHCPlaceRow>(PlaceId, TEXT("LHCBuildBanner"), false) : nullptr;
	if (!Row)
	{
		Banner.bError = true;
		Banner.Title = FText::FromName(PlaceId);
		Banner.Body = FText::FromString(TEXT("Secteur absent de DT_Places"));
		return Banner;
	}
	Banner.Title = Row->Sector;
	Banner.Body = Row->Action;
	return Banner;
}
