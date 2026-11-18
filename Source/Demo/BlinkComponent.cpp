// Fill out your copyright notice in the Description page of Project Settings.


#include "BlinkComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"


// Sets default values for this component's properties
UBlinkComponent::UBlinkComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

}


// Called when the game starts
void UBlinkComponent::BeginPlay()
{
	Super::BeginPlay();

	// GetOwner()：这个眨眼组件挂在哪个 Actor 身上
	// Cast：确认它是不是一个 Character
	ACharacter* Character = Cast<ACharacter>(GetOwner());

	if (Character) {
		TargetMesh = Character->GetMesh();
	}

	if (!IsValid(TargetMesh)) {
		UE_LOG(LogTemp, Warning, TEXT("BlinkComponent: Character Mesh not found."));
		SetComponentTickEnabled(false);
		return;
	}

	// 初始状态：睁眼
	TargetMesh->SetMorphTarget(MorphName, 0.0f);
	
}


// Called every frame
void UBlinkComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsValid(TargetMesh))
	{
		return;
	}

	ElapsedTime += DeltaTime;
	const float WaitTime = CurrentWaitTime;

	// 还没等够时间，继续保持睁眼
	if (ElapsedTime < WaitTime)
	{
		return;
	}

	const float Duration = FMath::Max(BlinkDuration, 0.01f);
	const float Progress = FMath::Clamp(
		(ElapsedTime - WaitTime) / Duration,
		0.0f,
		1.0f);

	// 进度 0 → 0.5 → 1
	// 权重 0 → 1   → 0
	const float Weight = 1.0f - FMath::Abs(Progress * 2.0f - 1.0f);

	TargetMesh->SetMorphTarget(MorphName, Weight);
	if (Progress >= 1.0f){
		ElapsedTime = 0.0f;
		ChooseNextWaitTime();
	}
}

void UBlinkComponent::ChooseNextWaitTime()
{
	const float Variation = FMath::Max(BlinkIntervalVariation, 0.0f);

	// 基础间隔 + 随机浮动，保证至少等待 0.1 秒
	CurrentWaitTime = FMath::Max(
		BlinkInterval + FMath::FRandRange(-Variation, Variation),
		0.1f);
}
