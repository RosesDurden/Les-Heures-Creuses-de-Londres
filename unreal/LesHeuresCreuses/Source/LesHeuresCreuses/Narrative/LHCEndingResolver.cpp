#include "Narrative/LHCEndingResolver.h"

ELHCEnding ULHCEndingResolver::Resolve(const FLHCDecisions& D)
{
	auto Is = [](const FName& Value, const TCHAR* Expected) { return Value == FName(Expected); };

	if (Is(D.B, TEXT("course")) && Is(D.D, TEXT("report")) && Is(D.S, TEXT("garder")) && Is(D.E, TEXT("hotel")))
	{
		return ELHCEnding::Solitude;
	}

	const bool bMarcheTenu = !Is(D.G, TEXT("refus")) && Is(D.H, TEXT("retrait"));
	const bool bFacade = Is(D.G, TEXT("poste")) && Is(D.H, TEXT("loge"))
		&& (Is(D.D, TEXT("report")) || Is(D.S, TEXT("garder")));
	if (bMarcheTenu || bFacade)
	{
		return ELHCEnding::Illusion;
	}

	if (Is(D.H, TEXT("retrait")) && (Is(D.D, TEXT("report")) || Is(D.F, TEXT("sortir"))))
	{
		return ELHCEnding::Boucle;
	}

	const bool bAccompagne = Is(D.A, TEXT("collectif")) || Is(D.B, TEXT("kit")) || Is(D.E, TEXT("frere"));
	const bool bParole = Is(D.H, TEXT("tribune")) || (Is(D.H, TEXT("loge")) && !Is(D.G, TEXT("argent")));
	if (bParole && bAccompagne && Is(D.C, TEXT("joint")) && Is(D.D, TEXT("parler"))
		&& Is(D.S, TEXT("rendre")) && Is(D.F, TEXT("entrer")))
	{
		return ELHCEnding::Renaissance;
	}

	return ELHCEnding::Acceptation;
}
