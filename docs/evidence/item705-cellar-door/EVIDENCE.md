# item 705 - Worgen Starter cellar steps (cursor 80, turn-in 14159) under Bot.Steer.WalkValidator = 2

Slice `slice-i705`, branch `slice/slice-i705`, fix `78b9985aeb` on top of the stairwell fix `1d4bd02166`.
Code: `src/common/Collision/Models/GameObjectModel.{h,cpp}` (`IsDoorPlayerOpens`, `PlayerOpenedDoorsScope`, the
check in `IntersectRay`), `src/server/game/Entities/GameObject/GameObject.cpp` (`GameObjectModelOwnerImpl::IsDoorPlayerOpens`),
`src/server/game/Bots/BotWalkValidator.cpp` (`Validate` holds the scope), `BotCommands.cpp` (walkprobe prints
`go_floor_doors_open`/`height_doors_open`).

## Root cause

1. **Geometry source: a GameObject, not the vmap.** `.bots walkprobe` on the refused line (phase-170 bot):
   `(-1789.22,1435.22)`: vmap 20.19, go_floor 21.60; `(-1789.38,1434.23)`: vmap 19.12, go_floor 22.02; `height`
   takes the go_floor. The vmap is the stair treads (20.68 -> 16.94, the line); the GO slab rises 21.19 -> 22.32.
   The only GO there with collision on is `Cellar Door` guid 235538, entry 195621, display 9028, type 0 (DOOR),
   state 1 = `GO_STATE_READY`. TC enables a door's model collision only in READY (`GameObject::AddToWorld`
   `toggledState`, `GameObject::SetGoState`); guid 235509 (entry 195430, same display/spot) is state 0 = ACTIVE,
   collision off, flags 16 NOT_SELECTABLE, PhaseGroup 379 = phases 169-172 (the always-open decorative door).
2. **Phase.** 235538 is PhaseId 170. Phase 170 is spell 59073 (SPELL_AURA_PHASE misc 170), `spell_area`
   areas 4714/4755/4757 from 14099 complete|rewarded (66) until 14159 rewarded (43 = not rewarded): exactly the
   window of cursor 80. After 14159 the bot gets 72870 (phase 171) and the door is gone for it: Wfmage after its
   turn-in reads `go_floor=-inf` at the same point. A client in phase 170 sees a closed, clickable door
   (template 195621: `open` lock 0, `conditionID1` 0, addon flags 0, `autoClose` 8000 ms): a player clicks it
   open and walks down; the server applies no GO collision to player movement, so a bot's spline walks through.
   The data matches the client's view; no SQL change.
3. **Which rule refuses.** Where the line descends the probe starts at walker+0.5 (`DESCEND_PROBE_YD`). The slab
   rises 0.21 yd per 0.5 yd step, inside that 0.5, so each probe stands the walker on the slab
   (21.19 -> 21.39 -> 21.60 -> 21.81 -> 22.02) while the line goes down the steps (20.66 -> 19.06);
   `below_ground` refuses at gap 2.95 (> `Z_TOL_BELOW_YD` 2.5). The run-9 slide re-judges at +/-0.5/1.0 yd and
   finds the slab there too (22.07/21.97/22.12/21.92), so it does not accept the sample.

## Fix

A closed door any player opens by use - DOOR type, state READY, `door.open` (lock) 0, `door.conditionID1` 0, no
`GO_FLAG_LOCKED|GO_FLAG_INTERACT_COND|GO_FLAG_NOT_SELECTABLE` - is passed through by `GameObjectModel::IntersectRay`
while a thread-local `PlayerOpenedDoorsScope` is alive; `BotWalkValidator::Validate` holds one, so LOS, hit
positions and heights inside the walk read such a door as open. Everything else keeps reading it (the scope is
off by default). A locked, conditioned or unselectable closed door stays a wall. No coordinate/entry/guid rule.

## Results

- Replay, phase-170 bots (Wfwarb, Wfmagb at steps 64-67), fixed build:
  `walkprobe (-1789.38,1434.23,22.50): ... go_floor=22.02 height=22.02 ... go_floor_doors_open=-inf height_doors_open=19.12`;
  `walkcheck (-1789.1,1436.2,21.2) -> (-1789.7,1432.3,16.9) walk: verdict=ok ... steps=8 max_below=0.07 slides=0`;
  trace walker 20.68 -> 20.65 -> 20.20 -> 19.66 -> 19.13 -> 18.58 -> 18.04 -> 17.49 -> 16.94 vs line
  20.66 ... 16.94 (`key-lines.txt`). Same replay on 6b93a2ca19 (Wfmage, run 7): `verdict=below_ground ... detail=2.95`.
- Fresh Worgen bots (created this run, `.bots create Wfwarb 22 1` / `Wfmagb 22 8`), questing on their own on the
  fixed build: `turned_in` step 80 quest 14159 at (-1806.73,1428.22,12.46) (Wfwarb) and (-1806.92,1428.28,12.46)
  (Wfmagb). Their step-80 leg from (-1788.58,1437.5,20.4): `walk=ok walk_rejected=0 walk_steps=72
  walk_max_below=1.11 walk_max_above=0.71` (Wfwarb), `75 / 0.92 / 0.65` (Wfmagb): the 10-point path stays within
  1.11 yd of the walked ground, no z jump. Wfmage/Wfwarr (older bots, already past the leg in phase 170 at the
  restart) also turned 14159 in on the fixed boot.
- walk_reject at x [-1815,-1785], y [1425,1440]: fixed boot (run 8) **0**; counterfactual 6b93a2ca19 this run
  (run 7, Wfmage) **222** (all below_ground); prior hand-back fixed boot (run 5) Wfwarr 656, Wfmage 489.
- Furthest step after 80 (still advancing at hand-back, no route stop): turned_in Wfwarb 104, Wfmagb 96; guide cursor 107 / 103 at teardown. No next head seen.
- Regressions (`acceptance.check`, 15/15 PASS; item 914 acceptance 3/3 PASS): the four stairwell segments and the
  ramp leg stay `verdict=ok`; Galthis `below_ground`; Sarsam cave `no_ground`; Westfall tower, tower floor 35.96 ->
  the ADT point (-11131.5,552,31.6): `(-11131.5,547,36.0)` and `(-11134,549,36.0)` both `below_ground ... slides=0`,
  so the run-9 slide accepts no leg 914 refused and was not narrowed.
- Cost (WALKSTATS, fixed boot, 1003 s, 178 legs): p50 88.9 us, p99 846.1 us, core 0.0025 %.
