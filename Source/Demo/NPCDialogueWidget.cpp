#include "NPCDialogueWidget.h"
#include "DialogueNPC.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "NPCDialogueWidget"

namespace
{
	const FLinearColor Ivory(FColor(252, 246, 226));
	const FLinearColor Ink(FColor(34, 43, 42));
	const FLinearColor Gold(FColor(248, 207, 128));
	const FSlateRoundedBoxBrush ChoiceBrush(FLinearColor(FColor(39, 48, 47, 245)), 6.f);
	const FSlateRoundedBoxBrush SelectedBrush(Ivory, 6.f);
	const FSlateRoundedBoxBrush SpeechBrush(FLinearColor(FColor(26, 35, 35, 248)), 10.f);
	const FSlateRoundedBoxBrush KeyBrush(FLinearColor(FColor(71, 82, 79)), 4.f);
}

void UNPCDialogueWidget::Open(ADialogueNPC* InSpeaker, APawn* InPlayer, const FText& OpeningLine)
{
	Speaker = InSpeaker;
	PlayerPawn = InPlayer;
	Line = OpeningLine;
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Visible);
	if (AddToPlayerScreen(15))
	{
		APlayerController* Player = GetOwningPlayer();
		bPreviousCursor = Player->bShowMouseCursor;
		bOwnsInput = true;
		Player->SetShowMouseCursor(true);
		UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(Player, this, EMouseLockMode::DoNotLock, true);
		SetUserFocus(Player);
	}
}

TSharedRef<SWidget> UNPCDialogueWidget::MakeOption(int32 Index, const FText& Label)
{
	return SNew(SButton)
		.ButtonStyle(FCoreStyle::Get(), "NoBorder")
		.IsFocusable(false)
		.HAlign(HAlign_Fill)
		.ContentPadding(0)
		.OnHovered_Lambda([this, Index] { Highlight(Index); })
		.OnClicked_Lambda([this, Index] { return Choose(Index); })
		[
			SNew(SBorder)
			.BorderImage_Lambda([this, Index] { return Highlighted == Index ? &SelectedBrush : &ChoiceBrush; })
			.Padding(FMargin(10, 6))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(25).HeightOverride(25)
					[
						SNew(SBorder).BorderImage(&KeyBrush).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0)
						[
							SNew(STextBlock).Text(FText::AsNumber(Index + 1))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Ivory)
						]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(12, 0, 0, 0)
				[
					SNew(STextBlock).Text(Label).AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 17))
					.ColorAndOpacity_Lambda([this, Index] { return FSlateColor(Highlighted == Index ? Ink : Ivory); })
				]
			]
		];
}

TSharedRef<SWidget> UNPCDialogueWidget::RebuildWidget()
{
	SAssignNew(Choices, SScrollBox);
	if (Speaker.IsValid())
	{
		for (int32 Index = 0; Index < Speaker->DialogueOptions.Num(); ++Index)
		{
			Choices->AddSlot().Padding(0, 2)[MakeOption(Index, Speaker->DialogueOptions[Index].Label)];
		}
	}

	return SNew(SConstraintCanvas)
		+ SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).AutoSize(true)
		.Offset_Lambda([this] { return FMargin(MenuPosition.X, MenuPosition.Y, 0, 0); })
		[
			SAssignNew(Menu, SBox).WidthOverride(210)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).MaxDesiredHeight_Lambda([this] { return FOptionalSize(ListHeight); })[Choices.ToSharedRef()]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 3, 0, 0)
				[
					SNew(SBorder).BorderImage(&ChoiceBrush).Padding(FMargin(8, 3))
					[
						SNew(STextBlock).Text(LOCTEXT("Keys", "Tab 切换  ·  Enter 确认"))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11)).ColorAndOpacity(Ivory)
					]
				]
			]
		]
		+ SConstraintCanvas::Slot().Anchors(FAnchors(0.5f, 1.f)).Alignment(FVector2D(0.5, 1))
		.Offset(FMargin(0, -22, 0, 0)).AutoSize(true)
		[
			SAssignNew(Speech, SBox).WidthOverride_Lambda([this] { return FOptionalSize(DialogueWidth); })
			[
				SNew(SBorder).BorderImage(&SpeechBrush).Padding(FMargin(22, 12))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Speaker.IsValid() ? Speaker->SpeakerName : FText::GetEmpty())
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(Gold)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
					[
						SNew(STextBlock).Text_Lambda([this] { return Line; }).AutoWrapText(true)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 20)).ColorAndOpacity(Ivory)
					]
				]
			]
		];
}

void UNPCDialogueWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	if (!Speaker.IsValid() || !PlayerPawn.IsValid() || PlayerPawn.Get() != GetOwningPlayerPawn())
	{
		CloseDialogue();
		return;
	}
	if (!Menu || !Speech)
	{
		return;
	}

	const FVector2D View = Geometry.GetLocalSize();
	const FVector2D MenuSize = Menu->GetDesiredSize();
	const UCapsuleComponent* Capsule = Speaker->GetCapsuleComponent();
	const FVector Anchor = Speaker->GetActorLocation() + FVector::UpVector * Capsule->GetScaledCapsuleHalfHeight() * 0.65f;
	APlayerController* Player = GetOwningPlayer();
	FVector CameraLocation;
	FRotator CameraRotation;
	Player->GetPlayerViewPoint(CameraLocation, CameraRotation);
	const FVector Side = FRotationMatrix(CameraRotation).GetUnitAxis(EAxis::Y) * (Capsule->GetScaledCapsuleRadius() + 12.f);
	FVector2D Right, Left;
	FVector2D Position(View.X * 0.64, View.Y * 0.35);
	if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Player, Anchor + Side, Right, true))
	{
		Position = FVector2D(Right.X + 8.f, Right.Y - MenuSize.Y * 0.35f);
		if (Position.X + MenuSize.X > View.X - 10.f
			&& UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Player, Anchor - Side, Left, true))
		{
			Position.X = Left.X - MenuSize.X - 8.f;
		}
	}
	const float SpeechSpace = Speech->GetDesiredSize().Y + 34.f;
	Position.X = FMath::Clamp(Position.X, 10., FMath::Max(10., View.X - MenuSize.X - 10.));
	Position.Y = FMath::Clamp(Position.Y, 10., FMath::Max(10., View.Y - SpeechSpace - MenuSize.Y));
	const float NewWidth = FMath::Clamp(float(View.X) - 36.f, 1.f, 620.f);
	const float NewListHeight = FMath::Max(42.f, float(View.Y) - SpeechSpace - 55.f);
	if (!MenuPosition.Equals(Position, 0.25f) || NewWidth != DialogueWidth || NewListHeight != ListHeight)
	{
		MenuPosition = Position;
		DialogueWidth = NewWidth;
		ListHeight = NewListHeight;
		InvalidateLayoutAndVolatility();
	}
}

void UNPCDialogueWidget::Highlight(int32 Index)
{
	Highlighted = Index;
	if (Choices && Index >= 0 && Index < Choices->NumSlots())
	{
		Choices->ScrollDescendantIntoView(Choices->GetSlot(Index).GetWidget(), false);
	}
}

FReply UNPCDialogueWidget::Choose(int32 Index)
{
	ADialogueNPC* NPC = Speaker.Get();
	if (bOwnsInput && NPC && NPC->DialogueOptions.IsValidIndex(Index))
	{
		Highlight(Index);
		const FNPCDialogueOption Option = NPC->DialogueOptions[Index];
		if (Option.bCloseDialogue)
		{
			CloseDialogue();
		}
		else
		{
			Line = Option.Reply;
			InvalidateLayoutAndVolatility();
		}
		NPC->OnDialogueOptionSelected(Option.ActionId, PlayerPawn.Get());
	}
	return FReply::Handled();
}

FReply UNPCDialogueWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Speaker.IsValid() || Speaker->DialogueOptions.IsEmpty())
	{
		return Super::NativeOnPreviewKeyDown(Geometry, Event);
	}
	const FKey Key = Event.GetKey();
	const int32 Count = Speaker->DialogueOptions.Num();
	if (Key == EKeys::Tab)
	{
		Highlight((Highlighted + (Event.IsShiftDown() ? Count - 1 : 1)) % Count);
		return FReply::Handled();
	}
	if (Event.IsRepeat())
	{
		return FReply::Handled();
	}
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar)
	{
		return Choose(Highlighted);
	}
	if (Key == EKeys::Escape)
	{
		CloseDialogue();
		return FReply::Handled();
	}
	static const FKey Digits[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
	static const FKey Numpad[] = {EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine};
	for (int32 Index = 0; Index < FMath::Min(Count, int32(UE_ARRAY_COUNT(Digits))); ++Index)
	{
		if (Key == Digits[Index] || Key == Numpad[Index])
		{
			return Choose(Index);
		}
	}
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

FReply UNPCDialogueWidget::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return FReply::Handled().SetUserFocus(TakeWidget(), EFocusCause::Mouse);
}

void UNPCDialogueWidget::RestoreInput()
{
	if (bOwnsInput)
	{
		bOwnsInput = false;
		if (APlayerController* Player = GetOwningPlayer())
		{
			Player->SetShowMouseCursor(bPreviousCursor);
			UWidgetBlueprintLibrary::SetInputMode_GameOnly(Player, true);
		}
	}
}

void UNPCDialogueWidget::CloseDialogue()
{
	RestoreInput();
	RemoveFromParent();
}

void UNPCDialogueWidget::NativeDestruct()
{
	RestoreInput();
	Super::NativeDestruct();
}

void UNPCDialogueWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Menu.Reset();
	Speech.Reset();
	Choices.Reset();
}

#undef LOCTEXT_NAMESPACE
