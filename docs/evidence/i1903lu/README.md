# Feast of Misery and Razor Dive in the Den of Nalorakk

Seven logged +24 parties beside ours, fights before The Hoardmonger, members other than the tank. ks: the group of the reference run before
the class corrections; ky and jx: the earlier group. Medians. `out/` holds the readers' output, one line per death in `out/fd.txt`.

The Spirit of Hunger 245855 casts Feast of Misery 1238687 and summons the Starvation Effigy 245567 on two timers of its own of about 25 s.
The effigy does not bring the Feast; it casts Insatiable Hunger 1238801 (15 percent less maximum health a stack, up to five).

## Feast of Misery

| | logs | ks +24 | ky +24 | jx +24 |
|---|---|---|---|---|
| members who died in it, of all it hit | 0 of 84 | 37 of 176 | 43 of 950 | 16 of 371 |
| Feasts a run | 2 to 4 | 4 to 12 | 3 to 33 | 9 to 21 |
| ticks of a whole Feast | 5 | 5 | 5 | 5 |
| lost and absorbed a tick | 223k | 211k | 207k | |
| healed a second, percent of maximum health | 10.0 | 5.4 (the dead 3.7) | 8.7 | |
| maximum health at its start, of the member's own best | 1.00 | the dead 0.85 | | |
| with a defensive | 0.54 | 0.58 (the dead 0.31) | 0.75 | 0.77 |
| two Spirits' Feasts within 5 s | 0 of 23 | 0 | 20 percent | 6 percent |
| the party's damage while an effigy stands | 5.3M a second | 0.45M | 1.21M | |
| an effigy's life | 8.8 s | 15.4 s | 11.9 s | 13.0 s |
| Insatiable Hungers finished an effigy | 0.55 | 2.40 | 2.34 | 2.20 |

The hit is 309k before mitigation in the logs, 4.0 points of the spell's data. Our archives keep the amount after the member's versatility and
standing reductions: 95 of 100 hits below 280k, the largest 315k. Five ticks in both: the server's damage equals the logs'. Of the 39 deaths of ks +24, the
logs' healing alone would save 30, a 40 percent defensive 29, unreduced maximum health 16, no other damage 11.
In 25 Feast deaths of ky +24, 19 fell in fights with two living Spirits; in jx 7 of 9; in ks +24 none.

Ready and not pressed (`out/ready.txt`): in ks Divine Shield at 13 of 13 dead paladins, Feint, Cloak of Shadows and Crimson Vial at 15 of 15
dead rogues. The build of ks had no row for them; the base of this branch has. Astral Shift was spent earlier at 7 of 9. A defensive that
the controller orders is logged as `rotation/defensive_order`, not as `cast_verified`: a reader that counts only the latter finds it ready.

## Razor Dive

| | logs | ks +24 | ky +24 |
|---|---|---|---|
| members who died in it, of all it hit | 0 of 79 | 24 of 73 | 18 of 172 |
| target | one member, never the tank | the same | the same |
| ticks of a whole bleed 1238439 | 11 | 11 | 11 |
| a tick, 95 of 100 below | 271k before mitigation | 259k | 254k |
| lost and absorbed a tick | 225k | 190k | 217k |
| healed a second, percent of maximum health | 16.7 | 9.7 | 13.0 |
| two bleeds on one member | never | never | 3 of 172 |
| Strikers fought at once | mostly 3 | 1 to 3 | 1 to 3 |

It is a charge at one member with no cast time and no warning. There is no line and no area to leave; only the bleed can be answered, and it
takes about 2.4 health bars. Its 271k are 3.5 points of the data, ours the same less the member's reductions. The logged paladin put Blessing of Protection on a bleeding member after two ticks and the bleed did no more
damage (`out/bop.txt`). Our paladin had no such row.

## Corrected

1. **Starvation Effigies go with their Spirit** when it dies or its fight ends. All 8 logged effigies that were not killed stop at their
   Spirit's death. Ours stood for their 180 s: 29 of 137 Insatiable Hungers of ks +24 and 76 of 376 of ky +24 came after it, or after a wipe.
   Shown by `scripts.nalorakk`: `Spirit of Hunger ... died|evaded: N Starvation Effigies go with it`.
2. **Two creatures whose cast strikes the whole party do not meet** in the pull projection, unless the first is dead before the second comes
   or their hits together leave a member 1.5 health bars. Shown by `spikes-` after a candidate of `pull/capacity`, and `party_spikes` as the
   reason of a refused leftover pull.
3. **Blessing of Protection 1022** on a member other than the tank whose bleeds would kill it through its healing, at 65 percent health or less.
4. `controller/defensive_hit` has `none_why`: why each defensive of the member did not answer a predicted hit.

## Seen in one party at +24 (`spirit-key24.stage`, 6 minutes, one wipe)

- Two Spirits evaded: `2 Starvation Effigies go with it`, `4 Starvation Effigies go with it`.
- Blessing of Protection on the Elemental Shaman after five ticks of its bleed, at 62 percent: no sixth tick.
- Rule 2 did not come up. The wipe had two Spirits all the same: the party fought the one of its gather (spawn 11000625) where the patrol of
  11000565 passes. The choice of the gather listed no patrol to join; at the stand `patrol_stand` answered `no_spot` again and again, and the
  second Spirit joined 56 s after it, 16 yards from the tank. **This is open.**
- Every unanswered Feast in it had `none_why` `not_ready`: the defensives had been spent.

## Other killers

Melee swings: 46 of 198 deaths of ks, 81 of 217 of ky. Cryo Surge 1239871: 25 of 217 of ky.
