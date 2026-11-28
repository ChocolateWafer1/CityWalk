#include "SWardrobeWidget.h"

#include "OutfitSettings.h"
#include "Brushes/SlateColorBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CityWalkWardrobe"

namespace WardrobeStyle
{
	static FSlateFontInfo Font(const char* Weight, int32 Size, int32 LetterSpacing = 0)
	{
		FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle(Weight, Size);
		Info.LetterSpacing = LetterSpacing;
		return Info;
	}

	static const FLinearColor TextPrimary(0.95f, 0.95f, 0.95f, 1.f);
	static const FLinearColor TextMuted(0.62f, 0.63f, 0.66f, 1.f);
	static const FLinearColor Accent(0.98f, 0.98f, 0.98f, 1.f);
}

void SWardrobeWidget::Construct(const FArguments& InArgs)
{
	Selection = InArgs._InitialSelection;
	bResumeMode = InArgs._bResumeMode;
	OnSelectionChanged = InArgs._OnSelectionChanged;
	OnFocusChanged = InArgs._OnFocusChanged;
	OnOrbit = InArgs._OnOrbit;
	OnZoom = InArgs._OnZoom;
	OnConfirm = InArgs._OnConfirm;
	OnQuit = InArgs._OnQuit;

	ArrowStyle = FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(1.f, 1.f, 1.f, 0.07f), 8.f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(1.f, 1.f, 1.f, 0.20f), 8.f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(1.f, 1.f, 1.f, 0.32f), 8.f))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	FlatStyle = FButtonStyle()
		.SetNormal(FSlateNoResource())
		.SetHovered(FSlateNoResource())
		.SetPressed(FSlateNoResource())
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	using namespace WardrobeStyle;

	SetColorAndOpacity(TAttribute<FLinearColor>::CreateLambda([this]() { return FLinearColor(1.f, 1.f, 1.f, FMath::SmoothStep(0.f, 1.f, FadeIn)); }));

	ChildSlot
	[
		SNew(SOverlay)

		// Soft darkening on the left so the panel reads well over any city background.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill)
		[
			SNew(SBox).WidthOverride(620.f)
			[
				SNew(SImage).Image(&GradientBrush).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.28f))
			]
		]

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(64.f, 0.f, 0.f, 0.f))
		[
			SNew(SBox).WidthOverride(440.f)
			[
				SNew(SBorder)
				.BorderImage(&PanelBrush)
				.Padding(FMargin(28.f, 26.f))
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Title", "WARDROBE"))
						.Font(Font("Bold", 30, 220))
						.ColorAndOpacity(TextPrimary)
					]

					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 18.f)
					[
						SNew(STextBlock)
						.Text(bResumeMode
							? LOCTEXT("SubtitleResume", "Change your outfit, then head back out.")
							: LOCTEXT("Subtitle", "Pick your outfit before heading into the city."))
						.Font(Font("Regular", 12))
						.ColorAndOpacity(TextMuted)
						.AutoWrapText(true)
					]

					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[ MakeSlotRow(0, LOCTEXT("RowTop", "SHIRT / JACKET")) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[ MakeSlotRow(1, LOCTEXT("RowBottom", "PANTS / SHORTS")) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[ MakeSlotRow(2, LOCTEXT("RowShoes", "SHOES")) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 20.f)
					[ MakeSlotRow(3, LOCTEXT("RowHat", "HAT")) ]

					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SButton)
						.ButtonStyle(&FlatStyle)
						.OnClicked_Lambda([this]() { OnConfirm.ExecuteIfBound(); return FReply::Handled(); })
						.OnHovered_Lambda([this]() { SetFocusRow(ConfirmRow); })
						[
							SNew(SBorder)
							.BorderImage(&PillBrush)
							.BorderBackgroundColor(this, &SWardrobeWidget::GetConfirmBackground)
							.HAlign(HAlign_Center)
							.Padding(FMargin(0.f, 13.f))
							[
								SNew(STextBlock)
								.Text(bResumeMode ? LOCTEXT("Resume", "BACK TO THE CITY") : LOCTEXT("Enter", "ENTER THE CITY"))
								.Font(Font("Bold", 15, 180))
								.ColorAndOpacity(this, &SWardrobeWidget::GetConfirmForeground)
							]
						]
					]

					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
					[
						SNew(SButton)
						.ButtonStyle(&FlatStyle)
						.OnClicked_Lambda([this]() { OnQuit.ExecuteIfBound(); return FReply::Handled(); })
						[
							SNew(STextBlock)
							.Text(LOCTEXT("Quit", "Quit game"))
							.Font(Font("Regular", 11))
							.ColorAndOpacity(TextMuted)
						]
					]
				]
			]
		]

		// Control hints.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 0.f, 28.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("Hints", "W / S  select     A / D  change     Drag  rotate     Wheel  zoom     Enter  start"))
			.Font(Font("Regular", 11, 60))
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.55f))
			.ShadowOffset(FVector2D(1.f, 1.f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f))
		]
	];
}

TSharedRef<SWidget> SWardrobeWidget::MakeArrowButton(int32 Row, int32 Direction)
{
	return SNew(SButton)
		.ButtonStyle(&ArrowStyle)
		.ContentPadding(FMargin(14.f, 4.f))
		.VAlign(VAlign_Center)
		.OnClicked_Lambda([this, Row, Direction]()
		{
			SetFocusRow(Row);
			Cycle(Row, Direction);
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(FText::FromString(Direction < 0 ? TEXT("‹") : TEXT("›")))
			.Font(WardrobeStyle::Font("Bold", 22))
			.ColorAndOpacity(WardrobeStyle::TextPrimary)
		];
}

TSharedRef<SWidget> SWardrobeWidget::MakeSlotRow(int32 Row, const FText& Label)
{
	using namespace WardrobeStyle;

	return SNew(SBorder)
		.BorderImage(&RowBrush)
		.BorderBackgroundColor(this, &SWardrobeWidget::GetRowBackground, Row)
		.Padding(FMargin(14.f, 10.f))
		.OnMouseButtonDown_Lambda([this, Row](const FGeometry&, const FPointerEvent&)
		{
			SetFocusRow(Row);
			return FReply::Handled();
		})
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(STextBlock).Text(Label).Font(Font("Bold", 10, 160)).ColorAndOpacity(TextMuted)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(STextBlock)
					.Text_Lambda([this, Row]() { return GetCountText(Row); })
					.Font(Font("Regular", 10))
					.ColorAndOpacity(TextMuted)
				]
			]

			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeArrowButton(Row, -1) ]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(10.f, 0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this, Row]() { return GetOptionText(Row); })
					.Font(Font("Bold", 17))
					.ColorAndOpacity(TextPrimary)
					.Justification(ETextJustify::Center)
				]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeArrowButton(Row, +1) ]
			]
		];
}

FText SWardrobeWidget::GetOptionText(int32 Row) const
{
	const TArray<FOutfitOption>& Options = UOutfitSettings::Get()->GetOptions(static_cast<EOutfitSlot>(Row));
	const int32 Index = Selection.Get(static_cast<EOutfitSlot>(Row));
	if (Row == static_cast<int32>(EOutfitSlot::Hat) && Index == INDEX_NONE)
	{
		return LOCTEXT("NoHat", "No hat");
	}
	return Options.IsValidIndex(Index) ? FText::FromString(Options[Index].DisplayName) : FText::FromString(TEXT("-"));
}

FText SWardrobeWidget::GetCountText(int32 Row) const
{
	const TArray<FOutfitOption>& Options = UOutfitSettings::Get()->GetOptions(static_cast<EOutfitSlot>(Row));
	const int32 Index = Selection.Get(static_cast<EOutfitSlot>(Row));
	const bool bHat = Row == static_cast<int32>(EOutfitSlot::Hat);
	const int32 Total = Options.Num() + (bHat ? 1 : 0);
	const int32 Position = bHat ? Index + 2 : Index + 1;
	return FText::FromString(FString::Printf(TEXT("%d / %d"), Position, Total));
}

FSlateColor SWardrobeWidget::GetRowBackground(int32 Row) const
{
	return FocusRow == Row ? FLinearColor(1.f, 1.f, 1.f, 0.13f) : FLinearColor(1.f, 1.f, 1.f, 0.035f);
}

FSlateColor SWardrobeWidget::GetConfirmBackground() const
{
	return FocusRow == ConfirmRow ? FLinearColor(1.f, 1.f, 1.f, 1.f) : FLinearColor(1.f, 1.f, 1.f, 0.82f);
}

FSlateColor SWardrobeWidget::GetConfirmForeground() const
{
	return FLinearColor(0.03f, 0.03f, 0.035f, 1.f);
}

void SWardrobeWidget::Cycle(int32 Row, int32 Direction)
{
	if (Row < 0 || Row >= NumSlotRows) { return; }

	const EOutfitSlot SlotType = static_cast<EOutfitSlot>(Row);
	const int32 Num = UOutfitSettings::Get()->GetOptions(SlotType).Num();

	if (SlotType == EOutfitSlot::Hat)
	{
		// Positions: 0 = no hat, 1..Num = hats.
		const int32 Count = Num + 1;
		const int32 Pos = (Selection.Hat + 1 + Direction + Count) % Count;
		Selection.Hat = Pos - 1;
	}
	else
	{
		if (Num <= 0) { return; }
		// Required slot: wraps around but never leaves the slot empty.
		Selection.Set(SlotType, (Selection.Get(SlotType) + Direction + Num) % Num);
	}

	OnSelectionChanged.ExecuteIfBound(Selection);
}

void SWardrobeWidget::SetFocusRow(int32 Row)
{
	Row = FMath::Clamp(Row, 0, ConfirmRow);
	if (Row != FocusRow)
	{
		FocusRow = Row;
		OnFocusChanged.ExecuteIfBound(FocusRow);
	}
}

FReply SWardrobeWidget::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	if (Key == EKeys::W || Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up)
	{
		SetFocusRow(FocusRow - 1);
		return FReply::Handled();
	}
	if (Key == EKeys::S || Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Tab)
	{
		SetFocusRow(FocusRow + 1);
		return FReply::Handled();
	}
	if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left)
	{
		Cycle(FocusRow, -1);
		return FReply::Handled();
	}
	if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right)
	{
		Cycle(FocusRow, +1);
		return FReply::Handled();
	}
	if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder)
	{
		if (OnOrbit.IsBound()) { OnOrbit.Execute(-25.f); }
		return FReply::Handled();
	}
	if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder)
	{
		if (OnOrbit.IsBound()) { OnOrbit.Execute(25.f); }
		return FReply::Handled();
	}
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Gamepad_Special_Right)
	{
		OnConfirm.ExecuteIfBound();
		return FReply::Handled();
	}
	if ((Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) && bResumeMode)
	{
		OnConfirm.ExecuteIfBound();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FNavigationReply SWardrobeWidget::OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent)
{
	switch (InNavigationEvent.GetNavigationType())
	{
	case EUINavigation::Up:    SetFocusRow(FocusRow - 1); break;
	case EUINavigation::Down:  SetFocusRow(FocusRow + 1); break;
	case EUINavigation::Left:  Cycle(FocusRow, -1); break;
	case EUINavigation::Right: Cycle(FocusRow, +1); break;
	default: break;
	}
	return FNavigationReply::Stop();
}

FReply SWardrobeWidget::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton || MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		bDragging = true;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	return FReply::Unhandled();
}

FReply SWardrobeWidget::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bDragging)
	{
		bDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply SWardrobeWidget::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bDragging && HasMouseCapture())
	{
		if (OnOrbit.IsBound()) { OnOrbit.Execute(MouseEvent.GetCursorDelta().X * 0.35f); }
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SWardrobeWidget::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (OnZoom.IsBound()) { OnZoom.Execute(MouseEvent.GetWheelDelta()); }
	return FReply::Handled();
}

void SWardrobeWidget::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	FadeIn = FMath::Min(1.f, FadeIn + InDeltaTime * 2.5f);
}

#undef LOCTEXT_NAMESPACE
