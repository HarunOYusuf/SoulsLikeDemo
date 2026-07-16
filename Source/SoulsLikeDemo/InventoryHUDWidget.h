#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryHUDWidget.generated.h"

class UImage;
class UTextBlock;

/**
 * Elden Ring-style diamond inventory display.
 *
 * Create a Widget Blueprint child of this class, add the named widgets
 * (ShieldSlotIcon, SwordSlotIcon, PotionSlotIcon, PotionCountText,
 *  plus optional slot backgrounds), and the C++ handles visibility
 *  and potion count updates automatically.
 */
UCLASS()
class SOULSLIKEDEMO_API UInventoryHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// ── Bound widgets (names must match in the UMG Blueprint) ───────────
	// "Optional" means the widget won't crash if missing — handy while building.

	/** Shield icon — hidden in 2H mode */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* ShieldSlotIcon;

	/** Sword icon — always visible */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* SwordSlotIcon;

	/** Potion icon — always visible */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* PotionSlotIcon;

	/** Potion count number — updated every frame */
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* PotionCountText;

	// ── Slot backgrounds (optional — for styling control) ───────────────

	/** Background image for the shield slot — hidden in 2H along with the icon */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* ShieldSlotBG;

	/** Background for the empty top slot */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* TopSlotBG;

	/** Background for the sword slot */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* SwordSlotBG;

	/** Background for the potion slot */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* PotionSlotBG;

private:
	UPROPERTY()
	class ASoulsLikeDemoCharacter* PlayerRef = nullptr;

	bool bCachedTwoHanded = false;
	int32 CachedPotionCount = -1;
};