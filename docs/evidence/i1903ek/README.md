# i1903ek: boss damage of the five specs at +24 against the reference (item 1903)

Offline: archives, client data, source and SimulationCraft's midnight branch. No party was staged, so **no number below was measured on the
fixed build**. Ours is i1903dj runs 8 and 9 (+24, The Hoardmonger, 27 pulls); `phase-hoard.txt` and
`perhit-before.txt` add runs 4 and 6 (53 pulls), so a rerun over 8 and 9 alone differs from them slightly. The reference is mplus-ref 26582959.

## Result

- All 27 pulls of these two runs wiped, after 107 s on average (202 s at most). Deaths decide the boss, not damage while alive: the median time to
  death is 34 s (Arms), 56 s (Feral), 58 s (Outlaw).
- While alive the party deals 810k/s to The Hoardmonger, the reference 815k/s in the same seconds. That parity is a sum of errors: the tank is
  57% over; the three damage specs are 6-8% under and the healer 33% under.
- The fixes correct damage in both directions and lower the projected sum slightly (810 to 798k/s).

## Per boss: the reference, and the projection (`project.py`, `projection.txt`)

| boss | reference kill | boss health | party k/s, trash included | projected before | projected after |
|---|---|---|---|---|---|
| The Hoardmonger | 237 s (12.3% of 1921 s) | 197M | 1542 | 237 s | 241 s (12.6%) |
| Sentinel of Winter | 224 s (11.7%) | 178M, and 35M Fractured Shivercore | 1707 | 223 s | 227 s (11.8%) |
| Nalorakk | 223 s (11.6%) | 181M | 1346 | 223 s | 227 s (11.8%) |
| all three | 684 s (35.6%) | | | 683 s | 695 s (36.2%) |

The projection assumes that nobody dies, that the same trash is pulled into the boss, and that our ratio at The Hoardmonger holds at the other
two bosses. With Outlaw at the reference's rate after i1903dr's changes (unmeasured) the sum is 680 s. Damage per ability, uptime and adds are
in `ref-26582959-*.txt` and `reftime-*.txt`.

## Per spec on The Hoardmonger alone, seconds alive (`one-hoard-dj89.txt`)

| spec | ours k/s | reference k/s | ratio | main causes |
|---|---|---|---|---|
| Brewmaster | 149 | 95 | 1.57 | Empty Barrel 10.7 a minute against 3.5, Keg Smash 14.9 against 10.1, more Aspect of Harmony |
| Feral | 206 | 218 | 0.94 | Unseen Slash too high, hiding low Frantic Frenzy and Rake ticks and 17.9 against 24.4 Shreds a minute outside cooldowns |
| Arms | 224 | 241 | 0.93 | Deep Wounds, no procs during Bladestorm; 255 against 303k/s inside Avatar |
| Outlaw | 210 | 229 | 0.92 | finisher and builder hits 0.84-0.89 of the reference, Between the Eyes 9.9 against 12.4 a minute |
| Restoration | 21 | 32 | 0.67 | Lava Burst 1.0 a minute against 5.0 |

## Fixes on this branch, by size (k/s alive, estimated)

| fix | where | effect |
|---|---|---|
| Unseen Slash 1271863 carried its remainder twice (core and script) | `spell_druid.cpp` `TriggerUnseenAttack`; script removed | Feral **-15** |
| Empty Barrel (1265129) came from 20% of every cast, not of Brews | `spell_monk_bring_me_another_barrel`, world `2026_12_21_14` | Brewmaster **-11**, about -5 more in Keg Smash |
| A rolling periodic aura lost its part tick at every refresh | `SpellAuraEffects.cpp`, `CalculateAmount` | Frantic Frenzy up to +5; most of the Deep Wounds figure below |
| Triggered spells were refused during Bladestorm (aura 263) | `Spell.cpp`, `CheckCast` | Arms +3.5 in item procs and Perfected Guillotine; with the row above Deep Wounds +4.8 |
| Prowl and Rake now stand before Feral and Frantic Frenzy | `103_feral.dsl` | Feral +3.5 |
| Invoke Niuzao was never cast at a boss | `268_brewmaster.dsl` | Brewmaster +2 |
| Blade Rush outside Adrenaline Rush below 3 enemies; Blade Flurry as a builder only on 2-3 or more | `260_outlaw.dsl` | not estimated |

The remainder fix reaches **every** rolling periodic spell of every class, heals included. The Bladestorm fix reaches every aura-263 effect.
`rolling.py` replays Deep Wounds: with the fixes the mean tick is 2.63 applications instead of 1.77. The reference's hits need 2.63k a unit
under the new rule and ours 2.80k under the old one, so one coefficient fits both sides within 7%.

Judged fixed by the merged i1903dr and i1903ds from their code, not measured: Outlaw's Cloud Cover, Restless Blades, Alacrity, Fatal Flourish
and Killing Spree; Feral's Exacerbating Wounds and the alignment of Tiger's Fury with Incarnation.

## Not fixed here

- Restoration (i1903ef's file), up to 11k/s: steps 9 and 10 of `264_restoration.dsl` (Flame Shock 470411, Lava Burst 51505) need every member
  above 90% health. Proposed: replace `count(party_members, hp_pct <= 90) == 0` in both rows with
  `count(party_members, hp_pct <= 90) < 3 and count(party_members, hp_pct <= 80) == 0`, the test the 378081 rows of that file use.
- Wildshape Mastery's heal 441688 has the Unseen Slash defect: it is a rolling aura (client `Attributes11` 16384) and its script in
  `spell_druid.cpp` also adds the remainder. It overheals; it is healing, so it was left alone.
- Feral's Energy income outside cooldowns. The reference regains about 15.7 a second; our archives hold no Energy per cast, so the cause of the
  missing Shreds is not known.
- Spell Reflection damage 5-8k/s (i1903eh), Bloodlust uptime 1-2% against 10% (i1903ed), Celestial Infusion 3.1 against 1.6 a minute (i1903ei).

## Other cached references

No other cached +24 has full boss pages and none has a second Outlaw. Arms on the boss in k/s (Hoardmonger / Sentinel / Nalorakk): +25 27596246
232/202/213, +23 27681167 239/204/221, +22 27700909 218/204/217; our reference 223-258. So its Arms player is ordinary. Restoration there: 28-33 /
33-39 / 28-46. Feral only at +17 (27351116): 166/119/205. Outlaw and Brewmaster rest on one player each.

## What the archives cannot show

- Sentinel of Winter and Nalorakk at +24: no pull exists. The older pulls are at +2, +5 or without a keystone, 19-52 s long at +2 and +5;
  `older-pulls-revisions.txt` lists each with the revision it ran (`+` = uncommitted changes).
- In the two runs read here: a pull past 202 s, a kill, and our damage below the health the wipes reached.
- Misses are counted as normal hits in `perhit.py` and `phase.py`, so their Melee rows are not usable.

## What one combined party run can check

`DB` is the run's archive with its run numbers (`file.sqlite.zst:8,9`); run in this directory with `uv run -q --with 'click>=8.5,<9' python`.

| check | command | before | expected |
|---|---|---|---|
| Procs during Bladestorm | `bladestorm.py DB` | Venomfang Burst, Void Eruption, Perfected Guillotine 0 a minute | all above 0 |
| Deep Wounds tick | `rolling.py DB` | 4.97k | about 7.4k |
| Unseen Slash tick in / out of Incarnation | `perhit.py feral DB` | 48.0k / 26.7k | 28k / 21k |
| Frantic Frenzy tick in / out | `perhit.py feral DB` | 26.5k / 15.9k | toward 35k / 24k |
| Empty Barrel, Keg Smash casts a minute | `boss.py one hoard 24 DB` | 10.7, 14.9 | about 3.5, 10 |
| Invoke Niuzao | `phase.py brew DB` | 0 s inside | above 0 |
| Damage alive per spec | `boss.py one hoard 24 DB` | table above | Arms and Outlaw above 0.95 |

## Offline checks on the final build

`worldserver` 60814a2f63c0: boot ready; the 53 `did not pass Validate` lines are those of i1903dr's boot 3; DBErrors.log has no line the merge's boot
lacked, apart from `WaypointMovementGenerator` path lines, which vary per boot (8, then 7); SQL check `verdict: ok`; 719099 assertions in 366 offline tests pass;
`rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` pass; `--verify-migrations` carries all 54 rows.
