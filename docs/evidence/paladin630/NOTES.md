# Item 630 - Protection paladin baseline: retail vs TrinityCore

Character: **Andra** (guid 4, account 1, Human Paladin, L90, existing native paladin; equipment slots and
backpack deleted from `character_inventory` while offline = GM setup, then switched to Protection through
`C_SpecializationInfo.SetSpecialization(2)`). Mace: `.additem 275536 1 1651` (bonus list 1651 = ItemBonus
Type 1 +179 -> ilvl 279; stats read back: Int 328, Sta 1030, Crit 46, Mastery 32, DPS 32.115 - retail: Int 328, DPS 32.1).
Everything below was read through `.wth eval` (probe: `probe.sh`; raw replies: `raw/*.txt`; the lines are in Server.log as
`WTH reply ... ok=1`, asserted by `paladin630.check`, 7 passed 0 failed). No GM `.aura`/`.cast` on the paladin.

## Loadout round trip - PASS
Import: `PlayerSpellsFrame.TalentsFrame:ImportLoadout(S,"Prot630")` with the panel shown (Blizzard_PlayerSpells; the
treeInfo-nil error only occurs while the frame is hidden). Export `C_Traits.GenerateImportString(C_ClassTalents.GetActiveConfigID())`
== `CIEAzbn3egSOtoSwvPw1U1vTLsZsMLjZMzMzMLbjxsMmlZMAADAAAAAAaamhZMzwY2aDADMgZw2AAAIAzMLbLtMzYxyCGAMmhxAgZGAMzAGL` (identical, server stored it: new
`character_trait_config` "Prot630" with 81 `character_trait_entry` rows).

## Counterfactuals - PASS
1. Mace removed (`.additem 275536 -1`; client Pickup/PutInBackpack is taint-blocked): every reading returns to the naked row
   exactly (sp 728, hp 137540, sta 6877, Consecration 2,102, ...). The mace changes SP/Sta/Crit/Mast/AS/parry/block; nothing stuck.
2. `.reset talents Andra`: Blessed Hammer `IsPlayerSpell` true->false (still tooltip 209), Aegis of Light (353367) and Divine
   Bulwark passive text lose their rows / block text drops the spell/DoT half, Avenger's Shield 1,528 -> 1,288 (talent damage), stats
   fall. The talent-driven facts move with the loadout. HoJ base cooldown cannot be read idle (see below).

## The table (TC naked = no equipment; TC + mace = Preyhunter's Scepter ilvl 279)
Delta = TC - retail. >2% rows are the findings (bold).

| value | retail naked | TC naked | delta | retail +mace | TC +mace | delta | suspected cause |
|---|---|---|---|---|---|---|---|
| Strength | 644 | 644 | 0 | 644 | 644 | 0 | - |
| Stamina | 6876 | 6877 | +1 | 8416 | 8416 | 0 | rounding only |
| Health | 137520 | 137540 | +20 (0.01%) | 168320 | 168320 | 0 | Health = Stamina x 20 holds on TC (6877x20); retail naked rounds 1 lower |
| Crit | 9% | 9 | 0 | 10.02% (47) | 10 (46) | -0.02 | item rating 46 vs retail 47 (Human 2% in retail rating?), `GetCritChance` returns rounded |
| Haste | 5% | 5 | 0 | 5% | 5 | 0 | - |
| Mastery | 12% | 12 | 0 | 12.72% (33) | 12.70 (32) | -0.02 | rating 32 vs 33 (same as crit) |
| Versatility | 0% | 0 | 0 | 0% | 0 | 0 | - |
| Leech | 0% | 0 | 0 | 0.49% (34) | 0 (0) | **-0.49** | not engine: the retail mace carries a Leech (tertiary) 34 stat from its bonus; TC `GetItemStats` for bonus 1651 has no `ITEM_MOD_CR_LIFESTEAL`; needs the real veteran-track bonus ids |
| Spell power | 732 | 728 | -4 (-0.55%) | 951 | 951 | 0 | mace exact, naked low: unarmed baseline differs (AP 721 naked vs 726 mace, so SP is not AP-derived at the margin); `Player::UpdateSpellDamageAndHealingBonus` StatSystem.cpp:171 / `HandleOverrideSpellPowerByAttackPower` SpellAuraEffects.cpp:4092 (the "NYI" comment at SpellAuraDefines.h:453 is stale - it is implemented) |
| Attack speed | 1.91 | 1.904 | -0.3% | 2.48 | 2.476 | -0.2% | client display rounding |
| Armor | 0 | 0 | 0 | - | 0 | - | same (naked has none) |
| Dodge | 3% | **0** | **-3** | - | 0 | - | `Player::UpdateDodgePercentage`: paladin base dodge 3% missing (not in TC class dodge table / `GetDodgeChance` floor) |
| Parry | 6.36% | **5** | **-1.36** | 7.18% | **5.91** | **-1.27** | Riposte (161800) parry = 100% of gear crit adds 0.91 on TC (46 crit = 0.91%? ok) but base 5 vs retail 6.36; `UpdateParryPercentage` StatSystem.cpp:657 base class table |
| Block | 20.49% | **24** | **+3.51** | 21.07% | **24.70** | **+3.63** | Divine Bulwark adds +12.0% (12.7 w/ mace) per its text; TC base block ~12 vs retail ~8.5: `UpdateBlockPercentage` StatSystem.cpp:490 / base block 5%+shield? (no shield equipped on either sheet) |

| ability (SpellID) | retail naked | TC naked | delta | retail + mace | TC + mace | delta | other facts (TC) |
|---|---|---|---|---|---|---|---|
| Consecration 26573 | 2113 | 2102 | -0.5% | 2746 | 2746 | 0 | 50% slow, limit 1; base cd 9 s in DB2 (retail 4.3 with loadout - not readable idle) |
| Flash of Light 19750 | 3696 | 3676 | -0.5% | 4802 | 4802 | 0 | cost reads 0 (retail 25000 mana = 10% base, DB2 SpellPower 10%, required aura 137027) |
| Hammer of Justice 853 | - | - | - | - | - | - | 1750 mana, 6 s stun; base cd DB2 45 s (retail 30 s with talent) - cooldown reads 0 idle |
| Hand of Reckoning 62124 | - | - | - | - | - | - | 1500 mana, cd 8 s, +800% threat 6 s: match |
| Judgment 275779 | 4427 | 4403 | -0.5% | 5751 | 5751 | 0 | 2 charges, 4.714 s recharge (retail 4.7), +50% next HoPo ability, +1 HoPo: match |
| Shield of the Righteous 53600 | 1825 / +1236 armor | 1815 / +1236 | -0.5% | 2371 | 2371 | 0 | armor +1236 4.5 s unchanged by mace: match; 3 HoPo |
| Word of Glory 85673 | 12783 | 12713 | -0.5% | 16608 | 16608 | 0 | self +300% by missing health, 100% refund text: match |
| Avenger's Shield 31935 | 1537 | 1528 | -0.6% | 1997 | 1997 | 0 | 3 s silence, +4 jumps, 8 s absorb 75%: match; base cd DB2 15 s (retail 14 s) |
| Blessed Hammer 204019 | 250 / -218 | 248 / -216 | -0.8% | 324 / -283 | 324 / -283 | 0 | 800 mana, 3 charges, 4.761 s recharge (retail 4.8): match |
| Divine Toll 375576 | - | - | - | - | - | - | 7500 mana, 5 targets, +1 HoPo per target: match; base cd 60 s |
| Aegis of Light 353367 | Sta +30%, Armor +70% | same text | 0 | | | | passive text identical; armor 0 naked, so the +70% is not testable here |
| Divine Bulwark 76671 | 12 / 24 / 12 | 12.0 / 24.0 / 12.0 | 0 | 12.7 / 25.4 / 12.7 | 12.7 / 25.4 / 12.7 | 0 | mastery scaling match |
| Riposte 161800 | parry = 100% gear crit | same text | 0 | | | | text match, see parry row |
| The Human Spirit 20598 | +2% secondary | same text | 0 | | | | match |

Result: **with the mace every tooltip value equals retail**. Naked every ability is -0.5..-0.8% = exactly the SP 728 vs 732 gap
(728/732 = 0.9945). The only real engine gaps: **base Dodge (0 vs 3%), Parry (5 vs 6.36) and Block (24 vs 20.49)**; Leech is item data.

## Not read, and why (open for the follow-up)
* **Actual hit damage (the cast-and-read step)**: the Midnight client hides it from addon code. `COMBAT_LOG_EVENT_UNFILTERED`
  delivers nothing to an addon frame; `C_DamageMeter` totals, `UnitHealth("target")`, `UnitPower` and every stat in combat read
  `<secret>` ("only allowed during untainted exec"). Casting itself works (`type /cast ...` and key presses; a floating 2,673 was
  seen), but the amounts could not be read. The tooltip numbers above are client-side from the server's SP + SpellEffect coefficients,
  so they prove the SP/coefficients, not that `Unit::SpellDamageBonusDone` (Unit.cpp:7115) applies them on a hit. A follow-up needs a
  server-side read: a world log of `SpellNonMeleeDamage` amounts, or the secure carrier extended with a combat-log read.
* Effective HoJ/AS/Consecration cooldowns with the loadout: `C_Spell.GetSpellCooldown` is 0 idle and `GetSpellBaseCooldown` reads 0.
  DB2 base values: HoJ 45 s, AS 15 s, Consecration 9 s, Divine Toll 60 s. Retail 30 / 14 / 4.3 come from talents / Prot passives;
  verify by casting once and reading the cooldown after.
* Retail Leech on the mace: use the real Veteran-track bonus ids (not only 1651) to reproduce its tertiary stat.
* Gotchas: `.additem` is `Console::No` (type it in the client chat); a full backpack gives "Cannot create item"; `PickupInventoryItem`/
  `PutItemInBackpack` are taint-blocked (`UseContainerItem` equips fine); Lua globals vanish at each relog (re-run `probe.sh` `defs`);
  "What's New" modal covers the screen on first login (click 640,535); `ImportLoadout` needs `PlayerSpellsFrame:Show()` first.
