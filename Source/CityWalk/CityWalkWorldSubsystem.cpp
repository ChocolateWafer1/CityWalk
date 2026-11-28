#include "CityWalkWorldSubsystem.h"

#include "CityWalkHarness.h"
#include "CityWalkSaveGame.h"
#include "OutfitComponent.h"
#include "OutfitSettings.h"
#include "SWardrobeWidget.h"
#include "WardrobeCameraRig.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/ChildActorComponent.h"
#include "Components/InputComponent.h"
#include "Components/LODSyncComponent.h"
#include "MoverComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCityWalk, Log, All);

bool UCityWalkWorldSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE);
}

void UCityWalkWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const UOutfitSettings* Settings = UOutfitSettings::Get();
	if (Settings->EnabledMapNameFilters.Num() > 0)
	{
		const FString MapName = InWorld.GetMapName();
		const bool bEnabled = Settings->EnabledMapNameFilters.ContainsByPredicate([&MapName](const FString& Filter)
		{
			return MapName.Contains(Filter);
		});
		if (!bEnabled) { return; }
	}

	APlayerController* PC = InWorld.GetFirstPlayerController();
	if (!PC)
	{
		UE_LOG(LogCityWalk, Warning, TEXT("No local player controller at BeginPlay."));
		return;
	}

	PlayerController = PC;
	PC->GetOnNewPawnNotifier().AddUObject(this, &UCityWalkWorldSubsystem::HandleNewPawn);
	if (APawn* Pawn = PC->GetPawn())
	{
		HandleNewPawn(Pawn);
	}
}

void UCityWalkWorldSubsystem::HandleNewPawn(APawn* NewPawn)
{
	if (!NewPawn || NewPawn == PlayerPawn.Get()) { return; }

	// Give the character blueprint one frame to finish its own BeginPlay setup (mesh swaps, retarget wiring).
	TWeakObjectPtr<UCityWalkWorldSubsystem> WeakThis(this);
	TWeakObjectPtr<APawn> WeakPawn(NewPawn);
	GetWorld()->GetTimerManager().SetTimerForNextTick([WeakThis, WeakPawn]()
	{
		if (WeakThis.IsValid() && WeakPawn.IsValid() && WeakThis->PlayerController.IsValid())
		{
			WeakThis->SetupPlayer(WeakThis->PlayerController.Get(), WeakPawn.Get());
		}
	});
}

void UCityWalkWorldSubsystem::ApplyVisualOverride(APawn* Pawn)
{
	const UOutfitSettings* Settings = UOutfitSettings::Get();
	if (!Settings->VisualOverrideClass.IsValid()) { return; }

	UClass* VisualClass = Settings->VisualOverrideClass.TryLoadClass<AActor>();
	if (!VisualClass)
	{
		UE_LOG(LogCityWalk, Warning, TEXT("Visual override class %s failed to load"), *Settings->VisualOverrideClass.ToString());
		return;
	}

	TInlineComponentArray<UChildActorComponent*> ChildActors(Pawn);
	for (UChildActorComponent* CAC : ChildActors)
	{
		if (CAC->GetFName() == Settings->VisualOverrideComponentName)
		{
			if (CAC->GetChildActorClass() != VisualClass)
			{
				CAC->SetChildActorClass(VisualClass);
			}
			// The animation sample's mannequin keeps driving the animation; only the MetaHuman is rendered.
			TInlineComponentArray<USkeletalMeshComponent*> PawnMeshes(Pawn);
			for (USkeletalMeshComponent* Mannequin : PawnMeshes)
			{
				Mannequin->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				Mannequin->SetVisibility(false, /*bPropagateToChildren*/ false);
				Mannequin->SetCastShadow(false);
			}
			UE_LOG(LogCityWalk, Display, TEXT("Visual override set to %s"), *VisualClass->GetName());
			return;
		}
	}
	UE_LOG(LogCityWalk, Warning, TEXT("Pawn %s has no child actor component named %s"), *Pawn->GetName(), *Settings->VisualOverrideComponentName.ToString());
}

void UCityWalkWorldSubsystem::SetupPlayer(APlayerController* PC, APawn* Pawn)
{
	PlayerPawn = Pawn;
	ApplyVisualOverride(Pawn);

	// Let the newly spawned visual actor finish construction before dressing it.
	TWeakObjectPtr<UCityWalkWorldSubsystem> WeakThis(this);
	TWeakObjectPtr<APlayerController> WeakPC(PC);
	TWeakObjectPtr<APawn> WeakPawn(Pawn);
	GetWorld()->GetTimerManager().SetTimerForNextTick([WeakThis, WeakPC, WeakPawn]()
	{
		if (WeakThis.IsValid() && WeakPC.IsValid() && WeakPawn.IsValid())
		{
			WeakThis->FinishSetup(WeakPC.Get(), WeakPawn.Get());
		}
	});
}

void UCityWalkWorldSubsystem::FinishSetup(APlayerController* PC, APawn* Pawn)
{
	UOutfitComponent* OutfitComp = Pawn->FindComponentByClass<UOutfitComponent>();
	if (!OutfitComp)
	{
		OutfitComp = NewObject<UOutfitComponent>(Pawn, TEXT("CityWalkOutfit"));
		OutfitComp->RegisterComponent();
		Pawn->AddInstanceComponent(OutfitComp);
	}
	OutfitComp->ResetCachedComponents();
	Outfit = OutfitComp;

	if (UCityWalkHarness::IsRequested() && !Harness)
	{
		Harness = NewObject<UCityWalkHarness>(this);
		Harness->Start(this);
	}

	if (USkeletalMeshComponent* Body = OutfitComp->FindBody())
	{
		const UOutfitSettings* Settings = UOutfitSettings::Get();
		if (USkeletalMesh* FullBody = Settings->BodyMeshOverride.LoadSynchronous())
		{
			Body->SetSkeletalMeshAsset(FullBody);
			const TArray<TSoftObjectPtr<UMaterialInterface>>& Mats = Settings->BodyMaterialOverrides;
			for (int32 i = 0; i < Body->GetNumMaterials(); ++i)
			{
				const int32 Src = Mats.Num() == 1 ? 0 : i;
				if (Mats.IsValidIndex(Src))
				{
					if (UMaterialInterface* Mat = Mats[Src].LoadSynchronous()) { Body->SetMaterial(i, Mat); }
				}
			}
			UE_LOG(LogCityWalk, Display, TEXT("Body mesh replaced with %s"), *FullBody->GetName());
		}

		// The player is the only character on screen: keep him at full detail. The sample's LOD sync drops the whole
		// MetaHuman to lower LODs once the camera pulls back (sprint, slide), where the retarget from the hidden
		// mannequin stops running and the body freezes in its reference pose; grooms would also fall back to cards.
		AActor* VisualActor = Body->GetOwner();
		if (VisualActor && UOutfitSettings::Get()->bForcePlayerFullDetail)
		{
			if (ULODSyncComponent* LODSync = VisualActor->FindComponentByClass<ULODSyncComponent>())
			{
				LODSync->ForcedLOD = 0;
			}
			TInlineComponentArray<USkinnedMeshComponent*> Skinned(VisualActor);
			for (USkinnedMeshComponent* Mesh : Skinned) { Mesh->SetForcedLOD(1); } // 1 = LOD0
		}
	}

	if (!OutfitComp->FindBody())
	{
		UE_LOG(LogCityWalk, Warning, TEXT("Pawn %s has no MetaHuman body component; wardrobe disabled."), *Pawn->GetName());
		return;
	}

	OutfitComp->PreloadCatalogue();
	OutfitComp->ApplySelection(LoadOutfit());

	BindGameplayKeys(PC);

	if (UOutfitSettings::Get()->bShowWardrobeOnStart)
	{
		OpenWardrobe(/*bResumeMode*/ false);
	}
}

void UCityWalkWorldSubsystem::BindGameplayKeys(APlayerController* PC)
{
	if (bKeysBound || !PC || !PC->InputComponent) { return; }
	PC->InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &UCityWalkWorldSubsystem::OnMenuKey);
	PC->InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &UCityWalkWorldSubsystem::OnMenuKey);
	bKeysBound = true;
}

void UCityWalkWorldSubsystem::OnMenuKey()
{
	if (!IsWardrobeOpen())
	{
		OpenWardrobe(/*bResumeMode*/ true);
	}
}

void UCityWalkWorldSubsystem::OpenWardrobe(bool bResumeMode)
{
	APlayerController* PC = PlayerController.Get();
	APawn* Pawn = PlayerPawn.Get();
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (IsWardrobeOpen() || !PC || !Pawn || !Outfit.IsValid() || !Viewport) { return; }

	GetWorld()->GetTimerManager().ClearTimer(RestoreInputTimer);

	// Camera rig that frames the character.
	AWardrobeCameraRig* Rig = CameraRig.Get();
	if (!Rig)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Rig = GetWorld()->SpawnActor<AWardrobeCameraRig>(Pawn->GetActorLocation(), FRotator::ZeroRotator, Params);
		CameraRig = Rig;
	}
	Rig->SetSubject(Pawn);
	Rig->SetFocus(INDEX_NONE); // full body first
	Rig->SnapToTarget();

	if (bResumeMode)
	{
		PC->SetViewTargetWithBlend(Rig, 0.9f, VTBlend_EaseInOut, 2.f);
	}
	else
	{
		PC->SetViewTarget(Rig);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 1.2f, FLinearColor::Black, false, false);
		}
	}

	Pawn->DisableInput(PC);

	TWeakObjectPtr<UCityWalkWorldSubsystem> WeakThis(this);
	WardrobeWidget = SNew(SWardrobeWidget)
		.InitialSelection(Outfit->GetSelection())
		.bResumeMode(bResumeMode)
		.OnSelectionChanged_Lambda([WeakThis](const FOutfitSelection& Selection)
		{
			if (WeakThis.IsValid() && WeakThis->Outfit.IsValid()) { WeakThis->Outfit->ApplySelection(Selection); }
		})
		.OnFocusChanged_Lambda([WeakThis](int32 Row)
		{
			if (WeakThis.IsValid() && WeakThis->CameraRig.IsValid()) { WeakThis->CameraRig->SetFocus(Row); }
		})
		.OnOrbit_Lambda([WeakThis](float DeltaYaw)
		{
			if (WeakThis.IsValid() && WeakThis->CameraRig.IsValid()) { WeakThis->CameraRig->AddOrbit(DeltaYaw); }
		})
		.OnZoom_Lambda([WeakThis](float Wheel)
		{
			if (WeakThis.IsValid() && WeakThis->CameraRig.IsValid()) { WeakThis->CameraRig->AddZoom(Wheel); }
		})
		.OnConfirm_Lambda([WeakThis]()
		{
			if (WeakThis.IsValid()) { WeakThis->CloseWardrobe(); }
		})
		.OnQuit_Lambda([WeakThis]()
		{
			if (WeakThis.IsValid()) { WeakThis->QuitGame(); }
		});

	WardrobeHost = WardrobeWidget;
	Viewport->AddViewportWidgetContent(WardrobeHost.ToSharedRef(), 50);

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(WardrobeWidget);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Mode);
	PC->SetShowMouseCursor(true);
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocus(WardrobeWidget, EFocusCause::SetDirectly);
	}
}

void UCityWalkWorldSubsystem::CloseWardrobe()
{
	if (!IsWardrobeOpen()) { return; }

	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->RemoveViewportWidgetContent(WardrobeHost.ToSharedRef());
	}
	WardrobeWidget.Reset();
	WardrobeHost.Reset();

	SaveOutfit();

	APlayerController* PC = PlayerController.Get();
	APawn* Pawn = PlayerPawn.Get();
	if (PC)
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
		if (Pawn)
		{
			PC->SetViewTargetWithBlend(Pawn, 1.4f, VTBlend_EaseInOut, 2.f);
			Pawn->EnableInput(PC);
		}
	}

	// Remove the rig once the blend back to the gameplay camera has finished.
	TWeakObjectPtr<UCityWalkWorldSubsystem> WeakThis(this);
	GetWorld()->GetTimerManager().SetTimer(RestoreInputTimer, [WeakThis]()
	{
		if (WeakThis.IsValid() && WeakThis->CameraRig.IsValid() && !WeakThis->IsWardrobeOpen())
		{
			WeakThis->CameraRig->Destroy();
			WeakThis->CameraRig.Reset();
		}
	}, 1.6f, false);
}

void UCityWalkWorldSubsystem::SaveOutfit() const
{
	if (!Outfit.IsValid()) { return; }
	if (UCityWalkSaveGame* Save = Cast<UCityWalkSaveGame>(UGameplayStatics::CreateSaveGameObject(UCityWalkSaveGame::StaticClass())))
	{
		Save->Outfit = Outfit->GetSelection();
		Save->bHasOutfit = true;
		UGameplayStatics::SaveGameToSlot(Save, UCityWalkSaveGame::SlotName, 0);
	}
}

FOutfitSelection UCityWalkWorldSubsystem::LoadOutfit() const
{
	if (UGameplayStatics::DoesSaveGameExist(UCityWalkSaveGame::SlotName, 0))
	{
		if (const UCityWalkSaveGame* Save = Cast<UCityWalkSaveGame>(UGameplayStatics::LoadGameFromSlot(UCityWalkSaveGame::SlotName, 0)))
		{
			if (Save->bHasOutfit) { return Save->Outfit; }
		}
	}
	return UOutfitSettings::Get()->DefaultSelection;
}

void UCityWalkWorldSubsystem::QuitGame()
{
	SaveOutfit();
	UKismetSystemLibrary::QuitGame(GetWorld(), PlayerController.Get(), EQuitPreference::Quit, false);
}

void UCityWalkWorldSubsystem::HarnessApplyOutfit(const FOutfitSelection& Selection)
{
	if (Outfit.IsValid())
	{
		Outfit->ApplySelection(Selection);
		if (WardrobeWidget.IsValid()) { WardrobeWidget->SetSelection(Outfit->GetSelection()); }
	}
}

void UCityWalkWorldSubsystem::HarnessSetWardrobeUIVisible(bool bVisible)
{
	if (WardrobeWidget.IsValid())
	{
		WardrobeWidget->SetVisibility(bVisible ? EVisibility::Visible : EVisibility::Collapsed);
	}
}

AWardrobeCameraRig* UCityWalkWorldSubsystem::HarnessGetCameraRig() const
{
	return CameraRig.Get();
}

void UCityWalkWorldSubsystem::HarnessDumpCharacter(TArray<FString>& OutLines) const
{
	auto Emit = [&OutLines](const FString& Line)
	{
		UE_LOG(LogCityWalk, Display, TEXT("DUMP %s"), *Line);
		OutLines.Add(Line);
	};
	APawn* Pawn = PlayerPawn.Get();
	if (!Pawn) { Emit(TEXT("no pawn")); return; }
	if (const UMoverComponent* Mover = Pawn->FindComponentByClass<UMoverComponent>())
	{
		Emit(FString::Printf(TEXT("mover mode=%s"), *Mover->GetMovementModeName().ToString()));
	}
	TArray<AActor*> Actors{ Pawn };
	TInlineComponentArray<UChildActorComponent*> CACs(Pawn);
	for (UChildActorComponent* CAC : CACs)
	{
		Emit(FString::Printf(TEXT("child actor comp %s class=%s actor=%s attach=%s socket=%s rel=%s worldZ=%.1f"), *CAC->GetName(), *GetNameSafe(CAC->GetChildActorClass()), *GetNameSafe(CAC->GetChildActor()),
			*GetNameSafe(CAC->GetAttachParent()), *CAC->GetAttachSocketName().ToString(), *CAC->GetRelativeLocation().ToCompactString(), CAC->GetComponentLocation().Z));
		if (CAC->GetChildActor()) { Actors.Add(CAC->GetChildActor()); }
	}
	for (AActor* Actor : Actors)
	{
		TInlineComponentArray<UPrimitiveComponent*> Prims(Actor);
		for (UPrimitiveComponent* Prim : Prims)
		{
			FString Extra;
			if (const USkinnedMeshComponent* Skinned = Cast<USkinnedMeshComponent>(Prim))
			{
				Extra = FString::Printf(TEXT(" asset=%s lod=%d"), *GetNameSafe(Skinned->GetSkinnedAsset()), Skinned->GetPredictedLODLevel());
				if (const USkeletalMeshComponent* Skel = Cast<USkeletalMeshComponent>(Prim))
				{
					Extra += FString::Printf(TEXT(" anim=%s"), *GetNameSafe(Skel->GetAnimInstance()));
					for (const TCHAR* Bone : { TEXT("root"), TEXT("pelvis"), TEXT("foot_l"), TEXT("head") })
					{
						if (Skel->GetBoneIndex(Bone) != INDEX_NONE)
						{
							Extra += FString::Printf(TEXT(" %sZ=%.1f"), Bone, Skel->GetBoneLocation(Bone).Z);
						}
					}
				}
			}
			else if (!Prim->IsA<USkinnedMeshComponent>() && Prim->GetName().Contains(TEXT("Hat")))
			{
				Extra = TEXT(" (hat)");
			}
			Emit(FString::Printf(TEXT("%s.%s (%s) visible=%d attach=%s rel=%s worldZ=%.1f%s"), *Actor->GetName(), *Prim->GetName(), *Prim->GetClass()->GetName(),
				Prim->IsVisible() ? 1 : 0, *GetNameSafe(Prim->GetAttachParent()), *Prim->GetRelativeLocation().ToCompactString(), Prim->GetComponentLocation().Z, *Extra));
		}
	}
}
void UCityWalkWorldSubsystem::Deinitialize()
{
	if (Harness) { Harness->Stop(); }
	if (WardrobeHost.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(WardrobeHost.ToSharedRef());
	}
	WardrobeWidget.Reset();
	WardrobeHost.Reset();
	Super::Deinitialize();
}



