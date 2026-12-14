#include "Navigation/LHCNavigationSettings.h"

void ULHCNavigationSettings::ClampSpeeds(float& Walk, float& Run)
{
	Walk = FMath::Clamp(Walk, 50.f, 600.f);
	Run = FMath::Clamp(Run, Walk + 50.f, 1200.f);
}

float ULHCNavigationSettings::GetWalkSpeed()
{
	const ULHCNavigationSettings* S = GetDefault<ULHCNavigationSettings>();
	float Walk = S->WalkSpeed, Run = S->RunSpeed;
	ClampSpeeds(Walk, Run);
	return Walk;
}

float ULHCNavigationSettings::GetRunSpeed()
{
	const ULHCNavigationSettings* S = GetDefault<ULHCNavigationSettings>();
	float Walk = S->WalkSpeed, Run = S->RunSpeed;
	ClampSpeeds(Walk, Run);
	return Run;
}
