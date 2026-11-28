#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Containers/Ticker.h"
#include "CityWalkHarness.generated.h"

class UCityWalkWorldSubsystem;

/**
 * Offscreen test/photo harness. Enabled with  -CWScript=<file> -CWShots=<dir>  on the command line.
 * Runs a tiny line-based script (wait / outfit / cam / shot / move / press / hold / release / close / quit)
 * against the real game so outfits, poses and camera framings can be photographed without any visible window
 * (combine with -RenderOffscreen).
 */
UCLASS()
class CITYWALK_API UCityWalkHarness : public UObject
{
	GENERATED_BODY()

public:
	static bool IsRequested();
	void Start(UCityWalkWorldSubsystem* InSubsystem);
	void Stop();

private:
	bool Tick(float DeltaTime);
	bool IsWorldReady() const;
	void Execute(const FString& Line);
	class UInputAction* LoadAction(const FString& Name);
	void InjectAction(const FString& Name, bool bContinuous, bool bStop, const struct FInputActionValue* Value);
	/** Writes a character dump to <ShotDir>/dump.txt (works in Shipping, which has no log). */
	void WriteDump(const FString& Tag);

	int32 TraceRemaining = 0;
	float TraceInterval = 0.1f;
	float TraceTimer = 0.f;
	double StartTime = 0.0;

	TWeakObjectPtr<UCityWalkWorldSubsystem> Subsystem;
	TArray<FString> Lines;
	int32 Cursor = 0;
	float WaitRemaining = 0.f;
	bool bWaitReady = false;
	int32 ReadyStableFrames = 0;
	FString PendingShotFile;
	int32 ShotFrames = 0;
	FString ShotDir;
	FTSTicker::FDelegateHandle TickHandle;

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<class UInputAction>> ActionCache;
};
