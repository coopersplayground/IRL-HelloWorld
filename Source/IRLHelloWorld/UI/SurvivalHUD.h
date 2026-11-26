#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SurvivalHUD.generated.h"

// Minimal C++ HUD: crosshair, stats, aim-at prompt.
// No UMG assets needed — drawn directly on canvas.
UCLASS()
class IRLHELLOWORLD_API ASurvivalHUD : public AHUD
{
	GENERATED_BODY()

protected:
	virtual void DrawHUD() override;
};
