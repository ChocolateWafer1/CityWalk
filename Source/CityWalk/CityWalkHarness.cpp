#include "CityWalkHarness.h"

#include "CityWalkWorldSubsystem.h"
#include "OutfitComponent.h"
#include "WardrobeCameraRig.h"

#include "ContentStreaming.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogCityWalkHarness, Log, All);

bool UCityWalkHarness::IsRequested()
{
	FString Script;
	return FParse::Value(FCommandLine::Get(), TEXT("CWScript="), Script);
}

void UCityWalkHarness::Start(UCityWalkWorldSubsystem* InSubsystem)
{
	Subsystem = InSubsystem;
	FString ScriptPath;
	FParse::Value(FCommandLine::Get(), TEXT("CWScript="), ScriptPath);
	FParse::Value(FCommandLine::Get(), TEXT("CWShots="), ShotDir);
	if (ShotDir.IsEmpty()) { ShotDir = FPaths::ProjectSavedDir() / TEXT("CityWalkShots"); }
	IFileManager::Get().MakeDirectory(*ShotDir, true);

	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *ScriptPath))
	{
		UE_LOG(LogCityWalkHarness, Error, TEXT("Cannot read script %s"), *ScriptPath);
		return;
	}
	Text.ParseIntoArrayLines(Lines);
	StartTime = FPlatformTime::Seconds();
	IFileManager::Get().Delete(*(ShotDir / TEXT("dump.txt")));
	UE_LOG(LogCityWalkHarness, Display, TEXT("Harness started: %d lines, shots -> %s"), Lines.Num(), *ShotDir);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UCityWalkHarness::Tick));
}

void UCityWalkHarness::Stop()
{
	if (TickHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
		TickHandle.Reset();
	}
}

bool UCityWalkHarness::IsWorldReady() const
{
#if WITH_EDITOR
	if (GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs() > 0) { return false; }
	if (FAssetCompilingManager::Get().GetNumRemainingAssets() > 0) { return false; }
#endif
	return true;
}

bool UCityWalkHarness::Tick(float DeltaTime)
{
	if (!Subsystem.IsValid()) { return false; }

	// Periodic character dumps run alongside the script (trace <count> <interval>).
	if (TraceRemaining > 0)
	{
		TraceTimer -= DeltaTime;
		if (TraceTimer <= 0.f)
		{
			TraceTimer = TraceInterval;
			--TraceRemaining;
			WriteDump(TEXT("trace"));
		}
	}

	// Screenshot in flight: wait for the file to appear.
	if (!PendingShotFile.IsEmpty())
	{
		if (IFileManager::Get().FileExists(*PendingShotFile) || ++ShotFrames > 600)
		{
			UE_LOG(LogCityWalkHarness, Display, TEXT("Shot written: %s"), *PendingShotFile);
			PendingShotFile.Reset();
		}
		return true;
	}

	if (bWaitReady)
	{
		if (IsWorldReady()) { ++ReadyStableFrames; } else { ReadyStableFrames = 0; }
		if (ReadyStableFrames < 30) { return true; }
		bWaitReady = false;
		IStreamingManager::Get().StreamAllResources(10.0f);
		UE_LOG(LogCityWalkHarness, Display, TEXT("World ready (shaders and assets compiled)."));
	}

	if (WaitRemaining > 0.f)
	{
		WaitRemaining -= DeltaTime;
		return true;
	}

	while (Cursor < Lines.Num())
	{
		const FString Line = Lines[Cursor++].TrimStartAndEnd();
		if (Line.IsEmpty() || Line.StartsWith(TEXT("#"))) { continue; }
		Execute(Line);
		if (WaitRemaining > 0.f || bWaitReady || !PendingShotFile.IsEmpty()) { return true; }
	}
	return true;
}

UInputAction* UCityWalkHarness::LoadAction(const FString& Name)
{
	if (TObjectPtr<UInputAction>* Found = ActionCache.Find(Name)) { return *Found; }
	const FString Path = FString::Printf(TEXT("/Game/Input/%s.%s"), *Name, *Name);
	UInputAction* Action = LoadObject<UInputAction>(nullptr, *Path);
	ActionCache.Add(Name, Action);
	if (!Action) { UE_LOG(LogCityWalkHarness, Warning, TEXT("No input action %s"), *Path); }
	return Action;
}

void UCityWalkHarness::InjectAction(const FString& Name, bool bContinuous, bool bStop, const FInputActionValue* Value)
{
	UWorld* World = Subsystem->GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* EIS = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	UInputAction* Action = LoadAction(Name);
	if (!EIS || !Action) { return; }

	const FInputActionValue Val = Value ? *Value : FInputActionValue(true);
	if (bStop)
	{
		EIS->StopContinuousInputInjectionForAction(Action);
	}
	else if (bContinuous)
	{
		EIS->StartContinuousInputInjectionForAction(Action, Val, {}, {});
	}
	else
	{
		EIS->InjectInputForAction(Action, Val, {}, {});
	}
}

void UCityWalkHarness::WriteDump(const FString& Tag)
{
	TArray<FString> DumpLines;
	Subsystem->HarnessDumpCharacter(DumpLines);
	FString Out = FString::Printf(TEXT("--- %s t=%.3f\n"), *Tag, FPlatformTime::Seconds() - StartTime);
	for (const FString& L : DumpLines) { Out += L + TEXT("\n"); }
	FFileHelper::SaveStringToFile(Out, *(ShotDir / TEXT("dump.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), FILEWRITE_Append);
}

void UCityWalkHarness::Execute(const FString& Line)
{
	TArray<FString> Tok;
	Line.ParseIntoArrayWS(Tok);
	const FString Cmd = Tok[0].ToLower();
	UE_LOG(LogCityWalkHarness, Display, TEXT("> %s"), *Line);
	UCityWalkWorldSubsystem* Sub = Subsystem.Get();

	if (Cmd == TEXT("wait") && Tok.Num() > 1)        { WaitRemaining = FCString::Atof(*Tok[1]); }
	else if (Cmd == TEXT("waitready"))               { bWaitReady = true; ReadyStableFrames = 0; }
	else if (Cmd == TEXT("exec") && Tok.Num() > 1)
	{
		const FString Console = Line.Mid(5);
		if (APlayerController* PC = Sub->GetWorld()->GetFirstPlayerController()) { PC->ConsoleCommand(Console, true); }
	}
	else if (Cmd == TEXT("outfit") && Tok.Num() > 4)
	{
		FOutfitSelection Sel;
		Sel.Top = FCString::Atoi(*Tok[1]); Sel.Bottom = FCString::Atoi(*Tok[2]);
		Sel.Shoes = FCString::Atoi(*Tok[3]); Sel.Hat = FCString::Atoi(*Tok[4]);
		Sub->HarnessApplyOutfit(Sel);
		IStreamingManager::Get().StreamAllResources(3.0f);
	}
	else if (Cmd == TEXT("open"))  { Sub->OpenWardrobe(Tok.Num() > 1 && Tok[1] == TEXT("resume")); }
	else if (Cmd == TEXT("close")) { Sub->CloseWardrobe(); }
	else if (Cmd == TEXT("ui") && Tok.Num() > 1) { Sub->HarnessSetWardrobeUIVisible(Tok[1] == TEXT("on")); }
	else if (Cmd == TEXT("cam") && Tok.Num() > 2)
	{
		if (AWardrobeCameraRig* Rig = Sub->HarnessGetCameraRig())
		{
			Rig->SetFocus(FCString::Atoi(*Tok[1]));
			Rig->SetOrbitAbsolute(FCString::Atof(*Tok[2]));
			Rig->SnapToTarget();
		}
	}
	else if (Cmd == TEXT("shot") && Tok.Num() > 1)
	{
		const bool bShowUI = Tok.Num() > 2 && Tok[2] == TEXT("ui");
		PendingShotFile = FPaths::ConvertRelativePathToFull(ShotDir / (Tok[1] + TEXT(".png")));
		IFileManager::Get().Delete(*PendingShotFile);
		ShotFrames = 0;
		FScreenshotRequest::RequestScreenshot(PendingShotFile, bShowUI, /*bAddFilenameSuffix*/ false);
	}
	else if (Cmd == TEXT("move") && Tok.Num() > 2)
	{
		const FInputActionValue V(FVector2D(FCString::Atof(*Tok[1]), FCString::Atof(*Tok[2])));
		InjectAction(TEXT("IA_Move"), true, false, &V);
	}
	else if (Cmd == TEXT("stopmove")) { InjectAction(TEXT("IA_Move"), false, true, nullptr); }
	else if (Cmd == TEXT("look") && Tok.Num() > 2)
	{
		const FInputActionValue V(FVector2D(FCString::Atof(*Tok[1]), FCString::Atof(*Tok[2])));
		InjectAction(TEXT("IA_Look"), false, false, &V);
	}
	else if (Cmd == TEXT("press") && Tok.Num() > 1)   { InjectAction(Tok[1], false, false, nullptr); }
	else if (Cmd == TEXT("hold") && Tok.Num() > 1)    { InjectAction(Tok[1], true, false, nullptr); }
	else if (Cmd == TEXT("release") && Tok.Num() > 1) { InjectAction(Tok[1], false, true, nullptr); }
	else if (Cmd == TEXT("dump"))                     { WriteDump(Tok.Num() > 1 ? Tok[1] : TEXT("dump")); }
	else if (Cmd == TEXT("trace") && Tok.Num() > 2)
	{
		TraceRemaining = FCString::Atoi(*Tok[1]);
		TraceInterval = FMath::Max(0.f, FCString::Atof(*Tok[2]));
		TraceTimer = 0.f;
	}
	else if (Cmd == TEXT("quit"))
	{
		Stop();
		UKismetSystemLibrary::QuitGame(Sub->GetWorld(), nullptr, EQuitPreference::Quit, false);
	}
	else
	{
		UE_LOG(LogCityWalkHarness, Warning, TEXT("Unknown harness command: %s"), *Line);
	}
}

