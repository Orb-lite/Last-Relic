#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ValdrisUITypes.h"
#include "ValdrisInventoryWidget.generated.h"

class UButton;
class UTextBlock;
class UWidgetSwitcher;
class UValdrisInventoryComponent;

UCLASS()
class VC_LASTRELIC_API UValdrisInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Valdris|InventoryUI")
	void BindInventoryComponent(UValdrisInventoryComponent* InInventory);

	UFUNCTION(BlueprintCallable, Category = "Valdris|InventoryUI")
	void SwitchToLoadoutTab();

	UFUNCTION(BlueprintCallable, Category = "Valdris|InventoryUI")
	void SwitchToTransmogTab();

	UFUNCTION(BlueprintCallable, Category = "Valdris|InventoryUI")
	void InspectCandidateItem(const FValdrisGearItemData& CandidateItem, float PreviewTargetArmor = 60.0f);

	UFUNCTION(BlueprintCallable, Category = "Valdris|InventoryUI")
	void RefreshAllPanels();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_TabLoadout = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_TabTransmog = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_CloseInventory = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_EquipCandidate = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_ApplyTransmog = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_ClearTransmog = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UWidgetSwitcher* SW_MainPanels = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_LogicalLoadoutList = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_TooltipDeltaComparison = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_TransmogSkinList = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_ThreeAxesProgression = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_ParityBracketNotice = nullptr;

private:
	UPROPERTY()
	TWeakObjectPtr<UValdrisInventoryComponent> BoundInventory;

	FValdrisGearItemData CachedCandidateItem;
	bool bHasCandidateItem = false;

	void EnsureFallbackWidgetTree();
	void ApplyButtonArtStyles();

	UFUNCTION()
	void HandleLoadoutTabClicked();

	UFUNCTION()
	void HandleTransmogTabClicked();

	UFUNCTION()
	void HandleCloseInventoryClicked();

	UFUNCTION()
	void HandleEquipCandidateClicked();

	UFUNCTION()
	void HandleApplyTransmogClicked();

	UFUNCTION()
	void HandleClearTransmogClicked();

	UFUNCTION()
	void HandleParityNotice(int32 NewMMIndex);
};
