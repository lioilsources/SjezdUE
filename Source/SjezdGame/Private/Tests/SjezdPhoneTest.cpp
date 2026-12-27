// Tilt and touch of the phone (plan ch. 13.3).
#include "Misc/AutomationTest.h"
#include "Play/SjezdTilt.h"
#include "Play/SjezdTouch.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SjezdPhoneTestDetail
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Gravity as X into the screen, Y right, Z up for a phone held with the given pitch and roll [deg]. */
	FVector Held(double Pitch, double Roll)
	{
		const double P = FMath::DegreesToRadians(Pitch), R = FMath::DegreesToRadians(Roll);
		return FVector(FMath::Sin(P) * FMath::Cos(R), FMath::Sin(R), -FMath::Cos(P) * FMath::Cos(R));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdTiltTest, "Sjezd.Phone.Tilt", SjezdPhoneTestDetail::Flags)
bool FSjezdTiltTest::RunTest(const FString&)
{
	using SjezdPhoneTestDetail::Held;
	auto Screen = [](const FVector& G)
	{
		FSjezdTilt T;
		T.Read(G, 1.0, false);
		return T.Screen;
	};
	// the three positions of the plan
	TestTrue(TEXT("flat on a table"), Screen(FVector(1, 0, 0)).Equals(FVector(0, 0, -1), 0.01));
	TestTrue(TEXT("upright"), Screen(Held(0, 0)).Equals(FVector(0, -1, 0), 0.01));
	TestTrue(TEXT("right edge 30 degrees down"), Screen(Held(0, 30)).Equals(FVector(0.5, -0.87, 0), 0.01));

	for (double Neutral : {0.0, 35.0, 60.0})
	{
		FSjezdTilt T;
		T.Read(FVector::ZeroVector, 0.016, false);
		TestFalse(TEXT("silent sensors"), T.Live());
		T.Read(Held(Neutral, 0), 0.016, false);
		TestTrue(TEXT("neutral is zero"), T.Live() && T.Com().IsZero());
		T.Read(Held(Neutral, 30), 1.0, false);
		TestTrue(TEXT("right edge down steers right"), T.Com().X > 0.99);
		T.Read(Held(Neutral, -10), 1.0, false);
		TestTrue(TEXT("a little left"), T.Com().X < -0.3 && T.Com().X > -0.5);
		T.Read(Held(Neutral + 20, 0), 1.0, false);
		TestTrue(TEXT("top edge away leans forward"), T.Com().Y > 0.99 && T.Com().X == 0.0);
		T.Read(Held(Neutral - 20, 0), 1.0, false);
		TestTrue(TEXT("top edge closer leans back"), T.Com().Y < -0.99);
	}

	// the platform may report the tall screen with other signs, the player must not notice
	FSjezdTilt T;
	T.Signs = FVector(1, -1, -1);
	T.Read(Held(40, 0) * T.Signs, 0.016, false);
	T.Read(Held(40, 20) * T.Signs, 1.0, false);
	TestTrue(TEXT("wide screen steers right"), T.Com().X > 0.8);
	T.Read(Held(30, 0), 0.016, true);
	TestTrue(TEXT("turned over: a new neutral position"), T.Com().IsZero());
	T.Read(Held(30, 20), 1.0, true);
	TestTrue(TEXT("tall screen steers right"), T.Com().X > 0.8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdTouchTest, "Sjezd.Phone.Touch", SjezdPhoneTestDetail::Flags)
bool FSjezdTouchTest::RunTest(const FString&)
{
	FSjezdTouch T(2.0);
	for (bool bPortrait : {false, true})
	{
		for (ESjezdPhase Phase : {ESjezdPhase::Ready, ESjezdPhase::Run, ESjezdPhase::Outrun})
		{
			for (bool bGyro : {false, true})
			{
				const TArray<FSjezdButton> Shown = FSjezdTouch::Buttons(Phase, 0.0, bGyro, bPortrait);
				TestTrue(TEXT("there is a way out"), Shown.Num() > 0);
				for (int32 I = 0; I < Shown.Num(); ++I)
				{
					TestTrue(TEXT("button on the screen"), FBox2D(FVector2D::ZeroVector, FVector2D::UnitVector).IsInside(Shown[I].Box));
					for (int32 K = 0; K < I; ++K) TestFalse(TEXT("buttons do not overlap"), Shown[I].Box.Intersect(Shown[K].Box));
				}
			}
		}
	}
	const TArray<FSjezdButton> Menu = FSjezdTouch::Buttons(ESjezdPhase::Ready, 0.0, false, false);
	FSjezdFinger F[2];
	F[0] = {true, Menu.Last().Box.GetCenter()};
	TestEqual(TEXT("start pressed"), T.Read(F, Menu, true), ESjezdButton::Start);
	TestEqual(TEXT("only once"), T.Read(F, Menu, true), ESjezdButton::None);
	// the finger still down from the start button is no action
	TestFalse(TEXT("held button is no action"), T.bAction);
	F[0].bDown = false;
	T.Read(F, {}, true);

	F[0] = {true, FVector2D(0.2, 0.6)};
	F[1] = {true, FVector2D(0.8, 0.6)};
	T.Read(F, {}, true);
	TestTrue(TEXT("stick and action together"), T.Com.IsZero() && T.bAction);
	F[0].At = FVector2D(0.245, 0.51); // 0.09 of the height to the right and up
	T.Read(F, {}, true);
	TestTrue(TEXT("half right, half forward"), T.Com.Equals(FVector2D(0.5, 0.5), 0.01));
	F[0].bDown = F[1].bDown = false;
	T.Read(F, {}, true);
	TestTrue(TEXT("released"), T.Com.IsZero() && !T.bAction && !T.Origin);
	F[0] = {true, FVector2D(0.2, 0.6)};
	T.Read(F, {}, false);
	TestTrue(TEXT("with the tilt every finger is the action"), T.bAction && !T.Origin);

	// the stick has the same reach in centimetres on a tall screen
	FSjezdTouch Tall(0.5);
	F[0] = {true, FVector2D(0.2, 0.6)};
	Tall.Read(F, {}, true);
	F[0].At = FVector2D(0.29, 0.555); // 0.09 of the width to the right and up
	Tall.Read(F, {}, true);
	TestTrue(TEXT("half right, half forward on a tall screen"), Tall.Com.Equals(FVector2D(0.5, 0.5), 0.01));
	return true;
}

#endif
