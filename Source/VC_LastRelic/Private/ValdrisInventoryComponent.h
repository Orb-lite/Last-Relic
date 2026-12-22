#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ValdrisUITypes.h"
#include "ValdrisInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnValdrisInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnValdrisVialCastStarted, int32, VialSlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnValdrisMasteryParityTriggered, int32, NewMMIndex);

UCLASS(ClassGroup = (Valdris), meta = (BlueprintSpawnableComponent))
class VC_LASTRELIC_API UValdrisInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UValdrisInventoryComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Events")
	FOnValdrisInventoryChanged OnInventoryChanged;

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Events")
	FOnValdrisInventoryChanged OnTransmogChanged;

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Events")
	FOnValdrisInventoryChanged OnProgressionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Events")
	FOnValdrisVialCastStarted OnVialCastStarted;

	UPROPERTY(BlueprintAssignable, Category = "Valdris|Events")
	FOnValdrisMasteryParityTriggered OnMasteryParityTriggered;

	// --- SLOTS LOGICOS (ESTADISTICAS) ---
	UFUNCTION(BlueprintCallable, Category = "Valdris|Inventory")
	void InitializeStarterWarriorLoadout();

	UFUNCTION(BlueprintCallable, Category = "Valdris|Inventory")

	bool EquipGearItem(const FValdrisGearItemData& ItemData, int32 TargetSubIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "Valdris|Inventory")
	bool EquipItemFromBackpack(FName ItemId, int32 TargetSubIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "Valdris|Inventory")
	bool QuickSwapWeapon();
	UFUNCTION(BlueprintCallable, Category = "Valdris|Inventory")
	bool UseVialSlot(int32 VialIndex);

	UFUNCTION(BlueprintCallable, Category = "Valdris|Inventory")
	bool EquipEtherSeal(const FValdrisGearItemData& SealData, int32 SealSlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Valdris|Inventory")
	void AddItemToBackpack(const FValdrisGearItemData& ItemData);

	// --- SLOTS COSMETICOS DESACOPLADOS (TRANSMOG) ---
	UFUNCTION(BlueprintCallable, Category = "Valdris|Transmog")
	void ApplyTransmogSkin(const FValdrisTransmogSkinData& SkinData);

	UFUNCTION(BlueprintCallable, Category = "Valdris|Transmog")
	void ClearTransmogSkin(EValdrisLogicalSlot TargetSlot);

	// --- PROGRESION Y PARIDAD ---
	UFUNCTION(BlueprintCallable, Category = "Valdris|Progression")
	void AddWeaponMasteryProgress(float DeltaNormalized, bool bFromSkinUnlock = false);

	// --- LECTORES PUROS PARA UI Y COMBATE ---
	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	FValdrisGearItemData GetActiveWeapon() const;

	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	const TArray<FValdrisGearItemData>& GetEquippedWeapons() const { return EquippedWeapons; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	const TArray<FValdrisGearItemData>& GetEquippedArmor() const { return EquippedArmor; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	FValdrisGearItemData GetEquippedShield() const { return EquippedShield; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	const TArray<FValdrisGearItemData>& GetVialBelt() const { return VialBelt; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	const TArray<FValdrisGearItemData>& GetEquippedEtherSeals() const { return EquippedEtherSeals; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	const TArray<FValdrisGearItemData>& GetBackpackItems() const { return BackpackItems; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Transmog")
	FValdrisTransmogSkinData GetTransmogForSlot(EValdrisLogicalSlot TargetSlot) const;

	UFUNCTION(BlueprintPure, Category = "Valdris|Transmog")
	const TArray<FValdrisTransmogSkinData>& GetUnlockedSkins() const { return UnlockedSkins; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Progression")
	const FValdrisMasterySnapshot& GetMasterySnapshot() const { return MasterySnapshot; }

	UFUNCTION(BlueprintPure, Category = "Valdris|Stats")
	float GetTotalArmorDef() const;

	UFUNCTION(BlueprintPure, Category = "Valdris|Stats")
	float GetCurrentEffectiveArmor() const;

	UFUNCTION(BlueprintPure, Category = "Valdris|Stats")
	float GetCurrentNetDamagePreview(float TargetEffectiveArmor) const;

	UFUNCTION(BlueprintPure, Category = "Valdris|Vials")
	float GetSharedVialCooldownRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Valdris|Inventory")
	int32 GetActiveWeaponIndex() const { return ActiveWeaponIndex; }

protected:
	/** 2 Quick-Swap Weapons */
	UPROPERTY(ReplicatedUsing = OnRep_InventoryState, VisibleAnywhere, Category = "Valdris|Logic")
	TArray<FValdrisGearItemData> EquippedWeapons;

	UPROPERTY(ReplicatedUsing = OnRep_InventoryState, VisibleAnywhere, Category = "Valdris|Logic")
	int32 ActiveWeaponIndex = 0;

	/** 7 armor slots: helm, cuirass, greaves, boots, shoulders, gauntlets, and cape. */
	UPROPERTY(ReplicatedUsing = OnRep_InventoryState, VisibleAnywhere, Category = "Valdris|Logic")
	TArray<FValdrisGearItemData> EquippedArmor;

	/** 1 Shield / Off-hand */
	UPROPERTY(ReplicatedUsing = OnRep_InventoryState, VisibleAnywhere, Category = "Valdris|Logic")
	FValdrisGearItemData EquippedShield;

	/** 4 Vial Belt Slots (teclas 1-4; cooldown compartido 1.0s; casteo 0.8s) */
	UPROPERTY(ReplicatedUsing = OnRep_InventoryState, VisibleAnywhere, Category = "Valdris|Logic")
	TArray<FValdrisGearItemData> VialBelt;

	/** 3 ranuras equipables de Ether Seals */
	UPROPERTY(ReplicatedUsing = OnRep_InventoryState, VisibleAnywhere, Category = "Valdris|Logic")
	TArray<FValdrisGearItemData> EquippedEtherSeals;

	UPROPERTY(ReplicatedUsing = OnRep_InventoryState, VisibleAnywhere, Category = "Valdris|Logic")
	TArray<FValdrisGearItemData> BackpackItems;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Valdris|Vials")
	float SharedVialCooldownEndTime = -10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Valdris|Vials")
	float SharedVialCooldownDuration = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Valdris|Vials")
	float VialCastDuration = 0.8f;

	/** Slots cosmeticos estrictamente separados de los datos de stats */
	UPROPERTY(ReplicatedUsing = OnRep_TransmogState, VisibleAnywhere, Category = "Valdris|Cosmetic")
	TArray<FValdrisTransmogSkinData> EquippedTransmogSkins;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	TArray<FValdrisTransmogSkinData> UnlockedSkins;

	UPROPERTY(ReplicatedUsing = OnRep_ProgressionState, EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	FValdrisMasterySnapshot MasterySnapshot;

	UFUNCTION()
	void OnRep_InventoryState();

	UFUNCTION()
	void OnRep_TransmogState();

	UFUNCTION()
	void OnRep_ProgressionState();

private:
	FTimerHandle VialCastTimerHandle;
	int32 PendingVialSlotIndex = INDEX_NONE;

	void EnsureArraySizes();
	void FinishVialCast();
	int32 ArmorSlotToIndex(EValdrisLogicalSlot Slot) const;
};
