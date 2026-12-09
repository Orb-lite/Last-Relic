#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "RelicChestRewards.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UParticleSystem;
class UParticleSystemComponent;
class URelicPlayerRewardInventoryComponent;
class ARelicRewardChest;
class UUserWidget;

USTRUCT(BlueprintType)
struct VC_LASTRELIC_API FRelicPlayerStatsSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 Level = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float Experience = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float ExpToNextLevel = 454.54f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 SwordLevel = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float SwordExperience = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float SwordExpToNextLevel = 290.91f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float WeaponAttack = 95.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float WeaponMastery = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float CurrentLife = 150.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float MaxLife = 150.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Potions = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Food = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 MageScrolls = 0;
};

struct VC_LASTRELIC_API FRelicRewardHelpers
{
	static bool ReadNumericProperty(UObject* Object, const TArray<FName>& Candidates, float& OutValue);
	static bool WriteNumericProperty(UObject* Object, const TArray<FName>& Candidates, float NewValue);
	static bool ReadObjectProperty(UObject* Object, const TArray<FName>& Candidates, UObject*& OutObject);
	static void SyncWidgetTextProperty(UObject* WidgetObject, const TArray<FName>& Candidates, const FString& NewText);

	static bool IsPlayerControlledCombatActor(const AActor* Actor);
	static bool IsEnemyCombatActor(const AActor* Actor);
	static AActor* FindPrimaryPlayerActor(UWorld* World);

	static float GetTargetCurrentHealth(AActor* Target);
	static float GetTargetMaxHealth(AActor* Target);
	static float ComputeScaledEnemyDamage(AActor* Target, float PercentOfMaxHealth, float MinDamage, float MaxDamage);
	static float ComputePlayerSwordDamage(AActor* PlayerActor);

	static void SyncPlayerHealthWidgets(AActor* PlayerActor, float CurrentLife, float MaxLife);
	static void HandleBlueprintActorDeath(AActor* Victim);
	static bool ApplyDamageToTargetActor(AActor* Target, float RawDamage, AActor* DamageCauser, AController* InstigatorController, bool& OutKilled);

	static URelicPlayerRewardInventoryComponent* GetOrCreatePlayerInventory(AActor* PlayerActor);
	static void AwardCombatExperience(AActor* PlayerActor, float PlayerExpGain, float SwordExpGain, const FString& EventLabel);
	static ARelicRewardChest* SpawnChestForEnemyDeath(UWorld* World, const FVector& EnemyLocation, AActor* DeadEnemy, AActor* KillerOrPlayer);
	static void GetPlayerStatsSnapshot(AActor* PlayerActor, FRelicPlayerStatsSnapshot& OutSnapshot);
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VC_LASTRELIC_API URelicPlayerRewardInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URelicPlayerRewardInventoryComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rewards|Inventory")
	int32 PotionCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rewards|Inventory")
	int32 FoodCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rewards|Inventory")
	int32 MageScrollCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rewards|Inventory")
	int32 MaxCarryPerType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sword")
	float SwordAttackRange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sword")
	float SwordAttackArcDegrees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sword")
	float SwordAttackCooldown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|MageScroll")
	float MageScrollDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|MageScroll")
	float MageScrollRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|MageScroll")
	float MageScrollCooldown;

	UFUNCTION(BlueprintCallable, Category = "Rewards|Inventory")
	void AddRewards(int32 InPotions, int32 InFood, int32 InMageScrolls, const FString& SourceLabel);

	UFUNCTION(BlueprintCallable, Category = "Rewards|Inventory")
	bool UsePotion();

	UFUNCTION(BlueprintCallable, Category = "Rewards|Inventory")
	bool UseFood();

	UFUNCTION(BlueprintCallable, Category = "Rewards|Inventory")
	bool UseMageScroll();

	UFUNCTION(BlueprintCallable, Category = "Combat|Sword")
	bool PerformPlayerSwordAttack();

	UFUNCTION(BlueprintCallable, Category = "Rewards|Inventory")
	bool TryCollectNearestChest();

	UFUNCTION(BlueprintCallable, Category = "Rewards|Inventory")
	FString GetHudSummary() const;

private:
	float LastSwordAttackTime;
	float LastMageScrollTime;
	int32 SwordComboStep;
	bool bPrevLeftMouseDown;
	bool bPrevKeyOneDown;
	bool bPrevKeyTwoDown;
	bool bPrevKeyThreeDown;
	bool bPrevKeyFDown;
	bool bPrevRightMouseDown;
	bool bPrevKeyEDown;
	bool bCheckedAutoMinimap;

	UPROPERTY(Transient)
	TWeakObjectPtr<UUserWidget> ActiveAutoMinimapWidget;

	void EnsureMinimapOverlayAttached(APlayerController* PC, UWorld* World);
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VC_LASTRELIC_API URelicChestRewardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URelicChestRewardComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Loot")
	int32 ChestTier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Loot")
	int32 PotionsReward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Loot")
	int32 FoodReward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Loot")
	int32 MageScrollsReward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Loot")
	FString SourceEnemyName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Loot")
	float AutoCollectDelay;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Loot")
	float CollectionRadius;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Chest|Loot")
	bool bCollected;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> PreferredPlayer;

	UFUNCTION(BlueprintCallable, Category = "Chest|Loot")
	void InitializeChestLoot(int32 InTier, int32 InPotions, int32 InFood, int32 InScrolls, const FString& InEnemyName, AActor* InPreferredPlayer);

	UFUNCTION(BlueprintCallable, Category = "Chest|Loot")
	bool TryCollectByActor(AActor* Collector);

private:
	FTimerHandle AutoCollectTimer;

	void TriggerAutoCollect();
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API ARelicRewardChest : public AActor
{
	GENERATED_BODY()

public:
	ARelicRewardChest();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest|Components")
	USceneComponent* ChestRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest|Components")
	UStaticMeshComponent* ChestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest|Components")
	USphereComponent* PickupTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest|Components")
	UParticleSystemComponent* IdleAuraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest|Components")
	URelicChestRewardComponent* RewardComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|FX")
	UParticleSystem* IdleAuraParticle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|FX")
	UParticleSystem* SpawnParticle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|FX")
	UParticleSystem* OpenRewardParticle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Motion")
	FVector BaseScale;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Motion")
	float HoverAmplitude;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chest|Motion")
	float HoverSpeed;

	UFUNCTION()
	void OnPickupOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	float RunningTime;
	float InitialMeshZ;
};
