#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OutfitTypes.h"
#include "CityWalkWorldSubsystem.generated.h"

class APawn;
class APlayerController;
class AWardrobeCameraRig;
class SWardrobeWidget;
class SWidget;
class UOutfitComponent;
class UCityWalkHarness;

/**
 * Drives the game flow on top of the animation sample's character, without modifying its blueprints:
 * swaps in the MetaHuman visual, dresses the player, opens the wardrobe on join, blends the camera into
 * gameplay, and reopens the wardrobe on Esc / gamepad Start.
 */
UCLASS()
class CITYWALK_API UCityWalkWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "CityWalk")
	void OpenWardrobe(bool bResumeMode);

	UFUNCTION(BlueprintCallable, Category = "CityWalk")
	void CloseWardrobe();

	bool IsWardrobeOpen() const { return WardrobeWidget.IsValid(); }

	// Harness hooks (offscreen photo/test runs).
	void HarnessApplyOutfit(const FOutfitSelection& Selection);
	void HarnessSetWardrobeUIVisible(bool bVisible);
	AWardrobeCameraRig* HarnessGetCameraRig() const;
	void HarnessDumpCharacter(TArray<FString>& OutLines) const;

private:
	void HandleNewPawn(APawn* NewPawn);
	void SetupPlayer(APlayerController* PC, APawn* Pawn);
	void ApplyVisualOverride(APawn* Pawn);
	void FinishSetup(APlayerController* PC, APawn* Pawn);
	void BindGameplayKeys(APlayerController* PC);
	void OnMenuKey();
	void SaveOutfit() const;
	FOutfitSelection LoadOutfit() const;
	void QuitGame();

	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<APawn> PlayerPawn;
	TWeakObjectPtr<UOutfitComponent> Outfit;
	TWeakObjectPtr<AWardrobeCameraRig> CameraRig;
	TSharedPtr<SWardrobeWidget> WardrobeWidget;
	TSharedPtr<SWidget> WardrobeHost;
	FTimerHandle RestoreInputTimer;
	bool bKeysBound = false;

	UPROPERTY(Transient)
	TObjectPtr<UCityWalkHarness> Harness;
};
