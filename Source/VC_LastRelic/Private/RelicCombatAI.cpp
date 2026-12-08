#include "RelicCombatAI.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyAllTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace RelicAI
{
	static bool HasBlackboardKey(const UBlackboardComponent* BB, const FName& KeyName)
	{
		return BB && !KeyName.IsNone() && BB->GetKeyID(KeyName) != FBlackboard::InvalidKey;
	}

	static float GetActorCapsuleRadius(const AActor* Actor)
	{
		if (const ACharacter* Char = Cast<ACharacter>(Actor))
		{
			if (const UCapsuleComponent* Cap = Char->GetCapsuleComponent())
			{
				return FMath::Max(20.0f, Cap->GetScaledCapsuleRadius());
			}
		}
		return 34.0f;
	}

	static float ComputeCapsuleAllowance(const AActor* ActorA, const AActor* ActorB)
	{
		const float Sum = GetActorCapsuleRadius(ActorA) + GetActorCapsuleRadius(ActorB);
		return FMath::Max(0.0f, Sum - 70.0f);
	}

	static bool ReadActorBoolAny(const UObject* Obj, const TArray<FName>& Names, bool& OutVal)
	{
		if (!IsValid(Obj))
		{
			return false;
		}
		UClass* Cls = Obj->GetClass();
		for (const FName& Name : Names)
		{
			if (FBoolProperty* Prop = FindFProperty<FBoolProperty>(Cls, Name))
			{
				OutVal = Prop->GetPropertyValue_InContainer(Obj);
				return true;
			}
		}
		return false;
	}

	static bool ReadActorFloatAny(const UObject* Obj, const TArray<FName>& Names, float& OutVal)
	{
		if (!IsValid(Obj))
		{
			return false;
		}
		UClass* Cls = Obj->GetClass();
		for (const FName& Name : Names)
		{
			if (FNumericProperty* Prop = FindFProperty<FNumericProperty>(Cls, Name))
			{
				const void* Ptr = Prop->ContainerPtrToValuePtr<void>(Obj);
				if (Prop->IsFloatingPoint())
				{
					OutVal = static_cast<float>(Prop->GetFloatingPointPropertyValue(Ptr));
					return true;
				}
				if (Prop->IsInteger())
				{
					OutVal = static_cast<float>(Prop->GetSignedIntPropertyValue(Ptr));
					return true;
				}
			}
		}
		return false;
	}

	static bool IsActorAliveForAI(AActor* Candidate)
	{
		if (!IsValid(Candidate))
		{
			return false;
		}

		if (const ARelicCombatantCharacter* Combatant = Cast<ARelicCombatantCharacter>(Candidate))
		{
			return Combatant->IsCombatantAlive();
		}

		static const TArray<FName> DeadNames = {
			FName(TEXT("bCombatDead")),
			FName(TEXT("bIsDead")),
			FName(TEXT("blnIsDead")),
			FName(TEXT("IsDead")),
			FName(TEXT("bDead")),
			FName(TEXT("Dead"))
		};
		bool bDead = false;
		if (ReadActorBoolAny(Candidate, DeadNames, bDead) && bDead)
		{
			return false;
		}

		static const TArray<FName> HpNames = {
			FName(TEXT("life")),
			FName(TEXT("Life")),
			FName(TEXT("Health")),
			FName(TEXT("CurrentHealth")),
			FName(TEXT("HP")),
			FName(TEXT("NativeHealth"))
		};
		float Hp = 0.0f;
		if (ReadActorFloatAny(Candidate, HpNames, Hp) && Hp <= 0.0f)
		{
			return false;
		}

		return true;
	}

	static AActor* FindTaggedTarget(UWorld* World, const FName& Tag, const FVector& Origin, float MaxRadius, AActor* IgnoreActor)
	{
		if (!World)
		{
			return nullptr;
		}

		if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
		{
			if (APawn* PlayerPawn = PC->GetPawn())
			{
				if (PlayerPawn != IgnoreActor &&
					IsActorAliveForAI(PlayerPawn) &&
					FVector::Dist2D(Origin, PlayerPawn->GetActorLocation()) <= MaxRadius)
				{
					return PlayerPawn;
				}
			}
		}

		AActor* BestActor = nullptr;
		float BestDistSq = MaxRadius * MaxRadius;

		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Candidate = *It;
			if (!IsValid(Candidate) || Candidate == IgnoreActor || !IsActorAliveForAI(Candidate))
			{
				continue;
			}

			const bool bMatchesTag = !Tag.IsNone() && Candidate->ActorHasTag(Tag);
			const bool bIsPlayer = FRelicRewardHelpers::IsPlayerControlledCombatActor(Candidate);
			if (!bMatchesTag && !bIsPlayer)
			{
				continue;
			}

			const float DistSq = FVector::DistSquaredXY(Origin, Candidate->GetActorLocation());
			if (DistSq <= BestDistSq)
			{
				BestDistSq = DistSq;
				BestActor = Candidate;
			}
		}

		return BestActor;
	}

	static FVector FindGroundPoint(UWorld* World, const FVector& ReferencePos, AActor* IgnoreActor)
	{
		if (!World)
		{
			return ReferencePos;
		}

		FHitResult Hit;
		FCollisionQueryParams Params;
		if (IsValid(IgnoreActor))
		{
			Params.AddIgnoredActor(IgnoreActor);
		}
		if (World->LineTraceSingleByChannel(Hit, ReferencePos + FVector(0, 0, 220.0f), ReferencePos - FVector(0, 0, 900.0f), ECC_Visibility, Params))
		{
			return Hit.ImpactPoint;
		}
		return ReferencePos;
	}
}

ARelicCombatantCharacter::ARelicCombatantCharacter()
	: NativeMaxHealth(1000.0f),
	  NativeHealth(1000.0f),
	  DamageReduction(0.10f),
	  CombatantTag(NAME_None),
	  AttackCollisionRadius(130.0f),
	  SinkSpeed(28.0f),
	  CorpseLifetime(3.5f),
	  AttackAnimationEndTime(0.0f),
	  bCombatDead(false),
	  bCombatAttackActive(false),
	  bCombatHitReact(false),
	  CombatAttackIndex(0)
{
	PrimaryActorTick.bCanEverTick = false;
	SetCanBeDamaged(true);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = true;
		Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	}
}

void ARelicCombatantCharacter::BeginPlay()
{
	Super::BeginPlay();
	SetCanBeDamaged(true);

	if (!CombatantTag.IsNone() && !Tags.Contains(CombatantTag))
	{
		Tags.Add(CombatantTag);
	}

	NativeMaxHealth = FMath::Max(1.0f, NativeMaxHealth);
	NativeHealth = FMath::Max(1.0f, NativeMaxHealth);
	bCombatDead = false;
	bCombatAttackActive = false;
	bCombatHitReact = false;
	CombatAttackIndex = 0;

	TArray<FName> MaxHpNames;
	MaxHpNames.Add(FName(TEXT("MaxHealth")));
	MaxHpNames.Add(FName(TEXT("max life")));
	MaxHpNames.Add(FName(TEXT("MaxLife")));
	FRelicRewardHelpers::WriteNumericProperty(this, MaxHpNames, NativeMaxHealth);

	TArray<FName> HpNames;
	HpNames.Add(FName(TEXT("Health")));
	HpNames.Add(FName(TEXT("life")));
	HpNames.Add(FName(TEXT("Life")));
	FRelicRewardHelpers::WriteNumericProperty(this, HpNames, NativeHealth);

	SetAnimationBool(FName(TEXT("bIsDead")), false);
	SetAnimationBool(FName(TEXT("bIsAttacking")), false);
	SetAnimationBool(FName(TEXT("bIsHitReact")), false);

	EnsurePlayerInventoryAttached();
}

void ARelicCombatantCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		for (FTimerHandle& Handle : ActiveDotTimers)
		{
			World->GetTimerManager().ClearTimer(Handle);
		}
		World->GetTimerManager().ClearTimer(DeathSinkTimer);
		World->GetTimerManager().ClearTimer(HitReactTimer);
	}
	ActiveDotTimers.Empty();
	CleanupManagedEmitters();
	Super::EndPlay(EndPlayReason);
}

void ARelicCombatantCharacter::EnsurePlayerInventoryAttached()
{
	if (UWorld* World = GetWorld())
	{
		if (AActor* PlayerActor = FRelicRewardHelpers::FindPrimaryPlayerActor(World))
		{
			FRelicRewardHelpers::GetOrCreatePlayerInventory(PlayerActor);
		}
	}
}

void ARelicCombatantCharacter::TrackManagedEmitter(UParticleSystemComponent* Emitter)
{
	if (IsValid(Emitter))
	{
		ManagedEmitters.Add(Emitter);
	}
}

void ARelicCombatantCharacter::CleanupManagedEmitters()
{
	for (const TWeakObjectPtr<UParticleSystemComponent>& WeakEmitter : ManagedEmitters)
	{
		if (WeakEmitter.IsValid())
		{
			UParticleSystemComponent* Comp = WeakEmitter.Get();
			Comp->DeactivateSystem();
			Comp->DestroyComponent();
		}
	}
	ManagedEmitters.Empty();
}

float ARelicCombatantCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float BaseApplied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (bCombatDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float Mitigated = FMath::Max(1.0f, DamageAmount * (1.0f - FMath::Clamp(DamageReduction, 0.0f, 0.85f)));
	NativeHealth = FMath::Max(0.0f, NativeHealth - Mitigated);

	TArray<FName> HpPropNames;
	HpPropNames.Add(FName(TEXT("Health")));
	HpPropNames.Add(FName(TEXT("life")));
	HpPropNames.Add(FName(TEXT("Life")));
	FRelicRewardHelpers::WriteNumericProperty(this, HpPropNames, NativeHealth);

	if (FRelicRewardHelpers::IsPlayerControlledCombatActor(this))
	{
		FRelicRewardHelpers::SyncPlayerHealthWidgets(this, NativeHealth, NativeMaxHealth);
	}

	if (NativeHealth <= 0.0f)
	{
		StartDeathSequence(DamageCauser ? DamageCauser : (EventInstigator ? EventInstigator->GetPawn() : nullptr));
	}
	else
	{
		TriggerHitReact();
	}

	return FMath::Max(BaseApplied, Mitigated);
}

bool ARelicCombatantCharacter::IsCombatantAlive() const
{
	return !bCombatDead && NativeHealth > 0.0f;
}

float ARelicCombatantCharacter::GetHealthPercent() const
{
	return NativeMaxHealth > 0.0f ? FMath::Clamp(NativeHealth / NativeMaxHealth, 0.0f, 1.0f) : 0.0f;
}

bool ARelicCombatantCharacter::IsAttackAnimationActive() const
{
	if (const UWorld* World = GetWorld())
	{
		return World->GetTimeSeconds() < AttackAnimationEndTime;
	}
	return bCombatAttackActive;
}

bool ARelicCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	return false;
}

void ARelicCombatantCharacter::BeginCombatAttackState(int32 AttackIdx, float Duration)
{
	CombatAttackIndex = AttackIdx;
	bCombatAttackActive = true;
	if (UWorld* World = GetWorld())
	{
		AttackAnimationEndTime = World->GetTimeSeconds() + FMath::Max(0.25f, Duration);
	}
}

void ARelicCombatantCharacter::StartDeathSequence(AActor* KillerActor)
{
	if (bCombatDead)
	{
		return;
	}
	bCombatDead = true;
	bCombatAttackActive = false;
	bCombatHitReact = false;
	AttackAnimationEndTime = 0.0f;

	if (UWorld* World = GetWorld())
	{
		for (FTimerHandle& Handle : ActiveDotTimers)
		{
			World->GetTimerManager().ClearTimer(Handle);
		}
		World->GetTimerManager().ClearTimer(HitReactTimer);
	}
	ActiveDotTimers.Empty();
	CleanupManagedEmitters();

	SetAnimationBool(FName(TEXT("bIsAttacking")), false);
	SetAnimationBool(FName(TEXT("bIsHitReact")), false);
	SetAnimationBool(FName(TEXT("bIsDead")), true);
	SetAnimationBool(FName(TEXT("blnIsDead")), true);
	SetAnimationBool(FName(TEXT("IsDead")), true);
	SetAnimationBool(FName(TEXT("isDead")), true);

	static const FName DeadPropNames[] = { FName(TEXT("bIsDead")), FName(TEXT("bDead")), FName(TEXT("Dead")), FName(TEXT("IsDead")) };
	for (const FName& DeadPropName : DeadPropNames)
	{
		if (FBoolProperty* DeadProp = FindFProperty<FBoolProperty>(GetClass(), DeadPropName))
		{
			DeadProp->SetPropertyValue_InContainer(this, true);
		}
	}

	if (AController* Ctrl = GetController())
	{
		Ctrl->StopMovement();
		if (AAIController* AICtrl = Cast<AAIController>(Ctrl))
		{
			AICtrl->ClearFocus(EAIFocusPriority::Gameplay);
		}
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
		{
			AnimInst->StopAllMontages(0.15f);
		}

		const FString ClassLower = GetClass()->GetName().ToLower();
		if (ClassLower.Contains(TEXT("gideon")))
		{
			PlayMontage(TEXT("/Game/ParagonGideon/Characters/Heroes/Gideon/Animations/Death_Back_Montage.Death_Back_Montage"), 1.0f);
		}
		else if (ClassLower.Contains(TEXT("troll")))
		{
			if (!MeshComp->GetAnimInstance() || MeshComp->GetAnimationMode() == EAnimationMode::AnimationSingleNode)
			{
				if (UAnimSequenceBase* DeathSeq = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_React_Death.ExoGame_Troll_React_Death")))
				{
					MeshComp->PlayAnimation(DeathSeq, false);
				}
			}
			else
			{
				PlayAttackSequence(TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_React_Death.ExoGame_Troll_React_Death"), 1.0f);
			}
		}
		else
		{
			PlayMontage(TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Death.Death"), 1.0f);
		}
	}

	if (!FRelicRewardHelpers::IsPlayerControlledCombatActor(this))
	{
		AActor* PlayerActor = IsValid(KillerActor) && FRelicRewardHelpers::IsPlayerControlledCombatActor(KillerActor)
			? KillerActor
			: FRelicRewardHelpers::FindPrimaryPlayerActor(GetWorld());
		FRelicRewardHelpers::SpawnChestForEnemyDeath(GetWorld(), GetActorLocation(), this, PlayerActor);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(DeathSinkTimer, this, &ARelicCombatantCharacter::StepDeathSink, 0.03f, true, 1.25f);
	}
	SetLifeSpan(FMath::Max(2.5f, CorpseLifetime));
}

void ARelicCombatantCharacter::StepDeathSink()
{
	AddActorWorldOffset(FVector(0.0f, 0.0f, -SinkSpeed * 0.03f), false);
}

bool ARelicCombatantCharacter::DealDamage(AActor* Target, float RawDamage, const FVector& ImpactLocation, float RadialRadius)
{
	if (RawDamage <= 0.0f)
	{
		return false;
	}

	bool bHitAny = false;
	if (RadialRadius > 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				AActor* Candidate = *It;
				if (!IsValid(Candidate) || Candidate == this || !RelicAI::IsActorAliveForAI(Candidate))
				{
					continue;
				}
				if (FRelicRewardHelpers::IsEnemyCombatActor(this) && FRelicRewardHelpers::IsEnemyCombatActor(Candidate))
				{
					continue;
				}
				if (!FRelicRewardHelpers::IsPlayerControlledCombatActor(Candidate) && !FRelicRewardHelpers::IsEnemyCombatActor(Candidate))
				{
					continue;
				}

				const float CapBonus = FMath::Max(0.0f, RelicAI::GetActorCapsuleRadius(Candidate) - 34.0f);
				const float Dist2D = FVector::Dist2D(ImpactLocation, Candidate->GetActorLocation());
				const float DeltaZ = FMath::Abs(ImpactLocation.Z - Candidate->GetActorLocation().Z);
				if (Dist2D <= (RadialRadius + CapBonus) && DeltaZ <= (RadialRadius + 160.0f))
				{
					const float NormDist = FMath::Clamp(Dist2D / FMath::Max(1.0f, RadialRadius), 0.0f, 1.0f);
					const float Falloff = FMath::Lerp(1.0f, 0.55f, NormDist);
					bool bKilled = false;
					if (FRelicRewardHelpers::ApplyDamageToTargetActor(Candidate, RawDamage * Falloff, this, GetController(), bKilled))
					{
						bHitAny = true;
					}
				}
			}
		}
		return bHitAny;
	}

	if (!IsValid(Target) || !RelicAI::IsActorAliveForAI(Target))
	{
		return false;
	}

	bool bKilled = false;
	return FRelicRewardHelpers::ApplyDamageToTargetActor(Target, RawDamage, this, GetController(), bKilled);
}

void ARelicCombatantCharacter::ApplyDamageOverTime(AActor* Target, float TickDamage, int32 TotalTicks, float IntervalSeconds, UParticleSystem* TickFX)
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(Target) || !RelicAI::IsActorAliveForAI(Target) || TickDamage <= 0.0f || TotalTicks <= 0)
	{
		return;
	}

	for (int32 TickIdx = 1; TickIdx <= TotalTicks; ++TickIdx)
	{
		FTimerHandle Handle;
		TWeakObjectPtr<AActor> WeakTarget(Target);
		TWeakObjectPtr<ARelicCombatantCharacter> WeakSelf(this);

		FTimerDelegate Delegate = FTimerDelegate::CreateLambda([WeakSelf, WeakTarget, TickDamage, TickFX]()
		{
			if (!WeakSelf.IsValid() || !WeakTarget.IsValid() || !WeakSelf->IsCombatantAlive())
			{
				return;
			}

			AActor* SafeTarget = WeakTarget.Get();
			if (!RelicAI::IsActorAliveForAI(SafeTarget))
			{
				return;
			}

			if (TickFX)
			{
				UParticleSystemComponent* SpawnedTickFX = UGameplayStatics::SpawnEmitterAtLocation(
					WeakSelf->GetWorld(),
					TickFX,
					SafeTarget->GetActorLocation() + FVector(0.0f, 0.0f, 55.0f),
					FRotator::ZeroRotator,
					FVector(0.85f),
					true
				);
				WeakSelf->TrackManagedEmitter(SpawnedTickFX);
			}

			bool bKilled = false;
			FRelicRewardHelpers::ApplyDamageToTargetActor(SafeTarget, TickDamage, WeakSelf.Get(), WeakSelf->GetController(), bKilled);
		});

		World->GetTimerManager().SetTimer(Handle, Delegate, IntervalSeconds * static_cast<float>(TickIdx), false);
		ActiveDotTimers.Add(Handle);
	}
}

float ARelicCombatantCharacter::PlayMontage(const TCHAR* AssetPath, float PlayRate)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return 0.0f;
	}

	UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, AssetPath);
	UAnimInstance* AnimInst = MeshComp->GetAnimInstance();
	if (Montage && AnimInst)
	{
		const float Length = AnimInst->Montage_Play(Montage, PlayRate);
		return Length > 0.0f ? (Length / FMath::Max(0.1f, PlayRate)) : 0.0f;
	}

	return 0.0f;
}

float ARelicCombatantCharacter::PlayAttackSequence(const TCHAR* AssetPath, float PlayRate)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return 0.0f;
	}

	if (UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, AssetPath))
	{
		if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
		{
			const float Len = AnimInst->Montage_Play(Montage, PlayRate);
			if (Len > 0.0f)
			{
				return Len / FMath::Max(0.1f, PlayRate);
			}
		}
	}

	if (UAnimSequenceBase* Seq = LoadObject<UAnimSequenceBase>(nullptr, AssetPath))
	{
		if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
		{
			if (UAnimMontage* DynMontage = AnimInst->PlaySlotAnimationAsDynamicMontage(
				Seq,
				FName(TEXT("DefaultSlot")),
				0.15f,
				0.15f,
				PlayRate,
				1
			))
			{
				return DynMontage->GetPlayLength() / FMath::Max(0.1f, PlayRate);
			}
		}
	}

	return 0.0f;
}

void ARelicCombatantCharacter::SetAnimationBool(const FName& VarName, bool bValue)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || VarName.IsNone())
	{
		return;
	}

	if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
	{
		if (FBoolProperty* Prop = FindFProperty<FBoolProperty>(AnimInst->GetClass(), VarName))
		{
			Prop->SetPropertyValue_InContainer(AnimInst, bValue);
		}
	}
}

void ARelicCombatantCharacter::SetAnimationInt(const FName& VarName, int32 Value)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || VarName.IsNone())
	{
		return;
	}

	if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
	{
		if (FNumericProperty* Prop = FindFProperty<FNumericProperty>(AnimInst->GetClass(), VarName))
		{
			void* Ptr = Prop->ContainerPtrToValuePtr<void>(AnimInst);
			if (Prop->IsInteger())
			{
				Prop->SetIntPropertyValue(Ptr, static_cast<int64>(Value));
			}
			else if (Prop->IsFloatingPoint())
			{
				Prop->SetFloatingPointPropertyValue(Ptr, static_cast<double>(Value));
			}
		}
	}
}

void ARelicCombatantCharacter::TriggerHitReact()
{
	if (bCombatDead)
	{
		return;
	}

	bCombatHitReact = true;
	SetAnimationBool(FName(TEXT("bIsHitReact")), true);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitReactTimer);
		World->GetTimerManager().SetTimer(HitReactTimer, this, &ARelicCombatantCharacter::FinishCombatantHitReact, 0.35f, false);
	}
}

void ARelicCombatantCharacter::FinishCombatantHitReact()
{
	bCombatHitReact = false;
	SetAnimationBool(FName(TEXT("bIsHitReact")), false);
}

bool ARelicCombatantCharacter::AttackTraceHits(AActor* Target, const FVector& Start, const FVector& End, float Radius) const
{
	if (!IsValid(Target) || !RelicAI::IsActorAliveForAI(Target))
	{
		return false;
	}

	const float TargetRadius = RelicAI::GetActorCapsuleRadius(Target);
	const float DistToSegment = FMath::PointDistToSegment(Target->GetActorLocation(), Start, End);
	return DistToSegment <= (Radius + TargetRadius + 30.0f);
}

URelicCombatAnimInstance::URelicCombatAnimInstance()
	: Speed(0.0f),
	  Direction(0.0f),
	  bIsMoving(false),
	  bIsInAir(false),
	  bIsAttacking(false),
	  AttackCount(0),
	  CurrentAttack(0),
	  bIsHitReact(false),
	  bIsDead(false)
{
}

void URelicCombatAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	APawn* Pawn = TryGetPawnOwner();
	if (!Pawn)
	{
		return;
	}

	const FVector Velocity = Pawn->GetVelocity();
	Speed = FVector(Velocity.X, Velocity.Y, 0.0f).Size();
	Direction = CalculateDirection(Velocity, Pawn->GetActorRotation());
	bIsMoving = Speed > 10.0f;

	const ACharacter* Char = Cast<ACharacter>(Pawn);
	bIsInAir = Char && Char->GetCharacterMovement() && Char->GetCharacterMovement()->IsFalling();

	if (const ARelicCombatantCharacter* Fighter = Cast<ARelicCombatantCharacter>(Pawn))
	{
		bIsAttacking = Fighter->IsAttackAnimationActive();
		bIsHitReact = Fighter->IsHitReactActive();
		bIsDead = Fighter->IsDeadForAnimation();
		AttackCount = Fighter->GetCombatAttackIndex();
		CurrentAttack = AttackCount;
	}
	else
	{
		static const TArray<FName> AttackBoolNames = { FName(TEXT("bIsAttacking")), FName(TEXT("IsAttacking")), FName(TEXT("isAttacking")) };
		static const TArray<FName> HitBoolNames = { FName(TEXT("bIsHitReact")), FName(TEXT("IsHitReact")) };
		static const TArray<FName> DeadBoolNames = { FName(TEXT("bIsDead")), FName(TEXT("blnIsDead")), FName(TEXT("IsDead")), FName(TEXT("bDead")) };
		static const TArray<FName> AttackIdxNames = { FName(TEXT("AttackCount")), FName(TEXT("CurrentAttack")), FName(TEXT("ComboAttackSave")) };

		bool TempBool = false;
		if (RelicAI::ReadActorBoolAny(Pawn, AttackBoolNames, TempBool))
		{
			bIsAttacking = TempBool;
		}
		if (RelicAI::ReadActorBoolAny(Pawn, HitBoolNames, TempBool))
		{
			bIsHitReact = TempBool;
		}
		if (RelicAI::ReadActorBoolAny(Pawn, DeadBoolNames, TempBool))
		{
			bIsDead = TempBool;
		}

		float TempIdx = 0.0f;
		if (RelicAI::ReadActorFloatAny(Pawn, AttackIdxNames, TempIdx))
		{
			AttackCount = FMath::RoundToInt(TempIdx);
			CurrentAttack = AttackCount;
		}
	}

	auto SyncFloat = [this](const FName& Name, float Val)
	{
		if (FFloatProperty* Prop = FindFProperty<FFloatProperty>(GetClass(), Name))
		{
			Prop->SetPropertyValue_InContainer(this, Val);
		}
	};
	auto SyncBool = [this](const FName& Name, bool Val)
	{
		if (FBoolProperty* Prop = FindFProperty<FBoolProperty>(GetClass(), Name))
		{
			Prop->SetPropertyValue_InContainer(this, Val);
		}
	};
	auto SyncInt = [this](const FName& Name, int32 Val)
	{
		if (FIntProperty* Prop = FindFProperty<FIntProperty>(GetClass(), Name))
		{
			Prop->SetPropertyValue_InContainer(this, Val);
		}
	};

	SyncFloat(FName(TEXT("Air")), bIsInAir ? 1.0f : 0.0f);
	SyncBool(FName(TEXT("IsInAir")), bIsInAir);
	SyncBool(FName(TEXT("isInAir")), bIsInAir);
	SyncBool(FName(TEXT("IsAttacking")), bIsAttacking);
	SyncBool(FName(TEXT("isAttacking")), bIsAttacking);
	SyncBool(FName(TEXT("blnIsDead")), bIsDead);
	SyncBool(FName(TEXT("IsDead")), bIsDead);
	SyncBool(FName(TEXT("isDead")), bIsDead);
	SyncInt(FName(TEXT("ComboAttackSave")), AttackCount);
}

AGideonCombatantCharacter::AGideonCombatantCharacter()
	: GravityDamage(22.0f),
	  GravityDotDamage(12.0f),
	  GravityDotTicks(3),
	  GravitySlowMultiplier(0.78f),
	  GravitySlowDuration(1.5f),
	  MeteorDirectDamage(45.0f),
	  MeteorRadius(320.0f),
	  MeteorRadialDamage(28.0f),
	  MeteorBurnDamage(12.0f),
	  MeteorCooldown(14.0f),
	  MeteorImpactDelay(0.85f),
	  PendingMeteorLocation(FVector::ZeroVector),
	  NextAllowedMeteorTime(0.0f)
{
	NativeMaxHealth = 1450.0f;
	NativeHealth = 1450.0f;
	DamageReduction = 0.15f;
	CombatantTag = TEXT("Gideon");
	AIControllerClass = AGideonCombatAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AGideonCombatantCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (!MeshComp->SkeletalMesh)
		{
			USkeletalMesh* GideonMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/ParagonGideon/Characters/Heroes/Gideon/Skins/Undertow/Meshes/Gideon_Undertow.Gideon_Undertow"));
			if (!GideonMesh)
			{
				GideonMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/ParagonGideon/Characters/Heroes/Gideon/Meshes/Gideon.Gideon"));
			}
			if (GideonMesh)
			{
				MeshComp->SetSkeletalMesh(GideonMesh);
			}
		}

		if (!MeshComp->GetAnimClass())
		{
			UClass* GideonABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Blueprints/ABP_GideonCombat_CPP.ABP_GideonCombat_CPP_C"));
			if (!GideonABP)
			{
				GideonABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/ParagonGideon/Characters/Heroes/Gideon/Gideon_AnimBlueprint.Gideon_AnimBlueprint_C"));
			}
			if (GideonABP)
			{
				MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				MeshComp->SetAnimInstanceClass(GideonABP);
			}
		}
	}

	if (!GetController())
	{
		SpawnDefaultController();
	}

	if (UWorld* World = GetWorld())
	{
		NextAllowedMeteorTime = World->GetTimeSeconds() + 5.0f;
	}
}

void AGideonCombatantCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MeteorImpactTimer);
	}
	RestoreAllSlows();
	Super::EndPlay(EndPlayReason);
}

void AGideonCombatantCharacter::StartDeathSequence(AActor* KillerActor)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MeteorImpactTimer);
	}
	RestoreAllSlows();
	Super::StartDeathSequence(KillerActor);
}

void AGideonCombatantCharacter::RestoreSlowedMovement(TWeakObjectPtr<UCharacterMovementComponent> MovementComp)
{
	if (float* OriginalSpeed = ActiveSlowOriginalSpeeds.Find(MovementComp))
	{
		if (MovementComp.IsValid())
		{
			MovementComp->MaxWalkSpeed = *OriginalSpeed;
		}
		ActiveSlowOriginalSpeeds.Remove(MovementComp);
	}

	if (FTimerHandle* Handle = ActiveSlowTimers.Find(MovementComp))
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(*Handle);
		}
		ActiveSlowTimers.Remove(MovementComp);
	}
}

void AGideonCombatantCharacter::RestoreAllSlows()
{
	if (UWorld* World = GetWorld())
	{
		for (auto& Pair : ActiveSlowTimers)
		{
			World->GetTimerManager().ClearTimer(Pair.Value);
		}
	}
	ActiveSlowTimers.Empty();

	for (const auto& Pair : ActiveSlowOriginalSpeeds)
	{
		if (Pair.Key.IsValid())
		{
			Pair.Key->MaxWalkSpeed = Pair.Value;
		}
	}
	ActiveSlowOriginalSpeeds.Empty();
}

bool AGideonCombatantCharacter::CanCastMeteor() const
{
	if (!IsCombatantAlive())
	{
		return false;
	}
	if (const UWorld* World = GetWorld())
	{
		return World->GetTimeSeconds() >= NextAllowedMeteorTime;
	}
	return true;
}

float AGideonCombatantCharacter::GetMeteorCooldownRemaining() const
{
	if (const UWorld* World = GetWorld())
	{
		return FMath::Max(0.0f, NextAllowedMeteorTime - World->GetTimeSeconds());
	}
	return 0.0f;
}

bool AGideonCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	if (!IsCombatantAlive() || !IsValid(Target) || !RelicAI::IsActorAliveForAI(Target) || IsAttackAnimationActive())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float CastDist2D = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());
	if (CastDist2D > 1450.0f)
	{
		return false;
	}

	int32 ResolvedAttack = AttackIndex;
	if (ResolvedAttack == 1 && !CanCastMeteor())
	{
		ResolvedAttack = 0;
	}

	const FRotator Facing = (Target->GetActorLocation() - GetActorLocation()).Rotation();
	SetActorRotation(FRotator(0.0f, Facing.Yaw, 0.0f));
	if (AController* Ctrl = GetController())
	{
		Ctrl->SetControlRotation(FRotator(0.0f, Facing.Yaw, 0.0f));
	}

	if (ResolvedAttack == 0)
	{
		const float Len = PlayMontage(TEXT("/Game/ParagonGideon/Characters/Heroes/Gideon/Animations/Burden_Fast_Montage.Burden_Fast_Montage"), 1.05f);
		BeginCombatAttackState(0, FMath::Max(0.65f, Len * 0.7f));
		SetAnimationInt(FName(TEXT("AttackCount")), 0);
		SetAnimationBool(FName(TEXT("bIsAttacking")), true);

		if (UParticleSystem* CastFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Burden/FX/P_Burden_Cast.P_Burden_Cast")))
		{
			TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, CastFX, GetActorLocation() + GetActorForwardVector() * 50.0f + FVector(0.0f, 0.0f, 70.0f), Facing, FVector(1.0f), true));
		}

		if (UParticleSystem* HitFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Burden/FX/P_Gideon_Burden_HitCharacter.P_Gideon_Burden_HitCharacter")))
		{
			TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, HitFX, Target->GetActorLocation() + FVector(0, 0, 50.0f), FRotator::ZeroRotator, FVector(1.0f), true));
		}

		const float ScaledDirect = FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.09f, 5.0f, 110.0f);
		const float ScaledTick = FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.025f, 2.0f, 35.0f);

		DealDamage(Target, ScaledDirect, Target->GetActorLocation());

		UParticleSystem* DotFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Burden/FX/P_Gideon_Burden_DoT.P_Gideon_Burden_DoT"));
		ApplyDamageOverTime(Target, ScaledTick, FMath::Max(1, GravityDotTicks), 0.85f, DotFX);

		if (ACharacter* TargetChar = Cast<ACharacter>(Target))
		{
			if (UCharacterMovementComponent* TargetMove = TargetChar->GetCharacterMovement())
			{
				TWeakObjectPtr<UCharacterMovementComponent> WeakMove(TargetMove);
				float BaseOriginalSpeed = TargetMove->MaxWalkSpeed;
				if (const float* ExistingOriginal = ActiveSlowOriginalSpeeds.Find(WeakMove))
				{
					BaseOriginalSpeed = *ExistingOriginal;
				}
				else
				{
					ActiveSlowOriginalSpeeds.Add(WeakMove, BaseOriginalSpeed);
				}

				if (FTimerHandle* ExistingTimer = ActiveSlowTimers.Find(WeakMove))
				{
					World->GetTimerManager().ClearTimer(*ExistingTimer);
				}

				TargetMove->MaxWalkSpeed = FMath::Max(220.0f, BaseOriginalSpeed * GravitySlowMultiplier);

				TWeakObjectPtr<AGideonCombatantCharacter> WeakSelf(this);
				FTimerHandle& SlowTimer = ActiveSlowTimers.FindOrAdd(WeakMove);
				World->GetTimerManager().SetTimer(
					SlowTimer,
					FTimerDelegate::CreateLambda([WeakSelf, WeakMove]()
					{
						if (WeakSelf.IsValid())
						{
							WeakSelf->RestoreSlowedMovement(WeakMove);
						}
						else if (WeakMove.IsValid())
						{
							WeakMove->MaxWalkSpeed = FMath::Max(WeakMove->MaxWalkSpeed, 500.0f);
						}
					}),
					FMath::Max(0.5f, GravitySlowDuration),
					false
				);
			}
		}
		return true;
	}

	if (ResolvedAttack == 1)
	{
		NextAllowedMeteorTime = World->GetTimeSeconds() + FMath::Max(8.0f, MeteorCooldown);

		const float Len = PlayMontage(TEXT("/Game/ParagonGideon/Characters/Heroes/Gideon/Animations/RMB_Cast_Montage.RMB_Cast_Montage"), 1.0f);
		BeginCombatAttackState(1, FMath::Max(0.95f, Len * 0.7f));
		SetAnimationInt(FName(TEXT("AttackCount")), 1);
		SetAnimationBool(FName(TEXT("bIsAttacking")), true);

		if (UParticleSystem* CastFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Meteor/FX/P_Meteor_Cast.P_Meteor_Cast")))
		{
			TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, CastFX, GetActorLocation() + FVector(0, 0, 90.0f), Facing, FVector(1.0f), true));
		}

		PendingMeteorTarget = Target;
		PendingMeteorLocation = RelicAI::FindGroundPoint(World, Target->GetActorLocation(), this);

		if (UParticleSystem* PortalFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Meteor/FX/P_Gideon_Meteor_Portal.P_Gideon_Meteor_Portal")))
		{
			TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, PortalFX, PendingMeteorLocation + FVector(0, 0, 440.0f), FRotator::ZeroRotator, FVector(1.0f), true));
		}

		if (UClass* MeteorBPClass = LoadClass<AActor>(nullptr, TEXT("/Game/BP_GideonMeteor.BP_GideonMeteor_C")))
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			SpawnParams.Instigator = this;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			const FVector MeteorStart = PendingMeteorLocation + FVector(0.0f, 0.0f, 440.0f);
			const FRotator DropRot = (PendingMeteorLocation - MeteorStart).Rotation();
			if (AActor* SpawnedMeteor = World->SpawnActor<AActor>(MeteorBPClass, MeteorStart, DropRot, SpawnParams))
			{
				TArray<FName> MeteorBpDmgNames;
				MeteorBpDmgNames.Add(FName(TEXT("BaseDamage")));
				MeteorBpDmgNames.Add(FName(TEXT("AreaDamage")));
				MeteorBpDmgNames.Add(FName(TEXT("DirectDamage")));
				MeteorBpDmgNames.Add(FName(TEXT("BurnDamage")));
				FRelicRewardHelpers::WriteNumericProperty(SpawnedMeteor, MeteorBpDmgNames, 0.0f);
				SpawnedMeteor->SetLifeSpan(3.0f);
			}
		}

		World->GetTimerManager().ClearTimer(MeteorImpactTimer);
		World->GetTimerManager().SetTimer(
			MeteorImpactTimer,
			this,
			&AGideonCombatantCharacter::ExecuteMeteorImpact,
			FMath::Max(0.45f, MeteorImpactDelay),
			false
		);
		return true;
	}

	return false;
}

void AGideonCombatantCharacter::ExecuteMeteorImpact()
{
	UWorld* World = GetWorld();
	if (!World || !IsCombatantAlive())
	{
		return;
	}

	bCombatAttackActive = false;
	SetAnimationBool(FName(TEXT("bIsAttacking")), false);

	if (UParticleSystem* ImpactFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Meteor/FX/P_Gideon_MeteorBigImpact.P_Gideon_MeteorBigImpact")))
	{
		TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, ImpactFX, PendingMeteorLocation, FRotator::ZeroRotator, FVector(1.0f), true));
	}

	AActor* ReferenceTarget = PendingMeteorTarget.Get();
	if (!IsValid(ReferenceTarget))
	{
		ReferenceTarget = FRelicRewardHelpers::FindPrimaryPlayerActor(World);
	}

	const float ScaledImpact = IsValid(ReferenceTarget)
		? FRelicRewardHelpers::ComputeScaledEnemyDamage(ReferenceTarget, 0.22f, 12.0f, 240.0f)
		: MeteorDirectDamage;
	const float ScaledBurnTick = IsValid(ReferenceTarget)
		? FRelicRewardHelpers::ComputeScaledEnemyDamage(ReferenceTarget, 0.035f, 3.0f, 45.0f)
		: MeteorBurnDamage;

	DealDamage(ReferenceTarget, ScaledImpact, PendingMeteorLocation, MeteorRadius);

	UParticleSystem* BurnFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Burden/FX/P_Gideon_Burden_DoT.P_Gideon_Burden_DoT"));
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == this || !RelicAI::IsActorAliveForAI(Candidate))
		{
			continue;
		}
		if (FRelicRewardHelpers::IsEnemyCombatActor(Candidate))
		{
			continue;
		}
		if (!FRelicRewardHelpers::IsPlayerControlledCombatActor(Candidate))
		{
			continue;
		}

		const float CapBonus = FMath::Max(0.0f, RelicAI::GetActorCapsuleRadius(Candidate) - 34.0f);
		if (FVector::Dist2D(PendingMeteorLocation, Candidate->GetActorLocation()) <= (MeteorRadius * 0.78f + CapBonus))
		{
			ApplyDamageOverTime(Candidate, ScaledBurnTick, 2, 1.0f, BurnFX);
		}
	}
}

AGreystoneCombatantCharacter::AGreystoneCombatantCharacter()
	: NativeSwordDamage(95.0f),
	  NativeStamina(100.0f),
	  NativeAttackStaminaCost(10.0f),
	  NativeSwordReach(260.0f),
	  ComboIndex(0),
	  LastAttackTime(-10.0f)
{
	NativeMaxHealth = 150.0f;
	NativeHealth = 150.0f;
	DamageReduction = 0.08f;
	CombatantTag = TEXT("Greystone");
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void AGreystoneCombatantCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindAction(TEXT("Attack"), IE_Pressed, this, &AGreystoneCombatantCharacter::InputAttack);
	}
}

void AGreystoneCombatantCharacter::InputAttack()
{
	if (URelicPlayerRewardInventoryComponent* Inv = FRelicRewardHelpers::GetOrCreatePlayerInventory(this))
	{
		Inv->PerformPlayerSwordAttack();
	}
}

bool AGreystoneCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	if (!IsCombatantAlive())
	{
		return false;
	}

	if (URelicPlayerRewardInventoryComponent* Inv = FRelicRewardHelpers::GetOrCreatePlayerInventory(this))
	{
		return Inv->PerformPlayerSwordAttack();
	}

	if (IsValid(Target) && RelicAI::IsActorAliveForAI(Target))
	{
		const float EffectiveReach = NativeSwordReach + RelicAI::ComputeCapsuleAllowance(this, Target);
		if (FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) <= EffectiveReach &&
			FMath::Abs(GetActorLocation().Z - Target->GetActorLocation().Z) <= 220.0f)
		{
			return DealDamage(Target, FRelicRewardHelpers::ComputePlayerSwordDamage(this), Target->GetActorLocation());
		}
	}
	return false;
}

ATrollCombatantCharacter::ATrollCombatantCharacter()
	: NativeHandSwipeDamage(22.0f),
	  NativeOverheadDamage(32.0f),
	  NativeChargeDamage(26.0f),
	  NativePoisonDamage(18.0f),
	  MeleeReach(260.0f),
	  OverheadRadius(240.0f),
	  ChargeImpulse(620.0f),
	  AttackAnimationBool(TEXT("bIsAttacking")),
	  AttackIndexAnimationVariable(TEXT("AttackCount")),
	  PendingAttackIndex(0)
{
	PrimaryActorTick.bCanEverTick = true;
	NativeMaxHealth = 950.0f;
	NativeHealth = 950.0f;
	DamageReduction = 0.12f;
	CombatantTag = TEXT("Troll");
	AIControllerClass = ATrollCombatAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void ATrollCombatantCharacter::PlayTrollSingleNodeAnim(const TCHAR* AssetPath, bool bLoop)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !AssetPath)
	{
		return;
	}

	const FString RequestedPath(AssetPath);
	if (bLoop && CurrentSingleNodeAnimPath == RequestedPath && MeshComp->IsPlaying())
	{
		return;
	}

	if (UAnimSequenceBase* Seq = LoadObject<UAnimSequenceBase>(nullptr, AssetPath))
	{
		MeshComp->PlayAnimation(Seq, bLoop);
		CurrentSingleNodeAnimPath = RequestedPath;
	}
}

void ATrollCombatantCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (!MeshComp->SkeletalMesh)
		{
			if (USkeletalMesh* TrollMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/LastRelic/AI_Troll/SK_Troll_Poison.SK_Troll_Poison")))
			{
				MeshComp->SetSkeletalMesh(TrollMesh);
			}
		}

		UClass* CurrentAnimClass = MeshComp->GetAnimClass();
		if (!CurrentAnimClass || CurrentAnimClass->GetName().Contains(TEXT("ABP_TrollCombat_CPP")))
		{
			if (UClass* TrollABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/LastRelic/AI_Troll/Troll_ABP.Troll_ABP_C")))
			{
				MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				MeshComp->SetAnimInstanceClass(TrollABP);
			}
		}

		if (!MeshComp->GetAnimInstance())
		{
			PlayTrollSingleNodeAnim(TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Idle_New.ExoGame_Troll_Idle_New"), true);
		}
	}

	if (!GetController())
	{
		SpawnDefaultController();
	}
}

void ATrollCombatantCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AttackStateTimer);
		World->GetTimerManager().ClearTimer(PendingAttackTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void ATrollCombatantCharacter::StartDeathSequence(AActor* KillerActor)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AttackStateTimer);
		World->GetTimerManager().ClearTimer(PendingAttackTimer);
	}
	CurrentSingleNodeAnimPath = TEXT("Death");
	Super::StartDeathSequence(KillerActor);
}

void ATrollCombatantCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bCombatDead)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	// SingleNode fallback if Troll_ABP is unassigned or failed to instantiate (e.g. broken asset)
	if (!MeshComp->GetAnimInstance() || MeshComp->GetAnimationMode() == EAnimationMode::AnimationSingleNode)
	{
		if (IsAttackAnimationActive())
		{
			return;
		}

		const float HorizontalSpeed = GetVelocity().Size2D();
		if (HorizontalSpeed > 25.0f)
		{
			PlayTrollSingleNodeAnim(TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Walk_Fwd.ExoGame_Troll_Walk_Fwd"), true);
		}
		else
		{
			PlayTrollSingleNodeAnim(TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Idle_New.ExoGame_Troll_Idle_New"), true);
		}
	}
}

bool ATrollCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	if (!IsCombatantAlive() || !IsValid(Target) || !RelicAI::IsActorAliveForAI(Target) || IsAttackAnimationActive())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	World->GetTimerManager().ClearTimer(AttackStateTimer);
	World->GetTimerManager().ClearTimer(PendingAttackTimer);

	const int32 Index = FMath::Clamp(AttackIndex, 0, 3);
	const int32 AnimBlendIndex = FMath::Clamp(Index, 0, 2);
	const FRotator Facing = (Target->GetActorLocation() - GetActorLocation()).Rotation();
	SetActorRotation(FRotator(0.0f, Facing.Yaw, 0.0f));
	if (AController* Ctrl = GetController())
	{
		Ctrl->SetControlRotation(FRotator(0.0f, Facing.Yaw, 0.0f));
	}

	const TCHAR* AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_HandSwipe.ExoGame_Troll_Attack_HandSwipe");
	float WindupDelay = 0.32f;
	if (Index == 1)
	{
		AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Overhead.ExoGame_Troll_Attack_Overhead");
		WindupDelay = 0.45f;
	}
	else if (Index == 2)
	{
		AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Charge.ExoGame_Troll_Attack_Charge");
		WindupDelay = 0.36f;
	}
	else if (Index == 3)
	{
		AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Vomit.ExoGame_Troll_Attack_Vomit");
		WindupDelay = 0.40f;
	}

	float LoadedSeqLength = 0.0f;
	if (UAnimSequenceBase* Seq = LoadObject<UAnimSequenceBase>(nullptr, AnimPath))
	{
		LoadedSeqLength = Seq->GetPlayLength();
	}

	float PlayedLength = 0.0f;
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && MeshComp->GetAnimInstance() && MeshComp->GetAnimationMode() != EAnimationMode::AnimationSingleNode)
	{
		PlayedLength = PlayAttackSequence(AnimPath, 1.0f);
		SetAnimationInt(AttackIndexAnimationVariable, AnimBlendIndex);
		SetAnimationInt(FName(TEXT("CurrentAttack")), AnimBlendIndex);
		SetAnimationBool(AttackAnimationBool, true);
		SetAnimationBool(FName(TEXT("IsAttacking")), true);
	}
	else
	{
		PlayTrollSingleNodeAnim(AnimPath, false);
		PlayedLength = LoadedSeqLength;
	}

	const float AnimationLength = FMath::Max(0.95f, PlayedLength > 0.0f ? PlayedLength : LoadedSeqLength);
	BeginCombatAttackState(AnimBlendIndex, AnimationLength * 0.78f);

	if (Index == 2)
	{
		const FVector Forward = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (!Forward.IsNearlyZero())
		{
			LaunchCharacter(Forward * 720.0f + FVector(0.0f, 0.0f, 30.0f), true, false);
		}
	}

	PendingAttackIndex = Index;
	PendingAttackTarget = Target;

	World->GetTimerManager().SetTimer(
		PendingAttackTimer,
		this,
		&ATrollCombatantCharacter::ExecutePendingTrollAttack,
		FMath::Min(WindupDelay, AnimationLength * 0.55f),
		false
	);

	World->GetTimerManager().SetTimer(
		AttackStateTimer,
		this,
		&ATrollCombatantCharacter::FinishTrollAttackAnimation,
		AnimationLength,
		false
	);

	return true;
}

void ATrollCombatantCharacter::ExecutePendingTrollAttack()
{
	if (!IsCombatantAlive())
	{
		return;
	}

	UWorld* World = GetWorld();
	AActor* Target = PendingAttackTarget.Get();
	if (!World || !IsValid(Target) || !RelicAI::IsActorAliveForAI(Target))
	{
		return;
	}

	const FVector MyLoc = GetActorLocation();
	const FVector TargetLoc = Target->GetActorLocation();
	const float Dist2D = FVector::Dist2D(MyLoc, TargetLoc);
	const float DeltaZ = FMath::Abs(MyLoc.Z - TargetLoc.Z);
	const float CapsuleBonus = RelicAI::ComputeCapsuleAllowance(this, Target);
	const FVector Forward2D = GetActorForwardVector().GetSafeNormal2D();
	const FVector ToTarget2D = (TargetLoc - MyLoc).GetSafeNormal2D();
	const float FacingDot = FVector::DotProduct(Forward2D, ToTarget2D);

	const float ReachLimit = (PendingAttackIndex == 3 ? 460.0f : FMath::Max(MeleeReach, 260.0f)) + CapsuleBonus + 45.0f;
	const float MinDot = (PendingAttackIndex == 1) ? -0.15f : (PendingAttackIndex == 3 ? 0.30f : 0.10f);

	const bool bTargetInAttackZone = (Dist2D <= ReachLimit && DeltaZ <= 220.0f && (Dist2D <= (130.0f + CapsuleBonus) || FacingDot >= MinDot));
	if (!bTargetInAttackZone && PendingAttackIndex != 1)
	{
		return;
	}

	UParticleSystem* HitFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/FXVarietyPack/Particles/P_ky_hit2.P_ky_hit2"));

	switch (PendingAttackIndex)
	{
	case 0: // Hand Swipe
		if (DealDamage(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.08f, 4.0f, 95.0f), TargetLoc))
		{
			if (HitFX)
			{
				TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, HitFX, TargetLoc + FVector(0.0f, 0.0f, 60.0f), FRotator::ZeroRotator, FVector(0.95f), true));
			}
		}
		break;

	case 1: // Overhead Slam (AoE centered forward of the Troll)
	{
		const FVector SlamOrigin = MyLoc + Forward2D * FMath::Min(150.0f, Dist2D);
		if (HitFX)
		{
			TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, HitFX, SlamOrigin + FVector(0.0f, 0.0f, 25.0f), FRotator::ZeroRotator, FVector(1.35f), true));
		}
		DealDamage(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.13f, 6.0f, 140.0f), SlamOrigin, OverheadRadius + CapsuleBonus);
		break;
	}

	case 2: // Charge + Knockback
		if (DealDamage(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.11f, 5.0f, 120.0f), TargetLoc))
		{
			if (HitFX)
			{
				TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, HitFX, TargetLoc + FVector(0.0f, 0.0f, 60.0f), FRotator::ZeroRotator, FVector(1.1f), true));
			}
			if (ACharacter* HitCharacter = Cast<ACharacter>(Target))
			{
				HitCharacter->LaunchCharacter(Forward2D * ChargeImpulse + FVector(0.0f, 0.0f, 110.0f), true, true);
			}
		}
		break;

	case 3: // Poison Vomit (cone trace + initial burst + 3 DoT ticks)
	{
		const FVector Start = MyLoc + FVector(0.0f, 0.0f, 80.0f);
		const FVector End = Start + Forward2D * 460.0f;
		if (AttackTraceHits(Target, Start, End, AttackCollisionRadius))
		{
			if (HitFX)
			{
				TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, HitFX, TargetLoc + FVector(0.0f, 0.0f, 60.0f), FRotator::ZeroRotator, FVector(1.0f), true));
			}
			DealDamage(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.06f, 3.0f, 60.0f), TargetLoc);
			ApplyDamageOverTime(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.035f, 2.0f, 40.0f), 3, 1.0f, HitFX);
		}
		break;
	}

	default:
		break;
	}
}

void ATrollCombatantCharacter::FinishTrollAttackAnimation()
{
	bCombatAttackActive = false;
	SetAnimationBool(AttackAnimationBool, false);
	SetAnimationBool(FName(TEXT("IsAttacking")), false);
	CurrentSingleNodeAnimPath.Empty();
}

ARelicCombatAIController::ARelicCombatAIController()
	: TargetActorKey(TEXT("TargetActor")),
	  TargetTag(TEXT("Greystone")),
	  AcquireTargetRadius(3000.0f),
	  AttackRange(240.0f),
	  AttackCooldown(2.0f),
	  BehaviorTreeAsset(nullptr),
	  bUseBehaviorTree(true),
	  TimeUntilAttack(0.0f),
	  bBehaviorTreeRunning(false),
	  TimeUntilTargetRefresh(0.0f),
	  TimeUntilMoveUpdate(0.0f)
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
		if (RelicAI::HasBlackboardKey(BB, TargetActorKey))
		{
			BB->SetValueAsObject(TargetActorKey, nullptr);
		}
	}
	CachedTarget.Reset();
	TimeUntilTargetRefresh = 0.0f;
	TimeUntilMoveUpdate = 0.0f;
	TimeUntilAttack = 0.25f;
}

void ARelicCombatAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TimeUntilAttack -= DeltaSeconds;
	TimeUntilTargetRefresh -= DeltaSeconds;
	TimeUntilMoveUpdate -= DeltaSeconds;

	APawn* Controlled = GetPawn();
	ARelicCombatantCharacter* Fighter = Cast<ARelicCombatantCharacter>(Controlled);
	if (!Fighter || !Fighter->IsCombatantAlive())
	{
		StopMovement();
		return;
	}

	if (TimeUntilTargetRefresh <= 0.0f || !CachedTarget.IsValid() || !RelicAI::IsActorAliveForAI(CachedTarget.Get()))
	{
		TimeUntilTargetRefresh = 0.2f;
		CachedTarget = FindTarget();
		if (UBlackboardComponent* BB = GetBlackboardComponent())
		{
			if (RelicAI::HasBlackboardKey(BB, TargetActorKey))
			{
				BB->SetValueAsObject(TargetActorKey, CachedTarget.Get());
			}
		}
	}

	AActor* Target = CachedTarget.Get();
	if (!IsValid(Target))
	{
		StopMovement();
		return;
	}

	const float Dist2D = FVector::Dist2D(Controlled->GetActorLocation(), Target->GetActorLocation());
	const float DeltaZ = FMath::Abs(Controlled->GetActorLocation().Z - Target->GetActorLocation().Z);
	const float EffectiveAttackRange = AttackRange + RelicAI::ComputeCapsuleAllowance(Controlled, Target);

	SetFocus(Target);
	const FRotator AimRotation = (Target->GetActorLocation() - Controlled->GetActorLocation()).Rotation();
	SetControlRotation(FRotator(0.0f, AimRotation.Yaw, 0.0f));

	if (Fighter->IsAttackAnimationActive())
	{
		StopMovement();
		return;
	}

	const bool bInAttackZone = (Dist2D <= EffectiveAttackRange && DeltaZ <= 240.0f);

	if (!bInAttackZone)
	{
		bool bNeedDirectMove = false;
		if (TimeUntilMoveUpdate <= 0.0f || GetMoveStatus() != EPathFollowingStatus::Moving)
		{
			const float AcceptRadius = FMath::Max(65.0f, EffectiveAttackRange * 0.72f);
			const EPathFollowingRequestResult::Type MoveResult = MoveToActor(Target, AcceptRadius, true, true, true, nullptr, true);
			TimeUntilMoveUpdate = 0.35f;
			bNeedDirectMove = (MoveResult == EPathFollowingRequestResult::Failed);
		}
		else if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			bNeedDirectMove = true;
		}

		if (bNeedDirectMove)
		{
			const FVector Dir2D = (Target->GetActorLocation() - Controlled->GetActorLocation()).GetSafeNormal2D();
			if (!Dir2D.IsNearlyZero())
			{
				Controlled->AddMovementInput(Dir2D, 1.0f);
			}
		}
		return;
	}

	StopMovement();

	if (bBehaviorTreeRunning)
	{
		// Watchdog: if BT decorators/tasks stall while in attack range, trigger attack directly
		if (TimeUntilAttack <= -(FMath::Max(1.0f, AttackCooldown * 0.6f)))
		{
			if (Fighter->PerformAttack(ChooseAttack(), Target))
			{
				TimeUntilAttack = AttackCooldown;
			}
		}
		return;
	}

	if (TimeUntilAttack <= 0.0f && Fighter->PerformAttack(ChooseAttack(), Target))
	{
		TimeUntilAttack = AttackCooldown;
	}
}

AActor* ARelicCombatAIController::FindTarget() const
{
	return RelicAI::FindTaggedTarget(
		GetWorld(),
		TargetTag,
		GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector,
		AcquireTargetRadius,
		GetPawn()
	);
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
	if (const AGideonCombatantCharacter* Gideon = Cast<AGideonCombatantCharacter>(GetPawn()))
	{
		if (Gideon->CanCastMeteor())
		{
			return 1;
		}
	}
	return 0;
}

ATrollCombatAIController::ATrollCombatAIController()
{
	AttackRange = 250.0f;
	AttackCooldown = 2.1f;
}

int32 ATrollCombatAIController::ChooseAttack() const
{
	return FMath::RandRange(0, 3);
}

UBTS_RelicCombatState::UBTS_RelicCombatState()
	: TargetKey(TEXT("TargetActor")),
	  DistanceKey(TEXT("DistanceToTarget")),
	  AttackRangeKey(TEXT("bInAttackRange")),
	  AliveKey(TEXT("bIsAlive")),
	  DeadKey(TEXT("bIsDead")),
	  AggroKey(TEXT("bInAggroRange")),
	  AttackRange(240.0f),
	  AggroRange(1400.0f)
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
	if (!BB || !Pawn)
	{
		return;
	}

	AActor* Target = Cast<AActor>(BB->GetValueAsObject(TargetKey));
	if (!IsValid(Target) || !RelicAI::IsActorAliveForAI(Target))
	{
		Target = RelicAI::FindTaggedTarget(Pawn->GetWorld(), TEXT("Greystone"), Pawn->GetActorLocation(), AggroRange, Pawn);
	}
	if (RelicAI::HasBlackboardKey(BB, TargetKey))
	{
		BB->SetValueAsObject(TargetKey, Target);
	}

	const float Dist2D = Target ? FVector::Dist2D(Pawn->GetActorLocation(), Target->GetActorLocation()) : TNumericLimits<float>::Max();
	const float DeltaZ = Target ? FMath::Abs(Pawn->GetActorLocation().Z - Target->GetActorLocation().Z) : TNumericLimits<float>::Max();
	const float EffectiveAttackRange = AttackRange + (Target ? RelicAI::ComputeCapsuleAllowance(Pawn, Target) : 0.0f);
	const bool bInAttackZone = (Target != nullptr && Dist2D <= EffectiveAttackRange && DeltaZ <= 240.0f);

	const ARelicCombatantCharacter* Fighter = Cast<ARelicCombatantCharacter>(Pawn);
	const bool bAlive = !Fighter || Fighter->IsCombatantAlive();

	if (RelicAI::HasBlackboardKey(BB, DistanceKey))
	{
		BB->SetValueAsFloat(DistanceKey, Dist2D);
	}
	if (RelicAI::HasBlackboardKey(BB, AttackRangeKey))
	{
		BB->SetValueAsBool(AttackRangeKey, bInAttackZone);
	}
	if (RelicAI::HasBlackboardKey(BB, FName(TEXT("bInInRange"))))
	{
		BB->SetValueAsBool(FName(TEXT("bInInRange")), bInAttackZone);
	}
	if (RelicAI::HasBlackboardKey(BB, FName(TEXT("bInAttackRange"))))
	{
		BB->SetValueAsBool(FName(TEXT("bInAttackRange")), bInAttackZone);
	}
	if (RelicAI::HasBlackboardKey(BB, AliveKey))
	{
		BB->SetValueAsBool(AliveKey, bAlive);
	}
	if (RelicAI::HasBlackboardKey(BB, FName(TEXT("bIsIsAlive"))))
	{
		BB->SetValueAsBool(FName(TEXT("bIsIsAlive")), bAlive);
	}
	if (RelicAI::HasBlackboardKey(BB, FName(TEXT("is alive"))))
	{
		BB->SetValueAsBool(FName(TEXT("is alive")), bAlive);
	}
	if (RelicAI::HasBlackboardKey(BB, DeadKey))
	{
		BB->SetValueAsBool(DeadKey, !bAlive);
	}
	if (RelicAI::HasBlackboardKey(BB, AggroKey))
	{
		BB->SetValueAsBool(AggroKey, Target != nullptr && Dist2D <= AggroRange);
	}
}

UBTS_GideonCombatState::UBTS_GideonCombatState()
{
	AliveKey = TEXT("is alive");
	AttackRange = 900.0f;
	AggroRange = 1800.0f;
}

UBTS_TrollCombatState::UBTS_TrollCombatState()
{
	AliveKey = TEXT("bIsAlive");
	AttackRange = 250.0f;
	AggroRange = 1400.0f;
}

UBTT_RelicAttack::UBTT_RelicAttack()
	: AttackIndex(INDEX_NONE),
	  RecoveryTime(1.0f),
	  ActiveOwner(nullptr)
{
	bCreateNodeInstance = true;
	NodeName = TEXT("Perform Relic Attack");
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTT_RelicAttack, TargetKey), AActor::StaticClass());
}

EBTNodeResult::Type UBTT_RelicAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AI = OwnerComp.GetAIOwner();
	ARelicCombatantCharacter* Fighter = AI ? Cast<ARelicCombatantCharacter>(AI->GetPawn()) : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	AActor* Target = BB ? Cast<AActor>(BB->GetValueAsObject(TargetKey.SelectedKeyName)) : nullptr;

	int32 ChosenIndex = AttackIndex;
	if (ChosenIndex == INDEX_NONE)
	{
		if (const AGideonCombatantCharacter* Gideon = Cast<AGideonCombatantCharacter>(Fighter))
		{
			ChosenIndex = Gideon->CanCastMeteor() ? 1 : 0;
		}
		else
		{
			ChosenIndex = FMath::RandRange(0, 3);
		}
	}

	if (!Fighter || !Fighter->IsCombatantAlive() || !IsValid(Target) || !RelicAI::IsActorAliveForAI(Target) || !Fighter->PerformAttack(ChosenIndex, Target))
	{
		return EBTNodeResult::Failed;
	}

	ActiveOwner = &OwnerComp;
	if (RecoveryTime <= 0.0f)
	{
		return EBTNodeResult::Succeeded;
	}

	OwnerComp.GetWorld()->GetTimerManager().SetTimer(
		CompletionTimer,
		FTimerDelegate::CreateUObject(this, &UBTT_RelicAttack::FinishAttackTask),
		RecoveryTime,
		false
	);
	return EBTNodeResult::InProgress;
}

void UBTT_RelicAttack::FinishAttackTask()
{
	if (ActiveOwner.IsValid())
	{
		FinishLatentTask(*ActiveOwner.Get(), EBTNodeResult::Succeeded);
	}
	ActiveOwner.Reset();
}

EBTNodeResult::Type UBTT_RelicAttack::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (UWorld* World = OwnerComp.GetWorld())
	{
		World->GetTimerManager().ClearTimer(CompletionTimer);
	}
	ActiveOwner.Reset();
	return EBTNodeResult::Aborted;
}

UBTT_GideonAttack::UBTT_GideonAttack()
{
	NodeName = TEXT("Gideon Spell Attack (0 Gravity / 1 Meteor)");
	RecoveryTime = 2.0f;
}

UBTT_TrollAttack::UBTT_TrollAttack()
{
	NodeName = TEXT("Troll Club Attack (0 Swipe / 1 Slam / 2 Charge / 3 Poison)");
	RecoveryTime = 2.1f;
}
