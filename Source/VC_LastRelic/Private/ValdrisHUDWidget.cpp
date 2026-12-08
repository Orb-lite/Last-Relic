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
