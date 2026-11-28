#include "WardrobeCameraRig.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

namespace
{
	struct FFraming
	{
		float TargetHeight;   // cm relative to the bottom of the capsule (floor)
		float Distance;       // cm from the target
		float CameraLift;     // cm the camera sits above the target
		float FOV;            // horizontal degrees
		float ScreenShift;    // fraction of frame width the subject is pushed right (panel sits on the left)
	};

	// Indexed by wardrobe row: Top, Bottom, Shoes, Hat, then the confirm button (full body).
	const FFraming GFramings[] =
	{
		{ 135.f, 230.f,  5.f, 34.f, 0.13f },  // shirt / jacket: chest up
		{  70.f, 250.f, 20.f, 34.f, 0.13f },  // pants / shorts: hips and legs
		{  12.f, 150.f, 40.f, 36.f, 0.12f },  // shoes: low, looking down a little
		{ 168.f, 120.f,  4.f, 32.f, 0.12f },  // hat: head and shoulders
		{  95.f, 420.f, 10.f, 36.f, 0.14f },  // full body
	};
}

AWardrobeCameraRig::AWardrobeCameraRig(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	GetCameraComponent()->SetConstraintAspectRatio(false);
	GetCameraComponent()->SetFieldOfView(CurrentFOV);
	// No depth of field here: Unreal's DOF smears MetaHuman hair strands into a soft halo and softens the face even
	// when focused on it. A focal distance of 0 turns DOF off. The f-stop stays at 2.8 because the sample's
	// camera exposure is physical, so the f-stop still sets the picture's brightness.
	GetCameraComponent()->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
	GetCameraComponent()->PostProcessSettings.DepthOfFieldFocalDistance = 0.f;
	GetCameraComponent()->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
	GetCameraComponent()->PostProcessSettings.DepthOfFieldFstop = 2.8f;
	GetCameraComponent()->PostProcessBlendWeight = 1.f;
}

void AWardrobeCameraRig::SetSubject(AActor* InSubject)
{
	Subject = InSubject;
	OrbitYaw = TargetOrbitYaw = 0.f;
}

void AWardrobeCameraRig::ComputeDesired(FVector& OutLocation, FRotator& OutRotation, float& OutFOV) const
{
	const AActor* Actor = Subject.Get();
	if (!Actor) { OutLocation = GetActorLocation(); OutRotation = GetActorRotation(); OutFOV = CurrentFOV; return; }

	float FloorZ = Actor->GetActorLocation().Z;
	if (const ACharacter* Character = Cast<ACharacter>(Actor))
	{
		FloorZ -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	else
	{
		// Mover pawns: the colliding bounds (capsule) bottom is the floor.
		const FBox Box = Actor->GetComponentsBoundingBox(/*bNonColliding*/ false, /*bIncludeFromChildActors*/ false);
		if (Box.IsValid) { FloorZ = Box.Min.Z; }
	}

	const int32 NumFramings = static_cast<int32>(UE_ARRAY_COUNT(GFramings));
	const int32 Row = (FocusRow >= 0 && FocusRow < NumFramings) ? FocusRow : NumFramings - 1;
	const FFraming& F = GFramings[Row];

	const FVector Target(Actor->GetActorLocation().X, Actor->GetActorLocation().Y, FloorZ + F.TargetHeight);
	const FRotator Facing(0.f, Actor->GetActorRotation().Yaw + OrbitYaw, 0.f);
	const FVector Forward = Facing.Vector();
	const FVector Right = FRotationMatrix(Facing).GetScaledAxis(EAxis::Y);

	const float Distance = F.Distance * ZoomScale;
	const FVector CameraPos = Target + Forward * Distance + FVector(0.f, 0.f, F.CameraLift);

	// Push the subject to the right of frame by aiming the camera a little to its (camera-relative) left.
	const float FrameWidth = 2.f * Distance * FMath::Tan(FMath::DegreesToRadians(F.FOV * 0.5f));
	const FVector AimPoint = Target + Right * (F.ScreenShift * FrameWidth);

	OutLocation = CameraPos;
	OutRotation = (AimPoint - CameraPos).Rotation();
	OutFOV = F.FOV;
}

void AWardrobeCameraRig::SnapToTarget()
{
	OrbitYaw = TargetOrbitYaw;
	FVector Loc; FRotator Rot; float FOV;
	ComputeDesired(Loc, Rot, FOV);
	SetActorLocationAndRotation(Loc, Rot);
	CurrentFOV = FOV;
	GetCameraComponent()->SetFieldOfView(FOV);
}

void AWardrobeCameraRig::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	OrbitYaw = FMath::FInterpTo(OrbitYaw, TargetOrbitYaw, DeltaSeconds, 8.f);

	FVector Loc; FRotator Rot; float FOV;
	ComputeDesired(Loc, Rot, FOV);

	// Critically damped-feeling ease between framings.
	const FVector NewLoc = FMath::VInterpTo(GetActorLocation(), Loc, DeltaSeconds, 4.5f);
	const FRotator NewRot = FMath::RInterpTo(GetActorRotation(), Rot, DeltaSeconds, 5.5f);
	CurrentFOV = FMath::FInterpTo(CurrentFOV, FOV, DeltaSeconds, 4.5f);

	SetActorLocationAndRotation(NewLoc, NewRot);
	GetCameraComponent()->SetFieldOfView(CurrentFOV);
}

