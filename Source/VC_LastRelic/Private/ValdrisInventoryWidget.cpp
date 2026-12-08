#include "ValdrisInventoryWidget.h"
#include "ValdrisInventoryComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"

void UValdrisInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureFallbackWidgetTree();
}

void UValdrisInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureFallbackWidgetTree();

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

	RefreshAllPanels();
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

	// Marco exterior bronce envejecido + interior piedra carbonizada (estilo emblema Valdris)
	UBorder* OuterBronzeFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_OuterBronzeFrame"));
	OuterBronzeFrame->SetBrushColor(FValdrisStylePalette::AntiqueBronzeTrim());
	OuterBronzeFrame->SetPadding(FMargin(2.0f));

	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_MainFrame"));
	Frame->SetBrushColor(FValdrisStylePalette::CharredStoneBg());
	Frame->SetPadding(FMargin(22.0f));
	OuterBronzeFrame->SetContent(Frame);

	UVerticalBox* MainCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_MainCol"));

	UTextBlock* HeaderTitle = MakeStyledText(TEXT("TXT_InventoryHeader"), FValdrisStylePalette::BrushedGoldText(), 16);
	HeaderTitle->SetText(FText::FromString(TEXT("VALDRIS CHRONICLES · ARSENAL & RELICS")));
	MainCol->AddChild(HeaderTitle);

	UHorizontalBox* TabBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_Tabs"));

	BTN_TabLoadout = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_TabLoadout"));
	BTN_TabLoadout->SetBackgroundColor(FValdrisStylePalette::ForgedIronSurface());
	UTextBlock* LoadoutLabel = MakeStyledText(TEXT("TXT_BtnLoadout"), FValdrisStylePalette::BrushedGoldText(), 12);
	LoadoutLabel->SetText(FText::FromString(TEXT("LOADOUT & STATS")));
	BTN_TabLoadout->SetContent(LoadoutLabel);

	BTN_TabTransmog = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_TabTransmog"));
	BTN_TabTransmog->SetBackgroundColor(FValdrisStylePalette::ForgedIronSurface());
	UTextBlock* TransmogLabel = MakeStyledText(TEXT("TXT_BtnTransmog"), FValdrisStylePalette::ParchmentBone(), 12);
	TransmogLabel->SetText(FText::FromString(TEXT("TRANSMOG & MASTERY")));
	BTN_TabTransmog->SetContent(TransmogLabel);

	if (UHorizontalBoxSlot* Tab1Slot = TabBar->AddChildToHorizontalBox(BTN_TabLoadout))
	{
		Tab1Slot->SetPadding(FMargin(0.0f, 8.0f, 8.0f, 10.0f));
	}
	if (UHorizontalBoxSlot* Tab2Slot = TabBar->AddChildToHorizontalBox(BTN_TabTransmog))
	{
		Tab2Slot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 10.0f));
	}
	MainCol->AddChild(TabBar);

	SW_MainPanels = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("SW_MainPanels"));

	// Tab 0: Logical Stats & Delta Comparator
	UHorizontalBox* LoadoutPanel = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_LoadoutPanel"));

	UBorder* LeftStatsCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_LeftStatsCard"));
	LeftStatsCard->SetBrushColor(FValdrisStylePalette::ForgedIronSurface());
	LeftStatsCard->SetPadding(FMargin(16.0f));
	TXT_LogicalLoadoutList = MakeStyledText(TEXT("TXT_LogicalLoadoutList"), FValdrisStylePalette::ParchmentBone(), 12);
	LeftStatsCard->SetContent(TXT_LogicalLoadoutList);

	UBorder* RightDeltaCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_RightDeltaCard"));
	RightDeltaCard->SetBrushColor(FValdrisStylePalette::ForgedIronSurface());
	RightDeltaCard->SetPadding(FMargin(16.0f));
	TXT_TooltipDeltaComparison = MakeStyledText(TEXT("TXT_TooltipDeltaComparison"), FValdrisStylePalette::BrushedGoldText(), 12);
	RightDeltaCard->SetContent(TXT_TooltipDeltaComparison);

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

	// Tab 1: Transmog (Cosmetics only) & 3 Mastery Axes
	UVerticalBox* TransmogPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_TransmogPanel"));
	TXT_TransmogSkinList = MakeStyledText(TEXT("TXT_TransmogSkinList"), FValdrisStylePalette::ParchmentBone(), 12);
	TXT_ThreeAxesProgression = MakeStyledText(TEXT("TXT_ThreeAxesProgression"), FValdrisStylePalette::BrushedGoldText(), 12);
	TXT_ParityBracketNotice = MakeStyledText(TEXT("TXT_ParityBracketNotice"), FValdrisStylePalette::MoltenEmberAccent(), 11);
	TransmogPanel->AddChild(TXT_TransmogSkinList);
	TransmogPanel->AddChild(TXT_ThreeAxesProgression);
	TransmogPanel->AddChild(TXT_ParityBracketNotice);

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
			TEXT("LOGICAL LOADOUT (STATS ONLY)\nActive Weapon: %s (Atk %.0f)\nShield: %s (Def %.0f)\nArmor Def Sum: %.0f | Effective_Armor: %.1f (%.1f%% Mitig)\nRoyal Vestige Drop Cap: %.0f%%"),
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
