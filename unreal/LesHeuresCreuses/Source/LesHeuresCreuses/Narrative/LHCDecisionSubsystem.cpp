#include "Narrative/LHCDecisionSubsystem.h"
#include "Narrative/LHCEndingResolver.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	struct FDecisionSpec
	{
		const TCHAR* Key;
		int32 Chapter;
		TArray<FName> Values;
	};

	const TArray<FDecisionSpec>& Specs()
	{
		static const TArray<FDecisionSpec> All = {
			{TEXT("A"), 1, {"collectif", "trajet"}},
			{TEXT("B"), 2, {"kit", "course"}},
			{TEXT("C"), 3, {"joint", "calcul"}},
			{TEXT("D"), 3, {"parler", "report"}},
			{TEXT("S"), 4, {"rendre", "garder"}},
			{TEXT("E"), 4, {"frere", "hotel"}},
			{TEXT("F"), 5, {"entrer", "sortir"}},
			{TEXT("G"), 5, {"refus", "poste", "argent"}},
			{TEXT("H"), 6, {"tribune", "loge", "retrait"}},
		};
		return All;
	}

	const FDecisionSpec* Find(FName Key)
	{
		return Specs().FindByPredicate([&](const FDecisionSpec& S) { return Key == FName(S.Key); });
	}
}

namespace
{
	bool IsKnownTrace(FName Trace)
	{
		static const TArray<FName> Known = {"FACADE", "LACETS", "ATELIER", "CADRE"};
		return Known.Contains(Trace);
	}
}

bool ULHCDecisionSubsystem::MarkTrace(FName Trace)
{
	if (!IsKnownTrace(Trace))
	{
		return false;
	}
	Traces.Add(Trace);
	return true;
}

bool ULHCDecisionSubsystem::HasTrace(FName Trace) const
{
	return Traces.Contains(Trace);
}

const TArray<FName>* ULHCDecisionSubsystem::AllowedValues(FName Key)
{
	const FDecisionSpec* Spec = Find(Key);
	return Spec ? &Spec->Values : nullptr;
}

int32 ULHCDecisionSubsystem::ChapterOf(FName Key)
{
	const FDecisionSpec* Spec = Find(Key);
	return Spec ? Spec->Chapter : 0;
}

bool ULHCDecisionSubsystem::SetDecision(FName Key, FName Value)
{
	const TArray<FName>* Allowed = AllowedValues(Key);
	if (!Allowed || !Allowed->Contains(Value))
	{
		return false;
	}
	if (const FName* Existing = Values.Find(Key))
	{
		return *Existing == Value;
	}
	Values.Add(Key, Value);
	return true;
}

FName ULHCDecisionSubsystem::GetDecision(FName Key) const
{
	const FName* Found = Values.Find(Key);
	return Found ? *Found : NAME_None;
}

void ULHCDecisionSubsystem::RewindToChapter(int32 Chapter)
{
	for (auto It = Values.CreateIterator(); It; ++It)
	{
		if (ChapterOf(It.Key()) > Chapter)
		{
			It.RemoveCurrent();
		}
	}
}

bool ULHCDecisionSubsystem::TryResolveEnding(ELHCEnding& OutEnding) const
{
	for (const FDecisionSpec& Spec : Specs())
	{
		if (!Values.Contains(FName(Spec.Key)))
		{
			return false;
		}
	}
	FLHCDecisions D;
	D.A = GetDecision("A"); D.B = GetDecision("B"); D.C = GetDecision("C");
	D.D = GetDecision("D"); D.S = GetDecision("S"); D.E = GetDecision("E");
	D.F = GetDecision("F"); D.G = GetDecision("G"); D.H = GetDecision("H");
	OutEnding = ULHCEndingResolver::Resolve(D);
	return true;
}

bool ULHCDecisionSubsystem::SaveToSlot(const FString& SlotName) const
{
	ULHCSaveGame* Save = Cast<ULHCSaveGame>(UGameplayStatics::CreateSaveGameObject(ULHCSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}
	Save->Decisions = Values;
	Save->Traces = Traces;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
}

bool ULHCDecisionSubsystem::LoadFromSlot(const FString& SlotName)
{
	const ULHCSaveGame* Save = Cast<ULHCSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Save)
	{
		return false;
	}
	Values.Reset();
	Traces.Reset();
	for (const FName& Trace : Save->Traces)
	{
		MarkTrace(Trace); // ignore les noms inconnus
	}
	for (const TPair<FName, FName>& Pair : Save->Decisions)
	{
		SetDecision(Pair.Key, Pair.Value); // valide chaque entrée
	}
	return true;
}
