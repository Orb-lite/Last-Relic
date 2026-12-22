#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ValdrisUITypes.generated.h"

class UTexture2D;
class USkeletalMesh;
class UStaticMesh;
class UMaterialInterface;
class UObject;

UENUM(BlueprintType)
enum class EValdrisItemTier : uint8
{
	RustedForge		UMETA(DisplayName = "Rusted Forge (Grey)"),
	TemperedSteel	UMETA(DisplayName = "Tempered Steel (Green)"),
	AstralAlchemy	UMETA(DisplayName = "Astral Alchemy (Blue)"),
	CursedRelic		UMETA(DisplayName = "Cursed Relic (Purple)"),
	RoyalVestige	UMETA(DisplayName = "Royal Vestige (Gold)")
};

UENUM(BlueprintType)
enum class EValdrisElementAffix : uint8
{
	None	UMETA(DisplayName = "None"),
	Embers	UMETA(DisplayName = "Embers"),
	Frost	UMETA(DisplayName = "Frost"),
	Miasma	UMETA(DisplayName = "Miasma"),
	Voltaic	UMETA(DisplayName = "Voltaic")
};

UENUM(BlueprintType)
enum class EValdrisAttackType : uint8
{
	Sword		UMETA(DisplayName = "Sword"),
	Club		UMETA(DisplayName = "Club"),
	Axe			UMETA(DisplayName = "Axe"),
	Distance	UMETA(DisplayName = "Distance"),
	Magic		UMETA(DisplayName = "Magic")
};

UENUM(BlueprintType)
enum class EValdrisLogicalSlot : uint8
{
	WeaponPrimary	UMETA(DisplayName = "Weapon 1"),
	WeaponSecondary	UMETA(DisplayName = "Weapon 2"),
	ShieldOffhand	UMETA(DisplayName = "Shield / Off-hand"),
	Helm			UMETA(DisplayName = "Helm"),
	Cuirass			UMETA(DisplayName = "Cuirass"),
	Greaves			UMETA(DisplayName = "Greaves"),
	Boots			UMETA(DisplayName = "Boots"),
	VialBelt		UMETA(DisplayName = "Vial Belt"),

	EtherSeal		UMETA(DisplayName = "Ether Seal"),
	Shoulders		UMETA(DisplayName = "Shoulders"),
	Gauntlets		UMETA(DisplayName = "Gauntlets"),
	Cape			UMETA(DisplayName = "Cape")
};
UENUM(BlueprintType)
enum class EValdrisEtherSealType : uint8
{
	Bastion		UMETA(DisplayName = "Bastion"),
	Gravity		UMETA(DisplayName = "Gravity"),
	Execution	UMETA(DisplayName = "Execution"),
	Cataclysm	UMETA(DisplayName = "Cataclysm"),
	Storm		UMETA(DisplayName = "Storm"),
	Translation	UMETA(DisplayName = "Translation"),
	Aegis		UMETA(DisplayName = "Aegis"),
	Restoration	UMETA(DisplayName = "Restoration")
};

UENUM(BlueprintType)
enum class EValdrisMatchMode : uint8
{
	Oath		UMETA(DisplayName = "Oath Mode (Squads)"),
	Wanderer	UMETA(DisplayName = "Wanderer Mode (1 vs 199)")
};

UENUM(BlueprintType)
enum class EValdrisMatchAct : uint8
{
	ActI_Landfall	UMETA(DisplayName = "Act I: The Landfall"),
	ActII_Hunt		UMETA(DisplayName = "Act II: The Hunt"),
	ActIII_Siege	UMETA(DisplayName = "Act III: The Siege"),
	ActIV_BlackBell	UMETA(DisplayName = "Act IV: The Black Bell"),
	ActV_Judgment	UMETA(DisplayName = "Act V: The Judgment")
};

UENUM(BlueprintType)
enum class EValdrisCoronationRank : uint8
{
	King		UMETA(DisplayName = "#1 King (+35% EXP)"),
	Captain		UMETA(DisplayName = "#2 Captain (+22% EXP)"),
	Colonel		UMETA(DisplayName = "#3 Colonel (+15% EXP)"),
	Sergeant	UMETA(DisplayName = "#4 / Last Sergeant (+10% EXP)")
};

UENUM(BlueprintType)
enum class EValdrisPvPAlertTier : uint8
{
	None		UMETA(DisplayName = "Clear"),
	Alert120m	UMETA(DisplayName = "120m Distant Contact"),
	Alert70m	UMETA(DisplayName = "70m Approaching Squad"),
	Alert25m	UMETA(DisplayName = "25m Immediate Threat"),
	Global		UMETA(DisplayName = "Global Black Bell Hunt")
};

/**
 * Datos puramente logicos de equipamiento (PROHIBIDO mezclar meshes, materiales o skins aqui).
 */
USTRUCT(BlueprintType)
struct VC_LASTRELIC_API FValdrisGearItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	EValdrisLogicalSlot LogicalSlot = EValdrisLogicalSlot::WeaponPrimary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	EValdrisItemTier Tier = EValdrisItemTier::RustedForge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	EValdrisAttackType AttackType = EValdrisAttackType::Sword;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	EValdrisElementAffix ElementalAffix = EValdrisElementAffix::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	float WeaponAtk = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	float ComboFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	float ArmorDef = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	float ShieldDef = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	float VialHealHP = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	float VialRestoreEther = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	int32 Charges = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	int32 MaxCharges = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	bool bPurifiesMiasma = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	EValdrisEtherSealType SealType = EValdrisEtherSealType::Bastion;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	float SpellBasePower = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Logic")
	TSoftObjectPtr<UTexture2D> LogicalIcon;

	bool IsValidItem() const
	{
		return !ItemId.IsNone();
	}
};

/**
 * Datos puramente cosmeticos (Transmog). NUNCA contiene stats, hitboxes ni modificadores de frames.
 */
USTRUCT(BlueprintType)
struct VC_LASTRELIC_API FValdrisTransmogSkinData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	FName SkinId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	EValdrisLogicalSlot TargetSlot = EValdrisLogicalSlot::WeaponPrimary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	EValdrisItemTier VisualTier = EValdrisItemTier::RustedForge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	TSoftObjectPtr<UTexture2D> PreviewIcon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	TSoftObjectPtr<USkeletalMesh> SkeletalMeshOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	TSoftObjectPtr<UStaticMesh> StaticMeshOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	TSoftObjectPtr<UMaterialInterface> MaterialOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Cosmetic")
	TSoftObjectPtr<UObject> VfxTrailOverride;

	bool IsValidSkin() const
	{
		return !SkinId.IsNone();
	}
};

UCLASS(BlueprintType)
class VC_LASTRELIC_API UValdrisTransmogSkinAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Valdris|Cosmetic")
	FValdrisTransmogSkinData SkinData;
};

/**
 * Tres ejes separados de progresion + paridad MM_Index.
 */
USTRUCT(BlueprintType)
struct VC_LASTRELIC_API FValdrisMasterySnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 GeneralLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 SwordLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 ClubLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 AxeLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 DistanceLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 MagicLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 DefenseLevel = 1;

	/** Weapon Mastery independiente en rango [0.0, 1.0] (0% a 100%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ActiveWeaponMastery = 0.0f;

	/** Indice de emparejamiento actualizado al alcanzar 100% Weapon Mastery (organico o por skin). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Progression")
	int32 MMIndex = 1000;

	int32 GetAttackTypeLevel(EValdrisAttackType Type) const
	{
		switch (Type)
		{
		case EValdrisAttackType::Sword:		return SwordLevel;
		case EValdrisAttackType::Club:		return ClubLevel;
		case EValdrisAttackType::Axe:		return AxeLevel;
		case EValdrisAttackType::Distance:	return DistanceLevel;
		case EValdrisAttackType::Magic:		return MagicLevel;
		default:							return 1;
		}
	}

	bool IsOmniLv100() const
	{
		return SwordLevel >= 100
			&& ClubLevel >= 100
			&& AxeLevel >= 100
			&& DistanceLevel >= 100
			&& MagicLevel >= 100
			&& DefenseLevel >= 100;
	}
};

USTRUCT(BlueprintType)
struct VC_LASTRELIC_API FValdrisMatchStatusData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	EValdrisMatchMode MatchMode = EValdrisMatchMode::Oath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	EValdrisMatchAct CurrentAct = EValdrisMatchAct::ActI_Landfall;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	float MatchElapsedSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	int32 SurvivorsAlive = 200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	int32 TotalLobbyPlayers = 200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	int32 LivingSquadAllies = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	EValdrisPvPAlertTier PvPAlert = EValdrisPvPAlertTier::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	bool bBossActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	FText ActiveBossName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Match")
	float BossHealthPercent = 1.0f;
};


USTRUCT(BlueprintType)
struct VC_LASTRELIC_API FValdrisCoronationEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Coronation")
	FText PlayerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Coronation")
	int32 Kills = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Coronation")
	int32 Assists = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Coronation")
	float TeamHealingHP = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Valdris|Coronation")
	EValdrisCoronationRank Rank = EValdrisCoronationRank::Sergeant;
};

/**
 * Paleta oficial de Valdris Chronicles: hierro volcanico forjado, bronce de cadena, oro cepillado y brasas.
 */
struct FValdrisStylePalette
{
	FORCEINLINE static FLinearColor CharredStoneBg()     { return FLinearColor(0.039f, 0.043f, 0.055f, 0.94f); }
	FORCEINLINE static FLinearColor ForgedIronSurface()  { return FLinearColor(0.082f, 0.094f, 0.118f, 0.96f); }
	FORCEINLINE static FLinearColor AntiqueBronzeTrim()  { return FLinearColor(0.549f, 0.416f, 0.196f, 1.0f); }
	FORCEINLINE static FLinearColor BrushedGoldText()    { return FLinearColor(0.898f, 0.792f, 0.529f, 1.0f); }
	FORCEINLINE static FLinearColor ParchmentBone()      { return FLinearColor(0.867f, 0.824f, 0.745f, 1.0f); }
	FORCEINLINE static FLinearColor MoltenEmberAccent()  { return FLinearColor(0.976f, 0.451f, 0.086f, 1.0f); }
	FORCEINLINE static FLinearColor CrimsonBloodFill()   { return FLinearColor(0.620f, 0.106f, 0.106f, 1.0f); }
	FORCEINLINE static FLinearColor AstralEtherFill()    { return FLinearColor(0.200f, 0.620f, 0.880f, 1.0f); }
	FORCEINLINE static FLinearColor EngravedShadow()     { return FLinearColor(0.012f, 0.012f, 0.018f, 0.92f); }
};

UCLASS()
class VC_LASTRELIC_API UValdrisFormulaLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float CalculateMaxHP(int32 GeneralLevel)
	{
		const int32 ClampedLv = FMath::Max(1, GeneralLevel);
		if (ClampedLv <= 8)
		{
			return 150.0f + static_cast<float>(ClampedLv - 1) * 5.0f;
		}
		return 185.0f + static_cast<float>(ClampedLv - 8) * 10.0f;
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float CalculateMaxEther(int32 GeneralLevel)
	{
		const int32 ClampedLv = FMath::Max(1, GeneralLevel);
		return 100.0f + 15.0f * static_cast<float>(ClampedLv - 1);
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float CalculateEffectiveArmor(float ArmorDef, float ShieldDef, int32 DefenseLevel)
	{
		const float RawDef = FMath::Max(0.0f, ArmorDef + ShieldDef);
		const int32 ClampedDefLv = FMath::Max(1, DefenseLevel);
		return RawDef * (1.0f + static_cast<float>(ClampedDefLv) * 0.014f);
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float CalculateArmorMitigation(float EffectiveArmor)
	{
		const float SafeArmor = FMath::Max(0.0f, EffectiveArmor);
		return SafeArmor / (100.0f + SafeArmor);
	}

	/**
	 * Net_Dmg = [(Weapon_Atk * (1 + Weapon_Mastery * 0.12)) * (1 + Attack_Type_Lv * 0.015) + General_Lv * 0.35] * Factor * 0.60 * (100 / (100 + Armor))
	 */
	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float CalculateNetDamage(
		float WeaponAtk,
		float WeaponMasteryNormalized,
		int32 AttackTypeLevel,
		int32 GeneralLevel,
		float Factor,
		float TargetEffectiveArmor)
	{
		const float Mastery = FMath::Clamp(WeaponMasteryNormalized, 0.0f, 1.0f);
		const float SafeArmor = FMath::Max(0.0f, TargetEffectiveArmor);
		const float BaseTerm = (WeaponAtk * (1.0f + Mastery * 0.12f))
			* (1.0f + static_cast<float>(FMath::Max(1, AttackTypeLevel)) * 0.015f)
			+ static_cast<float>(FMath::Max(1, GeneralLevel)) * 0.35f;

		return BaseTerm * FMath::Max(0.0f, Factor) * 0.60f * (100.0f / (100.0f + SafeArmor));
	}

	/**
	 * Spell_Power = [Spell_Base * (1 + Magic_Level * 0.018) + General_Lv * 0.45] * (100 / (100 + Armor))
	 */
	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float CalculateSpellPower(
		float SpellBase,
		int32 MagicLevel,
		int32 GeneralLevel,
		float TargetEffectiveArmor)
	{
		const float SafeArmor = FMath::Max(0.0f, TargetEffectiveArmor);
		const float RawSpell = SpellBase * (1.0f + static_cast<float>(FMath::Max(1, MagicLevel)) * 0.018f)
			+ static_cast<float>(FMath::Max(1, GeneralLevel)) * 0.45f;

		return RawSpell * (100.0f / (100.0f + SafeArmor));
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static int32 CalculateSquadScore(int32 Kills, int32 Assists, float TeamHealingHP)
	{
		const int32 HealPoints = FMath::FloorToInt(FMath::Max(0.0f, TeamHealingHP) / 25.0f);
		return (FMath::Max(0, Kills) * 100) + (FMath::Max(0, Assists) * 45) + HealPoints;
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float GetCoronationExpBonusMultiplier(EValdrisCoronationRank Rank)
	{
		switch (Rank)
		{
		case EValdrisCoronationRank::King:		return 0.35f;
		case EValdrisCoronationRank::Captain:	return 0.22f;
		case EValdrisCoronationRank::Colonel:	return 0.15f;
		case EValdrisCoronationRank::Sergeant:
		default:								return 0.10f;
		}
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static float GetRoyalVestigeDropCap(const FValdrisMasterySnapshot& Snapshot)
	{
		return Snapshot.IsOmniLv100() ? 0.50f : 0.35f;
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static bool IsRespawnAllowed(EValdrisMatchMode Mode, EValdrisMatchAct Act, int32 LivingSquadAllies)
	{
		if (Mode == EValdrisMatchMode::Wanderer)
		{
			return false;
		}
		if (Act == EValdrisMatchAct::ActIV_BlackBell || Act == EValdrisMatchAct::ActV_Judgment)
		{
			return false;
		}
		return LivingSquadAllies >= 1;
	}

	UFUNCTION(BlueprintPure, Category = "Valdris|Formulas")
	static FLinearColor GetTierColor(EValdrisItemTier Tier)
	{
		switch (Tier)
		{
		case EValdrisItemTier::RustedForge:		return FLinearColor(0.45f, 0.48f, 0.52f, 1.0f);
		case EValdrisItemTier::TemperedSteel:	return FLinearColor(0.18f, 0.62f, 0.35f, 1.0f);
		case EValdrisItemTier::AstralAlchemy:	return FLinearColor(0.18f, 0.58f, 0.88f, 1.0f);
		case EValdrisItemTier::CursedRelic:		return FLinearColor(0.58f, 0.22f, 0.78f, 1.0f);
		case EValdrisItemTier::RoyalVestige:	return FLinearColor(0.84f, 0.64f, 0.22f, 1.0f);
		default:								return FLinearColor::White;
		}
	}
};
