// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BlinkComponent.generated.h"

class USkeletalMeshComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class DEMO_API UBlinkComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UBlinkComponent();

	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	// 模型中眨眼形变的名字
	UPROPERTY(EditAnyWhere, Category="Blink")
	FName MorphName = TEXT("まばたき");
	
	// 两次眨眼之间的间隔，meta用来给属性添加额外设置，ClampMin用来限制UE编辑器中，这个属性的最小输入值
	UPROPERTY(EditAnyWhere, Category = "Blink", meta = (ClampMin = "0.1"))
	float BlinkInterval = 10.0f;

	UPROPERTY(EditAnyWhere, Category = "Blink", meta = (ClampMin = "0.1"))
	float BlinkDuration = 0.2f;

	// 上下随机浮动的幅度
	UPROPERTY(EditAnyWhere, Category = "Blink", meta = (ClampMin = "0.0"))
	float BlinkIntervalVariation = 6.0f;

private:
	// 游戏开始时找到的角色模型组件
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> TargetMesh = nullptr;
	
	// 当前这一轮累计经过的时间（秒）
	float ElapsedTime = 0.0f;
	float CurrentWaitTime = 10.0f;
	void ChooseNextWaitTime();
};
