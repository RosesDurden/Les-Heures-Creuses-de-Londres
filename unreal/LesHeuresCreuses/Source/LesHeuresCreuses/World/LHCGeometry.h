#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

/** Géométrie brute d'une section de maillage (unités Unreal, cm). */
struct LESHEURESCREUSES_API FLHCMeshData
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	int32 NumTriangles() const { return Triangles.Num() / 3; }
};

/** Aire signée (positive si le contour est anti-horaire dans le plan X/Y). */
LESHEURESCREUSES_API double LHCPolygonSignedArea(const TArray<FVector2D>& Poly);

/** Découpe en triangles (oreilles) : indices dans Poly, orientés anti-horaires. Faux si dégénéré. */
LESHEURESCREUSES_API bool LHCTriangulate(const TArray<FVector2D>& Poly, TArray<int32>& OutIndices);

/** Bâtiment extrudé : murs + toit plat. Contour en cm, hauteur en cm. */
LESHEURESCREUSES_API void LHCAppendBuilding(FLHCMeshData& Mesh, const TArray<FVector2D>& Footprint, float HeightCm);

/** Ruban plat le long d'une polyligne (rues, fleuve). Largeur et altitude en cm. */
LESHEURESCREUSES_API void LHCAppendRibbon(FLHCMeshData& Mesh, const TArray<FVector2D>& Line, float WidthCm, float ZCm);
