#pragma once

#include "CoreMinimal.h"

namespace LHCSectors
{
	/** P1..P8, dans l'ordre. */
	LESHEURESCREUSES_API const TArray<FName>& AllIds();
	/** Insensible à la casse et aux espaces. NAME_None si l'identifiant est invalide. */
	LESHEURESCREUSES_API FName Normalize(const FString& Raw);
}

/** Pile des secteurs occupés : Current = dernier entré encore occupé. */
struct LESHEURESCREUSES_API FLHCSectorTracker
{
	void Enter(FName Id);
	void Leave(FName Id);
	FName Current() const;
	FName LastVisited() const { return Last; }

private:
	TArray<FName> Stack;
	FName Last = NAME_None;
};
