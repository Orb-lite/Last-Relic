#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ValdrisUITypes.h"
#include "ValdrisEquipmentVisualComponent.generated.h"

class UValdrisInventoryComponent;
class UMaterialInterface;
class UParticleSystemComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(ClassGroup = (Valdris), meta = (BlueprintSpawnableComponent))
class VC_LASTRELIC_API UValdrisEquipmentVisualComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UValdrisEquipmentVisualComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Valdris|Equipment")
	void RefreshEquipment();

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<UValdrisInventoryComponent> BoundInventory;

	UPROPERTY(Transient)
	TArray<UStaticMeshComponent*> SpawnedVisuals;

	UPROPERTY(Transient)
	TArray<UParticleSystemComponent*> SpawnedVfx;

	UFUNCTION()
	void HandleInventoryChanged();

	void BindInventory();
	void ClearVisuals();
	void AddArmorVisual(const FValdrisGearItemData& ItemData, FName SocketName);
	void AddGearVisual(const FValdrisGearItemData& ItemData, FName SocketName);
	void AddStaticMeshVisual(const FString& AssetPath, FName SocketName, UMaterialInterface* MaterialOverride, UStaticMesh* MeshOverride = nullptr);
	void AddSkinVfx(const FValdrisTransmogSkinData& SkinData, FName SocketName);
	FString BuildMeshAssetPath(FName ItemId, const FString& PartSuffix) const;
};
