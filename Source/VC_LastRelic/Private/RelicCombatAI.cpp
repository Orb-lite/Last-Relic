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
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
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
				if (PlayerPawn != IgnoreActor && FVector::Dist(Origin, PlayerPawn->GetActorLocation()) <= MaxRadius)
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
			if (!IsValid(Candidate) || Candidate == IgnoreActor)
			{
				continue;
			}

			const bool bMatchesTag = !Tag.IsNone() && Candidate->ActorHasTag(Tag);
			const bool bIsPlayer = FRelicRewardHelpers::IsPlayerControlledCombatActor(Candidate);
			if (!bMatchesTag && !bIsPlayer)
			{
				continue;
			}

			const float DistSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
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
	  AttackCollisionRadius(130.0f),
	  SinkSpeed(28.0f),
	  CorpseLifetime(3.5f),
	  AttackAnimationEndTime(0.0f),
	  bCombatDead(false)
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
	NativeHealth = FMath::Max(1.0f, NativeMaxHealth);
	bCombatDead = false;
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
	return false;
}

bool ARelicCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	return false;
}

void ARelicCombatantCharacter::StartDeathSequence(AActor* KillerActor)
{
	if (bCombatDead)
	{
		return;
	}
	bCombatDead = true;

	if (UWorld* World = GetWorld())
	{
		for (FTimerHandle& Handle : ActiveDotTimers)
		{
			World->GetTimerManager().ClearTimer(Handle);
		}
	}
	ActiveDotTimers.Empty();
	CleanupManagedEmitters();

	SetAnimationBool(FName(TEXT("bIsAttacking")), false);
	SetAnimationBool(FName(TEXT("bIsHitReact")), false);
	SetAnimationBool(FName(TEXT("bIsDead")), true);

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
			if (!MeshComp->GetAnimInstance())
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
	if (!IsValid(Target) || RawDamage <= 0.0f)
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
				if (!IsValid(Candidate) || Candidate == this)
				{
					continue;
				}
				if (FRelicRewardHelpers::IsEnemyCombatActor(this) && FRelicRewardHelpers::IsEnemyCombatActor(Candidate))
				{
					continue;
				}

				const float Dist = FVector::Dist(ImpactLocation, Candidate->GetActorLocation());
				if (Dist <= RadialRadius)
				{
					const float Falloff = FMath::Lerp(1.0f, 0.55f, FMath::Clamp(Dist / RadialRadius, 0.0f, 1.0f));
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

	bool bKilled = false;
	return FRelicRewardHelpers::ApplyDamageToTargetActor(Target, RawDamage, this, GetController(), bKilled);
}

void ARelicCombatantCharacter::ApplyDamageOverTime(AActor* Target, float TickDamage, int32 TotalTicks, float IntervalSeconds, UParticleSystem* TickFX)
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(Target) || TickDamage <= 0.0f || TotalTicks <= 0)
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
			if (FRelicRewardHelpers::GetTargetCurrentHealth(SafeTarget) <= 0.0f)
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

	SetAnimationBool(FName(TEXT("bIsHitReact")), true);
	if (UWorld* World = GetWorld())
	{
		FTimerHandle HitTimer;
		World->GetTimerManager().SetTimer(HitTimer, this, &ARelicCombatantCharacter::FinishCombatantHitReact, 0.35f, false);
	}
}

void ARelicCombatantCharacter::FinishCombatantHitReact()
{
	SetAnimationBool(FName(TEXT("bIsHitReact")), false);
}

bool ARelicCombatantCharacter::AttackTraceHits(AActor* Target, const FVector& Start, const FVector& End, float Radius) const
{
	if (!IsValid(Target))
	{
		return false;
	}
	return FVector::Dist(Start, Target->GetActorLocation()) <= FVector::Dist(Start, End) + Radius + 90.0f;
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
}

void AGideonCombatantCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (GetMesh() && !GetMesh()->GetAnimClass())
	{
		if (UClass* GideonABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Blueprints/ABP_GideonCombat_CPP.ABP_GideonCombat_CPP_C")))
		{
			GetMesh()->SetAnimInstanceClass(GideonABP);
		}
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
	Super::EndPlay(EndPlayReason);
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
	if (!IsCombatantAlive() || !IsValid(Target))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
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
		AttackAnimationEndTime = World->GetTimeSeconds() + FMath::Max(0.65f, Len * 0.7f);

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
				const float OriginalSpeed = TargetMove->MaxWalkSpeed;
				TargetMove->MaxWalkSpeed = FMath::Max(220.0f, OriginalSpeed * GravitySlowMultiplier);

				TWeakObjectPtr<UCharacterMovementComponent> WeakMove(TargetMove);
				FTimerHandle SlowTimer;
				World->GetTimerManager().SetTimer(
					SlowTimer,
					FTimerDelegate::CreateLambda([WeakMove, OriginalSpeed]()
					{
						if (WeakMove.IsValid())
						{
							WeakMove->MaxWalkSpeed = OriginalSpeed;
						}
					}),
					GravitySlowDuration,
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
		AttackAnimationEndTime = World->GetTimeSeconds() + FMath::Max(0.95f, Len * 0.7f);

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

	if (UParticleSystem* ImpactFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Meteor/FX/P_Gideon_MeteorBigImpact.P_Gideon_MeteorBigImpact")))
	{
		TrackManagedEmitter(UGameplayStatics::SpawnEmitterAtLocation(World, ImpactFX, PendingMeteorLocation, FRotator::ZeroRotator, FVector(1.0f), true));
	}

	AActor* Target = PendingMeteorTarget.Get();
	if (!IsValid(Target))
	{
		Target = FRelicRewardHelpers::FindPrimaryPlayerActor(World);
	}

	if (IsValid(Target))
	{
		const float DistFromImpact = FVector::Dist2D(PendingMeteorLocation, Target->GetActorLocation());
		if (DistFromImpact <= MeteorRadius)
		{
			const float ScaledImpact = FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.22f, 12.0f, 240.0f);
			const float ScaledBurnTick = FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.035f, 3.0f, 45.0f);

			DealDamage(Target, ScaledImpact, PendingMeteorLocation, MeteorRadius);

			if (DistFromImpact <= MeteorRadius * 0.78f)
			{
				UParticleSystem* BurnFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGideon/FX/Particles/Gideon/Abilities/Burden/FX/P_Gideon_Burden_DoT.P_Gideon_Burden_DoT"));
				ApplyDamageOverTime(Target, ScaledBurnTick, 2, 1.0f, BurnFX);
			}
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

	if (IsValid(Target) && FVector::Dist(GetActorLocation(), Target->GetActorLocation()) <= NativeSwordReach)
	{
		return DealDamage(Target, FRelicRewardHelpers::ComputePlayerSwordDamage(this), Target->GetActorLocation());
	}
	return false;
}

ATrollCombatantCharacter::ATrollCombatantCharacter()
	: NativeHandSwipeDamage(22.0f),
	  NativeOverheadDamage(32.0f),
	  NativeChargeDamage(26.0f),
	  NativePoisonDamage(18.0f),
	  MeleeReach(250.0f),
	  OverheadRadius(220.0f),
	  ChargeImpulse(620.0f),
	  AttackAnimationBool(TEXT("bIsAttacking")),
	  AttackIndexAnimationVariable(TEXT("AttackCount"))
{
	NativeMaxHealth = 950.0f;
	NativeHealth = 950.0f;
	DamageReduction = 0.12f;
}

void ATrollCombatantCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (GetMesh())
	{
		UClass* CurrentAnimClass = GetMesh()->GetAnimClass();
		if (!CurrentAnimClass || CurrentAnimClass->GetName().Contains(TEXT("ABP_TrollCombat_CPP")))
		{
			if (UClass* TrollABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/LastRelic/AI_Troll/Troll_ABP.Troll_ABP_C")))
			{
				GetMesh()->SetAnimInstanceClass(TrollABP);
			}
		}
	}
}

bool ATrollCombatantCharacter::PerformAttack(int32 AttackIndex, AActor* Target)
{
	if (!IsCombatantAlive() || !IsValid(Target))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const int32 Index = FMath::Clamp(AttackIndex, 0, 3);
	const FRotator Facing = (Target->GetActorLocation() - GetActorLocation()).Rotation();
	SetActorRotation(FRotator(0.0f, Facing.Yaw, 0.0f));

	SetAnimationInt(AttackIndexAnimationVariable, Index);
	SetAnimationBool(AttackAnimationBool, true);

	const TCHAR* AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_HandSwipe.ExoGame_Troll_Attack_HandSwipe");
	if (Index == 1)
	{
		AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Overhead.ExoGame_Troll_Attack_Overhead");
	}
	else if (Index == 2)
	{
		AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Charge.ExoGame_Troll_Attack_Charge");
	}
	else if (Index == 3)
	{
		AnimPath = TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_Attack_Vomit.ExoGame_Troll_Attack_Vomit");
	}

	const float AnimationLength = FMath::Max(0.95f, PlayAttackSequence(AnimPath, 1.0f));
	AttackAnimationEndTime = World->GetTimeSeconds() + AnimationLength * 0.72f;
	World->GetTimerManager().SetTimer(AttackStateTimer, this, &ATrollCombatantCharacter::FinishTrollAttackAnimation, AnimationLength, false);

	const FVector Impact = Target->GetActorLocation();
	switch (Index)
	{
	case 0:
		DealDamage(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.08f, 4.0f, 95.0f), Impact);
		return true;
	case 1:
		DealDamage(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.13f, 6.0f, 140.0f), Impact, OverheadRadius);
		return true;
	case 2:
		if (DealDamage(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.11f, 5.0f, 120.0f), Impact))
		{
			if (ACharacter* HitCharacter = Cast<ACharacter>(Target))
			{
				HitCharacter->LaunchCharacter(GetActorForwardVector() * ChargeImpulse + FVector(0.0f, 0.0f, 110.0f), true, true);
			}
		}
		return true;
	case 3:
		if (AttackTraceHits(Target, GetActorLocation() + FVector(0.0f, 0.0f, 80.0f), Impact, AttackCollisionRadius))
		{
			ApplyDamageOverTime(Target, FRelicRewardHelpers::ComputeScaledEnemyDamage(Target, 0.035f, 2.0f, 40.0f), 3, 1.0f);
		}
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
	TimeUntilTargetRefresh = 0.0f;
	TimeUntilMoveUpdate = 0.0f;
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

	if (TimeUntilTargetRefresh > 0.0f)
	{
		return;
	}
	TimeUntilTargetRefresh = 0.2f;

	AActor* Target = FindTarget();
	if (UBlackboardComponent* BB = GetBlackboardComponent())
	{
		if (RelicAI::HasBlackboardKey(BB, TargetActorKey))
		{
			BB->SetValueAsObject(TargetActorKey, Target);
		}
	}

	if (!Target)
	{
		StopMovement();
		return;
	}

	const float Distance = FVector::Dist(Controlled->GetActorLocation(), Target->GetActorLocation());
	SetFocus(Target);
	const FRotator AimRotation = (Target->GetActorLocation() - Controlled->GetActorLocation()).Rotation();
	SetControlRotation(FRotator(0.0f, AimRotation.Yaw, 0.0f));

	if (Fighter->IsAttackAnimationActive())
	{
		StopMovement();
		return;
	}

	if (bBehaviorTreeRunning)
	{
		if (Distance > AttackRange)
		{
			if (TimeUntilMoveUpdate <= 0.0f || GetMoveStatus() != EPathFollowingStatus::Moving)
			{
				MoveToActor(Target, FMath::Max(80.0f, AttackRange * 0.78f), true, true, true, nullptr, true);
				TimeUntilMoveUpdate = 0.45f;
			}
		}
		else
		{
			StopMovement();
		}
		return;
	}

	if (Distance > AttackRange)
	{
		if (TimeUntilMoveUpdate <= 0.0f || GetMoveStatus() != EPathFollowingStatus::Moving)
		{
			MoveToActor(Target, FMath::Max(80.0f, AttackRange * 0.78f), true, true, true, nullptr, true);
			TimeUntilMoveUpdate = 0.45f;
		}
		return;
	}

	StopMovement();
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
	if (!IsValid(Target))
	{
		Target = RelicAI::FindTaggedTarget(Pawn->GetWorld(), TEXT("Greystone"), Pawn->GetActorLocation(), AggroRange, Pawn);
	}
	if (RelicAI::HasBlackboardKey(BB, TargetKey))
	{
		BB->SetValueAsObject(TargetKey, Target);
	}

	const float Distance = Target ? FVector::Dist(Pawn->GetActorLocation(), Target->GetActorLocation()) : TNumericLimits<float>::Max();
	const ARelicCombatantCharacter* Fighter = Cast<ARelicCombatantCharacter>(Pawn);
	const bool bAlive = !Fighter || Fighter->IsCombatantAlive();

	if (RelicAI::HasBlackboardKey(BB, DistanceKey))
	{
		BB->SetValueAsFloat(DistanceKey, Distance);
	}
	if (RelicAI::HasBlackboardKey(BB, AttackRangeKey))
	{
		BB->SetValueAsBool(AttackRangeKey, Target && Distance <= AttackRange);
	}
	if (RelicAI::HasBlackboardKey(BB, AliveKey))
	{
		BB->SetValueAsBool(AliveKey, bAlive);
	}
	if (RelicAI::HasBlackboardKey(BB, DeadKey))
	{
		BB->SetValueAsBool(DeadKey, !bAlive);
	}
	if (RelicAI::HasBlackboardKey(BB, AggroKey))
	{
		BB->SetValueAsBool(AggroKey, Target && Distance <= AggroRange);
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

	if (!Fighter || !Fighter->IsCombatantAlive() || !IsValid(Target) || !Fighter->PerformAttack(ChosenIndex, Target))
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
