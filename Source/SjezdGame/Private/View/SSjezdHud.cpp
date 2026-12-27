#include "View/SSjezdHud.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "SjezdSim/Const.h"
#include "Styling/CoreStyle.h"
#include "View/SjezdTexts.h"
#include "View/SjezdTiers.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace SjezdHudDetail
{
	const TCHAR* const DisciplineKeys[SJEZD_DISCIPLINES] = {TEXT("disc.sjezd"), TEXT("disc.bob"), TEXT("disc.skeleton"), TEXT("disc.sane")};
	const TCHAR* const ControlKeys[SJEZD_DISCIPLINES] = {
		TEXT("ready.controls.ski"), TEXT("ready.controls.bob"), TEXT("ready.controls.skeleton"), TEXT("ready.controls.luge")};

	const TCHAR* const TouchKeys[SJEZD_DISCIPLINES] = {
		TEXT("touch.controls.ski"), TEXT("touch.controls.bob"), TEXT("touch.controls.skeleton"), TEXT("touch.controls.luge")};

	FString Tr(const TCHAR* Key) { return SjezdTexts::Get(Key).ToString(); }

	FString Clock(double Seconds)
	{
		const int32 Ms = FMath::RoundToInt32(Seconds * 1000.0);
		return Ms >= 60000 ? FString::Printf(TEXT("%d:%02d.%03d"), Ms / 60000, Ms / 1000 % 60, Ms % 1000) : FString::Printf(TEXT("%d.%03d"), Ms / 1000, Ms % 1000);
	}

	const TCHAR* CrashKey(sjezd::CrashKind Kind)
	{
		switch (Kind)
		{
		case sjezd::CrashKind::Net: return TEXT("crash.net");
		case sjezd::CrashKind::Landing: return TEXT("crash.landing");
		case sjezd::CrashKind::Flip: return TEXT("crash.flip");
		case sjezd::CrashKind::Wall: return TEXT("crash.crash");
		case sjezd::CrashKind::InnerWall: return TEXT("crash.innerCrash");
		case sjezd::CrashKind::WallFall: return TEXT("crash.wallFall");
		case sjezd::CrashKind::None: break;
		}
		return TEXT("crash.gate");
	}
}

using namespace SjezdHudDetail;

void SSjezdHud::Construct(const FArguments&, const FSjezdHudModel* InModel)
{
	Model = InModel;
	auto Text = [](int32 Size, TFunction<FText()> Get, const char* Weight = "Bold")
	{
		return SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle(Weight, Size))
			.ColorAndOpacity(FLinearColor::White)
			.ShadowOffset(FVector2D(1.5, 1.5))
			.ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75))
			.Text_Lambda(MoveTemp(Get));
	};
	// on the phone the menu buttons take the place of the numbers
	auto Menu = [this] { return Model->bPhone && (Model->Session->Phase == ESjezdPhase::Ready || Model->bGyroTest); };
	auto Time = [this, Menu] { return Menu() ? FText::GetEmpty() : FText::FromString(Clock(Model->Session->Run().Live().Time)); };
	auto Speed = [this, Menu] { return Menu() ? FText::GetEmpty() : FText::FromString(FString::Printf(TEXT("%.0f %s"), Model->Session->Pose().V * 3.6, *Tr(TEXT("hud.speed")))); };
	auto Count = [this]
	{
		const int32 N = Model->Session->Count();
		return N > 0 ? FText::AsNumber(N) : FText::GetEmpty();
	};
	const TSharedRef<STextBlock> CardText = Text(20, [this] { return Model->bGyroTest ? Gyro() : Card(); }, "Regular");
	CardText->SetWrapTextAt(TAttribute<float>::CreateLambda([this]
	{
		const FVector2f Size = GetTickSpaceGeometry().GetLocalSize();
		return Size.X < Size.Y ? 0.78f * Size.X : 0.0f; // the lines are longer than a tall screen is wide
	}));
	SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return Model->bHidden ? EVisibility::Hidden : EVisibility::HitTestInvisible; }));
	ChildSlot
	[
		// clear of the notch and the round corners
		SNew(SSafeZone).IsTitleSafe(true)[SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 24)[Text(34, Time)]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 80)
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
			.ShadowOffset(FVector2D(1.5, 1.5))
			.ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75))
			.ColorAndOpacity(this, &SSjezdHud::SplitColor)
			.Text(this, &SSjezdHud::Split)
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(32, 28)[Text(44, Speed)]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(28, 24)[Text(17, [this, Menu] { return Menu() ? FText::GetEmpty() : Info(); })]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Text(110, Count)]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.01f, 0.02f, 0.04f, 0.78f))
			.Padding(FMargin(36, 24))
			.Visibility_Lambda([this] { return !Model->bGyroTest && Card().IsEmpty() ? EVisibility::Hidden : EVisibility::HitTestInvisible; })
			[CardText]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(28, 24)[Text(13, [this] { return Debug(); }, "Mono")]]
	];
}

double SSjezdHud::SplitDelta() const
{
	const FSjezdLive Live = Model->Session->Run().Live();
	const auto& Ghost = Model->Session->Ghost().Final.Splits;
	const int32 N = Live.Splits.Num();
	return N > 0 && N <= Ghost.Num() ? Live.Splits[N - 1] - Ghost[N - 1] : 0.0;
}

FText SSjezdHud::Split() const
{
	// shown for 2 s after each split
	const FSjezdLive Live = Model->Session->Run().Live();
	if (Model->Session->Phase != ESjezdPhase::Run || Live.Splits.IsEmpty() || Live.Time - Live.Splits.Last() > 2.0) return FText::GetEmpty();
	return FText::FromString(FString::Printf(TEXT("%+.2f"), SplitDelta()));
}

FSlateColor SSjezdHud::SplitColor() const
{
	return SplitDelta() <= 0.0 ? FLinearColor(0.15f, 0.9f, 0.25f) : FLinearColor(1.0f, 0.15f, 0.1f);
}

FText SSjezdHud::Info() const
{
	const FSjezdSession& Ses = *Model->Session;
	const FSjezdLive Live = Ses.Run().Live();
	FString S = Tr(DisciplineKeys[static_cast<int32>(Ses.Discipline)]) + TEXT(" · ") + Tr(Ses.bAssisted ? TEXT("mode.assisted") : TEXT("mode.manual"));
	if (Live.Gates > 0)
	{
		S += FString::Printf(TEXT("\n%s %d/%d"), *Tr(TEXT("hud.gates")), Live.GatesPassed, Live.Gates);
		if (Live.Missed > 0) S += FString::Printf(TEXT(" · %d %s"), Live.Missed, *Tr(TEXT("hud.missed")));
	}
	else
	{
		S += FString::Printf(TEXT("\n%.1f %s"), Live.G, *Tr(TEXT("hud.g")));
	}
	if (Ses.Phase == ESjezdPhase::Run)
	{
		for (const auto& [bOn, Key] : {TPair<bool, const TCHAR*>(Live.bSkid, TEXT("hud.skid")), {Live.bAir, TEXT("hud.air")}, {Live.bPushing, TEXT("hud.push")},
				 {Live.bStab, TEXT("hud.stab")}, {Live.bHit, TEXT("hud.hit")}})
		{
			if (bOn) S += TEXT("\n") + Tr(Key);
		}
	}
	return FText::FromString(S);
}

FText SSjezdHud::Card() const
{
	const FSjezdSession& Ses = *Model->Session;
	if (Model->bPaused) return SjezdTexts::Get(TEXT("pause"));
	TArray<FString> L;
	if (Ses.Phase == ESjezdPhase::Ready && Model->bPhone)
	{
		const bool bTilt = Model->bTilt && Model->Tilt->Live();
		L = {Tr(DisciplineKeys[static_cast<int32>(Ses.Discipline)]), Tr(TouchKeys[static_cast<int32>(Ses.Discipline)]),
			Tr(Ses.bAssisted ? TEXT("mode.assisted.hint") : TEXT("mode.manual.hint")), Tr(bTilt ? TEXT("touch.hold") : TEXT("touch.stick.hint"))};
		if (!bTilt) L.RemoveAt(1);
		if (Model->bTilt && !bTilt) L.Add(Tr(TEXT("touch.nosensor")));
		return FText::FromString(FString::Join(L, TEXT("\n")));
	}
	if (Ses.Phase == ESjezdPhase::Ready)
	{
		L = {Tr(DisciplineKeys[static_cast<int32>(Ses.Discipline)]), Tr(ControlKeys[static_cast<int32>(Ses.Discipline)]),
			Tr(Ses.bAssisted ? TEXT("mode.assisted.hint") : TEXT("mode.manual.hint")), TEXT(""), Tr(TEXT("ready.space")), Tr(TEXT("menu.keys"))};
		return FText::FromString(FString::Join(L, TEXT("\n")));
	}
	const bool bEnd = Ses.Phase == ESjezdPhase::Outrun || (Ses.Phase == ESjezdPhase::Crash && Ses.PhaseT > FSjezdSession::CrashFade) || Ses.Phase == ESjezdPhase::Dnf;
	if (!bEnd) return FText::GetEmpty();

	const FSjezdLive Live = Ses.Run().Live();
	if (Ses.Phase == ESjezdPhase::Outrun)
	{
		L.Add(Tr(TEXT("result.finish")) + TEXT("  ") + Clock(Ses.Result.Time));
		L.Add(FString::Printf(TEXT("%s: %+.2f"), *Tr(TEXT("result.vsGhost")), Ses.Result.Time - Ses.Ghost().Final.Time));
		if (Ses.Result.Penalty > 0.0) L.Add(FString::Printf(TEXT("%s: +%.1f s"), *Tr(TEXT("result.penalty")), Ses.Result.Penalty));
	}
	else
	{
		L.Add(Tr(TEXT("result.dnf")));
		L.Add(FString::Printf(TEXT("%s %s %.0f m"), *Tr(CrashKey(Ses.Result.Crash)), *Tr(TEXT("crash.at")), Ses.Result.S));
	}
	auto Join = [](const auto& Values, auto Format)
	{
		TArray<FString> Parts;
		for (double V : Values) Parts.Add(Format(V));
		return FString::Join(Parts, TEXT(" · "));
	};
	if (!Live.Splits.IsEmpty()) L.Add(Tr(TEXT("result.splits")) + TEXT(": ") + Join(Live.Splits, Clock));
	L.Add(FString::Printf(TEXT("%s: %.1f km/h"), *Tr(TEXT("result.vmax")), Live.Vmax * 3.6));
	L.Add(FString::Printf(TEXT("%s: %.1f"), *Tr(TEXT("result.gmax")), Live.Gmax));
	if (!Live.Jumps.IsEmpty()) L.Add(Tr(TEXT("result.jumps")) + TEXT(": ") + Join(Live.Jumps, [](double V) { return FString::Printf(TEXT("%.1f m"), V); }));
	if (!Model->bPhone) L.Append({TEXT(""), Tr(TEXT("result.again"))});
	return FText::FromString(FString::Join(L, TEXT("\n")));
}

FText SSjezdHud::Debug() const
{
	if (!Model->bDebug) return FText::GetEmpty();
	const FSjezdSession& Ses = *Model->Session;
	const FSjezdPose P = Ses.Pose();
	const FSjezdLive Live = Ses.Run().Live();
	static const TCHAR* const Phases[] = {TEXT("READY"), TEXT("COUNTDOWN"), TEXT("RUN"), TEXT("OUTRUN"), TEXT("CRASH"), TEXT("DNF")};
	return FText::FromString(FString::Printf(
		TEXT("%.0f fps  %.2f ms\nsteps %d\nspec %hs\n%s\n%s%s\ns %.1f  lat %+.2f  y %.2f\npsi %+.3f  beta %+.2f\nv %.2f  G %.2f\ncx %+.2f  cy %+.2f"),
		Model->FrameMs > 0.0 ? 1000.0 / Model->FrameMs : 0.0, Model->FrameMs, Model->Steps, sjezd::SPEC_ID, *SjezdTiers::Current(),
		Phases[static_cast<int32>(Ses.Phase)], Live.bSkid ? TEXT(" SKID") : TEXT(""), P.S, P.Lat, P.Y, P.Psi, P.Beta, P.V, Live.G,
		Model->Input->Last.Cx, Model->Input->Last.Cy));
}

FText SSjezdHud::Gyro() const
{
	const FVector &R = Model->RawGravity, &G = Model->Tilt->Screen;
	const FVector2D Com = Model->Tilt->Com();
	return FText::FromString(FString::Printf(TEXT("raw  %+.2f  %+.2f  %+.2f\ng  %+.2f  %+.2f  %+.2f\nroll %+.1f°  pitch %+.1f°\ncx %+.2f  cy %+.2f"),
		R.X, R.Y, R.Z, G.X, G.Y, G.Z, FMath::RadiansToDegrees(Model->Tilt->Roll), FMath::RadiansToDegrees(Model->Tilt->Pitch), Com.X, Com.Y));
}

FString SSjezdHud::Label(ESjezdButton Id) const
{
	const FSjezdSession& Ses = *Model->Session;
	switch (Id)
	{
	case ESjezdButton::Mode: return Tr(Ses.bAssisted ? TEXT("mode.assisted") : TEXT("mode.manual"));
	case ESjezdButton::Control: return Tr(Model->bTilt ? TEXT("touch.tilt") : TEXT("touch.stick"));
	case ESjezdButton::Start: return Tr(TEXT("touch.start"));
	case ESjezdButton::Again: return Tr(TEXT("touch.again"));
	case ESjezdButton::Menu: return Tr(Ses.Phase == ESjezdPhase::Run || Ses.Phase == ESjezdPhase::Countdown || Ses.Phase == ESjezdPhase::Crash && Ses.PhaseT <= FSjezdSession::CrashFade ? TEXT("touch.close") : TEXT("touch.menu"));
	case ESjezdButton::Gyro: return Tr(Model->bGyroTest ? TEXT("touch.close") : TEXT("touch.gyro"));
	case ESjezdButton::None: return {};
	default: return Tr(DisciplineKeys[static_cast<int32>(Id) - static_cast<int32>(ESjezdButton::Sjezd)]);
	}
}

void SSjezdHud::PaintButtons(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FSjezdSession& Ses = *Model->Session;
	const FVector2D Size = Geometry.GetLocalSize();
	for (const FSjezdButton& B : FSjezdTouch::Buttons(Ses.Phase, Ses.PhaseT, Model->bGyroTest, Size.X < Size.Y))
	{
		const FVector2D At = B.Box.Min * Size, Extent = B.Box.GetSize() * Size;
		const bool bMain = B.Id == ESjezdButton::Start || B.Id == ESjezdButton::Again || static_cast<int32>(B.Id) - static_cast<int32>(ESjezdButton::Sjezd) == static_cast<int32>(Ses.Discipline);
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(Extent), FSlateLayoutTransform(FVector2f(At))), White, ESlateDrawEffect::None,
			bMain ? FLinearColor(0.85f, 0.10f, 0.01f, 0.92f) : FLinearColor(0.01f, 0.02f, 0.04f, 0.72f));
		const FString Text = Label(B.Id);
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", B.Id == ESjezdButton::Start || B.Id == ESjezdButton::Again ? 28 : 20);
		const FVector2D Wide = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font);
		FSlateDrawElement::MakeText(Out, Layer + 1, Geometry.ToPaintGeometry(FVector2f(Wide), FSlateLayoutTransform(FVector2f(At + (Extent - Wide) / 2.0))), Text, Font, ESlateDrawEffect::None, FLinearColor::White);
	}
	if (Model->Touch->Origin)
	{
		const FVector2D O = *Model->Touch->Origin * Size, K = O + Model->Touch->Com * FVector2D(1, -1) * FSjezdTouch::Full * FMath::Min(Size.X, Size.Y);
		for (const auto& [P, R, A] : {TTuple<FVector2D, double, float>(O, 60.0, 0.18f), {K, 26.0, 0.55f}})
		{
			FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(2 * R, 2 * R), FSlateLayoutTransform(FVector2f(P - FVector2D(R, R)))), White, ESlateDrawEffect::None, FLinearColor(1, 1, 1, A));
		}
	}
}

int32 SSjezdHud::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
	int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FVector2D Size = Geometry.GetLocalSize();
	auto Box = [&](FVector2D At, FVector2D Extent, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(Extent), FSlateLayoutTransform(FVector2f(At))), White, ESlateDrawEffect::None, Color);
	};
	const FSjezdSession& Ses = *Model->Session;
	// crash: fade to white
	if (Ses.Phase == ESjezdPhase::Crash) Box(FVector2D::ZeroVector, Size, FLinearColor(1, 1, 1, 0.85 * FMath::Min(1.0, Ses.PhaseT / FSjezdSession::CrashFade)));
	// progress along the track
	const double Done = FMath::Clamp(Ses.Pose().S / FSjezdTracks::Get().Finish(Ses.Discipline), 0.0, 1.0);
	Box({0, Size.Y - 6}, {Size.X, 6}, FLinearColor(0, 0, 0, 0.35));
	Box({0, Size.Y - 6}, {Size.X * Done, 6}, FLinearColor(1.0f, 0.35f, 0.02f, 1.0f));
	// centre of mass
	constexpr double Half = 44.0;
	const FVector2D Centre(Half + (Model->bPhone ? 0.06 * Size.X : 28.0), Size.Y - Half - 34);
	Box(Centre - FVector2D(Half, Half), FVector2D(Half, Half) * 2, FLinearColor(0, 0, 0, 0.3));
	Box(Centre - FVector2D(Half, 0.5), {2 * Half, 1}, FLinearColor(1, 1, 1, 0.35));
	Box(Centre - FVector2D(0.5, Half), {1, 2 * Half}, FLinearColor(1, 1, 1, 0.35));
	Box(Centre + FVector2D(Model->Input->Last.Cx, -Model->Input->Last.Cy) * (Half - 7) - FVector2D(7, 7), {14, 14}, FLinearColor(1.0f, 0.35f, 0.02f, 1.0f));
	const int32 Top = SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer + 1, Style, bParentEnabled);
	if (!Model->bPhone) return Top;
	PaintButtons(Geometry, Out, Top + 1);
	return Top + 2;
}
