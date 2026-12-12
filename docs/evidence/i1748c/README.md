# i1748c: the per-bot movement owner (ClaimMove / ReleaseMove / MayMove), refusal on

Before: bots e538bd13da (slice event log run_id 2). After: slice/i1748c 8e33f0cc19 (run_id 5).
Same slice, same build flags (dev-loop Release), same bots.conf on both measured sides.
Two intermediate after builds were measured and superseded (run_id 3 = 1a34374e93, run_id 4 = bc3e38de74);
their tables are in `superseded-run3/` and `superseded-run4/` and their refusals are below.

## The change

- `BotAI.h`: `enum class MoveOwner` (None, Liquid, Breath, Soak, Intercept, Arena, WalkOut, Hazard, TankSwap, Kick,
  Stand, Assist, FaceHold, Run, Follow); `MoveOwnerRank` (Liquid 13 > Breath > Soak > Intercept > Arena > WalkOut >
  Hazard > TankSwap > Kick > Stand > Assist = FaceHold > Run > Follow 1); `MoveOwnerRefuses(owner, asker)`;
  `BotAI::ClaimMove(owner, caller, untilMs)`, `ReleaseMove(owner, why)`, `MayMove(asker, caller)`, `MayMoveBot(player, ...)`.
- Claims: `UpdateAI` (liquid, breath) and `UpdateInstanceParty` (soak, intercept, arena, walk-out, hazard; the tank
  swap only while it walks back into taunt range, `_tankSwapWalked`) claim every tick the mechanic returns true, for
  that tick + `MOVE_CLAIM_HOLD_MS` (1500), and release the tick it returns false. A higher claim takes over a lower one.
- Askers: `ChaseForEngage` (so `EngageTarget`) takes `(asker, caller)`: the rotation's `start_attack` (Assist),
  its no-victim engage (Assist), the kick step-in / kick engage / way back (Kick), the quest engages (Assist);
  a refused engage keeps `Attack` and skips the chase. `RestoreFaceHoldChase` (FaceHold), `EncounterMoveTo` (owner by
  its `why`: walk_out, arena, taunt_return, else Stand), `StartFollow` and the follow walks (Follow), spacing and the
  combat posture's MovePoint/MoveChase/BotSteer sites (Stand / Assist), the dungeon manager's guide/route/gate walks,
  crossings, conjure, entry quest, shelter, retreat, tank hold/sight-pull moves and `OpenOn` (Run).
- `MoveOwnerRefuses`: rank, except (a) Soak, Intercept, Arena, Hazard and TankSwap do not refuse Kick, Assist or
  FaceHold, and (b) Run is refused only by Liquid and Breath. Both exceptions encode today's precedence: those
  callers replace those mechanics' moves on the before side (see "Refusals" below); the walk-out is the one decided
  behaviour change.
- Events: `Movement.owner.claim {owner, caller, until_ms, in_combat}`, `Movement.owner.release {owner, caller, why
  (ended|taken_over|expired), held_ms, refused}`, `Movement.owner.refused {owner, asker, caller, count, flush,
  owner_caller, held_ms, active_type}`: one row per (owner, caller) per 2 s, `count` = the refusals the row stands
  for (a `flush` row carries the rest when the claim ends), so `sum(count)` is exact.

## Method

- `nekzali.stage` (i1748a), rosters `--suffix a..f`, reached through the raid finder (`goal raiding`); bots.conf
  Bot.Raid.Enabled=1, Bot.Stage.SkipFinderItemLevel=1, Bot.Debug.CombatMetrics=1, Bot.Debug.SpellHits=1,
  Bot.AutoLogin.Min/Max 0/5.
- `Bot.Raid.PartiesPerWing` raised (slice conf, `reload config`) so raids run in parallel: before pull 1 and 2 ran
  alone (PartiesPerWing 1, roster a + Baehelkb; Raereila failed to log in, account shared with Baehelka), before
  pulls 3-7 four raids at once (4); every after pull five raids at once (5). The finder forms each raid of 2 tanks,
  5 healers, 18 damage from the queued rosters, so a raid's damage-spec mix can differ from the stage's roster.
- Before = run 2 (bots e538bd13da): Nek'zali enc 1, 3, 4, 5, 6; The Twin Fangs enc 2, 7.
  After = run 5 (8e33f0cc19): Nek'zali enc 21-25; The Twin Fangs enc 27, 28 (enc 29 also killed; not tabled).
- Tables: `nekzali-side-by-side.md`, `twinfangs-side-by-side.md` (i1748b `sidebyside.py` over `telemetry encounter
  ID --ref --json`), `nekzali-event-counts.md` (Nek'zali, from `event-counts.md`, i1748b `evcount.py --encounter`),
  `movement-owner.txt` (`owners.py SQLITE 2 5`: claims, refusals per (owner, asker, caller), walk-out moves that found a chase).

## Results

### Nek'zali (5 per side)

All 10 kills. Before 195.6-235.6 s; after 216.4, 196.1, 223.2, 197.7, 214.7 s (all inside). Deaths 0 / 0.
Outside the before spread:
- damage taken 79.5 / 74.0 / 82.5 / 88.2 M vs 57.3-72.4 (enc21, 24, 25, 23), healing done follows it.
- Possession Barrage: two landings (~190 hits) in every pull of 214 s or more on both sides (before enc6 235.6 s 191
  hits; after enc21, 23, 25 194/195/187 hits), one landing (~95 hits) otherwise. Per landing the after side is higher:
  5.6-6.1 M vs 4.7-5.0 M (enc22 5.64 M/92 hits, enc24 6.09 M/99 hits; before 4.73-4.96 M/94-98 hits). Not traced to a
  position; candidate: the walk-out target now walks without a chase pulling it back toward the boss mid-walk, so
  the boss (taunted by the other tank) stands elsewhere when the barrage lands. A hypothesis only.
- Latent Cultist (spell 1288554, cast by Nek'zali): hits per pull before 1, 34, 23, 37, 1; after 1, 34, 96, 82, 75
  (the reference: 128). The hits fall at 120-150 s (the intermission) on both sides; no movement claim or refusal is
  live then (the walk-out claims are at ~34 s and ~206 s). Not traced to the change.
- Anguished Echoes 3.18 / 3.21 / 5.59 M (enc22, 23, 25) vs 0.64-2.45; Essence Rend 1.04 / 1.17 / 1.53 vs 0.42-0.91.
- Event counts (`nekzali-event-counts.md`): same kinds both sides. `Combat.timeline.followup` 113-131 after vs 26-87
  before, `Combat.encounter.move_interrupt` 43 in enc25 (before 2-28), `stand_walk` 61 / 297 (before 78-175); the
  rest inside or within a few counts of the before range. `Combat.timeline.kick_*`: 0 on both sides (no kick in this
  encounter).

### The Twin Fangs (2 per side; deaths and durations not counted, per the scope change)

All 4 kills (before 482.0 / 276.3 s, after 336.1 / 250.7 s; deaths 8, 3 / 5, 4). Used for event counts and the
refusal check: 0 `Movement.owner.refused` rows in enc 27, 28, 29. Kick load (`event-counts.md`):
kick_assign 24 / 31 before (enc2, 7), 24 / 27 / 32 after (enc27, 28, 29); kicks 22 / 23 vs 18 / 23 / 28; kick_engage
1 / 0 vs 2 / 0 / 2; kick_step_in 0 / 3 vs 0 / 0 / 0.

## Movement.owner.refused (acceptance)

Final build, run 5, whole run (trash, Nek'zali, The Twin Fangs; 125 bots in 5 raids):

| owner | asker | caller | refusals (sum of count) | rows |
|---|---|---|---|---|
| walk_out | assist | start_attack | 321 | 51 |

No other (owner, asker, caller). Per Nek'zali pull: 66, 33, 83, 41, 71 (`movement-owner.txt`). 0 refusals of
`kick_step_in`, `kick_engage` or `RestoreFaceHoldChase` by the walk-out: none of them was reached during a walk-out
in these pulls (Nek'zali has no kick).

Superseded builds (why the two exceptions exist), whole run:
- run 3 (1a34374e93, plain rank): hazard/assist/start_attack 1606, soak/assist/start_attack 328,
  tank_swap/assist/start_attack 10, hazard/assist/no_victim_engage 13, hazard/face_hold/RestoreFaceHoldChase 2,
  hazard/kick/kick_engage 2, kick_step_in 1, kick_way_back 1, walk_out/assist/start_attack 310. The engage chase,
  the kick and the face-hold restore replace hazard, soak and tank-swap moves on the before side too (nothing in
  `EngageTarget` checks them); refusing them was a behaviour change outside the decided one (run 3 also had 1 and 2
  deaths in two of its Nek'zali pulls, Soulcoil Rite and Hungering Pyre). Fixed by exception (a).
- run 4 (bc3e38de74): hazard/run/tank_hold_idle 2 (`TankHoldsSpotLocked`'s stop, issued outside the dungeon
  manager's `movementOverridden`), walk_out/assist/start_attack 324. Fixed by exception (b).

## Trace: which caller replaced the walk-out

`Combat.encounter.move` why=walk_out with `prev_ours=false` and `prev_active_type=5` (CHASE_MOTION_TYPE is 5 in this
tree's `MovementDefines.h`; 6 is HOME_MOTION_TYPE, so the design's "6" matches nothing). Split by whether it is the
walk's first order (it starts from the chase the tank held) or a later one (a chase installed over the walk-out's own
order mid-walk):

| side | pulls | first order | mid-walk replacement |
|---|---|---|---|
| before (run 2) | enc 1, 3, 4, 5, 6 | 1, 1, 1, 1, 3 | 7, 4, 4, 2, 8 (25) |
| after (run 5) | enc 21-25 | 2, 0, 3, 2, 3 | 0, 0, 0, 0, 0 |

Before, each mid-walk row comes every ~1.1 s on the walking tank with `prev_order_ms` ~200 and `moving_before=1`:
the walk-out's MovePoint is replaced ~200 ms after it is issued, and `EncounterMoveTo` re-issues it. No
`kick_step_in`, `kick_engage` or `face_hold_end` event of that bot falls in the 600 ms before any of the 25 rows
(`owners.py`), and `start_attack` writes no event with `Bot.Rotation.Debug` off. After, the walk-out refuses
`start_attack` (asker assist) 294 times in the five pulls and nothing else, and the mid-walk replacements are 0:
the caller is the tank rotation's `start_attack` (`BotRotationMgrTick.cpp`, `ActionKind::StartAttack` ->
`BotAI::EngageTarget`). Both sides' walk-out targets reach their spot (`walk_out_landed` spot_yd 1.2-1.5).

## Checks

- 0 ASSERT / assertion / crash lines in every Server.log of the slice; container RestartCount 0; the five boots
  are the five dev-loop/stack restarts.
- bot-state guard (`tools/tests/bot-state-teardown.py --ref slice/i1748c`): 14 findings, the same 14 as
  `--ref e538bd13da32` (pre-existing; `_moveRefusals` is a string-keyed per-bot member, not guid-keyed).
- tsan: `tools/tsan/tsan needs --base e538bd13da32 --tip 8e33f0cc19` -> "changes no shared state; the gate is left
  to the nightly run" (the claim and refusal state is a per-bot BotAI member touched on the bot's map thread). The
  gate itself was not run.

Raw event log: RAW-WINDOWS.md.
