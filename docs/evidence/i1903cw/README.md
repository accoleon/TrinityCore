# i1903cw: Twisted Horror's Tendril's Devastating Power at the +24 first stand, damage potion retries (item 1903)

Reference: mplus-ref 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1). Base: bots 2c7dd28f540 (holds i1903ct). Staging:
`den-key24.stage` / `den-key2.stage` here (i1903ct's as is), fresh suffixes, no GM command. One build (9036da68994), two waves
in run_id 3: wave w (wa-wi +24, wj +2) and wave x (xa-xi +24, xj +2), about 26 min each. The `spells.ppm` log with timestamps
started at 07:16:14 UTC (`reload config`), after wave w's parties wa, wb, wc, we and wf reached their first stand, so wave w's
stand rows hold only wg, wh, wi cleanly; wave x is the stand measurement.

Readers: `tendril.py PPM_LOG DB RUN [--skip]` (stacks rebuilt from the log: proc +1, new first strike +3, 15 s each, cap 20),
`tendril_ref.py EVENTS_JSON` (the reference's 1310414 events), `crit.py DB RUN --party` (crit and stacks from auto attack rows).

## Retail rules (DB2, SimulationCraft, the reference log)

- 1310404 (equip): SpellAuraOptions ProcChance 101, SpellProcsPerMinuteID 137, ProcTypeMask 332116 (deal: melee and ranged
  swings and abilities, harmful abilities, harmful spells, harmful periodic). SpellProcsPerMinute 137: BaseProcRate 20, Flags 1;
  its one SpellProcsPerMinuteMod (394) is type 4 (spec) with Param 0 and Coeff 0: **no haste or other modifier**.
- 1310414 Devastating Power: CumulativeAura **20**, SpellDuration 8 = **15 s**; tooltip "Multiple applications may overlap":
  each application is its own stack with its own 15 s (the reference log drops stacks one or three at a time, 15 s after they
  came, `removebuffstack 14 -> 13` at 36.4 s). A proc does not refresh older stacks.
- 1310446 first strike: ProcChance 100, ProcCategoryRecovery **5000**, same ProcTypeMask. SimulationCraft
  (`unique_gear_midnight.cpp`, `twisted_horrors_tendrils_new_target_cb_t`) remembers a target only when the first strike
  **executes** on it (`_targets.push_back` in `execute`), and a target already in the list is refused; targets struck while the
  proc is on cooldown stay new. AoE is not special: every damage event is a proc event, so **a multi-target hit procs per
  target** (the RPPM roll per event, the first strike on the first eligible event after its cooldown).
- **What counts as new, and whether a refused strike spends the cooldown** (reference, `tendril_ref.py`, `ref-tendril.txt`):
  the three-stack gains of the melee specs come at whole multiples of 5 s after the one before while fighting (Arms 27 of
  43 gaps of 7-61 s within 0.5 s of a multiple of 5, Feral 21/39, Brewmaster 15/29, against 20% by chance; the Brewmaster's
  residues cluster at +0.0-0.3 s). A first strike that finds an old target therefore still spends the 5 s cooldown: the
  proc fires on the first eligible strike after the cooldown, and grants three stacks only when that target is new.
- Reference per spec over the fight (1647 s): Tendril procs 14.3-18.9 a minute, first strikes 2.15-2.59 a minute, stacks
  gained 21.9-26.7 a minute (21.5-27.1 over the minutes holding a gain). The "30-34 a minute" of the task was not reproduced
  by this count.

## Cause and fix (`spell_item.cpp`)

- Before: the first strike remembered every target the wearer struck while its cooldown ran (the 1310404 check fed
  `Remember`), and its cooldown started only on a new target. In a gathered pack every creature is struck within seconds,
  so after the gather's first strikes no target was new: the tank entered the stand with 8-13 stacks from the gather and
  fell to the 20-a-minute proc floor (about 5 stacks, 15 s each) by +15 s.
- Now (`spell_item_twisted_horrors_tendril_first_strike`): the first eligible strike after the cooldown always procs (the
  proc entry's 5 s cooldown starts), and the target is remembered then; three stacks only when it was not remembered.
- Proc rate in the stand (task 2): the `spells.ppm` trace of each Tendril proc carries its rolls since the proc before, the
  sum of their chances (expected procs) and the longest gap between rolls. In wave x's stands the procs come 2-3 s apart
  (median), 10 in the first 30 s for the Brewmaster, Arms and Outlaw, with 0.7-1.0 expected per proc: the rolls are fair and
  the rate is the 20 a minute of the data. No in-stand slowdown of the procs remains; i1903ct's "5-9 s apart" stand was the
  missing first strikes. The Restoration Shaman's procs come with 2 rolls each, gaps up to 14 s: its damage events are sparse,
  and the RPPM roll counts at most 10 s since the last roll (`Aura::CalcPPMProcChance`), as on retail.

## Tables (wave x, 9 +24 parties; `wavex/`)

Devastating Power (`wavex/tendril.txt`, reference `ref-tendril.txt`; ours median (min-max) over parties)

| spec | stacks gained/min ours | ref (held min) | procs/min ours | ref | new first strikes/min ours | ref | stand +0/+15/+30 ours | ref |
|---|---|---|---|---|---|---|---|---|
| Brewmaster | 23.4 (21.1-25.3) | 27.1 | 18.0 | 18.9 | 2.0 | 2.59 | 12 / 10 / 10 | 11 / 14 / 10 |
| Restoration | 17.3 (12.2-18.0) | 21.5 | 12.9 | 14.3 | 1.5 | 2.48 | 4 / 5 / 4 | 0 / 13 / 10 |
| Feral | 21.5 (17.2-25.6) | 24.6 | 15.1 | 17.9 | 2.0 | 2.33 | 5 / 10 / 7 | 0 / 13 / 5 |
| Arms | 21.1 (16.9-23.2) | 22.9 | 15.1 | 15.9 | 2.0 | 2.44 | 5 / 10 / 6 | 5 / 5 / 11 |
| Outlaw | 23.0 (18.1-24.7) | 23.5 | 16.3 | 17.4 | 2.3 | 2.15 | 7 / 10 / 5 | 11 / 10 / 17 |

Ours per minute counts the minutes holding a Tendril roll (a partial minute counts whole); the reference's procs and first
strikes are per fight minute. i1903ct wave 3 (old rule): Brewmaster 8-9 -> 4 stacks at +0 -> +15 s.

Crit at the stand (stand +0..+30 s, auto attack rows; `wavex/crit-stand.txt`, `wavew/crit-stand.txt`, `i1903ct-wave3-crit-stand.txt`)

| spec | i1903ct wave 3 crit % / stacks | wave w | wave x | reference |
|---|---|---|---|---|
| Brewmaster | 38.4 / 7.5 | 41.6 / 11 | 42.3 / 11 | ~48 (sheet), melee crit 42.9% in the window |
| Feral | 46.5 / 8 | 45.1 / 10 | 42.3 / 8 | melee crit 52.8% |
| Arms | 36.0 / 4.5 | 39.4 / 7 | 39.2 / 8 | melee crit 30.0% |
| Outlaw | 41.5 / 10 | 40.9 / 11 | 42.3 / 9.5 | melee crit 56.0% |

The Brewmaster's crit gained 3-4 points with 3.5 more stacks (35 rating each). At equal stacks (~14 ref, ~11 ours) the
remaining ~3 points of the 48% are not the Tendril.

Survival and route (`wavex/route.txt`, `wavew/route.txt`): tank alive at stand +15/+30/+60 s wave x 6/6, 6/6, 0/6 (3 of 9
parties lost before the first stand), wave w 9/9, 8/9, 1/9; members alive mean wave x 4.33 / 3.67 / 0.00, wave w 4.22 / 3.44 /
0.33. Route pull 10 reached 9/9 in both waves (top route pull median 11); the +2 copies wj, xj: route pull 26, no wipe.

Party damage, first gather (`mplus-compare audit --ref 26582959 --window gather:1`): stand -3..+29 s wave x party ratio 0.68
(Brewmaster 0.88, Restoration 0.89, Feral 0.54, Outlaw 0.67, Arms 0.81; `wavex/audit-gather1.txt`); first 15 s of the stand
(`--before 0 --after 15`) wave x 0.52, wave w 0.55 (`wave*/audit-stand15.txt`). Tank survival `wavex/survival-gather1.txt`.

## Damage potion retries (`BotConsumables.cpp`)

- Cause: `BotConsumables::Use` called `Player::CastItemUseSpell`, which drops the cast result, then wrote `consumable used`.
  Bladestorm 446035 (and Roll 107427) carry SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES: `Spell::CheckCast` refuses the potion
  (SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW), the rule fired again next tick, 13 rows in 4 s.
- Now: the use waits while such an aura is up (no cast; a rate-limited `consumable none why=casting_disabled aura=<id>`), the
  cast is the item cast with its result kept, `consumable used` only when it started, else a rate-limited
  `consumable failed result=<SpellCastResult> casting=<spell ids>` and UseResult::Failed. The reference Arms drinks before
  Bladestorm (34.3 s, Bladestorm 36.5 s), never in it.
- Run 3 (`potion.txt`): damage potion `used` at most 3 per bot over 100 bots, 0 within 2 s of the bot's previous one;
  `casting_disabled` 4 (Roll 3, Bladestorm 1); `failed` 0.

## Still open

- First strikes: ours 1.5-2.3 new a minute against the reference's 2.15-2.59; the Restoration Shaman's whole Tendril rate is
  lowest (17.3 against 21.5) with its sparse damage events.
- Tank crit ~42% against ~48% at the stand with about three fewer stacks; the rest is outside the Tendril.
- Party damage in the first 15 s of the stand 0.52-0.55 of the reference; tank alive at +60 s 0-1 of 6-9 (siblings' areas).
- `UseTrinket` writes `Items.trinket.failed` on every refused tick (run 3: 3 rows, result 215, against 515 `used`; not changed).
