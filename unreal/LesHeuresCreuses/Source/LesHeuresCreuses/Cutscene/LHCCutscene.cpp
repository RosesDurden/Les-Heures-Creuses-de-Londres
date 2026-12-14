#include "Cutscene/LHCCutscene.h"
#include "Engine/DataTable.h"
#include "Data/LHCRows.h"
#include "Narrative/LHCDialogueRunner.h"

float LHCLineDuration(const FText& Text)
{
	return FMath::Clamp(Text.ToString().Len() / 15.f, 2.5f, 12.f);
}

TArray<FLHCCutsceneLine> LHCBuildCutsceneLines(UDataTable* Table, const FString& SceneId, const FString& Condition)
{
	TArray<FLHCCutsceneLine> Out;
	if (!Table || Table->GetRowStruct() != FLHCDialogueRow::StaticStruct()) { return Out; }

	ULHCDialogueRunner* Runner = NewObject<ULHCDialogueRunner>(GetTransientPackage());
	Runner->Start(Table, SceneId);
	Runner->SetActiveCondition(Condition);
	FLHCDialogueRow Row;
	while (Runner->Next(Row))
	{
		if (Row.Kind != TEXT("line") && Row.Kind != TEXT("stage")) { continue; }
		FLHCCutsceneLine Line;
		Line.Speaker = Row.Speaker;
		Line.Text = Row.Text;
		Line.bStage = (Row.Kind == TEXT("stage"));
		Out.Add(MoveTemp(Line));
	}
	return Out;
}

void FLHCCutsceneState::Begin(TArray<FLHCCutsceneLine> InLines)
{
	Lines = MoveTemp(InLines);
	Index = 0;
	Elapsed = 0.f;
	bActive = Lines.Num() > 0;
}

void FLHCCutsceneState::Tick(float DeltaSeconds)
{
	if (!bActive) { return; }
	Elapsed += DeltaSeconds;
	if (Elapsed >= LHCLineDuration(Lines[Index].Text)) { Advance(); }
}

void FLHCCutsceneState::Advance()
{
	if (!bActive) { return; }
	Elapsed = 0.f;
	if (++Index >= Lines.Num()) { Skip(); }
}

void FLHCCutsceneState::Skip()
{
	bActive = false;
	Index = 0;
	Elapsed = 0.f;
}
