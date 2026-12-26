// Plain mesh data made by the generators; used at runtime now and by the bake later (plan ch. 10.1).
#pragma once

#include "CoreMinimal.h"

/** Which material a mesh gets. */
enum class ESjezdPart : uint8 { Snow, Ice, Concrete, Ribs, GateRed, GateBlue, Net, Ground, Mountains, Props, NetCloth, Panel };

/**
 * Track parts: vertex colour R = ice, G = baked shading, B = deep snow, A = jump lip; UV0 = (u, s) in metres,
 * for ice UV0.x is the length along the cross-section and UV1 = (height above the floor, 0); on the piste
 * UV1 = metres inside the edge of the groomed piste, metres right of the racing line.
 * Props: vertex colour = albedo, A = snow cover.
 */
struct FSjezdVertex
{
	FVector Pos = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;
	/** Direction of growing UV.X; the direction of growing UV.Y is cross(Tangent, Normal). */
	FVector Tangent = FVector::RightVector;
	FVector2f UV = FVector2f::ZeroVector;
	FVector2f UV1 = FVector2f(-50.0f, 999.0f);
	FVector4f Color = FVector4f(0, 1, 0, 0);
};

struct SJEZDGAME_API FSjezdMesh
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
	/** Turned solid with flat facets. Profile = (height along the axis, radius) from the base up; Star < 1 pulls every other corner in, bSmooth rounds the facets off. */
	void AddLathe(const FVector& Base, const FVector& Axis, TConstArrayView<FVector2D> Profile, int32 Sides, double Star = 1.0, bool bSmooth = false);
	/** Block letters. TopLeft = corner of the first letter, Right and Down = unit vectors as the reader sees them, Size = height of a letter. */
	void AddText(const FString& Text, const FVector& TopLeft, const FVector& Right, const FVector& Down, double Size, double Depth);
	static double TextWidth(const FString& Text, double Size) { return (Text.Len() * 6 - 1) * Size / 7.0; }
	/** Colours everything added since the vertex First. */
	void Paint(int32 First, const FVector4f& Color);
	void Append(const FSjezdMesh& Other, const FTransform& At);
};

/** Rows of points along the track, each with the same number of columns from left to right. */
struct SJEZDGAME_API FSjezdGrid
{
	int32 Cols = 0;
	TArray<FSjezdVertex> Vertices;

	int32 Rows() const { return Vertices.Num() / Cols; }
	/** Tangents and smooth normals over the whole grid, so the cuts between pieces do not show. */
	void ComputeNormals();
	/** Cuts the grid every PieceLength metres of UV.Y. */
	void Emit(ESjezdPart Part, double PieceLength, TArray<FSjezdMesh>& Out) const;
};
