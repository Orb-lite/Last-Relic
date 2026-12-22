#include "ValdrisEquipmentVisualComponent.h"
#include "ValdrisInventoryComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "UObject/SoftObjectPath.h"

namespace
{
	FName GetArmorSocket(EValdrisLogicalSlot Slot)
	{
		switch (Slot)
		{
		case EValdrisLogicalSlot::Helm: return FName(TEXT("head"));
		case EValdrisLogicalSlot::Cuirass: return FName(TEXT("spine_03"));
		case EValdrisLogicalSlot::Shoulders: return FName(TEXT("spine_03"));
		case EValdrisLogicalSlot::Gauntlets: return FName(TEXT("hand_r"));
		case EValdrisLogicalSlot::Greaves: return FName(TEXT("thigh_r"));
		case EValdrisLogicalSlot::Boots: return FName(TEXT("foot_r"));
		case EValdrisLogicalSlot::Cape: return FName(TEXT("spine_03"));
		default: return NAME_None;
		}
	}
}

UValdrisEquipmentVisualComponent::UValdrisEquipmentVisualComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UValdrisEquipmentVisualComponent::BeginPlay()
{
	Super::BeginPlay();
	BindInventory();
	RefreshEquipment();
}

void UValdrisEquipmentVisualComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UValdrisEquipmentVisualComponent::HandleInventoryChanged);
		BoundInventory->OnTransmogChanged.RemoveDynamic(this, &UValdrisEquipmentVisualComponent::HandleInventoryChanged);
	}
	ClearVisuals();
	Super::EndPlay(EndPlayReason);
}

void UValdrisEquipmentVisualComponent::BindInventory()
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	UValdrisInventoryComponent* Inventory = OwnerActor->FindComponentByClass<UValdrisInventoryComponent>();
	if (!Inventory || BoundInventory.Get() == Inventory)
	{
		return;
	}

	if (BoundInventory.IsValid())
	{
		BoundInventory->OnInventoryChanged.RemoveDynamic(this, &UValdrisEquipmentVisualComponent::HandleInventoryChanged);
		BoundInventory->OnTransmogChanged.RemoveDynamic(this, &UValdrisEquipmentVisualComponent::HandleInventoryChanged);
	}
	BoundInventory = Inventory;
	Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UValdrisEquipmentVisualComponent::HandleInventoryChanged);
	Inventory->OnTransmogChanged.AddUniqueDynamic(this, &UValdrisEquipmentVisualComponent::HandleInventoryChanged);
}

void UValdrisEquipmentVisualComponent::HandleInventoryChanged()
{
	RefreshEquipment();
}

void UValdrisEquipmentVisualComponent::ClearVisuals()
{
	for (UStaticMeshComponent* Visual : SpawnedVisuals)
	{
		if (IsValid(Visual))
		{
			Visual->DestroyComponent();
		}
	}
	SpawnedVisuals.Reset();

	for (UParticleSystemComponent* Vfx : SpawnedVfx)
	{
		if (IsValid(Vfx))
		{
			Vfx->DeactivateSystem();
			Vfx->DestroyComponent();
		}
	}
	SpawnedVfx.Reset();
}

void UValdrisEquipmentVisualComponent::RefreshEquipment()
{
	if (!BoundInventory.IsValid())
	{
		BindInventory();
	}
	if (!BoundInventory.IsValid())
	{
		return;
	}

	ClearVisuals();
	const TArray<FValdrisGearItemData>& Weapons = BoundInventory->GetEquippedWeapons();
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		const FName SocketName = Index == BoundInventory->GetActiveWeaponIndex()
			? FName(TEXT("hand_r"))
			: FName(TEXT("spine_02"));
		AddGearVisual(Weapons[Index], SocketName);
	}

	AddGearVisual(BoundInventory->GetEquippedShield(), FName(TEXT("hand_l")));
	for (const FValdrisGearItemData& ArmorPiece : BoundInventory->GetEquippedArmor())
	{
		AddArmorVisual(ArmorPiece, GetArmorSocket(ArmorPiece.LogicalSlot));
	}
}

void UValdrisEquipmentVisualComponent::AddArmorVisual(const FValdrisGearItemData& ItemData, FName SocketName)
{
	if (!ItemData.IsValidItem())
	{
		return;
	}

	const FValdrisTransmogSkinData SkinData = BoundInventory->GetTransmogForSlot(ItemData.LogicalSlot);
	UMaterialInterface* MaterialOverride = SkinData.MaterialOverride.LoadSynchronous();
	UStaticMesh* MeshOverride = SkinData.StaticMeshOverride.LoadSynchronous();

	if (ItemData.LogicalSlot == EValdrisLogicalSlot::Shoulders)
	{
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_L")), FName(TEXT("clavicle_l")), MaterialOverride, MeshOverride);
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_R")), FName(TEXT("clavicle_r")), MaterialOverride, MeshOverride);
	}
	else if (ItemData.LogicalSlot == EValdrisLogicalSlot::Gauntlets)
	{
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_L")), FName(TEXT("hand_l")), MaterialOverride, MeshOverride);
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_R")), FName(TEXT("hand_r")), MaterialOverride, MeshOverride);
	}
	else if (ItemData.LogicalSlot == EValdrisLogicalSlot::Greaves)
	{
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_L")), FName(TEXT("calf_l")), MaterialOverride, MeshOverride);
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_R")), FName(TEXT("calf_r")), MaterialOverride, MeshOverride);
	}
	else if (ItemData.LogicalSlot == EValdrisLogicalSlot::Boots)
	{
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_L")), FName(TEXT("foot_l")), MaterialOverride, MeshOverride);
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, TEXT("_R")), FName(TEXT("foot_r")), MaterialOverride, MeshOverride);
	}
	else
	{
		AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, FString()), SocketName, MaterialOverride, MeshOverride);
	}
	AddSkinVfx(SkinData, SocketName);
}

void UValdrisEquipmentVisualComponent::AddGearVisual(const FValdrisGearItemData& ItemData, FName SocketName)
{
	if (!ItemData.IsValidItem())
	{
		return;
	}

	const FValdrisTransmogSkinData SkinData = BoundInventory->GetTransmogForSlot(ItemData.LogicalSlot);
	UMaterialInterface* MaterialOverride = SkinData.MaterialOverride.LoadSynchronous();
	UStaticMesh* MeshOverride = SkinData.StaticMeshOverride.LoadSynchronous();
	AddStaticMeshVisual(BuildMeshAssetPath(ItemData.ItemId, FString()), SocketName, MaterialOverride, MeshOverride);
	AddSkinVfx(SkinData, SocketName);
}

void UValdrisEquipmentVisualComponent::AddStaticMeshVisual(const FString& AssetPath, FName SocketName, UMaterialInterface* MaterialOverride, UStaticMesh* MeshOverride)
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	UStaticMesh* Mesh = MeshOverride;
	if (!Mesh)
	{
		Mesh = Cast<UStaticMesh>(FSoftObjectPath(AssetPath).TryLoad());
	}
	if (!Mesh)
	{
		return;
	}

	USceneComponent* AttachParent = OwnerActor->FindComponentByClass<USkeletalMeshComponent>();
	if (!AttachParent)
	{
		AttachParent = OwnerActor->GetRootComponent();
	}
	if (!AttachParent)
	{
		return;
	}

	UStaticMeshComponent* Visual = NewObject<UStaticMeshComponent>(OwnerActor);
	if (!Visual)
	{
		return;
	}
	Visual->SetStaticMesh(Mesh);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetGenerateOverlapEvents(false);
	Visual->SetMobility(EComponentMobility::Movable);
	if (MaterialOverride)
	{
		for (int32 MaterialIndex = 0; MaterialIndex < Mesh->GetStaticMaterials().Num(); ++MaterialIndex)
		{
			Visual->SetMaterial(MaterialIndex, MaterialOverride);
		}
	}
	Visual->SetWorldTransform(AttachParent->GetComponentTransform());
	Visual->AttachToComponent(AttachParent, FAttachmentTransformRules::KeepWorldTransform, SocketName);
	Visual->RegisterComponent();
	SpawnedVisuals.Add(Visual);
}

void UValdrisEquipmentVisualComponent::AddSkinVfx(const FValdrisTransmogSkinData& SkinData, FName SocketName)
{
	if (!SkinData.VfxTrailOverride.IsValid())
	{
		return;
	}

	UParticleSystem* ParticleTemplate = Cast<UParticleSystem>(SkinData.VfxTrailOverride.LoadSynchronous());
	AActor* OwnerActor = GetOwner();
	USceneComponent* AttachParent = IsValid(OwnerActor) ? OwnerActor->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	if (!AttachParent)
	{
		return;
	}

	if (ParticleTemplate)
	{
		UParticleSystemComponent* Vfx = NewObject<UParticleSystemComponent>(OwnerActor);
		if (Vfx)
		{
			Vfx->SetTemplate(ParticleTemplate);
			Vfx->AttachToComponent(AttachParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
			Vfx->RegisterComponent();
			Vfx->Activate(true);
			SpawnedVfx.Add(Vfx);
		}
	}
}

FString UValdrisEquipmentVisualComponent::BuildMeshAssetPath(FName ItemId, const FString& PartSuffix) const
{
	FString ItemName = ItemId.ToString();
	if (ItemName == TEXT("Starter_IronKnife"))
	{
		ItemName = TEXT("Warrior_Grey_Sword");
	}
	if (!ItemName.StartsWith(TEXT("Warrior_")))
	{
		return FString();
	}

	const FString AssetName = FString::Printf(TEXT("SM_%s%s"), *ItemName, *PartSuffix);
	return FString::Printf(
		TEXT("/Game/LastRelic/Characters/Modular/Warrior/%s.%s"),
		*AssetName,
		*AssetName
	);
}
