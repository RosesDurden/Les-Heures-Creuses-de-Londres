#include "Navigation/LHCGameMode.h"
#include "Navigation/LHCHUD.h"
#include "Navigation/LHCPlayerCharacter.h"
#include "Navigation/LHCPlayerController.h"

ALHCGameMode::ALHCGameMode()
{
	DefaultPawnClass = ALHCPlayerCharacter::StaticClass();
	PlayerControllerClass = ALHCPlayerController::StaticClass();
	HUDClass = ALHCHUD::StaticClass();
}
