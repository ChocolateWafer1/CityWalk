#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "OutfitTypes.h"
#include "OutfitSettings.generated.h"

/**
 * Wardrobe catalogue and character wiring, stored in Config/DefaultGame.ini under
 * [/Script/CityWalk.OutfitSettings] so it can be edited as text.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "City Walk Wardrobe"))
class CITYWALK_API UOutfitSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UOutfitSettings* Get() { return GetDefault<UOutfitSettings>(); }

	const TArray<FOutfitOption>& GetOptions(EOutfitSlot Slot) const;

	/** Clamp/wrap a selection so every required slot holds a valid item. */
	FOutfitSelection Sanitize(const FOutfitSelection& In) const;

	UPROPERTY(Config, EditAnywhere, Category = "Catalogue")
	TArray<FOutfitOption> Tops;

	UPROPERTY(Config, EditAnywhere, Category = "Catalogue")
	TArray<FOutfitOption> Bottoms;

	UPROPERTY(Config, EditAnywhere, Category = "Catalogue")
	TArray<FOutfitOption> Shoes;

	UPROPERTY(Config, EditAnywhere, Category = "Catalogue")
	TArray<FOutfitOption> Hats;

	UPROPERTY(Config, EditAnywhere, Category = "Catalogue")
	FOutfitSelection DefaultSelection;

	/** Name of the MetaHuman body skeletal mesh component on the player pawn. */
	UPROPERTY(Config, EditAnywhere, Category = "Character")
	FName BodyComponentName = TEXT("Body");

	/** Existing garment components to reuse per slot (Top, Bottom, Shoes). Missing ones are created at runtime. */
	UPROPERTY(Config, EditAnywhere, Category = "Character")
	FName TopComponentName = TEXT("Torso");

	UPROPERTY(Config, EditAnywhere, Category = "Character")
	FName BottomComponentName = TEXT("Legs");

	UPROPERTY(Config, EditAnywhere, Category = "Character")
	FName ShoesComponentName = TEXT("Feet");

	/** Hair groom components hidden by hats that request it. */
	UPROPERTY(Config, EditAnywhere, Category = "Character")
	TArray<FName> HairComponentNames;

	/** Visual actor (e.g. the Kellan MetaHuman blueprint) placed into the pawn's visual-override child actor slot. */
	UPROPERTY(Config, EditAnywhere, Category = "Character", meta = (MetaClass = "/Script/Engine.Actor"))
	FSoftClassPath VisualOverrideClass;

	UPROPERTY(Config, EditAnywhere, Category = "Character")
	FName VisualOverrideComponentName = TEXT("VisualOverride");

	/** Full (uncut) body mesh to use instead of the visual actor's optimized body, so every garment can be worn. */
	UPROPERTY(Config, EditAnywhere, Category = "Character")
	TSoftObjectPtr<class USkeletalMesh> BodyMeshOverride;

	/** Skin material(s) for the body mesh override (one entry = all slots). */
	UPROPERTY(Config, EditAnywhere, Category = "Character")
	TArray<TSoftObjectPtr<class UMaterialInterface>> BodyMaterialOverrides;

	/** Body material texture parameters that receive the per-slot hiding masks (Top, Bottom, Shoes). */
	UPROPERTY(Config, EditAnywhere, Category = "Character")
	TArray<FName> BodyMaskParameters;

	/** Show the wardrobe as soon as the player spawns. */
	UPROPERTY(Config, EditAnywhere, Category = "Flow")
	bool bShowWardrobeOnStart = true;

	/** Pin the player character to LOD0 (body, face, clothes, grooms) instead of the sample's distance-based LOD sync. */
	UPROPERTY(Config, EditAnywhere, Category = "Character")
	bool bForcePlayerFullDetail = false;

	/** Only run the wardrobe flow in maps whose name contains one of these (empty = every game map). */
	UPROPERTY(Config, EditAnywhere, Category = "Flow")
	TArray<FString> EnabledMapNameFilters;
};

