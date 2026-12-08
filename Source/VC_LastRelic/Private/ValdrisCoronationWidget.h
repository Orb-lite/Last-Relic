#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ValdrisUITypes.h"
#include "ValdrisCoronationWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnValdrisCoronationAction);

UCLASS()
class VC_LASTRELIC_API UValdrisCoronationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Valdris|Coronation")
	void PopulateSquadResults(const TArray<FValdrisCoronationEntry>& SquadEntries);

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Coronation")
	FOnValdrisCoronationAction OnClaimVictoryEXPClicked;

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Coronation")
	FOnValdrisCoronationAction OnReturnToCitadelClicked;

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Coronation")
	FOnValdrisCoronationAction OnReenterBlackBellClicked;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_CoronationHeadline = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_KingHighlight = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UVerticalBox* VB_SquadTableRows = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_ClaimVictoryEXP = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_ReturnToCitadel = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* BTN_ReenterBlackBell = nullptr;

private:
	void EnsureFallbackWidgetTree();
	void ApplyButtonArtStyles();
	FText FormatRankTitle(EValdrisCoronationRank Rank) const;

	UFUNCTION()
	void HandleClaimVictoryClicked();

	UFUNCTION()
	void HandleReturnToCitadelClicked();

	UFUNCTION()
	void HandleReenterBlackBellClicked();
};
