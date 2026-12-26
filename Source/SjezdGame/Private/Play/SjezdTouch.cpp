#include "Play/SjezdTouch.h"

TArray<FSjezdButton> FSjezdTouch::Buttons(ESjezdPhase Phase, double PhaseT, bool bGyroTest)
{
	TArray<FSjezdButton> Out;
	auto Add = [&Out](ESjezdButton Id, double X, double Y, double W, double H) { Out.Add({Id, FBox2D(FVector2D(X, Y), FVector2D(X + W, Y + H))}); };
	if (bGyroTest)
	{
		Add(ESjezdButton::Gyro, 0.40, 0.82, 0.20, 0.13);
		return Out;
	}
	if (Phase == ESjezdPhase::Ready)
	{
		for (int32 D = 0; D < SJEZD_DISCIPLINES; ++D) Add(static_cast<ESjezdButton>(static_cast<int32>(ESjezdButton::Sjezd) + D), 0.10 + 0.205 * D, 0.06, 0.185, 0.14);
		Add(ESjezdButton::Mode, 0.10, 0.80, 0.18, 0.14);
		Add(ESjezdButton::Control, 0.30, 0.80, 0.14, 0.14);
		Add(ESjezdButton::Gyro, 0.46, 0.80, 0.12, 0.14);
		Add(ESjezdButton::Start, 0.62, 0.76, 0.28, 0.19);
		return Out;
	}
	const bool bEnd = Phase == ESjezdPhase::Outrun || Phase == ESjezdPhase::Dnf || (Phase == ESjezdPhase::Crash && PhaseT > FSjezdSession::CrashFade);
	if (bEnd)
	{
		Add(ESjezdButton::Menu, 0.10, 0.80, 0.20, 0.14);
		Add(ESjezdButton::Again, 0.62, 0.76, 0.28, 0.19);
	}
	else
	{
		Add(ESjezdButton::Menu, 0.88, 0.04, 0.07, 0.11);
	}
	return Out;
}

ESjezdButton FSjezdTouch::Read(TConstArrayView<FSjezdFinger> Now, TConstArrayView<FSjezdButton> Shown, bool bStick)
{
	constexpr double Full = 0.18; // full deflection as a share of the height, 70 px on the web
	ESjezdButton Hit = ESjezdButton::None;
	bAction = false;
	for (int32 I = 0; I < FMath::Min(Fingers, Now.Num()); ++I)
	{
		ERole& Role = Roles[I];
		const FSjezdFinger& F = Now[I];
		if (!F.bDown)
		{
			if (Role == ERole::Stick)
			{
				Com = FVector2D::ZeroVector;
				Origin.Reset();
			}
			Role = ERole::Up;
			continue;
		}
		if (Role == ERole::Up)
		{
			const FSjezdButton* Button = Shown.FindByPredicate([&F](const FSjezdButton& B) { return B.Box.IsInsideOrOn(F.At); });
			if (Button)
			{
				Role = ERole::Button;
				Hit = Button->Id;
			}
			else if (bStick && F.At.X < 0.5 && !Origin)
			{
				Role = ERole::Stick;
				Origin = F.At;
			}
			else
			{
				Role = ERole::Action;
			}
		}
		if (Role == ERole::Stick)
		{
			const FVector2D D = (F.At - *Origin) * FVector2D(Aspect, -1.0) / Full;
			Com = FVector2D(FMath::Clamp(D.X, -1.0, 1.0), FMath::Clamp(D.Y, -1.0, 1.0));
		}
		bAction |= Role == ERole::Action;
	}
	return Hit;
}
