#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPtr.h"
#include "OutfitTypes.generated.h"

class USkeletalMesh;
class UStaticMesh;
class UMaterialInterface;

/** The clothing slots the wardrobe exposes. Top/Bottom/Shoes always have a selection; Hat may be empty. */
UENUM(BlueprintType)
enum class EOutfitSlot : uint8
{
	Top,
	Bottom,
	Shoes,
	Hat,
	Count UMETA(Hidden)
};

/** A vector material parameter applied to every material of a garment (used for colour variants). */
USTRUCT(BlueprintType)
struct FOutfitColorParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName Parameter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FLinearColor Value = FLinearColor::White;
};

/** One selectable item in a slot. */
USTRUCT(BlueprintType)
struct FOutfitOption
{
	GENERATED_BODY()

	/** Name shown in the wardrobe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FString DisplayName;

	/** Skinned garment (tops, bottoms, shoes). It follows the body through leader pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	/** Chaos Cloth asset (MetaHuman outfit garments fitted to the body type). Takes priority over SkeletalMesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AllowedClasses = "/Script/ChaosClothAssetEngine.ChaosClothAssetBase"))
	TSoftObjectPtr<UObject> ClothAsset;

	/** Run the cloth simulation for this garment (otherwise it is purely skinned to the body). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	bool bSimulateCloth = false;

	/** Body-hiding mask (white = skin covered by this garment, hidden to prevent poke-through). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<class UTexture> BodyMask;

	/** Rigid accessory (hats). It is attached to AttachBone on the body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachBone = TEXT("head");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FTransform AttachOffset;

	/** AttachOffset is a placement in the body's reference-pose mesh space (from the offline head fit) rather than bone space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	bool bAttachOffsetInMeshSpace = false;

	/** Optional per-slot material overrides (index = material slot). Empty entries keep the mesh default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	TArray<TSoftObjectPtr<UMaterialInterface>> Materials;

	/** Optional colour variant parameters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	TArray<FOutfitColorParam> Colors;

	/** Hide the hair groom components while this item is worn (hats). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	bool bHideHair = false;
};

/** The player's current choice for each slot (indices into the settings arrays, Hat = INDEX_NONE for no hat). */
USTRUCT(BlueprintType)
struct FOutfitSelection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Outfit")
	int32 Top = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Outfit")
	int32 Bottom = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Outfit")
	int32 Shoes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Outfit")
	int32 Hat = INDEX_NONE;

	int32 Get(EOutfitSlot Slot) const
	{
		switch (Slot)
		{
		case EOutfitSlot::Top:    return Top;
		case EOutfitSlot::Bottom: return Bottom;
		case EOutfitSlot::Shoes:  return Shoes;
		case EOutfitSlot::Hat:    return Hat;
		default:                  return INDEX_NONE;
		}
	}

	void Set(EOutfitSlot Slot, int32 Value)
	{
		switch (Slot)
		{
		case EOutfitSlot::Top:    Top = Value; break;
		case EOutfitSlot::Bottom: Bottom = Value; break;
		case EOutfitSlot::Shoes:  Shoes = Value; break;
		case EOutfitSlot::Hat:    Hat = Value; break;
		default: break;
		}
	}
};

