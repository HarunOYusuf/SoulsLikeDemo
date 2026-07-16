#include "InventoryHUDWidget.h"
#include "SoulsLikeDemoCharacter.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

void UInventoryHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Cache player reference
	PlayerRef = Cast<ASoulsLikeDemoCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));

	// Force an update on the first frame
	bCachedTwoHanded = false;
	CachedPotionCount = -1;
}

void UInventoryHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!PlayerRef) return;

	// ── Shield slot: hide the ICON in 2H, keep the slot BG visible ─────
	const bool bTwoHanded = PlayerRef->IsTwoHanded();
	if (bTwoHanded != bCachedTwoHanded)
	{
		bCachedTwoHanded = bTwoHanded;
		const ESlateVisibility ShieldVis = bTwoHanded ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible;

		if (ShieldSlotIcon) ShieldSlotIcon->SetVisibility(ShieldVis);
		// ShieldSlotBG stays visible — it's an empty slot, not gone
	}

	// ── Potion count: always show the icon, just update the number ──────
	const int32 Potions = PlayerRef->GetCurrentPotions();
	if (Potions != CachedPotionCount)
	{
		CachedPotionCount = Potions;
		if (PotionCountText)
		{
			PotionCountText->SetText(FText::AsNumber(Potions));
		}
	}
}