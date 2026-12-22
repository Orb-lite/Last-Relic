#include "ValdrisInventoryWidget.h"
#include "ValdrisInventoryComponent.h"
#include "ValdrisUIArt.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "GameFramework/PlayerController.h"

void UValdrisInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureFallbackWidgetTree();
}

void UValdrisInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureFallbackWidgetTree();
	ApplyButtonArtStyles();

	if (BTN_TabLoadout)
	{
		BTN_TabLoadout->OnClicked.RemoveDynamic(this, &UValdrisInventoryWidget::HandleLoadoutTabClicked);
		BTN_TabLoadout->OnClicked.AddDynamic(this, &UValdrisInventoryWidget::HandleLoadoutTabClicked);
	}
	if (BTN_TabTransmog)
	{
		BTN_TabTransmog->OnClicked.RemoveDynamic(this, &UValdrisInventoryWidget::HandleTransmogTabClicked);
		BTN_TabTransmog->OnClicked.AddDynamic(this, &UValdrisInventoryWidget::HandleTransmogTabClicked);
	}
	if (BTN_CloseInventory)
	{
		BTN_CloseInventory->OnClicked.RemoveDynamic(this, &UValdrisInventoryWidget::HandleCloseInventoryClicked);
		BTN_CloseInventory->OnClicked.AddDynamic(this, &UValdrisInventoryWidget::HandleCloseInventoryClicked);
	}
	if (BTN_EquipCandidate)
	{
		BTN_EquipCandidate->OnClicked.RemoveDynamic(this, &UValdrisInventoryWidget::HandleEquipCandidateClicked);
		BTN_EquipCandidate->OnClicked.AddDynamic(this, &UValdrisInventoryWidget::HandleEquipCandidateClicked);
	}
	if (BTN_ApplyTransmog)
	{
		BTN_ApplyTransmog->OnClicked.RemoveDynamic(this, &UValdrisInventoryWidget::HandleApplyTransmogClicked);
		BTN_ApplyTransmog->OnClicked.AddDynamic(this, &UValdrisInventoryWidget::HandleApplyTransmogClicked);
	}
	if (BTN_ClearTransmog)
	{
		BTN_ClearTransmog->OnClicked.RemoveDynamic(this, &UValdrisInventoryWidget::HandleClearTransmogClicked);
		BTN_ClearTransmog->OnClicked.AddDynamic(this, &UValdrisInventoryWidget::HandleClearTransmogClicked);
	}

	if (!bHasCandidateItem)
	{
		CachedCandidateItem.ItemId = FName(TEXT("Wep_ExecutionerGreatsword"));
		CachedCandidateItem.DisplayName = FText::FromString(TEXT("Executioner Greatsword"));
		CachedCandidateItem.LogicalSlot = EValdrisLogicalSlot::WeaponPrimary;
		CachedCandidateItem.Tier = EValdrisItemTier::RoyalVestige;
		CachedCandidateItem.AttackType = EValdrisAttackType::Sword;
		CachedCandidateItem.ElementalAffix = EValdrisElementAffix::Embers;
		CachedCandidateItem.WeaponAtk = 184.0f;
		CachedCandidateItem.ComboFactor = 1.15f;
		bHasCandidateItem = true;
	}

	RefreshAllPanels();
	InspectCandidateItem(CachedCandidateItem, 60.0f);
}

void UValdrisInventoryWidget::NativeDestruct()
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnTransmogChanged.RemoveDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnProgressionChanged.RemoveDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnMasteryParityTriggered.RemoveDynamic(this, &UValdrisInventoryWidget::HandleParityNotice);
	}
	Super::NativeDestruct();
}

void UValdrisInventoryWidget::ApplyButtonArtStyles()
{
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_TabLoadout, TEXT("T_Btn_ForgedSecondary"), true, 0.20f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_TabTransmog, TEXT("T_Btn_ForgedSecondary"), true, 0.20f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_CloseInventory, TEXT("T_Btn_BlackBellWarning"), true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_EquipCandidate, TEXT("T_Btn_SovereignPrimary"), true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_ApplyTransmog, TEXT("T_Btn_TransmogForge"), false, 0.15f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_ClearTransmog, TEXT("T_Btn_BlackBellWarning"), true, 0.22f);
}

void UValdrisInventoryWidget::EnsureFallbackWidgetTree()
{
	if (!WidgetTree || WidgetTree->RootWidget != nullptr)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("INV_RootCanvas"));
	WidgetTree->RootWidget = Root;

	auto MakeStyledText = [this](const TCHAR* Name, const FLinearColor& Color, int32 Size) -> UTextBlock*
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

	UBorder* OuterBronzeFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_OuterBronzeFrame"));
	OuterBronzeFrame->SetBrushColor(FValdrisStylePalette::AntiqueBronzeTrim());
	OuterBronzeFrame->SetPadding(FMargin(2.0f));

	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_MainFrame"));
	Frame->SetBrushColor(FValdrisStylePalette::CharredStoneBg());
	Frame->SetPadding(FMargin(22.0f));
	OuterBronzeFrame->SetContent(Frame);

	UVerticalBox* MainCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_MainCol"));

	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_HeaderRow"));
	UTextBlock* HeaderTitle = MakeStyledText(TEXT("TXT_InventoryHeader"), FValdrisStylePalette::BrushedGoldText(), 16);
	HeaderTitle->SetText(FText::FromString(TEXT("VALDRIS CHRONICLES · ARSENAL & RELICS")));
	if (UHorizontalBoxSlot* TitleSlot = HeaderRow->AddChildToHorizontalBox(HeaderTitle))
	{
		TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TitleSlot->SetVerticalAlignment(VAlign_Center);
	}

	BTN_CloseInventory = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_CloseInventory"));
	UTextBlock* CloseLabel = MakeStyledText(TEXT("TXT_BtnCloseInventory"), FValdrisStylePalette::ParchmentBone(), 11);
	CloseLabel->SetText(FText::FromString(TEXT("CLOSE [I]")));
	BTN_CloseInventory->SetContent(CloseLabel);
	if (UHorizontalBoxSlot* CloseSlot = HeaderRow->AddChildToHorizontalBox(BTN_CloseInventory))
	{
		CloseSlot->SetHorizontalAlignment(HAlign_Right);
		CloseSlot->SetVerticalAlignment(VAlign_Center);
	}
	MainCol->AddChild(HeaderRow);

	UHorizontalBox* TabBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_Tabs"));

	BTN_TabLoadout = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_TabLoadout"));
	UTextBlock* LoadoutLabel = MakeStyledText(TEXT("TXT_BtnLoadout"), FValdrisStylePalette::BrushedGoldText(), 12);
	LoadoutLabel->SetText(FText::FromString(TEXT("LOADOUT & STATS")));
	BTN_TabLoadout->SetContent(LoadoutLabel);

	BTN_TabTransmog = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_TabTransmog"));
	UTextBlock* TransmogLabel = MakeStyledText(TEXT("TXT_BtnTransmog"), FValdrisStylePalette::ParchmentBone(), 12);
	TransmogLabel->SetText(FText::FromString(TEXT("TRANSMOG & MASTERY")));
	BTN_TabTransmog->SetContent(TransmogLabel);

	if (UHorizontalBoxSlot* Tab1Slot = TabBar->AddChildToHorizontalBox(BTN_TabLoadout))
	{
		Tab1Slot->SetPadding(FMargin(0.0f, 8.0f, 10.0f, 10.0f));
	}
	if (UHorizontalBoxSlot* Tab2Slot = TabBar->AddChildToHorizontalBox(BTN_TabTransmog))
	{
		Tab2Slot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 10.0f));
	}
	MainCol->AddChild(TabBar);

	SW_MainPanels = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("SW_MainPanels"));

	// Tab 0: Logical Stats & Delta Comparator + Equip Action
	UHorizontalBox* LoadoutPanel = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_LoadoutPanel"));

	UBorder* LeftStatsCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_LeftStatsCard"));
	LeftStatsCard->SetBrushColor(FValdrisStylePalette::ForgedIronSurface());
	LeftStatsCard->SetPadding(FMargin(16.0f));
	TXT_LogicalLoadoutList = MakeStyledText(TEXT("TXT_LogicalLoadoutList"), FValdrisStylePalette::ParchmentBone(), 12);
	LeftStatsCard->SetContent(TXT_LogicalLoadoutList);

	UBorder* RightDeltaCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_RightDeltaCard"));
	RightDeltaCard->SetBrushColor(FValdrisStylePalette::ForgedIronSurface());
	RightDeltaCard->SetPadding(FMargin(16.0f));

	UVerticalBox* RightInspectorCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_RightInspectorCol"));
	TXT_TooltipDeltaComparison = MakeStyledText(TEXT("TXT_TooltipDeltaComparison"), FValdrisStylePalette::BrushedGoldText(), 12);
	if (UVerticalBoxSlot* DeltaTextSlot = RightInspectorCol->AddChildToVerticalBox(TXT_TooltipDeltaComparison))
	{
		DeltaTextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	BTN_EquipCandidate = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_EquipCandidate"));
	UTextBlock* EquipLabel = MakeStyledText(TEXT("TXT_BtnEquipCandidate"), FValdrisStylePalette::BrushedGoldText(), 12);
	EquipLabel->SetText(FText::FromString(TEXT("EQUIP GEAR")));
	BTN_EquipCandidate->SetContent(EquipLabel);
	if (UVerticalBoxSlot* EquipSlot = RightInspectorCol->AddChildToVerticalBox(BTN_EquipCandidate))
	{
		EquipSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));
		EquipSlot->SetHorizontalAlignment(HAlign_Left);
	}
	RightDeltaCard->SetContent(RightInspectorCol);

	if (UHorizontalBoxSlot* LeftSlot = LoadoutPanel->AddChildToHorizontalBox(LeftStatsCard))
	{
		LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LeftSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
	}
	if (UHorizontalBoxSlot* RightSlot = LoadoutPanel->AddChildToHorizontalBox(RightDeltaCard))
	{
		RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		RightSlot->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f));
	}

	// Tab 1: Transmog (Cosmetics only) & 3 Mastery Axes + Transmog Action Buttons
	UVerticalBox* TransmogPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_TransmogPanel"));
	TXT_TransmogSkinList = MakeStyledText(TEXT("TXT_TransmogSkinList"), FValdrisStylePalette::ParchmentBone(), 12);
	TXT_ThreeAxesProgression = MakeStyledText(TEXT("TXT_ThreeAxesProgression"), FValdrisStylePalette::BrushedGoldText(), 12);
	TXT_ParityBracketNotice = MakeStyledText(TEXT("TXT_ParityBracketNotice"), FValdrisStylePalette::MoltenEmberAccent(), 11);
	TransmogPanel->AddChild(TXT_TransmogSkinList);
	TransmogPanel->AddChild(TXT_ThreeAxesProgression);
	TransmogPanel->AddChild(TXT_ParityBracketNotice);

	UHorizontalBox* TransmogBtnRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_TransmogActions"));
	USizeBox* TransmogIconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SB_ApplyTransmog"));
	TransmogIconBox->SetWidthOverride(56.0f);
	TransmogIconBox->SetHeightOverride(56.0f);
	BTN_ApplyTransmog = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_ApplyTransmog"));
	BTN_ApplyTransmog->SetToolTipText(FText::FromString(TEXT("Apply Obsidian Sovereign Blade Transmog Skin (0 Stat Impact)")));
	TransmogIconBox->SetContent(BTN_ApplyTransmog);

	BTN_ClearTransmog = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_ClearTransmog"));
	UTextBlock* ClearSkinLabel = MakeStyledText(TEXT("TXT_BtnClearTransmog"), FValdrisStylePalette::ParchmentBone(), 11);
	ClearSkinLabel->SetText(FText::FromString(TEXT("RESTORE DEFAULT MESH")));
	BTN_ClearTransmog->SetContent(ClearSkinLabel);

	if (UHorizontalBoxSlot* ApplySlot = TransmogBtnRow->AddChildToHorizontalBox(TransmogIconBox))
	{
		ApplySlot->SetPadding(FMargin(0.0f, 14.0f, 12.0f, 0.0f));
		ApplySlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* ClearSlot = TransmogBtnRow->AddChildToHorizontalBox(BTN_ClearTransmog))
	{
		ClearSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));
		ClearSlot->SetVerticalAlignment(VAlign_Center);
	}
	TransmogPanel->AddChild(TransmogBtnRow);

	SW_MainPanels->AddChild(LoadoutPanel);
	SW_MainPanels->AddChild(TransmogPanel);
	if (UVerticalBoxSlot* SwitchSlot = MainCol->AddChildToVerticalBox(SW_MainPanels))
	{
		SwitchSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	Frame->SetContent(MainCol);
	if (UCanvasPanelSlot* FrameSlot = Root->AddChildToCanvas(OuterBronzeFrame))
	{
		FrameSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		FrameSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		FrameSlot->SetSize(FVector2D(1020.0f, 640.0f));
	}
}

void UValdrisInventoryWidget::BindInventoryComponent(UValdrisInventoryComponent* InInventory)
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnTransmogChanged.RemoveDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnProgressionChanged.RemoveDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnMasteryParityTriggered.RemoveDynamic(this, &UValdrisInventoryWidget::HandleParityNotice);
	}

	BoundInventory = InInventory;
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.AddDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnTransmogChanged.AddDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnProgressionChanged.AddDynamic(this, &UValdrisInventoryWidget::RefreshAllPanels);
		BoundInventory->OnMasteryParityTriggered.AddDynamic(this, &UValdrisInventoryWidget::HandleParityNotice);
	}

	RefreshAllPanels();
}

void UValdrisInventoryWidget::SwitchToLoadoutTab()
{
	if (SW_MainPanels)
	{
		SW_MainPanels->SetActiveWidgetIndex(0);
	}
}

void UValdrisInventoryWidget::SwitchToTransmogTab()
{
	if (SW_MainPanels)
	{
		SW_MainPanels->SetActiveWidgetIndex(1);
	}
}

void UValdrisInventoryWidget::InspectCandidateItem(const FValdrisGearItemData& CandidateItem, float PreviewTargetArmor)
{
	CachedCandidateItem = CandidateItem;
	bHasCandidateItem = CandidateItem.IsValidItem();

	if (!BoundInventory.IsValid() || !TXT_TooltipDeltaComparison)
	{
		return;
	}

	const FValdrisMasterySnapshot& Prog = BoundInventory->GetMasterySnapshot();
	const float CurrentDmg = BoundInventory->GetCurrentNetDamagePreview(PreviewTargetArmor);
	const float CurrentEffArmor = BoundInventory->GetCurrentEffectiveArmor();

	float CandidateDmg = CurrentDmg;
	float CandidateEffArmor = CurrentEffArmor;

	if (CandidateItem.LogicalSlot == EValdrisLogicalSlot::WeaponPrimary || CandidateItem.LogicalSlot == EValdrisLogicalSlot::WeaponSecondary)
	{
		CandidateDmg = UValdrisFormulaLibrary::CalculateNetDamage(
			CandidateItem.WeaponAtk,
			Prog.ActiveWeaponMastery,
			Prog.GetAttackTypeLevel(CandidateItem.AttackType),
			Prog.GeneralLevel,
			CandidateItem.ComboFactor,
			PreviewTargetArmor
		);
	}
	else if (CandidateItem.LogicalSlot == EValdrisLogicalSlot::ShieldOffhand)
	{
		CandidateEffArmor = UValdrisFormulaLibrary::CalculateEffectiveArmor(
			BoundInventory->GetTotalArmorDef(),
			CandidateItem.ShieldDef,
			Prog.DefenseLevel
		);
	}
	else if (CandidateItem.LogicalSlot == EValdrisLogicalSlot::EtherSeal)
	{
		const float SpellPow = UValdrisFormulaLibrary::CalculateSpellPower(
			CandidateItem.SpellBasePower,
			Prog.MagicLevel,
			Prog.GeneralLevel,
			PreviewTargetArmor
		);
		TXT_TooltipDeltaComparison->SetText(FText::FromString(FString::Printf(
			TEXT("%s\nSpell_Power Preview: %.1f (vs %.0f Armor)\n* Cosmetics never alter combat stats."),
			*CandidateItem.DisplayName.ToString(),
			SpellPow,
			PreviewTargetArmor
		)));
		return;
	}

	const float DmgDelta = CandidateDmg - CurrentDmg;
	const float ArmorDelta = CandidateEffArmor - CurrentEffArmor;
	const float Mitig = UValdrisFormulaLibrary::CalculateArmorMitigation(CandidateEffArmor) * 100.0f;

	TXT_TooltipDeltaComparison->SetText(FText::FromString(FString::Printf(
		TEXT("%s\nNet_Dmg: %.1f (%+.1f)\nEffective_Armor: %.1f (%+.1f) | Mitig: %.1f%%\n* Transmog skins stay strictly decoupled."),
		*CandidateItem.DisplayName.ToString(),
		CandidateDmg, DmgDelta,
		CandidateEffArmor, ArmorDelta,
		Mitig
	)));
}

void UValdrisInventoryWidget::RefreshAllPanels()
{
	if (!BoundInventory.IsValid())
	{
		return;
	}

	const FValdrisMasterySnapshot& Prog = BoundInventory->GetMasterySnapshot();
	const float EffArmor = BoundInventory->GetCurrentEffectiveArmor();
	const float MitigPct = UValdrisFormulaLibrary::CalculateArmorMitigation(EffArmor) * 100.0f;

	if (TXT_LogicalLoadoutList)
	{
		const FValdrisGearItemData ActiveWep = BoundInventory->GetActiveWeapon();
		const FValdrisGearItemData Shield = BoundInventory->GetEquippedShield();
		const float RoyalCap = UValdrisFormulaLibrary::GetRoyalVestigeDropCap(Prog) * 100.0f;
		TXT_LogicalLoadoutList->SetText(FText::FromString(FString::Printf(
			TEXT("EQUIPPED LOADOUT\nActive Weapon: %s (Atk %.0f)\nShield: %s (Def %.0f)\nArmor Def Sum: %.0f | Effective_Armor: %.1f (%.1f%% Mitig)\nRoyal Vestige Drop Cap: %.0f%%"),
			ActiveWep.IsValidItem() ? *ActiveWep.DisplayName.ToString() : TEXT("None"),
			ActiveWep.WeaponAtk,
			Shield.IsValidItem() ? *Shield.DisplayName.ToString() : TEXT("None"),
			Shield.ShieldDef,
			BoundInventory->GetTotalArmorDef(),
			EffArmor,
			MitigPct,
			RoyalCap
		)));
	}

	if (TXT_TransmogSkinList)
	{
		const FValdrisTransmogSkinData WeaponSkin = BoundInventory->GetTransmogForSlot(EValdrisLogicalSlot::WeaponPrimary);
		const FValdrisTransmogSkinData CuirassSkin = BoundInventory->GetTransmogForSlot(EValdrisLogicalSlot::Cuirass);
		TXT_TransmogSkinList->SetText(FText::FromString(FString::Printf(
			TEXT("TRANSMOG SLOTS (COSMETIC ONLY · 90 EPISODE I SKINS)\nWeapon Skin: %s\nCuirass Skin: %s\nNotice: Skins change Mesh/Material/VFX only; zero impact on Net_Dmg, Armor or Frames."),
			WeaponSkin.IsValidSkin() ? *WeaponSkin.DisplayName.ToString() : TEXT("Default Logical Mesh"),
			CuirassSkin.IsValidSkin() ? *CuirassSkin.DisplayName.ToString() : TEXT("Default Logical Mesh")
		)));
	}

	if (TXT_ThreeAxesProgression)
	{
		TXT_ThreeAxesProgression->SetText(FText::FromString(FString::Printf(
			TEXT("THREE PROGRESSION AXES\n1) Attack Type Lv -> Sword:%d | Club:%d | Axe:%d | Distance:%d | Magic:%d\n2) Defense Lv -> %d\n3) Weapon Mastery -> %.0f%% | MM_Index: %d"),
			Prog.SwordLevel, Prog.ClubLevel, Prog.AxeLevel, Prog.DistanceLevel, Prog.MagicLevel,
			Prog.DefenseLevel,
			Prog.ActiveWeaponMastery * 100.0f,
			Prog.MMIndex
		)));
	}

	if (TXT_ParityBracketNotice)
	{
		TXT_ParityBracketNotice->SetText(FText::FromString(TEXT(
			"PARITY NOTICE: Reaching 100% Weapon Mastery (organic or via skin) updates MM_Index and matches into equivalent brackets."
		)));
	}
}

void UValdrisInventoryWidget::HandleLoadoutTabClicked()
{
	SwitchToLoadoutTab();
}

void UValdrisInventoryWidget::HandleTransmogTabClicked()
{
	SwitchToTransmogTab();
}

void UValdrisInventoryWidget::HandleCloseInventoryClicked()
{
	RemoveFromParent();
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly GameOnly;
		PC->SetInputMode(GameOnly);
	}
}

void UValdrisInventoryWidget::HandleEquipCandidateClicked()
{
	if (BoundInventory.IsValid() && bHasCandidateItem)
	{
		if (!BoundInventory->EquipItemFromBackpack(CachedCandidateItem.ItemId, 0))
		{
			BoundInventory->EquipGearItem(CachedCandidateItem, 0);
		}
		RefreshAllPanels();
		InspectCandidateItem(CachedCandidateItem, 60.0f);
	}
}

void UValdrisInventoryWidget::HandleApplyTransmogClicked()
{
	if (!BoundInventory.IsValid())
	{
		return;
	}

	const TArray<FValdrisTransmogSkinData>& Unlocked = BoundInventory->GetUnlockedSkins();
	if (Unlocked.Num() > 0)
	{
		BoundInventory->ApplyTransmogSkin(Unlocked[0]);
	}
	else
	{
		FValdrisTransmogSkinData SovereignSkin;
		SovereignSkin.SkinId = FName(TEXT("Skin_ObsidianSovereign"));
		SovereignSkin.DisplayName = FText::FromString(TEXT("Obsidian Sovereign Blade"));
		SovereignSkin.TargetSlot = EValdrisLogicalSlot::WeaponPrimary;
		BoundInventory->ApplyTransmogSkin(SovereignSkin);
	}
	RefreshAllPanels();
}

void UValdrisInventoryWidget::HandleClearTransmogClicked()
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->ClearTransmogSkin(EValdrisLogicalSlot::WeaponPrimary);
		BoundInventory->ClearTransmogSkin(EValdrisLogicalSlot::Cuirass);
		RefreshAllPanels();
	}
}

void UValdrisInventoryWidget::HandleParityNotice(int32 NewMMIndex)
{
	if (TXT_ParityBracketNotice)
	{
		TXT_ParityBracketNotice->SetText(FText::FromString(FString::Printf(
			TEXT("100%% WEAPON MASTERY REACHED · MM_Index updated to %d (Matched into equivalent bracket)."),
			NewMMIndex
		)));
	}
}
