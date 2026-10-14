# Item 512 (500a): fight recording + gear churn + BEFORE baseline

## Where
- src/server/game/Bots/BotFightMgr.{h,cpp}: tracker. Tick(bot) from BotAI.cpp (after sBotGearMgr->UpdateBot) diffs
  getAttackers()+victim each bot tick (bool read when idle); OnDeath from Unit::Kill's bot DIED funnel (Unit.cpp);
  OnRetreat from BotQuestMgr::RetreatFromFight when RetreatActive is set. Events buffer in memory and are written
  as ONE async CharacterDatabase transaction at fight end (no sync query anywhere; fight id = unix_s<<20 | seq).
  Fight ends 3 s after combat is quiet. Outcome: died / retreat_died / retreated / won (a combatant killed) / evaded.
- Pressure weights (Bot.Daring.LevelGapStep .15, EliteMult 2.5, RareMult 1.5, GreyWeight .25) -> peak_pressure,
  peak_bucket (round, 1..5), pressure_now per event. line_now / quest_id left NULL / 0 (513).
- sql/updates/characters/master/2026_10_13_04_characters_bot_fight.sql (bot_fight, bot_fight_event).
- Gear: BotGearMgr.cpp TryEquipUpgrades blockedBy2H(): off-hand-slot candidate skipped while mainhand is 2H.
- Keys (defaults in code, documented in the slice configs/bots.d/bots.conf; the tree worldserver.conf.dist holds no Bot.* keys):
  Bot.Daring.Record, LevelGapStep, EliteMult, RareMult, GreyWeight. Orchestrator: add to live configs/bots.d/bots.conf.

## Gear result 13
Everard holds 82282 in the bags with a 2H wielded. Old code, 1 minute: 6 lines
"Bot 'Everard' cannot equip item 82282 (MISCARM): result 13". New code, ~14 min run: 0.

## Baseline (14-15 min, 4 bots, daring OFF = today's rules). Queries: baseline.sql, output: baseline.out
Only Levelbot (L35) and Furybot (L34) fought; Everard/Trailbot were in travel steps.
| bot | fights | won | retreated | died | combat s | kills/h | retreat gap s |
| Levelbot | 13 | 5 | 7 (6 at 80%+ hp: the outnumbered rule) | 0 | 307 | 39 | 31 |
| Furybot | 14 | 11 | 3 (2 at 20-40%, 1 at 80%+) | 0 | 124 | 46 | 25 |
All 27 fights bucket 1 (weighted, level-30 mobs are grey for L34+ so weigh .25-.5): the grey weight makes most packs bucket 1.
Short window: no deaths, so nothing to learn from yet; 513 needs a longer run or lower-level/elite areas.

## Left
Part 2 = item 513 (learner, bot_daring, rewired decisions, DSL gates daring / retreat_line(k)). quest_id is 0.

## Review fix: no shared lock in the tick (user 2026-10-14)
Per-bot fight state is `BotAI::_fight` (unique_ptr<BotFightMgr::Fight>, via FightSlot()); BotFightMgr has no mutex and no map.
Tick(bot, slot): idle bot (no slot, not in combat) = one IsInCombat() read. OnRetreat/OnDeath reach the slot through
dynamic_cast<BotAI*>(bot->GetAI()); both run on the bot's own map thread (Unit::Kill's victim is the bot). Only the fight-end
async CharacterDatabase transaction is shared (thread-safe). Bot.Daring.* keys are cached in atomics: ReloadConfig() at
BotMgr load and a 10 s MaybeReloadConfig() from BotMgr::Update; Tick/Describe never touch sConfigMgr.
Rerun 5 min after the change: 16 new bot_fight rows, same event shape (start/leave/end with c_entry, c_left=killed),
0 "result 13", no crash (the only "crash" grep hits are spell-script names).
