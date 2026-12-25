#include "Gen/SjezdGen.h"

#include "SjezdSim/Const.h"
#include "SjezdUnits.h"

using sjezd::Prop;
using sjezd::TrackFrame;
using SjezdUnits::AtHeight;
using SjezdUnits::BasisAt;
using SjezdUnits::CM;
using SjezdUnits::FBasis;

namespace SjezdGenDetail
{
	constexpr double Slice = 1.0;
	// piste
	constexpr int32 PisteCols = 65, PisteEdgeCols = 8;
	constexpr double NetGap = 4.0, SideWidth = 40.0;
	// trough
	constexpr int32 IcePoints = 28;
	constexpr double WallH = 0.55, LipExtra = 0.15, Shell = 0.25;
	constexpr double RibStep = 2.0, RibHalf = 0.03, SupportStep = 12.0, SupportHalf = 0.2;

	/** Slices every metre plus the exact segment boundaries, where the slope breaks and the outer side may flip. */
	TArray<double> Stations(const TrackFrame& Frame)
	{
		const double End = Frame.length() - 0.01;
		TArray<double> Raw{End};
		for (const TrackFrame::Seg& Seg : Frame.segs()) Raw.Add(Seg.s0);
		for (double S = 0.0; S < End; S += Slice) Raw.Add(S);
		Raw.Sort();
		TArray<double> Out;
		for (double S : Raw)
		{
			if (Out.IsEmpty() || S - Out.Last() > 1e-6) Out.Add(S);
		}
		return Out;
	}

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

	/** Cross-section of the trough from left to right: wall top, ice points, wall top. */
	struct FSection
	{
		struct FPoint { double Lat, H, Beta; }; // Beta signed, + = wall on the right
		TArray<FPoint, TInlineAllocator<IcePoints + 2>> Points;
		double Out;
		FPoint Lip;
	};

	FSection SectionAt(const TrackFrame& Frame, double S)
	{
		const double B = Frame.bank(S), Rho = Frame.prop(Prop::rho, S, 0.0), Uw = sjezd::ICE.W / 2.0;
		const double Q = FMath::Min(1.0, 2.0 * B);
		const double WEnd = sjezd::trough_profile(0.0, B, Rho, Uw).w_lip + LipExtra * Q;
		FSection Sec;
		Sec.Out = sjezd::sign(Frame.kappa(S));
		Sec.Points.Add({-Sec.Out * Uw, WallH, 0.0});
		for (int32 I = 0; I < IcePoints; ++I)
		{
			const sjezd::TroughPoint T = sjezd::trough_profile(-Uw + (WEnd + Uw) * I / (IcePoints - 1), B, Rho, Uw);
			Sec.Points.Add({Sec.Out * T.d, T.h, Sec.Out * T.beta});
		}
		Sec.Lip = Sec.Points.Last();
		// the vertical outer wall of the straights shrinks to nothing as the banked wall grows
		const double Up = WallH * (1.0 - Q);
		Sec.Points.Add({Sec.Lip.Lat - FMath::Sin(Sec.Lip.Beta) * Up, Sec.Lip.H + FMath::Cos(Sec.Lip.Beta) * Up, Sec.Lip.Beta});
		if (Sec.Out < 0.0) Algo::Reverse(Sec.Points);
		return Sec;
	}

	/** The same section moved outwards by the thickness of the concrete, closed at both wall tops. */
	TArray<FVector2D> ShellOf(const FSection& Sec)
	{
		auto P = [&Sec](int32 I) { return FVector2D(Sec.Points[I].Lat, Sec.Points[I].H); };
		auto Down = [&Sec](int32 I) { return FVector2D(FMath::Sin(Sec.Points[I].Beta), -FMath::Cos(Sec.Points[I].Beta)) * Shell; };
		const int32 N = Sec.Points.Num();
		const FVector2D L = (P(1) - P(2)).GetSafeNormal() * Shell, R = (P(N - 2) - P(N - 3)).GetSafeNormal() * Shell;
		TArray<FVector2D> S{P(0), P(0) + L, P(1) + L + Down(1)};
		for (int32 I = 2; I < N - 2; ++I) S.Add(P(I) + Down(I));
		S.Append({P(N - 2) + R + Down(N - 2), P(N - 1) + R, P(N - 1)});
		return S;
	}

	void AddFinish(const FVector& Foot, const FVector& F, const FVector& R, const FVector& Up, double Width, double Height, double Bar, double Post, FSjezdMesh& M)
	{
		M.AddBox(Foot + Up * (Height * CM), F * 10.0, R * (Width / 2.0 * CM), Up * (Bar / 2.0 * CM));
		for (double Side : {-1.0, 1.0})
		{
			M.AddBox(Foot + (R * (Side * Width / 2.0) + Up * (Height / 2.0)) * CM, F * (Post / 2.0 * CM), R * (Post / 2.0 * CM), Up * (Height / 2.0 * CM));
		}
	}
}

double SjezdGen::TroughLip(const TrackFrame& Frame, double S)
{
	return sjezd::trough_profile(0.0, Frame.bank(S), Frame.prop(Prop::rho, S, 0.0), sjezd::ICE.W / 2.0).w_lip;
}

TArray<FSjezdMesh> SjezdGen::BuildPiste(const sjezd::Piste& Piste)
{
	using namespace SjezdGenDetail;
	const TrackFrame& Frame = Piste.frame;
	TArray<FSjezdMesh> Out;

	FSjezdGrid Snow;
	Snow.Cols = PisteCols;
	for (double S : Stations(Frame))
	{
		const double W = Frame.prop(Prop::W, S), Edge = W / 2.0 + NetGap;
		// the lip itself, painted over 4 m so that it can be seen in time
		double Lip = 0.0;
		for (double L : Piste.lips) Lip = FMath::Max(Lip, FMath::Abs(S - L) <= 2.0 ? 1.0 : 0.0);
		for (int32 I = 0; I < PisteCols; ++I)
		{
			// 8 columns on each slope, the rest evenly between the nets
			const int32 FromEdge = FMath::Min(I, PisteCols - 1 - I);
			const double Side = I < PisteCols / 2 ? -1.0 : 1.0;
			const double Beyond = FMath::Max(0.0, 1.0 - static_cast<double>(FromEdge) / PisteEdgeCols) * (SideWidth - NetGap);
			const double Inside = FMath::Lerp(-Edge, Edge, static_cast<double>(I - PisteEdgeCols) / (PisteCols - 1 - 2 * PisteEdgeCols));
			const double U = Beyond > 0.0 ? Side * (Edge + Beyond) : Inside;
			// 3 m up over 15 m, then 4 m over the rest
			const double Rise = 3.0 * FMath::Min(Beyond / 15.0, 1.0) + 4.0 * FMath::Max(0.0, Beyond - 15.0) / (SideWidth - NetGap - 15.0);
			const double Y = Piste.surface_y(S, FMath::Clamp(U, -Edge, Edge)) + Rise;
			FSjezdVertex& V = Snow.Vertices.AddDefaulted_GetRef();
			V.Pos = AtHeight(Frame, S, U, Y);
			V.UV = FVector2f(U, S);
			V.Color = FVector4f(1.0 - Frame.prop(Prop::grip, S), 1.0, FMath::Clamp((FMath::Abs(U) - W / 2.0) / NetGap, 0.0, 1.0), FMath::Abs(U) <= W / 2.0 ? Lip : 0.0);
		}
	}
	Snow.ComputeNormals();
	Snow.Emit(ESjezdPart::Snow, PieceLength, Out);

	FSjezdMesh Red, Blue, Net;
	Red.Part = ESjezdPart::GateRed;
	Blue.Part = ESjezdPart::GateBlue;
	Net.Part = ESjezdPart::Net;
	for (size_t I = 0; I < Piste.gates.size(); ++I)
	{
		const sjezd::Gate& G = Piste.gates[I];
		const FBasis B = BasisAt(Frame, G.s);
		for (double Side : {-1.0, 1.0})
		{
			const double U = G.uc + Side * (G.hw + 0.4);
			(I % 2 == 0 ? Red : Blue).AddBox(AtHeight(Frame, G.s, U, Piste.surface_y(G.s, U) + 0.9), B.F * 4.0, B.R * 40.0, FVector::UpVector * 70.0);
		}
	}
	const double W = Frame.prop(Prop::W, Piste.s_fin);
	const FBasis Fin = BasisAt(Frame, Piste.s_fin);
	AddFinish(Fin.C, Fin.F, Fin.R, FVector::UpVector, W + 2.0, 5.0, 1.2, 0.3, Red);

	for (double Side : {-1.0, 1.0})
	{
		FVector Prev = FVector::ZeroVector;
		for (double S = 0.0; S < Frame.length(); S += 5.0)
		{
			const double U = Side * (Frame.prop(Prop::W, S) / 2.0 + NetGap);
			const FVector Foot = AtHeight(Frame, S, U, Piste.surface_y(S, U));
			const FVector Top = Foot + FVector::UpVector * 160.0;
			Net.AddBar(Foot, Top, 3.0);
			if (S > 0.0) Net.AddBar(Prev, Top, 2.0);
			Prev = Top;
		}
	}
	Out.Append({MoveTemp(Red), MoveTemp(Blue), MoveTemp(Net)});

	FGround Ground{{}, 3.0, 0.45, 60.0};
	constexpr double Cell = 16.0;
	for (double S = 0.0; S < Frame.length(); S += 4.0)
	{
		const FVector C = BasisAt(Frame, S).C / CM;
		// lower than the outer edge of the slope up to one cell behind it
		Ground.Points.Add({FVector2D(C), C.Z, Frame.prop(Prop::W, S) / 2.0 + SideWidth - Cell});
	}
	Ground.Build(Cell, 300.0, Out);
	return Out;
}

TArray<FSjezdMesh> SjezdGen::BuildTrough(const sjezd::Trough& Trough)
{
	using namespace SjezdGenDetail;
	const TrackFrame& Frame = Trough.frame;
	TArray<FSjezdMesh> Out;

	FSjezdGrid Left, Ice, Right, Concrete;
	Left.Cols = Right.Cols = 2;
	Ice.Cols = IcePoints;
	Concrete.Cols = IcePoints + 4;
	for (double S : Stations(Frame))
	{
		const FSection Sec = SectionAt(Frame, S);
		const FBasis B = BasisAt(Frame, S);
		const int32 N = Sec.Points.Num();
		auto Add = [&](FSjezdGrid& G, int32 I, float Shade)
		{
			const FSection::FPoint& P = Sec.Points[I];
			FSjezdVertex& V = G.Vertices.AddDefaulted_GetRef();
			V.Pos = B.At(P.Lat, P.H);
			V.UV = FVector2f(P.Lat, S);
			V.Color = FVector4f(1.0f, Shade, 0.0f, 0.0f);
		};
		Add(Left, 0, 0.65f);
		Add(Left, 1, 0.65f);
		// steeper ice is darker, so the wall height reads without textures
		for (int32 I = 1; I < N - 1; ++I) Add(Ice, I, 1.0f - 0.3f * FMath::Min(1.0, FMath::Abs(Sec.Points[I].Beta) / 1.6));
		Add(Right, N - 2, 0.65f);
		Add(Right, N - 1, 0.65f);
		for (const FVector2D& P : ShellOf(Sec))
		{
			FSjezdVertex& V = Concrete.Vertices.AddDefaulted_GetRef();
			V.Pos = B.At(P.X, P.Y);
			V.UV = FVector2f(P.X, S);
		}
	}
	for (FSjezdGrid* G : {&Left, &Ice, &Right, &Concrete}) G->ComputeNormals();
	// seen from outside and below
	for (FSjezdVertex& V : Concrete.Vertices) V.Normal = -V.Normal;
	for (const FSjezdGrid* G : {&Left, &Ice, &Right}) G->Emit(ESjezdPart::Ice, PieceLength, Out);
	const int32 FirstConcrete = Out.Num();
	Concrete.Emit(ESjezdPart::Concrete, PieceLength, Out);
	for (int32 I = FirstConcrete; I < Out.Num(); ++I)
	{
		for (FIntVector3& T : Out[I].Triangles) Swap(T.Y, T.Z);
	}

	FGround Ground{{}, 3.0, 0.8, 10.0};
	constexpr double Cell = 12.0;
	for (double S = 0.0; S < Frame.length(); S += 4.0)
	{
		const FVector C = BasisAt(Frame, S).C / CM;
		Ground.Points.Add({FVector2D(C), C.Z, 2.0 * Cell});
	}

	// supports down to the ground, moved aside where the Kruh bridges a lower part of the track
	FSjezdMesh Supports;
	Supports.Part = ESjezdPart::Concrete;
	auto Blocked = [&Ground](const FVector& Top)
	{
		return Ground.Points.ContainsByPredicate([&](const FGround::FPoint& Q)
			{ return Q.Z < Top.Z / CM - 1.5 && FVector2D::Distance(Q.P, FVector2D(Top) / CM) < 4.0; });
	};
	for (double S = 6.0; S < Frame.length(); S += SupportStep)
	{
		for (double Shift : {0.0, 3.0, -3.0, 5.0, -5.0})
		{
			const FBasis B = BasisAt(Frame, S + Shift);
			const FVector Top = B.At(0.0, -Shell);
			if (Blocked(Top)) continue;
			const double Bottom = (Ground.Height(FVector2D(Top) / CM) - 1.5) * CM;
			const double Half = (Top.Z - Bottom) / 2.0;
			const FVector Fwd = FVector(B.F.X, B.F.Y, 0.0).GetSafeNormal();
			Supports.AddBox(Top - FVector::UpVector * Half, Fwd * (SupportHalf * CM), B.R * (2.0 * SupportHalf * CM), FVector::UpVector * Half);
			break;
		}
	}
	Out.Add(MoveTemp(Supports));

	// roof ribs over the turns: from the lip over the track down to the inner wall
	FSjezdMesh Ribs;
	Ribs.Part = ESjezdPart::Ribs;
	for (double S = 0.0; S < Frame.length(); S += RibStep)
	{
		if (Frame.bank(S) <= 0.3) continue;
		const FSection Sec = SectionAt(Frame, S);
		const FBasis B = BasisAt(Frame, S);
		const FVector2D P0(Sec.Lip.Lat, Sec.Lip.H), P1(Sec.Lip.Lat * 0.35, Sec.Lip.H + 1.0), P2(-Sec.Out, 2.4);
		FVector Prev = B.At(P0.X, P0.Y);
		for (int32 K = 1; K <= 10; ++K)
		{
			const double T = K / 10.0, U = 1.0 - T;
			const FVector2D P = P0 * (U * U) + P1 * (2.0 * U * T) + P2 * (T * T);
			const FVector Next = B.At(P.X, P.Y);
			Ribs.AddBar(Prev, Next, RibHalf * CM);
			Prev = Next;
		}
		Ribs.AddBar(Prev, B.At(-Sec.Out, WallH), RibHalf * CM);
	}
	Out.Add(MoveTemp(Ribs));

	FSjezdMesh Finish;
	Finish.Part = ESjezdPart::GateRed;
	const FBasis Fin = BasisAt(Frame, Trough.s_fin);
	AddFinish(Fin.C, Fin.F, Fin.R, Fin.N, 2.4, 2.9, 0.5, 0.15, Finish);
	Out.Add(MoveTemp(Finish));

	Ground.Build(Cell, 180.0, Out);
	return Out;
}
