#include "Navigation/LHCSectors.h"

const TArray<FName>& LHCSectors::AllIds()
{
	static const TArray<FName> Ids = {
		FName("P1"), FName("P2"), FName("P3"), FName("P4"),
		FName("P5"), FName("P6"), FName("P7"), FName("P8") };
	return Ids;
}

FName LHCSectors::Normalize(const FString& Raw)
{
	const FName Id(*Raw.TrimStartAndEnd().ToUpper());
	return AllIds().Contains(Id) ? Id : NAME_None;
}

void FLHCSectorTracker::Enter(FName Id)
{
	if (!LHCSectors::AllIds().Contains(Id)) { return; }
	Stack.Add(Id); // un secteur en plusieurs volumes : une entrée par volume
	Last = Id;
}

void FLHCSectorTracker::Leave(FName Id)
{
	const int32 Found = Stack.FindLast(Id);
	if (Found != INDEX_NONE) { Stack.RemoveAt(Found); }
	if (Stack.Num() > 0) { Last = Stack.Last(); }
}

FName FLHCSectorTracker::Current() const
{
	return Stack.Num() > 0 ? Stack.Last() : NAME_None;
}
