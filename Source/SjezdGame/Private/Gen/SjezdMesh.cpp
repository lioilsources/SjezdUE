#include "Gen/SjezdMesh.h"

void FSjezdMesh::AddQuad(const FVector& A, const FVector& B, const FVector& C, const FVector& D)
{
	const int32 Base = Vertices.Num();
	const FVector N = FVector::CrossProduct(D - A, B - A).GetSafeNormal();
	for (const FVector& P : {A, B, C, D})
	{
		FSjezdVertex& V = Vertices.AddDefaulted_GetRef();
		V.Pos = P;
		V.Normal = N;
		V.Tangent = (B - A).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	}
	Triangles.Add(FIntVector3(Base, Base + 1, Base + 2));
	Triangles.Add(FIntVector3(Base, Base + 2, Base + 3));
}

void FSjezdMesh::AddBox(const FVector& Centre, const FVector& X, const FVector& Y, const FVector& Z)
{
	auto Face = [&](const FVector& N, const FVector& U, const FVector& V)
	{
		const FVector P = Centre + N;
		// the corner order depends on the handedness of (N, U, V)
		if ((FVector::CrossProduct(V, U) | N) > 0.0) AddQuad(P - U - V, P + U - V, P + U + V, P - U + V);
		else AddQuad(P - U - V, P - U + V, P + U + V, P + U - V);
	};
	Face(X, Y, Z);
	Face(-X, Y, Z);
	Face(Y, X, Z);
	Face(-Y, X, Z);
	Face(Z, X, Y);
	Face(-Z, X, Y);
}

void FSjezdMesh::AddBar(const FVector& A, const FVector& B, double HalfWidth)
{
	const FVector Along = (B - A) * 0.5;
	FVector U, V;
	Along.GetSafeNormal().FindBestAxisVectors(U, V);
	AddBox((A + B) * 0.5, Along, U * HalfWidth, V * HalfWidth);
}

void FSjezdMesh::AddLathe(const FVector& Base, const FVector& Axis, TConstArrayView<FVector2D> Profile, int32 Sides, double Star, bool bSmooth)
{
	FVector U, V;
	Axis.FindBestAxisVectors(U, V);
	auto At = [&](int32 Ring, int32 Side)
	{
		const double A = UE_DOUBLE_TWO_PI * (Side % Sides) / Sides, R = Profile[Ring].Y * (Side % 2 ? Star : 1.0);
		return Base + Axis * Profile[Ring].X + (U * FMath::Cos(A) + V * FMath::Sin(A)) * R;
	};
	for (int32 Ring = 0; Ring + 1 < Profile.Num(); ++Ring)
	{
		for (int32 Side = 0; Side < Sides; ++Side)
		{
			const FVector A = At(Ring, Side), B = At(Ring, Side + 1), C = At(Ring + 1, Side + 1), D = At(Ring + 1, Side);
			const FVector Out = (A + B + C + D) * 0.25 - Base - Axis * (((A + B + C + D) * 0.25 - Base) | Axis);
			if ((FVector::CrossProduct(D - A, B - A) | Out) > 0.0) AddQuad(A, B, C, D);
			else AddQuad(B, A, D, C);
			if (!bSmooth) continue;
			// radial direction tilted by the slope of the profile
			const FVector2D Along = (Profile[Ring + 1] - Profile[Ring]).GetSafeNormal();
			for (int32 I = Vertices.Num() - 4; I < Vertices.Num(); ++I)
			{
				const FVector Radial = FVector::VectorPlaneProject(Vertices[I].Pos - Base, Axis).GetSafeNormal();
				if (!Radial.IsZero()) Vertices[I].Normal = (Radial * Along.X - Axis * Along.Y).GetSafeNormal();
			}
		}
	}
}

void FSjezdMesh::AddText(const FString& Text, const FVector& TopLeft, const FVector& Right, const FVector& Down, double Size, double Depth)
{
	// 5 x 7 cells, one row per number, the highest bit on the left
	static const TMap<TCHAR, TStaticArray<uint8, 7>> Font = []
	{
		TMap<TCHAR, TStaticArray<uint8, 7>> F;
		auto Add = [&F](TCHAR C, std::initializer_list<uint8> Rows)
		{
			TStaticArray<uint8, 7>& A = F.Add(C);
			int32 I = 0;
			for (uint8 R : Rows) A[I++] = R;
		};
		Add('S', {15, 16, 16, 14, 1, 1, 30});
		Add('J', {7, 2, 2, 2, 2, 18, 12});
		Add('E', {31, 16, 16, 30, 16, 16, 31});
		Add('Z', {31, 1, 2, 4, 8, 16, 31});
		Add('D', {30, 17, 17, 17, 17, 17, 30});
		Add('O', {14, 17, 17, 17, 17, 17, 14});
		Add('L', {16, 16, 16, 16, 16, 16, 31});
		Add('I', {14, 4, 4, 4, 4, 4, 14});
		Add('N', {17, 25, 21, 19, 17, 17, 17});
		Add('W', {17, 17, 17, 21, 21, 27, 17});
		Add('.', {0, 0, 0, 0, 0, 12, 12});
		Add('K', {17, 18, 20, 24, 20, 18, 17});
		Add('0', {14, 17, 19, 21, 25, 17, 14});
		Add('1', {4, 12, 4, 4, 4, 4, 14});
		Add('2', {14, 17, 1, 6, 8, 16, 31});
		Add('3', {30, 1, 1, 14, 1, 1, 30});
		Add('4', {2, 6, 10, 18, 31, 2, 2});
		Add('5', {31, 16, 30, 1, 1, 17, 14});
		Add('6', {6, 8, 16, 30, 17, 17, 14});
		Add('7', {31, 1, 2, 4, 8, 8, 8});
		Add('8', {14, 17, 17, 14, 17, 17, 14});
		Add('9', {14, 17, 17, 15, 1, 2, 12});
		return F;
	}();
	const double Cell = Size / 7.0;
	const FVector Out = FVector::CrossProduct(Right, Down).GetSafeNormal();
	for (int32 K = 0; K < Text.Len(); ++K)
	{
		const TStaticArray<uint8, 7>* Rows = Font.Find(Text[K]);
		if (!Rows) continue;
		for (int32 R = 0; R < 7; ++R)
		{
			for (int32 C = 0; C < 5; ++C)
			{
				int32 Run = 0;
				while (C + Run < 5 && ((*Rows)[R] >> (4 - C - Run) & 1)) ++Run;
				if (Run == 0) continue;
				AddBox(TopLeft + Right * ((K * 6 + C + Run * 0.5) * Cell) + Down * ((R + 0.5) * Cell), Right * (Run * 0.5 * Cell), Down * (0.5 * Cell), Out * (Depth * 0.5));
				C += Run;
			}
		}
	}
}

void FSjezdMesh::Paint(int32 First, const FVector4f& Color)
{
	for (int32 I = First; I < Vertices.Num(); ++I) Vertices[I].Color = Color;
}

void FSjezdMesh::Append(const FSjezdMesh& Other, const FTransform& At)
{
	const int32 Base = Vertices.Num();
	for (FSjezdVertex V : Other.Vertices)
	{
		V.Pos = At.TransformPosition(V.Pos);
		V.Normal = At.TransformVectorNoScale(V.Normal);
		V.Tangent = At.TransformVectorNoScale(V.Tangent);
		Vertices.Add(V);
	}
	for (const FIntVector3& T : Other.Triangles) Triangles.Add(T + FIntVector3(Base));
}

void FSjezdGrid::ComputeNormals()
{
	for (FSjezdVertex& V : Vertices) V.Normal = FVector::ZeroVector;
	for (int32 R = 0; R + 1 < Rows(); ++R)
	{
		for (int32 C = 0; C + 1 < Cols; ++C)
		{
			const int32 I = R * Cols + C;
			for (const FIntVector3& T : {FIntVector3(I, I + 1, I + Cols + 1), FIntVector3(I, I + Cols + 1, I + Cols)})
			{
				const FVector N = FVector::CrossProduct(Vertices[T.Z].Pos - Vertices[T.X].Pos, Vertices[T.Y].Pos - Vertices[T.X].Pos);
				Vertices[T.X].Normal += N;
				Vertices[T.Y].Normal += N;
				Vertices[T.Z].Normal += N;
			}
		}
	}
	for (int32 I = 0; I < Vertices.Num(); ++I)
	{
		FSjezdVertex& V = Vertices[I];
		V.Normal = V.Normal.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const int32 C = I % Cols;
		const FVector Across = Vertices[C + 1 < Cols ? I + 1 : I].Pos - Vertices[C > 0 ? I - 1 : I].Pos;
		V.Tangent = FVector::VectorPlaneProject(Across, V.Normal).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	}
}

void FSjezdGrid::Emit(ESjezdPart Part, double PieceLength, TArray<FSjezdMesh>& Out) const
{
	int32 First = 0;
	while (First + 1 < Rows())
	{
		int32 Last = First + 1;
		while (Last + 1 < Rows() && Vertices[Last * Cols].UV.Y - Vertices[First * Cols].UV.Y < PieceLength) ++Last;
		FSjezdMesh& M = Out.AddDefaulted_GetRef();
		M.Part = Part;
		M.Vertices.Append(&Vertices[First * Cols], (Last - First + 1) * Cols);
		for (int32 R = 0; R < Last - First; ++R)
		{
			for (int32 C = 0; C + 1 < Cols; ++C)
			{
				const int32 I = R * Cols + C;
				M.Triangles.Add(FIntVector3(I, I + 1, I + Cols + 1));
				M.Triangles.Add(FIntVector3(I, I + Cols + 1, I + Cols));
			}
		}
		First = Last;
	}
}
