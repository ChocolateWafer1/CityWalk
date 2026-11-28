#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "OutfitTypes.h"
#include "WardrobeCameraRig.generated.h"

/**
 * Camera used while the wardrobe is open. It orbits the player, frames the body part of the slot
 * being edited and eases smoothly between framings.
 */
UCLASS(NotPlaceable, Transient)
class CITYWALK_API AWardrobeCameraRig : public ACameraActor
{
	GENERATED_BODY()

public:
	AWardrobeCameraRig(const FObjectInitializer& ObjectInitializer);

	void SetSubject(AActor* InSubject);
	void SetFocus(int32 InFocusRow) { FocusRow = InFocusRow; }
	void AddOrbit(float DeltaYaw) { TargetOrbitYaw += DeltaYaw; }
	void SetOrbitAbsolute(float Yaw) { OrbitYaw = TargetOrbitYaw = Yaw; }
	void AddZoom(float Delta) { ZoomScale = FMath::Clamp(ZoomScale - Delta * 0.08f, 0.6f, 1.4f); }

	/** Snap to the current framing immediately (used when the rig is first shown). */
	void SnapToTarget();

	virtual void Tick(float DeltaSeconds) override;

private:
	void ComputeDesired(FVector& OutLocation, FRotator& OutRotation, float& OutFOV) const;

	TWeakObjectPtr<AActor> Subject;
	int32 FocusRow = INDEX_NONE;
	float OrbitYaw = 0.f;
	float TargetOrbitYaw = 0.f;
	float ZoomScale = 1.f;
	float CurrentFOV = 36.f;
};


