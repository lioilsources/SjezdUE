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
	for (FSjezdVertex& V : Vertices) V.Normal = V.Normal.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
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
