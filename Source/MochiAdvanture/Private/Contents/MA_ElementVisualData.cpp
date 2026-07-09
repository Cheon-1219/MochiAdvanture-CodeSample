#include "Contents/MA_ElementVisualData.h"

#include "GameFramework/DamageType.h"

FLinearColor UMA_ElementVisualData::GetColorForSetToken(FGameplayTag SetTokenTag) const
{
	FLinearColor Color = DefaultColor;
	TryGetColorForSetToken(SetTokenTag, Color);
	return Color;
}

FLinearColor UMA_ElementVisualData::GetColorForDamageType(TSubclassOf<UDamageType> DamageTypeClass) const
{
	FLinearColor Color = DefaultColor;
	TryGetColorForDamageType(DamageTypeClass, Color);
	return Color;
}

bool UMA_ElementVisualData::TryGetColorForSetToken(const FGameplayTag& SetTokenTag, FLinearColor& OutColor) const
{
	if (!SetTokenTag.IsValid())
	{
		return false;
	}

	for (const FMA_ElementVisualDefinition& Element : Elements)
	{
		if (Element.SetTokenTag == SetTokenTag)
		{
			OutColor = Element.Color;
			return true;
		}
	}

	return false;
}

bool UMA_ElementVisualData::TryGetColorForDamageType(TSubclassOf<UDamageType> DamageTypeClass, FLinearColor& OutColor) const
{
	if (!DamageTypeClass)
	{
		return false;
	}

	for (const FMA_ElementVisualDefinition& Element : Elements)
	{
		if (Element.DamageTypeClass && DamageTypeClass->IsChildOf(Element.DamageTypeClass))
		{
			OutColor = Element.Color;
			return true;
		}
	}

	return false;
}
