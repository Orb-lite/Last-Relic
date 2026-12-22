
#include "ValdrisInventoryComponent.h"
#include "ValdrisEquipmentVisualComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UValdrisInventoryComponent::UValdrisInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	EnsureArraySizes();
}

void UValdrisInventoryComponent::BeginPlay()
{

	Super::BeginPlay();
	EnsureArraySizes();

	if (AActor* OwnerActor = GetOwner())
	{
		if (!OwnerActor->FindComponentByClass<UValdrisEquipmentVisualComponent>())
		{
			UValdrisEquipmentVisualComponent* VisualComponent = NewObject<UValdrisEquipmentVisualComponent>(
				OwnerActor,
				UValdrisEquipmentVisualComponent::StaticClass(),
				TEXT("ValdrisEquipmentVisuals")
			);
			if (VisualComponent)
			{
				VisualComponent->RegisterComponent();
			}
		}
	}

	if (GetOwnerRole() == ROLE_Authority && !GetActiveWeapon().IsValidItem())	{
		InitializeStarterWarriorLoadout();
	}
}

void UValdrisInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UValdrisInventoryComponent, EquippedWeapons);
	DOREPLIFETIME(UValdrisInventoryComponent, ActiveWeaponIndex);
	DOREPLIFETIME(UValdrisInventoryComponent, EquippedArmor);
	DOREPLIFETIME(UValdrisInventoryComponent, EquippedShield);
	DOREPLIFETIME(UValdrisInventoryComponent, VialBelt);
	DOREPLIFETIME(UValdrisInventoryComponent, EquippedEtherSeals);
	DOREPLIFETIME(UValdrisInventoryComponent, BackpackItems);
	DOREPLIFETIME(UValdrisInventoryComponent, SharedVialCooldownEndTime);
	DOREPLIFETIME(UValdrisInventoryComponent, EquippedTransmogSkins);
	DOREPLIFETIME(UValdrisInventoryComponent, MasterySnapshot);
}

void UValdrisInventoryComponent::EnsureArraySizes()
{
	if (EquippedWeapons.Num() != 2)
	{
		EquippedWeapons.SetNum(2);
	}

	if (EquippedArmor.Num() != 7)
	{
		EquippedArmor.SetNum(7);
	}
	if (VialBelt.Num() != 4)
	{
		VialBelt.SetNum(4);
	}
	if (EquippedEtherSeals.Num() != 3)
	{
		EquippedEtherSeals.SetNum(3);
	}
}

void UValdrisInventoryComponent::InitializeStarterWarriorLoadout()
{
	EnsureArraySizes();

	// Every character starts with a knife, ragged clothes, and two minor vials.
	FValdrisGearItemData IronKnife;
	IronKnife.ItemId = FName(TEXT("Starter_IronKnife"));
	IronKnife.DisplayName = FText::FromString(TEXT("Iron Knife"));
	IronKnife.LogicalSlot = EValdrisLogicalSlot::WeaponPrimary;
	IronKnife.Tier = EValdrisItemTier::RustedForge;
	IronKnife.AttackType = EValdrisAttackType::Sword;
	IronKnife.WeaponAtk = 18.0f;
	IronKnife.ComboFactor = 1.0f;
	EquippedWeapons[0] = IronKnife;


	// The base character begins with no armor; armor pieces come from loot.
	FValdrisGearItemData MinorVial;
	MinorVial.ItemId = FName(TEXT("Starter_MinorCrimsonVial"));
	MinorVial.DisplayName = FText::FromString(TEXT("Starter Minor Crimson Vial"));
	MinorVial.LogicalSlot = EValdrisLogicalSlot::VialBelt;
	MinorVial.Tier = EValdrisItemTier::RustedForge;
	MinorVial.VialHealHP = 45.0f;
	MinorVial.Charges = 2;
	MinorVial.MaxCharges = 2;
	VialBelt[0] = MinorVial;

	MasterySnapshot = FValdrisMasterySnapshot();
	OnInventoryChanged.Broadcast();
	OnProgressionChanged.Broadcast();
}

bool UValdrisInventoryComponent::EquipGearItem(const FValdrisGearItemData& ItemData, int32 TargetSubIndex)
{
	if (!ItemData.IsValidItem())
	{
		return false;
	}
	EnsureArraySizes();

	switch (ItemData.LogicalSlot)
	{
	case EValdrisLogicalSlot::WeaponPrimary:
	case EValdrisLogicalSlot::WeaponSecondary:
	{
		const int32 SlotIdx = (ItemData.LogicalSlot == EValdrisLogicalSlot::WeaponSecondary) ? 1 : FMath::Clamp(TargetSubIndex, 0, 1);
		EquippedWeapons[SlotIdx] = ItemData;
		break;
	}
	case EValdrisLogicalSlot::ShieldOffhand:
		EquippedShield = ItemData;
		break;


	case EValdrisLogicalSlot::Helm:
	case EValdrisLogicalSlot::Cuirass:
	case EValdrisLogicalSlot::Greaves:
	case EValdrisLogicalSlot::Boots:
	case EValdrisLogicalSlot::Shoulders:
	case EValdrisLogicalSlot::Gauntlets:
	case EValdrisLogicalSlot::Cape:
	{
		const int32 ArmorIdx = ArmorSlotToIndex(ItemData.LogicalSlot);
		if (ArmorIdx == INDEX_NONE)
		{
			return false;
		}
		EquippedArmor[ArmorIdx] = ItemData;
		break;
	}
	case EValdrisLogicalSlot::VialBelt:
	{
		const int32 VialIdx = FMath::Clamp(TargetSubIndex, 0, 3);
		VialBelt[VialIdx] = ItemData;
		break;
	}
	case EValdrisLogicalSlot::EtherSeal:
		return EquipEtherSeal(ItemData, TargetSubIndex);

	default:
		return false;
	}


	OnInventoryChanged.Broadcast();
	return true;
}

bool UValdrisInventoryComponent::EquipItemFromBackpack(FName ItemId, int32 TargetSubIndex)
{
	const int32 BackpackIndex = BackpackItems.IndexOfByPredicate([ItemId](const FValdrisGearItemData& Item)
	{
		return Item.ItemId == ItemId;
	});
	if (!BackpackItems.IsValidIndex(BackpackIndex))
	{
		return false;
	}

	EnsureArraySizes();
	const FValdrisGearItemData ItemToEquip = BackpackItems[BackpackIndex];
	FValdrisGearItemData PreviousItem;
	switch (ItemToEquip.LogicalSlot)
	{
	case EValdrisLogicalSlot::WeaponPrimary:
	case EValdrisLogicalSlot::WeaponSecondary:
	{
		const int32 SlotIndex = ItemToEquip.LogicalSlot == EValdrisLogicalSlot::WeaponSecondary
			? 1
			: FMath::Clamp(TargetSubIndex, 0, 1);
		PreviousItem = EquippedWeapons[SlotIndex];
		break;
	}
	case EValdrisLogicalSlot::ShieldOffhand:
		PreviousItem = EquippedShield;
		break;
	case EValdrisLogicalSlot::Helm:
	case EValdrisLogicalSlot::Cuirass:
	case EValdrisLogicalSlot::Greaves:
	case EValdrisLogicalSlot::Boots:
	case EValdrisLogicalSlot::Shoulders:
	case EValdrisLogicalSlot::Gauntlets:
	case EValdrisLogicalSlot::Cape:
	{
		const int32 ArmorIndex = ArmorSlotToIndex(ItemToEquip.LogicalSlot);
		if (!EquippedArmor.IsValidIndex(ArmorIndex))
		{
			return false;
		}
		PreviousItem = EquippedArmor[ArmorIndex];
		break;
	}
	case EValdrisLogicalSlot::VialBelt:
	{
		const int32 VialIndex = FMath::Clamp(TargetSubIndex, 0, 3);
		PreviousItem = VialBelt[VialIndex];
		break;
	}
	case EValdrisLogicalSlot::EtherSeal:
	{
		const int32 SealIndex = FMath::Clamp(TargetSubIndex, 0, 2);
		PreviousItem = EquippedEtherSeals[SealIndex];
		break;
	}
	default:
		return false;
	}

	BackpackItems.RemoveAt(BackpackIndex);
	if (!EquipGearItem(ItemToEquip, TargetSubIndex))
	{
		BackpackItems.Insert(ItemToEquip, FMath::Clamp(BackpackIndex, 0, BackpackItems.Num()));
		return false;
	}

	if (PreviousItem.IsValidItem())
	{
		BackpackItems.Add(PreviousItem);
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UValdrisInventoryComponent::QuickSwapWeapon()
{
	EnsureArraySizes();
	const int32 NextIndex = (ActiveWeaponIndex == 0) ? 1 : 0;
	if (!EquippedWeapons[NextIndex].IsValidItem())
	{
		return false;
	}
	ActiveWeaponIndex = NextIndex;
	OnInventoryChanged.Broadcast();
	return true;
}

bool UValdrisInventoryComponent::UseVialSlot(int32 VialIndex)
{
	EnsureArraySizes();
	if (!VialBelt.IsValidIndex(VialIndex))
	{
		return false;
	}

	FValdrisGearItemData& Vial = VialBelt[VialIndex];
	if (!Vial.IsValidItem() || Vial.Charges <= 0)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World || GetSharedVialCooldownRemaining() > 0.0f || PendingVialSlotIndex != INDEX_NONE)
	{
		return false;
	}

	PendingVialSlotIndex = VialIndex;
	SharedVialCooldownEndTime = World->GetTimeSeconds() + VialCastDuration + SharedVialCooldownDuration;

	OnVialCastStarted.Broadcast(VialIndex);
	OnInventoryChanged.Broadcast();

	World->GetTimerManager().SetTimer(
		VialCastTimerHandle,
		this,
		&UValdrisInventoryComponent::FinishVialCast,
		VialCastDuration,
		false
	);
	return true;
}

void UValdrisInventoryComponent::FinishVialCast()
{
	if (VialBelt.IsValidIndex(PendingVialSlotIndex))
	{
		FValdrisGearItemData& Vial = VialBelt[PendingVialSlotIndex];
		if (Vial.Charges > 0)
		{
			--Vial.Charges;
			if (Vial.Charges == 0)
			{
				Vial = FValdrisGearItemData();
			}
		}
	}
	PendingVialSlotIndex = INDEX_NONE;
	OnInventoryChanged.Broadcast();
}

bool UValdrisInventoryComponent::EquipEtherSeal(const FValdrisGearItemData& SealData, int32 SealSlotIndex)
{
	EnsureArraySizes();
	const int32 Idx = FMath::Clamp(SealSlotIndex, 0, 2);

	for (int32 i = 0; i < EquippedEtherSeals.Num(); ++i)
	{
		if (i != Idx && EquippedEtherSeals[i].IsValidItem() && EquippedEtherSeals[i].SealType == SealData.SealType)
		{
			return false;
		}
	}

	EquippedEtherSeals[Idx] = SealData;
	OnInventoryChanged.Broadcast();
	return true;
}

void UValdrisInventoryComponent::AddItemToBackpack(const FValdrisGearItemData& ItemData)
{
	if (!ItemData.IsValidItem())
	{
		return;
	}
	BackpackItems.Add(ItemData);
	OnInventoryChanged.Broadcast();
}

void UValdrisInventoryComponent::ApplyTransmogSkin(const FValdrisTransmogSkinData& SkinData)
{
	if (!SkinData.IsValidSkin())
	{
		return;
	}

	// Modifica exclusivamente la capa cosmetica; nunca toca stats ni hitboxes.
	for (FValdrisTransmogSkinData& Existing : EquippedTransmogSkins)
	{
		if (Existing.TargetSlot == SkinData.TargetSlot)
		{
			Existing = SkinData;
			OnTransmogChanged.Broadcast();
			return;
		}
	}

	EquippedTransmogSkins.Add(SkinData);
	OnTransmogChanged.Broadcast();
}

void UValdrisInventoryComponent::ClearTransmogSkin(EValdrisLogicalSlot TargetSlot)
{
	const int32 Removed = EquippedTransmogSkins.RemoveAll([TargetSlot](const FValdrisTransmogSkinData& Skin)
	{
		return Skin.TargetSlot == TargetSlot;
	});
	if (Removed > 0)
	{
		OnTransmogChanged.Broadcast();
	}
}

void UValdrisInventoryComponent::AddWeaponMasteryProgress(float DeltaNormalized, bool bFromSkinUnlock)
{
	if (DeltaNormalized <= 0.0f)
	{
		return;
	}

	const float PrevMastery = MasterySnapshot.ActiveWeaponMastery;
	MasterySnapshot.ActiveWeaponMastery = FMath::Clamp(PrevMastery + DeltaNormalized, 0.0f, 1.0f);

	if (PrevMastery < 1.0f && MasterySnapshot.ActiveWeaponMastery >= 1.0f)
	{
		// Paridad estricta: llegar al 100% actualiza MM_Index y empareja en brackets equivalentes.
		MasterySnapshot.MMIndex += bFromSkinUnlock ? 120 : 120;
		OnMasteryParityTriggered.Broadcast(MasterySnapshot.MMIndex);
	}

	OnProgressionChanged.Broadcast();
}

FValdrisGearItemData UValdrisInventoryComponent::GetActiveWeapon() const
{
	if (EquippedWeapons.IsValidIndex(ActiveWeaponIndex))
	{
		return EquippedWeapons[ActiveWeaponIndex];
	}
	return FValdrisGearItemData();
}

FValdrisTransmogSkinData UValdrisInventoryComponent::GetTransmogForSlot(EValdrisLogicalSlot TargetSlot) const
{
	for (const FValdrisTransmogSkinData& Skin : EquippedTransmogSkins)
	{
		if (Skin.TargetSlot == TargetSlot)
		{
			return Skin;
		}
	}
	return FValdrisTransmogSkinData();
}

float UValdrisInventoryComponent::GetTotalArmorDef() const
{
	float Sum = 0.0f;
	for (const FValdrisGearItemData& Piece : EquippedArmor)
	{
		if (Piece.IsValidItem())
		{
			Sum += Piece.ArmorDef;
		}
	}
	return Sum;
}

float UValdrisInventoryComponent::GetCurrentEffectiveArmor() const
{
	return UValdrisFormulaLibrary::CalculateEffectiveArmor(
		GetTotalArmorDef(),
		EquippedShield.IsValidItem() ? EquippedShield.ShieldDef : 0.0f,
		MasterySnapshot.DefenseLevel
	);
}

float UValdrisInventoryComponent::GetCurrentNetDamagePreview(float TargetEffectiveArmor) const
{
	const FValdrisGearItemData Weapon = GetActiveWeapon();
	if (!Weapon.IsValidItem())
	{
		return 0.0f;
	}

	return UValdrisFormulaLibrary::CalculateNetDamage(
		Weapon.WeaponAtk,
		MasterySnapshot.ActiveWeaponMastery,
		MasterySnapshot.GetAttackTypeLevel(Weapon.AttackType),
		MasterySnapshot.GeneralLevel,
		Weapon.ComboFactor,
		TargetEffectiveArmor
	);
}

float UValdrisInventoryComponent::GetSharedVialCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}
	return FMath::Max(0.0f, SharedVialCooldownEndTime - World->GetTimeSeconds());
}

int32 UValdrisInventoryComponent::ArmorSlotToIndex(EValdrisLogicalSlot Slot) const
{
	switch (Slot)
	{
	case EValdrisLogicalSlot::Helm:		return 0;
	case EValdrisLogicalSlot::Cuirass:	return 1;
	case EValdrisLogicalSlot::Greaves:	return 2;
	case EValdrisLogicalSlot::Boots:		return 3;
	case EValdrisLogicalSlot::Shoulders:	return 4;
	case EValdrisLogicalSlot::Gauntlets:	return 5;
	case EValdrisLogicalSlot::Cape:		return 6;
	default:							return INDEX_NONE;
	}
}

void UValdrisInventoryComponent::OnRep_InventoryState()
{
	OnInventoryChanged.Broadcast();
}

void UValdrisInventoryComponent::OnRep_TransmogState()
{
	OnTransmogChanged.Broadcast();
}

void UValdrisInventoryComponent::OnRep_ProgressionState()
{
	OnProgressionChanged.Broadcast();
}
