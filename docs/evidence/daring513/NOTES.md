# Item 513 - self-tuning daring (the learner) - slice-daring513

Code: BotFightMgr.{h,cpp} (Daring state, Learn/Relax/DaringTick/Line/RecoverLine/AttackerPressure/WeightOf, load+save,
keys in ReloadConfig), BotAI.{h,cpp} (`DaringSlot`, `DaringTick` call before `Tick`), BotQuestMgr.{h,cpp}
(`SumNearbyHostileWeight`; `RetreatFromFight` daring branch + `State::RetreatBucket` + RecoverLine; `HoldOffPackedFight`
daring branch; rest-before-engage line), BotRotationMgr.cpp (`daring`, `retreat_line(k)` gates), BotCommands.cpp
(`.bots daring <name>`), sql `2026_10_16_03_characters_bot_daring.sql`, slice `configs/bots.d/bots.conf` (8 keys; not in
worldserver.conf.dist, like the 512 Bot.Daring.* keys).

Design points
- State is per bot on BotAI (`_daring`), loaded with one sync query on the bot's first daring use (login), saved
  (REPLACE x5 rows, async transaction) after each learning fight and after each relax.
- Regroup/engage line = min(100, R[b]+EngageMargin) (so R>70 stays reachable). Hold-off picks, among the probed
  spots, the lowest summed pressure; falls back to fighting (the old "packed" fallback) when none passes.
- Level-up/new rotation spell is detected in `DaringTick` (5 s throttle: cached level and count of ladder spells
  known; a spec change rebases). No core hook touched. A bot's first check only baselines.
- Enable=0: no DaringTick work, no load, no writes, retreat/hold-off/regroup use the old constants; `daring_line` NULL.

Acceptance (slice, 6 bots; Trailbot prot warrior = tank, Furybot fury = dps, Levelbot fury, Everard frost, Hadrian holy, Nolen MW)
1. `wow-sql-migration check` -> `characters files=75 applied=75 pending=0 newest=2026_10_16_03_characters_bot_daring.sql`, `verdict: ok`, rc 0.
2. Parity (Enable=0, ~9 min, from 16:58 PDT): `SELECT COUNT(*) FROM characters.bot_daring` -> `0`; Bots.log has 11
   `retreats from the fight ... (line 30%) ... (outnumbered above 1)` lines and 0 `daring retreat` lines.
3. Learning (Enable=1 from DB time 2026-10-17 00:06:58, ~40 min): `SELECT COUNT(DISTINCT guid), SUM(wins), SUM(deaths)+SUM(retreats) FROM bot_daring`
   -> `5  79  26` (last read `5 75 26`). Bots with rows: Furybot, Hadrian, Levelbot, Trailbot, Everard. NOT Nolen:
   he never fought (838 historic fights from the live template, 0 in the window; stuck in a TryFlyTo/step-timeout loop on map 2444 - travel, not this item).
   Trailbot (tank) and Everard idled in TryFlyTo travel for the first 20 min and were teleported (`.bots teleport`) into
   Feralas / Levelbot's spot; they have few fights (Trailbot 2, 0 wins; Everard 1 win), so "wins>0 for every questing bot" is NOT met for Trailbot/Nolen.
   Increase from a death (Bots.log "daring after ..."): Furybot `won` b1 R=0.0 w1 -> `died` (peak b1) `b1 R=10.0 d1 | b2..b5 R=10.0`
   -> next `won`: `b1 R=8.0 w2` ; later `retreat_died`: b1 28 / b2..b5 30 (monotone). Decrease from retreats: `retreated`: b1 28->27->26->25->24.
   Level-up: `character level Furybot 44` -> `daring relaxed by 5.0 (level-up): b1: R=17.0 | b2: 33 | b3..b5: 35` (was 22/38/40/40/40).
   New rotation spell relax logged as `daring relaxed by 5.0 (new rotation spell)` (first-minutes spell learning, R still 0 -> clamps).
   `.bots daring Furybot` -> `b1: R=22.0 w8 d4 r4 | b2: R=38.0 w0 d0 r2 | b3: R=40.0 ... | gate daring=22 (bucket 1), retreat_line(1..5)=22/38/40/40/40`.
4. Bucket 2 in the Enable=1 window: `COUNT(*), SUM(outcome='won')` -> `4  0`; the 2 retreat events: `hp_pct 26 (daring_line 30)`, `hp_pct 15 (daring_line 29)`;
   no bucket-2 retreat above 60% (check file row 4 PASS). Caveat: R[2] was already 29-30 at those fights because b1 deaths
   (monotone) raised the upper buckets, so this is not the "R starts at 0" shape; the rule (retreat only when hp <= R[b]) held.
5. Gates: `retreat_line`/`daring` rows in GATES[] (BotRotationMgr.cpp) resolved through the same `Line()`; `.bots daring` prints the gate values as shown in 3.
   No DSL authored; main session adds them to dsl_vocab.py.
6. `./check.sh` (root) -> `ALL OK: 71 passed, 0 failed`.
`docs/evidence/daring513/daring513.check` -> `check: 4 passed, 0 failed`.

Observations / left
- Death-driven steps with R[k>=p] += 10 raise all higher buckets fast (Furybot reached 40 on b3-b5 after 4 deaths at b1);
  with floor 0 and 0 start, the first fights are fought to death (by design). Convergence is for live measurement.
- `daring_line` is written for every fight in the window (104/104).
- Nolen/Trailbot travel stalls (TryFlyTo (0,0) refused) are unrelated slice-env issues.

Re-home (main session, 2026-10-16 review): `2026_10_16_02` collided with bots' `2026_10_16_02_characters_bot_fight_power2.sql`
(landed after this slice branched); renamed to `2026_10_16_03_characters_bot_daring.sql`, content unchanged.
