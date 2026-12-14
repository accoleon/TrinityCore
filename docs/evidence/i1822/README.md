# Oh No, Ohn'ahra! (quest 66258): Boku rune event

Mechanism (sql/updates/world/master/2026_12_14_19_world_ohnahra_boku_event.sql, src/server/scripts/DragonIsles/zone_ohnahran_plains.cpp):
- Ohn'ahra (194796) OOC_LOS, 40 yd, player on 66258 without "Ohn'ahra freed" and no live event Boku (195745) within 100 yd:
  kill credit KC: Player Arrives (192336), summons a personal Initiate Boku (195745) for that player.
- Boku runs to the binding runes; on arrival credits KC: Boku in Place (192233); timed events at 40/80/160 s credit A/B/C
  (195657/195681/195682). The timings follow the wiki walkthrough (first rune ~40 s, the next ~40 s later, the last ~80 s later).
- quest_oh_no_ohnahra (QuestScript): on any objective gain, when the progress bar is full and A/B/C are done, the player
  casts Kill Credit Delay (387268, DB2: 4 s aura, 3 s periodic trigger of 387271 = KILL_CREDIT 195966 "Ohn'ahra freed").

Run on slice-i1822 (Kalvin from live guid 94, stage-i1822.stage, route step_order 222): telemetry-66258.txt.
Acceptance checks: oh-no-ohnahra.check / oh-no-ohnahra.check.out.

Not reproduced: Boku's dialogue lines (no creature_text or broadcast ids known), enemy waves (the existing
Alerted Stormsmith / Agitated Essence spawns fill the bar), the Koroleth cutscene and the fall to the slope beside Boku 195024.
DBErrors.log carries one SmartAIMgr notice: credit A has a DB2 kill credit spell (387345), but it targets the caster's
tap list (TARGET_UNIT_AREA_TAP_LIST), which a non-combatant Boku never has, so the SmartAI kill credit action is used.
