#include "ValdrisCoronationWidget.h"
#include "ValdrisUIArt.h"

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
#include "GameFramework/PlayerController.h"

void UValdrisCoronationWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureFallbackWidgetTree();
}

void UValdrisCoronationWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureFallbackWidgetTree();
	ApplyButtonArtStyles();

	if (BTN_ClaimVictoryEXP)
	{
		BTN_ClaimVictoryEXP->OnClicked.RemoveDynamic(this, &UValdrisCoronationWidget::HandleClaimVictoryClicked);
		BTN_ClaimVictoryEXP->OnClicked.AddDynamic(this, &UValdrisCoronationWidget::HandleClaimVictoryClicked);
	}
	if (BTN_ReturnToCitadel)
	{
		BTN_ReturnToCitadel->OnClicked.RemoveDynamic(this, &UValdrisCoronationWidget::HandleReturnToCitadelClicked);
		BTN_ReturnToCitadel->OnClicked.AddDynamic(this, &UValdrisCoronationWidget::HandleReturnToCitadelClicked);
	}
	if (BTN_ReenterBlackBell)
	{
		BTN_ReenterBlackBell->OnClicked.RemoveDynamic(this, &UValdrisCoronationWidget::HandleReenterBlackBellClicked);
		BTN_ReenterBlackBell->OnClicked.AddDynamic(this, &UValdrisCoronationWidget::HandleReenterBlackBellClicked);
	}
}

void UValdrisCoronationWidget::ApplyButtonArtStyles()
{
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_ClaimVictoryEXP, TEXT("T_Btn_SovereignPrimary"), true, 0.22f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_ReturnToCitadel, TEXT("T_Btn_ForgedSecondary"), true, 0.20f);
	FValdrisUIArt::ApplyButtonTextureStyle(BTN_ReenterBlackBell, TEXT("T_Btn_BlackBellWarning"), true, 0.22f);
}

void UValdrisCoronationWidget::EnsureFallbackWidgetTree()
{
	if (!WidgetTree || WidgetTree->RootWidget != nullptr)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("COR_RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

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

	UBorder* OuterBronze = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_CoronationBronze"));
	OuterBronze->SetBrushColor(FValdrisStylePalette::AntiqueBronzeTrim());
	OuterBronze->SetPadding(FMargin(2.5f));

	UBorder* InnerStone = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BRD_CoronationStone"));
	InnerStone->SetBrushColor(FValdrisStylePalette::CharredStoneBg());
	InnerStone->SetPadding(FMargin(28.0f));
	OuterBronze->SetContent(InnerStone);

	UVerticalBox* LayoutCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_CoronationLayout"));

	TXT_CoronationHeadline = MakeStyledText(TEXT("TXT_CoronationHeadline"), FValdrisStylePalette::BrushedGoldText(), 20);
	TXT_CoronationHeadline->SetText(FText::FromString(TEXT("VALDRIS CHRONICLES · ACT V CORONATION")));

	TXT_KingHighlight = MakeStyledText(TEXT("TXT_KingHighlight"), FValdrisStylePalette::MoltenEmberAccent(), 14);
	TXT_KingHighlight->SetText(FText::FromString(TEXT("#1 KING · +35% VICTORY EXP")));

	VB_SquadTableRows = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VB_SquadTableRows"));

	LayoutCol->AddChild(TXT_CoronationHeadline);
	LayoutCol->AddChild(TXT_KingHighlight);
	if (UVerticalBoxSlot* TableSlot = LayoutCol->AddChildToVerticalBox(VB_SquadTableRows))
	{
		TableSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TableSlot->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 16.0f));
	}

	UHorizontalBox* ActionsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HB_CoronationActions"));

	BTN_ClaimVictoryEXP = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_ClaimVictoryEXP"));
	UTextBlock* ClaimLabel = MakeStyledText(TEXT("TXT_BtnClaimVictoryEXP"), FValdrisStylePalette::BrushedGoldText(), 12);
	ClaimLabel->SetText(FText::FromString(TEXT("CLAIM VICTORY EXP")));
	BTN_ClaimVictoryEXP->SetContent(ClaimLabel);

	BTN_ReturnToCitadel = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_ReturnToCitadel"));
	UTextBlock* ReturnLabel = MakeStyledText(TEXT("TXT_BtnReturnToCitadel"), FValdrisStylePalette::ParchmentBone(), 12);
	ReturnLabel->SetText(FText::FromString(TEXT("RETURN TO CITADEL")));
	BTN_ReturnToCitadel->SetContent(ReturnLabel);

	BTN_ReenterBlackBell = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_ReenterBlackBell"));
	UTextBlock* ReenterLabel = MakeStyledText(TEXT("TXT_BtnReenterBlackBell"), FValdrisStylePalette::ParchmentBone(), 12);
	ReenterLabel->SetText(FText::FromString(TEXT("RE-ENTER BLACK BELL")));
	BTN_ReenterBlackBell->SetContent(ReenterLabel);

	if (UHorizontalBoxSlot* ClaimSlot = ActionsRow->AddChildToHorizontalBox(BTN_ClaimVictoryEXP))
	{
		ClaimSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	}
	if (UHorizontalBoxSlot* ReturnSlot = ActionsRow->AddChildToHorizontalBox(BTN_ReturnToCitadel))
	{
		ReturnSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	}
	ActionsRow->AddChildToHorizontalBox(BTN_ReenterBlackBell);

	LayoutCol->AddChild(ActionsRow);
	InnerStone->SetContent(LayoutCol);

	if (UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(OuterBronze))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PanelSlot->SetSize(FVector2D(900.0f, 560.0f));
	}
}

void UValdrisCoronationWidget::PopulateSquadResults(const TArray<FValdrisCoronationEntry>& SquadEntries)
{
	EnsureFallbackWidgetTree();
	if (!VB_SquadTableRows || !WidgetTree)
	{
		return;
	}

	VB_SquadTableRows->ClearChildren();

	TArray<FValdrisCoronationEntry> Sorted = SquadEntries;
	Sorted.Sort([](const FValdrisCoronationEntry& A, const FValdrisCoronationEntry& B)
	{
		const int32 ScoreA = UValdrisFormulaLibrary::CalculateSquadScore(A.Kills, A.Assists, A.TeamHealingHP);
		const int32 ScoreB = UValdrisFormulaLibrary::CalculateSquadScore(B.Kills, B.Assists, B.TeamHealingHP);
		return ScoreA > ScoreB;
	});

	for (int32 i = 0; i < Sorted.Num(); ++i)
	{
		FValdrisCoronationEntry Entry = Sorted[i];
		if (i == 0) Entry.Rank = EValdrisCoronationRank::King;
		else if (i == 1) Entry.Rank = EValdrisCoronationRank::Captain;
		else if (i == 2) Entry.Rank = EValdrisCoronationRank::Colonel;
		else Entry.Rank = EValdrisCoronationRank::Sergeant;

		const int32 Score = UValdrisFormulaLibrary::CalculateSquadScore(Entry.Kills, Entry.Assists, Entry.TeamHealingHP);
		const int32 BonusPct = FMath::RoundToInt(UValdrisFormulaLibrary::GetCoronationExpBonusMultiplier(Entry.Rank) * 100.0f);

		if (i == 0 && TXT_KingHighlight)
		{
			TXT_KingHighlight->SetText(FText::FromString(FString::Printf(
				TEXT("#1 KING: %s · Squad Score %d (+%d%% Victory EXP)"),
				*Entry.PlayerName.ToString(),
				Score,
				BonusPct
			)));
		}

		UTextBlock* RowText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		RowText->SetColorAndOpacity(FSlateColor(i == 0 ? FValdrisStylePalette::BrushedGoldText() : FValdrisStylePalette::ParchmentBone()));
		RowText->SetShadowOffset(FVector2D(1.5f, 1.5f));
		RowText->SetShadowColorAndOpacity(FValdrisStylePalette::EngravedShadow());
		FSlateFontInfo FontInfo = RowText->Font;
		FontInfo.Size = 13;
		RowText->SetFont(FontInfo);
		RowText->SetText(FText::FromString(FString::Printf(
			TEXT("%s  |  %s  |  K:%d  A:%d  Heal:%.0f HP  |  Score: %d  |  +%d%% EXP"),
			*FormatRankTitle(Entry.Rank).ToString(),
			*Entry.PlayerName.ToString(),
			Entry.Kills,
			Entry.Assists,
			Entry.TeamHealingHP,
			Score,
			BonusPct
		)));

		UBorder* RowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		RowBorder->SetBrushColor(FValdrisStylePalette::ForgedIronSurface());
		RowBorder->SetPadding(FMargin(12.0f, 8.0f));
		RowBorder->SetContent(RowText);

		if (UVerticalBoxSlot* RowSlot = VB_SquadTableRows->AddChildToVerticalBox(RowBorder))
		{
			RowSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
		}
	}
}

FText UValdrisCoronationWidget::FormatRankTitle(EValdrisCoronationRank Rank) const
{
	switch (Rank)
	{
	case EValdrisCoronationRank::King:		return FText::FromString(TEXT("#1 KING"));
	case EValdrisCoronationRank::Captain:	return FText::FromString(TEXT("#2 CAPTAIN"));
	case EValdrisCoronationRank::Colonel:	return FText::FromString(TEXT("#3 COLONEL"));
	case EValdrisCoronationRank::Sergeant:
	default:								return FText::FromString(TEXT("#4 SERGEANT"));
	}
}

void UValdrisCoronationWidget::HandleClaimVictoryClicked()
{
	if (TXT_KingHighlight)
	{
		TXT_KingHighlight->SetText(FText::FromString(TEXT("VICTORY EXP CLAIMED · CORONATION RECORD SAVED")));
	}
	OnClaimVictoryEXPClicked.Broadcast();
}

void UValdrisCoronationWidget::HandleReturnToCitadelClicked()
{
	OnReturnToCitadelClicked.Broadcast();
	RemoveFromParent();
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly GameOnly;
		PC->SetInputMode(GameOnly);
	}
}

void UValdrisCoronationWidget::HandleReenterBlackBellClicked()
{
	OnReenterBlackBellClicked.Broadcast();
	RemoveFromParent();
}
