#pragma once

#include "Blueprint/UserWidget.h"
#include "NPCDialogueWidget.generated.h"

class ADialogueNPC;
class SBox;
class SScrollBox;

UCLASS()
class UNPCDialogueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Open(ADialogueNPC* InSpeaker, APawn* InPlayer, const FText& OpeningLine);
	void CloseDialogue();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeDestruct() override;

private:
	TSharedRef<SWidget> MakeOption(int32 Index, const FText& Label);
	void Highlight(int32 Index);
	FReply Choose(int32 Index);
	void RestoreInput();

	TWeakObjectPtr<ADialogueNPC> Speaker;
	TWeakObjectPtr<APawn> PlayerPawn;
	FText Line;
	int32 Highlighted = 0;
	bool bOwnsInput = false;
	bool bPreviousCursor = false;
	FVector2D MenuPosition = FVector2D::ZeroVector;
	float DialogueWidth = 580.f;
	float ListHeight = 260.f;
	TSharedPtr<SBox> Menu;
	TSharedPtr<SBox> Speech;
	TSharedPtr<SScrollBox> Choices;
};
