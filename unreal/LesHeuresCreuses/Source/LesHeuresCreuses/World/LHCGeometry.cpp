#include "World/LHCGeometry.h"
#include "Algo/Reverse.h"

namespace
{
	/** Ajoute un triangle dont la face avant regarde dans le sens de Desired (UE : face avant = cross(b-a, c-a)). */
	void AddTriangle(FLHCMeshData& M, const FVector& A, const FVector& B, const FVector& C, const FVector& Desired)
	{
		const bool bFlip = FVector::DotProduct(FVector::CrossProduct(B - A, C - A), Desired) < 0.0;
		const int32 Base = M.Vertices.Num();
		M.Vertices.Add(A);
		M.Vertices.Add(bFlip ? C : B);
		M.Vertices.Add(bFlip ? B : C);
		for (int32 i = 0; i < 3; ++i)
		{
			M.Normals.Add(Desired);
			M.UVs.Add(FVector2D::ZeroVector);
			M.Colors.Add(FLinearColor::White);
			M.Tangents.Add(FProcMeshTangent(1.f, 0.f, 0.f));
			M.Triangles.Add(Base + i);
		}
	}

	bool PointInTriangle(const FVector2D& P, const FVector2D& A, const FVector2D& B, const FVector2D& C)
	{
		auto Side = [](const FVector2D& U, const FVector2D& V, const FVector2D& W)
		{
			return (V.X - U.X) * (W.Y - U.Y) - (V.Y - U.Y) * (W.X - U.X);
		};
		const double D1 = Side(A, B, P), D2 = Side(B, C, P), D3 = Side(C, A, P);
		const bool bNeg = D1 < 0 || D2 < 0 || D3 < 0;
		const bool bPos = D1 > 0 || D2 > 0 || D3 > 0;
		return !(bNeg && bPos);
	}
}

double LHCPolygonSignedArea(const TArray<FVector2D>& Poly)
{
	double Sum = 0.0;
	for (int32 i = 0, n = Poly.Num(); i < n; ++i)
	{
		const FVector2D& A = Poly[i];
		const FVector2D& B = Poly[(i + 1) % n];
		Sum += A.X * B.Y - B.X * A.Y;
	}
	return Sum * 0.5;
}

bool LHCTriangulate(const TArray<FVector2D>& Poly, TArray<int32>& OutIndices)
{
	OutIndices.Reset();
	const int32 N = Poly.Num();
	if (N < 3 || FMath::Abs(LHCPolygonSignedArea(Poly)) < KINDA_SMALL_NUMBER) { return false; }

	TArray<int32> Idx;
	for (int32 i = 0; i < N; ++i) { Idx.Add(i); }
	if (LHCPolygonSignedArea(Poly) < 0.0) { Algo::Reverse(Idx); } // anti-horaire

	int32 Guard = N * N + 10;
	while (Idx.Num() > 3 && Guard-- > 0)
	{
		bool bClipped = false;
		for (int32 k = 0; k < Idx.Num(); ++k)
		{
			const int32 Ia = Idx[(k + Idx.Num() - 1) % Idx.Num()], Ib = Idx[k], Ic = Idx[(k + 1) % Idx.Num()];
			const FVector2D &A = Poly[Ia], &B = Poly[Ib], &C = Poly[Ic];
			if ((B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X) <= 0.0) { continue; } // sommet rentrant
			bool bEar = true;
			for (int32 j : Idx)
			{
				if (j == Ia || j == Ib || j == Ic) { continue; }
				if (PointInTriangle(Poly[j], A, B, C)) { bEar = false; break; }
			}
			if (!bEar) { continue; }
			OutIndices.Append({ Ia, Ib, Ic });
			Idx.RemoveAt(k);
			bClipped = true;
			break;
		}
		if (!bClipped)
		{
			// Contour auto-intersecté : on finit en éventail plutôt que d'échouer.
			for (int32 k = 1; k + 1 < Idx.Num(); ++k) { OutIndices.Append({ Idx[0], Idx[k], Idx[k + 1] }); }
			return true;
		}
	}
	if (Idx.Num() == 3) { OutIndices.Append({ Idx[0], Idx[1], Idx[2] }); }
	return OutIndices.Num() >= 3;
}

void LHCAppendBuilding(FLHCMeshData& Mesh, const TArray<FVector2D>& Footprint, float HeightCm)
{
	TArray<int32> Roof;
	if (!LHCTriangulate(Footprint, Roof)) { return; }

	TArray<FVector2D> P = Footprint;
	if (LHCPolygonSignedArea(P) < 0.0) { Algo::Reverse(P); } // anti-horaire : normale sortante = (dy, -dx)

	for (int32 i = 0, n = P.Num(); i < n; ++i)
	{
		const FVector2D& A = P[i];
		const FVector2D& B = P[(i + 1) % n];
		const FVector2D D = B - A;
		if (D.SizeSquared() < 1.0) { continue; }
		const FVector Normal = FVector(D.Y, -D.X, 0.0).GetSafeNormal();
		const FVector A0(A.X, A.Y, 0.0), B0(B.X, B.Y, 0.0), A1(A.X, A.Y, HeightCm), B1(B.X, B.Y, HeightCm);
		AddTriangle(Mesh, A0, B0, B1, Normal);
		AddTriangle(Mesh, A0, B1, A1, Normal);
	}
	for (int32 t = 0; t + 2 < Roof.Num(); t += 3)
	{
		const FVector2D &A = Footprint[Roof[t]], &B = Footprint[Roof[t + 1]], &C = Footprint[Roof[t + 2]];
		AddTriangle(Mesh, FVector(A.X, A.Y, HeightCm), FVector(B.X, B.Y, HeightCm), FVector(C.X, C.Y, HeightCm), FVector::UpVector);
	}
}

void LHCAppendFrustum(FLHCMeshData& Mesh, const TArray<FVector2D>& InBottom, const TArray<FVector2D>& InTop, float Z0, float Z1)
{
	const int32 N = InBottom.Num();
	if (N < 3 || InTop.Num() != N) { return; }
	TArray<FVector2D> B = InBottom, T = InTop;
	if (LHCPolygonSignedArea(B) < 0.0) { Algo::Reverse(B); Algo::Reverse(T); }

	FVector2D Center = FVector2D::ZeroVector;
	for (const FVector2D& P : B) { Center += P; }
	Center /= N;

	for (int32 i = 0; i < N; ++i)
	{
		const int32 j = (i + 1) % N;
		const FVector A0(B[i].X, B[i].Y, Z0), B0(B[j].X, B[j].Y, Z0);
		const FVector A1(T[i].X, T[i].Y, Z1), B1(T[j].X, T[j].Y, Z1);
		const FVector2D Mid = (B[i] + B[j]) * 0.5;
		const FVector Out(Mid.X - Center.X, Mid.Y - Center.Y, 0.0);
		FVector Normal = FVector::CrossProduct(B0 - A0, A1 - A0);
		if (Normal.IsNearlyZero()) { Normal = FVector::CrossProduct(B0 - A0, B1 - A0); }
		Normal = Normal.GetSafeNormal();
		if (FVector::DotProduct(Normal, Out) < 0.0) { Normal = -Normal; }
		AddTriangle(Mesh, A0, B0, B1, Normal);
		AddTriangle(Mesh, A0, B1, A1, Normal);
	}
	TArray<int32> Cap;
	if (LHCTriangulate(T, Cap) && FMath::Abs(LHCPolygonSignedArea(T)) > 1.0)
	{
		for (int32 t = 0; t + 2 < Cap.Num(); t += 3)
		{
			AddTriangle(Mesh, FVector(T[Cap[t]].X, T[Cap[t]].Y, Z1), FVector(T[Cap[t + 1]].X, T[Cap[t + 1]].Y, Z1),
				FVector(T[Cap[t + 2]].X, T[Cap[t + 2]].Y, Z1), FVector::UpVector);
		}
	}
}

void LHCAppendBox8(FLHCMeshData& Mesh, const FVector (&V)[8])
{
	static const int32 Faces[6][4] = { {0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 4, 5}, {2, 3, 6, 7}, {0, 2, 4, 6}, {1, 3, 5, 7} };
	FVector Center = FVector::ZeroVector;
	for (const FVector& P : V) { Center += P; }
	Center /= 8.0;
	for (const auto& F : Faces)
	{
		const FVector FaceCenter = (V[F[0]] + V[F[1]] + V[F[2]] + V[F[3]]) * 0.25;
		const FVector Out = (FaceCenter - Center).GetSafeNormal();
		AddTriangle(Mesh, V[F[0]], V[F[1]], V[F[2]], Out);
		AddTriangle(Mesh, V[F[1]], V[F[3]], V[F[2]], Out);
	}
}

void LHCAppendRibbon(FLHCMeshData& Mesh, const TArray<FVector2D>& Line, float WidthCm, float ZCm)
{
	const double Half = WidthCm * 0.5;
	for (int32 i = 0; i + 1 < Line.Num(); ++i)
	{
		const FVector2D D = Line[i + 1] - Line[i];
		if (D.SizeSquared() < 1.0) { continue; }
		const FVector2D Left = FVector2D(-D.Y, D.X).GetSafeNormal() * Half;
		const FVector V0(Line[i].X + Left.X, Line[i].Y + Left.Y, ZCm);
		const FVector V1(Line[i].X - Left.X, Line[i].Y - Left.Y, ZCm);
		const FVector V2(Line[i + 1].X - Left.X, Line[i + 1].Y - Left.Y, ZCm);
		const FVector V3(Line[i + 1].X + Left.X, Line[i + 1].Y + Left.Y, ZCm);
		AddTriangle(Mesh, V0, V1, V2, FVector::UpVector);
		AddTriangle(Mesh, V0, V2, V3, FVector::UpVector);
	}
}
