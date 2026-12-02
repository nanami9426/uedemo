#pragma once

#include "Animation/AnimSingleNodeInstance.h"
#include "DialogueTurnAnimInstance.generated.h"

// Layers a planted turn over the NPC's current idle pose.
UCLASS(Transient)
class UDialogueTurnAnimInstance : public UAnimSingleNodeInstance
{
	GENERATED_BODY()

public:
	void CaptureStance();
	void SetStep(float Phase, float StepYaw);
	static float BodyProgress(float Phase);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
