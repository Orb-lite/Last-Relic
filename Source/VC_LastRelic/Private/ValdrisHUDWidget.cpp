#include "ValdrisHUDWidget.h"
#include "ValdrisInventoryComponent.h"
#include "ValdrisInventoryWidget.h"
#include "ValdrisUIArt.h"
#include "RelicChestRewards.h"

#include "Blueprint/WidgetTree.h"
#include "Camera/CameraTypes.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UnrealClient.h"

namespace ValdrisMinimapInternal
{
	static constexpr int32 FallbackResolution = 160;
}

// ============================================================================
// UValdrisMinimapWidget
// ============================================================================

UValdrisMinimapWidget::UValdrisMinimapWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MinimapMaterialAsset = FSoftObjectPath(TEXT("/Game/Map_Mat.Map_Mat"));
	MinimapRenderTargetAsset = FSoftObjectPath(TEXT("/Game/MapTarget_Render.MapTarget_Render"));
}

void UValdrisMinimapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureFallbackWidgetTree();
}

void UValdrisMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureFallbackWidgetTree();

	FValdrisUIArt::ApplyButtonTextureStyle(BTN_MinimapExpand, TEXT("T_Btn_MinimapExpand"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_MinimapZoomIn, TEXT("T_Btn_MinimapZoomIn"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_MinimapZoomOut, TEXT("T_Btn_MinimapZoomOut"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_MinimapRotateLock, TEXT("T_Btn_MinimapCompass"), false, 0.15f);

	if (BTN_MinimapExpand)
	{
		BTN_MinimapExpand->OnClicked.RemoveDynamic(this, &UValdrisMinimapWidget::HandleMinimapExpandClicked);
		BTN_MinimapExpand->OnClicked.AddDynamic(this, &UValdrisMinimapWidget::HandleMinimapExpandClicked);
	}
	if (BTN_MinimapZoomIn)
	{
		BTN_MinimapZoomIn->OnClicked.RemoveDynamic(this, &UValdrisMinimapWidget::HandleMinimapZoomInClicked);
		BTN_MinimapZoomIn->OnClicked.AddDynamic(this, &UValdrisMinimapWidget::HandleMinimapZoomInClicked);
	}
	if (BTN_MinimapZoomOut)
	{
		BTN_MinimapZoomOut->OnClicked.RemoveDynamic(this, &UValdrisMinimapWidget::HandleMinimapZoomOutClicked);
		BTN_MinimapZoomOut->OnClicked.AddDynamic(this, &UValdrisMinimapWidget::HandleMinimapZoomOutClicked);
	}
	if (BTN_MinimapRotateLock)
	{
		BTN_MinimapRotateLock->OnClicked.RemoveDynamic(this, &UValdrisMinimapWidget::HandleMinimapRotateLockClicked);
		BTN_MinimapRotateLock->OnClicked.AddDynamic(this, &UValdrisMinimapWidget::HandleMinimapRotateLockClicked);
	}

	InitializeMinimapAssets();
	EnsureCaptureActor();
	ApplyExpandedLayout();
}

void UValdrisMinimapWidget::NativeDestruct()
{
	if (bOwnedCaptureActor && ActiveCaptureActor.IsValid())
	{
		ActiveCaptureActor->Destroy();
	}
	ActiveCaptureActor.Reset();
	bOwnedCaptureActor = false;
	Super::NativeDestruct();
}

void UValdrisMinimapWidget::EnsureFallbackWidgetTree()
{
	if (!WidgetTree || WidgetTree->RootWidget != nullptr)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Minimap_RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	auto MakeText = [this](const TCHAR* Name, const FLinearColor& Color, int32 Size) -> UTextBlock*
	{
		UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Txt->SetColorAndOpacity(FSlateColor(Color));
		Txt->SetShadowOffset(FVector2D(1.5f, 1.5f));
		Txt->SetShadowColorAndOpacity(FValdrisStylePalette::EngravedShadow());
		FSlateFontInfo FontInfo = Txt->Font;
		FontInfo.Size = Size;
		Txt->SetFont(FontInfo);
		return Txt;
	};

	UVerticalBox* MapColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_MinimapColumn"));

	TXT_MinimapHeader = MakeText(TEXT("TXT_MinimapHeader"), FValdrisStylePalette::BrushedGoldText(), 10);
	TXT_MinimapHeader->SetText(FText::FromString(TEXT("VALDRIS RADAR  ·  N ^")));
	MapColumn->AddChild(TXT_MinimapHeader);

	SB_MinimapViewport = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SB_MinimapViewport"));
	SB_MinimapViewport->SetWidthOverride(200.0f);
	SB_MinimapViewport->SetHeightOverride(200.0f);

	UOverlay* MapOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("OV_MinimapLayers"));

	IMG_Minimap = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_Minimap"));
	IMG_Minimap->SetColorAndOpacity(FLinearColor::White);
	if (UOverlaySlot* MapImgSlot = MapOverlay->AddChildToOverlay(IMG_Minimap))
	{
		MapImgSlot->SetHorizontalAlignment(HAlign_Fill);
		MapImgSlot->SetVerticalAlignment(VAlign_Fill);
	}

	PNL_MinimapMarkers = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PNL_MinimapMarkers"));
	if (UOverlaySlot* MarkerCanvasSlot = MapOverlay->AddChildToOverlay(PNL_MinimapMarkers))
	{
		MarkerCanvasSlot->SetHorizontalAlignment(HAlign_Fill);
		MarkerCanvasSlot->SetVerticalAlignment(VAlign_Fill);
	}

	BRD_PlayerMarker = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_PlayerMarker"));
	BRD_PlayerMarker->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	BRD_PlayerMarker->SetPadding(FMargin(0.0f));
	BRD_PlayerMarker->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	UTextBlock* PlayerArrowText = MakeText(TEXT("TXT_PlayerMarkerArrow"), FValdrisStylePalette::BrushedGoldText(), 15);
	PlayerArrowText->SetText(FText::FromString(TEXT("^")));
	BRD_PlayerMarker->SetContent(PlayerArrowText);
	if (UCanvasPanelSlot* PlayerSlot = PNL_MinimapMarkers->AddChildToCanvas(BRD_PlayerMarker))
	{
		PlayerSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		PlayerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PlayerSlot->SetPosition(FVector2D(0.0f, 0.0f));
		PlayerSlot->SetAutoSize(true);
	}

	SB_MinimapViewport->SetContent(MapOverlay);
	MapColumn->AddChild(SB_MinimapViewport);

	UHorizontalBox* MinimapToolbar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_MinimapToolbar"));
	auto AddToolbarButton = [this, MinimapToolbar](UButton*& OutBtn, const TCHAR* BoxName, const TCHAR* BtnName, const TCHAR* Tooltip)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), BoxName);
		Box->SetWidthOverride(28.0f);
		Box->SetHeightOverride(28.0f);
		OutBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), BtnName);
		OutBtn->SetToolTipText(FText::FromString(Tooltip));
		Box->SetContent(OutBtn);
		if (UHorizontalBoxSlot* ToolbarSlot = MinimapToolbar->AddChildToHorizontalBox(Box))
		{
			ToolbarSlot->SetPadding(FMargin(0.0f, 4.0f, 4.0f, 2.0f));
		}
	};
	AddToolbarButton(BTN_MinimapExpand, TEXT("SB_MinimapExpand"), TEXT("BTN_MinimapExpand"), TEXT("Expand / Collapse Map [M]"));
	AddToolbarButton(BTN_MinimapZoomIn, TEXT("SB_MinimapZoomIn"), TEXT("BTN_MinimapZoomIn"), TEXT("Zoom In [+]"));
	AddToolbarButton(BTN_MinimapZoomOut, TEXT("SB_MinimapZoomOut"), TEXT("BTN_MinimapZoomOut"), TEXT("Zoom Out [-]"));
	AddToolbarButton(BTN_MinimapRotateLock, TEXT("SB_MinimapRotateLock"), TEXT("BTN_MinimapRotateLock"), TEXT("Toggle North / Player Rotation"));
	MapColumn->AddChild(MinimapToolbar);

	TXT_MinimapCoords = MakeText(TEXT("TXT_MinimapCoords"), FValdrisStylePalette::ParchmentBone(), 9);
	TXT_MinimapCoords->SetText(FText::FromString(TEXT("0, 0  |  [M] Mapa  [+/-] Zoom")));
	MapColumn->AddChild(TXT_MinimapCoords);

	UBorder* InnerStone = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_MinimapInner"));
	InnerStone->SetBrushColor(FValdrisStylePalette::CharredStoneBg());
	InnerStone->SetPadding(FMargin(6.0f));
	InnerStone->SetContent(MapColumn);

	BRD_MinimapContainer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_MinimapContainer"));
	BRD_MinimapContainer->SetBrushColor(FValdrisStylePalette::AntiqueBronzeTrim());
	BRD_MinimapContainer->SetPadding(FMargin(1.5f));
	BRD_MinimapContainer->SetContent(InnerStone);

	if (UCanvasPanelSlot* ContainerSlot = RootCanvas->AddChildToCanvas(BRD_MinimapContainer))
	{
		ContainerSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		ContainerSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		ContainerSlot->SetPosition(FVector2D(-24.0f, 20.0f));
		ContainerSlot->SetAutoSize(true);
	}
}

void UValdrisMinimapWidget::InitializeMinimapAssets()
{
	if (!IMG_Minimap)
	{
		return;
	}

	bUsingCustomMapMaterial = false;

	if (!MinimapRenderTargetAsset.IsNull())
	{
		ResolvedRenderTarget = MinimapRenderTargetAsset.LoadSynchronous();
	}
	if (!ResolvedRenderTarget)
	{
		ResolvedRenderTarget = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/MapTarget_Render.MapTarget_Render"));
	}

	UMaterialInterface* LoadedMat = nullptr;
	if (!MinimapMaterialAsset.IsNull())
	{
		LoadedMat = MinimapMaterialAsset.LoadSynchronous();
	}
	if (!LoadedMat)
	{
		LoadedMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Map_Mat.Map_Mat"));
	}

	if (LoadedMat)
	{
		UMaterial* BaseMat = LoadedMat->GetMaterial();
		if (BaseMat && BaseMat->MaterialDomain == MD_UI)
		{
			TArray<FMaterialParameterInfo> TexParams;
			TArray<FGuid> TexParamIds;
			LoadedMat->GetAllTextureParameterInfo(TexParams, TexParamIds);

			TArray<UTexture*> UsedTextures;
			LoadedMat->GetUsedTextures(UsedTextures, EMaterialQualityLevel::Num, true, ERHIFeatureLevel::Num, true);
			const bool bReferencesRenderTarget = ResolvedRenderTarget && UsedTextures.Contains(ResolvedRenderTarget);

			// Solo usar Map_Mat si realmente tiene textura/parametro cableado (evita pantalla gris si Map_Mat esta vacio)
			if (TexParams.Num() > 0 || bReferencesRenderTarget)
			{
				bUsingCustomMapMaterial = true;
				MinimapDynamicMaterial = UMaterialInstanceDynamic::Create(LoadedMat, this);
				if (MinimapDynamicMaterial)
				{
					if (ResolvedRenderTarget)
					{
						for (const FMaterialParameterInfo& ParamInfo : TexParams)
						{
							UTexture* ExistingTex = nullptr;
							MinimapDynamicMaterial->GetTextureParameterValue(ParamInfo, ExistingTex);
							const FString ParamLower = ParamInfo.Name.ToString().ToLower();
							if (!ExistingTex ||
								ParamLower.Contains(TEXT("map")) ||
								ParamLower.Contains(TEXT("target")) ||
								ParamLower.Contains(TEXT("render")) ||
								ParamLower.Contains(TEXT("texture")))
							{
								MinimapDynamicMaterial->SetTextureParameterValue(ParamInfo.Name, ResolvedRenderTarget);
							}
						}
					}
					IMG_Minimap->SetBrushFromMaterial(MinimapDynamicMaterial);
					return;
				}

				IMG_Minimap->SetBrushFromMaterial(LoadedMat);
				return;
			}
		}
	}

	// Fallback opaco directo: captura LDR sRGB + copia con Alpha=255 a UTexture2D transitoria
	if (!FallbackCaptureTarget)
	{
		FallbackCaptureTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("ValdrisMinimapFallbackRT"));
		if (FallbackCaptureTarget)
		{
			FallbackCaptureTarget->ClearColor = FLinearColor(0.03f, 0.035f, 0.045f, 1.0f);
			FallbackCaptureTarget->bAutoGenerateMips = false;
			FallbackCaptureTarget->InitCustomFormat(
				ValdrisMinimapInternal::FallbackResolution,
				ValdrisMinimapInternal::FallbackResolution,
				PF_B8G8R8A8,
				false
			);
			FallbackCaptureTarget->UpdateResourceImmediate(true);
		}
	}

	if (!FallbackRadarTexture)
	{
		FallbackRadarTexture = UTexture2D::CreateTransient(
			ValdrisMinimapInternal::FallbackResolution,
			ValdrisMinimapInternal::FallbackResolution,
			PF_B8G8R8A8
		);
		if (FallbackRadarTexture)
		{
			FallbackRadarTexture->SRGB = true;
			FallbackRadarTexture->Filter = TF_Bilinear;
			FallbackRadarTexture->UpdateResource();
		}
	}

	if (FallbackRadarTexture)
	{
		IMG_Minimap->SetBrushFromTexture(FallbackRadarTexture, false);
	}
	else if (ResolvedRenderTarget)
	{
		IMG_Minimap->SetBrushResourceObject(ResolvedRenderTarget);
	}
}

void UValdrisMinimapWidget::EnsureCaptureActor()
{
	UWorld* World = GetWorld();
	UTextureRenderTarget2D* TargetRT = bUsingCustomMapMaterial ? ResolvedRenderTarget : FallbackCaptureTarget;
	if (!World || !TargetRT)
	{
		return;
	}

	if (ActiveCaptureActor.IsValid())
	{
		if (USceneCaptureComponent2D* ExistingComp = ActiveCaptureActor->GetCaptureComponent2D())
		{
			if (ExistingComp->TextureTarget != TargetRT)
			{
				ExistingComp->TextureTarget = TargetRT;
			}
		}
		return;
	}

	// Reutilizar SceneCapture2D existente si coincide el target
	for (TActorIterator<ASceneCapture2D> It(World); It; ++It)
	{
		ASceneCapture2D* ExistingCapture = *It;
		if (IsValid(ExistingCapture) && ExistingCapture->GetCaptureComponent2D())
		{
			if (ResolvedRenderTarget && ExistingCapture->GetCaptureComponent2D()->TextureTarget == ResolvedRenderTarget)
			{
				ActiveCaptureActor = ExistingCapture;
				bOwnedCaptureActor = false;
				USceneCaptureComponent2D* ExistingCapComp = ExistingCapture->GetCaptureComponent2D();
				if (!bUsingCustomMapMaterial && FallbackCaptureTarget)
				{
					ExistingCapComp->TextureTarget = FallbackCaptureTarget;
				}
				if (!ExistingCapture->ActorHasTag(FName(TEXT("StaticMap"))))
				{
					ExistingCapComp->ProjectionType = ECameraProjectionMode::Orthographic;
					ExistingCapComp->OrthoWidth = MinimapOrthoWidth;
					ExistingCapComp->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
					ExistingCapComp->bCaptureEveryFrame = bUsingCustomMapMaterial;
					ExistingCapComp->bCaptureOnMovement = false;
					ExistingCapComp->bAlwaysPersistRenderingState = true;
					ExistingCapComp->ShowFlags.SetFog(false);
					ExistingCapComp->ShowFlags.SetAtmosphere(false);
					ExistingCapComp->ShowFlags.SetVolumetricFog(false);
					ExistingCapComp->ShowFlags.SetEyeAdaptation(false);
					ExistingCapComp->ShowFlags.SetBloom(false);
					ExistingCapComp->ShowFlags.SetMotionBlur(false);
					ExistingCapComp->PostProcessSettings.bOverride_AutoExposureBias = true;
					ExistingCapComp->PostProcessSettings.AutoExposureBias = 2.6f;
				}
				return;
			}
		}
	}

	if (!bAllowAutoCaptureSpawn)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags |= RF_Transient;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASceneCapture2D* SpawnedCapture = World->SpawnActor<ASceneCapture2D>(
		ASceneCapture2D::StaticClass(),
		FVector(0.0f, 0.0f, MinimapCameraHeight),
		FRotator(-90.0f, 0.0f, 0.0f),
		SpawnParams
	);
	if (SpawnedCapture)
	{
		if (USceneCaptureComponent2D* CapComp = SpawnedCapture->GetCaptureComponent2D())
		{
			CapComp->TextureTarget = TargetRT;
			CapComp->ProjectionType = ECameraProjectionMode::Orthographic;
			CapComp->OrthoWidth = MinimapOrthoWidth;
			CapComp->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
			CapComp->bCaptureEveryFrame = bUsingCustomMapMaterial;
			CapComp->bCaptureOnMovement = false;
			CapComp->bAlwaysPersistRenderingState = true;
			CapComp->ShowFlags.SetFog(false);
			CapComp->ShowFlags.SetAtmosphere(false);
			CapComp->ShowFlags.SetVolumetricFog(false);
			CapComp->ShowFlags.SetEyeAdaptation(false);
			CapComp->ShowFlags.SetBloom(false);
			CapComp->ShowFlags.SetMotionBlur(false);
			CapComp->PostProcessSettings.bOverride_AutoExposureBias = true;
			CapComp->PostProcessSettings.AutoExposureBias = 2.6f;
		}
		ActiveCaptureActor = SpawnedCapture;
		bOwnedCaptureActor = true;
	}
}

void UValdrisMinimapWidget::UpdateCaptureTransform(APawn* PlayerPawn, bool bForceCapture)
{
	if (!ActiveCaptureActor.IsValid() || !IsValid(PlayerPawn))
	{
		return;
	}

	ASceneCapture2D* CapActor = ActiveCaptureActor.Get();
	USceneCaptureComponent2D* CapComp = CapActor->GetCaptureComponent2D();
	UWorld* World = GetWorld();
	if (!CapComp || !World)
	{
		return;
	}

	const bool bStaticLevelMap = CapActor->ActorHasTag(FName(TEXT("StaticMap")));
	const float EffectiveOrtho = bFullMapExpanded ? FMath::Clamp(MinimapOrthoWidth * 1.85f, 1800.0f, 25000.0f) : MinimapOrthoWidth;

	if (!bStaticLevelMap)
	{
		const FVector PlayerLoc = PlayerPawn->GetActorLocation();
		const float TargetYaw = bRotateWithPlayer ? PlayerPawn->GetActorRotation().Yaw : 0.0f;

		// Evitar que un techo, arco o domo tape la vista ortografica cenital
		float SafeHeight = MinimapCameraHeight;
		FHitResult CeilingHit;
		FCollisionQueryParams TraceParams;
		TraceParams.AddIgnoredActor(PlayerPawn);
		TraceParams.AddIgnoredActor(CapActor);
		if (World->LineTraceSingleByChannel(
			CeilingHit,
			PlayerLoc + FVector(0.0f, 0.0f, 120.0f),
			PlayerLoc + FVector(0.0f, 0.0f, MinimapCameraHeight),
			ECC_WorldStatic,
			TraceParams))
		{
			SafeHeight = FMath::Clamp(120.0f + CeilingHit.Distance - 60.0f, 240.0f, MinimapCameraHeight);
		}

		CapActor->SetActorLocationAndRotation(
			FVector(PlayerLoc.X, PlayerLoc.Y, PlayerLoc.Z + SafeHeight),
			FRotator(-90.0f, TargetYaw, 0.0f)
		);
		CapComp->ProjectionType = ECameraProjectionMode::Orthographic;
		CapComp->OrthoWidth = EffectiveOrtho;
	}

	if (bForceCapture)
	{
		if (!CapComp->bCaptureEveryFrame)
		{
			CapComp->CaptureScene();
		}
		if (!bUsingCustomMapMaterial)
		{
			UpdateFallbackTextureFromCapture();
		}
	}
}

void UValdrisMinimapWidget::UpdateFallbackTextureFromCapture()
{
	if (!FallbackCaptureTarget || !FallbackRadarTexture || !FallbackRadarTexture->PlatformData || FallbackRadarTexture->PlatformData->Mips.Num() == 0)
	{
		return;
	}

	FTextureRenderTargetResource* RTResource = FallbackCaptureTarget->GameThread_GetRenderTargetResource();
	if (!RTResource)
	{
		return;
	}

	TArray<FColor> Pixels;
	if (!RTResource->ReadPixels(Pixels))
	{
		return;
	}

	const int32 ExpectedCount = ValdrisMinimapInternal::FallbackResolution * ValdrisMinimapInternal::FallbackResolution;
	if (Pixels.Num() != ExpectedCount)
	{
		return;
	}

	for (FColor& Pixel : Pixels)
	{
		Pixel.A = 255;
	}

	FTexture2DMipMap& Mip = FallbackRadarTexture->PlatformData->Mips[0];
	if (void* DestData = Mip.BulkData.Lock(LOCK_READ_WRITE))
	{
		FMemory::Memcpy(DestData, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
		Mip.BulkData.Unlock();
		FallbackRadarTexture->UpdateResource();
	}

}

UBorder* UValdrisMinimapWidget::AcquireMarkerWidget(int32 PoolIndex)
{
	if (!PNL_MinimapMarkers || !WidgetTree)
	{
		return nullptr;
	}

	while (PooledEntityMarkers.Num() <= PoolIndex)
	{
		const FName MarkerName(*FString::Printf(TEXT("BRD_MapBlip_%d"), PooledEntityMarkers.Num()));
		UBorder* Blip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), MarkerName);
		Blip->SetPadding(FMargin(0.0f));
		Blip->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Blip->SetVisibility(ESlateVisibility::Collapsed);

		if (UCanvasPanelSlot* BlipSlot = PNL_MinimapMarkers->AddChildToCanvas(Blip))
		{
			BlipSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			BlipSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			BlipSlot->SetPosition(FVector2D::ZeroVector);
			BlipSlot->SetSize(FVector2D(7.0f, 7.0f));
		}

		PooledEntityMarkers.Add(Blip);
	}

	return PooledEntityMarkers[PoolIndex];
}

void UValdrisMinimapWidget::UpdateEntityMarkers(APawn* PlayerPawn)
{
	if (!PNL_MinimapMarkers || !IsValid(PlayerPawn))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FVector CamCenter = PlayerPawn->GetActorLocation();
	FVector CamUp2D(1.0f, 0.0f, 0.0f);
	FVector CamRight2D(0.0f, 1.0f, 0.0f);
	float OrthoSpan = bFullMapExpanded ? FMath::Clamp(MinimapOrthoWidth * 1.85f, 1800.0f, 25000.0f) : MinimapOrthoWidth;

	if (ActiveCaptureActor.IsValid())
	{
		ASceneCapture2D* CapActor = ActiveCaptureActor.Get();
		CamCenter = CapActor->GetActorLocation();
		CamUp2D = CapActor->GetActorUpVector().GetSafeNormal2D();
		CamRight2D = CapActor->GetActorRightVector().GetSafeNormal2D();
		if (CamUp2D.IsNearlyZero())
		{
			CamUp2D = FVector(1.0f, 0.0f, 0.0f);
		}
		if (CamRight2D.IsNearlyZero())
		{
			CamRight2D = FVector(0.0f, 1.0f, 0.0f);
		}
		if (const USceneCaptureComponent2D* CapComp = CapActor->GetCaptureComponent2D())
		{
			if (CapComp->OrthoWidth > 100.0f)
			{
				OrthoSpan = CapComp->OrthoWidth;
			}
		}
	}

	if (BRD_PlayerMarker)
	{
		const FVector PlayerDelta = PlayerPawn->GetActorLocation() - CamCenter;
		const float PlayerU = 0.5f + (FVector::DotProduct(PlayerDelta, CamRight2D) / FMath::Max(1.0f, OrthoSpan));
		const float PlayerV = 0.5f - (FVector::DotProduct(PlayerDelta, CamUp2D) / FMath::Max(1.0f, OrthoSpan));
		if (UCanvasPanelSlot* PlayerSlot = Cast<UCanvasPanelSlot>(BRD_PlayerMarker->Slot))
		{
			PlayerSlot->SetAnchors(FAnchors(FMath::Clamp(PlayerU, 0.05f, 0.95f), FMath::Clamp(PlayerV, 0.05f, 0.95f)));
		}
		BRD_PlayerMarker->SetRenderTransformAngle(bRotateWithPlayer ? 0.0f : PlayerPawn->GetActorRotation().Yaw);
	}

	int32 UsedMarkers = 0;
	const int32 MaxMarkers = 24;

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (UsedMarkers >= MaxMarkers)
		{
			break;
		}

		AActor* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == PlayerPawn)
		{
			continue;
		}

		const bool bIsEnemy = FRelicRewardHelpers::IsEnemyCombatActor(Candidate);
		const bool bIsChest = Candidate->IsA<ARelicRewardChest>() || Candidate->GetClass()->GetName().ToLower().Contains(TEXT("chest"));
		if (!bIsEnemy && !bIsChest)
		{
			continue;
		}

		if (bIsEnemy && FRelicRewardHelpers::GetTargetCurrentHealth(Candidate) <= 0.0f)
		{
			continue;
		}

		if (const ARelicRewardChest* Chest = Cast<ARelicRewardChest>(Candidate))
		{
			if (Chest->RewardComponent && Chest->RewardComponent->bCollected)
			{
				continue;
			}
		}

		const FVector Delta = Candidate->GetActorLocation() - CamCenter;
		const float U = 0.5f + (FVector::DotProduct(Delta, CamRight2D) / FMath::Max(1.0f, OrthoSpan));
		const float V = 0.5f - (FVector::DotProduct(Delta, CamUp2D) / FMath::Max(1.0f, OrthoSpan));

		if (FMath::Abs(U - 0.5f) > 0.45f || FMath::Abs(V - 0.5f) > 0.45f)
		{
			continue;
		}

		if (UBorder* Blip = AcquireMarkerWidget(UsedMarkers))
		{
			++UsedMarkers;
			const bool bIsBoss = Candidate->GetClass()->GetName().ToLower().Contains(TEXT("gideon")) || Candidate->ActorHasTag(FName(TEXT("Boss")));
			const FLinearColor BlipColor = bIsChest
				? FValdrisStylePalette::BrushedGoldText()
				: (bIsBoss ? FValdrisStylePalette::MoltenEmberAccent() : FValdrisStylePalette::CrimsonBloodFill());

			Blip->SetBrushColor(BlipColor);
			Blip->SetRenderTransformAngle(bIsEnemy ? 45.0f : 0.0f);
			Blip->SetVisibility(ESlateVisibility::HitTestInvisible);

			if (UCanvasPanelSlot* BlipSlot = Cast<UCanvasPanelSlot>(Blip->Slot))
			{
				BlipSlot->SetAnchors(FAnchors(U, V));
				const float MarkerSize = bIsBoss ? 9.0f : (bIsEnemy ? 7.0f : 6.0f);
				BlipSlot->SetSize(FVector2D(MarkerSize, MarkerSize));
			}
		}
	}

	for (int32 Idx = UsedMarkers; Idx < PooledEntityMarkers.Num(); ++Idx)
	{
		if (PooledEntityMarkers[Idx])
		{
			PooledEntityMarkers[Idx]->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (TXT_MinimapCoords)
	{
		const FVector Loc = PlayerPawn->GetActorLocation();
		const int32 SpanMeters = FMath::RoundToInt(OrthoSpan * 0.01f);
		TXT_MinimapCoords->SetText(FText::FromString(FString::Printf(
			TEXT("X:%d  Y:%d  |  %dm  |  [M] Mapa"),
			FMath::RoundToInt(Loc.X * 0.01f),
			FMath::RoundToInt(Loc.Y * 0.01f),
			SpanMeters
		)));
	}
}

void UValdrisMinimapWidget::ToggleFullMap()
{
	bFullMapExpanded = !bFullMapExpanded;
	ApplyExpandedLayout();
}

void UValdrisMinimapWidget::SetMinimapZoom(float NewOrthoWidth)
{
	MinimapOrthoWidth = FMath::Clamp(NewOrthoWidth, 1200.0f, 16000.0f);
	TimeUntilNextCapture = 0.0f;
}

void UValdrisMinimapWidget::SetMinimapRotationMode(bool bRotate)
{
	bRotateWithPlayer = bRotate;
	TimeUntilNextCapture = 0.0f;
}

void UValdrisMinimapWidget::ApplyExpandedLayout()
{
	const float ViewportDim = bFullMapExpanded ? 520.0f : 200.0f;
	if (SB_MinimapViewport)
	{
		SB_MinimapViewport->SetWidthOverride(ViewportDim);
		SB_MinimapViewport->SetHeightOverride(ViewportDim);
	}

	UCanvasPanelSlot* OwnSlot = Cast<UCanvasPanelSlot>(this->Slot);
	UCanvasPanelSlot* InnerContainerSlot = BRD_MinimapContainer ? Cast<UCanvasPanelSlot>(BRD_MinimapContainer->Slot) : nullptr;
	UCanvasPanelSlot* TargetCanvasSlot = OwnSlot ? OwnSlot : InnerContainerSlot;

	if (OwnSlot && InnerContainerSlot)
	{
		InnerContainerSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		InnerContainerSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		InnerContainerSlot->SetPosition(FVector2D::ZeroVector);
		InnerContainerSlot->SetAutoSize(true);
	}

	if (TargetCanvasSlot)
	{
		if (bFullMapExpanded)
		{
			TargetCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			TargetCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			TargetCanvasSlot->SetPosition(FVector2D::ZeroVector);
			TargetCanvasSlot->SetAutoSize(true);
		}
		else
		{
			TargetCanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
			TargetCanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
			TargetCanvasSlot->SetPosition(FVector2D(-24.0f, 20.0f));
			TargetCanvasSlot->SetAutoSize(true);
		}
	}

	if (TXT_MinimapHeader)
	{
		TXT_MinimapHeader->SetText(FText::FromString(
			bFullMapExpanded ? TEXT("VALDRIS · MAPA TACTICO (N ^)  [M] CERRAR") : TEXT("VALDRIS RADAR  ·  N ^")
		));
	}
	TimeUntilNextCapture = 0.0f;
}

void UValdrisMinimapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		PC = UGameplayStatics::GetPlayerController(World, 0);
	}

	if (PC)
	{
		const bool bKeyMDown = PC->IsInputKeyDown(EKeys::M);
		if (bKeyMDown && !bPrevKeyMDown)
		{
			ToggleFullMap();
		}
		bPrevKeyMDown = bKeyMDown;

		const bool bZoomInDown = PC->IsInputKeyDown(EKeys::Equals) || PC->IsInputKeyDown(EKeys::Add);
		if (bZoomInDown && !bPrevZoomInDown)
		{
			SetMinimapZoom(MinimapOrthoWidth - 600.0f);
		}
		bPrevZoomInDown = bZoomInDown;

		const bool bZoomOutDown = PC->IsInputKeyDown(EKeys::Hyphen) || PC->IsInputKeyDown(EKeys::Subtract);
		if (bZoomOutDown && !bPrevZoomOutDown)
		{
			SetMinimapZoom(MinimapOrthoWidth + 600.0f);
		}
		bPrevZoomOutDown = bZoomOutDown;
	}

	APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
	if (!IsValid(PlayerPawn))
	{
		PlayerPawn = Cast<APawn>(FRelicRewardHelpers::FindPrimaryPlayerActor(World));
	}
	if (!IsValid(PlayerPawn))
	{
		return;
	}

	EnsureCaptureActor();

	TimeUntilNextCapture -= InDeltaTime;
	const bool bShouldCapture = (TimeUntilNextCapture <= 0.0f);
	if (bShouldCapture)
	{
		TimeUntilNextCapture = FMath::Max(0.05f, CaptureIntervalSeconds);
	}

	UpdateCaptureTransform(PlayerPawn, bShouldCapture);
	UpdateEntityMarkers(PlayerPawn);
}

void UValdrisMinimapWidget::HandleMinimapExpandClicked()
{
	ToggleFullMap();
}

void UValdrisMinimapWidget::HandleMinimapZoomInClicked()
{
	SetMinimapZoom(MinimapOrthoWidth - 600.0f);
}

void UValdrisMinimapWidget::HandleMinimapZoomOutClicked()
{
	SetMinimapZoom(MinimapOrthoWidth + 600.0f);
}

void UValdrisMinimapWidget::HandleMinimapRotateLockClicked()
{
	SetMinimapRotationMode(!bRotateWithPlayer);
}

// ============================================================================
// UValdrisHUDWidget
// ============================================================================

void UValdrisHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureFallbackWidgetTree();
}

void UValdrisHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureFallbackWidgetTree();

	UWorld* World = GetWorld();
	APlayerController* PC = GetOwningPlayer();
	if (!PC && World)
	{
		PC = UGameplayStatics::GetPlayerController(World, 0);
	}
	APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
	if (!IsValid(PlayerPawn) && World)
	{
		PlayerPawn = Cast<APawn>(FRelicRewardHelpers::FindPrimaryPlayerActor(World));
	}
	if (IsValid(PlayerPawn))
	{
		EnsurePlayerInventoryBound(PlayerPawn);
	}

	// Si el diseñador coloco solo IMG_Minimap en un Blueprint hijo sin MinimapWidget, vincular Map_Mat / MapTarget_Render
	if (!MinimapWidget && IMG_Minimap)
	{
		UTextureRenderTarget2D* TargetRT = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/MapTarget_Render.MapTarget_Render"));
		UMaterialInterface* MapMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Map_Mat.Map_Mat"));
		if (MapMat && MapMat->GetMaterial() && MapMat->GetMaterial()->MaterialDomain == MD_UI)
		{
			UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(MapMat, this);
			if (DynMat && TargetRT)
			{
				TArray<FMaterialParameterInfo> TexParams;
				TArray<FGuid> TexParamIds;
				DynMat->GetAllTextureParameterInfo(TexParams, TexParamIds);
				for (const FMaterialParameterInfo& ParamInfo : TexParams)
				{
					UTexture* ExistingTex = nullptr;
					DynMat->GetTextureParameterValue(ParamInfo, ExistingTex);
					if (!ExistingTex || ParamInfo.Name.ToString().ToLower().Contains(TEXT("map")))
					{
						DynMat->SetTextureParameterValue(ParamInfo.Name, TargetRT);
					}
				}
				IMG_Minimap->SetBrushFromMaterial(DynMat);
			}
			else
			{
				IMG_Minimap->SetBrushFromMaterial(MapMat);
			}
		}
		else if (TargetRT)
		{
			IMG_Minimap->SetBrushResourceObject(TargetRT);
		}
	}

	ApplyHUDButtonArtStyles();

	if (BTN_QuickSwapWeapon)
	{
		BTN_QuickSwapWeapon->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleQuickSwapClicked);
		BTN_QuickSwapWeapon->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleQuickSwapClicked);
	}
	if (BTN_InventoryToggle)
	{
		BTN_InventoryToggle->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleInventoryToggleClicked);
		BTN_InventoryToggle->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleInventoryToggleClicked);
	}
	if (BTN_VialSlot1)
	{
		BTN_VialSlot1->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleVialSlot1Clicked);
		BTN_VialSlot1->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleVialSlot1Clicked);
	}
	if (BTN_VialSlot2)
	{
		BTN_VialSlot2->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleVialSlot2Clicked);
		BTN_VialSlot2->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleVialSlot2Clicked);
	}
	if (BTN_VialSlot3)
	{
		BTN_VialSlot3->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleVialSlot3Clicked);
		BTN_VialSlot3->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleVialSlot3Clicked);
	}
	if (BTN_VialSlot4)
	{
		BTN_VialSlot4->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleVialSlot4Clicked);
		BTN_VialSlot4->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleVialSlot4Clicked);
	}
	if (BTN_ToggleTouchControls)
	{
		BTN_ToggleTouchControls->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleToggleTouchControlsClicked);
		BTN_ToggleTouchControls->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleToggleTouchControlsClicked);
	}
	if (BTN_TouchAttack)
	{
		BTN_TouchAttack->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleTouchAttackClicked);
		BTN_TouchAttack->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleTouchAttackClicked);
	}
	if (BTN_TouchScroll)
	{
		BTN_TouchScroll->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleTouchScrollClicked);
		BTN_TouchScroll->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleTouchScrollClicked);
	}
	if (BTN_TouchJump)
	{
		BTN_TouchJump->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleTouchJumpClicked);
		BTN_TouchJump->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleTouchJumpClicked);
	}
	if (BTN_TouchLoot)
	{
		BTN_TouchLoot->OnClicked.RemoveDynamic(this, &UValdrisHUDWidget::HandleTouchLootClicked);
		BTN_TouchLoot->OnClicked.AddDynamic(this, &UValdrisHUDWidget::HandleTouchLootClicked);
	}

	bTouchControlsVisible = !IsRunningOnDesktopPlatform();
	SetTouchControlsVisible(bTouchControlsVisible);
	RefreshFromInventory();
}

void UValdrisHUDWidget::NativeDestruct()
{
	if (ActiveInventoryOverlay && ActiveInventoryOverlay->IsInViewport())
	{
		ActiveInventoryOverlay->RemoveFromParent();
	}
	ActiveInventoryOverlay = nullptr;

	if (bInventoryOverlayOpen)
	{
		if (APlayerController* PC = GetOwningPlayer())
		{
			PC->bShowMouseCursor = false;
			FInputModeGameOnly GameOnly;
			PC->SetInputMode(GameOnly);
		}
		bInventoryOverlayOpen = false;
	}

	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
		BoundInventory->OnProgressionChanged.RemoveDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
	}
	Super::NativeDestruct();
}

void UValdrisHUDWidget::EnsurePlayerInventoryBound(APawn* PlayerPawn)
{
	if (!IsValid(PlayerPawn) || BoundInventory.IsValid())
	{
		return;
	}

	UValdrisInventoryComponent* FoundInv = PlayerPawn->FindComponentByClass<UValdrisInventoryComponent>();
	if (!FoundInv)
	{
		FoundInv = NewObject<UValdrisInventoryComponent>(
			PlayerPawn,
			UValdrisInventoryComponent::StaticClass(),
			TEXT("ValdrisInventoryRuntime")
		);
		if (FoundInv)
		{
			FoundInv->RegisterComponent();
		}
	}

	if (FoundInv)
	{
		if (PlayerPawn->HasAuthority() && !FoundInv->GetActiveWeapon().IsValidItem())
		{
			FoundInv->InitializeStarterWarriorLoadout();
		}
		BindInventoryComponent(FoundInv);
	}
}

void UValdrisHUDWidget::ToggleInventoryOverlay()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC && GetWorld())
	{
		PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	}
	if (!PC)
	{
		return;
	}

	if (!ActiveInventoryOverlay)
	{
		ActiveInventoryOverlay = CreateWidget<UValdrisInventoryWidget>(PC, UValdrisInventoryWidget::StaticClass());
		if (ActiveInventoryOverlay && BoundInventory.IsValid())
		{
			ActiveInventoryOverlay->BindInventoryComponent(BoundInventory.Get());
		}
	}

	if (!ActiveInventoryOverlay)
	{
		return;
	}

	bInventoryOverlayOpen = !bInventoryOverlayOpen;
	if (bInventoryOverlayOpen)
	{
		if (BoundInventory.IsValid())
		{
			ActiveInventoryOverlay->BindInventoryComponent(BoundInventory.Get());
		}
		ActiveInventoryOverlay->AddToViewport(30);
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI Mode;
		Mode.SetWidgetToFocus(ActiveInventoryOverlay->TakeWidget());
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(Mode);
	}
	else
	{
		ActiveInventoryOverlay->RemoveFromParent();
		PC->bShowMouseCursor = false;
		FInputModeGameOnly Mode;
		PC->SetInputMode(Mode);
	}
}

void UValdrisHUDWidget::SyncLiveCombatHUD(APawn* PlayerPawn, UWorld* World)
{
	if (!IsValid(PlayerPawn) || !World)
	{
		return;
	}

	EnsurePlayerInventoryBound(PlayerPawn);

	const float LiveHP = FRelicRewardHelpers::GetTargetCurrentHealth(PlayerPawn);
	const float LiveMaxHP = FRelicRewardHelpers::GetTargetMaxHealth(PlayerPawn);
	if (LiveMaxHP > 0.0f)
	{
		CachedMaxHP = LiveMaxHP;
	}

	float LiveEther = CachedEther;
	TArray<FName> EtherNames;
	EtherNames.Add(FName(TEXT("Ether")));
	EtherNames.Add(FName(TEXT("Stamina")));
	EtherNames.Add(FName(TEXT("NativeStamina")));
	FRelicRewardHelpers::ReadNumericProperty(PlayerPawn, EtherNames, LiveEther);

	UpdateVitals(LiveHP > 0.0f || CachedMaxHP > 0.0f ? LiveHP : CachedHP, LiveEther);

	if (URelicPlayerRewardInventoryComponent* RewardInv = PlayerPawn->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
	{
		if (TXT_VialBeltSummary)
		{
			TXT_VialBeltSummary->SetText(FText::FromString(FString::Printf(
				TEXT("[1] Pociones:%d  [2] Comida:%d  [3/F] Pergaminos:%d  |  [I] Inv"),
				RewardInv->PotionCount,
				RewardInv->FoodCount,
				RewardInv->MageScrollCount
			)));
		}
	}

	const float Elapsed = World->GetTimeSeconds();
	EValdrisMatchAct Act = EValdrisMatchAct::ActI_Landfall;
	if (Elapsed >= 960.0f)
	{
		Act = EValdrisMatchAct::ActV_Judgment;
	}
	else if (Elapsed >= 840.0f)
	{
		Act = EValdrisMatchAct::ActIV_BlackBell;
	}
	else if (Elapsed >= 540.0f)
	{
		Act = EValdrisMatchAct::ActIII_Siege;
	}
	else if (Elapsed >= 240.0f)
	{
		Act = EValdrisMatchAct::ActII_Hunt;
	}

	float NearestEnemyDist = TNumericLimits<float>::Max();
	AActor* NearestBoss = nullptr;
	float NearestBossDist = 3200.0f;

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == PlayerPawn || !FRelicRewardHelpers::IsEnemyCombatActor(Candidate))
		{
			continue;
		}
		if (FRelicRewardHelpers::GetTargetCurrentHealth(Candidate) <= 0.0f)
		{
			continue;
		}

		const float Dist = FVector::Dist2D(PlayerPawn->GetActorLocation(), Candidate->GetActorLocation());
		if (Dist < NearestEnemyDist)
		{
			NearestEnemyDist = Dist;
		}

		const FString ClassLower = Candidate->GetClass()->GetName().ToLower();
		const bool bIsBossCandidate = ClassLower.Contains(TEXT("gideon")) || ClassLower.Contains(TEXT("troll")) || Candidate->ActorHasTag(FName(TEXT("Boss")));
		if (bIsBossCandidate && Dist <= NearestBossDist)
		{
			NearestBossDist = Dist;
			NearestBoss = Candidate;
		}
	}

	FValdrisMatchStatusData LiveStatus;
	LiveStatus.MatchMode = EValdrisMatchMode::Oath;
	LiveStatus.CurrentAct = Act;
	LiveStatus.MatchElapsedSeconds = Elapsed;
	LiveStatus.SurvivorsAlive = 200;
	LiveStatus.TotalLobbyPlayers = 200;
	LiveStatus.LivingSquadAllies = 1;

	if (NearestEnemyDist <= 2500.0f)
	{
		LiveStatus.PvPAlert = EValdrisPvPAlertTier::Alert25m;
	}
	else if (NearestEnemyDist <= 7000.0f)
	{
		LiveStatus.PvPAlert = EValdrisPvPAlertTier::Alert70m;
	}
	else if (NearestEnemyDist <= 12000.0f)
	{
		LiveStatus.PvPAlert = EValdrisPvPAlertTier::Alert120m;
	}
	else
	{
		LiveStatus.PvPAlert = EValdrisPvPAlertTier::None;
	}

	if (IsValid(NearestBoss))
	{
		const float BossHP = FRelicRewardHelpers::GetTargetCurrentHealth(NearestBoss);
		const float BossMaxHP = FMath::Max(1.0f, FRelicRewardHelpers::GetTargetMaxHealth(NearestBoss));
		const bool bIsGideon = NearestBoss->GetClass()->GetName().ToLower().Contains(TEXT("gideon"));
		LiveStatus.bBossActive = true;
		LiveStatus.ActiveBossName = FText::FromString(bIsGideon ? TEXT("BLACK BELL EXECUTIONER · GIDEON") : TEXT("CATACOMBS WARDEN · TROLL"));
		LiveStatus.BossHealthPercent = FMath::Clamp(BossHP / BossMaxHP, 0.0f, 1.0f);
	}

	UpdateMatchStatus(LiveStatus);
}

void UValdrisHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UWorld* World = GetWorld();
	APlayerController* PC = GetOwningPlayer();
	if (!PC && World)
	{
		PC = UGameplayStatics::GetPlayerController(World, 0);
	}

	if (PC)
	{
		const bool bInvKeyDown = PC->IsInputKeyDown(EKeys::I) || PC->IsInputKeyDown(EKeys::Tab);
		if (bInvKeyDown && !bPrevInventoryKeyDown)
		{
			ToggleInventoryOverlay();
		}
		bPrevInventoryKeyDown = bInvKeyDown;

		const bool bQuickSwapDown = PC->IsInputKeyDown(EKeys::Q);
		if (bQuickSwapDown && !bPrevQuickSwapKeyDown && BoundInventory.IsValid())
		{
			BoundInventory->QuickSwapWeapon();
		}
		bPrevQuickSwapKeyDown = bQuickSwapDown;

		const bool bTouchKeyDown = PC->IsInputKeyDown(EKeys::T);
		if (bTouchKeyDown && !bPrevTouchToggleKeyDown)
		{
			ToggleTouchControls();
		}
		bPrevTouchToggleKeyDown = bTouchKeyDown;

		float TouchX = 0.0f;
		float TouchY = 0.0f;
		bool bTouchPressed = false;
		PC->GetInputTouchState(ETouchIndex::Touch1, TouchX, TouchY, bTouchPressed);

		if (bTouchPressed && !bTouchControlsVisible)
		{
			SetTouchControlsVisible(true);
		}
		else if (!bTouchPressed && bTouchControlsVisible && !bManualTouchOverride && IsRunningOnDesktopPlatform())
		{
			float MouseDX = 0.0f;
			float MouseDY = 0.0f;
			PC->GetInputMouseDelta(MouseDX, MouseDY);
			const bool bHasPCInput =
				FMath::Abs(MouseDX) > 0.25f ||
				FMath::Abs(MouseDY) > 0.25f ||
				PC->IsInputKeyDown(EKeys::W) ||
				PC->IsInputKeyDown(EKeys::A) ||
				PC->IsInputKeyDown(EKeys::S) ||
				PC->IsInputKeyDown(EKeys::D) ||
				PC->IsInputKeyDown(EKeys::LeftMouseButton);
			if (bHasPCInput)
			{
				SetTouchControlsVisible(false);
			}
		}
	}

	APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
	if (!IsValid(PlayerPawn) && World)
	{
		PlayerPawn = Cast<APawn>(FRelicRewardHelpers::FindPrimaryPlayerActor(World));
	}
	if (IsValid(PlayerPawn) && World)
	{
		SyncLiveCombatHUD(PlayerPawn, World);
	}
}

void UValdrisHUDWidget::ToggleMinimapFullView()
{
	if (MinimapWidget)
	{
		MinimapWidget->ToggleFullMap();
	}
}

void UValdrisHUDWidget::EnsureFallbackWidgetTree()
{
	if (!WidgetTree || WidgetTree->RootWidget != nullptr)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUD_RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	auto MakeText = [this](const TCHAR* Name, const FLinearColor& Color, int32 Size) -> UTextBlock*
	{
		UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Txt->SetColorAndOpacity(FSlateColor(Color));
		Txt->SetShadowOffset(FVector2D(1.5f, 1.5f));
		Txt->SetShadowColorAndOpacity(FValdrisStylePalette::EngravedShadow());
		FSlateFontInfo FontInfo = Txt->Font;
		FontInfo.Size = Size;
		Txt->SetFont(FontInfo);
		return Txt;
	};

	auto WrapForgedFrame = [this](const TCHAR* OuterName, const TCHAR* InnerName, UWidget* Content, const FMargin& InnerPad, const FLinearColor& TrimColor) -> UBorder*
	{
		UBorder* OuterRim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), OuterName);
		OuterRim->SetBrushColor(TrimColor);
		OuterRim->SetPadding(FMargin(1.5f));

		UBorder* InnerStone = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), InnerName);
		InnerStone->SetBrushColor(FValdrisStylePalette::CharredStoneBg());
		InnerStone->SetPadding(InnerPad);
		InnerStone->SetContent(Content);

		OuterRim->SetContent(InnerStone);
		return OuterRim;
	};

	const FLinearColor GoldText = FValdrisStylePalette::BrushedGoldText();
	const FLinearColor BoneText = FValdrisStylePalette::ParchmentBone();
	const FLinearColor BronzeTrim = FValdrisStylePalette::AntiqueBronzeTrim();
	const FLinearColor EmberTrim = FValdrisStylePalette::MoltenEmberAccent();

	// Top-Left: Alerta PvP (25m / 70m / 120m / Global) + Boton Touch [T]
	UVerticalBox* TopLeftBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_TopLeft"));
	TXT_PvPAlert = MakeText(TEXT("TXT_PvPAlert"), GoldText, 12);
	UBorder* AlertFrame = WrapForgedFrame(TEXT("BRD_PvPAlertTrim"), TEXT("BRD_PvPAlert"), TXT_PvPAlert, FMargin(12.0f, 7.0f), BronzeTrim);
	TopLeftBox->AddChild(AlertFrame);

	BTN_ToggleTouchControls = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_ToggleTouchControls"));
	BTN_ToggleTouchControls->SetToolTipText(FText::FromString(TEXT("Mostrar / Ocultar controles tactiles en pantalla [T]")));
	UTextBlock* TouchToggleLabel = MakeText(TEXT("TXT_BtnToggleTouch"), BoneText, 10);
	TouchToggleLabel->SetText(FText::FromString(TEXT("[T] TOUCH PAD")));
	BTN_ToggleTouchControls->SetContent(TouchToggleLabel);
	if (UVerticalBoxSlot* TouchToggleSlot = TopLeftBox->AddChildToVerticalBox(BTN_ToggleTouchControls))
	{
		TouchToggleSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		TouchToggleSlot->SetHorizontalAlignment(HAlign_Left);
	}

	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(TopLeftBox))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(24.0f, 20.0f));
		CanvasSlot->SetAutoSize(true);
	}

	// Top-Center: Acto, Supervivientes, Respawn y Boss
	UVerticalBox* TopCenterBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_TopCenter"));

	UVerticalBox* ActInner = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_ActInner"));
	TXT_ActAndTime = MakeText(TEXT("TXT_ActAndTime"), GoldText, 13);
	TXT_SurvivorsCount = MakeText(TEXT("TXT_SurvivorsCount"), BoneText, 11);
	TXT_RespawnStatus = MakeText(TEXT("TXT_RespawnStatus"), EmberTrim, 11);
	ActInner->AddChild(TXT_ActAndTime);
	ActInner->AddChild(TXT_SurvivorsCount);
	ActInner->AddChild(TXT_RespawnStatus);
	UBorder* ActFrame = WrapForgedFrame(TEXT("BRD_ActTrim"), TEXT("BRD_ActStatus"), ActInner, FMargin(14.0f, 8.0f), BronzeTrim);
	TopCenterBox->AddChild(ActFrame);

	UVerticalBox* BossInner = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_BossInner"));
	TXT_BossName = MakeText(TEXT("TXT_BossName"), GoldText, 13);
	PB_BossHealth = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("PB_BossHealth"));
	PB_BossHealth->SetFillColorAndOpacity(FValdrisStylePalette::CrimsonBloodFill());
	BossInner->AddChild(TXT_BossName);
	BossInner->AddChild(PB_BossHealth);

	BRD_BossBarContainer = WrapForgedFrame(TEXT("BRD_BossBarContainer"), TEXT("BRD_BossInnerStone"), BossInner, FMargin(12.0f, 7.0f), EmberTrim);
	BRD_BossBarContainer->SetVisibility(ESlateVisibility::Collapsed);
	TopCenterBox->AddChild(BRD_BossBarContainer);

	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(TopCenterBox))
	{
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(0.0f, 20.0f));
		CanvasSlot->SetAutoSize(true);
	}

	// Top-Right: Minimapa tactico en vivo
	MinimapWidget = WidgetTree->ConstructWidget<UValdrisMinimapWidget>(UValdrisMinimapWidget::StaticClass(), TEXT("WBP_ValdrisMinimap"));
	if (UCanvasPanelSlot* MapCanvasSlot = RootCanvas->AddChildToCanvas(MinimapWidget))
	{
		MapCanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		MapCanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		MapCanvasSlot->SetPosition(FVector2D(-24.0f, 20.0f));
		MapCanvasSlot->SetAutoSize(true);
	}

	// Bottom-Left: HP, Ether, Armas y Escudo
	UVerticalBox* VitalsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_Vitals"));

	TXT_HealthValue = MakeText(TEXT("TXT_HealthValue"), GoldText, 12);
	PB_Health = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("PB_Health"));
	PB_Health->SetFillColorAndOpacity(FValdrisStylePalette::CrimsonBloodFill());

	TXT_EtherValue = MakeText(TEXT("TXT_EtherValue"), BoneText, 12);
	PB_Ether = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("PB_Ether"));
	PB_Ether->SetFillColorAndOpacity(FValdrisStylePalette::AstralEtherFill());

	TXT_WeaponSlotPrimary = MakeText(TEXT("TXT_WeaponSlotPrimary"), GoldText, 11);
	TXT_WeaponSlotSecondary = MakeText(TEXT("TXT_WeaponSlotSecondary"), BoneText, 11);
	TXT_ShieldSlot = MakeText(TEXT("TXT_ShieldSlot"), BoneText, 11);

	UHorizontalBox* WeaponSwapRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_WeaponSwapRow"));
	USizeBox* SwapBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SB_QuickSwapBtn"));
	SwapBox->SetWidthOverride(38.0f);
	SwapBox->SetHeightOverride(38.0f);
	BTN_QuickSwapWeapon = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_QuickSwapWeapon"));
	BTN_QuickSwapWeapon->SetToolTipText(FText::FromString(TEXT("Quick Swap Weapon [Q]")));
	SwapBox->SetContent(BTN_QuickSwapWeapon);
	if (UHorizontalBoxSlot* SwapIconSlot = WeaponSwapRow->AddChildToHorizontalBox(SwapBox))
	{
		SwapIconSlot->SetPadding(FMargin(0.0f, 4.0f, 8.0f, 0.0f));
		SwapIconSlot->SetVerticalAlignment(VAlign_Center);
	}

	UVerticalBox* WeaponTextsCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_WeaponTexts"));
	WeaponTextsCol->AddChild(TXT_WeaponSlotPrimary);
	WeaponTextsCol->AddChild(TXT_WeaponSlotSecondary);
	WeaponTextsCol->AddChild(TXT_ShieldSlot);
	WeaponSwapRow->AddChildToHorizontalBox(WeaponTextsCol);

	VitalsBox->AddChild(TXT_HealthValue);
	VitalsBox->AddChild(PB_Health);
	VitalsBox->AddChild(TXT_EtherValue);
	VitalsBox->AddChild(PB_Ether);
	VitalsBox->AddChild(WeaponSwapRow);

	UBorder* VitalsFrame = WrapForgedFrame(TEXT("BRD_VitalsTrim"), TEXT("BRD_Vitals"), VitalsBox, FMargin(14.0f, 10.0f), BronzeTrim);
	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(VitalsFrame))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(24.0f, -20.0f));
		CanvasSlot->SetSize(FVector2D(360.0f, 195.0f));
	}

	// Bottom-Right: Belt 1-4 (con botones graficos) y 3 Ether Seals + Boton Inventario
	UVerticalBox* BeltBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_Belt"));

	UHorizontalBox* VialButtonsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_VialButtons"));
	UButton** VialPtrs[4] = { &BTN_VialSlot1, &BTN_VialSlot2, &BTN_VialSlot3, &BTN_VialSlot4 };
	for (int32 i = 0; i < 4; ++i)
	{
		USizeBox* VialBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("SB_VialSlot%d"), i + 1));
		VialBox->SetWidthOverride(42.0f);
		VialBox->SetHeightOverride(42.0f);
		UButton* VialBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *FString::Printf(TEXT("BTN_VialSlot%d"), i + 1));
		UTextBlock* VialKey = MakeText(*FString::Printf(TEXT("TXT_VialKey%d"), i + 1), GoldText, 10);
		VialKey->SetText(FText::FromString(FString::Printf(TEXT("%d"), i + 1)));
		VialBtn->SetContent(VialKey);
		VialBox->SetContent(VialBtn);
		*VialPtrs[i] = VialBtn;
		if (UHorizontalBoxSlot* VSlot = VialButtonsRow->AddChildToHorizontalBox(VialBox))
		{
			VSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 6.0f));
		}
	}

	BTN_InventoryToggle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_InventoryToggle"));
	UTextBlock* InvBtnTxt = MakeText(TEXT("TXT_BtnInventoryToggle"), GoldText, 10);
	InvBtnTxt->SetText(FText::FromString(TEXT("[I] INV")));
	BTN_InventoryToggle->SetContent(InvBtnTxt);
	if (UHorizontalBoxSlot* InvSlot = VialButtonsRow->AddChildToHorizontalBox(BTN_InventoryToggle))
	{
		InvSlot->SetPadding(FMargin(4.0f, 0.0f, 0.0f, 6.0f));
		InvSlot->SetVerticalAlignment(VAlign_Center);
	}
	BeltBox->AddChild(VialButtonsRow);

	UHorizontalBox* SealButtonsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_SealButtons"));
	UButton** SealPtrs[3] = { &BTN_EtherSeal1, &BTN_EtherSeal2, &BTN_EtherSeal3 };
	for (int32 i = 0; i < 3; ++i)
	{
		USizeBox* SealBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("SB_EtherSeal%d"), i + 1));
		SealBox->SetWidthOverride(38.0f);
		SealBox->SetHeightOverride(38.0f);
		UButton* SealBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *FString::Printf(TEXT("BTN_EtherSeal%d"), i + 1));
		UTextBlock* SealKey = MakeText(*FString::Printf(TEXT("TXT_SealKey%d"), i + 1), FValdrisStylePalette::AstralEtherFill(), 9);
		SealKey->SetText(FText::FromString(FString::Printf(TEXT("S%d"), i + 1)));
		SealBtn->SetContent(SealKey);
		SealBox->SetContent(SealBtn);
		*SealPtrs[i] = SealBtn;
		if (UHorizontalBoxSlot* SSlot = SealButtonsRow->AddChildToHorizontalBox(SealBox))
		{
			SSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 6.0f));
		}
	}
	BeltBox->AddChild(SealButtonsRow);

	TXT_VialBeltSummary = MakeText(TEXT("TXT_VialBeltSummary"), BoneText, 11);
	TXT_EtherSealsSummary = MakeText(TEXT("TXT_EtherSealsSummary"), GoldText, 11);
	BeltBox->AddChild(TXT_VialBeltSummary);
	BeltBox->AddChild(TXT_EtherSealsSummary);

	UBorder* BeltFrame = WrapForgedFrame(TEXT("BRD_BeltTrim"), TEXT("BRD_Belt"), BeltBox, FMargin(14.0f, 10.0f), BronzeTrim);
	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(BeltFrame))
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(-24.0f, -20.0f));
		CanvasSlot->SetAutoSize(true);
	}

	// Cluster tactil de combate opcional ([T] / Touch Pixel Streaming)
	UHorizontalBox* TouchRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_TouchCombat"));
	auto AddTouchBtn = [this, TouchRow, &MakeText, BoneText](UButton*& OutBtn, const TCHAR* BoxName, const TCHAR* BtnName, const TCHAR* LabelName, const TCHAR* Caption, const TCHAR* Tip)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), BoxName);
		Box->SetWidthOverride(64.0f);
		Box->SetHeightOverride(64.0f);
		OutBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), BtnName);
		OutBtn->SetToolTipText(FText::FromString(Tip));
		UTextBlock* Txt = MakeText(LabelName, BoneText, 9);
		Txt->SetText(FText::FromString(Caption));
		OutBtn->SetContent(Txt);
		Box->SetContent(OutBtn);
		if (UHorizontalBoxSlot* TSlot = TouchRow->AddChildToHorizontalBox(Box))
		{
			TSlot->SetPadding(FMargin(4.0f, 0.0f, 4.0f, 0.0f));
		}
	};
	AddTouchBtn(BTN_TouchAttack, TEXT("SB_TouchAttack"), TEXT("BTN_TouchAttack"), TEXT("TXT_TouchAtk"), TEXT("ATK"), TEXT("Sword Attack [LMB]"));
	AddTouchBtn(BTN_TouchScroll, TEXT("SB_TouchScroll"), TEXT("BTN_TouchScroll"), TEXT("TXT_TouchScr"), TEXT("SPELL"), TEXT("Arcane Scroll [F / RMB]"));
	AddTouchBtn(BTN_TouchJump, TEXT("SB_TouchJump"), TEXT("BTN_TouchJump"), TEXT("TXT_TouchJmp"), TEXT("JUMP"), TEXT("Jump [Space]"));
	AddTouchBtn(BTN_TouchLoot, TEXT("SB_TouchLoot"), TEXT("BTN_TouchLoot"), TEXT("TXT_TouchLoot"), TEXT("LOOT"), TEXT("Interact / Chest [E]"));

	BRD_TouchActionCluster = WrapForgedFrame(TEXT("BRD_TouchActionCluster"), TEXT("BRD_TouchActionInner"), TouchRow, FMargin(8.0f, 6.0f), BronzeTrim);
	BRD_TouchActionCluster->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* TouchSlot = RootCanvas->AddChildToCanvas(BRD_TouchActionCluster))
	{
		TouchSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		TouchSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		TouchSlot->SetPosition(FVector2D(-24.0f, -152.0f));
		TouchSlot->SetAutoSize(true);
	}
}

void UValdrisHUDWidget::BindInventoryComponent(UValdrisInventoryComponent* InInventory)
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
		BoundInventory->OnProgressionChanged.RemoveDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
	}

	BoundInventory = InInventory;
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.AddDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
		BoundInventory->OnProgressionChanged.AddDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
	}
	RefreshFromInventory();
}

void UValdrisHUDWidget::UpdateVitals(float CurrentHP, float CurrentEther)
{
	CachedHP = FMath::Max(0.0f, CurrentHP);
	CachedEther = FMath::Max(0.0f, CurrentEther);

	const int32 Lv = BoundInventory.IsValid() ? BoundInventory->GetMasterySnapshot().GeneralLevel : 1;
	const float MaxHP = CachedMaxHP > 0.0f ? CachedMaxHP : UValdrisFormulaLibrary::CalculateMaxHP(Lv);
	const float MaxEther = UValdrisFormulaLibrary::CalculateMaxEther(Lv);

	if (PB_Health)
	{
		PB_Health->SetPercent(MaxHP > 0.0f ? FMath::Clamp(CachedHP / MaxHP, 0.0f, 1.0f) : 0.0f);
	}
	if (TXT_HealthValue)
	{
		TXT_HealthValue->SetText(FText::FromString(FString::Printf(TEXT("Lv.%d Warrior HP: %.0f / %.0f"), Lv, CachedHP, MaxHP)));
	}
	if (PB_Ether)
	{
		PB_Ether->SetPercent(MaxEther > 0.0f ? FMath::Clamp(CachedEther / MaxEther, 0.0f, 1.0f) : 0.0f);
	}
	if (TXT_EtherValue)
	{
		TXT_EtherValue->SetText(FText::FromString(FString::Printf(TEXT("Ether: %.0f / %.0f"), CachedEther, MaxEther)));
	}
}

void UValdrisHUDWidget::UpdateMatchStatus(const FValdrisMatchStatusData& Status)
{
	const int32 TotalSecs = FMath::Max(0, FMath::FloorToInt(Status.MatchElapsedSeconds));
	const int32 Minutes = TotalSecs / 60;
	const int32 Seconds = TotalSecs % 60;

	if (TXT_ActAndTime)
	{
		TXT_ActAndTime->SetText(FText::FromString(FString::Printf(
			TEXT("%s  |  %02d:%02d"),
			*FormatActName(Status.CurrentAct).ToString(),
			Minutes,
			Seconds
		)));
	}

	if (TXT_SurvivorsCount)
	{
		TXT_SurvivorsCount->SetText(FText::FromString(FString::Printf(
			TEXT("Survivors: %d / %d"),
			Status.SurvivorsAlive,
			Status.TotalLobbyPlayers
		)));
	}

	if (TXT_RespawnStatus)
	{
		const bool bCanRespawn = UValdrisFormulaLibrary::IsRespawnAllowed(Status.MatchMode, Status.CurrentAct, Status.LivingSquadAllies);
		if (Status.MatchMode == EValdrisMatchMode::Wanderer)
		{
			TXT_RespawnStatus->SetText(FText::FromString(TEXT("WANDERER MODE · NO RESPAWN")));
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FValdrisStylePalette::MoltenEmberAccent()));
		}
		else if (Status.CurrentAct == EValdrisMatchAct::ActIV_BlackBell || Status.CurrentAct == EValdrisMatchAct::ActV_Judgment)
		{
			TXT_RespawnStatus->SetText(FText::FromString(TEXT("BLACK BELL ACTIVE · NO RESPAWN")));
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FValdrisStylePalette::MoltenEmberAccent()));
		}
		else if (bCanRespawn)
		{
			TXT_RespawnStatus->SetText(FText::FromString(FString::Printf(TEXT("OATH RESPAWN: 60s ON (%d Allies)"), Status.LivingSquadAllies)));
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FValdrisStylePalette::BrushedGoldText()));
		}
		else
		{
			TXT_RespawnStatus->SetText(FText::FromString(TEXT("SQUAD WIPED · NO RESPAWN")));
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FValdrisStylePalette::MoltenEmberAccent()));
		}
	}

	if (TXT_PvPAlert)
	{
		TXT_PvPAlert->SetText(FormatPvPAlert(Status.PvPAlert));
		const bool bUrgent = (Status.PvPAlert == EValdrisPvPAlertTier::Alert25m || Status.PvPAlert == EValdrisPvPAlertTier::Global);
		TXT_PvPAlert->SetColorAndOpacity(FSlateColor(bUrgent ? FValdrisStylePalette::MoltenEmberAccent() : FValdrisStylePalette::BrushedGoldText()));
	}

	if (BRD_BossBarContainer)
	{
		BRD_BossBarContainer->SetVisibility(Status.bBossActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (Status.bBossActive)
		{
			if (TXT_BossName)
			{
				TXT_BossName->SetText(Status.ActiveBossName);
			}
			if (PB_BossHealth)
			{
				PB_BossHealth->SetPercent(FMath::Clamp(Status.BossHealthPercent, 0.0f, 1.0f));
			}
		}
	}
}

void UValdrisHUDWidget::RefreshFromInventory()
{
	UpdateVitals(CachedHP, CachedEther);
	ApplyHUDButtonArtStyles();

	if (!BoundInventory.IsValid())
	{
		return;
	}

	const TArray<FValdrisGearItemData>& Weapons = BoundInventory->GetEquippedWeapons();
	const int32 ActiveIdx = BoundInventory->GetActiveWeaponIndex();

	if (TXT_WeaponSlotPrimary)
	{
		const FString Name = (Weapons.IsValidIndex(0) && Weapons[0].IsValidItem()) ? Weapons[0].DisplayName.ToString() : TEXT("Empty");
		TXT_WeaponSlotPrimary->SetText(FText::FromString(FString::Printf(TEXT("%s[Q1] %s"), ActiveIdx == 0 ? TEXT("* ") : TEXT(""), *Name)));
	}
	if (TXT_WeaponSlotSecondary)
	{
		const FString Name = (Weapons.IsValidIndex(1) && Weapons[1].IsValidItem()) ? Weapons[1].DisplayName.ToString() : TEXT("Empty");
		TXT_WeaponSlotSecondary->SetText(FText::FromString(FString::Printf(TEXT("%s[Q2] %s"), ActiveIdx == 1 ? TEXT("* ") : TEXT(""), *Name)));
	}
	if (TXT_ShieldSlot)
	{
		const FValdrisGearItemData Shield = BoundInventory->GetEquippedShield();
		TXT_ShieldSlot->SetText(FText::FromString(FString::Printf(
			TEXT("Shield: %s"),
			Shield.IsValidItem() ? *Shield.DisplayName.ToString() : TEXT("None")
		)));
	}

	if (TXT_VialBeltSummary)
	{
		const TArray<FValdrisGearItemData>& Vials = BoundInventory->GetVialBelt();
		TXT_VialBeltSummary->SetText(FText::FromString(FString::Printf(
			TEXT("[1]%d  [2]%d  [3]%d  [4]%d  |  [I] Inv"),
			Vials.IsValidIndex(0) ? Vials[0].Charges : 0,
			Vials.IsValidIndex(1) ? Vials[1].Charges : 0,
			Vials.IsValidIndex(2) ? Vials[2].Charges : 0,
			Vials.IsValidIndex(3) ? Vials[3].Charges : 0
		)));
	}

	if (TXT_EtherSealsSummary)
	{
		const TArray<FValdrisGearItemData>& Seals = BoundInventory->GetEquippedEtherSeals();
		TArray<FString> SealLabels;
		for (const FValdrisGearItemData& S : Seals)
		{
			SealLabels.Add(S.IsValidItem() ? S.DisplayName.ToString() : TEXT("--"));
		}
		TXT_EtherSealsSummary->SetText(FText::FromString(FString::Printf(
			TEXT("Seals: %s"),
			*FString::Join(SealLabels, TEXT(" | "))
		)));
	}
}

FText UValdrisHUDWidget::FormatActName(EValdrisMatchAct Act) const
{
	switch (Act)
	{
	case EValdrisMatchAct::ActI_Landfall:	return FText::FromString(TEXT("ACT I · THE LANDFALL"));
	case EValdrisMatchAct::ActII_Hunt:		return FText::FromString(TEXT("ACT II · THE HUNT"));
	case EValdrisMatchAct::ActIII_Siege:	return FText::FromString(TEXT("ACT III · THE SIEGE"));
	case EValdrisMatchAct::ActIV_BlackBell:	return FText::FromString(TEXT("ACT IV · THE BLACK BELL"));
	case EValdrisMatchAct::ActV_Judgment:	return FText::FromString(TEXT("ACT V · THE JUDGMENT"));
	default:								return FText::GetEmpty();
	}
}

FText UValdrisHUDWidget::FormatPvPAlert(EValdrisPvPAlertTier Alert) const
{
	switch (Alert)
	{
	case EValdrisPvPAlertTier::Alert25m:	return FText::FromString(TEXT("ALERT 25m · Immediate Hostile"));
	case EValdrisPvPAlertTier::Alert70m:	return FText::FromString(TEXT("ALERT 70m · Squad Approaching"));
	case EValdrisPvPAlertTier::Alert120m:	return FText::FromString(TEXT("ALERT 120m · Distant Contact"));
	case EValdrisPvPAlertTier::Global:		return FText::FromString(TEXT("GLOBAL · Black Bell Ringing"));
	default:								return FText::FromString(TEXT("Perimeter Clear"));
	}
}


bool UValdrisHUDWidget::IsRunningOnDesktopPlatform() const
{
	const FString PlatformName = UGameplayStatics::GetPlatformName();
	return PlatformName.Equals(TEXT("Windows"), ESearchCase::IgnoreCase) ||
		PlatformName.Equals(TEXT("Mac"), ESearchCase::IgnoreCase) ||
		PlatformName.Equals(TEXT("Linux"), ESearchCase::IgnoreCase);
}

void UValdrisHUDWidget::SetTouchControlsVisible(bool bVisible)
{
	bTouchControlsVisible = bVisible;
	if (BRD_TouchActionCluster)
	{
		BRD_TouchActionCluster->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (BTN_ToggleTouchControls)
	{
		BTN_ToggleTouchControls->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UValdrisHUDWidget::ToggleTouchControls()
{
	bManualTouchOverride = !bTouchControlsVisible;
	SetTouchControlsVisible(!bTouchControlsVisible);
}

void UValdrisHUDWidget::ApplyHUDButtonArtStyles()
{
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_QuickSwapWeapon, TEXT("T_Btn_QuickSwapWeapon"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_InventoryToggle, TEXT("T_Btn_ForgedSecondary"), true, 0.20f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_ToggleTouchControls, TEXT("T_Btn_ForgedSecondary"), true, 0.20f);

	const bool bOnCooldown = BoundInventory.IsValid() && BoundInventory->GetSharedVialCooldownRemaining() > 0.0f;
	const FString VialTex = bOnCooldown ? TEXT("T_Slot_CooldownRusted") : TEXT("T_Slot_VialCrimson");

	FValdrisUIArt::ApplyButtonTextureStyle(BTN_VialSlot1, VialTex, true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_VialSlot2, VialTex, true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_VialSlot3, VialTex, true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_VialSlot4, VialTex, true, 0.22f);

	FValdrisUIArt::ApplyButtonTextureStyle(BTN_EtherSeal1, TEXT("T_Slot_EtherSeal"), true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_EtherSeal2, TEXT("T_Slot_EtherSeal"), true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_EtherSeal3, TEXT("T_Slot_EtherSeal"), true, 0.22f);

	FValdrisUIArt::ApplyButtonTextureStyle(BTN_TouchAttack, TEXT("T_Btn_QuickSwapWeapon"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_TouchScroll, TEXT("T_Btn_TransmogForge"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_TouchJump, TEXT("T_Btn_EquipGear"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_TouchLoot, TEXT("T_Btn_LootInteract"), false, 0.15f);
}

void UValdrisHUDWidget::HandleQuickSwapClicked()
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->QuickSwapWeapon();
	}
}

void UValdrisHUDWidget::HandleInventoryToggleClicked()
{
	ToggleInventoryOverlay();
}

void UValdrisHUDWidget::HandleVialSlot1Clicked()
{
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (URelicPlayerRewardInventoryComponent* RewardInv = Pawn->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
		{
			RewardInv->UsePotion();
		}
	}
	if (BoundInventory.IsValid())
	{
		BoundInventory->UseVialSlot(0);
		ApplyHUDButtonArtStyles();
	}
}

void UValdrisHUDWidget::HandleVialSlot2Clicked()
{
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (URelicPlayerRewardInventoryComponent* RewardInv = Pawn->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
		{
			RewardInv->UseFood();
		}
	}
	if (BoundInventory.IsValid())
	{
		BoundInventory->UseVialSlot(1);
		ApplyHUDButtonArtStyles();
	}
}

void UValdrisHUDWidget::HandleVialSlot3Clicked()
{
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (URelicPlayerRewardInventoryComponent* RewardInv = Pawn->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
		{
			RewardInv->UseMageScroll();
		}
	}
	if (BoundInventory.IsValid())
	{
		BoundInventory->UseVialSlot(2);
		ApplyHUDButtonArtStyles();
	}
}

void UValdrisHUDWidget::HandleVialSlot4Clicked()
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->UseVialSlot(3);
		ApplyHUDButtonArtStyles();
	}
}

void UValdrisHUDWidget::HandleToggleTouchControlsClicked()
{
	ToggleTouchControls();
}

void UValdrisHUDWidget::HandleTouchAttackClicked()
{
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (URelicPlayerRewardInventoryComponent* RewardInv = Pawn->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
		{
			RewardInv->PerformPlayerSwordAttack();
		}
	}
}

void UValdrisHUDWidget::HandleTouchScrollClicked()
{
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (URelicPlayerRewardInventoryComponent* RewardInv = Pawn->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
		{
			RewardInv->UseMageScroll();
		}
	}
}

void UValdrisHUDWidget::HandleTouchJumpClicked()
{
	if (ACharacter* PlayerChar = Cast<ACharacter>(GetOwningPlayerPawn()))
	{
		PlayerChar->Jump();
	}
}

void UValdrisHUDWidget::HandleTouchLootClicked()
{
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (URelicPlayerRewardInventoryComponent* RewardInv = Pawn->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
		{
			RewardInv->TryCollectNearestChest();
		}
	}
}
