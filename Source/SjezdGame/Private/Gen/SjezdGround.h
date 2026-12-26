// Coarse terrain around a track.
#pragma once

#include "Gen/SjezdMesh.h"
#include "SjezdSim/Piste.h"
#include "SjezdSim/Trough.h"
#include "SjezdUnits.h"

namespace SjezdGen
{
	using SjezdUnits::CM;

	/** Ground that stays below every part of a track. */
	struct FGround
	{
		struct FPoint { FVector2D P; double Z, Clear; };
		TArray<FPoint> Points; // [m]
		double Drop, Slope, Cap;

		double Height(const FVector2D& At) const
		{
			double H = UE_BIG_NUMBER, Near = UE_BIG_NUMBER, NearZ = 0.0;
			for (const FPoint& Q : Points)
			{
				const double D = FVector2D::Distance(Q.P, At);
				H = FMath::Min(H, Q.Z - Drop + Slope * FMath::Max(0.0, D - Q.Clear));
				if (D < Near)
				{
					Near = D;
					NearZ = Q.Z;
				}
			}
			return FMath::Min(H, NearZ + Cap);
		}

		/** Height of the coarse triangles made by Build, for things that stand on them. */
		double MeshHeight(const FVector2D& At, double Cell, double Margin) const
		{
			FBox2D Box(ForceInit);
			for (const FPoint& Q : Points) Box += Q.P;
			const FVector2D G = (At - Box.ExpandBy(Margin).Min) / Cell, I(FMath::Floor(G.X), FMath::Floor(G.Y)), F = G - I;
			auto H = [&](double X, double Y) { return Height(Box.ExpandBy(Margin).Min + (I + FVector2D(X, Y)) * Cell); };
			const double A = H(0, 0), C = H(1, 1);
			// the diagonal runs from (0, 0) to (1, 1)
			if (F.X > F.Y) return A + (H(1, 0) - A) * F.X + (C - H(1, 0)) * F.Y;
			return A + (H(0, 1) - A) * F.Y + (C - H(0, 1)) * F.X;
		}

		void Build(double Cell, double Margin, TArray<FSjezdMesh>& Out) const
		{
			FBox2D Box(ForceInit);
			for (const FPoint& Q : Points) Box += Q.P;
			Box = Box.ExpandBy(Margin);
			const int32 Nx = FMath::CeilToInt32(Box.GetSize().X / Cell), Ny = FMath::CeilToInt32(Box.GetSize().Y / Cell);
			FSjezdGrid Grid;
			Grid.Cols = Ny + 1;
			for (int32 I = 0; I <= Nx; ++I)
			{
				for (int32 K = 0; K <= Ny; ++K)
				{
					const FVector2D P = Box.Min + FVector2D(I, K) * Cell;
					FSjezdVertex& V = Grid.Vertices.AddDefaulted_GetRef();
					V.Pos = FVector(P, Height(P)) * CM;
					V.UV = FVector2f(P.Y, P.X);
					V.Color = FVector4f(0, 1, 1, 0);
				}
			}
			Grid.ComputeNormals();
			Grid.Emit(ESjezdPart::Ground, 400.0, Out);
		}
	};

	constexpr double PisteGroundCell = 16.0, PisteGroundMargin = 300.0;
	FGround PisteGround(const sjezd::Piste& Piste);
	constexpr double TroughGroundCell = 12.0, TroughGroundMargin = 180.0;
	FGround TroughGround(const sjezd::Trough& Trough);
}
