// Ride HUD, start and result cards, debug panel. Slate only (plan UR11, ch. 9.6).
#pragma once

#include "Play/SjezdInputMixer.h"
#include "Play/SjezdSession.h"
#include "Widgets/SCompoundWidget.h"

/** What the HUD reads; filled by the player controller. */
struct FSjezdHudModel
{
	const FSjezdSession* Session = nullptr;
	const FSjezdInputMixer* Input = nullptr;
	bool bPaused = false, bCalm = false, bGhost = true, bDebug = false;
	/** Nothing at all, for comparison shots. */
	bool bHidden = false;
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

	const FSjezdHudModel* Model = nullptr;
};
