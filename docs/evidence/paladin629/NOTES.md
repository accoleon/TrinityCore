# Item 629 - Flash of Light 19750 "costs no mana" on a Prot paladin

Slice `slice-fol629`, character **Andra** (guid 4, native L90 Human Paladin, `.gm off`, no GM auras, no `.learn`/`.aura`/`.cast`).
Spec switched only in the client (`C_SpecializationInfo.SetSpecialization`, server cast 200749). FoL placed on action slot 9
(`C_Spell.PickupSpell` + `PlaceAction`), self-targeted with F1, cast with `tools/client-testing/cast-sampler.py` (each cast
checked on its `spells.cast GO` line) - the first cast by `./client.sh key 9`.

## Verdict: no engine defect - item 630's "cost reads 0" was a probe artefact

`C_Spell.GetSpellPowerCost(19750)` returns **every** SpellPower row of the spell, one per spec aura, in OrderIndex order:

| row | aura | Prot (spec 2) client reads | Holy (spec 1) client reads |
|---|---|---|---|
| 809 (10%) | 137027 Retribution Paladin | `0:137027:false` | `0:137027:false` |
| 305212 (10%) | 137028 Protection Paladin | **`25000:137028:true`** | `0:137028:false` |
| 305213 (0.6%) | 137029 Holy Paladin | `0:137029:false` | **`1500:137029:true`** |
| 305265 (10%) | 417383 Initial Paladin | `0:417383:false` | `0:417383:false` |

Item 630's probe (`paladin630/probe.sh`, `H()`) recorded `c[1].cost` - the **Retribution** row, which is 0 for every
non-Ret paladin. Reproduced in Prot in one read: `{"p630",2,0,"fixed",25000}` = spec 2, `c[1].cost` 0, first held row 25000.
Hypothesis 1 (aura missing) is false: `IsPlayerSpell(137028)` true and the 137028 row's `hasRequiredAura` true.
Hypothesis 2 (cost zeroed/refunded) is false: the server takes exactly 25000 per cast (below). Hypothesis 3 (only the
client reads 0) is true only of the probe's index, not of the client: the client computes 25000 too.

Server side (`Spell::TakePower`, Spell.cpp): `SpellInfo::CalcPowerCost` builds a cost row only when
`HasAura(RequiredAuraSpellID)` (SpellInfo.cpp:4053), so a `cost=25000` POWER line is itself the proof the server holds
137028; `cost=1500` in Holy shows the gate follows the spec aura. 25000 = 10% x GetCreateMana 250000 (BaseMp Paladin L90).

## Server evidence (Server.log, this boot; `server-lines.txt`)

```
INFO spells.cast POWER caster=Andra spell=19750 power=0 cost=25000 before=156939 after=131939
INFO spells.cast POWER caster=Andra spell=19750 power=0 cost=25000 before=182886 after=157886
INFO spells.cast POWER caster=Andra spell=19750 power=0 cost=25000 before=165430 after=140430
INFO WTH reply req=12 player=Andra ok=1 json={"results":[[1,false,true,"0:137027:false","0:137028:false","1500:137029:true","0:417383:false"]]}
INFO spells.cast POWER caster=Andra spell=19750 power=0 cost=1500 before=27150 after=25650
INFO WTH reply req=18 player=Andra ok=1 json={"results":[[2,true,"0:137027:false","25000:137028:true","0:137029:false","0:417383:false"]]}
INFO spells.cast POWER caster=Andra spell=19750 power=0 cost=25000 before=33030 after=8030
INFO WTH reply req=21 player=Andra ok=1 json={"results":["p630",2,0,"fixed",25000]}
```

(No mana modifier applies: before - after == cost on every line, so no refund/modifier spell id to name.)

## Changes
- `src/server/game/Spells/Spell.cpp` `Spell::TakePower`: new `spells.cast POWER caster= spell= power= cost= before= after=`
  line for client-requested player casts (same gate and logger as item 702's GO/FAIL lines; a separate line so the GO
  line's "target last" shape that cast-sampler parses is unchanged). It is the measurement tool; the cost path is untouched.
- `docs/evidence/paladin630/probe.sh`: `H()` now takes the first held row (`C()`), not `c[1]`; row 46 of its NOTES annotated.

## Acceptance
`tools/observe/observe slice-fol629 check docs/evidence/paladin629/fol-cost.check` -> 8 passed, 0 failed (`fol-cost.check.out`).
The counterfactual is in the same check: the Holy reads (1500 on 137029, 0 on 137028) and the 630 expression reading 0 in
Prot. A "pre-fix binary" counterfactual does not exist: no cost code changed, the defect was the probe index.
