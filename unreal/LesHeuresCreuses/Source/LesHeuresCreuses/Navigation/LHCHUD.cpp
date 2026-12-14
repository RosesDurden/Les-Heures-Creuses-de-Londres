#include "Navigation/LHCHUD.h"
#include "Navigation/LHCNavigationSettings.h"
#include "Navigation/LHCPlayerCharacter.h"
#include "Navigation/LHCPlayerController.h"
#include "Cutscene/LHCCutscene.h"
#include "Engine/Canvas.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"

void ALHCHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) { return; }
	DrawBanner();
	DrawDebug();
	DrawCutscene();
}

void ALHCHUD::DrawBanner()
{
	const ALHCPlayerCharacter* Player = Cast<ALHCPlayerCharacter>(GetOwningPawn());
	if (!Player) { return; }

	const FName Current = Player->GetCurrentSector();
	if (Current != ShownSector && Current != NAME_None)
	{
		ShownSector = Current;
		if (!Places) { Places = Cast<UDataTable>(GetDefault<ULHCNavigationSettings>()->PlacesTable.TryLoad()); }
		Banner = LHCBuildBanner(Current, Places);
		BannerUntil = GetWorld()->GetTimeSeconds() + 4.0;
	}
	else if (Current == NAME_None)
	{
		ShownSector = NAME_None;
	}

	if (GetWorld()->GetTimeSeconds() > BannerUntil || ShownSector == NAME_None) { return; }
	const FLinearColor Color = Banner.bError ? FLinearColor::Red : FLinearColor::White;
	const float X = Canvas->ClipX * 0.5f - 300.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 20.f, 40.f, 640.f, 90.f);
	DrawText(Banner.Title.ToString(), Color, X, 48.f, GEngine->GetLargeFont(), 1.4f);
	DrawText(Banner.Body.ToString(), Color, X, 92.f, GEngine->GetMediumFont(), 1.f);
}

void ALHCHUD::DrawDebug()
{
	const ALHCPlayerCharacter* Player = Cast<ALHCPlayerCharacter>(GetOwningPawn());
	if (!Player) { return; }
	const float Speed = Player->GetVelocity().Size2D() / 100.f;
	const FString Sector = Player->GetCurrentSector() == NAME_None ? TEXT("-") : Player->GetCurrentSector().ToString();
	const FString Line = FString::Printf(TEXT("Secteur %s | %.1f m/s | %.0f s"), *Sector, Speed, GetWorld()->GetTimeSeconds());
	DrawText(Line, FLinearColor(1.f, 1.f, 1.f, 0.7f), 12.f, 12.f, GEngine->GetSmallFont(), 1.f);
}

void ALHCHUD::DrawCutscene()
{
	const ALHCPlayerController* PC = Cast<ALHCPlayerController>(GetOwningPlayerController());
	if (!PC || !PC->IsInCutscene()) { return; }
	const FLHCCutsceneLine* Line = PC->GetCutscene().Current();
	if (!Line) { return; }

	const float Bar = Canvas->ClipY * 0.12f;
	DrawRect(FLinearColor::Black, 0.f, 0.f, Canvas->ClipX, Bar);
	DrawRect(FLinearColor::Black, 0.f, Canvas->ClipY - Bar, Canvas->ClipX, Bar);

	const float X = Canvas->ClipX * 0.1f;
	const float Y = Canvas->ClipY - Bar - 190.f;
	const float W = Canvas->ClipX * 0.8f;
	if (!Line->bStage && !Line->Speaker.IsEmpty())
	{
		DrawText(Line->Speaker, FLinearColor(1.f, 0.85f, 0.4f), X, Y - 34.f, GEngine->GetMediumFont(), 1.2f);
	}
	const FLinearColor Color = Line->bStage ? FLinearColor(0.75f, 0.75f, 0.75f) : FLinearColor::White;
	// Retour à la ligne par mots, à la largeur utile.
	UFont* Font = GEngine->GetMediumFont();
	TArray<FString> Words;
	Line->Text.ToString().ParseIntoArray(Words, TEXT(" "), true);
	FString Current;
	float LineY = Y;
	auto Flush = [&]()
	{
		if (Current.IsEmpty()) { return; }
		DrawText(Current, Color, X, LineY, Font, 1.f);
		float TW = 0.f, TH = 0.f;
		GetTextSize(Current, TW, TH, Font, 1.f);
		LineY += TH + 4.f;
		Current.Reset();
	};
	for (const FString& Word : Words)
	{
		const FString Candidate = Current.IsEmpty() ? Word : Current + TEXT(" ") + Word;
		float TW = 0.f, TH = 0.f;
		GetTextSize(Candidate, TW, TH, Font, 1.f);
		if (TW > W && !Current.IsEmpty()) { Flush(); Current = Word; }
		else { Current = Candidate; }
	}
	Flush();
	DrawText(TEXT("Espace : suite   |   Tab / Échap : passer"), FLinearColor(1.f, 1.f, 1.f, 0.5f), X, Canvas->ClipY - Bar + 10.f, GEngine->GetSmallFont(), 1.f);
}
