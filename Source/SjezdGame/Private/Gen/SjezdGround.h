// Coarse terrain around a track.
#pragma once

#include "Gen/SjezdMesh.h"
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

	constexpr double PisteGroundCell = 16.0;
	FGround PisteGround(const sjezd::Piste& Piste);
}
