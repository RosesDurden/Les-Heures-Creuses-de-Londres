#include "Navigation/LHCPlayerController.h"
#include "Navigation/LHCNavigationSettings.h"
#include "Navigation/LHCPlayerCharacter.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}

	UInputModifierNegate* NegateY(UObject* Outer)
	{
		UInputModifierNegate* N = NewObject<UInputModifierNegate>(Outer);
		N->bX = false; N->bY = true; N->bZ = false;
		return N;
	}

	UInputModifierNegate* NegateAll(UObject* Outer)
	{
		return NewObject<UInputModifierNegate>(Outer);
	}

	UInputModifierSwizzleAxis* Swizzle(UObject* Outer)
	{
		UInputModifierSwizzleAxis* S = NewObject<UInputModifierSwizzleAxis>(Outer);
		S->Order = EInputAxisSwizzle::YXZ;
		return S;
	}
}

void ALHCPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	MoveAction = MakeAction(this, TEXT("LHC_Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(this, TEXT("LHC_Look"), EInputActionValueType::Axis2D);
	RunAction = MakeAction(this, TEXT("LHC_Run"), EInputActionValueType::Boolean);
	AdvanceAction = MakeAction(this, TEXT("LHC_Advance"), EInputActionValueType::Boolean);
	SkipAction = MakeAction(this, TEXT("LHC_Skip"), EInputActionValueType::Boolean);

	Mapping = NewObject<UInputMappingContext>(this, TEXT("LHC_Mapping"));

	// Avant : Z / W / flèche haut ; arrière : S / flèche bas (Negate + Swizzle) ;
	// gauche : Q / A / flèche gauche (Negate) ; droite : D / flèche droite.
	for (const FKey& Key : { EKeys::Z, EKeys::W, EKeys::Up })
	{
		Mapping->MapKey(MoveAction, Key).Modifiers.Add(Swizzle(this));
	}
	{
		FEnhancedActionKeyMapping& Back = Mapping->MapKey(MoveAction, EKeys::S);
		Back.Modifiers.Add(Swizzle(this)); Back.Modifiers.Add(NegateAll(this));
		FEnhancedActionKeyMapping& BackArrow = Mapping->MapKey(MoveAction, EKeys::Down);
		BackArrow.Modifiers.Add(Swizzle(this)); BackArrow.Modifiers.Add(NegateAll(this));
	}
	for (const FKey& Key : { EKeys::Q, EKeys::A, EKeys::Left })
	{
		Mapping->MapKey(MoveAction, Key).Modifiers.Add(NegateAll(this));
	}
	for (const FKey& Key : { EKeys::D, EKeys::Right })
	{
		Mapping->MapKey(MoveAction, Key);
	}
	Mapping->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	Mapping->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(NegateY(this));
	Mapping->MapKey(LookAction, EKeys::Gamepad_Right2D).Modifiers.Add(NegateY(this));

	Mapping->MapKey(RunAction, EKeys::LeftShift);
	Mapping->MapKey(RunAction, EKeys::Gamepad_LeftTriggerAxis);

	for (const FKey& Key : { EKeys::SpaceBar, EKeys::Enter, EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Bottom })
	{
		Mapping->MapKey(AdvanceAction, Key);
	}
	Mapping->MapKey(SkipAction, EKeys::Escape); // arrête le PIE : Tab sert aussi à passer
	Mapping->MapKey(SkipAction, EKeys::Tab);
	Mapping->MapKey(SkipAction, EKeys::Gamepad_Special_Right);

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->AddMappingContext(Mapping, 0);
		}
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ALHCPlayerController::OnMove);
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &ALHCPlayerController::OnLook);
		EIC->BindAction(RunAction, ETriggerEvent::Started, this, &ALHCPlayerController::OnRunStarted);
		EIC->BindAction(RunAction, ETriggerEvent::Completed, this, &ALHCPlayerController::OnRunStopped);
		EIC->BindAction(RunAction, ETriggerEvent::Canceled, this, &ALHCPlayerController::OnRunStopped);
		EIC->BindAction(AdvanceAction, ETriggerEvent::Started, this, &ALHCPlayerController::OnAdvance);
		EIC->BindAction(SkipAction, ETriggerEvent::Started, this, &ALHCPlayerController::OnSkip);
	}
}

void ALHCPlayerController::OnMove(const FInputActionValue& Value)
{
	APawn* P = GetPawn();
	if (!P) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V.Y);
	P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), V.X);
}

void ALHCPlayerController::OnLook(const FInputActionValue& Value)
{
	if (bInCutscene) { return; }
	const FVector2D V = Value.Get<FVector2D>();
	AddYawInput(V.X);
	AddPitchInput(V.Y);
}

void ALHCPlayerController::OnRunStarted()
{
	if (ALHCPlayerCharacter* C = Cast<ALHCPlayerCharacter>(GetPawn())) { C->SetRunning(true); }
}

void ALHCPlayerController::OnRunStopped()
{
	if (ALHCPlayerCharacter* C = Cast<ALHCPlayerCharacter>(GetPawn())) { C->SetRunning(false); }
}

void ALHCPlayerController::OnAdvance()
{
	if (!bInCutscene) { return; }
	Cutscene.Advance();
	EndCutsceneIfFinished();
}

void ALHCPlayerController::OnSkip()
{
	if (!bInCutscene) { return; }
	Cutscene.Skip();
	EndCutsceneIfFinished();
}

void ALHCPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (bInCutscene)
	{
		Cutscene.Tick(DeltaTime);
		EndCutsceneIfFinished();
	}
}

bool ALHCPlayerController::StartCutscene(const FString& SceneId, AActor* ShotCamera)
{
	if (bInCutscene) { return false; }

	UDataTable* Table = Cast<UDataTable>(GetDefault<ULHCNavigationSettings>()->DialoguesTable.TryLoad());
	TArray<FLHCCutsceneLine> Lines = LHCBuildCutsceneLines(Table, SceneId, FString());
	if (Lines.Num() == 0)
	{
		const FString Msg = FString::Printf(TEXT("Cinématique %s introuvable (DT_Dialogues importée ?)"), *SceneId);
		UE_LOG(LogTemp, Warning, TEXT("%s"), *Msg);
		if (GEngine) { GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, Msg); }
		return false;
	}

	Cutscene.Begin(MoveTemp(Lines));
	bInCutscene = true;
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	if (ALHCPlayerCharacter* C = Cast<ALHCPlayerCharacter>(GetPawn())) { C->SetRunning(false); }
	if (ShotCamera) { SetViewTargetWithBlend(ShotCamera, 1.f); }
	return true;
}

void ALHCPlayerController::EndCutsceneIfFinished()
{
	if (!bInCutscene || Cutscene.IsActive()) { return; }
	bInCutscene = false;
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	if (GetPawn()) { SetViewTargetWithBlend(GetPawn(), 0.8f); }
}
