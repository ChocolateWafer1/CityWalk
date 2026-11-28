#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateColorBrush.h"
#include "OutfitTypes.h"

DECLARE_DELEGATE_OneParam(FOnWardrobeSelectionChanged, const FOutfitSelection&);
DECLARE_DELEGATE_OneParam(FOnWardrobeFocusChanged, int32 /*Row*/);
DECLARE_DELEGATE_OneParam(FOnWardrobeOrbit, float /*DeltaYaw*/);
DECLARE_DELEGATE_OneParam(FOnWardrobeZoom, float /*WheelDelta*/);

/**
 * Full-screen wardrobe overlay. Rows: Shirt/Jacket, Pants/Shorts, Shoes, Hat, then the Enter button.
 * Required slots always cycle through real items; only the hat row offers "No hat".
 * Keyboard (W/S/A/D, arrows, Enter), gamepad (D-pad/stick, A) and mouse (arrows, drag to rotate, wheel to zoom).
 */
class SWardrobeWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWardrobeWidget) : _bResumeMode(false) {}
		SLATE_ARGUMENT(FOutfitSelection, InitialSelection)
		SLATE_ARGUMENT(bool, bResumeMode)
		SLATE_EVENT(FOnWardrobeSelectionChanged, OnSelectionChanged)
		SLATE_EVENT(FOnWardrobeFocusChanged, OnFocusChanged)
		SLATE_EVENT(FOnWardrobeOrbit, OnOrbit)
		SLATE_EVENT(FOnWardrobeZoom, OnZoom)
		SLATE_EVENT(FSimpleDelegate, OnConfirm)
		SLATE_EVENT(FSimpleDelegate, OnQuit)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetSelection(const FOutfitSelection& InSelection) { Selection = InSelection; }

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	static constexpr int32 NumSlotRows = 4;
	static constexpr int32 ConfirmRow = 4;

	TSharedRef<SWidget> MakeSlotRow(int32 Row, const FText& Label);
	TSharedRef<SWidget> MakeArrowButton(int32 Row, int32 Direction);

	void Cycle(int32 Row, int32 Direction);
	void SetFocusRow(int32 Row);
	FText GetOptionText(int32 Row) const;
	FText GetCountText(int32 Row) const;
	FSlateColor GetRowBackground(int32 Row) const;
	FSlateColor GetConfirmBackground() const;
	FSlateColor GetConfirmForeground() const;

	FOutfitSelection Selection;
	int32 FocusRow = 0;
	bool bResumeMode = false;
	bool bDragging = false;
	float FadeIn = 0.f;

	FOnWardrobeSelectionChanged OnSelectionChanged;
	FOnWardrobeFocusChanged OnFocusChanged;
	FOnWardrobeOrbit OnOrbit;
	FOnWardrobeZoom OnZoom;
	FSimpleDelegate OnConfirm;
	FSimpleDelegate OnQuit;

	FSlateRoundedBoxBrush PanelBrush = FSlateRoundedBoxBrush(FLinearColor(0.f, 0.f, 0.f, 0.55f), 14.f);
	FSlateRoundedBoxBrush RowBrush = FSlateRoundedBoxBrush(FLinearColor::White, 10.f);
	FSlateRoundedBoxBrush PillBrush = FSlateRoundedBoxBrush(FLinearColor::White, 22.f);
	FSlateColorBrush GradientBrush = FSlateColorBrush(FLinearColor::White);
	FButtonStyle ArrowStyle;
	FButtonStyle FlatStyle;
};

