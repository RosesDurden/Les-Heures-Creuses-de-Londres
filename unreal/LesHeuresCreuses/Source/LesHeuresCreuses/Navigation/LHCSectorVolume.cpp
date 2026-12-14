#include "Navigation/LHCSectorVolume.h"
#include "Navigation/LHCPlayerCharacter.h"
#include "Navigation/LHCSectors.h"
#include "Components/BoxComponent.h"

ALHCSectorVolume::ALHCSectorVolume()
{
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(7500.f, 7500.f, 1000.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
	RootComponent = Trigger;
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ALHCSectorVolume::OnBegin);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &ALHCSectorVolume::OnEnd);
}

bool ALHCSectorVolume::IsPlaceIdValid(FName Id)
{
	return LHCSectors::AllIds().Contains(Id);
}

#if WITH_EDITOR
void ALHCSectorVolume::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	if (!IsPlaceIdValid(PlaceId))
	{
		UE_LOG(LogTemp, Warning, TEXT("ALHCSectorVolume %s : PlaceId '%s' invalide (attendu P1..P8)"), *GetName(), *PlaceId.ToString());
	}
}
#endif

void ALHCSectorVolume::OnBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (ALHCPlayerCharacter* Player = Cast<ALHCPlayerCharacter>(Other)) { Player->NotifySectorEntered(PlaceId); }
}

void ALHCSectorVolume::OnEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32)
{
	if (ALHCPlayerCharacter* Player = Cast<ALHCPlayerCharacter>(Other)) { Player->NotifySectorLeft(PlaceId); }
}
