#include "Misc/AutomationTest.h"
#include "Engine/DataTable.h"
#include "Data/LHCRows.h"
#include "Navigation/LHCNavigationSettings.h"
#include "Navigation/LHCPlayerCharacter.h"
#include "Navigation/LHCSectorBanner.h"
#include "Navigation/LHCSectorTools.h"
#include "Navigation/LHCSectorVolume.h"
#include "Navigation/LHCSectors.h"
#include "Cutscene/LHCCutscene.h"
#include "World/LHCCityStreamer.h"
#include "World/LHCGeometry.h"
#include "GameFramework/CharacterMovementComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto NavFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	UDataTable* MakePlaces()
	{
		UDataTable* T = NewObject<UDataTable>(GetTransientPackage());
		T->RowStruct = FLHCPlaceRow::StaticStruct();
		FLHCPlaceRow Row;
		Row.Sector = FText::FromString(TEXT("Deptford"));
		Row.Action = FText::FromString(TEXT("Retourner des meubles"));
		T->AddRow(FName("P6"), Row);
		return T;
	}

	UDataTable* MakeDialogues()
	{
		UDataTable* T = NewObject<UDataTable>(GetTransientPackage());
		T->RowStruct = FLHCDialogueRow::StaticStruct();
		auto Add = [T](const TCHAR* Name, const TCHAR* Scene, int32 Order, const TCHAR* Kind, const TCHAR* Speaker, const TCHAR* Text)
		{
			FLHCDialogueRow R;
			R.SceneId = Scene; R.Order = Order; R.Kind = Kind; R.Speaker = Speaker;
			R.Text = FText::FromString(Text);
			T->AddRow(FName(Name), R);
		};
		Add(TEXT("a"), TEXT("D01"), 1, TEXT("heading_note"), TEXT(""), TEXT("Prologue."));
		Add(TEXT("b"), TEXT("D01"), 2, TEXT("line"), TEXT("Gabriel"), TEXT("Bonsoir."));
		Add(TEXT("c"), TEXT("D01"), 3, TEXT("stage"), TEXT(""), TEXT("Il ferme la porte."));
		Add(TEXT("d"), TEXT("D02"), 1, TEXT("line"), TEXT("Kit"), TEXT("Autre scène."));
		return T;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCSettingsDefaults, "LesHeuresCreuses.Navigation.Settings.Defaults", NavFlags)
bool FLHCSettingsDefaults::RunTest(const FString&)
{
	float W = 200.f, R = 450.f;
	ULHCNavigationSettings::ClampSpeeds(W, R);
	TestEqual(TEXT("walk"), W, 200.f);
	TestEqual(TEXT("run"), R, 450.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCSettingsClamps, "LesHeuresCreuses.Navigation.Settings.ClampsBadValues", NavFlags)
bool FLHCSettingsClamps::RunTest(const FString&)
{
	float W = -10.f, R = 100.f;
	ULHCNavigationSettings::ClampSpeeds(W, R);
	TestTrue(TEXT("walk >= 50"), W >= 50.f);
	W = 300.f; R = 200.f;
	ULHCNavigationSettings::ClampSpeeds(W, R);
	TestEqual(TEXT("run = walk + 50"), R, W + 50.f);
	W = 1000.f; R = 2000.f;
	ULHCNavigationSettings::ClampSpeeds(W, R);
	TestEqual(TEXT("walk capped"), W, 600.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCSectorsNormalize, "LesHeuresCreuses.Navigation.Sectors.Normalize", NavFlags)
bool FLHCSectorsNormalize::RunTest(const FString&)
{
	TestEqual(TEXT("p3"), LHCSectors::Normalize(TEXT("p3")), FName("P3"));
	TestEqual(TEXT(" P3 "), LHCSectors::Normalize(TEXT(" P3 ")), FName("P3"));
	TestEqual(TEXT("P9"), LHCSectors::Normalize(TEXT("P9")), FName(NAME_None));
	TestEqual(TEXT("empty"), LHCSectors::Normalize(TEXT("")), FName(NAME_None));
	TestEqual(TEXT("name"), LHCSectors::Normalize(TEXT("Eltham")), FName(NAME_None));
	TestEqual(TEXT("count"), LHCSectors::AllIds().Num(), 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCTrackerOverlap, "LesHeuresCreuses.Navigation.Tracker.OverlapKeepsLastEntered", NavFlags)
bool FLHCTrackerOverlap::RunTest(const FString&)
{
	FLHCSectorTracker T;
	T.Enter(FName("P3"));
	T.Enter(FName("P4"));
	TestEqual(TEXT("P4"), T.Current(), FName("P4"));
	T.Leave(FName("P4"));
	TestEqual(TEXT("back to P3"), T.Current(), FName("P3"));
	T.Leave(FName("P3"));
	TestEqual(TEXT("none"), T.Current(), FName(NAME_None));
	TestEqual(TEXT("last"), T.LastVisited(), FName("P3"));
	T.Enter(FName("P9"));
	TestEqual(TEXT("invalid ignored"), T.Current(), FName(NAME_None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCBannerFromTable, "LesHeuresCreuses.Navigation.Banner.FromTable", NavFlags)
bool FLHCBannerFromTable::RunTest(const FString&)
{
	UDataTable* T = MakePlaces();
	const FLHCSectorBanner B = LHCBuildBanner(FName("P6"), T);
	TestFalse(TEXT("no error"), B.bError);
	TestEqual(TEXT("title"), B.Title.ToString(), FString(TEXT("Deptford")));
	TestEqual(TEXT("body"), B.Body.ToString(), FString(TEXT("Retourner des meubles")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCBannerMissing, "LesHeuresCreuses.Navigation.Banner.MissingRow", NavFlags)
bool FLHCBannerMissing::RunTest(const FString&)
{
	const FLHCSectorBanner B = LHCBuildBanner(FName("P3"), MakePlaces());
	TestTrue(TEXT("error"), B.bError);
	TestEqual(TEXT("title"), B.Title.ToString(), FString(TEXT("P3")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCBannerNull, "LesHeuresCreuses.Navigation.Banner.NullTable", NavFlags)
bool FLHCBannerNull::RunTest(const FString&)
{
	TestTrue(TEXT("error"), LHCBuildBanner(FName("P1"), nullptr).bError);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCCharacterRun, "LesHeuresCreuses.Navigation.Character.RunTogglesSpeed", NavFlags)
bool FLHCCharacterRun::RunTest(const FString&)
{
	ALHCPlayerCharacter* C = NewObject<ALHCPlayerCharacter>(GetTransientPackage());
	if (!TestNotNull(TEXT("character"), C)) { return false; }
	TestEqual(TEXT("walk"), C->GetCharacterMovement()->MaxWalkSpeed, 200.f);
	C->SetRunning(true);
	TestEqual(TEXT("run"), C->GetCharacterMovement()->MaxWalkSpeed, 450.f);
	C->SetRunning(false);
	TestEqual(TEXT("walk again"), C->GetCharacterMovement()->MaxWalkSpeed, 200.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCVolumeId, "LesHeuresCreuses.Navigation.SectorVolume.IdIsValidated", NavFlags)
bool FLHCVolumeId::RunTest(const FString&)
{
	for (const FName& Id : LHCSectors::AllIds()) { TestTrue(*Id.ToString(), ALHCSectorVolume::IsPlaceIdValid(Id)); }
	TestFalse(TEXT("P9"), ALHCSectorVolume::IsPlaceIdValid(FName("P9")));
	TestFalse(TEXT("none"), ALHCSectorVolume::IsPlaceIdValid(NAME_None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCFindSector, "LesHeuresCreuses.Navigation.Tools.FindSector", NavFlags)
bool FLHCFindSector::RunTest(const FString&)
{
	TArray<ALHCSectorVolume*> Vols;
	for (const TCHAR* Id : { TEXT("P2"), TEXT("P3"), TEXT("P6") })
	{
		ALHCSectorVolume* V = NewObject<ALHCSectorVolume>(GetTransientPackage());
		V->PlaceId = FName(Id);
		Vols.Add(V);
	}
	TestTrue(TEXT("P3 found"), LHCFindSector(Vols, FName("P3")) == Vols[1]);
	TestTrue(TEXT("P7 absent"), LHCFindSector(Vols, FName("P7")) == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCGotoArg, "LesHeuresCreuses.Navigation.Tools.GotoArgumentIsNormalized", NavFlags)
bool FLHCGotoArg::RunTest(const FString&)
{
	TestEqual(TEXT("p3"), LHCParseGotoArgument({ TEXT("p3") }), FName("P3"));
	TestEqual(TEXT("empty"), LHCParseGotoArgument({}), FName(NAME_None));
	TestEqual(TEXT("P9"), LHCParseGotoArgument({ TEXT("P9") }), FName(NAME_None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCCutsceneDuration, "LesHeuresCreuses.Navigation.Cutscene.Duration", NavFlags)
bool FLHCCutsceneDuration::RunTest(const FString&)
{
	TestEqual(TEXT("short"), LHCLineDuration(FText::FromString(TEXT("Oui."))), 2.5f);
	TestEqual(TEXT("long"), LHCLineDuration(FText::FromString(FString::ChrN(1000, TEXT('x')))), 12.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCCutsceneFlow, "LesHeuresCreuses.Navigation.Cutscene.StateFlow", NavFlags)
bool FLHCCutsceneFlow::RunTest(const FString&)
{
	auto Two = []()
	{
		TArray<FLHCCutsceneLine> L;
		FLHCCutsceneLine A; A.Text = FText::FromString(TEXT("un")); L.Add(A);
		FLHCCutsceneLine B; B.Text = FText::FromString(TEXT("deux")); L.Add(B);
		return L;
	};
	FLHCCutsceneState S;
	S.Begin(Two());
	TestTrue(TEXT("active"), S.IsActive());
	TestEqual(TEXT("first"), S.Current()->Text.ToString(), FString(TEXT("un")));
	S.Advance();
	TestEqual(TEXT("second"), S.Current()->Text.ToString(), FString(TEXT("deux")));
	S.Advance();
	TestFalse(TEXT("finished"), S.IsActive());

	S.Begin(Two());
	S.Skip();
	TestFalse(TEXT("skipped"), S.IsActive());

	S.Begin(Two());
	S.Tick(3.f);
	TestEqual(TEXT("tick advances"), S.Current()->Text.ToString(), FString(TEXT("deux")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCCutsceneEmpty, "LesHeuresCreuses.Navigation.Cutscene.EmptyScene", NavFlags)
bool FLHCCutsceneEmpty::RunTest(const FString&)
{
	UDataTable* T = MakeDialogues();
	TestEqual(TEXT("unknown scene"), LHCBuildCutsceneLines(T, TEXT("D99"), FString()).Num(), 0);
	TestEqual(TEXT("null table"), LHCBuildCutsceneLines(nullptr, TEXT("D01"), FString()).Num(), 0);
	FLHCCutsceneState S;
	S.Begin({});
	TestFalse(TEXT("inactive"), S.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCCutsceneBuild, "LesHeuresCreuses.Navigation.Cutscene.BuildFromTable", NavFlags)
bool FLHCCutsceneBuild::RunTest(const FString&)
{
	const TArray<FLHCCutsceneLine> L = LHCBuildCutsceneLines(MakeDialogues(), TEXT("D01"), FString());
	if (!TestEqual(TEXT("count"), L.Num(), 2)) { return false; }
	TestEqual(TEXT("speaker"), L[0].Speaker, FString(TEXT("Gabriel")));
	TestFalse(TEXT("line"), L[0].bStage);
	TestTrue(TEXT("stage"), L[1].bStage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCGeoTriangulate, "LesHeuresCreuses.Navigation.Geometry.Triangulate", NavFlags)
bool FLHCGeoTriangulate::RunTest(const FString&)
{
	TArray<int32> Idx;
	const TArray<FVector2D> Square = { {0, 0}, {10, 0}, {10, 10}, {0, 10} };
	TestTrue(TEXT("square"), LHCTriangulate(Square, Idx));
	TestEqual(TEXT("square tris"), Idx.Num() / 3, 2);

	// L concave, sens horaire : 4 triangles, aire conservée (75)
	const TArray<FVector2D> L = { {0, 0}, {0, 10}, {5, 10}, {5, 5}, {10, 5}, {10, 0} };
	TestTrue(TEXT("L"), LHCTriangulate(L, Idx));
	TestEqual(TEXT("L tris"), Idx.Num() / 3, 4);
	double Area = 0.0;
	for (int32 t = 0; t < Idx.Num(); t += 3)
	{
		TArray<FVector2D> Tri = { L[Idx[t]], L[Idx[t + 1]], L[Idx[t + 2]] };
		Area += LHCPolygonSignedArea(Tri);
	}
	TestEqual(TEXT("L area"), Area, 75.0);

	TestFalse(TEXT("degenerate"), LHCTriangulate({ {0, 0}, {1, 1} }, Idx));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCGeoBuilding, "LesHeuresCreuses.Navigation.Geometry.BuildingAndRibbon", NavFlags)
bool FLHCGeoBuilding::RunTest(const FString&)
{
	FLHCMeshData M;
	LHCAppendBuilding(M, { {0, 0}, {1000, 0}, {1000, 1000}, {0, 1000} }, 900.f);
	TestEqual(TEXT("walls + roof"), M.NumTriangles(), 4 * 2 + 2);
	// Normales sortantes : chaque face de mur regarde loin du centre ; le toit regarde vers le haut.
	bool bOutward = true;
	for (int32 i = 0; i + 2 < M.Vertices.Num(); i += 3)
	{
		const FVector N = FVector::CrossProduct(M.Vertices[i + 1] - M.Vertices[i], M.Vertices[i + 2] - M.Vertices[i]).GetSafeNormal();
		const FVector Centroid = (M.Vertices[i] + M.Vertices[i + 1] + M.Vertices[i + 2]) / 3.0;
		const FVector FromCenter = Centroid - FVector(500, 500, 450);
		if (FVector::DotProduct(N, FromCenter) <= 0.0) { bOutward = false; }
	}
	TestTrue(TEXT("outward faces"), bOutward);

	FLHCMeshData R;
	LHCAppendRibbon(R, { {0, 0}, {1000, 0}, {1000, 1000} }, 600.f, 3.f);
	TestEqual(TEXT("ribbon tris"), R.NumTriangles(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCGeoFrustum, "LesHeuresCreuses.Navigation.Geometry.FrustumAndBox8", NavFlags)
bool FLHCGeoFrustum::RunTest(const FString&)
{
	FLHCMeshData M;
	const TArray<FVector2D> Base = { {0, 0}, {1000, 0}, {1000, 1000}, {0, 1000} };
	const TArray<FVector2D> Top = { {400, 400}, {600, 400}, {600, 600}, {400, 600} };
	LHCAppendFrustum(M, Base, Top, 0.f, 5000.f);
	TestEqual(TEXT("4 walls x2 + cap 2"), M.NumTriangles(), 10);
	for (int32 i = 0; i + 2 < M.Vertices.Num(); i += 3)
	{
		const FVector N = FVector::CrossProduct(M.Vertices[i + 1] - M.Vertices[i], M.Vertices[i + 2] - M.Vertices[i]);
		const FVector C = (M.Vertices[i] + M.Vertices[i + 1] + M.Vertices[i + 2]) / 3.0 - FVector(500, 500, 2500);
		TestTrue(TEXT("outward"), FVector::DotProduct(N, C) > 0.0);
	}

	FLHCMeshData Pyramid;
	const TArray<FVector2D> Tip = { {500, 500}, {500, 500}, {500, 500}, {500, 500} };
	LHCAppendFrustum(Pyramid, Base, Tip, 0.f, 5000.f);
	TestEqual(TEXT("no cap on a point"), Pyramid.NumTriangles(), 8);

	const FVector Box[8] = { {0, 0, 0}, {0, 0, 100}, {0, 100, 0}, {0, 100, 100}, {100, 0, 0}, {100, 0, 100}, {100, 100, 0}, {100, 100, 100} };
	FLHCMeshData B;
	LHCAppendBox8(B, Box);
	TestEqual(TEXT("box8"), B.NumTriangles(), 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLHCStreamerTiles, "LesHeuresCreuses.Navigation.Streamer.TileMath", NavFlags)
bool FLHCStreamerTiles::RunTest(const FString&)
{
	TestTrue(TEXT("origin"), ALHCCityStreamer::TileOf(FVector(0, 0, 0)) == FIntPoint(0, 0));
	TestTrue(TEXT("negative"), ALHCCityStreamer::TileOf(FVector(-100, 50000, 0)) == FIntPoint(-1, 1));
	FIntPoint T;
	TestTrue(TEXT("parse"), ALHCCityStreamer::ParseTileName(TEXT("T_-3_12.json"), T));
	TestTrue(TEXT("parsed"), T == FIntPoint(-3, 12));
	TestFalse(TEXT("reject"), ALHCCityStreamer::ParseTileName(TEXT("Thames.json"), T));
	TestFalse(TEXT("reject2"), ALHCCityStreamer::ParseTileName(TEXT("T_a_b.json"), T));
	return true;
}

#endif
