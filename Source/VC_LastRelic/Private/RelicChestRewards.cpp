#include "RelicChestRewards.h"
#include "ValdrisHUDWidget.h"
#include "ValdrisInventoryComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

namespace RelicRewardsInternal
{
	static const TArray<FName>& GetCurrentHealthCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("life")));
			List.Add(FName(TEXT("Life")));
			List.Add(FName(TEXT("Health")));
			List.Add(FName(TEXT("CurrentHealth")));
			List.Add(FName(TEXT("HP")));
		}
		return List;
	}

	static const TArray<FName>& GetMaxHealthCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("max life")));
			List.Add(FName(TEXT("Max life")));
			List.Add(FName(TEXT("MaxLife")));
			List.Add(FName(TEXT("MaxHealth")));
			List.Add(FName(TEXT("MaxHP")));
		}
		return List;
	}

	static const TArray<FName>& GetOverallLevelCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("Overall lvl")));
			List.Add(FName(TEXT("Overall Lvl")));
			List.Add(FName(TEXT("WarriorLevel")));
		}
		return List;
	}

	static const TArray<FName>& GetRawLevelCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("level")));
			List.Add(FName(TEXT("Level")));
			List.Add(FName(TEXT("PlayerLevel")));
		}
		return List;
	}

	static const TArray<FName>& GetPlayerExpCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("experience")));
			List.Add(FName(TEXT("Experience")));
			List.Add(FName(TEXT("EXP")));
		}
		return List;
	}

	static const TArray<FName>& GetPlayerExpNeededCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("EXPTOLVLUP")));
			List.Add(FName(TEXT("ExpToLevelUp")));
			List.Add(FName(TEXT("MaxExp")));
		}
		return List;
	}

	static const TArray<FName>& GetSwordLevelCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("Sword Lvl")));
			List.Add(FName(TEXT("SwordLvl")));
			List.Add(FName(TEXT("WeaponLevel")));
		}
		return List;
	}

	static const TArray<FName>& GetSwordExpCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("Experience Sw")));
			List.Add(FName(TEXT("Experience to lvl up Sword")));
			List.Add(FName(TEXT("SwordExp")));
		}
		return List;
	}

	static const TArray<FName>& GetSwordExpNeededCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("EXPTOLVLUPsword")));
			List.Add(FName(TEXT("ExpToLvlUpSword")));
		}
		return List;
	}

	static const TArray<FName>& GetWeaponAttackCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("Weapon attack")));
			List.Add(FName(TEXT("attack damage")));
			List.Add(FName(TEXT("Net Damage")));
			List.Add(FName(TEXT("Attack Damage")));
		}
		return List;
	}

	static const TArray<FName>& GetAttackFactorCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("Attack Factor ")));
			List.Add(FName(TEXT("Attack Factor")));
			List.Add(FName(TEXT("AttackFactor")));
		}
		return List;
	}

	static const TArray<FName>& GetWeaponMasteryCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("Weapon mastery")));
			List.Add(FName(TEXT("Weapon Mastery")));
			List.Add(FName(TEXT("mastery level")));
			List.Add(FName(TEXT("Mastery Level")));
		}
		return List;
	}

	static const TArray<FName>& GetSwordActorCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("Sword")));
			List.Add(FName(TEXT("EquippedSword")));
			List.Add(FName(TEXT("WeaponActor")));
			List.Add(FName(TEXT("IceSword")));
		}
		return List;
	}

	static const TArray<FName>& GetDeadBoolCandidates()
	{
		static TArray<FName> List;
		if (List.Num() == 0)
		{
			List.Add(FName(TEXT("bCombatDead")));
			List.Add(FName(TEXT("bIsDead")));
			List.Add(FName(TEXT("blnIsDead")));
			List.Add(FName(TEXT("IsDead")));
			List.Add(FName(TEXT("bDead")));
			List.Add(FName(TEXT("Dead")));
		}
		return List;
	}

	static bool ReadBoolProperty(UObject* Object, const TArray<FName>& Candidates, bool& OutValue)
	{
		if (!IsValid(Object))
		{
			return false;
		}
		UClass* ObjClass = Object->GetClass();
		for (const FName& PropName : Candidates)
		{
			if (FBoolProperty* BoolProp = FindFProperty<FBoolProperty>(ObjClass, PropName))
			{
				OutValue = BoolProp->GetPropertyValue_InContainer(Object);
				return true;
			}
		}
		return false;
	}

	static bool WriteBoolProperty(UObject* Object, const TArray<FName>& Candidates, bool NewValue)
	{
		if (!IsValid(Object))
		{
			return false;
		}
		bool bWroteAny = false;
		UClass* ObjClass = Object->GetClass();
		for (const FName& PropName : Candidates)
		{
			if (FBoolProperty* BoolProp = FindFProperty<FBoolProperty>(ObjClass, PropName))
			{
				BoolProp->SetPropertyValue_InContainer(Object, NewValue);
				bWroteAny = true;
			}
		}
		return bWroteAny;
	}

	static float ComputeExpToNextPlayerLevel(int32 CurrentLevel)
	{
		const float SafeLvl = static_cast<float>(FMath::Max(1, CurrentLevel));
		return (5000.0f / 11.0f) * FMath::Pow(SafeLvl, 1.11f);
	}

	static float ComputeExpToNextSwordLevel(int32 CurrentSwordLevel)
	{
		const float SafeLvl = static_cast<float>(FMath::Max(1, CurrentSwordLevel));
		return (3200.0f / 11.0f) * FMath::Pow(SafeLvl, 1.10f);
	}

	static int32 ResolveValidPlayerLevel(AActor* PlayerActor)
	{
		float OverallLvl = 0.0f;
		const bool bHasOverall = FRelicRewardHelpers::ReadNumericProperty(PlayerActor, GetOverallLevelCandidates(), OverallLvl);

		float RawLvl = 0.0f;
		const bool bHasRaw = FRelicRewardHelpers::ReadNumericProperty(PlayerActor, GetRawLevelCandidates(), RawLvl);

		if (bHasOverall && OverallLvl >= 1.0f && OverallLvl < 99.0f)
		{
			if (!bHasRaw || RawLvl >= 99.0f || FMath::Abs(RawLvl - OverallLvl) > 20.0f)
			{
				FRelicRewardHelpers::WriteNumericProperty(PlayerActor, GetRawLevelCandidates(), OverallLvl);
			}
			return FMath::Max(1, FMath::RoundToInt(OverallLvl));
		}

		if (bHasRaw && RawLvl >= 1.0f && RawLvl < 99.0f)
		{
			if (bHasOverall)
			{
				FRelicRewardHelpers::WriteNumericProperty(PlayerActor, GetOverallLevelCandidates(), RawLvl);
			}
			return FMath::Max(1, FMath::RoundToInt(RawLvl));
		}

		if (bHasOverall && OverallLvl >= 1.0f)
		{
			return FMath::Max(1, FMath::RoundToInt(OverallLvl));
		}

		return 1;
	}

	static AActor* FindAttachedSwordActor(AActor* PlayerActor)
	{
		if (!IsValid(PlayerActor))
		{
			return nullptr;
		}

		UObject* PropObj = nullptr;
		if (FRelicRewardHelpers::ReadObjectProperty(PlayerActor, GetSwordActorCandidates(), PropObj))
		{
			if (AActor* SwordActor = Cast<AActor>(PropObj))
			{
				return SwordActor;
			}
		}

		TArray<AActor*> AttachedActors;
		PlayerActor->GetAttachedActors(AttachedActors);
		for (AActor* Attached : AttachedActors)
		{
			if (IsValid(Attached))
			{
				const FString NameLower = Attached->GetName().ToLower();
				const FString ClassLower = Attached->GetClass()->GetName().ToLower();
				if (NameLower.Contains(TEXT("sword")) || ClassLower.Contains(TEXT("sword")))
				{
					return Attached;
				}
			}
		}

		return nullptr;
	}

	static float ReadStatAcrossPlayerAndSword(AActor* PlayerActor, AActor* SwordActor, const TArray<FName>& Candidates, float DefaultVal)
	{
		float Value = DefaultVal;
		if (FRelicRewardHelpers::ReadNumericProperty(PlayerActor, Candidates, Value))
		{
			return Value;
		}
		if (IsValid(SwordActor) && FRelicRewardHelpers::ReadNumericProperty(SwordActor, Candidates, Value))
		{
			return Value;
		}
		return DefaultVal;
	}

	static void WriteStatAcrossPlayerAndSword(AActor* PlayerActor, AActor* SwordActor, const TArray<FName>& Candidates, float NewValue)
	{
		FRelicRewardHelpers::WriteNumericProperty(PlayerActor, Candidates, NewValue);
		if (IsValid(SwordActor))
		{
			FRelicRewardHelpers::WriteNumericProperty(SwordActor, Candidates, NewValue);
		}
	}

	static bool IsBlueprintEnemyClass(const UClass* ActorClass)
	{
		if (!ActorClass)
		{
			return false;
		}
		const FString NameLower = ActorClass->GetName().ToLower();
		return NameLower.Contains(TEXT("gideon")) ||
			   NameLower.Contains(TEXT("troll")) ||
			   NameLower.Contains(TEXT("enemy")) ||
			   NameLower.Contains(TEXT("boss")) ||
			   NameLower.Contains(TEXT("combatant"));
	}

	static void PrintHudBanner(const FString& Text, const FColor& Color, float Duration = 3.2f)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, Duration, Color, Text);
		}
	}
}

bool FRelicRewardHelpers::ReadNumericProperty(UObject* Object, const TArray<FName>& Candidates, float& OutValue)
{
	if (!IsValid(Object))
	{
		return false;
	}

	UClass* ObjClass = Object->GetClass();
	for (const FName& PropName : Candidates)
	{
		if (FNumericProperty* NumProp = FindFProperty<FNumericProperty>(ObjClass, PropName))
		{
			void* ValuePtr = NumProp->ContainerPtrToValuePtr<void>(Object);
			if (NumProp->IsFloatingPoint())
			{
				OutValue = static_cast<float>(NumProp->GetFloatingPointPropertyValue(ValuePtr));
				return true;
			}
			if (NumProp->IsInteger())
			{
				OutValue = static_cast<float>(NumProp->GetSignedIntPropertyValue(ValuePtr));
				return true;
			}
		}
	}

	for (TFieldIterator<FNumericProperty> It(ObjClass); It; ++It)
	{
		FNumericProperty* NumProp = *It;
		const FString PropLower = NumProp->GetName().ToLower();
		for (const FName& Candidate : Candidates)
		{
			if (PropLower == Candidate.ToString().ToLower())
			{
				void* ValuePtr = NumProp->ContainerPtrToValuePtr<void>(Object);
				if (NumProp->IsFloatingPoint())
				{
					OutValue = static_cast<float>(NumProp->GetFloatingPointPropertyValue(ValuePtr));
					return true;
				}
				if (NumProp->IsInteger())
				{
					OutValue = static_cast<float>(NumProp->GetSignedIntPropertyValue(ValuePtr));
					return true;
				}
			}
		}
	}

	return false;
}

bool FRelicRewardHelpers::WriteNumericProperty(UObject* Object, const TArray<FName>& Candidates, float NewValue)
{
	if (!IsValid(Object))
	{
		return false;
	}

	bool bWroteAny = false;
	UClass* ObjClass = Object->GetClass();
	for (const FName& PropName : Candidates)
	{
		if (FNumericProperty* NumProp = FindFProperty<FNumericProperty>(ObjClass, PropName))
		{
			void* ValuePtr = NumProp->ContainerPtrToValuePtr<void>(Object);
			if (NumProp->IsFloatingPoint())
			{
				NumProp->SetFloatingPointPropertyValue(ValuePtr, static_cast<double>(NewValue));
				bWroteAny = true;
			}
			else if (NumProp->IsInteger())
			{
				NumProp->SetIntPropertyValue(ValuePtr, static_cast<int64>(FMath::RoundToInt(NewValue)));
				bWroteAny = true;
			}
		}
	}

	if (bWroteAny)
	{
		return true;
	}

	for (TFieldIterator<FNumericProperty> It(ObjClass); It; ++It)
	{
		FNumericProperty* NumProp = *It;
		const FString PropLower = NumProp->GetName().ToLower();
		for (const FName& Candidate : Candidates)
		{
			if (PropLower == Candidate.ToString().ToLower())
			{
				void* ValuePtr = NumProp->ContainerPtrToValuePtr<void>(Object);
				if (NumProp->IsFloatingPoint())
				{
					NumProp->SetFloatingPointPropertyValue(ValuePtr, static_cast<double>(NewValue));
					bWroteAny = true;
				}
				else if (NumProp->IsInteger())
				{
					NumProp->SetIntPropertyValue(ValuePtr, static_cast<int64>(FMath::RoundToInt(NewValue)));
					bWroteAny = true;
				}
			}
		}
	}

	return bWroteAny;
}

bool FRelicRewardHelpers::ReadObjectProperty(UObject* Object, const TArray<FName>& Candidates, UObject*& OutObject)
{
	OutObject = nullptr;
	if (!IsValid(Object))
	{
		return false;
	}

	UClass* ObjClass = Object->GetClass();
	for (const FName& PropName : Candidates)
	{
		if (FObjectProperty* ObjProp = FindFProperty<FObjectProperty>(ObjClass, PropName))
		{
			OutObject = ObjProp->GetObjectPropertyValue_InContainer(Object);
			if (IsValid(OutObject))
			{
				return true;
			}
		}
	}
	return false;
}

void FRelicRewardHelpers::SyncWidgetTextProperty(UObject* WidgetObject, const TArray<FName>& Candidates, const FString& NewText)
{
	if (!IsValid(WidgetObject))
	{
		return;
	}

	UClass* WidgetClass = WidgetObject->GetClass();
	for (const FName& PropName : Candidates)
	{
		if (FTextProperty* TextProp = FindFProperty<FTextProperty>(WidgetClass, PropName))
		{
			TextProp->SetPropertyValue_InContainer(WidgetObject, FText::FromString(NewText));
		}
		else if (FStrProperty* StrProp = FindFProperty<FStrProperty>(WidgetClass, PropName))
		{
			StrProp->SetPropertyValue_InContainer(WidgetObject, NewText);
		}
	}
}

bool FRelicRewardHelpers::IsPlayerControlledCombatActor(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return false;
	}

	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (Pawn->IsPlayerControlled())
		{
			return true;
		}
	}

	if (Actor->ActorHasTag(FName(TEXT("Greystone"))) || Actor->ActorHasTag(FName(TEXT("Player"))))
	{
		return true;
	}

	const FString NameLower = Actor->GetName().ToLower();
	const FString ClassLower = Actor->GetClass()->GetName().ToLower();
	return NameLower.Contains(TEXT("greystone")) || ClassLower.Contains(TEXT("greystone"));
}

bool FRelicRewardHelpers::IsEnemyCombatActor(const AActor* Actor)
{
	if (!IsValid(Actor) || IsPlayerControlledCombatActor(Actor))
	{
		return false;
	}

	if (Actor->IsA<ARelicRewardChest>())
	{
		return false;
	}

	if (Actor->ActorHasTag(FName(TEXT("Enemy"))) || Actor->ActorHasTag(FName(TEXT("Boss"))))
	{
		return true;
	}

	return RelicRewardsInternal::IsBlueprintEnemyClass(Actor->GetClass());
}

AActor* FRelicRewardHelpers::FindPrimaryPlayerActor(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			return Pawn;
		}
	}

	for (TActorIterator<APawn> It(World); It; ++It)
	{
		if (IsPlayerControlledCombatActor(*It))
		{
			return *It;
		}
	}

	return nullptr;
}

float FRelicRewardHelpers::GetTargetCurrentHealth(AActor* Target)
{
	if (!IsValid(Target))
	{
		return 0.0f;
	}

	float CurrentHealth = 0.0f;
	if (ReadNumericProperty(Target, RelicRewardsInternal::GetCurrentHealthCandidates(), CurrentHealth))
	{
		return FMath::Max(0.0f, CurrentHealth);
	}

	TArray<FName> NativeHp;
	NativeHp.Add(FName(TEXT("NativeHealth")));
	if (ReadNumericProperty(Target, NativeHp, CurrentHealth))
	{
		return FMath::Max(0.0f, CurrentHealth);
	}

	return 0.0f;
}

float FRelicRewardHelpers::GetTargetMaxHealth(AActor* Target)
{
	if (!IsValid(Target))
	{
		return 150.0f;
	}

	const float CurrentHealth = GetTargetCurrentHealth(Target);

	float RawMaxHealth = 0.0f;
	const bool bHasRawMax = ReadNumericProperty(Target, RelicRewardsInternal::GetMaxHealthCandidates(), RawMaxHealth);
	if (!bHasRawMax || RawMaxHealth <= 0.0f)
	{
		TArray<FName> NativeMaxHp;
		NativeMaxHp.Add(FName(TEXT("NativeMaxHealth")));
		ReadNumericProperty(Target, NativeMaxHp, RawMaxHealth);
	}

	if (IsPlayerControlledCombatActor(Target))
	{
		const int32 PlayerLevel = RelicRewardsInternal::ResolveValidPlayerLevel(Target);
		const float FormulaMaxLife = static_cast<float>(PlayerLevel) * 10.0f + 140.0f;

		if (RawMaxHealth > 0.0f)
		{
			if (CurrentHealth > 0.0f && RawMaxHealth > CurrentHealth * 2.2f && RawMaxHealth >= 800.0f)
			{
				return FMath::Max(CurrentHealth, FormulaMaxLife);
			}
			return FMath::Max(RawMaxHealth, 100.0f);
		}

		return FMath::Max(CurrentHealth, FormulaMaxLife);
	}

	if (RawMaxHealth > 0.0f)
	{
		return RawMaxHealth;
	}

	return CurrentHealth > 0.0f ? CurrentHealth : 1000.0f;
}

float FRelicRewardHelpers::ComputeScaledEnemyDamage(AActor* Target, float PercentOfMaxHealth, float MinDamage, float MaxDamage)
{
	const float TargetMaxHP = GetTargetMaxHealth(Target);
	const float ClampedPercent = FMath::Clamp(PercentOfMaxHealth, 0.01f, 0.45f);
	const float Scaled = TargetMaxHP * ClampedPercent;
	return FMath::Clamp(Scaled, MinDamage, MaxDamage);
}

float FRelicRewardHelpers::ComputePlayerSwordDamage(AActor* PlayerActor)
{
	if (!IsValid(PlayerActor))
	{
		return 95.0f;
	}

	if (const UValdrisInventoryComponent* GearInventory = PlayerActor->FindComponentByClass<UValdrisInventoryComponent>())
	{
		if (GearInventory->GetActiveWeapon().IsValidItem())
		{
			return GearInventory->GetCurrentNetDamagePreview(0.0f);
		}
	}

	AActor* SwordActor = RelicRewardsInternal::FindAttachedSwordActor(PlayerActor);

	const int32 PlayerLevel = RelicRewardsInternal::ResolveValidPlayerLevel(PlayerActor);
	const int32 SwordLevel = FMath::Max(1, FMath::RoundToInt(RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetSwordLevelCandidates(), 1.0f)));
	const float WeaponAttack = FMath::Max(45.0f, RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponAttackCandidates(), 82.0f));
	const float AttackFactor = FMath::Max(0.8f, RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetAttackFactorCandidates(), 1.05f));
	const float Mastery = FMath::Max(1.0f, RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponMasteryCandidates(), 1.0f));

	const float LevelBonus = 1.0f + static_cast<float>(PlayerLevel - 1) * 0.05f;
	const float SwordBonus = 1.0f + static_cast<float>(SwordLevel - 1) * 0.08f;
	const float MasteryBonus = 1.0f + FMath::Max(0.0f, Mastery - 1.0f) * 0.04f;

	const float FinalDamage = WeaponAttack * AttackFactor * LevelBonus * SwordBonus * MasteryBonus;
	return FMath::Clamp(FinalDamage, 75.0f, 380.0f);
}

void FRelicRewardHelpers::SyncPlayerHealthWidgets(AActor* PlayerActor, float CurrentLife, float MaxLife)
{
	if (!IsValid(PlayerActor))
	{
		return;
	}

	UWorld* World = PlayerActor->GetWorld();
	if (!World)
	{
		return;
	}

	const float ClampedLife = FMath::Clamp(CurrentLife, 0.0f, FMath::Max(1.0f, MaxLife));

	for (TObjectIterator<UObject> It; It; ++It)
	{
		UObject* Obj = *It;
		if (!IsValid(Obj) || Obj->HasAnyFlags(RF_ClassDefaultObject))
		{
			continue;
		}
		if (Obj->GetWorld() != World)
		{
			continue;
		}

		const FString ClassLower = Obj->GetClass()->GetName().ToLower();
		if (ClassLower.Contains(TEXT("life")) || ClassLower.Contains(TEXT("main_ui")) || ClassLower.Contains(TEXT("hud")))
		{
			WriteNumericProperty(Obj, RelicRewardsInternal::GetCurrentHealthCandidates(), ClampedLife);
			WriteNumericProperty(Obj, RelicRewardsInternal::GetMaxHealthCandidates(), MaxLife);
		}
	}
}

void FRelicRewardHelpers::HandleBlueprintActorDeath(AActor* Victim)
{
	if (!IsValid(Victim))
	{
		return;
	}

	bool bAlreadyDead = false;
	if (RelicRewardsInternal::ReadBoolProperty(Victim, RelicRewardsInternal::GetDeadBoolCandidates(), bAlreadyDead) && bAlreadyDead)
	{
		return;
	}

	RelicRewardsInternal::WriteBoolProperty(Victim, RelicRewardsInternal::GetDeadBoolCandidates(), true);

	if (APawn* PawnVictim = Cast<APawn>(Victim))
	{
		if (AController* Ctrl = PawnVictim->GetController())
		{
			if (!PawnVictim->IsPlayerControlled())
			{
				Ctrl->StopMovement();
			}
		}
	}

	if (ACharacter* CharVictim = Cast<ACharacter>(Victim))
	{
		if (UCharacterMovementComponent* MoveComp = CharVictim->GetCharacterMovement())
		{
			MoveComp->StopMovementImmediately();
			MoveComp->DisableMovement();
		}

		if (UCapsuleComponent* Capsule = CharVictim->GetCapsuleComponent())
		{
			Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}

		if (USkeletalMeshComponent* MeshComp = CharVictim->GetMesh())
		{
			MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

			const FString ClassLower = Victim->GetClass()->GetName().ToLower();
			if (ClassLower.Contains(TEXT("greystone")))
			{
				if (UAnimSequenceBase* Seq = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Death.Death")))
				{
					MeshComp->PlayAnimation(Seq, false);
				}
			}
			else if (ClassLower.Contains(TEXT("troll")))
			{
				if (!MeshComp->GetAnimInstance())
				{
					if (UAnimSequenceBase* Seq = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/LastRelic/AI_Troll/ExoGame_Troll_React_Death.ExoGame_Troll_React_Death")))
					{
						MeshComp->PlayAnimation(Seq, false);
					}
				}
			}
			else if (UAnimMontage* DeathMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/ParagonGideon/Characters/Heroes/Gideon/Animations/Death_Back_Montage.Death_Back_Montage")))
			{
				if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
				{
					AnimInst->Montage_Play(DeathMontage, 1.0f);
				}
			}
		}
	}

	if (!IsPlayerControlledCombatActor(Victim))
	{
		AActor* PlayerActor = FindPrimaryPlayerActor(Victim->GetWorld());
		SpawnChestForEnemyDeath(Victim->GetWorld(), Victim->GetActorLocation(), Victim, PlayerActor);
		Victim->SetLifeSpan(3.5f);
	}
}

bool FRelicRewardHelpers::ApplyDamageToTargetActor(AActor* Target, float RawDamage, AActor* DamageCauser, AController* InstigatorController, bool& OutKilled)
{
	OutKilled = false;
	if (!IsValid(Target) || RawDamage <= 0.0f)
	{
		return false;
	}

	bool bDead = false;
	if (RelicRewardsInternal::ReadBoolProperty(Target, RelicRewardsInternal::GetDeadBoolCandidates(), bDead) && bDead)
	{
		return false;
	}

	const float HealthBefore = GetTargetCurrentHealth(Target);
	const float MaxHealth = GetTargetMaxHealth(Target);
	float DamageAfterArmor = RawDamage;
	if (const UValdrisInventoryComponent* GearInventory = Target->FindComponentByClass<UValdrisInventoryComponent>())
	{
		const float ArmorMitigation = UValdrisFormulaLibrary::CalculateArmorMitigation(GearInventory->GetCurrentEffectiveArmor());
		DamageAfterArmor *= 1.0f - ArmorMitigation;
	}

	const float AppliedEngineDamage = UGameplayStatics::ApplyDamage(Target, DamageAfterArmor, InstigatorController, DamageCauser, nullptr);
	const float HealthAfter = GetTargetCurrentHealth(Target);

	bool bChangedHealth = (HealthBefore - HealthAfter) > 0.01f;

	if (!bChangedHealth && HealthBefore > 0.0f)
	{
		const float NewHealth = FMath::Max(0.0f, HealthBefore - DamageAfterArmor);
		if (WriteNumericProperty(Target, RelicRewardsInternal::GetCurrentHealthCandidates(), NewHealth))
		{
			bChangedHealth = true;
			if (IsPlayerControlledCombatActor(Target))
			{
				SyncPlayerHealthWidgets(Target, NewHealth, MaxHealth);
			}
			if (NewHealth <= 0.0f)
			{
				OutKilled = true;
				HandleBlueprintActorDeath(Target);
			}
		}
	}
	else if (bChangedHealth)
	{
		if (IsPlayerControlledCombatActor(Target))
		{
			SyncPlayerHealthWidgets(Target, HealthAfter, MaxHealth);
		}
		if (HealthAfter <= 0.0f)
		{
			OutKilled = true;
			HandleBlueprintActorDeath(Target);
		}
	}

	return bChangedHealth || (AppliedEngineDamage > 0.0f);
}

URelicPlayerRewardInventoryComponent* FRelicRewardHelpers::GetOrCreatePlayerInventory(AActor* PlayerActor)
{
	if (!IsValid(PlayerActor))
	{
		return nullptr;
	}

	if (URelicPlayerRewardInventoryComponent* Existing = PlayerActor->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
	{
		return Existing;
	}

	URelicPlayerRewardInventoryComponent* Created = NewObject<URelicPlayerRewardInventoryComponent>(
		PlayerActor,
		URelicPlayerRewardInventoryComponent::StaticClass(),
		TEXT("RelicPlayerRewardInventory")
	);
	if (Created)
	{
		Created->RegisterComponent();
	}
	return Created;
}

void FRelicRewardHelpers::AwardCombatExperience(AActor* PlayerActor, float PlayerExpGain, float SwordExpGain, const FString& EventLabel)
{
	if (!IsValid(PlayerActor))
	{
		return;
	}

	AActor* SwordActor = RelicRewardsInternal::FindAttachedSwordActor(PlayerActor);

	int32 LevelBefore = RelicRewardsInternal::ResolveValidPlayerLevel(PlayerActor);
	int32 LevelAfter = LevelBefore;

	float PlayerExpBefore = 0.0f;
	ReadNumericProperty(PlayerActor, RelicRewardsInternal::GetPlayerExpCandidates(), PlayerExpBefore);
	float PlayerExp = FMath::Max(0.0f, PlayerExpBefore + PlayerExpGain);

	float PlayerExpNeeded = RelicRewardsInternal::ComputeExpToNextPlayerLevel(LevelAfter);
	while (PlayerExp >= PlayerExpNeeded && LevelAfter < 99)
	{
		PlayerExp -= PlayerExpNeeded;
		++LevelAfter;
		PlayerExpNeeded = RelicRewardsInternal::ComputeExpToNextPlayerLevel(LevelAfter);
	}

	WriteNumericProperty(PlayerActor, RelicRewardsInternal::GetOverallLevelCandidates(), static_cast<float>(LevelAfter));
	WriteNumericProperty(PlayerActor, RelicRewardsInternal::GetRawLevelCandidates(), static_cast<float>(LevelAfter));
	WriteNumericProperty(PlayerActor, RelicRewardsInternal::GetPlayerExpCandidates(), PlayerExp);
	WriteNumericProperty(PlayerActor, RelicRewardsInternal::GetPlayerExpNeededCandidates(), PlayerExpNeeded);

	if (LevelAfter > LevelBefore)
	{
		const float NewMaxLife = static_cast<float>(LevelAfter) * 10.0f + 140.0f;
		WriteNumericProperty(PlayerActor, RelicRewardsInternal::GetMaxHealthCandidates(), NewMaxLife);
		WriteNumericProperty(PlayerActor, RelicRewardsInternal::GetCurrentHealthCandidates(), NewMaxLife);
		SyncPlayerHealthWidgets(PlayerActor, NewMaxLife, NewMaxLife);
	}

	int32 SwordLevelBefore = FMath::Max(1, FMath::RoundToInt(RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetSwordLevelCandidates(), 1.0f)));
	int32 SwordLevelAfter = SwordLevelBefore;

	float SwordExpBefore = FMath::Max(0.0f, RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetSwordExpCandidates(), 0.0f));
	float SwordExp = SwordExpBefore + SwordExpGain;

	float SwordExpNeeded = RelicRewardsInternal::ComputeExpToNextSwordLevel(SwordLevelAfter);
	while (SwordExp >= SwordExpNeeded && SwordLevelAfter < 99)
	{
		SwordExp -= SwordExpNeeded;
		++SwordLevelAfter;
		SwordExpNeeded = RelicRewardsInternal::ComputeExpToNextSwordLevel(SwordLevelAfter);
	}

	float WeaponMasteryBefore = FMath::Max(1.0f, RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponMasteryCandidates(), 1.0f));
	float WeaponMasteryAfter = WeaponMasteryBefore + static_cast<float>(SwordLevelAfter - SwordLevelBefore) + (SwordExpGain * 0.002f);

	float WeaponAttackBefore = FMath::Max(82.0f, RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponAttackCandidates(), 82.0f));
	float WeaponAttackAfter = WeaponAttackBefore + static_cast<float>(SwordLevelAfter - SwordLevelBefore) * 14.0f;

	RelicRewardsInternal::WriteStatAcrossPlayerAndSword(PlayerActor, SwordActor, RelicRewardsInternal::GetSwordLevelCandidates(), static_cast<float>(SwordLevelAfter));
	RelicRewardsInternal::WriteStatAcrossPlayerAndSword(PlayerActor, SwordActor, RelicRewardsInternal::GetSwordExpCandidates(), SwordExp);
	RelicRewardsInternal::WriteStatAcrossPlayerAndSword(PlayerActor, SwordActor, RelicRewardsInternal::GetSwordExpNeededCandidates(), SwordExpNeeded);
	RelicRewardsInternal::WriteStatAcrossPlayerAndSword(PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponMasteryCandidates(), WeaponMasteryAfter);
	RelicRewardsInternal::WriteStatAcrossPlayerAndSword(PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponAttackCandidates(), WeaponAttackAfter);

	if (UWorld* World = PlayerActor->GetWorld())
	{
		for (TObjectIterator<UObject> It; It; ++It)
		{
			UObject* Obj = *It;
			if (!IsValid(Obj) || Obj->HasAnyFlags(RF_ClassDefaultObject) || Obj->GetWorld() != World)
			{
				continue;
			}
			const FString ClassLower = Obj->GetClass()->GetName().ToLower();
			if (ClassLower.Contains(TEXT("main_ui")))
			{
				TArray<FName> UiPlayerLvl;
				UiPlayerLvl.Add(FName(TEXT("Overall lvl")));
				TArray<FName> UiSwordLvl;
				UiSwordLvl.Add(FName(TEXT("Sword Lvl")));
				UiSwordLvl.Add(FName(TEXT("Sword L")));
				TArray<FName> UiSwordExp;
				UiSwordExp.Add(FName(TEXT("Experience Sw")));
				UiSwordExp.Add(FName(TEXT("Exp SW")));

				SyncWidgetTextProperty(Obj, UiPlayerLvl, FString::FromInt(LevelAfter));
				SyncWidgetTextProperty(Obj, UiSwordLvl, FString::FromInt(SwordLevelAfter));
				SyncWidgetTextProperty(Obj, UiSwordExp, FString::Printf(TEXT("%.0f / %.0f"), SwordExp, SwordExpNeeded));
			}
		}
	}

	const FString Summary = FString::Printf(
		TEXT("[%s] Lvl %d->%d (XP %.0f/%.0f) | Sword Lvl %d->%d (XP %.0f/%.0f) | Mastery %.2f->%.2f | Atk %.0f->%.0f"),
		*EventLabel,
		LevelBefore, LevelAfter, PlayerExp, PlayerExpNeeded,
		SwordLevelBefore, SwordLevelAfter, SwordExp, SwordExpNeeded,
		WeaponMasteryBefore, WeaponMasteryAfter,
		WeaponAttackBefore, WeaponAttackAfter
	);
	RelicRewardsInternal::PrintHudBanner(Summary, FColor::Cyan, 3.0f);
}

ARelicRewardChest* FRelicRewardHelpers::SpawnChestForEnemyDeath(UWorld* World, const FVector& EnemyLocation, AActor* DeadEnemy, AActor* KillerOrPlayer)
{
	if (!World)
	{
		return nullptr;
	}

	const FString EnemyLower = IsValid(DeadEnemy) ? DeadEnemy->GetClass()->GetName().ToLower() : TEXT("enemy");
	const bool bIsBossGideon = EnemyLower.Contains(TEXT("gideon"));
	const int32 Tier = bIsBossGideon ? 4 : 2;
	const int32 Potions = bIsBossGideon ? 4 : 2;
	const int32 Food = bIsBossGideon ? 4 : 2;
	const int32 Scrolls = bIsBossGideon ? 4 : 2;
	const FString EnemyLabel = bIsBossGideon ? TEXT("Gideon") : TEXT("Troll");

	FVector SpawnLocation = EnemyLocation + FVector(0.0f, 0.0f, 35.0f);
	FHitResult GroundHit;
	FCollisionQueryParams QueryParams;
	if (IsValid(DeadEnemy))
	{
		QueryParams.AddIgnoredActor(DeadEnemy);
	}
	if (World->LineTraceSingleByChannel(GroundHit, EnemyLocation + FVector(0, 0, 120.0f), EnemyLocation - FVector(0, 0, 500.0f), ECC_Visibility, QueryParams))
	{
		SpawnLocation = GroundHit.ImpactPoint + FVector(0.0f, 0.0f, 18.0f);
	}

	UClass* ChestClass = LoadClass<AActor>(nullptr, TEXT("/Game/Chest_Tier1.Chest_Tier1_C"));
	if (!ChestClass)
	{
		ChestClass = ARelicRewardChest::StaticClass();
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AActor* SpawnedChestActor = World->SpawnActor<AActor>(ChestClass, SpawnLocation, FRotator::ZeroRotator, Params);
	if (!SpawnedChestActor)
	{
		return nullptr;
	}

	URelicChestRewardComponent* LootComp = SpawnedChestActor->FindComponentByClass<URelicChestRewardComponent>();
	if (!LootComp)
	{
		LootComp = NewObject<URelicChestRewardComponent>(
			SpawnedChestActor,
			URelicChestRewardComponent::StaticClass(),
			TEXT("RelicChestLootComponent")
		);
		if (LootComp)
		{
			LootComp->RegisterComponent();
		}
	}

	AActor* PlayerActor = IsValid(KillerOrPlayer) ? KillerOrPlayer : FindPrimaryPlayerActor(World);
	if (LootComp)
	{
		LootComp->InitializeChestLoot(Tier, Potions, Food, Scrolls, EnemyLabel, PlayerActor);
	}

	return Cast<ARelicRewardChest>(SpawnedChestActor);
}

void FRelicRewardHelpers::GetPlayerStatsSnapshot(AActor* PlayerActor, FRelicPlayerStatsSnapshot& OutSnapshot)
{
	if (!IsValid(PlayerActor))
	{
		return;
	}

	AActor* SwordActor = RelicRewardsInternal::FindAttachedSwordActor(PlayerActor);
	OutSnapshot.Level = RelicRewardsInternal::ResolveValidPlayerLevel(PlayerActor);
	ReadNumericProperty(PlayerActor, RelicRewardsInternal::GetPlayerExpCandidates(), OutSnapshot.Experience);
	OutSnapshot.ExpToNextLevel = RelicRewardsInternal::ComputeExpToNextPlayerLevel(OutSnapshot.Level);
	OutSnapshot.SwordLevel = FMath::Max(1, FMath::RoundToInt(RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetSwordLevelCandidates(), 1.0f)));
	OutSnapshot.SwordExperience = RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetSwordExpCandidates(), 0.0f);
	OutSnapshot.SwordExpToNextLevel = RelicRewardsInternal::ComputeExpToNextSwordLevel(OutSnapshot.SwordLevel);
	OutSnapshot.WeaponAttack = RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponAttackCandidates(), 82.0f);
	OutSnapshot.WeaponMastery = RelicRewardsInternal::ReadStatAcrossPlayerAndSword(
		PlayerActor, SwordActor, RelicRewardsInternal::GetWeaponMasteryCandidates(), 1.0f);
	OutSnapshot.CurrentLife = GetTargetCurrentHealth(PlayerActor);
	OutSnapshot.MaxLife = GetTargetMaxHealth(PlayerActor);

	if (URelicPlayerRewardInventoryComponent* Inv = PlayerActor->FindComponentByClass<URelicPlayerRewardInventoryComponent>())
	{
		OutSnapshot.Potions = Inv->PotionCount;
		OutSnapshot.Food = Inv->FoodCount;
		OutSnapshot.MageScrolls = Inv->MageScrollCount;
	}
}

URelicPlayerRewardInventoryComponent::URelicPlayerRewardInventoryComponent()
	: PotionCount(1),
	  FoodCount(1),
	  MageScrollCount(1),
	  MaxCarryPerType(20),
	  SwordAttackRange(275.0f),
	  SwordAttackArcDegrees(130.0f),
	  SwordAttackCooldown(0.38f),
	  MageScrollDamage(190.0f),
	  MageScrollRadius(380.0f),
	  MageScrollCooldown(1.4f),
	  LastSwordAttackTime(-10.0f),
	  LastMageScrollTime(-10.0f),
	  SwordComboStep(0),
	  bPrevLeftMouseDown(false),
	  bPrevKeyOneDown(false),
	  bPrevKeyTwoDown(false),
	  bPrevKeyThreeDown(false),
	  bPrevKeyFDown(false),
	  bPrevRightMouseDown(false),
	  bPrevKeyEDown(false),
	  bCheckedAutoMinimap(false)
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URelicPlayerRewardInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

void URelicPlayerRewardInventoryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ActiveAutoMinimapWidget.IsValid() && ActiveAutoMinimapWidget->IsInViewport())
	{
		ActiveAutoMinimapWidget->RemoveFromParent();
	}
	ActiveAutoMinimapWidget.Reset();
	Super::EndPlay(EndPlayReason);
}

void URelicPlayerRewardInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	if (!PC)
	{
		return;
	}

	if (PC->GetPawn() != OwnerActor && !FRelicRewardHelpers::IsPlayerControlledCombatActor(OwnerActor))
	{
		return;
	}

	if (!bCheckedAutoMinimap && PC->IsLocalController())
	{
		bCheckedAutoMinimap = true;
		EnsureMinimapOverlayAttached(PC, World);
	}

	const bool bLeftDown = !PC->bShowMouseCursor && PC->IsInputKeyDown(EKeys::LeftMouseButton);
	if (bLeftDown && !bPrevLeftMouseDown)
	{
		PerformPlayerSwordAttack();
	}
	bPrevLeftMouseDown = bLeftDown;

	const bool bEDown = PC->IsInputKeyDown(EKeys::E);
	if (bEDown && !bPrevKeyEDown)
	{
		TryCollectNearestChest();
	}
	bPrevKeyEDown = bEDown;

	const bool bOneDown = PC->IsInputKeyDown(EKeys::One);
	if (bOneDown && !bPrevKeyOneDown)
	{
		UsePotion();
	}
	bPrevKeyOneDown = bOneDown;

	const bool bTwoDown = PC->IsInputKeyDown(EKeys::Two);
	if (bTwoDown && !bPrevKeyTwoDown)
	{
		UseFood();
	}
	bPrevKeyTwoDown = bTwoDown;

	const bool bThreeDown = PC->IsInputKeyDown(EKeys::Three);
	const bool bFDown = PC->IsInputKeyDown(EKeys::F);
	const bool bRightDown = !PC->bShowMouseCursor && PC->IsInputKeyDown(EKeys::RightMouseButton);
	if ((bThreeDown && !bPrevKeyThreeDown) || (bFDown && !bPrevKeyFDown) || (bRightDown && !bPrevRightMouseDown))
	{
		UseMageScroll();
	}
	bPrevKeyThreeDown = bThreeDown;
	bPrevKeyFDown = bFDown;
	bPrevRightMouseDown = bRightDown;
}

void URelicPlayerRewardInventoryComponent::EnsureMinimapOverlayAttached(APlayerController* PC, UWorld* World)
{
	if (!PC || !World || ActiveAutoMinimapWidget.IsValid())
	{
		return;
	}

	for (TObjectIterator<UUserWidget> It; It; ++It)
	{
		UUserWidget* Widget = *It;
		if (!IsValid(Widget) || Widget->HasAnyFlags(RF_ClassDefaultObject) || Widget->GetWorld() != World)
		{
			continue;
		}
		if (Widget->IsA<UValdrisHUDWidget>() && Widget->IsInViewport())
		{
			return;
		}
	}

	if (UValdrisHUDWidget* HudWidget = CreateWidget<UValdrisHUDWidget>(PC, UValdrisHUDWidget::StaticClass()))
	{
		HudWidget->AddToViewport(10);
		ActiveAutoMinimapWidget = HudWidget;
	}
}

bool URelicPlayerRewardInventoryComponent::TryCollectNearestChest()
{
	AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!IsValid(OwnerActor) || !World)
	{
		return false;
	}

	ARelicRewardChest* BestChest = nullptr;
	float BestDist = 360.0f;
	for (TActorIterator<ARelicRewardChest> It(World); It; ++It)
	{
		ARelicRewardChest* Chest = *It;
		if (!IsValid(Chest) || !Chest->RewardComponent || Chest->RewardComponent->bCollected)
		{
			continue;
		}
		const float Dist = FVector::Dist(OwnerActor->GetActorLocation(), Chest->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			BestChest = Chest;
		}
	}

	return BestChest && BestChest->RewardComponent ? BestChest->RewardComponent->TryCollectByActor(OwnerActor) : false;
}

void URelicPlayerRewardInventoryComponent::AddRewards(int32 InPotions, int32 InFood, int32 InMageScrolls, const FString& SourceLabel)
{
	PotionCount = FMath::Clamp(PotionCount + FMath::Max(0, InPotions), 0, MaxCarryPerType);
	FoodCount = FMath::Clamp(FoodCount + FMath::Max(0, InFood), 0, MaxCarryPerType);
	MageScrollCount = FMath::Clamp(MageScrollCount + FMath::Max(0, InMageScrolls), 0, MaxCarryPerType);

	const FString Msg = FString::Printf(
		TEXT("Cofre (%s): +%d Pociones, +%d Comida, +%d Pergaminos | Total -> [1] Pociones:%d [2] Comida:%d [3/F/RMB] Pergaminos:%d"),
		*SourceLabel,
		InPotions,
		InFood,
		InMageScrolls,
		PotionCount,
		FoodCount,
		MageScrollCount
	);
	RelicRewardsInternal::PrintHudBanner(Msg, FColor::Yellow, 4.0f);
}

bool URelicPlayerRewardInventoryComponent::UsePotion()
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor) || PotionCount <= 0)
	{
		return false;
	}

	const float CurrentLife = FRelicRewardHelpers::GetTargetCurrentHealth(OwnerActor);
	const float MaxLife = FRelicRewardHelpers::GetTargetMaxHealth(OwnerActor);
	if (CurrentLife <= 0.0f || CurrentLife >= MaxLife - 0.5f)
	{
		return false;
	}

	const float HealAmount = FMath::Max(45.0f, MaxLife * 0.45f);
	const float NewLife = FMath::Min(MaxLife, CurrentLife + HealAmount);
	--PotionCount;

	FRelicRewardHelpers::WriteNumericProperty(OwnerActor, RelicRewardsInternal::GetCurrentHealthCandidates(), NewLife);
	FRelicRewardHelpers::SyncPlayerHealthWidgets(OwnerActor, NewLife, MaxLife);

	RelicRewardsInternal::PrintHudBanner(
		FString::Printf(TEXT("Pocion usada (+%.0f HP) -> Vida: %.0f/%.0f | Restantes: %d"), HealAmount, NewLife, MaxLife, PotionCount),
		FColor::Green,
		2.8f
	);
	return true;
}

bool URelicPlayerRewardInventoryComponent::UseFood()
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor) || FoodCount <= 0)
	{
		return false;
	}

	const float CurrentLife = FRelicRewardHelpers::GetTargetCurrentHealth(OwnerActor);
	const float MaxLife = FRelicRewardHelpers::GetTargetMaxHealth(OwnerActor);
	if (CurrentLife <= 0.0f || CurrentLife >= MaxLife - 0.5f)
	{
		return false;
	}

	const float HealAmount = FMath::Max(30.0f, MaxLife * 0.30f);
	const float NewLife = FMath::Min(MaxLife, CurrentLife + HealAmount);
	--FoodCount;

	FRelicRewardHelpers::WriteNumericProperty(OwnerActor, RelicRewardsInternal::GetCurrentHealthCandidates(), NewLife);
	FRelicRewardHelpers::SyncPlayerHealthWidgets(OwnerActor, NewLife, MaxLife);

	RelicRewardsInternal::PrintHudBanner(
		FString::Printf(TEXT("Comida usada (+%.0f HP) -> Vida: %.0f/%.0f | Restante: %d"), HealAmount, NewLife, MaxLife, FoodCount),
		FColor::Emerald,
		2.8f
	);
	return true;
}

bool URelicPlayerRewardInventoryComponent::UseMageScroll()
{
	AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!IsValid(OwnerActor) || !World || MageScrollCount <= 0)
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastMageScrollTime < MageScrollCooldown)
	{
		return false;
	}

	LastMageScrollTime = Now;
	--MageScrollCount;

	const FVector CastCenter = OwnerActor->GetActorLocation() + OwnerActor->GetActorForwardVector() * 140.0f;
	if (UParticleSystem* ScrollFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/Ultimate/FX/P_Greystone_HToKill_Impact.P_Greystone_HToKill_Impact")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(World, ScrollFX, CastCenter, FRotator::ZeroRotator, FVector(1.0f), true);
	}

	AController* OwnerController = Cast<APawn>(OwnerActor) ? Cast<APawn>(OwnerActor)->GetController() : nullptr;
	int32 TargetsHit = 0;

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Candidate = *It;
		if (!FRelicRewardHelpers::IsEnemyCombatActor(Candidate))
		{
			continue;
		}
		bool bCandDead = false;
		if (RelicRewardsInternal::ReadBoolProperty(Candidate, RelicRewardsInternal::GetDeadBoolCandidates(), bCandDead) && bCandDead)
		{
			continue;
		}
		if (FRelicRewardHelpers::GetTargetCurrentHealth(Candidate) <= 0.0f)
		{
			continue;
		}

		float EnemyRadius = 34.0f;
		if (const ACharacter* EnemyChar = Cast<ACharacter>(Candidate))
		{
			if (const UCapsuleComponent* Cap = EnemyChar->GetCapsuleComponent())
			{
				EnemyRadius = Cap->GetScaledCapsuleRadius();
			}
		}

		const float Dist2D = FVector::Dist2D(CastCenter, Candidate->GetActorLocation());
		const float DeltaZ = FMath::Abs(CastCenter.Z - Candidate->GetActorLocation().Z);
		if (Dist2D <= MageScrollRadius + FMath::Max(0.0f, EnemyRadius - 34.0f) && DeltaZ <= 280.0f)
		{
			bool bKilled = false;
			if (FRelicRewardHelpers::ApplyDamageToTargetActor(Candidate, MageScrollDamage, OwnerActor, OwnerController, bKilled))
			{
				++TargetsHit;
				FRelicRewardHelpers::AwardCombatExperience(
					OwnerActor,
					bKilled ? 140.0f : 35.0f,
					bKilled ? 95.0f : 22.0f,
					bKilled ? TEXT("Kill Pergamino") : TEXT("Impacto Pergamino")
				);
			}
		}
	}

	RelicRewardsInternal::PrintHudBanner(
		FString::Printf(TEXT("Pergamino arcano lanzado (%d objetivos) | Restantes: %d"), TargetsHit, MageScrollCount),
		FColor::Magenta,
		2.8f
	);
	return true;
}

bool URelicPlayerRewardInventoryComponent::PerformPlayerSwordAttack()
{
	AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!IsValid(OwnerActor) || !World)
	{
		return false;
	}

	bool bDead = false;
	if (RelicRewardsInternal::ReadBoolProperty(OwnerActor, RelicRewardsInternal::GetDeadBoolCandidates(), bDead) && bDead)
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastSwordAttackTime < SwordAttackCooldown)
	{
		return false;
	}
	LastSwordAttackTime = Now;

	const int32 ComboSlot = SwordComboStep % 3;
	++SwordComboStep;

	if (ACharacter* PlayerChar = Cast<ACharacter>(OwnerActor))
	{
		if (USkeletalMeshComponent* MeshComp = PlayerChar->GetMesh())
		{
			const TCHAR* MontagePath = ComboSlot == 0
				? TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryA_Montage.Attack_PrimaryA_Montage")
				: (ComboSlot == 1
					? TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryB_Montage.Attack_PrimaryB_Montage")
					: TEXT("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryC_Montage.Attack_PrimaryC_Montage"));

			if (UAnimMontage* SwingMontage = LoadObject<UAnimMontage>(nullptr, MontagePath))
			{
				if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
				{
					if (!AnimInst->Montage_IsPlaying(SwingMontage))
					{
						AnimInst->Montage_Play(SwingMontage, 1.15f);
					}
				}
			}
		}
	}

	const FVector PlayerPos = OwnerActor->GetActorLocation();
	const FVector ForwardDir = OwnerActor->GetActorForwardVector().GetSafeNormal2D();
	const float CosThreshold = FMath::Cos(FMath::DegreesToRadians(SwordAttackArcDegrees * 0.5f));
	const float SwordDamage = FRelicRewardHelpers::ComputePlayerSwordDamage(OwnerActor);
	AController* OwnerController = Cast<APawn>(OwnerActor) ? Cast<APawn>(OwnerActor)->GetController() : nullptr;

	bool bHitAny = false;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Candidate = *It;
		if (!FRelicRewardHelpers::IsEnemyCombatActor(Candidate))
		{
			continue;
		}
		bool bCandDead = false;
		if (RelicRewardsInternal::ReadBoolProperty(Candidate, RelicRewardsInternal::GetDeadBoolCandidates(), bCandDead) && bCandDead)
		{
			continue;
		}
		if (FRelicRewardHelpers::GetTargetCurrentHealth(Candidate) <= 0.0f)
		{
			continue;
		}

		float EnemyRadius = 34.0f;
		if (const ACharacter* EnemyChar = Cast<ACharacter>(Candidate))
		{
			if (const UCapsuleComponent* Cap = EnemyChar->GetCapsuleComponent())
			{
				EnemyRadius = Cap->GetScaledCapsuleRadius();
			}
		}

		const FVector ToTarget = Candidate->GetActorLocation() - PlayerPos;
		const float Dist2D = ToTarget.Size2D();
		const float DeltaZ = FMath::Abs(ToTarget.Z);
		const float CapsuleBonus = FMath::Max(0.0f, EnemyRadius - 34.0f);
		if (Dist2D > (SwordAttackRange + CapsuleBonus) || DeltaZ > 220.0f)
		{
			continue;
		}

		const FVector Dir2D = FVector(ToTarget.X, ToTarget.Y, 0.0f).GetSafeNormal();
		const float Dot = FVector::DotProduct(ForwardDir, Dir2D);
		if (Dist2D > (125.0f + CapsuleBonus) && Dot < CosThreshold)
		{
			continue;
		}

		bool bKilled = false;
		if (FRelicRewardHelpers::ApplyDamageToTargetActor(Candidate, SwordDamage, OwnerActor, OwnerController, bKilled))
		{
			bHitAny = true;
			if (UParticleSystem* HitSpark = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/Primary/FX/P_Greystone_Primary_Impact.P_Greystone_Primary_Impact")))
			{
				UGameplayStatics::SpawnEmitterAtLocation(World, HitSpark, Candidate->GetActorLocation() + FVector(0, 0, 60.0f), FRotator::ZeroRotator, FVector(1.0f), true);
			}

			const float PlayerXp = bKilled ? 180.0f : 32.0f;
			const float SwordXp = bKilled ? 140.0f : 28.0f;
			FRelicRewardHelpers::AwardCombatExperience(
				OwnerActor,
				PlayerXp,
				SwordXp,
				bKilled ? TEXT("Kill Espada") : TEXT("Golpe Espada")
			);
		}
	}

	return bHitAny;
}

FString URelicPlayerRewardInventoryComponent::GetHudSummary() const
{
	return FString::Printf(TEXT("[1] Pociones: %d  |  [2] Comida: %d  |  [3/F/RMB] Pergaminos: %d"), PotionCount, FoodCount, MageScrollCount);
}

URelicChestRewardComponent::URelicChestRewardComponent()
	: ChestTier(1),
	  PotionsReward(1),
	  FoodReward(1),
	  MageScrollsReward(1),
	  SourceEnemyName(TEXT("Enemy")),
	  AutoCollectDelay(3.0f),
	  CollectionRadius(260.0f),
	  bCollected(false)
{
}

void URelicChestRewardComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AutoCollectTimer,
			this,
			&URelicChestRewardComponent::TriggerAutoCollect,
			FMath::Max(0.5f, AutoCollectDelay),
			false
		);
	}
}

void URelicChestRewardComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoCollectTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void URelicChestRewardComponent::InitializeChestLoot(int32 InTier, int32 InPotions, int32 InFood, int32 InScrolls, const FString& InEnemyName, AActor* InPreferredPlayer)
{
	ChestTier = FMath::Max(1, InTier);
	PotionsReward = FMath::Max(0, InPotions);
	FoodReward = FMath::Max(0, InFood);
	MageScrollsReward = FMath::Max(0, InScrolls);
	SourceEnemyName = InEnemyName;
	PreferredPlayer = InPreferredPlayer;
	bCollected = false;

	if (AActor* OwnerActor = GetOwner())
	{
		TArray<FName> TierProp;
		TierProp.Add(FName(TEXT("Tier")));
		TierProp.Add(FName(TEXT("ChestTier")));
		FRelicRewardHelpers::WriteNumericProperty(OwnerActor, TierProp, static_cast<float>(ChestTier));

		TArray<FName> PotProp;
		PotProp.Add(FName(TEXT("Potions")));
		PotProp.Add(FName(TEXT("PotionsReward")));
		FRelicRewardHelpers::WriteNumericProperty(OwnerActor, PotProp, static_cast<float>(PotionsReward));

		TArray<FName> FoodProp;
		FoodProp.Add(FName(TEXT("Food")));
		FoodProp.Add(FName(TEXT("FoodReward")));
		FRelicRewardHelpers::WriteNumericProperty(OwnerActor, FoodProp, static_cast<float>(FoodReward));

		TArray<FName> ScrollProp;
		ScrollProp.Add(FName(TEXT("MageScrolls")));
		ScrollProp.Add(FName(TEXT("MageScrollsReward")));
		FRelicRewardHelpers::WriteNumericProperty(OwnerActor, ScrollProp, static_cast<float>(MageScrollsReward));
	}
}

bool URelicChestRewardComponent::TryCollectByActor(AActor* Collector)
{
	if (bCollected || !FRelicRewardHelpers::IsPlayerControlledCombatActor(Collector))
	{
		return false;
	}

	bCollected = true;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoCollectTimer);
	}

	if (URelicPlayerRewardInventoryComponent* Inv = FRelicRewardHelpers::GetOrCreatePlayerInventory(Collector))
	{
		Inv->AddRewards(PotionsReward, FoodReward, MageScrollsReward, FString::Printf(TEXT("%s Tier %d"), *SourceEnemyName, ChestTier));
	}

	if (Collector->HasAuthority())
	{
		UValdrisInventoryComponent* GearInventory = Collector->FindComponentByClass<UValdrisInventoryComponent>();
		if (!GearInventory)
		{
			GearInventory = NewObject<UValdrisInventoryComponent>(Collector, TEXT("ValdrisInventoryRuntime"));
			if (GearInventory)
			{
				GearInventory->RegisterComponent();
			}
		}
		if (GearInventory)
		{
			if (!GearInventory->GetActiveWeapon().IsValidItem())
			{
				GearInventory->InitializeStarterWarriorLoadout();
			}

			const int32 TierIndex = FMath::Clamp(ChestTier - 1, 0, 4);
			static const EValdrisItemTier TierValues[] =
			{
				EValdrisItemTier::RustedForge,
				EValdrisItemTier::TemperedSteel,
				EValdrisItemTier::AstralAlchemy,
				EValdrisItemTier::CursedRelic,
				EValdrisItemTier::RoyalVestige
			};
			static const TCHAR* TierNames[] = { TEXT("Grey"), TEXT("Green"), TEXT("Blue"), TEXT("Purple"), TEXT("Gold") };

			const int32 GearRoll = FMath::RandRange(0, 10);
			const TCHAR* PartName = TEXT("Helm");
			EValdrisLogicalSlot LogicalSlot = EValdrisLogicalSlot::Helm;
			EValdrisAttackType AttackType = EValdrisAttackType::Sword;
			if (GearRoll == 1) { PartName = TEXT("Cuirass"); LogicalSlot = EValdrisLogicalSlot::Cuirass; }
			else if (GearRoll == 2) { PartName = TEXT("Shoulder"); LogicalSlot = EValdrisLogicalSlot::Shoulders; }
			else if (GearRoll == 3) { PartName = TEXT("Gauntlet"); LogicalSlot = EValdrisLogicalSlot::Gauntlets; }
			else if (GearRoll == 4) { PartName = TEXT("Greave"); LogicalSlot = EValdrisLogicalSlot::Greaves; }
			else if (GearRoll == 5) { PartName = TEXT("Boot"); LogicalSlot = EValdrisLogicalSlot::Boots; }
			else if (GearRoll == 6) { PartName = TEXT("Cape"); LogicalSlot = EValdrisLogicalSlot::Cape; }
			else if (GearRoll == 7) { PartName = TEXT("Sword"); LogicalSlot = EValdrisLogicalSlot::WeaponPrimary; AttackType = EValdrisAttackType::Sword; }
			else if (GearRoll == 8) { PartName = TEXT("Axe"); LogicalSlot = EValdrisLogicalSlot::WeaponPrimary; AttackType = EValdrisAttackType::Axe; }
			else if (GearRoll == 9) { PartName = TEXT("Mace"); LogicalSlot = EValdrisLogicalSlot::WeaponPrimary; AttackType = EValdrisAttackType::Club; }
			else if (GearRoll == 10) { PartName = TEXT("Shield"); LogicalSlot = EValdrisLogicalSlot::ShieldOffhand; }

			FValdrisGearItemData GearReward;
			GearReward.ItemId = FName(*FString::Printf(TEXT("Warrior_%s_%s"), TierNames[TierIndex], PartName));
			GearReward.DisplayName = FText::FromString(FString::Printf(TEXT("%s Warrior %s"), TierNames[TierIndex], PartName));
			GearReward.LogicalSlot = LogicalSlot;
			GearReward.Tier = TierValues[TierIndex];
			GearReward.AttackType = AttackType;
			static const float SwordAttackByTier[] = { 18.0f, 32.0f, 39.0f, 44.0f, 58.0f };
			static const float AxeAttackByTier[] = { 23.0f, 33.0f, 42.0f, 52.0f, 61.0f };
			static const float ClubAttackByTier[] = { 21.0f, 27.0f, 39.0f, 50.0f, 63.0f };
			if (LogicalSlot == EValdrisLogicalSlot::WeaponPrimary)
			{
				if (AttackType == EValdrisAttackType::Axe)
				{
					GearReward.WeaponAtk = AxeAttackByTier[TierIndex];
				}
				else if (AttackType == EValdrisAttackType::Club)
				{
					GearReward.WeaponAtk = ClubAttackByTier[TierIndex];
				}
				else
				{
					GearReward.WeaponAtk = SwordAttackByTier[TierIndex];
				}
				GearReward.ComboFactor = 1.0f;
			}
			else if (LogicalSlot == EValdrisLogicalSlot::ShieldOffhand)
			{
				static const float ShieldDefenseByTier[] = { 12.0f, 15.0f, 19.0f, 25.0f, 32.0f };
				GearReward.ShieldDef = ShieldDefenseByTier[TierIndex];
			}
			else
			{
				static const float HelmDefenseByTier[] = { 4.0f, 5.0f, 7.0f, 9.0f, 12.0f };
				static const float CuirassDefenseByTier[] = { 13.0f, 16.0f, 20.0f, 25.0f, 33.0f };
				static const float ShoulderDefenseByTier[] = { 4.0f, 5.0f, 7.0f, 9.0f, 12.0f };
				static const float GauntletDefenseByTier[] = { 3.0f, 4.0f, 5.0f, 7.0f, 9.0f };
				static const float GreaveDefenseByTier[] = { 6.0f, 7.0f, 9.0f, 11.0f, 14.0f };
				static const float BootDefenseByTier[] = { 4.0f, 5.0f, 6.0f, 7.0f, 9.0f };
				static const float CapeDefenseByTier[] = { 2.0f, 2.0f, 2.0f, 2.0f, 2.0f };
				switch (LogicalSlot)
				{
				case EValdrisLogicalSlot::Helm: GearReward.ArmorDef = HelmDefenseByTier[TierIndex]; break;
				case EValdrisLogicalSlot::Cuirass: GearReward.ArmorDef = CuirassDefenseByTier[TierIndex]; break;
				case EValdrisLogicalSlot::Shoulders: GearReward.ArmorDef = ShoulderDefenseByTier[TierIndex]; break;
				case EValdrisLogicalSlot::Gauntlets: GearReward.ArmorDef = GauntletDefenseByTier[TierIndex]; break;
				case EValdrisLogicalSlot::Greaves: GearReward.ArmorDef = GreaveDefenseByTier[TierIndex]; break;
				case EValdrisLogicalSlot::Boots: GearReward.ArmorDef = BootDefenseByTier[TierIndex]; break;
				case EValdrisLogicalSlot::Cape: GearReward.ArmorDef = CapeDefenseByTier[TierIndex]; break;
				default: GearReward.ArmorDef = 0.0f; break;
				}
			}
			GearInventory->AddItemToBackpack(GearReward);
		}
	}

	if (ARelicRewardChest* ChestActor = Cast<ARelicRewardChest>(GetOwner()))
	{
		if (ChestActor->IdleAuraComponent)
		{
			ChestActor->IdleAuraComponent->DeactivateSystem();
			ChestActor->IdleAuraComponent->DestroyComponent();
			ChestActor->IdleAuraComponent = nullptr;
		}
		if (ChestActor->OpenRewardParticle)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ChestActor->OpenRewardParticle, ChestActor->GetActorLocation(), FRotator::ZeroRotator, FVector(1.0f), true);
		}
		ChestActor->SetLifeSpan(0.35f);
	}
	else if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->SetLifeSpan(0.35f);
	}

	return true;
}

void URelicChestRewardComponent::TriggerAutoCollect()
{
	if (bCollected)
	{
		return;
	}

	AActor* TargetPlayer = PreferredPlayer.IsValid() ? PreferredPlayer.Get() : FRelicRewardHelpers::FindPrimaryPlayerActor(GetWorld());
	if (IsValid(TargetPlayer))
	{
		TryCollectByActor(TargetPlayer);
	}
}

ARelicRewardChest::ARelicRewardChest()
	: IdleAuraParticle(nullptr),
	  SpawnParticle(nullptr),
	  OpenRewardParticle(nullptr),
	  BaseScale(FVector(1.0f, 1.0f, 1.0f)),
	  HoverAmplitude(6.0f),
	  HoverSpeed(2.2f),
	  RunningTime(0.0f),
	  InitialMeshZ(0.0f)
{
	PrimaryActorTick.bCanEverTick = true;

	ChestRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ChestRoot"));
	SetRootComponent(ChestRoot);

	ChestMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestMesh"));
	ChestMesh->SetupAttachment(ChestRoot);
	ChestMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PickupTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("PickupTrigger"));
	PickupTrigger->SetupAttachment(ChestRoot);
	PickupTrigger->InitBoxExtent(FVector(180.0f, 180.0f, 180.0f));
	PickupTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupTrigger->SetGenerateOverlapEvents(true);
	PickupTrigger->OnComponentBeginOverlap.AddDynamic(this, &ARelicRewardChest::OnPickupOverlap);

	IdleAuraComponent = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("IdleAuraComponent"));
	IdleAuraComponent->SetupAttachment(ChestRoot);
	IdleAuraComponent->bAutoActivate = true;

	RewardComponent = CreateDefaultSubobject<URelicChestRewardComponent>(TEXT("RewardComponent"));
}

void ARelicRewardChest::BeginPlay()
{
	Super::BeginPlay();

	if (ChestMesh && !ChestMesh->GetStaticMesh())
	{
		if (UStaticMesh* DefaultMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SM_MERGED_open__gold_8.SM_MERGED_open__gold_8")))
		{
			ChestMesh->SetStaticMesh(DefaultMesh);
		}
	}

	SetActorScale3D(BaseScale);
	if (ChestMesh)
	{
		InitialMeshZ = ChestMesh->GetRelativeLocation().Z;
	}

	if (IdleAuraComponent && IdleAuraParticle)
	{
		IdleAuraComponent->SetTemplate(IdleAuraParticle);
		IdleAuraComponent->ActivateSystem(true);
	}

	if (SpawnParticle && GetWorld())
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SpawnParticle, GetActorLocation(), FRotator::ZeroRotator, FVector(1.0f), true);
	}
}

void ARelicRewardChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	RunningTime += DeltaSeconds;
	if (ChestMesh)
	{
		FVector Rel = ChestMesh->GetRelativeLocation();
		Rel.Z = InitialMeshZ + FMath::Sin(RunningTime * HoverSpeed) * HoverAmplitude;
		ChestMesh->SetRelativeLocation(Rel);
		ChestMesh->AddRelativeRotation(FRotator(0.0f, 35.0f * DeltaSeconds, 0.0f));
	}
}

void ARelicRewardChest::OnPickupOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	if (RewardComponent && IsValid(OtherActor))
	{
		RewardComponent->TryCollectByActor(OtherActor);
	}
}
