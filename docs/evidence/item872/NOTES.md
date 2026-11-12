# item872 - SMART_EVENT_UPDATE timers on Primary Interface 224809 (map 2739)

Slice slice-872 on bots aae910c42c, no C++ change. Probe rows went in the slice world DB only (never committed),
`Logger.scripts.ai=1,Server` in the slice `configs/worldserver.conf`, worldserver restarted (no `.reload`).
Bot Halsey staged by `.bots teleport Halsey 1447.64 -13.036 11.4 2739`; `.bots position` read it at
(1447.6, -13.0, 11.4) map 2739 with each counted window.

## Result: data cause

- `event_type 60` (SMART_EVENT_UPDATE) 1000/1000/2000/2000, PLAY_EMOTE 1 on self, fires on both 224809 spawns
  (guids ...0009 and ...000D) every ~2 s while a player is on map 2739:
  `SMART_ACTION_PLAY_EMOTE: target: Primary Interface Creature-0-1-2739-0-224809-000000000D, emote: 1`.
- Counterfactual (first boot): bot teleported to Orgrimmar at 17:31:34 UTC -> the 224809 count went 24 -> 26 by
  17:31:45 and stayed 26 at 17:32:31 (stops within one update, not at `GridCleanUpDelay` 300000 ms: `Map::Update`
  visits cells only around players, Map.cpp:713); bot back at 17:32:36 -> 10 new lines by 17:32:49 (resumed).
- Control 9317 (map 1): the probe line and the stock `RANDOM_EMOTE` row fired every ~2 s once the bot arrived
  (0 lines before it). After the bot left map 1 they kept firing (28 -> 57): something keeps that Orgrimmar cell
  updated (Map::Update's non-player loop); not investigated, it does not bear on 2739.
- Discriminating probe boot (`probe.check`, 5/5 PASS): `event_type 0` (SMART_EVENT_UPDATE_IC) with the same timers
  logged 0 lines (SmartScript.cpp:3785 UpdateTimer and :3201 ProcessEvent return unless `me->IsEngaged()`);
  `event_type 60` with repeat 0/0 logged once per spawn (2 lines) after `Missing Repeat flag` in DBErrors.log
  (SmartScriptMgr.cpp:389 forces NOT_REPEATABLE).

The start671 probe row was never recorded, so which of these two fields made it silent cannot be read back; both
are data, and a correct SMART_EVENT_UPDATE row ticks on these creatures. The migration comment and
`start671/NOTES.md` Finding 2 are corrected; the credit rows stay on SMART_EVENT_OOC_LOS (they name the invoker).
