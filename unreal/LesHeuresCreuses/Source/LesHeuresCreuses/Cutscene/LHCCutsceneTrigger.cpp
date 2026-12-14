#include "Cutscene/LHCCutsceneTrigger.h"
#include "Navigation/LHCPlayerCharacter.h"
#include "Navigation/LHCPlayerController.h"
#include "Components/BoxComponent.h"

ALHCCutsceneTrigger::ALHCCutsceneTrigger()
{
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(300.f, 300.f, 200.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
	RootComponent = Trigger;
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ALHCCutsceneTrigger::OnBegin);
}

void ALHCCutsceneTrigger::OnBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (bPlayed && bPlayOnce) { return; }
	const ALHCPlayerCharacter* Player = Cast<ALHCPlayerCharacter>(Other);
	ALHCPlayerController* PC = Player ? Cast<ALHCPlayerController>(Player->GetController()) : nullptr;
	if (PC && PC->StartCutscene(SceneId, ShotCamera)) { bPlayed = true; }
}
