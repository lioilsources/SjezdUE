// Ride HUD, start and result cards, debug panel. Slate only (plan UR11, ch. 9.6).
#pragma once

#include "Play/SjezdInputMixer.h"
#include "Play/SjezdSession.h"
#include "Play/SjezdTilt.h"
#include "Play/SjezdTouch.h"
#include "Widgets/SCompoundWidget.h"

/** What the HUD reads; filled by the player controller. */
struct FSjezdHudModel
{
	const FSjezdSession* Session = nullptr;
	const FSjezdInputMixer* Input = nullptr;
	bool bPaused = false, bCalm = false, bGhost = true, bDebug = false;
	/** Nothing at all, for comparison shots. */
	bool bHidden = false;
	/** Phone: buttons on the screen; tilt or touch steers. */
	bool bPhone = false, bTilt = true, bGyroTest = false;
	const FSjezdTilt* Tilt = nullptr;
	const FSjezdTouch* Touch = nullptr;
	FVector RawGravity = FVector::ZeroVector;
	double FrameMs = 0.0;
	int32 Steps = 0;
};

class SSjezdHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSjezdHud) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, const FSjezdHudModel* InModel);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
		int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	FText Split() const;
	FSlateColor SplitColor() const;
	double SplitDelta() const;
	FText Info() const;
	FText Card() const;
	FText Debug() const;
	FText Gyro() const;
	FString Label(ESjezdButton Id) const;
	void PaintButtons(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;

	const FSjezdHudModel* Model = nullptr;
};
