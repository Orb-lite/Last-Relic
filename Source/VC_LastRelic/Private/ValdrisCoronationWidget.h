#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ValdrisUITypes.h"
#include "ValdrisCoronationWidget.generated.h"

class UTextBlock;
class UVerticalBox;

UCLASS()
class VC_LASTRELIC_API UValdrisCoronationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Valdris|Coronation")
	void PopulateSquadResults(const TArray<FValdrisCoronationEntry>& SquadEntries);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_CoronationHeadline = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TXT_KingHighlight = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	UVerticalBox* VB_SquadTableRows = nullptr;

private:
	void EnsureFallbackWidgetTree();
	FText FormatRankTitle(EValdrisCoronationRank Rank) const;
};
