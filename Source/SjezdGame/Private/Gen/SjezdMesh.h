// Plain mesh data made by the generators; used at runtime now and by the bake later (plan ch. 10.1).
#pragma once

#include "CoreMinimal.h"

/** Which material a mesh gets. */
enum class ESjezdPart : uint8 { Snow, Ice, Concrete, Ribs, GateRed, GateBlue, Net, Ground };

/** Vertex colour: R = ice, G = baked shading, B = deep snow, A = jump lip. UV0 = (u, s) in metres. */
struct FSjezdVertex
{
	FVector Pos = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;
	FVector2f UV = FVector2f::ZeroVector;
	FVector4f Color = FVector4f(0, 1, 0, 0);
};

struct FSjezdMesh
{
	ESjezdPart Part = ESjezdPart::Snow;
	TArray<FSjezdVertex> Vertices;
	TArray<FIntVector3> Triangles;

	/** Flat quad, corners clockwise seen from the front. */
	void AddQuad(const FVector& A, const FVector& B, const FVector& C, const FVector& D);
	/** Box from its centre and three half-axes. */
	void AddBox(const FVector& Centre, const FVector& X, const FVector& Y, const FVector& Z);
	/** Square bar between two points. */
	void AddBar(const FVector& A, const FVector& B, double HalfWidth);
};

/** Rows of points along the track, each with the same number of columns from left to right. */
struct FSjezdGrid
{
	int32 Cols = 0;
	TArray<FSjezdVertex> Vertices;

	int32 Rows() const { return Vertices.Num() / Cols; }
	/** Smooth normals over the whole grid, so the cuts between pieces do not show. */
	void ComputeNormals();
	/** Cuts the grid every PieceLength metres of UV.Y. */
	void Emit(ESjezdPart Part, double PieceLength, TArray<FSjezdMesh>& Out) const;
};
