#pragma once

#include "CoreMinimal.h"
#include "ItemTypes.generated.h"

UENUM(BlueprintType)
enum class EItemId : uint8
{
	None		UMETA(DisplayName = "None"),
	Wood		UMETA(DisplayName = "Wood"),
	Stone		UMETA(DisplayName = "Stone"),
	Fiber		UMETA(DisplayName = "Fiber"),
	Campfire	UMETA(DisplayName = "Campfire"),
	Foundation	UMETA(DisplayName = "Foundation"),
	Wall		UMETA(DisplayName = "Wall"),
	Door		UMETA(DisplayName = "Door"),
	StoneAxe	UMETA(DisplayName = "Stone Axe")
};

USTRUCT(BlueprintType)
struct FItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EItemId ItemId = EItemId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Count = 0;

	bool IsValid() const { return ItemId != EItemId::None && Count > 0; }
};

USTRUCT(BlueprintType)
struct FRecipeDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EItemId OutputItem = EItemId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 OutputCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FItemStack> Ingredients;
};
