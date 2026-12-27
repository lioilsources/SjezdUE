#include "Play/SjezdTouch.h"

TArray<FSjezdButton> FSjezdTouch::Buttons(ESjezdPhase Phase, double PhaseT, bool bGyroTest, bool bPortrait)
{
	TArray<FSjezdButton> Out;
	auto Add = [&Out](ESjezdButton Id, double X, double Y, double W, double H) { Out.Add({Id, FBox2D(FVector2D(X, Y), FVector2D(X + W, Y + H))}); };
	const bool bEnd = Phase == ESjezdPhase::Outrun || Phase == ESjezdPhase::Dnf || (Phase == ESjezdPhase::Crash && PhaseT > FSjezdSession::CrashFade);
	if (bPortrait)
	{
		// the top and bottom 6 % belong to the camera cut-out and the home bar
		if (bGyroTest)
		{
			Add(ESjezdButton::Gyro, 0.30, 0.85, 0.40, 0.07);
		}
		else if (Phase == ESjezdPhase::Ready)
		{
			for (int32 D = 0; D < SJEZD_DISCIPLINES; ++D) Add(static_cast<ESjezdButton>(static_cast<int32>(ESjezdButton::Sjezd) + D), 0.06 + 0.45 * (D % 2), 0.08 + 0.08 * (D / 2), 0.43, 0.07);
			Add(ESjezdButton::Mode, 0.06, 0.76, 0.36, 0.07);
			Add(ESjezdButton::Control, 0.44, 0.76, 0.26, 0.07);
			Add(ESjezdButton::Gyro, 0.72, 0.76, 0.22, 0.07);
			Add(ESjezdButton::Start, 0.06, 0.84, 0.88, 0.09);
		}
		else if (bEnd)
		{
			Add(ESjezdButton::Menu, 0.06, 0.84, 0.30, 0.09);
			Add(ESjezdButton::Again, 0.38, 0.84, 0.56, 0.09);
		}
		else
		{
			Add(ESjezdButton::Menu, 0.83, 0.065, 0.11, 0.05);
		}
		return Out;
	}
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
			const FVector2D D = (F.At - *Origin) * FVector2D(Aspect, -1.0) / (Full * FMath::Min(1.0, Aspect));
			Com = FVector2D(FMath::Clamp(D.X, -1.0, 1.0), FMath::Clamp(D.Y, -1.0, 1.0));
		}
		bAction |= Role == ERole::Action;
	}
	return Hit;
}
