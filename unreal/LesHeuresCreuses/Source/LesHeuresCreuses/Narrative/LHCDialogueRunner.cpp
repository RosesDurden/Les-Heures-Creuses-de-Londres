#include "Narrative/LHCDialogueRunner.h"
#include "Engine/DataTable.h"

void ULHCDialogueRunner::Start(UDataTable* Table, const FString& SceneId)
{
	Rows.Reset();
	Cursor = 0;
	ActiveCondition.Reset();
	if (!Table)
	{
		return;
	}
	Table->ForeachRow<FLHCDialogueRow>(TEXT("ULHCDialogueRunner::Start"),
		[this, &SceneId](const FName&, const FLHCDialogueRow& Row)
		{
			if (Row.SceneId == SceneId)
			{
				Rows.Add(Row);
			}
		});
	Rows.StableSort([](const FLHCDialogueRow& L, const FLHCDialogueRow& R) { return L.Order < R.Order; });
}

void ULHCDialogueRunner::SetActiveCondition(const FString& Condition)
{
	ActiveCondition = Condition;
}

int32 ULHCDialogueRunner::FindEligible(int32 From) const
{
	for (int32 i = From; i < Rows.Num(); ++i)
	{
		const FLHCDialogueRow& Row = Rows[i];
		if (Row.Kind == TEXT("branch"))
		{
			continue;
		}
		if (Row.Condition.IsEmpty() || Row.Condition == ActiveCondition)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

bool ULHCDialogueRunner::Next(FLHCDialogueRow& Out)
{
	const int32 Index = FindEligible(Cursor);
	if (Index == INDEX_NONE)
	{
		Cursor = Rows.Num();
		return false;
	}
	Out = Rows[Index];
	Cursor = Index + 1;
	return true;
}

bool ULHCDialogueRunner::IsFinished() const
{
	return FindEligible(Cursor) == INDEX_NONE;
}
