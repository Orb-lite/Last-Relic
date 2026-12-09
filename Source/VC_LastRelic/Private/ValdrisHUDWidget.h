#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ValdrisUITypes.h"
#include "ValdrisHUDWidget.generated.h"

class ASceneCapture2D;
class UBorder;
class UButton;
class UCanvasPanel;
class UImage;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProgressBar;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UTextureRenderTarget2D;
class UValdrisInventoryComponent;
class UValdrisInventoryWidget;

/**
 * Minimapa tactico en tiempo real integrado con /Game/Map_Mat y /Game/MapTarget_Render.
 * Genera automaticamente captura ortografica cenital y textura de respaldo opaca si Map_Mat aun no esta cableado.
 */
UCLASS(Blueprintable)
class VC_LASTRELIC_API UValdrisMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UValdrisMinimapWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Valdris|Minimap")
	void InitializeMinimapAssets();

	UFUNCTION(BlueprintCallable, Category = "Valdris|Minimap")
	void ToggleFullMap();

	UFUNCTION(BlueprintCallable, Category = "Valdris|Minimap")
	void SetMinimapZoom(float NewOrthoWidth);

	UFUNCTION(BlueprintCallable, Category = "Valdris|Minimap")
	void SetMinimapRotationMode(bool bRotate);

	UFUNCTION(BlueprintPure, Category = "Valdris|Minimap")
	bool IsFullMapExpanded() const { return bFullMapExpanded; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Minimap")
	TSoftObjectPtr<UMaterialInterface> MinimapMaterialAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Minimap")
	TSoftObjectPtr<UTextureRenderTarget2D> MinimapRenderTargetAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Minimap", meta = (ClampMin = "800.0", ClampMax = "25000.0"))
	float MinimapOrthoWidth = 3600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Minimap", meta = (ClampMin = "500.0", ClampMax = "15000.0"))
	float MinimapCameraHeight = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Minimap", meta = (ClampMin = "0.016", ClampMax = "0.5"))
	float CaptureIntervalSeconds = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Minimap")
	bool bRotateWithPlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Minimap")
	bool bAllowAutoCaptureSpawn = true;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	UBorder* BRD_MinimapContainer = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	USizeBox* SB_MinimapViewport = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* IMG_Minimap = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UCanvasPanel* PNL_MinimapMarkers = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UBorder* BRD_PlayerMarker = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_MinimapHeader = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_MinimapCoords = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_MinimapExpand = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_MinimapZoomIn = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_MinimapZoomOut = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_MinimapRotateLock = nullptr;

private:
	UPROPERTY(Transient)
	UMaterialInstanceDynamic* MinimapDynamicMaterial = nullptr;

	UPROPERTY(Transient)
	UTextureRenderTarget2D* ResolvedRenderTarget = nullptr;

	UPROPERTY(Transient)
	UTextureRenderTarget2D* FallbackCaptureTarget = nullptr;

	UPROPERTY(Transient)
	UTexture2D* FallbackRadarTexture = nullptr;

	UPROPERTY(Transient)
	TWeakObjectPtr<ASceneCapture2D> ActiveCaptureActor;

	UPROPERTY(Transient)
	TArray<UBorder*> PooledEntityMarkers;

	bool bUsingCustomMapMaterial = false;
	bool bOwnedCaptureActor = false;
	bool bFullMapExpanded = false;
	bool bPrevKeyMDown = false;
	bool bPrevZoomInDown = false;
	bool bPrevZoomOutDown = false;
	float TimeUntilNextCapture = 0.0f;

	bool IsRunningOnDesktopPlatform() const;
	void EnsureFallbackWidgetTree();
	void EnsureCaptureActor();
	void UpdateCaptureTransform(APawn* PlayerPawn, bool bForceCapture);
	void UpdateFallbackTextureFromCapture();
	void UpdateEntityMarkers(APawn* PlayerPawn);
	void ApplyExpandedLayout();
	UBorder* AcquireMarkerWidget(int32 PoolIndex);

	UFUNCTION()
	void HandleMinimapExpandClicked();

	UFUNCTION()
	void HandleMinimapZoomInClicked();

	UFUNCTION()
	void HandleMinimapZoomOutClicked();

	UFUNCTION()
	void HandleMinimapRotateLockClicked();
};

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

	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD|Minimap")
	void ToggleMinimapFullView();

	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD|Inventory")
	void ToggleInventoryOverlay();

	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD|Touch")
	void SetTouchControlsVisible(bool bVisible);

	UFUNCTION(BlueprintCallable, Category = "Valdris|HUD|Touch")
	void ToggleTouchControls();

	UFUNCTION(BlueprintPure, Category = "Valdris|HUD|Minimap")
	UValdrisMinimapWidget* GetMinimapWidget() const { return MinimapWidget; }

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

	UPROPERTY(meta = (BindWidgetOptional))
	UValdrisMinimapWidget* MinimapWidget = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* IMG_Minimap = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_QuickSwapWeapon = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_InventoryToggle = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_VialSlot1 = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_VialSlot2 = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_VialSlot3 = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_VialSlot4 = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_EtherSeal1 = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_EtherSeal2 = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_EtherSeal3 = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_ToggleTouchControls = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UBorder* BRD_TouchActionCluster = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_TouchAttack = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_TouchScroll = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_TouchJump = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_TouchLoot = nullptr;

private:
	UPROPERTY()
	TWeakObjectPtr<UValdrisInventoryComponent> BoundInventory;

	UPROPERTY(Transient)
	UValdrisInventoryWidget* ActiveInventoryOverlay = nullptr;

	float CachedHP = 150.0f;
	float CachedMaxHP = 150.0f;
	float CachedEther = 100.0f;
	bool bPrevInventoryKeyDown = false;
	bool bPrevQuickSwapKeyDown = false;
	bool bPrevTouchToggleKeyDown = false;
	bool bInventoryOverlayOpen = false;
	bool bTouchControlsVisible = false;
	bool bManualTouchOverride = false;

	void EnsureFallbackWidgetTree();
	void EnsurePlayerInventoryBound(APawn* PlayerPawn);
	void SyncLiveCombatHUD(APawn* PlayerPawn, UWorld* World);
	FText FormatActName(EValdrisMatchAct Act) const;
	FText FormatPvPAlert(EValdrisPvPAlertTier Alert) const;
	void ApplyHUDButtonArtStyles();

	UFUNCTION()
	void HandleQuickSwapClicked();

	UFUNCTION()
	void HandleInventoryToggleClicked();

	UFUNCTION()
	void HandleVialSlot1Clicked();

	UFUNCTION()
	void HandleVialSlot2Clicked();

	UFUNCTION()
	void HandleVialSlot3Clicked();

	UFUNCTION()
	void HandleVialSlot4Clicked();

	UFUNCTION()
	void HandleToggleTouchControlsClicked();

	UFUNCTION()
	void HandleTouchAttackClicked();

	UFUNCTION()
	void HandleTouchScrollClicked();

	UFUNCTION()
	void HandleTouchJumpClicked();

	UFUNCTION()
	void HandleTouchLootClicked();
};
