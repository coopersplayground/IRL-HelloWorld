#include "UI/SurvivalHUD.h"
#include "Characters/SurvivalCharacter.h"
#include "Components/InventoryComponent.h"
#include "World/Interactable.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"

void ASurvivalHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;

	// Crosshair
	DrawText(TEXT("+"), FLinearColor::White, CX - 5.f, CY - 10.f, nullptr, 1.5f);

	ASurvivalCharacter* Pawn = Cast<ASurvivalCharacter>(GetOwningPawn());
	if (!Pawn) return;

	// Stats line (top-left)
	FString Stats = FString::Printf(TEXT("HP %.0f | Wood %d | Stone %d | Fiber %d"),
		Pawn->Health,
		Pawn->Inventory ? Pawn->Inventory->CountItem(EItemId::Wood) : 0,
		Pawn->Inventory ? Pawn->Inventory->CountItem(EItemId::Stone) : 0,
		Pawn->Inventory ? Pawn->Inventory->CountItem(EItemId::Fiber) : 0);

	if (Pawn->SelectedBuildItem != EItemId::None)
	{
		Stats += FString::Printf(TEXT(" | Build: %s"), *UEnum::GetValueAsString(Pawn->SelectedBuildItem));
	}
	DrawText(Stats, FLinearColor(0.2f, 1.f, 0.2f), 20.f, 20.f, nullptr, 1.25f);

	if (Pawn->Health <= 0.f)
	{
		DrawText(TEXT("YOU DIED"), FLinearColor::Red, CX - 80.f, CY + 60.f, nullptr, 3.f);
		return;
	}

	// Aim-at prompt: client-side trace, show what E would do
	UCameraComponent* Cam = Pawn->FindComponentByClass<UCameraComponent>();
	if (!Cam) return;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Pawn);
	const FVector End = Cam->GetComponentLocation() + Cam->GetForwardVector() * 400.f;

	if (GetWorld()->LineTraceSingleByChannel(Hit, Cam->GetComponentLocation(), End, ECC_Visibility, Params))
	{
		if (AActor* Target = Hit.GetActor())
		{
			if (Target->Implements<UInteractable>())
			{
				const FText Prompt = IInteractable::Execute_GetInteractPrompt(Target);
				DrawText(FString::Printf(TEXT("[E] %s"), *Prompt.ToString()),
					FLinearColor::Yellow, CX - 60.f, CY + 40.f, nullptr, 1.5f);
			}
		}
	}
}
