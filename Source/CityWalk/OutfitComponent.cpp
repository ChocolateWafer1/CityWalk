#include "OutfitComponent.h"

#include "OutfitSettings.h"
#include "ChaosClothAsset/ClothAssetBase.h"
#include "ChaosClothAsset/ClothComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "AnimationRuntime.h"
#include "Engine/SkinnedAsset.h"
#include "MoverComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogCityWalkOutfit, Log, All);

namespace
{
	/** Collects the owner plus every actor spawned by its child actor components (e.g. the MetaHuman visual override). */
	void GatherVisualActors(AActor* Owner, TArray<AActor*>& Out)
	{
		if (!Owner) { return; }
		Out.Add(Owner);
		TInlineComponentArray<UChildActorComponent*> Children(Owner);
		for (UChildActorComponent* Child : Children)
		{
			if (AActor* ChildActor = Child->GetChildActor())
			{
				GatherVisualActors(ChildActor, Out);
			}
		}
	}

	FName SlotComponentName(EOutfitSlot Slot)
	{
		const UOutfitSettings* Settings = UOutfitSettings::Get();
		switch (Slot)
		{
		case EOutfitSlot::Top:    return Settings->TopComponentName;
		case EOutfitSlot::Bottom: return Settings->BottomComponentName;
		case EOutfitSlot::Shoes:  return Settings->ShoesComponentName;
		default:                  return NAME_None;
		}
	}
}

UOutfitComponent::UOutfitComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork; // after the mannequin's animation has been evaluated
	SkeletalGarments.SetNum(3);
	ClothGarments.SetNum(3);
}

void UOutfitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateSlideRootCorrection();
}

void UOutfitComponent::UpdateSlideRootCorrection()
{
	AActor* Owner = GetOwner();
	if (!Owner) { return; }
	const FName VisualName = UOutfitSettings::Get()->VisualOverrideComponentName;
	TInlineComponentArray<UChildActorComponent*> CACs(Owner);
	UChildActorComponent* Visual = nullptr;
	for (UChildActorComponent* CAC : CACs) { if (CAC->GetFName() == VisualName) { Visual = CAC; break; } }
	const USkeletalMeshComponent* Source = Visual ? Cast<USkeletalMeshComponent>(Visual->GetAttachParent()) : nullptr;
	if (!Visual || !Source) { return; }

	const UMoverComponent* Mover = Owner->FindComponentByClass<UMoverComponent>();
	const bool bSliding = Mover && Mover->GetMovementModeName().ToString().Contains(TEXT("Slid"));

	const TArray<FTransform>& CS = Source->GetComponentSpaceTransforms();
	const float RootZ = CS.Num() > 0 ? static_cast<float>(CS[0].GetLocation().Z) : 0.f;

	bCorrectingSlideRoot = bSliding || (bCorrectingSlideRoot && FMath::Abs(RootZ) > 0.5f);
	FVector Rel = Visual->GetRelativeLocation();
	const double TargetZ = bCorrectingSlideRoot ? -RootZ : 0.0;
	if (!FMath::IsNearlyEqual(Rel.Z, TargetZ, 0.01))
	{
		Rel.Z = TargetZ;
		Visual->SetRelativeLocation(Rel);
	}
}

void UOutfitComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PreloadHandle.IsValid())
	{
		PreloadHandle->ReleaseHandle();
		PreloadHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void UOutfitComponent::ResetCachedComponents()
{
	SkeletalGarments.Init(nullptr, 3);
	ClothGarments.Init(nullptr, 3);
	HatComponent = nullptr;
}

void UOutfitComponent::PreloadCatalogue()
{
	const UOutfitSettings* Settings = UOutfitSettings::Get();
	TArray<FSoftObjectPath> Paths;
	for (int32 SlotIdx = 0; SlotIdx < static_cast<int32>(EOutfitSlot::Count); ++SlotIdx)
	{
		for (const FOutfitOption& Option : Settings->GetOptions(static_cast<EOutfitSlot>(SlotIdx)))
		{
			if (!Option.SkeletalMesh.IsNull()) { Paths.Add(Option.SkeletalMesh.ToSoftObjectPath()); }
			if (!Option.ClothAsset.IsNull())   { Paths.Add(Option.ClothAsset.ToSoftObjectPath()); }
			if (!Option.StaticMesh.IsNull())   { Paths.Add(Option.StaticMesh.ToSoftObjectPath()); }
			if (!Option.BodyMask.IsNull())     { Paths.Add(Option.BodyMask.ToSoftObjectPath()); }
			for (const TSoftObjectPtr<UMaterialInterface>& Mat : Option.Materials)
			{
				if (!Mat.IsNull()) { Paths.Add(Mat.ToSoftObjectPath()); }
			}
		}
	}
	if (Paths.Num() > 0)
	{
		PreloadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate(), FStreamableManager::AsyncLoadHighPriority);
	}
}

USkeletalMeshComponent* UOutfitComponent::FindBody() const
{
	const FName BodyName = UOutfitSettings::Get()->BodyComponentName;
	TArray<AActor*> Actors;
	GatherVisualActors(GetOwner(), Actors);
	for (AActor* Actor : Actors)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Meshes(Actor);
		for (USkeletalMeshComponent* Mesh : Meshes)
		{
			if (Mesh->GetFName() == BodyName || Mesh->ComponentHasTag(BodyName))
			{
				return Mesh;
			}
		}
	}
	return nullptr;
}

USkeletalMeshComponent* UOutfitComponent::GetSkeletalGarment(EOutfitSlot Slot)
{
	const int32 Idx = static_cast<int32>(Slot);
	if (!SkeletalGarments.IsValidIndex(Idx)) { return nullptr; }
	if (SkeletalGarments[Idx]) { return SkeletalGarments[Idx]; }

	USkeletalMeshComponent* Body = FindBody();
	if (!Body) { return nullptr; }
	AActor* BodyOwner = Body->GetOwner();

	// Reuse the garment component the MetaHuman blueprint already has (Torso / Legs / Feet).
	const FName ExistingName = SlotComponentName(Slot);
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(BodyOwner);
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		if (Mesh != Body && !ExistingName.IsNone() && Mesh->GetFName() == ExistingName)
		{
			SkeletalGarments[Idx] = Mesh;
			return Mesh;
		}
	}

	const FName NewName = *FString::Printf(TEXT("OutfitSkel_%s"), *StaticEnum<EOutfitSlot>()->GetNameStringByIndex(Idx));
	USkeletalMeshComponent* Garment = NewObject<USkeletalMeshComponent>(BodyOwner, NewName);
	Garment->SetupAttachment(Body);
	Garment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Garment->bUseBoundsFromLeaderPoseComponent = true;
	Garment->RegisterComponent();
	BodyOwner->AddInstanceComponent(Garment);
	SkeletalGarments[Idx] = Garment;
	return Garment;
}

UChaosClothComponent* UOutfitComponent::GetClothGarment(EOutfitSlot Slot)
{
	const int32 Idx = static_cast<int32>(Slot);
	if (!ClothGarments.IsValidIndex(Idx)) { return nullptr; }
	if (ClothGarments[Idx]) { return ClothGarments[Idx]; }

	USkeletalMeshComponent* Body = FindBody();
	if (!Body) { return nullptr; }
	AActor* BodyOwner = Body->GetOwner();

	const FName NewName = *FString::Printf(TEXT("OutfitCloth_%s"), *StaticEnum<EOutfitSlot>()->GetNameStringByIndex(Idx));
	UChaosClothComponent* Cloth = NewObject<UChaosClothComponent>(BodyOwner, NewName);
	Cloth->SetupAttachment(Body);
	Cloth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cloth->bUseBoundsFromLeaderPoseComponent = true;
	Cloth->RegisterComponent();
	BodyOwner->AddInstanceComponent(Cloth);
	ClothGarments[Idx] = Cloth;
	return Cloth;
}

UStaticMeshComponent* UOutfitComponent::GetHatComponent()
{
	if (HatComponent) { return HatComponent; }

	USkeletalMeshComponent* Body = FindBody();
	if (!Body) { return nullptr; }
	AActor* BodyOwner = Body->GetOwner();

	HatComponent = NewObject<UStaticMeshComponent>(BodyOwner, TEXT("Outfit_Hat"));
	HatComponent->SetupAttachment(Body, TEXT("head"));
	HatComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HatComponent->RegisterComponent();
	BodyOwner->AddInstanceComponent(HatComponent);
	return HatComponent;
}

void UOutfitComponent::ApplyMaterials(UMeshComponent* Mesh, const FOutfitOption& Option)
{
	Mesh->EmptyOverrideMaterials();

	if (Option.Materials.Num() == 1)
	{
		// A single entry applies to every slot (Chaos cloth assets repeat one material per LOD section).
		if (UMaterialInterface* Mat = Option.Materials[0].LoadSynchronous())
		{
			for (int32 i = 0; i < Mesh->GetNumMaterials(); ++i) { Mesh->SetMaterial(i, Mat); }
		}
	}
	else
	{
		for (int32 i = 0; i < Option.Materials.Num(); ++i)
		{
			if (UMaterialInterface* Mat = Option.Materials[i].LoadSynchronous())
			{
				Mesh->SetMaterial(i, Mat);
			}
		}
	}

	if (Option.Colors.Num() > 0)
	{
		for (int32 i = 0; i < Mesh->GetNumMaterials(); ++i)
		{
			if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(i))
			{
				for (const FOutfitColorParam& Param : Option.Colors)
				{
					MID->SetVectorParameterValue(Param.Parameter, Param.Value);
				}
			}
		}
	}
}

void UOutfitComponent::ApplyGarment(EOutfitSlot Slot, int32 Index)
{
	const TArray<FOutfitOption>& Options = UOutfitSettings::Get()->GetOptions(Slot);
	USkeletalMeshComponent* Body = FindBody();
	if (!Body || !Options.IsValidIndex(Index)) { return; }
	const FOutfitOption& Option = Options[Index];

	USkeletalMeshComponent* SkelGarment = GetSkeletalGarment(Slot);
	const int32 Idx = static_cast<int32>(Slot);

	if (!Option.ClothAsset.IsNull())
	{
		UChaosClothAssetBase* Asset = Cast<UChaosClothAssetBase>(Option.ClothAsset.LoadSynchronous());
		UChaosClothComponent* Cloth = GetClothGarment(Slot);
		if (!Asset || !Cloth)
		{
			UE_LOG(LogCityWalkOutfit, Warning, TEXT("Missing cloth asset %s"), *Option.ClothAsset.ToString());
			return;
		}
		if (SkelGarment) { SkelGarment->SetVisibility(false); }

		Cloth->SetAsset(Asset);
		Cloth->SetLeaderPoseComponent(Body, /*bForceUpdate*/ true);
		Cloth->SetEnableSimulation(Option.bSimulateCloth);
		Cloth->ForceNextUpdateTeleportAndReset();
		ApplyMaterials(Cloth, Option);
		Cloth->SetVisibility(true);
		Cloth->PrestreamTextures(3.0f, /*bPrioritizeCharacterTextures*/ true);
		return;
	}

	if (ClothGarments.IsValidIndex(Idx) && ClothGarments[Idx])
	{
		ClothGarments[Idx]->SetVisibility(false);
	}

	USkeletalMesh* Mesh = Option.SkeletalMesh.LoadSynchronous();
	if (!SkelGarment || !Mesh)
	{
		UE_LOG(LogCityWalkOutfit, Warning, TEXT("Missing garment mesh %s"), *Option.SkeletalMesh.ToString());
		return;
	}
	SkelGarment->SetSkeletalMeshAsset(Mesh);
	SkelGarment->SetLeaderPoseComponent(Body, /*bForceUpdate*/ true);
	ApplyMaterials(SkelGarment, Option);
	SkelGarment->SetVisibility(true);
	SkelGarment->PrestreamTextures(3.0f, true);
}

void UOutfitComponent::ApplyHat(int32 Index)
{
	const TArray<FOutfitOption>& Options = UOutfitSettings::Get()->Hats;
	if (!Options.IsValidIndex(Index))
	{
		if (HatComponent)
		{
			HatComponent->SetStaticMesh(nullptr);
			HatComponent->SetVisibility(false);
		}
		SetHairHidden(false);
		return;
	}

	const FOutfitOption& Option = Options[Index];
	UStaticMeshComponent* Hat = GetHatComponent();
	USkeletalMeshComponent* Body = FindBody();
	if (!Hat || !Body) { return; }

	Hat->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Option.AttachBone);
	FTransform Relative = Option.AttachOffset;
	if (Option.bAttachOffsetInMeshSpace && Body->GetSkinnedAsset())
	{
		// Convert the fitted reference-pose placement into the head bone's space so the hat rides the head exactly.
		const FReferenceSkeleton& RefSkel = Body->GetSkinnedAsset()->GetRefSkeleton();
		const int32 BoneIndex = RefSkel.FindBoneIndex(Option.AttachBone);
		if (BoneIndex != INDEX_NONE)
		{
			const FTransform BoneRefCS = FAnimationRuntime::GetComponentSpaceTransformRefPose(RefSkel, BoneIndex);
			Relative = Option.AttachOffset.GetRelativeTransform(BoneRefCS);
		}
	}
	Hat->SetRelativeTransform(Relative);
	Hat->SetStaticMesh(Option.StaticMesh.LoadSynchronous());
	ApplyMaterials(Hat, Option);
	Hat->SetVisibility(true);
	Hat->PrestreamTextures(3.0f, true);
	SetHairHidden(Option.bHideHair);
}

void UOutfitComponent::ApplyBodyMasks()
{
	const UOutfitSettings* Settings = UOutfitSettings::Get();
	USkeletalMeshComponent* Body = FindBody();
	if (!Body || Settings->BodyMaskParameters.Num() < 3) { return; }

	const int32 Indices[3] = { Current.Top, Current.Bottom, Current.Shoes };
	for (int32 MatIdx = 0; MatIdx < Body->GetNumMaterials(); ++MatIdx)
	{
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Body->GetMaterial(MatIdx));
		if (!MID) { MID = Body->CreateAndSetMaterialInstanceDynamic(MatIdx); }
		if (!MID) { continue; }
		for (int32 SlotIdx = 0; SlotIdx < 3; ++SlotIdx)
		{
			const TArray<FOutfitOption>& Options = Settings->GetOptions(static_cast<EOutfitSlot>(SlotIdx));
			UTexture* Mask = Options.IsValidIndex(Indices[SlotIdx]) ? Options[Indices[SlotIdx]].BodyMask.LoadSynchronous() : nullptr;
			MID->SetTextureParameterValue(Settings->BodyMaskParameters[SlotIdx], Mask);
		}
	}
}

void UOutfitComponent::SetHairHidden(bool bHidden)
{
	const TArray<FName>& HairNames = UOutfitSettings::Get()->HairComponentNames;
	TArray<AActor*> Actors;
	GatherVisualActors(GetOwner(), Actors);
	for (AActor* Actor : Actors)
	{
		TInlineComponentArray<USceneComponent*> Components(Actor);
		for (USceneComponent* Comp : Components)
		{
			if (HairNames.Contains(Comp->GetFName()))
			{
				Comp->SetVisibility(!bHidden, /*bPropagateToChildren*/ true);
			}
		}
	}
}

void UOutfitComponent::ApplySelection(const FOutfitSelection& Selection)
{
	Current = UOutfitSettings::Get()->Sanitize(Selection);
	ApplyGarment(EOutfitSlot::Top, Current.Top);
	ApplyGarment(EOutfitSlot::Bottom, Current.Bottom);
	ApplyGarment(EOutfitSlot::Shoes, Current.Shoes);
	ApplyHat(Current.Hat);
	ApplyBodyMasks();
}



