#include "SjezdUnits.h"

SjezdUnits::FBasis SjezdUnits::BasisAt(const sjezd::TrackFrame& Frame, double S)
{
	const sjezd::FrameSample A = Frame.sample(S);
	const double Th = Frame.theta(S);
	FBasis B;
	B.C = Point(A.x, A.y, A.z);
	B.F = FVector(FMath::Cos(A.psi) * FMath::Cos(Th), -FMath::Sin(A.psi) * FMath::Cos(Th), -FMath::Sin(Th));
	B.R = FVector(FMath::Sin(A.psi), FMath::Cos(A.psi), 0.0);
	B.N = FVector::CrossProduct(B.F, B.R).GetSafeNormal();
	return B;
}

FVector SjezdUnits::AtHeight(const sjezd::TrackFrame& Frame, double S, double U, double Y)
{
	const sjezd::FrameSample A = Frame.sample(S);
	const FVector R(FMath::Sin(A.psi), FMath::Cos(A.psi), 0.0);
	return Point(A.x, Y, A.z) + R * (U * CM);
}
