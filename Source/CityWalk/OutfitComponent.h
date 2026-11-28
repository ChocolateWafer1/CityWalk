#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OutfitTypes.h"
#include "OutfitComponent.generated.h"

class USkeletalMeshComponent;
class USkinnedMeshComponent;
class UStaticMeshComponent;
class UMeshComponent;
class UChaosClothComponent;
struct FStreamableHandle;

/**
 * Dresses the MetaHuman body on the owning pawn (or on its visual-override child actor).
 * Garments are either Chaos Cloth assets fitted to the body type or legacy skeletal meshes; both follow the
 * body through leader pose, so they inherit every frame of the blended locomotion exactly.
 * Skin under the worn garments is masked out in the body material so it can never poke through.
 */
UCLASS(ClassGroup = (CityWalk), meta = (BlueprintSpawnableComponent))
class CITYWALK_API UOutfitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOutfitComponent();

	/** Streams every catalogue item into memory so switching in the wardrobe is instant. */
	void PreloadCatalogue();

	/** Applies a selection (sanitised first so required slots can never be empty). */
	UFUNCTION(BlueprintCallable, Category = "Outfit")
	void ApplySelection(const FOutfitSelection& Selection);

	UFUNCTION(BlueprintPure, Category = "Outfit")
	const FOutfitSelection& GetSelection() const { return Current; }

	/** The MetaHuman body (searched on the owner and on any child actors such as the visual override). */
	USkeletalMeshComponent* FindBody() const;

	/** Drop cached components (call after the visual override actor changes). */
	void ResetCachedComponents();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/**
	 * In packaged builds the sample's slide drops the (hidden) mannequin's root bone ~62 cm below the floor (in the
	 * editor it stays at 0), and the MetaHuman copies that pose, so he sinks into the ground. While sliding, and until
	 * the root has recovered afterwards, lift the visual actor by exactly the root bone's vertical offset.
	 */
	void UpdateSlideRootCorrection();
	bool bCorrectingSlideRoot = false;
	USkeletalMeshComponent* GetSkeletalGarment(EOutfitSlot Slot);
	UChaosClothComponent* GetClothGarment(EOutfitSlot Slot);
	UStaticMeshComponent* GetHatComponent();
	void ApplyGarment(EOutfitSlot Slot, int32 Index);
	void ApplyHat(int32 Index);
	void ApplyMaterials(UMeshComponent* Mesh, const FOutfitOption& Option);
	void ApplyBodyMasks();
	void SetHairHidden(bool bHidden);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> SkeletalGarments;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UChaosClothComponent>> ClothGarments;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HatComponent;

	TSharedPtr<FStreamableHandle> PreloadHandle;

	FOutfitSelection Current;
};
