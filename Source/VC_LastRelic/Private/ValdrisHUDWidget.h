#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ValdrisUITypes.h"
#include "ValdrisHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UBorder;
class UValdrisInventoryComponent;

UCLASS()
class VC_LASTRELIC_API UValdrisHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD")
	void BindInventoryComponent(UValdrisInventoryComponent* InInventory);

	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD")
	void UpdateVitals(float CurrentHP, float CurrentEther);

	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD")
	void UpdateMatchStatus(const FValdrisMatchStatusData& Status);

	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD")
	void RefreshFromInventory();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	UProgressBar* PB_Health = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_HealthValue = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UProgressBar* PB_Ether = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_EtherValue = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_ActAndTime = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_SurvivorsCount = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_RespawnStatus = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_PvPAlert = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UBorder* BRD_BossBarContainer = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_BossName = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UProgressBar* PB_BossHealth = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_WeaponSlotPrimary = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_WeaponSlotSecondary = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_ShieldSlot = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_VialBeltSummary = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_EtherSealsSummary = nullptr;

private:
	UPROPERTY()
	TWeakObjectPtr<UValdrisInventoryComponent> BoundInventory;

	float CachedHP = 150.0f;
	float CachedEther = 100.0f;

	void EnsureFallbackWidgetTree();
	FText FormatActName(EValdrisMatchAct Act) const;
	FText FormatPvPAlert(EValdrisPvPAlertTier Alert) const;
};
