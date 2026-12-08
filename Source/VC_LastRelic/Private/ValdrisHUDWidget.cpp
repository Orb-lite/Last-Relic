#include "ValdrisHUDWidget.h"
#include "ValdrisInventoryComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UValdrisHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureFallbackWidgetTree();
}

void UValdrisHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureFallbackWidgetTree();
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
				TEXT("[1]%d [2]%d [3]%d [4]%d | CD %.1fs"),
				Vials.IsValidIndex(0) ? Vials[0].Charges : 0,
				Vials.IsValidIndex(1) ? Vials[1].Charges : 0,
				Vials.IsValidIndex(2) ? Vials[2].Charges : 0,
				Vials.IsValidIndex(3) ? Vials[3].Charges : 0,
				Cooldown
			)));
		}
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
		FSlateFontInfo FontInfo = Txt->Font;
		FontInfo.Size = Size;
		Txt->SetFont(FontInfo);
		return Txt;
	};

	const FLinearColor IronBg(0.043f, 0.051f, 0.071f, 0.88f);
	const FLinearColor Parchment(0.847f, 0.800f, 0.722f, 1.0f);
	const FLinearColor MutedGold(0.722f, 0.576f, 0.290f, 1.0f);

	// Top-Left: Alerta PvP
	UBorder* AlertBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_PvPAlert"));
	AlertBorder->SetBrushColor(IronBg);
	AlertBorder->SetPadding(FMargin(10.0f, 6.0f));
	TXT_PvPAlert = MakeText(TEXT("TXT_PvPAlert"), MutedGold, 12);
	AlertBorder->SetContent(TXT_PvPAlert);
	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(AlertBorder))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(24.0f, 20.0f));
		CanvasSlot->SetAutoSize(true);
	}

	// Top-Center: Acto, Supervivientes, Respawn y Boss
	UVerticalBox* TopCenterBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_TopCenter"));
	UBorder* ActBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_ActStatus"));
	ActBorder->SetBrushColor(IronBg);
	ActBorder->SetPadding(FMargin(14.0f, 8.0f));
	UVerticalBox* ActInner = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_ActInner"));
	TXT_ActAndTime = MakeText(TEXT("TXT_ActAndTime"), Parchment, 13);
	TXT_SurvivorsCount = MakeText(TEXT("TXT_SurvivorsCount"), Parchment, 11);
	TXT_RespawnStatus = MakeText(TEXT("TXT_RespawnStatus"), MutedGold, 11);
	ActInner->AddChild(TXT_ActAndTime);
	ActInner->AddChild(TXT_SurvivorsCount);
	ActInner->AddChild(TXT_RespawnStatus);
	ActBorder->SetContent(ActInner);
	TopCenterBox->AddChild(ActBorder);

	BRD_BossBarContainer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_BossBarContainer"));
	BRD_BossBarContainer->SetBrushColor(IronBg);
	BRD_BossBarContainer->SetPadding(FMargin(12.0f, 6.0f));
	BRD_BossBarContainer->SetVisibility(ESlateVisibility::Collapsed);
	UVerticalBox* BossInner = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_BossInner"));
	TXT_BossName = MakeText(TEXT("TXT_BossName"), MutedGold, 13);
	PB_BossHealth = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("PB_BossHealth"));
	PB_BossHealth->SetFillColorAndOpacity(FLinearColor(0.65f, 0.12f, 0.16f, 1.0f));
	BossInner->AddChild(TXT_BossName);
	BossInner->AddChild(PB_BossHealth);
	BRD_BossBarContainer->SetContent(BossInner);
	TopCenterBox->AddChild(BRD_BossBarContainer);

	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(TopCenterBox))
	{
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(0.0f, 20.0f));
		CanvasSlot->SetSize(FVector2D(420.0f, 140.0f));
	}

	// Bottom-Left: HP, Ether, Armas y Escudo
	UBorder* VitalsBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_Vitals"));
	VitalsBorder->SetBrushColor(IronBg);
	VitalsBorder->SetPadding(FMargin(14.0f, 10.0f));
	UVerticalBox* VitalsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_Vitals"));

	TXT_HealthValue = MakeText(TEXT("TXT_HealthValue"), Parchment, 12);
	PB_Health = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("PB_Health"));
	PB_Health->SetFillColorAndOpacity(FLinearColor(0.75f, 0.15f, 0.15f, 1.0f));

	TXT_EtherValue = MakeText(TEXT("TXT_EtherValue"), Parchment, 12);
	PB_Ether = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("PB_Ether"));
	PB_Ether->SetFillColorAndOpacity(FLinearColor(0.22f, 0.68f, 0.92f, 1.0f));

	TXT_WeaponSlotPrimary = MakeText(TEXT("TXT_WeaponSlotPrimary"), MutedGold, 11);
	TXT_WeaponSlotSecondary = MakeText(TEXT("TXT_WeaponSlotSecondary"), Parchment, 11);
	TXT_ShieldSlot = MakeText(TEXT("TXT_ShieldSlot"), Parchment, 11);

	VitalsBox->AddChild(TXT_HealthValue);
	VitalsBox->AddChild(PB_Health);
	VitalsBox->AddChild(TXT_EtherValue);
	VitalsBox->AddChild(PB_Ether);
	VitalsBox->AddChild(TXT_WeaponSlotPrimary);
	VitalsBox->AddChild(TXT_WeaponSlotSecondary);
	VitalsBox->AddChild(TXT_ShieldSlot);
	VitalsBorder->SetContent(VitalsBox);

	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(VitalsBorder))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(24.0f, -20.0f));
		CanvasSlot->SetSize(FVector2D(320.0f, 175.0f));
	}

	// Bottom-Right: Belt 1-4 y 3 Ether Seals
	UBorder* BeltBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_Belt"));
	BeltBorder->SetBrushColor(IronBg);
	BeltBorder->SetPadding(FMargin(14.0f, 10.0f));
	UVerticalBox* BeltBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_Belt"));
	TXT_VialBeltSummary = MakeText(TEXT("TXT_VialBeltSummary"), Parchment, 12);
	TXT_EtherSealsSummary = MakeText(TEXT("TXT_EtherSealsSummary"), MutedGold, 11);
	BeltBox->AddChild(TXT_VialBeltSummary);
	BeltBox->AddChild(TXT_EtherSealsSummary);
	BeltBorder->SetContent(BeltBox);

	if (UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(BeltBorder))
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
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.22f, 0.22f, 1.0f)));
		}
		else if (Status.CurrentAct == EValdrisMatchAct::ActIV_BlackBell || Status.CurrentAct == EValdrisMatchAct::ActV_Judgment)
		{
			TXT_RespawnStatus->SetText(FText::FromString(TEXT("BLACK BELL ACTIVE · NO RESPAWN")));
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.22f, 0.22f, 1.0f)));
		}
		else if (bCanRespawn)
		{
			TXT_RespawnStatus->SetText(FText::FromString(FString::Printf(TEXT("OATH RESPAWN: 60s ON (%d Allies)"), Status.LivingSquadAllies)));
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.58f, 0.29f, 1.0f)));
		}
		else
		{
			TXT_RespawnStatus->SetText(FText::FromString(TEXT("SQUAD WIPED · NO RESPAWN")));
			TXT_RespawnStatus->SetColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.22f, 0.22f, 1.0f)));
		}
	}

	if (TXT_PvPAlert)
	{
		TXT_PvPAlert->SetText(FormatPvPAlert(Status.PvPAlert));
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
		TXT_ShieldCanvasSlot->SetText(FText::FromString(FString::Printf(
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
	case EValdrisMatchAct::ActIII_Siege:		return FText::FromString(TEXT("ACT III · THE SIEGE"));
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
