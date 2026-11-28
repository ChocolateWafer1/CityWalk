#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "OutfitTypes.h"
#include "CityWalkSaveGame.generated.h"

UCLASS()
class CITYWALK_API UCityWalkSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* SlotName = TEXT("CityWalkProfile");

	UPROPERTY(SaveGame)
	FOutfitSelection Outfit;

	UPROPERTY(SaveGame)
	bool bHasOutfit = false;
};
