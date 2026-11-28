#include "OutfitSettings.h"

const TArray<FOutfitOption>& UOutfitSettings::GetOptions(EOutfitSlot Slot) const
{
	switch (Slot)
	{
	case EOutfitSlot::Top:    return Tops;
	case EOutfitSlot::Bottom: return Bottoms;
	case EOutfitSlot::Shoes:  return Shoes;
	case EOutfitSlot::Hat:    return Hats;
	default:                  return Tops;
	}
}

FOutfitSelection UOutfitSettings::Sanitize(const FOutfitSelection& In) const
{
	FOutfitSelection Out = In;

	auto FixRequired = [](int32 Value, int32 Num) -> int32
	{
		if (Num <= 0) { return INDEX_NONE; }
		return (Value >= 0 && Value < Num) ? Value : 0;
	};

	Out.Top = FixRequired(In.Top, Tops.Num());
	Out.Bottom = FixRequired(In.Bottom, Bottoms.Num());
	Out.Shoes = FixRequired(In.Shoes, Shoes.Num());
	Out.Hat = (In.Hat >= 0 && In.Hat < Hats.Num()) ? In.Hat : INDEX_NONE;
	return Out;
}
