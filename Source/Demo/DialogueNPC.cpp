#include "DialogueNPC.h"
#include "NPCDialogueWidget.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "DialogueNPC"

ADialogueNPC::ADialogueNPC()
{
	SpeakerName = LOCTEXT("DefaultSpeaker", "NPC");
	DialogueOptions = {
		{LOCTEXT("Greet", "打招呼"), LOCTEXT("Greeting", "哈喽~"), TEXT("Greet"), false},
		{LOCTEXT("Cancel", "取消"), FText::GetEmpty(), TEXT("Cancel"), true}
	};
}

void ADialogueNPC::OpenNPCDialogue(AActor* Interactor, FText OpeningLine)
{
	APawn* PlayerPawn = Cast<APawn>(Interactor);
	APlayerController* Player = PlayerPawn ? Cast<APlayerController>(PlayerPawn->GetController()) : nullptr;
	if (!Player || !Player->IsLocalController() || DialogueOptions.IsEmpty()
		|| (ActiveDialogue.IsValid() && ActiveDialogue->IsInViewport()))
	{
		return;
	}

	FVector ToPlayer = PlayerPawn->GetActorLocation() - GetActorLocation();
	ToPlayer.Z = 0;
	if (!ToPlayer.IsNearlyZero())
	{
		const FRotator Facing(0, ToPlayer.Rotation().Yaw, 0);
		if (AController* NPCController = GetController())
		{
			NPCController->SetControlRotation(Facing);
		}
		SetActorRotation(Facing);
	}

	if (UNPCDialogueWidget* Dialogue = CreateWidget<UNPCDialogueWidget>(Player, UNPCDialogueWidget::StaticClass()))
	{
		ActiveDialogue = Dialogue;
		Dialogue->Open(this, PlayerPawn, OpeningLine);
	}
}

void ADialogueNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ActiveDialogue.IsValid())
	{
		ActiveDialogue->CloseDialogue();
	}
	Super::EndPlay(EndPlayReason);
}

#undef LOCTEXT_NAMESPACE
