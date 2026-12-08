#include "ValdrisHUDWidget.h"
#include "ValdrisInventoryComponent.h"
#include "RelicChestRewards.h"

#include "Blueprint/WidgetTree.h"
#include "Camera/CameraTypes.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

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
	SB_MinimapViewport->SetWidthOverride(210.0f);
	SB_MinimapViewport->SetHeightOverride(210.0f);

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

	// Marcador central del jugador con punta direccional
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
			MinimapDynamicMaterial = UMaterialInstanceDynamic::Create(LoadedMat, this);
			if (MinimapDynamicMaterial)
			{
				if (ResolvedRenderTarget)
				{
					TArray<FMaterialParameterInfo> TexParams;
					TArray<FGuid> TexParamIds;
					MinimapDynamicMaterial->GetAllTextureParameterInfo(TexParams, TexParamIds);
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

	if (ResolvedRenderTarget)
	{
		IMG_Minimap->SetBrushResourceObject(ResolvedRenderTarget);
	}
}

void UValdrisMinimapWidget::EnsureCaptureActor()
{
	UWorld* World = GetWorld();
	if (!World || !ResolvedRenderTarget)
	{
		return;
	}

	if (ActiveCaptureActor.IsValid())
	{
		return;
	}

	// Reutilizar SceneCapture2D existente en el nivel si ya apunta a MapTarget_Render
	for (TActorIterator<ASceneCapture2D> It(World); It; ++It)
	{
		ASceneCapture2D* ExistingCapture = *It;
		if (IsValid(ExistingCapture) && ExistingCapture->GetCaptureComponent2D())
		{
			if (ExistingCapture->GetCaptureComponent2D()->TextureTarget == ResolvedRenderTarget)
			{
				ActiveCaptureActor = ExistingCapture;
				bOwnedCaptureActor = false;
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

	ASceneCapture2D* SpawnedCapture = World->SpawnActor<ASceneCapture2D>(ASceneCapture2D::StaticClass(), FVector(0.0f, 0.0f, MinimapCameraHeight), FRotator(-90.0f, 0.0f, 0.0f), SpawnParams);
	if (SpawnedCapture)
	{
		if (USceneCaptureComponent2D* CapComp = SpawnedCapture->GetCaptureComponent2D())
		{
			CapComp->TextureTarget = ResolvedRenderTarget;
			CapComp->ProjectionType = ECameraProjectionMode::Orthographic;
			CapComp->OrthoWidth = MinimapOrthoWidth;
			CapComp->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
			CapComp->bCaptureEveryFrame = false;
			CapComp->bCaptureOnMovement = false;
			CapComp->ShowFlags.SetFog(false);
			CapComp->ShowFlags.SetAtmosphere(false);
			CapComp->ShowFlags.SetMotionBlur(false);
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
	if (!CapComp)
	{
		return;
	}

	const bool bStaticLevelMap = CapActor->ActorHasTag(FName(TEXT("StaticMap")));
	const float EffectiveOrtho = bFullMapExpanded ? FMath::Clamp(MinimapOrthoWidth * 1.85f, 1800.0f, 25000.0f) : MinimapOrthoWidth;

	if (!bStaticLevelMap)
	{
		const FVector PlayerLoc = PlayerPawn->GetActorLocation();
		const float TargetYaw = bRotateWithPlayer ? PlayerPawn->GetActorRotation().Yaw : 0.0f;
		CapActor->SetActorLocationAndRotation(
			FVector(PlayerLoc.X, PlayerLoc.Y, PlayerLoc.Z + MinimapCameraHeight),
			FRotator(-90.0f, TargetYaw, 0.0f)
		);
		CapComp->ProjectionType = ECameraProjectionMode::Orthographic;
		CapComp->OrthoWidth = EffectiveOrtho;
	}

	if (bForceCapture && !CapComp->bCaptureEveryFrame)
	{
		CapComp->CaptureScene();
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

		const FVector2D FromCenter(U - 0.5f, V - 0.5f);
		if (FromCenter.Size() > 0.44f)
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
	const float ViewportDim = bFullMapExpanded ? 520.0f : 210.0f;
	if (SB_MinimapViewport)
	{
		SB_MinimapViewport->SetWidthOverride(ViewportDim);
		SB_MinimapViewport->SetHeightOverride(ViewportDim);
	}

	// Reubicar en pantalla si esta montado en Canvas (propio o de UValdrisHUDWidget)
	UCanvasPanelSlot* TargetCanvasSlot = nullptr;
	if (UCanvasPanelSlot* OwnSlot = Cast<UCanvasPanelSlot>(this->Slot))
	{
		TargetCanvasSlot = OwnSlot;
	}
	else if (BRD_MinimapContainer)
	{
		TargetCanvasSlot = Cast<UCanvasPanelSlot>(BRD_MinimapContainer->Slot);
	}

	if (TargetCanvasSlot)
	{
		if (bFullMapExpanded)
		{
			TargetCanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			TargetCanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			TargetCanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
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
		TimeUntilNextCapture = FMath::Max(0.016f, CaptureIntervalSeconds);
	}

	UpdateCaptureTransform(PlayerPawn, bShouldCapture);
	UpdateEntityMarkers(PlayerPawn);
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

	RefreshFromInventory();
}

void UValdrisHUDWidget::NativeDestruct()
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
		BoundInventory->OnProgressionChanged.RemoveDynamic(this, &UValdrisHUDWidget::RefreshFromInventory);
	}
	Super::NativeDestruct();
}

void UValdrisHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (BoundInventory.IsValid() && TXT_VialBeltSummary)
	{
		const float Cooldown = BoundInventory->GetSharedVialCooldownRemaining();
		if (Cooldown > 0.0f)
		{
			const TArray<FValdrisGearItemData>& Vials = BoundInventory->GetVialBelt();
			TXT_VialBeltSummary->SetText(FText::FromString(FString::Printf(
				TEXT("[1]%d  [2]%d  [3]%d  [4]%d  |  CD %.1fs"),
				Vials.IsValidIndex(0) ? Vials[0].Charges : 0,
				Vials.IsValidIndex(1) ? Vials[1].Charges : 0,
				Vials.IsValidIndex(2) ? Vials[2].Charges : 0,
				Vials.IsValidIndex(3) ? Vials[3].Charges : 0,
				Cooldown
			)));
		}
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

	// Top-Left: Alerta PvP (25m / 70m / 120m / Global)
	TXT_PvPAlert = MakeText(TEXT("TXT_PvPAlert"), GoldText, 12);
	UBorder* AlertFrame = WrapForgedFrame(TEXT("BRD_PvPAlertTrim"), TEXT("BRD_PvPAlert"), TXT_PvPAlert, FMargin(12.0f, 7.0f), BronzeTrim);
	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(AlertFrame))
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
		CanvasSlot->SetSize(FVector2D(440.0f, 150.0f));
	}

	// Top-Right: Minimapa tactico en vivo (/Game/Map_Mat + /Game/MapTarget_Render)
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

	VitalsBox->AddChild(TXT_HealthValue);
	VitalsBox->AddChild(PB_Health);
	VitalsBox->AddChild(TXT_EtherValue);
	VitalsBox->AddChild(PB_Ether);
	VitalsBox->AddChild(TXT_WeaponSlotPrimary);
	VitalsBox->AddChild(TXT_WeaponSlotSecondary);
	VitalsBox->AddChild(TXT_ShieldSlot);

	UBorder* VitalsFrame = WrapForgedFrame(TEXT("BRD_VitalsTrim"), TEXT("BRD_Vitals"), VitalsBox, FMargin(14.0f, 10.0f), BronzeTrim);
	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(VitalsFrame))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(24.0f, -20.0f));
		CanvasSlot->SetSize(FVector2D(340.0f, 185.0f));
	}

	// Bottom-Right: Belt 1-4 y 3 Ether Seals
	UVerticalBox* BeltBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_Belt"));
	TXT_VialBeltSummary = MakeText(TEXT("TXT_VialBeltSummary"), BoneText, 12);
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
	const float MaxHP = UValdrisFormulaLibrary::CalculateMaxHP(Lv);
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
			TEXT("[1]%d  [2]%d  [3]%d  [4]%d"),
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
