# i1903av: wipe run-back across the Ethereal Pyre, Mythic+ shared battle res (item 1903, a step of item 1918)

Slice `i1903av`, branch `slice/i1903av`: i1903at's recovery lane rebased linear onto `bots` (with i1903ar's pull approach
planner), then the fixes below. Stage: `den-key2.stage` (i1903ai's +2 keystone party, Den of Nalorakk, Mythic Keystone 586
+2 so the run's shared charges exist), staged as one party (runs 1-2) and as three concurrent copies (`--suffix`, runs
3-5). Each copy: `bots kill <tank>` mid-trash-pull, then `bots kill` on all five (full wipe).

## 1. Ethereal Pyre stall (nav link 403, gameobject 616377)

Cause, read from i1903at's telemetry (`wipe-timeline.txt` window, raw archive of i1903at):
- The tank is a runner too. In `BotDungeonMgr::TryNavLinkCross` a member does not take a `use` link while the run's tank
  stands in its mouth, and the tank itself holds in the mouth with `GatherHold(use_link)` until the party is within the
  gather radius (`Group.lead.regroup result=holding hold=use_link why='Kukokarn' is 35 yd back`, 01:34:15). The runners
  reached the mouth (`approach result=in_mouth`), were refused, and their run-back walk then aimed at the lookahead
  route point on the far side of the hop (z 105), whose navmesh path is the long walk west (`steer.leg dst (4349.8,
  -4951.1,104.9)`, `leg (4393,-4928)`): out of the mouth, back west to (4428,-4921), approach again 6 s later.
- The 6 s waypoint skip: `RunBackNext` advanced the waypoint only within 5 yd of it; the member's own path passed a
  point 6 yd off and stood at the lookahead target 20 yd past its waypoint (`skip route_at 2..6 yd 20`), one point per
  6 s.

Fix:
- `TryNavLinkCross`: the tank-in-mouth refusal and the tank's `use_link` gather hold do not apply to a `run_back` caller.
- `BotRecoveryRules`: a route step longer than `ROUTE_HOP_YD` (20 yd) is a hop (the leader crossed a link). The walk's
  point stops at the hop's near side (`RunBackAhead`); a waypoint across a hop the member has not crossed
  (`PendingHopFrom`) walks to the near side and holds there while the link is asked with the far side as target; no skip
  across a hop; a member that cannot take it for 20 s is put across (`relocated why=hop`, never seen).
- `RunBackNext`: the waypoint is the furthest route point toward the goal, up to the next hop, the member stands within
  10 yd of; this also cuts the loops of the tank's walk (a detour to a Barrel of Apples and back): run 1 (before the cut)
  walked back 113-124 s, run 2 (after) 65-72 s.
- Tests `tests/game/BotRecoveryRules.cpp`: 11 cases, 60 assertions pass (`run-offline-tests.sh "[recovery]"`).

Result: every wipe of runs 1-5 (8 wipes, 40 runners) crossed link 403 (`Travel.navlink.cross reason=run_back
result=crossed`, 40 of 40, 11-14 s after the revive at the entrance), 0 `relocated`, every party resumed.

## 2. Mythic+ shared battle res (core)

TrinityCore before: `InstanceScript::SetBossState(IN_PROGRESS)` sets 1 charge + a 90 min / players interval and
`FAIL`/`DONE` reset them; `SpellInfo::CheckTarget` and `WorldSession::HandleResurrectResponse` limit a combat
resurrection only while `IsEncounterInProgress()`. Nothing for a keystone run.

Now (retail rule: 1 charge when the keystone timer starts, +1 every 10 min, spent by a combat resurrection in or out of a
boss encounter):
- `InstanceScript::StartKeystoneCombatResurrections` (called from `ChallengeModeRun::BeginTimer`): 1 charge, interval
  `KEYSTONE_COMBAT_RESURRECTION_INTERVAL` (600 s), the gain packet to the players. `IsKeystoneCombatResurrection()`:
  the pool applies while the map's `ChallengeModeRun` is `Running`; the pool ends with the run (`UpdateCombatResurrection`).
  An encounter's start sends the pool's charges and leaves them; its end does not reset them.
- `IsCombatResurrectionLimited()` = encounter in progress or keystone pool: `SpellInfo::CheckTarget` (attribute
  `SPELL_ATTR8_ENFORCE_IN_COMBAT_RESSURECTION_LIMIT`) refuses with no charge.
- `ResurrectionData::CombatResurrection` (set from the spell's attribute in the three resurrect effects): the response
  handler spends a keystone charge for a combat resurrection only (a normal out-of-combat resurrection spends none).
- Log lines `server.mythicplus`: pool start, charge gained, charge spent.

Bots:
- `DecideDeath`: in a keystone run a tank or healer dying in a trash fight waits for the battle res while a charge and a
  ready battle res are there (`wait_battle_res`); damage dealers wait for the resurrection after the fight. The tank is
  the corpse's party role (`IsPartyTank`): `run.Tank` is re-resolved every tick and names a living member once the tank died.
- Battle res planner (`PlanBattleResOrders`): the window is open in a keystone run while a living member is in combat;
  outside an encounter only a tank or healer is a need (`Dead::Needed`).
- `TryResurrectPartyMember`: out of combat in a keystone run the battle res is not the fallback (it would spend a charge);
  a form the spell refuses is left first (`what=unshift`: Rebirth in Cat Form, `SPELL_FAILED_NOT_SHAPESHIFT` in run 1);
  an ordered battle res stops the raiser's walk (`what=stop_to_cast`: `SPELL_FAILED_MOVING` in run 3 copy b).
- `CastingKickException`: a kick never cancels the bot's own resurrection cast (run 4 copy e: a kick order cancelled
  Rebirth 0.6 s into the cast, `interrupt what=casting_cancel`).

`keystone-battle-res.check` (final build, runs 5): PASS 2/2 (3 pools started, a charge spent out of an encounter).

## 3. The 44 s resume-to-next-pull after the tank death (i1903at)

Not a recovery hold. Read from i1903at's telemetry, 01:28:45 (resume) to 01:29:29 (pull 10): the tank walks the
Hoardmonger gate (`Group.gate.use`, boss 241812): Salmon Pool (4219,-5088), then two Barrel of Apples (4124,-5115),
(4116,-5127), with two walk holds, then back east to the pull at (4189,-5162) - about 250 yd of the guide's gate step.
The same gate walk is run 3 copy a's 62 s gap (`gate.pick`/`gate.use` 02:17:16-40). The recovery lane releases at the
resume; the guide's gate objectives come next.

## 4. Check against the reference

Reference (`docs/evidence/i1903at/ref-recovery.txt`, raider.io deaths of the stored Den of Nalorakk runs): single/double
death to the next enemy engaged, n=25: median 20 s, q1 10 s, q3 39 s, max 99 s. No stored run has a wipe.

First death to the next engagement (`recovery_timeline.py <db> <since> <suffix> [until]`, next `Group.pull.engaged` at or
after the resume):

| run | build | copy | tank death | how raised | wipe |
|---|---|---|---|---|---|
| 1 | f2972169da7 | - | 31 s | Ancestral Spirit after the fight (Rebirth refused in Cat Form) | 140 s (before the loop cut) |
| 2 | bc75495ccca | - | 36 s | Rebirth 1 s after the death | 104 s |
| 3 | bc75495ccca+log | a | 90 s | Rebirth 0.5 s; then the Hoardmonger gate walk | 105 s |
| 3 | | b | 53 s | Revive after the fight (Rebirth refused while moving) | 100 s |
| 3 | | c | 26 s | Rebirth 1 s | 78 s |
| 4 | 9244ab4f6d1 | d | 21 s | Rebirth 1 s (stop_to_cast) | - |
| 4 | | e | 55 s | Ancestral Spirit after the fight (Rebirth cancelled by a kick) | - |
| 4 | | f | 18 s | Rebirth 1 s | - |
| 5 | b8ebb16c6ae | g | 29 s | Revive at once (pull already over) | 77 s |
| 5 | | h | 22 s | Revive at once (pull already over) | 58 s |
| 5 | | i | 14 s | Rebirth 1 s | 52 s |

Final build (run 5): tank death 14 / 22 / 29 s (median 22 s; reference median 20 s, q3 39 s); wipe 52 / 58 / 77 s
(median 58 s, under the reference's single-death max of 99 s; no reference wipe exists). The wipe's time is the release
and revive at the entrance (7-8 s), the walk to the pyre and its gossip teleport (11-14 s), the run-back to the regroup
point 30 yd before the wiped pull (25-45 s), the rebuff and top-up, then the pull.

## Still open

- A pull approach plan (`Group.pull.approach`, i1903ar) open at the wipe runs out through the recovery (`result=ended
  why=timeout seconds=54` at the resume, run 5 copies h and i); harmless here, not reset by the recovery.
- The charge gain at 10 min was not reached in a run (each key ran 6-8 min); the gain path is `AddCombatResurrectionCharge`
  with the keystone interval and logs `gains a combat resurrection charge`.

Files: `run1-timeline.txt`, `run2-timeline.txt`, `run3-copy-{a,b,c}-timeline.txt`, `run4-copy-{d,e,f}-timeline.txt`,
`run5-copy-{g,h,i}-timeline.txt`, `recovery_timeline.py`, `den-key2.stage`, `keystone-battle-res.check`, `RAW-WINDOWS.md`.
