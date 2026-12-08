# Valdris Chronicle: Last Relic (Episode I) — Sistema de UI/UX, Assets 2D y Arquitectura C++

## A. Wireframe Textual y Jerarquía Visual (4 Pantallas)

### 1. HUD en Combate (`UValdrisHUDWidget`)

```text
+---------------------------------------------------------------------------------------------------+
| [TOP-LEFT: ALERTA PVP / PROXIMIDAD]        [TOP-CENTER: ACTO & SUPERVIVIENTES]    [TOP-RIGHT]     |
|  (!) 25m: Hostile Contact (Voltaic)         ACT III · THE SIEGE | 09:42           [OATH: 3/4]     |
|  [25m | 70m | 120m | Global]                Survivors: 48/200 | Respawn: 60s ON   Kills: 4 | A: 2 |
|                                             -----------------------------------                   |
|                                             [BOSS: BLACK BELL EXECUTIONER]                        |
|                                             [==================================---] 78%           |
+---------------------------------------------------------------------------------------------------+
|                                    [ CENTRO DESPEJADO: CAMARA TPS ]                               |
|                                     [Prompt Contextual: [E] Loot]                                 |
+---------------------------------------------------------------------------------------------------+
| [BOTTOM-LEFT: VITALES & ARSENAL]                                   [BOTTOM-RIGHT: BELT & SEALS]   |
|  Warrior Lv.35 (Catacombs)                                          [1] [2] [3] [4]  (Viales)     |
|  HP    [=========================-----] 405 / 455                   CD Global: 1.0s | Cast: 0.8s  |
|  Ether [===================-----------] 420 / 610                   ----------------------------  |
|  [Slot 1: Bastard Sword (Active)] [Slot 2: Dual Voltaic]            [Seal 1] [Seal 2] [Seal 3]    |
|  [Shield: Nameless King Buckler]                                    Bastion   Gravity   Cataclysm |
+---------------------------------------------------------------------------------------------------+
```

### 2. Inventario Lógico (`UValdrisInventoryWidget` — Tab Loadout & Stats)

```text
+---------------------------------------------------------------------------------------------------+
| [TABS: LOADOUT & STATS]   [TRANSMOG & MASTERY]                          [Peso/Tier Cap: Gold 35%] |
+------------------------------------+------------------------------+-------------------------------+
|  EQUIPAMIENTO LOGICO (STATS)       |  BOLSA & BOTIN (DATA ONLY)   |  INSPECTOR & COMPARADOR DELTA |
|  [Weapon 1] Bastard Sword (Blue)   |  Grid de items               |  Executioner Greatsword       |
|  [Weapon 2] Dual Voltaic Crossbows |  con borde de rareza         |  Tier: Royal Vestige (Gold)   |
|  [Shield  ] Iron Kite Shield       |  y afijo elemental           |  Net_Dmg:   142.4 -> 168.9 ^  |
|  [Helm / Cuirass / Greaves / Boots]|                              |  Eff_Armor: 164.2 -> 164.2    |
|  VIAL BELT (1-4)                   |  ETHER SEALS EQUIPABLES (3/8)|  Mitig:     62.1%             |
+------------------------------------+------------------------------+-------------------------------+
```

### 3. Transmog y 3 Ejes de Maestría (`UValdrisInventoryWidget` — Tab Transmog & Mastery)

```text
+---------------------------------------------------------------------------------------------------+
| [LOADOUT & STATS]   [TABS: TRANSMOG & MASTERY]       [!] PARIDAD: 100% Weapon Mastery -> MM_Index |
+------------------------------------------------+--------------------------------------------------+
|  COSMETICOS DESACOPLADOS (90 SKINS EP. I)      |  TRES EJES INDEPENDIENTES DE PROGRESION          |
|  * Solo cambian Mesh / Material / VFX.         |  1) Attack Type Lv (Sword/Club/Axe/Distance/Magic|
|  * Cero impacto en Net_Dmg, Armor o Frames.    |  2) Defense Lv (Effective_Armor +1.4%/Lv)        |
|  [Weapon / Shield / Helm / Cuirass / Greaves / |  3) Weapon Mastery (0%-100%) -> MM_Index         |
|   Boots Skins]                                 |  * Royal Vestige Cap: 35% (50% Omni-Lv.100)      |
+------------------------------------------------+--------------------------------------------------+
```

### 4. Pantalla de Coronación (Oath Mode)

```text
+---------------------------------------------------------------------------------------------------+
|                        VALDRIS CHRONICLE · ACT V THE JUDGMENT COMPLETE                            |
|                                   [ INSIGNIA DORADA: #1 KING ]                                    |
|  Rank  Insignia    Jugador           Kills   Assists   Team Heal   Squad_Score   Bonus EXP        |
|  #1    [KING]      Valdris_Knight    9       4         1,250 HP    1,130 pts     +35%             |
|  #2    [CAPTAIN]   Ash_Crossbow      6       7         600 HP        939 pts     +22%             |
|  #3    [COLONEL]   Crypt_Warden      4       8         900 HP        796 pts     +15%             |
|  #4    [SERGEANT]  Iron_Oath         2       5         350 HP        439 pts     +10%             |
+---------------------------------------------------------------------------------------------------+
```

---

## B. Paquete de Prompts para Nano Banana (33 Assets + Estándar UE)

### Plantilla Base de Consistencia
> `2D dark medieval fantasy game UI asset, orthographic flat front view, hand-painted grimdark metal and aged vellum aesthetic, forged blackened iron, muted tarnished gold, crisp high-contrast silhouette, subtle battle wear and scratches, dramatic directional top-left key rim light, solid flat #00FF00 chroma green background (or pure isolated alpha silhouette), zero cast shadow onto background, 12% safe padding margin on all 4 sides, NO text, NO letters, NO numbers, NO watermarks.`

### Importación en Unreal Engine
- **Formato**: PNG 32-bit con canal alfa limpio.
- **Compression Settings**: `UserInterface2D (RGBA)` | **Texture Group**: `UI` | **Mip Gen Settings**: `NoMipmaps` | **sRGB**: `True`.
- **9-Slice en UMG (`Draw As: Box`)**: Marcos de rareza de `256x256 px` con `Margin = 0.22` (~56 px por lado).
- **Resoluciones**: Marcos `256x256`, Siluetas `128x128`, Armas `512x512`, Viales `256x256`, Ether Seals `256x256`, Insignias `512x512`.

### Marcos de Rareza (5)
1. **Grey (Rusted Forge)**: `[Master Style Prefix], square hollow UI item slot border frame, empty dark center for 9-slice scaling, corroded pitted dark iron brackets, chipped rivets, weathered dull grey steel edge, rusted forge tier, centered symmetrical ornament.`
2. **Green (Tempered Steel)**: `[Master Style Prefix], square hollow UI item slot border frame, empty dark center for 9-slice scaling, brushed tempered dark steel border with sharp chamfered corners, subtle emerald-tinted verdigris patina inlays, clean blacksmith rivets, centered symmetrical.`
3. **Blue (Astral Alchemy)**: `[Master Style Prefix], square hollow UI item slot border frame, empty dark center for 9-slice scaling, blackened iron frame inlaid with fine silver filigree and deep sapphire-cyan alchemical corner runes, restrained cold arcane sheen, centered symmetrical.`
4. **Purple (Cursed Relic)**: `[Master Style Prefix], square hollow UI item slot border frame, empty dark center for 9-slice scaling, jagged obsidian-iron gothic frame wrapped in thorny dark bronze clasps and glowing deep amethyst-violet cracked sigils at corners, ominous relic aura.`
5. **Gold (Royal Vestige)**: `[Master Style Prefix], square hollow UI item slot border frame, empty dark center for 9-slice scaling, regal tarnished antique gold and blackened steel sovereign frame, crown-motif corner finials, subtle warm amber-gold inner bevel, royal vestige tier.`

### Siluetas de Slots Vacíos (6)
6. **Weapon**: `[Master Style Prefix], minimalist engraved flat dark slate-grey silhouette icon of a medieval broadsword angled at 45 degrees, subtle etched metallic outline, low-contrast recessed UI slot placeholder.`
7. **Helm**: `[Master Style Prefix], minimalist engraved flat dark slate-grey silhouette icon of a medieval knight greathelm facing front, narrow visor slit cutout, subtle etched metallic outline, recessed UI slot placeholder.`
8. **Cuirass**: `[Master Style Prefix], minimalist engraved flat dark slate-grey silhouette icon of a gothic plate armor breastplate cuirass, subtle etched metallic outline, recessed UI slot placeholder.`
9. **Greaves**: `[Master Style Prefix], minimalist engraved flat dark slate-grey silhouette icon of armored knight leg greaves and knee poleyns, subtle etched metallic outline, recessed UI slot placeholder.`
10. **Boots**: `[Master Style Prefix], minimalist engraved flat dark slate-grey silhouette icon of a single medieval iron sabaton armored boot in side profile, subtle etched metallic outline, recessed UI slot placeholder.`
11. **Shield**: `[Master Style Prefix], minimalist engraved flat dark slate-grey silhouette icon of a pointed medieval heater kite shield with central boss, subtle etched metallic outline, recessed UI slot placeholder.`

### Sprites de Armas Vertical Slice (5)
12. **Executioner Greatsword**: `[Master Style Prefix], isolated 2D weapon sprite of a massive dark gothic executioner greatsword tilted diagonally, blackened heavy iron fuller blade with notches and dried ash stains, flat squared executioner tip, tarnished brass crossguard, worn leather-wrapped long grip.`
13. **Bastard Sword & Shield**: `[Master Style Prefix], isolated 2D paired weapon sprite showing a sharp tempered steel bastard sword crossed slightly behind a battle-worn blackened iron heater shield with tarnished gold rim and deep sword gouges.`
14. **Dual Voltaic Crossbows**: `[Master Style Prefix], isolated 2D paired weapon sprite of two compact one-handed medieval wrist-sized repeating crossbows arranged symmetrically, blackened steel prods, glowing pale voltaic yellow-gold arcane capacitor coils along the rails.`
15. **Dual Rustic Crossbows**: `[Master Style Prefix], isolated 2D paired weapon sprite of two rough iron and weathered dark oak one-handed hand crossbows, rusted forged steel prod limbs, hemp bowstring, simple utilitarian catacomb hunter craft.`
16. **Astral Ash Scepter**: `[Master Style Prefix], isolated 2D weapon sprite of a dark gothic battle scepter forged from blackened iron and charred ash wood, crowned with a floating cracked obsidian crystal emitting restrained pale ember-and-cyan astral light.`

### Viales y Elixires (5)
17. **Master Crimson Elixir**: `[Master Style Prefix], ornate faceted crystal medieval flask reinforced with tarnished gold filigree cage, filled with luminous deep arterial crimson elixir, wax-sealed gold stopper, royal vestige alchemy bottle.`
18. **Anti-Miasma Purifying Elixir**: `[Master Style Prefix], thick apothecary glass vial bound in blackened iron straps, filled with clear glowing emerald-and-silver purifying liquid, sealed with braided twine and etched silver stopper.`
19. **Tempered Crimson Vial**: `[Master Style Prefix], sturdy ribbed medieval glass potion bottle with tempered steel collar, filled with rich ruby-red healing draught, dark cork stopper.`
20. **Concentrated Ether Vial**: `[Master Style Prefix], slender octagonal dark-tinted glass phial with silver neck band, filled with swirling pale sapphire-cyan concentrated ether essence, arcane alchemical stopper.`
21. **Starter Minor Crimson Vial**: `[Master Style Prefix], small crude chipped green-tinted peasant glass vial with rough cork plug, half-filled with dull murky crimson tincture, worn leather tie.`

### Iconos de Ether Seals (8)
22. **Bastion**: `[Master Style Prefix], circular engraved iron medallion icon depicting an unbreakable gothic tower shield and interlocking stone battlements, muted amber-gold inner rune glow.`
23. **Gravity**: `[Master Style Prefix], circular engraved obsidian medallion icon depicting collapsing concentric rings pulling inward toward a dark violet-amethyst singularity core.`
24. **Execution**: `[Master Style Prefix], circular engraved blackened steel medallion icon depicting a downward-plunging guillotine greatsword cleaving a cracked iron crown, deep crimson ember accent.`
25. **Cataclysm**: `[Master Style Prefix], circular engraved charred iron medallion icon depicting a blazing meteor javelin shattering scorched stone, fiery amber-orange fissures.`
26. **Storm**: `[Master Style Prefix], circular engraved dark bronze medallion icon depicting jagged forks of voltaic yellow-white lightning radiating from a tempest eye.`
27. **Translation**: `[Master Style Prefix], circular engraved silvered-iron medallion icon depicting a fractured ghostly silhouette stepping across a spatial rift, pale frost-cyan shimmer.`
28. **Aegis**: `[Master Style Prefix], circular engraved tarnished gold medallion icon depicting crossed wings forming a protective dome around a burning sanctum hearth.`
29. **Restoration**: `[Master Style Prefix], circular engraved iron-and-copper medallion icon depicting a sacred chalice overflowing with emerald-gold restorative mist.`

### Insignias de Coronación (4)
30. **#1 King**: `[Master Style Prefix], grand dark medieval heraldic crest insignia of a sovereign spiked iron-and-gold crown resting above crossed greatswords and a crimson velvet banner ribbon, royal antique gold finish.`
31. **#2 Captain**: `[Master Style Prefix], noble dark medieval heraldic crest insignia of an embossed steel gauntleted fist clutching a war banner spear with tarnished silver-gold laurel trim.`
32. **#3 Colonel**: `[Master Style Prefix], seasoned dark medieval heraldic crest insignia of a winged iron helm flanked by twin halberds on a brushed steel shield.`
33. **#4 / Last Sergeant**: `[Master Style Prefix], humble weathered iron heraldic badge insignia featuring three forged steel chevrons riveted onto an aged leather-and-iron buckler plate.`

---

## C. Replicación (Server vs. Client Tooltip Preview)
- **Autoridad del Servidor**: Replica equipamiento lógico (`EquippedWeapons`, `EquippedArmor`, `EquippedShield`, `VialBelt`, `EquippedEtherSeals`), cooldown compartido de viales (`SharedVialCooldownEndTime`), skins cosméticas (`EquippedTransmogSkins`) y `MasterySnapshot` (`GeneralLevel`, `AttackType` levels, `DefenseLevel`, `ActiveWeaponMastery`, `MMIndex`).
- **Cliente (Solo Tooltip Preview)**: `UValdrisFormulaLibrary` (`CalculateNetDamage`, `CalculateSpellPower`, `CalculateEffectiveArmor`) corre localmente para proyectar deltas en UI sin tráfico de red.

---

## D. Checklist de Verificación
1. **Paridad de skins vs stats**: `ApplyTransmogSkin()` únicamente actualiza `EquippedTransmogSkins` y dispara `OnTransmogChanged`. `GetCurrentNetDamagePreview()` y `GetCurrentEffectiveArmor()` no leen cosméticos.
2. **Bloqueo de respawn desde Act IV**: `IsRespawnAllowed()` retorna `false` en `ActIV_BlackBell` y `ActV_Judgment`, y `UValdrisHUDWidget::UpdateMatchStatus` muestra `BLACK BELL ACTIVE · NO RESPAWN`.
3. **Casos borde de `HP(Lv)`**:
   - `Lv = 1` -> `150.0`
   - `Lv = 8` -> `185.0`
   - `Lv = 9` -> `195.0`
   - `Lv = 100` -> `1105.0`
