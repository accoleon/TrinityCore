# Item 516 - Evoker empower rank release + 3 scripts (slice empower516)

## Code
- BotRotationDsl.h `Action::EmpowerRank` (0 = max). BotRotationMgr.cpp `ParseEmpower` (called at the end of `ParseAction`): optional trailing
  `empower N` on cast/cast_at; load-time errors: not an empower spell, N outside 1..`EmpowerStageThresholds.size()`, pet_cast, non-literal id.
- Ladder cast site (RunDslLadder, after `bot->CastSpell` OK): finds the bot's current channeled/generic spell with that id and calls the new
  `Spell::SetEmpowerWantedRank(N)`. DESIGN CHANGE vs the brief: the release is done INSIDE `Spell::update` (Spell.cpp, empower block, before
  `CanReleaseEmpowerSpell`): `if WantedRank && completedStages >= WantedRank -> IsReleasedByClient = true`. So no ladder-tick lag, and no per-bot state /
  no change to the casting early-return at the ladder (nothing to clear when a cast ends).
- Log line is emitted in `Spell::update` at the release: `empower-release: bot '<n>' spell <id> rank <wanted>/<max> stage <completed> by early|channel-end`
  (any Player caster; wanted rank 0 prints max). Category `bots` -> Bots.log.
- spell_evoker.cpp: `spell_evo_dream_breath` (355936/382614 -> 355941, HoT duration pct 100/75/50 by rank = APPROXIMATION),
  `spell_evo_spiritbloom` (367226/382731 -> 367230 on target, then 367231 on `rank` lowest-health group members in 30yd = APPROXIMATION of retail),
  `spell_evo_eternity_surge` (359073/382411 -> 359077 on the explicit target, rank in custom arg) + `spell_evo_eternity_surge_damage` (359077:
  chain targets cut to `rank` = APPROXIMATION; DB2 chain is 8, retail 1/2/3).
- sql/updates/world/master/2026_10_16_05_world_evoker_empower_scripts.sql (`wow-sql-migration check` verdict ok, rc 0; row-read back:
  `spell_script_names` 355936 -> spell_evo_dream_breath, 359077 -> spell_evo_eternity_surge_damage). 357208/382266 were already bound.

## Acceptance numbers (slice, Stockade dungeon 12, Kath = Preservation healer, Dervis = Devastation, all lvl 30; throwaway strategies e516r1/e516r2 = native + `empower 1|2`, DB-only, deleted nowhere shipped)
2. Parse: shipped + e516 ladders: 0 `refused at load` lines. Bad rows (removed again):
   `ERROR Bot rotation: strategy 'bad516a' spec 1468 ladder refused at load - line 1: 'empower 9' out of range for spell 355936 (1..3) ...`
   `ERROR Bot rotation: strategy 'bad516b' spec 1468 ladder refused at load - line 1: 'empower 1' on spell 361469, which is not an empower spell ...`
3. empower-release counts (Bots.log, one boot per phase window; full table in excerpts.txt):
   - rank 1 (e516r1): Dervis 357208 x6 (3 at stage 1, 3 at stage 3), Dervis 359073 x6 (3/3), Kath 355936 x2, Kath 357208 x2, Kath 367226 x4+ - all `rank 1/3 ... by early`.
   - rank 2 (e516r2): Dervis 357208 x7 stage2 / x3 stage3, Dervis 359073 x3 stage2 / x3 stage3, Kath 355936 x4 stage 2, Kath 367226 x3 stage 2 / x2 stage 3.
   - native ladder (unchanged): `rank 3/3 stage 3 by channel-end`: Dervis 357208 x6, 359073 x4; Kath 355936 x2, 357208 x2, 367226 x2.
   OVERSHOOT: some early releases log stage 3 though 1 or 2 was wanted (rank 1: only in the first minute after boot/login; rank 2: ~40 %). The check is
   already inside Spell::update (finest possible), so it is not ladder-tick lag; cause not found (world-update diff spikes with 5 bots in a dungeon?
   `completedStages` can jump several stages in one update). Left open: measure the update diff / log elapsed ms since channel start.
4. Payload (TEMPORARY HealBySpell/DealSpellDamage log `TMP516`, removed, not committed; samples in excerpts.txt), effective > 0:
   - 355941 Dream Breath: Kath -> Levelbot 137, Furybot 137 (other members); self effective 0 (full hp, item 517 unrelated)
   - 367230 Spiritbloom: Kath -> Dervis 1329/1303; 367231 bounce: Furybot 1279, Levelbot 1318, Botwarrior 1301
   - 357209 Fire Breath: Dervis -> Rowdy Troublemaker 2234, Shifty Thief 1098...(max 2222)
   - 359077 Eternity Surge: Dervis -> Shifty Thief 4276 / 8424 (rank 1 phase, mob double-hit), 4344-4350 in rank 2 and native phases.
   Rank comparison (events/nonzero per phase rank1 | rank2 | native=3): 355941 8/2 | 25/7 | 6/4 (HoT duration shortening not isolable: ticks depend on
   fight length); 359077 3/2 | 6/6 | 8/8 (chain target cut by rank not isolated per cast - NOT proven); 357209 42 | 12 | 35 (DoT is shorter at higher rank, but
   amounts vary with the mobs). I did NOT get a clean per-rank comparison; a follow-up needs a per-cast grouping (cast id) in the log.
5. Health: RestartCount 0 (docker inspect), 0 Segmentation/Crash in Server.log.

## Left
- Overshoot above; clean rank comparison per spell; the retail target counts/durations (approximations above); the main session adds `empower N` to dslcheck.py.
- The deployed slice binary is rebuilt from the committed tree (TMP516 logging removed).

## follow-up (rev 4/5)

Raw logs: `stacks/evidence-archive-2026-10-16/docs/evidence/empower516b/Bots.before-r1|r2|r3.log` (md5 in RAW-WINDOWS.md).
User 2026-10-16: 'Accept r1/r2, skip rank 3'; rank 3 is covered by the live vplan (max rank).

- Stage at release, `by early`: rank 1 = 37/38 stage 1 (one stage 3 right after a strategy swap), rank 2 = 28/28 stage 2.
  stages=1000/750/750 ms, min hold 1000 ms, update diff ~10 ms, elapsed ~1000/~1750/~2500 ms -> overshoot of rev 1
  NOT reproduced (none of hypotheses a/b/c observed); no Spell.cpp logic change.
- Fire Breath 357208 dot-ticks: rank1 10 (n=21), rank2 7 (n=8), rank3 4 (n=2).
- Dream Breath 355936 caster-aura-duration: rank1 2000 ms pct 100 (n=5), rank2 1500 ms pct 75 (n=8).
- Spiritbloom 367226 targets-healed: rank1 1 (n=4), rank2 2 (n=4) / 1 (n=4, only one injured ally), rank3 1 (n=2).
- Eternity Surge 359077 distinct targets per cast: rank1 1 (n=11), rank2 2 (n=2) / 1 (n=2).
- Rank 3 skipped by user decision.

### Gate `Bot.Debug.Empower` (default 0)
Resolved once in `BotCombatMetrics::Load` (`_empowerDebug`), accessor `sBotCombatMetrics->IsEmpowerDebug()`; the four
`empower-payload:` sites in spell_evoker.cpp test it first. `empower-release` stays unconditional. Conf block:
`bots.conf.block.txt` (carry to live bots.conf at promote; the key is read from bots.d, not worldserver.conf.dist).
Smoke (slice-empower516b, Stockade `.bots dungeon`, Kath/Dervis e516r3 strategies, rank 3):
- key 1: 4 `empower-payload` lines (e.g. `cast 650 spell 367226 rank 3 targets-healed 3`, `cast 713 spell 357208 rank 3 dot-ticks 4`).
- key 0 (container restarted, Bots.log fresh): 6 `empower-release`, 0 `empower-payload`.
- RestartCount 0; Server.log 'crash' hits are only script-name spell warnings (spell_icehowl_massive_crash etc.), no crash.
