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

/** Tronc de volume entre deux contours de même nombre de points (bas à Z0, haut à Z1), toit fermé. Unités : cm. */
LESHEURESCREUSES_API void LHCAppendFrustum(FLHCMeshData& Mesh, const TArray<FVector2D>& Bottom, const TArray<FVector2D>& Top, float Z0, float Z1);

/** Parallélépipède quelconque défini par 8 sommets (indice = a*4 + b*2 + c). */
LESHEURESCREUSES_API void LHCAppendBox8(FLHCMeshData& Mesh, const FVector (&V)[8]);

/** Ruban plat le long d'une polyligne (rues, fleuve). Largeur et altitude en cm. */
LESHEURESCREUSES_API void LHCAppendRibbon(FLHCMeshData& Mesh, const TArray<FVector2D>& Line, float WidthCm, float ZCm);
