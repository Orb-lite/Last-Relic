#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/Character.h"
#include "AIController.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "RelicChestRewards.h"
#include "RelicCombatAI.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UBehaviorTree;
class UBlackboardComponent;
class UCharacterMovementComponent;
class UParticleSystemComponent;

UCLASS(Abstract, Blueprintable)
class VC_LASTRELIC_API ARelicCombatantCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARelicCombatantCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Combat|Health")
	bool IsCombatantAlive() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Animation")
	bool IsAttackAnimationActive() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Animation")
	bool IsDeadForAnimation() const { return bCombatDead; }

	UFUNCTION(BlueprintPure, Category = "Combat|Animation")
	bool IsHitReactActive() const { return bCombatHitReact; }

	UFUNCTION(BlueprintPure, Category = "Combat|Animation")
	int32 GetCombatAttackIndex() const { return CombatAttackIndex; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	virtual bool PerformAttack(int32 AttackIndex, AActor* Target);

	UFUNCTION(BlueprintCallable, Category = "Combat|Health")
	virtual void StartDeathSequence(AActor* KillerActor = nullptr);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Health")
	float NativeMaxHealth;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat|Health")
	float NativeHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Health")
	float DamageReduction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Targeting")
	FName CombatantTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackCollisionRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Death")
	float SinkSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Death")
	float CorpseLifetime;

protected:
	void TrackManagedEmitter(UParticleSystemComponent* Emitter);
	void CleanupManagedEmitters();
	void EnsurePlayerInventoryAttached();

	bool DealDamage(AActor* Target, float RawDamage, const FVector& ImpactLocation, float RadialRadius = 0.0f);
	void ApplyDamageOverTime(AActor* Target, float TickDamage, int32 TotalTicks, float IntervalSeconds, UParticleSystem* TickFX = nullptr);

	float PlayMontage(const TCHAR* AssetPath, float PlayRate = 1.0f);
	float PlayAttackSequence(const TCHAR* AssetPath, float PlayRate = 1.0f);

	void SetAnimationBool(const FName& VarName, bool bValue);
	void SetAnimationInt(const FName& VarName, int32 Value);
	void BeginCombatAttackState(int32 AttackIdx, float Duration);
	void TriggerHitReact();
	bool AttackTraceHits(AActor* Target, const FVector& Start, const FVector& End, float Radius) const;

	float AttackAnimationEndTime;
	bool bCombatDead;
	bool bCombatAttackActive;
	bool bCombatHitReact;
	int32 CombatAttackIndex;

private:
	TArray<FTimerHandle> ActiveDotTimers;
	TArray<TWeakObjectPtr<UParticleSystemComponent>> ManagedEmitters;
	FTimerHandle DeathSinkTimer;
	FTimerHandle HitReactTimer;

	void StepDeathSink();
	void FinishCombatantHitReact();
};

UCLASS(Blueprintable, BlueprintType)
class VC_LASTRELIC_API URelicCombatAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	URelicCombatAnimInstance();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	float Speed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	float Direction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	bool bIsMoving;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	bool bIsInAir;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	bool bIsAttacking;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	int32 AttackCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	int32 CurrentAttack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	bool bIsHitReact;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	bool bIsDead;

protected:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};

UCLASS(Blueprintable, BlueprintType)
class VC_LASTRELIC_API UGideonCombatAnimInstance : public URelicCombatAnimInstance
{
	GENERATED_BODY()
};

UCLASS(Blueprintable, BlueprintType)
class VC_LASTRELIC_API UGreystoneCombatAnimInstance : public URelicCombatAnimInstance
{
	GENERATED_BODY()
};

UCLASS(Blueprintable, BlueprintType)
class VC_LASTRELIC_API UTrollCombatAnimInstance : public URelicCombatAnimInstance
{
	GENERATED_BODY()
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API AGideonCombatantCharacter : public ARelicCombatantCharacter
{
	GENERATED_BODY()

public:
	AGideonCombatantCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual bool PerformAttack(int32 AttackIndex, AActor* Target) override;
	virtual void StartDeathSequence(AActor* KillerActor = nullptr) override;

	UFUNCTION(BlueprintPure, Category = "Combat|Gideon")
	bool CanCastMeteor() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Gideon")
	float GetMeteorCooldownRemaining() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float GravityDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float GravityDotDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	int32 GravityDotTicks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float GravitySlowMultiplier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float GravitySlowDuration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float MeteorDirectDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float MeteorRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float MeteorRadialDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float MeteorBurnDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float MeteorCooldown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Gideon")
	float MeteorImpactDelay;

private:
	FTimerHandle MeteorImpactTimer;
	TWeakObjectPtr<AActor> PendingMeteorTarget;
	FVector PendingMeteorLocation;
	float NextAllowedMeteorTime;

	TMap<TWeakObjectPtr<UCharacterMovementComponent>, FTimerHandle> ActiveSlowTimers;
	TMap<TWeakObjectPtr<UCharacterMovementComponent>, float> ActiveSlowOriginalSpeeds;

	void ExecuteMeteorImpact();
	void RestoreSlowedMovement(TWeakObjectPtr<UCharacterMovementComponent> MovementComp);
	void RestoreAllSlows();
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API AGreystoneCombatantCharacter : public ARelicCombatantCharacter
{
	GENERATED_BODY()

public:
	AGreystoneCombatantCharacter();

	virtual bool PerformAttack(int32 AttackIndex, AActor* Target) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Greystone")
	float NativeSwordDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Greystone")
	float NativeStamina;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Greystone")
	float NativeAttackStaminaCost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Greystone")
	float NativeSwordReach;

private:
	int32 ComboIndex;
	float LastAttackTime;

	void InputAttack();
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API ATrollCombatantCharacter : public ARelicCombatantCharacter
{
	GENERATED_BODY()

public:
	ATrollCombatantCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool PerformAttack(int32 AttackIndex, AActor* Target) override;
	virtual void StartDeathSequence(AActor* KillerActor = nullptr) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll")
	float NativeHandSwipeDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll")
	float NativeOverheadDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll")
	float NativeChargeDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll")
	float NativePoisonDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll")
	float MeleeReach;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll")
	float OverheadRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll")
	float ChargeImpulse;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll|Animation")
	FName AttackAnimationBool;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Troll|Animation")
	FName AttackIndexAnimationVariable;

private:
	FTimerHandle AttackStateTimer;
	FTimerHandle PendingAttackTimer;
	int32 PendingAttackIndex;
	TWeakObjectPtr<AActor> PendingAttackTarget;
	FString CurrentSingleNodeAnimPath;

	void ExecutePendingTrollAttack();
	void FinishTrollAttackAnimation();
	void PlayTrollSingleNodeAnim(const TCHAR* AssetPath, bool bLoop);
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API ARelicCombatAIController : public AAIController
{
	GENERATED_BODY()

public:
	ARelicCombatAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	FName TargetActorKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	FName TargetTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	float AcquireTargetRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	float AttackRange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	float AttackCooldown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	UBehaviorTree* BehaviorTreeAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	bool bUseBehaviorTree;

protected:
	virtual int32 ChooseAttack() const;
	AActor* FindTarget() const;

private:
	TWeakObjectPtr<AActor> CachedTarget;
	float TimeUntilAttack;
	bool bBehaviorTreeRunning;
	float TimeUntilTargetRefresh;
	float TimeUntilMoveUpdate;
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API AGideonCombatAIController : public ARelicCombatAIController
{
	GENERATED_BODY()

public:
	AGideonCombatAIController();

protected:
	virtual int32 ChooseAttack() const override;
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API ATrollCombatAIController : public ARelicCombatAIController
{
	GENERATED_BODY()

public:
	ATrollCombatAIController();

protected:
	virtual int32 ChooseAttack() const override;
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API UBTS_RelicCombatState : public UBTService
{
	GENERATED_BODY()

public:
	UBTS_RelicCombatState();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

public:
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName TargetKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName DistanceKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName AttackRangeKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName AliveKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName DeadKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName AggroKey;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AttackRange;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AggroRange;
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API UBTS_GideonCombatState : public UBTS_RelicCombatState
{
	GENERATED_BODY()

public:
	UBTS_GideonCombatState();
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API UBTS_TrollCombatState : public UBTS_RelicCombatState
{
	GENERATED_BODY()

public:
	UBTS_TrollCombatState();
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API UBTT_RelicAttack : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_RelicAttack();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	void FinishAttackTask();

public:
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetKey;

	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 AttackIndex;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float RecoveryTime;

	FTimerHandle CompletionTimer;
	TWeakObjectPtr<UBehaviorTreeComponent> ActiveOwner;
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API UBTT_GideonAttack : public UBTT_RelicAttack
{
	GENERATED_BODY()

public:
	UBTT_GideonAttack();
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API UBTT_TrollAttack : public UBTT_RelicAttack
{
	GENERATED_BODY()

public:
	UBTT_TrollAttack();
};
