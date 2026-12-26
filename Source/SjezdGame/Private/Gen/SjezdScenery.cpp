#include "Gen/SjezdScenery.h"

#include "Gen/SjezdGen.h"
#include "Gen/SjezdGround.h"
#include "Math/RandomStream.h"
#include "Misc/Crc.h"
#include "Play/SjezdRun.h"

using sjezd::Prop;
using sjezd::TrackFrame;
using SjezdUnits::AtHeight;
using SjezdUnits::BasisAt;
using SjezdUnits::CM;
using SjezdUnits::FBasis;

namespace SjezdSceneryDetail
{
	const FVector X = FVector::ForwardVector, Y = FVector::RightVector, Z = FVector::UpVector;

	const FVector4f Red(0.62f, 0.012f, 0.012f, 0.0f), Blue(0.008f, 0.05f, 0.50f, 0.0f), White(0.80f, 0.80f, 0.82f, 0.0f), Dark(0.02f, 0.022f, 0.03f, 0.0f);
	const FVector4f Wood(0.16f, 0.085f, 0.045f, 0.0f), Metal(0.32f, 0.34f, 0.37f, 0.0f), Orange(0.85f, 0.14f, 0.005f, 0.0f), Navy(0.012f, 0.03f, 0.11f, 0.0f);

	FSjezdProp NewProp(const TCHAR* Name, double Cull = 0.0)
	{
		FSjezdProp P;
		P.Name = Name;
		P.Mesh.Part = ESjezdPart::Props;
		P.Cull = Cull;
		return P;
	}

	/** Stands upright, X along the track. */
	FTransform Upright(const FVector& Pos, const FVector& Forward, double Scale = 1.0)
	{
		return FTransform(FRotationMatrix::MakeFromXZ(FVector(Forward.X, Forward.Y, 0.0).GetSafeNormal(), Z).ToQuat(), Pos, FVector(Scale));
	}

	/** Spruce: drooping star-shaped tiers, snow heavier towards the tips. 100 = 1 m. */
	void AddTree(FSjezdMesh& M, double Height, double Radius, int32 Tiers, FRandomStream& Random)
	{
		int32 First = M.Vertices.Num();
		M.AddLathe(FVector(0, 0, -60.0), Z, {FVector2D(0, 0.024 * Height), FVector2D(0.22 * Height + 60.0, 0.018 * Height)}, 6);
		M.Paint(First, FVector4f(0.075f, 0.045f, 0.03f, 0.0f));
		for (int32 T = 0; T < Tiers; ++T)
		{
			const double F = static_cast<double>(T) / Tiers;
			const double Bottom = Height * FMath::Lerp(0.09, 0.86, F), Rise = Height * FMath::Lerp(0.27, 0.14, F), R = Radius * FMath::Pow(1.0 - F, 0.85) + 0.02 * Height;
			constexpr int32 Arms = 9;
			const double Turn = Random.FRandRange(0.0, UE_DOUBLE_TWO_PI);
			TArray<FVector, TInlineAllocator<2 * Arms>> Ring;
			for (int32 I = 0; I < 2 * Arms; ++I)
			{
				const double A = Turn + UE_DOUBLE_PI * I / Arms;
				const double Reach = R * (I % 2 ? 0.52 : 1.0) * Random.FRandRange(0.82, 1.08);
				Ring.Add(FVector(FMath::Cos(A) * Reach, FMath::Sin(A) * Reach, Bottom + (I % 2 ? 0.3 : 0.0) * Rise + Random.FRandRange(-0.05, 0.05) * Rise));
			}
			const FVector Top(0.0, 0.0, Bottom + Rise);
			const float Shade = Random.FRandRange(0.8f, 1.15f);
			for (int32 I = 0; I < 2 * Arms; ++I)
			{
				const FVector A = Ring[I], B = Ring[(I + 1) % (2 * Arms)];
				const FVector N = FVector::CrossProduct(B - A, Top - A).GetSafeNormal() * (((B - A) ^ (Top - A)).Z < 0.0 ? -1.0 : 1.0);
				const int32 Base = M.Vertices.Num();
				for (const FVector& P : {A, B, Top})
				{
					FSjezdVertex& V = M.Vertices.AddDefaulted_GetRef();
					V.Pos = P;
					// rounder than the facet, otherwise the tiers flicker in the low sun
					V.Normal = (N + FVector(P.X, P.Y, 0.0).GetSafeNormal() * 0.4).GetSafeNormal();
					V.Tangent = FVector::VectorPlaneProject(Y, V.Normal).GetSafeNormal(UE_SMALL_NUMBER, X);
					V.Color = P == Top ? FVector4f(0.010f, 0.022f, 0.016f, 0.25f) : FVector4f(0.022f * Shade, 0.050f * Shade, 0.030f * Shade, 0.95f);
				}
				M.Triangles.Add((FVector::CrossProduct(Top - A, B - A) | N) > 0.0 ? FIntVector3(Base, Base + 1, Base + 2) : FIntVector3(Base, Base + 2, Base + 1));
			}
		}
	}

	/** Gate marker on the right side of a gate, origin at the inner pole. */
	void AddGate(FSjezdMesh& M, const FVector4f& Color)
	{
		for (double Side : {0.0, 75.0})
		{
			const int32 First = M.Vertices.Num();
			M.AddLathe(FVector(0, Side, -30.0), Z, {FVector2D(0, 2.0), FVector2D(222.0, 2.0), FVector2D(224.0, 0.0)}, 8);
			M.Paint(First, Color);
		}
		const int32 First = M.Vertices.Num();
		// cloth between the poles, bulged by the wind
		constexpr int32 N = 6;
		for (int32 I = 0; I < N; ++I)
		{
			auto P = [](double T, double H) { return FVector(9.0 * FMath::Sin(UE_DOUBLE_PI * T) * (0.6 + 0.4 * H / 170.0), 75.0 * T, H); };
			const double T0 = static_cast<double>(I) / N, T1 = static_cast<double>(I + 1) / N;
			M.AddQuad(P(T0, 85.0), P(T0, 172.0), P(T1, 172.0), P(T1, 85.0));
		}
		M.Paint(First, Color);
	}

	/** Board seen from -Y, 8 m long along X. */
	void AddBanner(FSjezdMesh& M, const TCHAR* Text, const FVector4f& Color)
	{
		int32 First = M.Vertices.Num();
		M.AddBox(FVector(0, 0, 65.0), X * 400.0, Y * 2.5, Z * 50.0);
		M.Paint(First, Color);
		First = M.Vertices.Num();
		constexpr double Size = 58.0;
		M.AddText(Text, FVector(FSjezdMesh::TextWidth(Text, Size) / 2.0, -4.0, 65.0 + Size / 2.0), -X, -Z, Size, 3.0);
		M.Paint(First, White);
	}

	/** Arch over the piste seen from -X: posts, beam and letters. */
	void AddArch(FSjezdMesh& M, double Width, double Clear, double Beam, const TCHAR* Text, const FVector4f& Color)
	{
		int32 First = M.Vertices.Num();
		for (double Side : {-1.0, 1.0})
		{
			const FVector Foot(0.0, Side * Width / 2.0, -200.0);
			M.AddLathe(Foot, Z, {FVector2D(0, 45.0), FVector2D(200.0 + Clear + Beam, 38.0), FVector2D(230.0 + Clear + Beam, 0.0)}, 10);
		}
		M.AddBox(FVector(0, 0, Clear + Beam / 2.0), X * 30.0, Y * (Width / 2.0), Z * (Beam / 2.0));
		M.Paint(First, Color);
		First = M.Vertices.Num();
		const double Size = Beam * 0.68;
		M.AddText(Text, FVector(-32.0, -FSjezdMesh::TextWidth(Text, Size) / 2.0, Clear + Beam / 2.0 + Size / 2.0), Y, -Z, Size, 8.0);
		M.Paint(First, White);
		First = M.Vertices.Num();
		M.AddBox(FVector(0, 0, Clear + Beam + 10.0), X * 40.0, Y * (Width / 2.0), Z * 10.0); // snow on the beam
		M.Paint(First, White);
	}

	/** Terrace with people, 40 m along X, rising towards +Y. */
	void AddStand(FSjezdMesh& M, FRandomStream& Random)
	{
		constexpr int32 Rows = 7;
		for (int32 R = 0; R < Rows; ++R)
		{
			int32 First = M.Vertices.Num();
			const double Top = 80.0 + 55.0 * R;
			M.AddBox(FVector(0, 90.0 * R, Top / 2.0 - 150.0), X * 2000.0, Y * 45.0, Z * (Top / 2.0 + 150.0));
			M.Paint(First, FVector4f(0.30f, 0.32f, 0.36f, 0.0f));
			for (double Along = -1950.0; Along < 1950.0; Along += Random.FRandRange(48.0, 95.0))
			{
				static const FVector4f Coats[] = {Red, Blue, Navy, Orange, White, Dark, FVector4f(0.03f, 0.25f, 0.10f, 0.0f), FVector4f(0.55f, 0.38f, 0.02f, 0.0f)};
				const double H = Random.FRandRange(125.0, 150.0), Turn = Random.FRandRange(-6.0, 6.0);
				First = M.Vertices.Num();
				M.AddLathe(FVector(Along, 90.0 * R + Turn, Top), Z, {FVector2D(0, 15.0), FVector2D(H * 0.6, 24.0), FVector2D(H, 11.0)}, 6);
				M.Paint(First, Coats[Random.RandHelper(UE_ARRAY_COUNT(Coats))]);
				First = M.Vertices.Num();
				M.AddLathe(FVector(Along, 90.0 * R + Turn, Top + H), Z, {FVector2D(0, 7.0), FVector2D(10.0, 12.0), FVector2D(20.0, 10.0), FVector2D(27.0, 0.0)}, 6);
				M.Paint(First, Random.FRand() < 0.5f ? Coats[Random.RandHelper(UE_ARRAY_COUNT(Coats))] : FVector4f(0.45f, 0.26f, 0.18f, 0.0f));
			}
		}
	}

	double Ridged(const FVector2D& P)
	{
		double Sum = 0.0, Amp = 0.55, Prev = 1.0;
		FVector2D Q = P;
		for (int32 O = 0; O < 6; ++O)
		{
			const double N = FMath::Square(1.0 - FMath::Abs(static_cast<double>(FMath::PerlinNoise2D(Q))));
			Sum += Amp * N * Prev;
			Prev = N;
			Amp *= 0.5;
			Q = Q.GetRotated(37.0) * 2.03 + FVector2D(17.1, 5.3);
		}
		return Sum;
	}

	/** Valley and ridges up to 9 km away; dips under the finer ground near the track. */
	FSjezdGrid Mountains(const SjezdGen::FGround& Ground)
	{
		constexpr int32 N = 240;
		constexpr double Reach = 9000.0;
		FBox2D Box(ForceInit);
		double Lowest = UE_BIG_NUMBER;
		for (const auto& Q : Ground.Points)
		{
			Box += Q.P;
			Lowest = FMath::Min(Lowest, Q.Z);
		}
		const FVector2D Mid = Box.GetCenter();
		auto Warp = [](int32 I)
		{
			const double T = 2.0 * I / N - 1.0;
			return FMath::Sign(T) * Reach * (0.35 * FMath::Abs(T) + 0.65 * FMath::Pow(FMath::Abs(T), 2.4));
		};
		FSjezdGrid Grid;
		Grid.Cols = N + 1;
		for (int32 I = 0; I <= N; ++I)
		{
			for (int32 K = 0; K <= N; ++K)
			{
				const FVector2D P = Mid + FVector2D(Warp(I), Warp(K));
				// distance from the box of the track
				const double D = FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(P));
				const double Far = FMath::SmoothStep(700.0, 4200.0, D);
				const double Hills = 90.0 * FMath::PerlinNoise2D(P / 420.0) + 35.0 * FMath::PerlinNoise2D(P / 130.0);
				const double Ridge = Lowest - 140.0 + Hills + Far * (1750.0 * Ridged(P / 3100.0) - 150.0);
				const double Near = Ground.Height(P) - 14.0;
				FSjezdVertex& V = Grid.Vertices.AddDefaulted_GetRef();
				V.Pos = FVector(P, FMath::Lerp(Near, Ridge, FMath::SmoothStep(230.0, 1500.0, D))) * CM;
				V.UV = FVector2f(P.Y, P.X);
				V.UV1 = FVector2f(0.0f, V.Pos.Z / CM);
				V.Color = FVector4f(0, 1, 1, 0);
			}
		}
		Grid.ComputeNormals();
		return Grid;
	}

	void AddTrees(const sjezd::Piste& Piste, const SjezdGen::FGround& Ground, TArray<FSjezdProp>& Out)
	{
		const TrackFrame& Frame = Piste.frame;
		FRandomStream Random(1292);
		constexpr int32 Kinds = 3;
		const double Heights[Kinds] = {1350.0, 1850.0, 850.0};
		const int32 First = Out.Num();
		for (int32 I = 0; I < Kinds; ++I)
		{
			FSjezdProp& P = Out.Add_GetRef(NewProp(*FString::Printf(TEXT("Strom%d"), I + 1), 1500.0));
			AddTree(P.Mesh, Heights[I], Heights[I] * 0.185, 6 + I % 2, Random);
		}
		struct FAxis { FVector2D P, F, R; double S, W; };
		TArray<FAxis> Axis;
		FBox2D Box(ForceInit);
		for (double S = 0.0; S < Frame.length(); S += 4.0)
		{
			const FBasis B = BasisAt(Frame, S);
			Axis.Add({FVector2D(B.C) / CM, FVector2D(B.F).GetSafeNormal(), FVector2D(B.R), S, Frame.prop(Prop::W, S)});
			Box += Axis.Last().P;
		}
		Box = Box.ExpandBy(240.0);
		const auto* Forest = Frame.find("Lesni roura");
		check(Forest);
		constexpr double Cell = 5.0;
		for (double Px = Box.Min.X; Px < Box.Max.X; Px += Cell)
		{
			for (double Py = Box.Min.Y; Py < Box.Max.Y; Py += Cell)
			{
				const FVector2D P(Px + Random.FRandRange(0.0, Cell), Py + Random.FRandRange(0.0, Cell));
				const double Dice = Random.FRand(), Size = Random.FRandRange(0.7, 1.25), Turn = Random.FRandRange(0.0, 360.0);
				const int32 Kind = Random.RandHelper(Kinds);
				const FAxis* Near = nullptr;
				double Best = UE_BIG_NUMBER, Clear = UE_BIG_NUMBER;
				for (const FAxis& A : Axis)
				{
					const double D = FVector2D::Distance(A.P, P);
					Clear = FMath::Min(Clear, D - A.W / 2.0);
					if (D < Best)
					{
						Best = D;
						Near = &A;
					}
				}
				const double S = FMath::Clamp(Near->S + ((P - Near->P) | Near->F), 0.0, Frame.length() - 0.1), U = (P - Near->P) | Near->R;
				if (Clear < SjezdGen::NetGap + 6.0 || Clear > 210.0 || Best > FMath::Abs(U) + 12.0) continue;
				const bool bForest = S > Forest->s0 - 15.0 && S < Forest->s1 + 5.0;
				if (S > Piste.s_fin - 45.0 && Clear < 45.0) continue; // room for the stands
				const double Clumps = FMath::PerlinNoise2D(P / 42.0) * 0.55;
				const double Chance = bForest && Clear < 70.0 ? 0.8 : FMath::Lerp(0.34, 0.16, Clear / 210.0) + Clumps;
				if (Dice > Chance) continue;
				const double Edge = Near->W / 2.0 + SjezdGen::SideWidth;
				const double H = FMath::Abs(U) < Edge - 0.5 ? SjezdGen::SnowHeight(Piste, S, U) : Ground.Height(P);
				Out[First + Kind].At.Add(FTransform(FRotator(0.0, Turn, 0.0), FVector(P, H - 0.25) * CM, FVector(Size, Size, Size * (0.9 + 0.25 * Dice))));
			}
		}
	}

	void AddNets(const sjezd::Piste& Piste, TArray<FSjezdProp>& Out)
	{
		const TrackFrame& Frame = Piste.frame;
		constexpr double Step = 5.0, Height = 190.0;
		FSjezdProp Post = NewProp(TEXT("Tyc"), 500.0);
		Post.Mesh.AddLathe(FVector(0, 0, -40.0), Z, {FVector2D(0, 3.2), FVector2D(245.0, 3.2), FVector2D(249.0, 0.0)}, 6);
		Post.Mesh.Paint(0, Orange);
		int32 Piece = 0;
		for (double Side : {-1.0, 1.0})
		{
			auto Foot = [&](double S)
			{
				const double U = Side * (Frame.prop(Prop::W, S) / 2.0 + SjezdGen::NetGap);
				return AtHeight(Frame, S, U, SjezdGen::SnowHeight(Piste, S, U));
			};
			const double End = Frame.length() - Step;
			for (double S = 0.0; S < End; S += Step)
			{
				if (FMath::Fmod(S, 50.0) == 0.0)
				{
					FSjezdProp& P = Out.Add_GetRef(NewProp(*FString::Printf(TEXT("Sit_%02d"), Piece++)));
					P.Mesh.Part = ESjezdPart::NetCloth;
					P.At.Add(FTransform::Identity);
				}
				FSjezdMesh& M = Out.Last().Mesh;
				const FVector A = Foot(S), B = Foot(S + Step);
				const int32 First = M.Vertices.Num();
				M.AddQuad(A - Z * 10.0, A + Z * Height, B + Z * Height, B - Z * 10.0);
				const FVector2f UV[] = {FVector2f(S, 0), FVector2f(S, 2), FVector2f(S + Step, 2), FVector2f(S + Step, 0)};
				for (int32 I = 0; I < 4; ++I) M.Vertices[First + I].UV = UV[I];
				M.Paint(First, Orange);
				Post.At.Add(Upright(A, BasisAt(Frame, S).F));
			}
		}
		Out.Add(MoveTemp(Post));
	}
}

TArray<FSjezdProp> SjezdGen::BuildPisteScenery(const sjezd::Piste& Piste)
{
	using namespace SjezdSceneryDetail;
	const TrackFrame& Frame = Piste.frame;
	const FGround Ground = PisteGround(Piste);
	TArray<FSjezdProp> Out;
	AddTrees(Piste, Ground, Out);

	FSjezdProp Gates[2] = {NewProp(TEXT("BranaCervena")), NewProp(TEXT("BranaModra"))};
	AddGate(Gates[0].Mesh, Red);
	AddGate(Gates[1].Mesh, Blue);
	for (size_t I = 0; I < Piste.gates.size(); ++I)
	{
		const sjezd::Gate& G = Piste.gates[I];
		const FBasis B = BasisAt(Frame, G.s);
		for (double Side : {-1.0, 1.0})
		{
			const double U = G.uc + Side * G.hw;
			FTransform T = Upright(AtHeight(Frame, G.s, U, Piste.surface_y(G.s, U)), B.F);
			T.SetScale3D(FVector(1.0, Side, 1.0)); // the cloth points away from the opening
			Gates[I % 2].At.Add(T);
		}
	}
	for (FSjezdProp& G : Gates)
	{
		G.bBright = true;
		Out.Add(MoveTemp(G));
	}
	AddNets(Piste, Out);

	FSjezdProp Banners[2] = {NewProp(TEXT("BannerSjezd"), 900.0), NewProp(TEXT("BannerOlin"), 900.0)};
	AddBanner(Banners[0].Mesh, TEXT("SJEZD"), Red);
	AddBanner(Banners[1].Mesh, TEXT("OLIN.NOW"), Navy);
	int32 Count = 0;
	for (double S = 40.0; S < Frame.length() - 10.0; S += S > Piste.s_fin - 60.0 ? 9.0 : 37.0, ++Count)
	{
		for (double Side : {-1.0, 1.0})
		{
			if (S < Piste.s_fin - 60.0 && (Count % 2 == 0) != (Side > 0.0)) continue;
			auto Foot = [&](double At)
			{
				const double U = Side * (Frame.prop(Prop::W, At) / 2.0 + NetGap - 0.25);
				return AtHeight(Frame, At, U, SnowHeight(Piste, At, U));
			};
			const FVector A = Foot(S - 4.0), B = Foot(S + 4.0);
			// text faces the piste on both sides
			const FQuat Turn = FRotationMatrix::MakeFromXZ((B - A) * Side, Z).ToQuat();
			Banners[(Count + (Side > 0.0)) % 2].At.Add(FTransform(Turn, (A + B) / 2.0));
		}
	}
	for (FSjezdProp& B : Banners)
	{
		B.bBright = true;
		Out.Add(MoveTemp(B));
	}

	auto Place = [&](FSjezdProp&& P, double S, double U, bool bMirror = false)
	{
		FTransform T = Upright(AtHeight(Frame, S, U, Piste.surface_y(S, U)), BasisAt(Frame, S).F);
		if (bMirror) T.SetScale3D(FVector(1.0, -1.0, 1.0));
		P.At.Add(T);
		return MoveTemp(P);
	};
	FSjezdProp Finish = NewProp(TEXT("Cil"));
	AddArch(Finish.Mesh, (Frame.prop(Prop::W, Piste.s_fin) + 2.0) * CM, 620.0, 210.0, TEXT("SJEZD"), Red);
	Finish.bBright = true;
	Out.Add(Place(MoveTemp(Finish), Piste.s_fin, 0.0));

	// start hut: the rider looks out of it
	FSjezdProp Start = NewProp(TEXT("Start"));
	for (double Side : {-1.0, 1.0}) Start.Mesh.AddBox(FVector(0, Side * 330.0, 90.0), X * 330.0, Y * 8.0, Z * 200.0);
	Start.Mesh.Paint(0, Wood);
	int32 First = Start.Mesh.Vertices.Num();
	Start.Mesh.AddBox(FVector(0, 0, 305.0), X * 380.0, Y * 370.0, Z * 14.0);
	Start.Mesh.Paint(First, Red);
	First = Start.Mesh.Vertices.Num();
	Start.Mesh.AddBox(FVector(0, 0, 334.0), X * 380.0, Y * 370.0, Z * 15.0);
	Start.Mesh.Paint(First, White);
	Out.Add(Place(MoveTemp(Start), 0.0, 0.0));

	FRandomStream Random(71);
	FSjezdProp Stand = NewProp(TEXT("Tribuna"));
	AddStand(Stand.Mesh, Random);
	const double StandS = Piste.s_fin + 32.0, StandU = Frame.prop(Prop::W, StandS) / 2.0 + NetGap + 3.0;
	FSjezdProp Right = Place(MoveTemp(Stand), StandS, StandU);
	FSjezdProp Left = Place(NewProp(TEXT("Tribuna")), StandS, -StandU, true);
	Right.At.Append(Left.At);
	Out.Add(MoveTemp(Right));

	TArray<FSjezdMesh> Ridges;
	Mountains(Ground).Emit(ESjezdPart::Mountains, 6000.0, Ridges);
	for (int32 I = 0; I < Ridges.Num(); ++I)
	{
		FSjezdProp& P = Out.Add_GetRef(NewProp(*FString::Printf(TEXT("Hory_%02d"), I)));
		P.Mesh = MoveTemp(Ridges[I]);
		P.At.Add(FTransform::Identity);
		P.bShadow = false;
	}
	return Out;
}

TArray<FSjezdProp> SjezdGen::BuildBody()
{
	using namespace SjezdSceneryDetail;
	TArray<FSjezdProp> Out;
	auto Box = [](FSjezdMesh& M, const FVector4f& Color, const FVector& Size, const FVector& At, const FRotator& Turn = FRotator::ZeroRotator)
	{
		const int32 First = M.Vertices.Num();
		const FRotationMatrix R(Turn);
		M.AddBox(At, R.TransformVector(X * Size.X / 2.0), R.TransformVector(Y * Size.Y / 2.0), R.TransformVector(Z * Size.Z / 2.0));
		M.Paint(First, Color);
	};

	// ski: plank narrowing to a raised shovel
	FSjezdProp Ski = NewProp(TEXT("Lyze"));
	constexpr int32 N = 14;
	for (int32 I = 0; I < N; ++I)
	{
		auto At = [](int32 K)
		{
			const double T = static_cast<double>(K) / N, Tip = FMath::Max(0.0, T - 0.72) / 0.28;
			return TTuple<double, double, double>(72.0 * T, 9.0 * Tip * Tip, (T > 0.94 ? 3.2 : 5.2 + 0.6 * Tip) / 1.0); // x, z, half width
		};
		const auto [X0, Z0, W0] = At(I);
		const auto [X1, Z1, W1] = At(I + 1);
		const int32 First = Ski.Mesh.Vertices.Num();
		Ski.Mesh.AddQuad(FVector(X0, -W0, Z0), FVector(X1, -W1, Z1), FVector(X1, W1, Z1), FVector(X0, W0, Z0));
		for (double Side : {-1.0, 1.0})
		{
			Ski.Mesh.AddQuad(FVector(X0, Side * W0, Z0 - 2.0), FVector(X1, Side * W1, Z1 - 2.0), FVector(X1, Side * W1, Z1), FVector(X0, Side * W0, Z0));
		}
		Ski.Mesh.Paint(First, I >= 9 && I < 12 ? White : Red);
		if (I < 9)
		{
			const int32 Stripe = Ski.Mesh.Vertices.Num();
			Ski.Mesh.AddQuad(FVector(X0, -1.4, Z0 + 0.15), FVector(X1, -1.4, Z1 + 0.15), FVector(X1, 1.4, Z1 + 0.15), FVector(X0, 1.4, Z0 + 0.15));
			Ski.Mesh.Paint(Stripe, White);
		}
	}
	Out.Add(MoveTemp(Ski));

	// tuck: mitten, sleeve and the pole running back past the hip; the right hand, mirrored for the left
	FSjezdProp Hand = NewProp(TEXT("Ruka"));
	const FVector Arm = FVector(-1.0, 0.55, -0.35).GetSafeNormal();
	int32 First = 0;
	Hand.Mesh.AddLathe(FVector(8.0, -1.0, 0.5), Arm, {FVector2D(0, 0), FVector2D(1.5, 3.2), FVector2D(5.0, 4.9), FVector2D(10.0, 4.9), FVector2D(14.0, 3.9)}, 18, 1.0, true);
	Hand.Mesh.Paint(First, Dark);
	First = Hand.Mesh.Vertices.Num();
	Hand.Mesh.AddLathe(FVector(8.0, -1.0, 0.5) + Arm * 13.0, Arm, {FVector2D(0, 4.6), FVector2D(3.0, 4.8), FVector2D(30.0, 6.4)}, 18, 1.0, true);
	Hand.Mesh.Paint(First, Red);
	First = Hand.Mesh.Vertices.Num();
	Hand.Mesh.AddLathe(FVector(7.0, -2.5, 6.5), FVector(-0.94, 0.30, -0.10).GetSafeNormal(), {FVector2D(0, 0), FVector2D(0.5, 1.5), FVector2D(13.0, 1.4), FVector2D(13.5, 0.8), FVector2D(110.0, 0.7)}, 10, 1.0, true);
	Hand.Mesh.Paint(First, Metal);
	Out.Add(MoveTemp(Hand));

	FSjezdProp Cowl = NewProp(TEXT("Kapota"));
	// half-round nose of the bob
	constexpr int32 Rings = 8, Arc = 12;
	auto Shell = [](int32 R, int32 K, double Lift)
	{
		const double T = static_cast<double>(R) / Rings, A = UE_DOUBLE_PI * K / Arc;
		const double Half = 62.0 * FMath::Sqrt(FMath::Max(0.0, 1.0 - 0.9 * T * T)) + Lift, High = 20.0 * FMath::Sqrt(FMath::Max(0.0, 1.0 - 0.95 * T * T)) + Lift;
		return FVector(130.0 * T, -Half * FMath::Cos(A), -14.0 - 10.0 * T * T + High * FMath::Sin(A));
	};
	for (int32 R = 0; R < Rings; ++R)
	{
		for (int32 K = 0; K < Arc; ++K)
		{
			First = Cowl.Mesh.Vertices.Num();
			Cowl.Mesh.AddQuad(Shell(R, K, 0.0), Shell(R + 1, K, 0.0), Shell(R + 1, K + 1, 0.0), Shell(R, K + 1, 0.0));
			Cowl.Mesh.Paint(First, K == 5 || K == 6 ? White : Navy);
		}
	}
	Out.Add(MoveTemp(Cowl));

	FSjezdProp Rim = NewProp(TEXT("Helma"));
	Box(Rim.Mesh, Dark, FVector(8, 260, 7), FVector::ZeroVector, FRotator(17, 0, 0));
	Box(Rim.Mesh, Red, FVector(9, 260, 1), FVector(0, 0, -3.5));
	Out.Add(MoveTemp(Rim));

	FSjezdProp Boot = NewProp(TEXT("Bota"));
	Boot.Mesh.AddLathe(FVector(0, 0, -4), FVector(0.8, 0, 0.6), {FVector2D(0, 5.0), FVector2D(14.0, 5.6), FVector2D(24.0, 4.6), FVector2D(28.0, 0.0)}, 18, 1.0, true);
	Boot.Mesh.Paint(0, Dark);
	Box(Boot.Mesh, Red, FVector(26, 9, 1.6), FVector(13, 0, 2), FRotator(37, 0, 0));
	Out.Add(MoveTemp(Boot));
	return Out;
}

uint32 SjezdGen::Fingerprint()
{
	uint32 Crc = 0;
	auto Add = [&Crc](double Value)
	{
		const int64 Q = FMath::RoundToInt64(Value);
		Crc = FCrc::MemCrc32(&Q, sizeof(Q), Crc);
	};
	auto AddMesh = [&](const FSjezdMesh& M)
	{
		for (const FSjezdVertex& V : M.Vertices)
		{
			for (int32 I = 0; I < 3; ++I)
			{
				Add(V.Pos[I] * 10.0);
				Add(V.Normal[I] * 100.0);
			}
			for (int32 I = 0; I < 4; ++I) Add(V.Color[I] * 255.0);
			Add(V.UV.X * 1000.0);
			Add(V.UV.Y * 1000.0);
		}
		Add(M.Triangles.Num());
	};
	const sjezd::Piste& Piste = FSjezdTracks::Get().Piste;
	for (const FSjezdMesh& M : BuildPisteSnow(Piste)) AddMesh(M);
	for (const TArray<FSjezdProp>& Props : {BuildPisteScenery(Piste), BuildBody()})
	{
		for (const FSjezdProp& P : Props)
		{
			AddMesh(P.Mesh);
			for (const FTransform& T : P.At)
			{
				for (int32 I = 0; I < 3; ++I) Add(T.GetLocation()[I]);
				Add(T.Rotator().Yaw * 10.0);
			}
		}
	}
	return Crc;
}
