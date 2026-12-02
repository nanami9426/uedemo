#include "DialogueTurnAnimInstance.h"
#include "Animation/AnimSingleNodeInstanceProxy.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "TwoBoneIK.h"

namespace
{
	const FName FootNames[] = {TEXT("Foot_L"), TEXT("Foot_R")};

	FCompactPoseBoneIndex Bone(const FBoneContainer& Bones, FName Name)
	{
		return Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(Name)));
	}

	// Pose is local-space. Solve in component space so scaled FBX roots retain their leg lengths.
	void PlaceFoot(FCompactPose& Pose, FCSPose<FCompactPose>& Idle, FCompactPoseBoneIndex Ankle,
		const FVector& Shift, const FVector& Effector, const FQuat& Sole, const FVector& Forward, float Lift)
	{
		const FCompactPoseBoneIndex Knee = Pose.GetParentBoneIndex(Ankle);
		const FCompactPoseBoneIndex Thigh = Pose.GetParentBoneIndex(Knee);
		FTransform Upper = Idle.GetComponentSpaceTransform(Thigh);
		FTransform Lower = Idle.GetComponentSpaceTransform(Knee);
		FTransform Foot = Idle.GetComponentSpaceTransform(Ankle);
		Upper.AddToTranslation(Shift);
		Lower.AddToTranslation(Shift);
		Foot.AddToTranslation(Shift);
		const FVector Axis = (Foot.GetLocation() - Upper.GetLocation()).GetSafeNormal();
		const FVector Bend = FVector::VectorPlaneProject(Lower.GetLocation() - Upper.GetLocation(), Axis).GetSafeNormal(UE_SMALL_NUMBER, Forward);
		const FVector Pole = Upper.GetLocation() + (Bend + Forward * (.35f * Lift)) * 80.;
		AnimationCore::SolveTwoBoneIK(Upper, Lower, Foot, Pole, Effector, false, 1., 1.);
		const FQuat Parent = Idle.GetComponentSpaceTransform(Pose.GetParentBoneIndex(Thigh)).GetRotation();
		Pose[Thigh].SetRotation(Parent.Inverse() * Upper.GetRotation());
		Pose[Knee].SetRotation(Upper.GetRotation().Inverse() * Lower.GetRotation());
		Pose[Ankle].SetRotation(Lower.GetRotation().Inverse() * Sole);
	}

	struct FDialogueTurnProxy : FAnimSingleNodeInstanceProxy
	{
		using FAnimSingleNodeInstanceProxy::FAnimSingleNodeInstanceProxy;

		FTransform MeshToActor;
		FTransform FeetAtRest[2];
		float Phase = 0.f;
		float StepYaw = 0.f;
		bool bHasStance = false;

		virtual bool Evaluate(FPoseContext& Output) override
		{
			FAnimSingleNodeInstanceProxy::Evaluate(Output);
			if (!bHasStance || Phase <= 0.f || Phase >= 1.f)
			{
				return true;
			}

			const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
			const FCompactPoseBoneIndex Hips = Bone(Bones, TEXT("Hips"));
			const FCompactPoseBoneIndex Feet[] = {Bone(Bones, FootNames[0]), Bone(Bones, FootNames[1])};
			if (!Hips.IsValid() || !Feet[0].IsValid() || !Feet[1].IsValid())
			{
				return true;
			}

			FCSPose<FCompactPose> Idle;
			Idle.InitPose(Output.Pose);
			const float Body = UDialogueTurnAnimInstance::BodyProgress(Phase);
			const float Strength = FMath::Clamp(FMath::Abs(StepYaw) / 50.f, 0.f, 1.f);
			const float Contact = FMath::SmoothStep(0.f, .10f, Phase) * (1.f - FMath::SmoothStep(.91f, 1.f, Phase));
			const float LeadSide = FMath::Sign(StepYaw);
			const float WeightShift = FMath::Sin(2.f * PI * Phase);
			// Move over the supporting leg before lifting the other foot.
			const FVector Shift = MeshToActor.InverseTransformVector(FVector(
				0., -LeadSide * 3.0 * Strength * WeightShift,
				-Strength * (1.5 * Contact + 1.1 * WeightShift * WeightShift)));
			const FCompactPoseBoneIndex HipParent = Bones.GetParentBoneIndex(Hips);
			Output.Pose[Hips].AddToTranslation(HipParent.IsValid()
				? Idle.GetComponentSpaceTransform(HipParent).InverseTransformVector(Shift) : Shift);

			const FVector Up = MeshToActor.InverseTransformVectorNoScale(FVector::UpVector);
			const float LeadYaw = FMath::Clamp(StepYaw * (FMath::SmoothStep(0.f, .63f, Phase) - Body), -34.f, 34.f);
			auto TurnUpperBody = [&](FName Name, float Fraction)
			{
				const FCompactPoseBoneIndex Index = Bone(Bones, Name);
				if (Index.IsValid() && Bones.GetParentBoneIndex(Index).IsValid())
				{
					const FQuat Parent = Idle.GetComponentSpaceTransform(Bones.GetParentBoneIndex(Index)).GetRotation();
					const FQuat Twist(Parent.UnrotateVector(Up), FMath::DegreesToRadians(LeadYaw * Fraction));
					Output.Pose[Index].SetRotation(Twist * Output.Pose[Index].GetRotation());
				}
			};
			TurnUpperBody(TEXT("Chest"), .48f);
			TurnUpperBody(TEXT("Neck"), .52f);

			const FVector Forward = MeshToActor.InverseTransformVectorNoScale(FVector::ForwardVector);
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const bool bLeads = Side == (StepYaw > 0.f ? 1 : 0);
				const float Start = bLeads ? .10f : .50f;
				const float Swing = FMath::Clamp((Phase - Start) / .40f, 0.f, 1.f);
				const float FootProgress = FMath::SmoothStep(0.f, 1.f, Swing);
				const float Lift = FMath::Square(FMath::Sin(PI * Swing)) * Strength;
				const FQuat CounterYaw(FVector::UpVector, FMath::DegreesToRadians(StepYaw * (FootProgress - Body)));
				const FTransform& RestFoot = FeetAtRest[Side];
				FVector Target = CounterYaw.RotateVector(MeshToActor.TransformPosition(RestFoot.GetLocation()));
				Target.Y += (Side == 1 ? 1. : -1.) * 1.5 * Lift;
				Target.Z += 7.5 * Lift;
				const FQuat RollThrough(FVector::RightVector, FMath::DegreesToRadians(-9.f * Lift * (1.f - 2.f * Swing)));
				const FQuat Sole = MeshToActor.InverseTransformRotation(
					CounterYaw * RollThrough * MeshToActor.TransformRotation(RestFoot.GetRotation()));

				const FCompactPoseBoneIndex Ankle = Feet[Side];
				const FTransform& Foot = Idle.GetComponentSpaceTransform(Ankle);
				const FVector Effector = FMath::Lerp(Foot.GetLocation(), MeshToActor.InverseTransformPosition(Target), Contact);
				const FQuat FootRotation = FQuat::Slerp(Foot.GetRotation(), Sole, Contact);
				PlaceFoot(Output.Pose, Idle, Ankle, Shift, Effector, FootRotation, Forward, Lift);
			}
			return true;
		}
	};
}

FAnimInstanceProxy* UDialogueTurnAnimInstance::CreateAnimInstanceProxy()
{
	return new FDialogueTurnProxy(this);
}

void UDialogueTurnAnimInstance::CaptureStance()
{
	auto& Proxy = GetProxyOnGameThread<FDialogueTurnProxy>();
	USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	Proxy.bHasStance = false;
	const int32 Hips = Mesh->GetBoneIndex(TEXT("Hips"));
	if (Hips == INDEX_NONE)
	{
		return;
	}
	Proxy.MeshToActor = Mesh->GetComponentTransform().GetRelativeTransform(Mesh->GetOwner()->GetActorTransform());
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Foot = Mesh->GetBoneIndex(FootNames[Side]);
		if (Foot == INDEX_NONE || Mesh->GetSkeletalMeshAsset()->GetRefSkeleton().GetDepthBetweenBones(Foot, Hips) < 3)
		{
			return;
		}
		Proxy.FeetAtRest[Side] = Mesh->GetSocketTransform(FootNames[Side], RTS_Component);
	}
	Proxy.bHasStance = true;
}

void UDialogueTurnAnimInstance::SetStep(float Phase, float StepYaw)
{
	auto& Proxy = GetProxyOnGameThread<FDialogueTurnProxy>();
	Proxy.Phase = Phase;
	Proxy.StepYaw = StepYaw;
}

float UDialogueTurnAnimInstance::BodyProgress(float Phase)
{
	return .48f * FMath::SmoothStep(.10f, .62f, Phase) + .52f * FMath::SmoothStep(.38f, .92f, Phase);
}
