#include "RelicCombatAI.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Particles/ParticleSystem.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/EngineTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "InputCoreTypes.h"

namespace RelicAI
{
	static AActor* FindTaggedTarget(UWorld* World, FName Tag, const FVector& Origin, float Radius, const AActor* IgnoredActor = nullptr)
	{
		if (!World) return nullptr;
		// Prefer the controlled player pawn so a nearby duplicate/preview Greystone cannot steal aggro.
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
		if (IsValid(PlayerPawn) && PlayerPawn != IgnoredActor && !PlayerPawn->IsActorBeingDestroyed())
		{
			const ARelicCombatantCharacter* PlayerCombatant = Cast<ARelicCombatantCharacter>(PlayerPawn);
			if ((!PlayerCombatant || PlayerCombatant->IsCombatantAlive()) &&
				FVector::DistSquared(Origin, PlayerPawn->GetActorLocation()) <= FMath::Square(Radius)) return PlayerPawn;
		}
		TArray<AActor*> Candidates;
		if (!Tag.IsNone()) UGameplayStatics::GetAllActorsWithTag(World, Tag, Candidates);
		AActor* Best = nullptr;
		float BestDistanceSq = FMath::Square(Radius);
		for (AActor* Candidate : Candidates)
		{
			if (!IsValid(Candidate) || Candidate == IgnoredActor || Candidate->IsActorBeingDestroyed()) continue;
			const ARelicCombatantCharacter* Combatant = Cast<ARelicCombatantCharacter>(Candidate);
			if (Combatant && !Combatant->IsCombatantAlive()) continue;
			const float DistanceSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
			if (DistanceSq <= BestDistanceSq)
			{
				BestDistanceSq = DistanceSq;
				Best = Candidate;
			}
		}
		if (Best) return Best;

		// Also recognize the project's existing Greystone Blueprint by its generated class or actor name.
		TArray<AActor*> Characters;
		UGameplayStatics::GetAllActorsOfClass(World, ACharacter::StaticClass(), Characters);
		for (AActor* Candidate : Characters)
		{
			if (!IsValid(Candidate) || Candidate == IgnoredActor || Candidate->IsActorBeingDestroyed()) continue;
			const FString ClassName = Candidate->GetClass()->GetName();
			const FString ActorName = Candidate->GetName();
			if (!ClassName.Contains(TEXT("Greystone"), ESearchCase::IgnoreCase) &&
				!ActorName.Contains(TEXT("Greystone"), ESearchCase::IgnoreCase)) continue;
			if (const ARelicCombatantCharacter* Combatant = Cast<ARelicCombatantCharacter>(Candidate))
				if (!Combatant->IsCombatantAlive()) continue;
			const float DistanceSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
			if (DistanceSq <= BestDistanceSq)
			{
				BestDistanceSq = DistanceSq;
				Best = Candidate;
			}
		}
		if (Best) return Best;

		// The player may still use the original Greystone Blueprint without the native CombatantTag.
		if (!IsValid(PlayerPawn) || PlayerPawn == IgnoredActor || PlayerPawn->IsActorBeingDestroyed()) return nullptr;
		if (const ARelicCombatantCharacter* Combatant = Cast<ARelicCombatantCharacter>(PlayerPawn))
			if (!Combatant->IsCombatantAlive()) return nullptr;
		return FVector::DistSquared(Origin, PlayerPawn->GetActorLocation()) <= BestDistanceSq ? PlayerPawn : nullptr;
	}

 static bool HasBlackboardKey(UBlackboardComponent* Blackboard, const FName Key)
	{
		return Blackboard && !Key.IsNone() && Blackboard->GetKeyID(Key) != FBlackboard::InvalidKey;
	}
}

ARelicCombatantCharacter::ARelicCombatantCharacter()
	: NativeMaxHealth(500.0f), NativeHealth(500.0f), DamageReduction(0.0f), CombatantTag(NAME_None),
	  AttackCollisionRadius(65.0f), bCombatAttackActive(false), bCombatDead(false), bCombatHitReact(false), CombatAttackIndex(0)
{
	PrimaryActorTick.bCanEverTick = false;
}

void ARelicCombatantCharacter::BeginPlay()
{
	Super::BeginPlay();
	NativeHealth = FMath::Clamp(NativeHealth <= 0.0f ? NativeMaxHealth : NativeHealth, 0.0f, NativeMaxHealth);
	if (!CombatantTag.IsNone() && !Tags.Contains(CombatantTag)) Tags.Add(CombatantTag);
}

float ARelicCombatantCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Applied <= 0.0f || NativeHealth <= 0.0f) return 0.0f;
	const float Mitigated = Applied * (1.0f - FMath::Clamp(DamageReduction, 0.0f, 0.9f));
	NativeHealth = FMath::Max(0.0f, NativeHealth - Mitigated);
	BeginHitReact(0.45f);
	if (NativeHealth <= 0.0f)
	{
		bCombatDead = true;
		bCombatAttackActive = false;
		GetWorldTimerManager().ClearTimer(NativeAttackTimer);
		GetCharacterMovement()->DisableMovement();
		SetActorEnableCollision(false);
	}
	return Mitigated;
}

bool ARelicCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	return false;
}

bool ARelicCombatantCharacter::DealDamage(AActor* Target, float Damage, const FVector& Origin, float Radius)
{
	if (!IsValid(Target) || Target == this || Damage <= 0.0f || !IsCombatantAlive()) return false;
	AController* InstigatorController = GetController();
	if (Radius > 0.0f)
	{
		TArray<AActor*> IgnoreActors;
		IgnoreActors.Add(this);
		return UGameplayStatics::ApplyRadialDamage(this, Damage, Origin, Radius, UDamageType::StaticClass(),
			IgnoreActors, this, InstigatorController, true);
	}
	else
	{
		const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.55f : 70.0f;
		const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, HalfHeight);
		if (!AttackTraceHits(Target, Start, Target->GetActorLocation(), AttackCollisionRadius)) return false;
		UGameplayStatics::ApplyDamage(Target, Damage, InstigatorController, this, UDamageType::StaticClass());
		return true;
	}
	return false;
}

bool ARelicCombatantCharacter::AttackTraceHits(AActor* Target, const FVector& Start, const FVector& End, float Radius) const
{
	if (!GetWorld() || !IsValid(Target)) return false;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RelicAttackTrace), false, this);
	Params.AddIgnoredActor(this);
	TArray<FHitResult> Hits;
	const FCollisionShape Shape = FCollisionShape::MakeSphere(FMath::Max(1.0f, Radius));
	GetWorld()->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, ECC_Pawn, Shape, Params);
	for (const FHitResult& Hit : Hits)
		if (Hit.GetActor() == Target) return true;
	// Some legacy character Blueprints ignore ECC_Pawn queries; retain collision blocking while
	// allowing the selected target to be hit when it does not respond to the pawn trace channel.
	Params.AddIgnoredActor(Target);
	FHitResult BlockingHit;
	return !GetWorld()->LineTraceSingleByChannel(BlockingHit, Start, End, ECC_Visibility, Params);
}

void ARelicCombatantCharacter::PlayAttackMontage(UAnimMontage* Montage, float Rate)
{
	if (Montage && GetMesh() && GetMesh()->GetAnimInstance())
		GetMesh()->GetAnimInstance()->Montage_Play(Montage, FMath::Max(0.1f, Rate));
}

void ARelicCombatantCharacter::PlayAttackSequence(UAnimSequence* Sequence, float Rate)
{
	if (!Sequence || !GetMesh() || !GetMesh()->GetAnimInstance()) return;
	GetMesh()->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"),
		0.12f, 0.18f, FMath::Max(0.1f, Rate), 1);
}

void ARelicCombatantCharacter::SpawnAttackEffect(int32 AttackIndex, const FVector& Location, const FRotator& Rotation)
{
	if (AttackEffects.IsValidIndex(AttackIndex) && AttackEffects[AttackIndex])
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), AttackEffects[AttackIndex], Location, Rotation, true);
}

bool ARelicCombatantCharacter::SetAnimationBool(FName VariableName, bool Value)
{
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim) return false;
	if (FBoolProperty* Property = FindFProperty<FBoolProperty>(Anim->GetClass(), VariableName))
	{
		Property->SetPropertyValue_InContainer(Anim, Value);
		return true;
	}
	return false;
}

void ARelicCombatantCharacter::SetAnimationInt(FName VariableName, int32 Value)
{
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim) return;
	if (FIntProperty* Property = FindFProperty<FIntProperty>(Anim->GetClass(), VariableName))
		Property->SetPropertyValue_InContainer(Anim, Value);
}

void ARelicCombatantCharacter::BeginAttackAnimation(int32 AttackIndex, float Duration)
{
	bCombatAttackActive = true;
	CombatAttackIndex = AttackIndex;
	GetWorldTimerManager().ClearTimer(NativeAttackTimer);
	GetWorldTimerManager().SetTimer(NativeAttackTimer, this, &ARelicCombatantCharacter::FinishAttackAnimation,
		FMath::Max(0.15f, Duration), false);
}

void ARelicCombatantCharacter::BeginHitReact(float Duration)
{
	bCombatHitReact = true;
	GetWorldTimerManager().ClearTimer(NativeHitReactTimer);
	GetWorldTimerManager().SetTimer(NativeHitReactTimer, this, &ARelicCombatantCharacter::FinishHitReact,
		FMath::Max(0.1f, Duration), false);
}

void ARelicCombatantCharacter::FinishAttackAnimation()
{
	bCombatAttackActive = false;
}

void ARelicCombatantCharacter::FinishHitReact()
{
	bCombatHitReact = false;
}

void URelicCombatAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	APawn* Pawn = TryGetPawnOwner();
	if (!Pawn) return;
	const FVector Velocity = Pawn->GetVelocity();
	const float Speed = FVector(Velocity.X, Velocity.Y, 0.0f).Size();
	const float Direction = CalculateDirection(Velocity, Pawn->GetActorRotation());
	const ACharacter* Character = Cast<ACharacter>(Pawn);
	const bool bInAir = Character && Character->GetCharacterMovement() && Character->GetCharacterMovement()->IsFalling();
	const ARelicCombatantCharacter* Fighter = Cast<ARelicCombatantCharacter>(Pawn);
	auto SetFloat = [this](FName Name, float Value)
	{
		if (FFloatProperty* Property = FindFProperty<FFloatProperty>(GetClass(), Name)) Property->SetPropertyValue_InContainer(this, Value);
	};
	auto SetBool = [this](FName Name, bool Value)
	{
		if (FBoolProperty* Property = FindFProperty<FBoolProperty>(GetClass(), Name)) Property->SetPropertyValue_InContainer(this, Value);
	};
	auto SetInt = [this](FName Name, int32 Value)
	{
		if (FIntProperty* Property = FindFProperty<FIntProperty>(GetClass(), Name)) Property->SetPropertyValue_InContainer(this, Value);
	};
	SetFloat(TEXT("Speed"), Speed);
	SetFloat(TEXT("Direction"), Direction);
	SetFloat(TEXT("Air"), bInAir ? 1.0f : 0.0f);
	SetBool(TEXT("bIsInAir"), bInAir); SetBool(TEXT("IsInAir"), bInAir); SetBool(TEXT("isInAir"), bInAir);
	SetBool(TEXT("bIsAttacking"), Fighter && Fighter->IsAttackAnimationActive());
	SetBool(TEXT("IsAttacking"), Fighter && Fighter->IsAttackAnimationActive());
	SetBool(TEXT("isAttacking"), Fighter && Fighter->IsAttackAnimationActive());
	SetBool(TEXT("bIsHitReact"), Fighter && Fighter->IsHitReactActive());
	SetBool(TEXT("bIsDead"), Fighter && Fighter->IsDeadForAnimation());
	SetBool(TEXT("blnIsDead"), Fighter && Fighter->IsDeadForAnimation());
	SetBool(TEXT("IsDead"), Fighter && Fighter->IsDeadForAnimation());
	SetBool(TEXT("isDead"), Fighter && Fighter->IsDeadForAnimation());
	SetInt(TEXT("AttackCount"), Fighter ? Fighter->GetCombatAttackIndex() : 0);
	SetInt(TEXT("CurrentAttack"), Fighter ? Fighter->GetCombatAttackIndex() : 0);
	SetInt(TEXT("ComboAttackSave"), Fighter ? Fighter->GetCombatAttackIndex() : 0);
}

void ARelicCombatantCharacter::ApplyDamageOverTime(AActor* Target, float DamagePerTick, int32 Ticks, float Interval)
{
	if (!IsValid(Target) || DamagePerTick <= 0.0f || Ticks <= 0 || Interval <= 0.0f) return;
	const TWeakObjectPtr<AActor> Key(Target);
	if (FTimerHandle* Existing = DamageTimers.Find(Key)) GetWorldTimerManager().ClearTimer(*Existing);
	DotTicksRemaining.Add(Key, Ticks);
	DotDamagePerTick.Add(Key, DamagePerTick);
	FTimerHandle& Handle = DamageTimers.FindOrAdd(Key);
	GetWorldTimerManager().SetTimer(Handle,
		FTimerDelegate::CreateUObject(this, &ARelicCombatantCharacter::TickDamageOverTime, Key),
		Interval, true, Interval);
}

void ARelicCombatantCharacter::TickDamageOverTime(TWeakObjectPtr<AActor> Target)
{
	int32* Remaining = DotTicksRemaining.Find(Target);
	if (!Remaining || !Target.IsValid() || *Remaining <= 0)
	{
		if (FTimerHandle* Handle = DamageTimers.Find(Target)) GetWorldTimerManager().ClearTimer(*Handle);
		DamageTimers.Remove(Target);
		DotTicksRemaining.Remove(Target);
		DotDamagePerTick.Remove(Target);
		return;
	}
	const float* TickDamage = DotDamagePerTick.Find(Target);
	if (TickDamage) UGameplayStatics::ApplyDamage(Target.Get(), *TickDamage, GetController(), this, UDamageType::StaticClass());
	--(*Remaining);
}

void ARelicCombatantCharacter::ApplySlow(AActor* Target, float SpeedMultiplier, float Duration)
{
	ACharacter* Character = Cast<ACharacter>(Target);
	if (!Character || !Character->GetCharacterMovement() || Duration <= 0.0f) return;
	const TWeakObjectPtr<ACharacter> Key(Character);
	if (!OriginalSpeeds.Contains(Key)) OriginalSpeeds.Add(Key, Character->GetCharacterMovement()->MaxWalkSpeed);
	Character->GetCharacterMovement()->MaxWalkSpeed = OriginalSpeeds[Key] * FMath::Clamp(SpeedMultiplier, 0.1f, 1.0f);
	FTimerHandle& Handle = SlowTimers.FindOrAdd(Key);
	GetWorldTimerManager().ClearTimer(Handle);
	GetWorldTimerManager().SetTimer(Handle,
		FTimerDelegate::CreateUObject(this, &ARelicCombatantCharacter::RestoreMovementSpeed, Key), Duration, false);
}

void ARelicCombatantCharacter::RestoreMovementSpeed(TWeakObjectPtr<ACharacter> Target)
{
	if (Target.IsValid() && Target->GetCharacterMovement())
	{
		if (const float* Original = OriginalSpeeds.Find(Target)) Target->GetCharacterMovement()->MaxWalkSpeed = *Original;
	}
	OriginalSpeeds.Remove(Target);
	SlowTimers.Remove(Target);
}

AGideonCombatantCharacter::AGideonCombatantCharacter()
	: GravityDamage(24.0f), GravityDotDamage(9.0f), GravityDotTicks(3), GravitySlowMultiplier(0.4f),
	  GravitySlowDuration(2.0f), MeteorDirectDamage(32.0f), MeteorRadius(340.0f), MeteorRadialDamage(58.0f), MeteorBurnDamage(12.0f)
{
	NativeMaxHealth = 999.0f; NativeHealth = 999.0f; CombatantTag = TEXT("Gideon");
	AIControllerClass = AGideonCombatAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	AttackMontages.SetNum(2);
	static ConstructorHelpers::FObjectFinder<UAnimMontage> GravityMontage(TEXT("AnimMontage'/Game/ParagonGideon/Characters/Heroes/Gideon/Animations/Burden_Fast_Montage.Burden_Fast_Montage'"));
	if (GravityMontage.Succeeded()) AttackMontages[0] = GravityMontage.Object;
	static ConstructorHelpers::FObjectFinder<UAnimMontage> MeteorMontage(TEXT("AnimMontage'/Game/ParagonGideon/Characters/Heroes/Gideon/Animations/RMB_Cast_Montage.RMB_Cast_Montage'"));
	if (MeteorMontage.Succeeded()) AttackMontages[1] = MeteorMontage.Object;
	static ConstructorHelpers::FClassFinder<UAnimInstance> GideonCombatAnimBP(TEXT("/Game/Blueprints/ABP_GideonCombat_CPP"));
	if (GideonCombatAnimBP.Succeeded() && GetMesh())
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		GetMesh()->SetAnimInstanceClass(GideonCombatAnimBP.Class);
	}
	AttackEffects.SetNum(2);
	static ConstructorHelpers::FObjectFinder<UParticleSystem> GravityEffect(TEXT("ParticleSystem'/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Burden/FX/P_Burden_Cast.P_Burden_Cast'"));
	if (GravityEffect.Succeeded()) AttackEffects[0] = GravityEffect.Object;
	static ConstructorHelpers::FObjectFinder<UParticleSystem> MeteorEffect(TEXT("ParticleSystem'/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Meteor/FX/P_Meteor_Cast.P_Meteor_Cast'"));
	if (MeteorEffect.Succeeded()) AttackEffects[1] = MeteorEffect.Object;
}

bool AGideonCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	if (!IsCombatantAlive() || !IsValid(Target)) return false;
	if (AttackIndex < 0) AttackIndex = FMath::RandRange(0, 1);
	const float MontageLength = AttackMontages.IsValidIndex(AttackIndex) && AttackMontages[AttackIndex]
		? AttackMontages[AttackIndex]->GetPlayLength() : 1.0f;
	if (AttackMontages.IsValidIndex(AttackIndex)) PlayAttackMontage(AttackMontages[AttackIndex]);
	BeginAttackAnimation(AttackIndex, MontageLength);
	const FVector ImpactLocation = Target->GetActorLocation() + FVector(0.0f, 0.0f, 70.0f);
	const FRotator TargetDirection = (Target->GetActorLocation() - GetActorLocation()).Rotation();
	SpawnAttackEffect(AttackIndex, ImpactLocation, TargetDirection);
	if (AttackIndex == 0)
	{
		if (DealDamage(Target, GravityDamage, Target->GetActorLocation()))
		{
			ApplyDamageOverTime(Target, GravityDotDamage, GravityDotTicks, 1.0f);
			ApplySlow(Target, GravitySlowMultiplier, GravitySlowDuration);
		}
		return true;
	}
	if (AttackIndex == 1)
	{
		const FVector Impact = Target->GetActorLocation();
		const bool bDirectHit = DealDamage(Target, MeteorDirectDamage, Impact);
		const bool bAreaHit = DealDamage(Target, MeteorRadialDamage, Impact, MeteorRadius);
		if (bDirectHit || bAreaHit) ApplyDamageOverTime(Target, MeteorBurnDamage / 3.0f, 3, 1.0f);
		return true;
	}
	return false;
}

AGreystoneCombatantCharacter::AGreystoneCombatantCharacter()
	: NativeSwordDamage(36.2f), NativeStamina(100.0f), NativeAttackStaminaCost(15.0f), NativeSwordReach(220.0f), ComboIndex(0), LastAttackTime(-100.0f)
{
	NativeMaxHealth = 455.0f; NativeHealth = 455.0f; DamageReduction = 0.484f; CombatantTag = TEXT("Greystone");
	AttackMontages.SetNum(3);
	static ConstructorHelpers::FObjectFinder<UAnimMontage> SwordA(TEXT("AnimMontage'/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryA_Montage.Attack_PrimaryA_Montage'"));
	if (SwordA.Succeeded()) AttackMontages[0] = SwordA.Object;
	static ConstructorHelpers::FObjectFinder<UAnimMontage> SwordB(TEXT("AnimMontage'/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryB_Montage.Attack_PrimaryB_Montage'"));
	if (SwordB.Succeeded()) AttackMontages[1] = SwordB.Object;
	static ConstructorHelpers::FObjectFinder<UAnimMontage> SwordC(TEXT("AnimMontage'/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryC_Montage.Attack_PrimaryC_Montage'"));
	if (SwordC.Succeeded()) AttackMontages[2] = SwordC.Object;
	AttackEffects.SetNum(1);
	static ConstructorHelpers::FObjectFinder<UParticleSystem> SwordImpact(TEXT("ParticleSystem'/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/Primary/FX/P_Greystone_Primary_Impact.P_Greystone_Primary_Impact'"));
	if (SwordImpact.Succeeded()) AttackEffects[0] = SwordImpact.Object;
}

bool AGreystoneCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	if (!IsCombatantAlive() || !IsValid(Target) || NativeStamina < NativeAttackStaminaCost) return false;
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastAttackTime > 1.25f) ComboIndex = 0;
	const float Distance = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
	const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	if (Distance > NativeSwordReach || FVector::DotProduct(GetActorForwardVector(), ToTarget) < -0.15f) return false;
	NativeStamina = FMath::Max(0.0f, NativeStamina - NativeAttackStaminaCost);
	const int32 Current = AttackIndex >= 0 ? AttackIndex % 3 : ComboIndex;
	if (AttackMontages.IsValidIndex(Current)) PlayAttackMontage(AttackMontages[Current]);
	const float MontageLength = AttackMontages.IsValidIndex(Current) && AttackMontages[Current]
		? AttackMontages[Current]->GetPlayLength() : 0.8f;
	BeginAttackAnimation(Current, MontageLength);
	SpawnAttackEffect(0, Target->GetActorLocation(), Target->GetActorRotation());
	DealDamage(Target, NativeSwordDamage * (Current == 2 ? 1.25f : 1.0f), Target->GetActorLocation());
	ComboIndex = (Current + 1) % 3;
	LastAttackTime = Now;
	return true;
}

void AGreystoneCombatantCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (PlayerInputComponent)
		PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AGreystoneCombatantCharacter::InputAttack);
}

void AGreystoneCombatantCharacter::InputAttack()
{
	if (!GetWorld() || !IsCombatantAlive()) return;
	AActor* BestTarget = nullptr;
	float BestDistance = NativeSwordReach;
	const FName EnemyTags[] = { TEXT("Gideon"), TEXT("Troll") };
	for (const FName Tag : EnemyTags)
	{
		TArray<AActor*> Candidates;
		UGameplayStatics::GetAllActorsWithTag(GetWorld(), Tag, Candidates);
		for (AActor* Candidate : Candidates)
		{
			if (!IsValid(Candidate) || Candidate == this) continue;
			const float Distance = FVector::Dist(GetActorLocation(), Candidate->GetActorLocation());
			if (Distance < BestDistance) { BestDistance = Distance; BestTarget = Candidate; }
		}
	}
	if (BestTarget) PerformAttack(INDEX_NONE, BestTarget);
}

ATrollCombatantCharacter::ATrollCombatantCharacter()
	: NativeHandSwipeDamage(26.0f), NativeOverheadDamage(42.0f), NativeChargeDamage(34.0f), NativePoisonDamage(18.0f),
	  MeleeReach(240.0f), OverheadRadius(260.0f), ChargeImpulse(650.0f),
	  AttackAnimationBool(TEXT("bIsAttacking")), AttackIndexAnimationVariable(TEXT("AttackCount"))
{
	NativeMaxHealth = 873.0f; NativeHealth = 873.0f; DamageReduction = 0.47f; CombatantTag = TEXT("Troll");
	AIControllerClass = ATrollCombatAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	AttackSequences.SetNum(4);
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Swipe(TEXT("AnimSequence'/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_HandSwipe.ExoGame_Troll_Attack_HandSwipe'"));
	if (Swipe.Succeeded()) AttackSequences[0] = Swipe.Object;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Overhead(TEXT("AnimSequence'/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Overhead.ExoGame_Troll_Attack_Overhead'"));
	if (Overhead.Succeeded()) AttackSequences[1] = Overhead.Object;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Charge(TEXT("AnimSequence'/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Charge.ExoGame_Troll_Attack_Charge'"));
	if (Charge.Succeeded()) AttackSequences[2] = Charge.Object;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Poison(TEXT("AnimSequence'/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Vomit.ExoGame_Troll_Attack_Vomit'"));
	if (Poison.Succeeded()) AttackSequences[3] = Poison.Object;
}

bool ATrollCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	if (!IsCombatantAlive() || !IsValid(Target)) return false;
	const float Distance = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
	const int32 Index = AttackIndex >= 0 ? AttackIndex % 4 : FMath::RandRange(0, 3);
	if ((Index == 0 && Distance > MeleeReach) || (Index == 1 && Distance > OverheadRadius) ||
		(Index == 2 && Distance > MeleeReach * 2.5f) || (Index == 3 && Distance > 900.0f)) return false;
	SetAnimationBool(AttackAnimationBool, true);
	SetAnimationInt(AttackIndexAnimationVariable, Index);
	if (AttackSequences.IsValidIndex(Index) && AttackSequences[Index]) PlayAttackSequence(AttackSequences[Index]);
	if (AttackMontages.IsValidIndex(Index) && AttackMontages[Index]) PlayAttackMontage(AttackMontages[Index]);
	const float AnimationLength = AttackSequences.IsValidIndex(Index) && AttackSequences[Index]
		? AttackSequences[Index]->GetPlayLength() : (AttackMontages.IsValidIndex(Index) && AttackMontages[Index]
			? AttackMontages[Index]->GetPlayLength() : 1.0f);
	BeginAttackAnimation(Index, AnimationLength);
	GetWorldTimerManager().ClearTimer(AttackStateTimer);
	GetWorldTimerManager().SetTimer(AttackStateTimer,
		FTimerDelegate::CreateUObject(this, &ATrollCombatantCharacter::FinishTrollAttackAnimation),
		FMath::Max(0.2f, AnimationLength), false);
	const FVector Impact = Target->GetActorLocation();
	switch (Index)
	{
	case 0: // Club hand swipe
		DealDamage(Target, NativeHandSwipeDamage, Impact);
		return true;
	case 1: // Overhead slam
		DealDamage(Target, NativeOverheadDamage, Impact, OverheadRadius);
		return true;
	case 2: // Short, telegraphed charge
		if (DealDamage(Target, NativeChargeDamage, Impact)) if (ACharacter* HitCharacter = Cast<ACharacter>(Target))
			HitCharacter->LaunchCharacter(GetActorForwardVector() * ChargeImpulse + FVector(0,0,120.0f), true, true);
		return true;
	case 3: // Poison spit
		if (AttackTraceHits(Target, GetActorLocation() + FVector(0,0,80.0f), Impact, AttackCollisionRadius))
			ApplyDamageOverTime(Target, NativePoisonDamage / 3.0f, 3, 1.0f);
		return true;
	default:
		return false;
	}
}

void ATrollCombatantCharacter::FinishTrollAttackAnimation()
{
	SetAnimationBool(AttackAnimationBool, false);
}

ARelicCombatAIController::ARelicCombatAIController()
	: TargetActorKey(TEXT("TargetActor")), TargetTag(TEXT("Greystone")), AcquireTargetRadius(3000.0f),
	  AttackRange(240.0f), AttackCooldown(1.8f), BehaviorTreeAsset(nullptr), bUseBehaviorTree(true),
	  TimeUntilAttack(0.0f), bBehaviorTreeRunning(false), TimeUntilTargetRefresh(0.0f)
{
	PrimaryActorTick.bCanEverTick = true;
}

void ARelicCombatAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (ACharacter* PossessedCharacter = Cast<ACharacter>(InPawn))
	{
		PossessedCharacter->bUseControllerRotationYaw = false;
		if (UCharacterMovementComponent* Movement = PossessedCharacter->GetCharacterMovement())
		{
			Movement->bOrientRotationToMovement = false;
			Movement->bUseControllerDesiredRotation = true;
			Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
		}
	}
	bBehaviorTreeRunning = bUseBehaviorTree && BehaviorTreeAsset && RunBehaviorTree(BehaviorTreeAsset);
	if (UBlackboardComponent* BB = GetBlackboardComponent())
	{
		if (RelicAI::HasBlackboardKey(BB, TargetActorKey)) BB->SetValueAsObject(TargetActorKey, nullptr);
	}
	TimeUntilTargetRefresh = 0.0f;
}

void ARelicCombatAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TimeUntilAttack -= DeltaSeconds;
	TimeUntilTargetRefresh -= DeltaSeconds;
	if (TimeUntilTargetRefresh > 0.0f) return;
	TimeUntilTargetRefresh = 0.2f;
	APawn* Controlled = GetPawn();
	ARelicCombatantCharacter* Fighter = Cast<ARelicCombatantCharacter>(Controlled);
	if (!Fighter || !Fighter->IsCombatantAlive()) { StopMovement(); return; }
	AActor* Target = FindTarget();
	if (UBlackboardComponent* BB = GetBlackboardComponent())
		if (RelicAI::HasBlackboardKey(BB, TargetActorKey)) BB->SetValueAsObject(TargetActorKey, Target);
	if (!Target) { StopMovement(); return; }
	const float Distance = FVector::Dist(Controlled->GetActorLocation(), Target->GetActorLocation());
	SetFocus(Target);
	const FRotator AimRotation = (Target->GetActorLocation() - Controlled->GetActorLocation()).Rotation();
	SetControlRotation(FRotator(0.0f, AimRotation.Yaw, 0.0f));
	Controlled->SetActorRotation(FRotator(0.0f, AimRotation.Yaw, 0.0f));
	if (bBehaviorTreeRunning)
	{
		// Let a running tree keep control when it already has a path. If the tree has no MoveTo task,
		// the native controller still pursues the target instead of standing idle.
		if (Distance > AttackRange)
		{
			if (GetMoveStatus() != EPathFollowingStatus::Moving)
				MoveToActor(Target, FMath::Max(80.0f, AttackRange * 0.75f), true, true, true, nullptr, true);
		}
		else
		{
			StopMovement();
			SetFocus(Target);
		}
		return; // The Behavior Tree still owns attacks when enabled.
	}
	if (Distance > AttackRange)
	{
		MoveToActor(Target, FMath::Max(80.0f, AttackRange * 0.75f), true, true, true, nullptr, true);
		return;
	}
	StopMovement();
	if (TimeUntilAttack <= 0.0f && Fighter->PerformAttack(ChooseAttack(), Target)) TimeUntilAttack = AttackCooldown;
}

AActor* ARelicCombatAIController::FindTarget() const
{
	return RelicAI::FindTaggedTarget(GetWorld(), TargetTag, GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector,
		AcquireTargetRadius, GetPawn());
}

int32 ARelicCombatAIController::ChooseAttack() const
{
	return 0;
}

AGideonCombatAIController::AGideonCombatAIController()
{
	AttackRange = 900.0f;
	AttackCooldown = 2.4f;
}

int32 AGideonCombatAIController::ChooseAttack() const
{
	return FMath::RandRange(0, 1);
}

ATrollCombatAIController::ATrollCombatAIController()
{
	AttackRange = 260.0f;
	AttackCooldown = 2.2f;
}

int32 ATrollCombatAIController::ChooseAttack() const
{
	return FMath::RandRange(0, 3);
}

UBTS_RelicCombatState::UBTS_RelicCombatState()
	: TargetKey(TEXT("TargetActor")), DistanceKey(TEXT("DistanceToTarget")), AttackRangeKey(TEXT("bInAttackRange")),
	  AliveKey(TEXT("bIsAlive")), DeadKey(TEXT("bIsDead")), AggroKey(TEXT("bInAggroRange")),
	  AttackRange(240.0f), AggroRange(1400.0f)
{
	NodeName = TEXT("Relic Combat State (Target/Distance/Alive)");
	Interval = 0.2f;
	bNotifyTick = true;
}

void UBTS_RelicCombatState::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	AAIController* AI = OwnerComp.GetAIOwner();
	APawn* Pawn = AI ? AI->GetPawn() : nullptr;
	if (!BB || !Pawn) return;
	AActor* Target = Cast<AActor>(BB->GetValueAsObject(TargetKey));
	if (!IsValid(Target)) Target = RelicAI::FindTaggedTarget(Pawn->GetWorld(), TEXT("Greystone"), Pawn->GetActorLocation(), AggroRange, Pawn);
	if (RelicAI::HasBlackboardKey(BB, TargetKey)) BB->SetValueAsObject(TargetKey, Target);
	const float Distance = Target ? FVector::Dist(Pawn->GetActorLocation(), Target->GetActorLocation()) : TNumericLimits<float>::Max();
	const ARelicCombatantCharacter* Fighter = Cast<ARelicCombatantCharacter>(Pawn);
	const bool bAlive = !Fighter || Fighter->IsCombatantAlive();
	if (RelicAI::HasBlackboardKey(BB, DistanceKey)) BB->SetValueAsFloat(DistanceKey, Distance);
	if (RelicAI::HasBlackboardKey(BB, AttackRangeKey)) BB->SetValueAsBool(AttackRangeKey, Target && Distance <= AttackRange);
	if (RelicAI::HasBlackboardKey(BB, AliveKey)) BB->SetValueAsBool(AliveKey, bAlive);
	if (RelicAI::HasBlackboardKey(BB, DeadKey)) BB->SetValueAsBool(DeadKey, !bAlive);
	if (RelicAI::HasBlackboardKey(BB, AggroKey)) BB->SetValueAsBool(AggroKey, Target && Distance <= AggroRange);
}

UBTS_GideonCombatState::UBTS_GideonCombatState()
{
	AliveKey = TEXT("is alive");
	AttackRange = 260.0f;
	AggroRange = 1800.0f;
}

UBTS_TrollCombatState::UBTS_TrollCombatState()
{
	AliveKey = TEXT("bIsAlive");
	AttackRange = 240.0f;
	AggroRange = 1400.0f;
}

UBTT_RelicAttack::UBTT_RelicAttack()
	: AttackIndex(INDEX_NONE), RecoveryTime(1.0f), ActiveOwner(nullptr)
{
	bCreateNodeInstance = true;
	NodeName = TEXT("Perform Relic Attack");
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTT_RelicAttack, TargetKey), AActor::StaticClass());
}

EBTNodeResult::Type UBTT_RelicAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AI = OwnerComp.GetAIOwner();
	ARelicCombatantCharacter* Fighter = AI ? Cast<ARelicCombatantCharacter>(AI->GetPawn()) : nullptr;
	AActor* Target = Cast<AActor>(OwnerComp.GetBlackboardComponent()->GetValueAsObject(TargetKey.SelectedKeyName));
	if (!Fighter || !Fighter->IsCombatantAlive() || !IsValid(Target) || !Fighter->PerformAttack(AttackIndex, Target))
		return EBTNodeResult::Failed;
	ActiveOwner = &OwnerComp;
	if (RecoveryTime <= 0.0f) return EBTNodeResult::Succeeded;
	OwnerComp.GetWorld()->GetTimerManager().SetTimer(CompletionTimer,
		FTimerDelegate::CreateUObject(this, &UBTT_RelicAttack::FinishAttackTask), RecoveryTime, false);
	return EBTNodeResult::InProgress;
}

void UBTT_RelicAttack::FinishAttackTask()
{
	if (ActiveOwner.IsValid()) FinishLatentTask(*ActiveOwner.Get(), EBTNodeResult::Succeeded);
	ActiveOwner.Reset();
}

EBTNodeResult::Type UBTT_RelicAttack::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (UWorld* World = OwnerComp.GetWorld()) World->GetTimerManager().ClearTimer(CompletionTimer);
	ActiveOwner.Reset();
	return EBTNodeResult::Aborted;
}

UBTT_GideonAttack::UBTT_GideonAttack()
{
	NodeName = TEXT("Gideon Spell Attack (0 Gravity / 1 Meteor)");
	RecoveryTime = 1.8f;
}

UBTT_TrollAttack::UBTT_TrollAttack()
{
	NodeName = TEXT("Troll Club Attack (0 Swipe / 1 Slam / 2 Charge / 3 Poison)");
	RecoveryTime = 2.2f;
}
