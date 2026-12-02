#include "DialogueNPC.h"
#include "DialogueTurnAnimInstance.h"
#include "NPCDialogueWidget.h"
#include "Components/SkeletalMeshComponent.h"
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

void ADialogueNPC::BeginPlay()
{
	Super::BeginPlay();
	USkeletalMeshComponent* CharacterMesh = GetMesh();
	if (CharacterMesh->GetAnimationMode() == EAnimationMode::AnimationSingleNode && CharacterMesh->AnimationData.AnimToPlay)
	{
		// The single-node instance keeps playing the asset configured on this NPC.
		CharacterMesh->SetAnimInstanceClass(UDialogueTurnAnimInstance::StaticClass());
		CharacterMesh->AddTickPrerequisiteActor(this);
	}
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

	if (UNPCDialogueWidget* Dialogue = CreateWidget<UNPCDialogueWidget>(Player, UNPCDialogueWidget::StaticClass()))
	{
		ActiveDialogue = Dialogue;
		Dialogue->Open(this, PlayerPawn, OpeningLine);

		FVector ToPlayer = PlayerPawn->GetActorLocation() - GetActorLocation();
		ToPlayer.Z = 0.0;
		if (ToPlayer.IsNearlyZero())
		{
			return;
		}

		TargetYaw = ToPlayer.Rotation().Yaw;
		if (TurnDuration <= 0.f)
		{
			BeginDialogueTurn();
		}
	}
}

void ADialogueNPC::BeginDialogueTurn()
{
	TurnStartYaw = GetActorRotation().Yaw;
	TurnYawDelta = FMath::FindDeltaAngleDegrees(TurnStartYaw, TargetYaw);
	const float Angle = FMath::Abs(TurnYawDelta);
	if (Angle <= 1.f)
	{
		return;
	}
	StepPairs = FMath::CeilToInt(Angle / 95.f);
	const float StepAngle = Angle / StepPairs;
	TurnDuration = StepPairs * FMath::GetMappedRangeValueClamped(FVector2f(0.f, 90.f), FVector2f(.35f, .84f), StepAngle);
	TurnElapsed = 0.f;
	if (auto* Anim = Cast<UDialogueTurnAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		Anim->CaptureStance();
	}
}

void ADialogueNPC::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (TurnDuration <= 0.f)
	{
		return;
	}

	TurnElapsed = FMath::Min(TurnElapsed + DeltaSeconds, TurnDuration);
	const float Position = StepPairs * (TurnElapsed / TurnDuration);
	const int32 Pair = FMath::Min(FMath::FloorToInt(Position), StepPairs - 1);
	const float Phase = Position - Pair;
	const float StepYaw = TurnYawDelta / StepPairs;
	if (auto* Anim = Cast<UDialogueTurnAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		Anim->SetStep(Phase, StepYaw);
	}
	FRotator Facing = GetActorRotation();
	Facing.Yaw = FRotator::NormalizeAxis(TurnStartYaw + StepYaw * (Pair + UDialogueTurnAnimInstance::BodyProgress(Phase)));
	if (AController* NPCController = GetController())
	{
		FRotator ControlRotation = NPCController->GetControlRotation();
		ControlRotation.Yaw = Facing.Yaw;
		NPCController->SetControlRotation(ControlRotation);
	}
	SetActorRotation(Facing);
	if (TurnElapsed >= TurnDuration)
	{
		TurnDuration = 0.f;
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(Facing.Yaw, TargetYaw)) > 1.)
		{
			BeginDialogueTurn();
		}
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
