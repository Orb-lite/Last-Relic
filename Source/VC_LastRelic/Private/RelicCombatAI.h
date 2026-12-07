#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Animation/AnimInstance.h"
#include "AIController.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/BehaviorTreeTypes.h"
#include "TimerManager.h"
#include "RelicCombatAI.generated.h"

UENUM(BlueprintType)
enum class ERelicAttackResult : uint8
{
	Failed,
	Started
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API ARelicCombatantCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	ARelicCombatantCharacter();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|NativeHealth", meta=(ClampMin="1.0"))
	float NativeMaxHealth;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|NativeHealth")
	float NativeHealth;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|NativeHealth", meta=(ClampMin="0.0", ClampMax="0.9"))
	float DamageReduction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Targeting")
	FName CombatantTag;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Collision", meta=(ClampMin="1.0"))
	float AttackCollisionRadius;

	UFUNCTION(BlueprintCallable, Category="Combat")
	virtual bool PerformAttack(int32 AttackIndex, AActor* Target);
	UFUNCTION(BlueprintCallable, Category="Combat")
	bool IsCombatantAlive() const { return NativeHealth > 0.0f; }
	bool IsAttackAnimationActive() const { return bCombatAttackActive; }
	bool IsDeadForAnimation() const { return bCombatDead; }
	bool IsHitReactActive() const { return bCombatHitReact; }
	int32 GetCombatAttackIndex() const { return CombatAttackIndex; }

protected:
	virtual void BeginPlay() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;
	bool DealDamage(AActor* Target, float Damage, const FVector& Origin, float Radius=0.0f);
	void PlayAttackMontage(UAnimMontage* Montage, float Rate=1.0f);
	void PlayAttackSequence(UAnimSequence* Sequence, float Rate=1.0f);
	void SpawnAttackEffect(int32 AttackIndex, const FVector& Location, const FRotator& Rotation=FRotator::ZeroRotator);
	bool SetAnimationBool(FName VariableName, bool Value);
	void SetAnimationInt(FName VariableName, int32 Value);
	void ApplyDamageOverTime(AActor* Target, float DamagePerTick, int32 Ticks, float Interval);
	void ApplySlow(AActor* Target, float SpeedMultiplier, float Duration);
	bool AttackTraceHits(AActor* Target, const FVector& Start, const FVector& End, float Radius) const;
	void BeginAttackAnimation(int32 AttackIndex, float Duration);
	void BeginHitReact(float Duration);
	void FinishAttackAnimation();
	void FinishHitReact();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	TArray<UAnimMontage*> AttackMontages;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation")
	TArray<UAnimSequence*> AttackSequences;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Effects")
	TArray<UParticleSystem*> AttackEffects;
private:
	TMap<TWeakObjectPtr<AActor>, FTimerHandle> DamageTimers;
	TMap<TWeakObjectPtr<AActor>, int32> DotTicksRemaining;
	TMap<TWeakObjectPtr<AActor>, float> DotDamagePerTick;
	TMap<TWeakObjectPtr<ACharacter>, FTimerHandle> SlowTimers;
	TMap<TWeakObjectPtr<ACharacter>, float> OriginalSpeeds;
	bool bCombatAttackActive;
	bool bCombatDead;
	bool bCombatHitReact;
	int32 CombatAttackIndex;
	FTimerHandle NativeAttackTimer;
	FTimerHandle NativeHitReactTimer;
	void TickDamageOverTime(TWeakObjectPtr<AActor> Target);
	void RestoreMovementSpeed(TWeakObjectPtr<ACharacter> Target);
};

UCLASS(Blueprintable, BlueprintType)
class VC_LASTRELIC_API URelicCombatAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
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
	virtual bool PerformAttack(int32 AttackIndex, AActor* Target) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float GravityDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float GravityDotDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") int32 GravityDotTicks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float GravitySlowMultiplier;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float GravitySlowDuration;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float MeteorDirectDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float MeteorRadius;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float MeteorRadialDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Gideon") float MeteorBurnDamage;
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API AGreystoneCombatantCharacter : public ARelicCombatantCharacter
{
	GENERATED_BODY()
public:
	AGreystoneCombatantCharacter();
	virtual bool PerformAttack(int32 AttackIndex, AActor* Target) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Greystone") float NativeSwordDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Greystone") float NativeStamina;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Greystone") float NativeAttackStaminaCost;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Greystone") float NativeSwordReach;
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
	virtual bool PerformAttack(int32 AttackIndex, AActor* Target) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll") float NativeHandSwipeDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll") float NativeOverheadDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll") float NativeChargeDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll") float NativePoisonDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll") float MeleeReach;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll") float OverheadRadius;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll") float ChargeImpulse;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll|Animation") FName AttackAnimationBool;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Troll|Animation") FName AttackIndexAnimationVariable;
	FTimerHandle AttackStateTimer;
private:
	void FinishTrollAttackAnimation();
};

UCLASS(Blueprintable)
class VC_LASTRELIC_API ARelicCombatAIController : public AAIController
{
	GENERATED_BODY()
public:
	ARelicCombatAIController();
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|AI") FName TargetActorKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|AI") FName TargetTag;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|AI") float AcquireTargetRadius;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|AI") float AttackRange;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|AI") float AttackCooldown;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|AI") class UBehaviorTree* BehaviorTreeAsset;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|AI") bool bUseBehaviorTree;
protected:
	virtual int32 ChooseAttack() const;
	AActor* FindTarget() const;
private:
	float TimeUntilAttack;
	bool bBehaviorTreeRunning;
	float TimeUntilTargetRefresh;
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
	UPROPERTY(EditAnywhere, Category="Blackboard") FName TargetKey;
	UPROPERTY(EditAnywhere, Category="Blackboard") FName DistanceKey;
	UPROPERTY(EditAnywhere, Category="Blackboard") FName AttackRangeKey;
	UPROPERTY(EditAnywhere, Category="Blackboard") FName AliveKey;
	UPROPERTY(EditAnywhere, Category="Blackboard") FName DeadKey;
	UPROPERTY(EditAnywhere, Category="Blackboard") FName AggroKey;
	UPROPERTY(EditAnywhere, Category="Combat") float AttackRange;
	UPROPERTY(EditAnywhere, Category="Combat") float AggroRange;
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
	UPROPERTY(EditAnywhere, Category="Blackboard") FBlackboardKeySelector TargetKey;
	UPROPERTY(EditAnywhere, Category="Combat") int32 AttackIndex;
	UPROPERTY(EditAnywhere, Category="Combat") float RecoveryTime;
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
