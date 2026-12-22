# i1903ee: hit size of every creature and boss ability in The Den of Nalorakk against retail Mythic+ (item 1903)

Offline run on `slice/i1903dx` + `slice/i1903dv`: no party was staged. "Ours after" is calculated from the code and data of this branch, not
measured in a fight. Files: `hit-table.md` (the full table), `retail-debuff-factors.txt`, `hit-sizes.check` + `.txt`, `unit-tests.txt`,
`den-of-nalorakk.guide.diff` (both slices' guide changes together), `tools/`.

## Result

- Every spell, physical or magic, already had the retail size: ratio 0.98-1.01 at +24 on all abilities the affix rules below do not touch.
- Melee was 10-20% too large on nearly every creature, 0.67 on Loa Speaker Nanea, and The Hoardmonger's off-hand swings were full swings.
- After the changes every ability with 10 or more retail hits is within 0.98-1.01, except Harsh Winds (Open).

## What the logged unmitigated amount is

It is the hit before armor, Versatility, damage reduction, Stagger and shields: a tank and a cloth wearer read the same amount for the same
spell. It is not split between targets; none of these spells splits its damage. It still holds the damage-done debuffs players keep on the creature:

- party-wide, exactly 0.952 in 41 of the 54 runs and 1.000 in the other 13;
- the tank's own debuff, on hits at that tank only: 0.748 (18 runs), 0.75-0.77 (4), 0.90-0.92 (5), none in 27.

Magma Totem and Volatile Totem carry no such debuff and read one exact value in every +24 run, on tanks too. Earlier sets compared with
pooled or single-run medians that held these factors. With them removed, tanks with and without a debuff agree within 1% (`retail_base.py`).

Retail hit = effect base points x 9698.07 (CreatureSpellDamage 308506.66 x 1.9393 x 1.621, ContentTuning 1279) x level multiplier x affix, which
is our formula. Multipliers at +24: level 6.98, Tyrannical 1.15, Fortified 1.20. No time-dependent multiplier was found.

Retail swing = CreatureAutoAttackDps x swing time x a modifier of 1.5, 2, 2.5, 3, 3.5, 4, 5, 7 or 8, within 2.5%.

## Causes and changes

| fault | retail evidence | ours before | change |
|---|---|---|---|
| Swing roll (core) | every creature here (70,000 landed swings) and the bosses of the stored raid references keep within about 2.5% of their average, apart from debuff steps | 1.0-1.5 x CreatureAutoAttackDps | `CreatureMeleeRoll.h`: 1.25 x +-2.5%. The average is unchanged for every creature in the world |
| Melee DamageModifier | table | derived from debuffed retail swings and from our swings after the bots' own reduction | retail modifier / 1.25, on the Mythic and Mythic Keystone rows |
| The Hoardmonger's melee | full and half swings in turn, each hand every 2.0 s, modifier 7 | a full swing every 1.0 s: 1.44 x the retail melee | off hand on, BaseAttackTime 2000 |
| Boss minions (core) | Fractured Shivercore: base health 810,814 at every key +2 to +25, Rimeshatter x1.15 with Tyrannical and nothing with Fortified; the same damage for Raging Squall and Echo of Nalorakk | Fortified, no Tyrannical | an enemy summoned by an encounter boss is its minion; a minion takes Tyrannical's damage and nothing of Fortified (`KeystoneAffixScaling.h`, `InstanceScript::IsBossMinion`) |
| Magma Totem 248666 | health and Searing Magma never take Fortified (24 keys, 4,926 hits); Volatile Totem does | Fortified | `InstanceScript::IsUnaffectedByKeystoneAffixes`, this dungeon's script. No client data was found that tells the two totems apart |
| Demoralizing Scream 1262253 | 1157k at +24, Tyrannical (23 hits, 5 runs) | cast by the friendly Zul'jarra, who has no keystone scaling: 145k | cast with Nalorakk as the original caster |
| Bonespiked 1235405, Primal Echo 1246957 | not reduced by armor: the share taken equals the same player's magic hits (1.14 and 1.02 on non-tanks, 1.12 and 1.06 on tanks) | reduced by armor | `spell_custom_attr` 0x8000, as the Bellows |

The minion rule and the swing roll reach other content. In other keystone dungeons a boss's summoned adds lose Fortified (health and damage
1.20) and gain Tyrannical's 1.15 damage.

## The open question about physical hits (i1903k)

There is no fault. Shoot 1246847 is 0.98 of retail (3,557 hits), Pulverize 1240280 1.00 (40 hits), Forceful Slam 1297797 1.00 (287), Overwhelming
Onslaught 1297793 1.00 (4,664). `hold/i1903o` had found the reason: i1903k read Warcraft Logs' damage-taken table, whose absorbed column leaves
Stagger out. The pooled runs confirm it. i1903o's own "0.88 of retail everywhere" compared our amount after Versatility and
damage-taken auras with retail's amount before them. Retail reduces all four by armor, as ours does.

## Not changed

| what | numbers | reason |
|---|---|---|
| Harsh Winds 1252825 | 1,147 hits; retail median 1.35 x level, Fortified gives 1.20, so ours is about 0.89 | the log names the hit player as the source, so the player's own damage bonuses probably raise it (1.00-1.09 at +2); small damage; not in the table |
| Lindormi's Guidance, +2 to +5 | most non-boss enemies have 0.95 health and damage (exact), some do not (Terra Rumbler at +4; up to about a quarter of an ability's hits) | the affix weakens specific enemies and the logs do not give the list; ours weakens none, so ours is 1.05 of retail there |
| Bonespike Slam 1235129, Putrid Burst 1245593, Shattering Frostspike 1235795 | 1, 5 and 2 retail hits, all 1.00 | fewer than 10 hits |
| Earthshatter Slam 1234021 | 8 hits of ours, none in retail | no retail size to compare |
| the bots' learned incoming damage (BotGatherCapacity) | - | bot code; its learned values come from the larger swings until new fights replace them |

## Numbers for one combined +24 run

Compare a landed swing's `original` + `clean`, divided by (1 - `vers_dr`) and the `taken_auras`. The party's own debuffs lower it by about 5-7%.

| check | expected |
|---|---|
| Thornclaw Gatherer, Earthwhisper Tender, Keen-Eyed Striker, Glacial Revenant, Terra Rumbler, Loyal Saberfang | 1083k +-2.5% (1354k for a Saberfang under Bestial Wrath) |
| Frostfang / Curious Yearling / Frigid Mauler | 722k / 541k / 1444k |
| Territorial Matriarch, Spirit of Hunger, Loa Speaker Nanea | 1805k (a Matriarch +50% per Mother's Wrath stack) |
| Avatar of Determination / Sentinel of Winter / Nalorakk | 2527k / 2421k / 2767k |
| The Hoardmonger | 2421k and 1210k in turn, two swings per 2 s |
| Ruthless Totemcaller | 1083k and 541k, two swings per 2 s |
| Stormbound Mystic / Grizzled Warbringer / its rider's 1311572 | 902k / 1263k / 902k |
| Searing Magma 1246825 / Volatile Flames 1309931 | 253k / 406k before mitigation |
| Rimeshatter / Demoralizing Scream | 467k / 1167k before mitigation |
| Bonespiked, Primal Echo | the same share taken as Toxic Spores on the same member, not about 0.72 of it |
| Fractured Shivercore max health | 810,814 x 6.98 = 5.66M |

The Hoardmonger's melee on the tank falls to about 0.69 of its earlier rate, other melee to 0.83-0.97; Nanea's rises to 1.49.
