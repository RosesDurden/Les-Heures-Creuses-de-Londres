#include "Misc/AutomationTest.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "UObject/StrongObjectPtr.h"
#include "Data/LHCRows.h"
#include "Narrative/LHCDecisionSubsystem.h"
#include "Narrative/LHCDialogueRunner.h"
#include "Narrative/LHCEndingResolver.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLHCDecisions Make(const TCHAR* A, const TCHAR* B, const TCHAR* C, const TCHAR* D, const TCHAR* S,
		const TCHAR* E, const TCHAR* F, const TCHAR* G, const TCHAR* H)
	{
		FLHCDecisions R;
		R.A = FName(A); R.B = FName(B); R.C = FName(C); R.D = FName(D); R.S = FName(S);
		R.E = FName(E); R.F = FName(F); R.G = FName(G); R.H = FName(H);
		return R;
	}

	/** ULHCDecisionSubsystem a pour ClassWithin UGameInstance : il faut une GameInstance comme Outer. */
	struct FSubsystemFixture
	{
		TStrongObjectPtr<UGameInstance> GameInstance;
		TStrongObjectPtr<ULHCDecisionSubsystem> Subsystem;

		FSubsystemFixture()
		{
			GameInstance.Reset(NewObject<UGameInstance>(GetTransientPackage()));
			Subsystem.Reset(NewObject<ULHCDecisionSubsystem>(GameInstance.Get()));
		}
		ULHCDecisionSubsystem* Get() const { return Subsystem.Get(); }
	};

	void FillAll(ULHCDecisionSubsystem* Sub)
	{
		Sub->SetDecision("A", "collectif"); Sub->SetDecision("B", "kit");
		Sub->SetDecision("C", "joint");     Sub->SetDecision("D", "parler");
		Sub->SetDecision("S", "rendre");    Sub->SetDecision("E", "frere");
		Sub->SetDecision("F", "entrer");    Sub->SetDecision("G", "refus");
		Sub->SetDecision("H", "loge");
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCEndingReferenceTest, "LesHeuresCreuses.Ending.EightReferenceParties", Flags)
bool FLHCEndingReferenceTest::RunTest(const FString&)
{
	struct FCase { FLHCDecisions D; ELHCEnding Expected; };
	const FCase Cases[] = {
		{Make(TEXT("collectif"), TEXT("course"), TEXT("joint"),  TEXT("parler"), TEXT("rendre"), TEXT("hotel"), TEXT("entrer"), TEXT("refus"),  TEXT("loge")),    ELHCEnding::Renaissance},
		{Make(TEXT("trajet"),    TEXT("kit"),    TEXT("joint"),  TEXT("parler"), TEXT("rendre"), TEXT("frere"), TEXT("entrer"), TEXT("argent"), TEXT("tribune")), ELHCEnding::Renaissance},
		{Make(TEXT("trajet"),    TEXT("kit"),    TEXT("joint"),  TEXT("parler"), TEXT("rendre"), TEXT("frere"), TEXT("entrer"), TEXT("argent"), TEXT("loge")),    ELHCEnding::Acceptation},
		{Make(TEXT("collectif"), TEXT("kit"),    TEXT("calcul"), TEXT("parler"), TEXT("rendre"), TEXT("frere"), TEXT("entrer"), TEXT("refus"),  TEXT("tribune")), ELHCEnding::Acceptation},
		{Make(TEXT("collectif"), TEXT("kit"),    TEXT("joint"),  TEXT("parler"), TEXT("rendre"), TEXT("frere"), TEXT("entrer"), TEXT("argent"), TEXT("retrait")), ELHCEnding::Illusion},
		{Make(TEXT("trajet"),    TEXT("kit"),    TEXT("calcul"), TEXT("report"), TEXT("garder"), TEXT("frere"), TEXT("entrer"), TEXT("poste"),  TEXT("loge")),    ELHCEnding::Illusion},
		{Make(TEXT("collectif"), TEXT("course"), TEXT("calcul"), TEXT("report"), TEXT("garder"), TEXT("hotel"), TEXT("entrer"), TEXT("argent"), TEXT("retrait")), ELHCEnding::Solitude},
		{Make(TEXT("trajet"),    TEXT("course"), TEXT("calcul"), TEXT("report"), TEXT("rendre"), TEXT("hotel"), TEXT("entrer"), TEXT("refus"),  TEXT("retrait")), ELHCEnding::Boucle},
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Cases); ++i)
	{
		TestEqual(FString::Printf(TEXT("party %d"), i + 1),
			(int32)ULHCEndingResolver::Resolve(Cases[i].D), (int32)Cases[i].Expected);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCEndingDistributionTest, "LesHeuresCreuses.Ending.Distribution1152", Flags)
bool FLHCEndingDistributionTest::RunTest(const FString&)
{
	const TCHAR* A[] = {TEXT("collectif"), TEXT("trajet")};
	const TCHAR* B[] = {TEXT("kit"), TEXT("course")};
	const TCHAR* C[] = {TEXT("joint"), TEXT("calcul")};
	const TCHAR* D[] = {TEXT("parler"), TEXT("report")};
	const TCHAR* S[] = {TEXT("rendre"), TEXT("garder")};
	const TCHAR* E[] = {TEXT("frere"), TEXT("hotel")};
	const TCHAR* F[] = {TEXT("entrer"), TEXT("sortir")};
	const TCHAR* G[] = {TEXT("refus"), TEXT("poste"), TEXT("argent")};
	const TCHAR* H[] = {TEXT("tribune"), TEXT("loge"), TEXT("retrait")};

	int32 Count[5] = {0, 0, 0, 0, 0};
	int32 Total = 0;
	for (auto a : A) for (auto b : B) for (auto c : C) for (auto d : D) for (auto s : S)
	for (auto e : E) for (auto f : F) for (auto g : G) for (auto h : H)
	{
		++Count[(int32)ULHCEndingResolver::Resolve(Make(a, b, c, d, s, e, f, g, h))];
		++Total;
	}
	TestEqual(TEXT("total"), Total, 1152);
	TestEqual(TEXT("Renaissance"), Count[(int32)ELHCEnding::Renaissance], 35);
	TestEqual(TEXT("Acceptation"), Count[(int32)ELHCEnding::Acceptation], 629);
	TestEqual(TEXT("Illusion"), Count[(int32)ELHCEnding::Illusion], 328);
	TestEqual(TEXT("Solitude"), Count[(int32)ELHCEnding::Solitude], 72);
	TestEqual(TEXT("Boucle"), Count[(int32)ELHCEnding::Boucle], 88);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCDecisionValidationTest, "LesHeuresCreuses.Decisions.RejectsUnknownValue", Flags)
bool FLHCDecisionValidationTest::RunTest(const FString&)
{
	FSubsystemFixture Fixture;
	ULHCDecisionSubsystem* Sub = Fixture.Get();
	TestFalse(TEXT("valeur hors liste"), Sub->SetDecision("G", "peut-être"));
	TestEqual(TEXT("état inchangé"), Sub->GetDecision("G"), FName(NAME_None));
	TestFalse(TEXT("clé inconnue"), Sub->SetDecision("Z", "kit"));
	TestTrue(TEXT("valeur valide"), Sub->SetDecision("G", "poste"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCDecisionEndingGateTest, "LesHeuresCreuses.Decisions.NoEndingBeforeH", Flags)
bool FLHCDecisionEndingGateTest::RunTest(const FString&)
{
	FSubsystemFixture Fixture;
	ULHCDecisionSubsystem* Sub = Fixture.Get();
	FillAll(Sub);
	Sub->RewindToChapter(5); // efface H
	ELHCEnding Ending;
	TestFalse(TEXT("pas de fin sans H"), Sub->TryResolveEnding(Ending));
	Sub->SetDecision("H", "retrait");
	TestTrue(TEXT("fin avec H"), Sub->TryResolveEnding(Ending));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCDecisionRewindTest, "LesHeuresCreuses.Decisions.RewindAndConfirmedChoice", Flags)
bool FLHCDecisionRewindTest::RunTest(const FString&)
{
	FSubsystemFixture Fixture;
	ULHCDecisionSubsystem* Sub = Fixture.Get();
	FillAll(Sub);
	TestFalse(TEXT("choix confirmé non écrasé"), Sub->SetDecision("D", "report"));
	TestEqual(TEXT("D conservé"), Sub->GetDecision("D"), FName("parler"));
	Sub->RewindToChapter(3);
	for (const TCHAR* Kept : {TEXT("A"), TEXT("B"), TEXT("C"), TEXT("D")})
	{
		TestNotEqual(Kept, Sub->GetDecision(FName(Kept)), FName(NAME_None));
	}
	for (const TCHAR* Gone : {TEXT("S"), TEXT("E"), TEXT("F"), TEXT("G"), TEXT("H")})
	{
		TestEqual(Gone, Sub->GetDecision(FName(Gone)), FName(NAME_None));
	}
	TestTrue(TEXT("D modifiable après retour au chapitre 2"), (Sub->RewindToChapter(2), Sub->SetDecision("D", "report")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCTraceTest, "LesHeuresCreuses.Decisions.TracesNeverChangeEnding", Flags)
bool FLHCTraceTest::RunTest(const FString&)
{
	FSubsystemFixture Fixture;
	ULHCDecisionSubsystem* Sub = Fixture.Get();
	FillAll(Sub);
	ELHCEnding Before, After;
	TestTrue(TEXT("fin avant"), Sub->TryResolveEnding(Before));

	TestFalse(TEXT("trace inconnue"), Sub->MarkTrace("INCONNUE"));
	TestFalse(TEXT("pas de trace par défaut"), Sub->HasTrace("FACADE"));
	for (const TCHAR* Trace : {TEXT("FACADE"), TEXT("LACETS"), TEXT("ATELIER"), TEXT("CADRE")})
	{
		TestTrue(Trace, Sub->MarkTrace(FName(Trace)));
		TestTrue(Trace, Sub->HasTrace(FName(Trace)));
	}
	TestTrue(TEXT("fin après"), Sub->TryResolveEnding(After));
	TestEqual(TEXT("la fin ne change pas"), (int32)After, (int32)Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCDialogueRunnerTest, "LesHeuresCreuses.Dialogue.BranchFiltering", Flags)
bool FLHCDialogueRunnerTest::RunTest(const FString&)
{
	UDataTable* Table = NewObject<UDataTable>();
	Table->RowStruct = FLHCDialogueRow::StaticStruct();
	auto Add = [Table](int32 Order, const TCHAR* Kind, const TCHAR* Condition, const TCHAR* Text)
	{
		FLHCDialogueRow Row;
		Row.SceneId = TEXT("D02");
		Row.Order = Order;
		Row.Kind = Kind;
		Row.Condition = Condition;
		Row.Text = FText::FromString(Text);
		Table->AddRow(FName(*FString::Printf(TEXT("D02_%03d"), Order)), Row);
	};
	Add(1, TEXT("line"), TEXT(""), TEXT("Début"));
	Add(2, TEXT("branch"), TEXT("A"), TEXT("A"));
	Add(3, TEXT("line"), TEXT("A"), TEXT("Branche A"));
	Add(4, TEXT("line"), TEXT("B"), TEXT("Branche B"));
	Add(5, TEXT("line"), TEXT(""), TEXT("Reprise"));

	auto Collect = [Table](const FString& Condition)
	{
		ULHCDialogueRunner* Runner = NewObject<ULHCDialogueRunner>();
		Runner->Start(Table, TEXT("D02"));
		Runner->SetActiveCondition(Condition);
		TArray<FString> Out;
		FLHCDialogueRow Row;
		while (Runner->Next(Row))
		{
			Out.Add(Row.Text.ToString());
		}
		return Out;
	};
	TestEqual(TEXT("tronc commun"), FString::Join(Collect(TEXT("")), TEXT("|")), FString(TEXT("Début|Reprise")));
	TestEqual(TEXT("branche A"), FString::Join(Collect(TEXT("A")), TEXT("|")), FString(TEXT("Début|Branche A|Reprise")));
	return true;
}

#endif
