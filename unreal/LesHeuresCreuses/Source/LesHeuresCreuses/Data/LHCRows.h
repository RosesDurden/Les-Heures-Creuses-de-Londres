#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LHCRows.generated.h"

// Les noms de propriétés correspondent exactement aux en-têtes des CSV
// générés par tools/story_export (story-data/DT_*.csv).

USTRUCT(BlueprintType)
struct FLHCDialogueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString SceneId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString SceneTitle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Order = 0;
	/** heading_note | line | stage | branch */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Speaker;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Condition;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Text;
};

USTRUCT(BlueprintType)
struct FLHCChapterRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Day;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Minutes = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Decisions;
};

USTRUCT(BlueprintType)
struct FLHCClueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Access;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Conclusion;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Limit;
};

/** Registre des décisions. Values : valeurs autorisées séparées par « | ». */
USTRUCT(BlueprintType)
struct FLHCDecisionRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Location;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Values;
};

USTRUCT(BlueprintType)
struct FLHCPlaceRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Sector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Build;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Action;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Transformation;
};

USTRUCT(BlueprintType)
struct FLHCRelationRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Moment;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Initiative;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Gabriel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Sofia;
};

/** Histoires secondaires facultatives. Trace : drapeau de mise en scène, sans effet sur la fin. */
USTRUCT(BlueprintType)
struct FLHCMissionRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Minutes = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText When;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Who;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Trace;
};
