# Item 1266 run 3: the retail Echo of Nalorakk lifecycle

Reference: `docs/reference/nalorakk-echo-mechanics.md` (retail video observations with YouTube times).

Staging: run 2's (`../i1266-run2/`): 45 level-90 bots (`parties9.sh`), slice bots.conf `Bot.Dungeon.QueueWithoutPlayer = 1`,
`Bot.Dungeon.PartiesPerDungeon = 1` (the single-party check) or `9` (the round), `reload config`; finder parties play
Den of Nalorakk Normal from step 0. A round ends with `QueueWithoutPlayer = 0` + `reload config`. `stage.check` is the
clean-state gate before each round, `acceptance.check` the acceptance.

## Changes (slice/slice-i1266)

- boss_nalorakk_loa_of_war.cpp, Normal timeline on the energy bar: 1 energy per 480 ms (100 = 48 s); Echoing Maul at
  12 energy, Forceful Roar at 48, the second Maul at 83, Fury of the War God at 100. The bar stays full while the channel
  runs and empties when it ends (video B: Mauls 27:37 / 28:11, Fury 28:21-28:30, Maul 28:36, Fury to Fury about 57 s).
- Marks: 1242869 lands on the 3 players when the 1242860 cast starts (the Echo still drops when the 4 s mark expires).
- Fury: the settled Echoes (fewer than 2 charges) are activated one at a time, oldest first, 500 ms apart; the channel
  ends when the queue is empty and no Echo charges, at most 2 s per Echo (12 s for 6, 24 s for 12); an Echo still
  charging at the cap resolves as a charge does. Charge speed: run rate 1.0.
- An Echo blocked (Echoing Fury) or reaching Zul'jarra (Demoralizing Scream) goes back to its drop point at once
  (near teleport) and is settled there; after its 2nd charge it vanishes.
- Log lines added: `activated k of n at +ms`, `returns to its drop point ... after <cause> (<yd>)`, `channel ends (<why>)
  after <ms>`, `Fury ... <ms> after the last Fury ended`, `Echoing Maul ... (<ms> after the last Fury ended)`,
  `Echoing Maul 1242860 cast completes`.
- Bots, boss encounter only: a hazard escape with no fully safe spot takes the least deep spot (`least_bad`: fewest
  shapes, then shallowest; the other members' spots are shapes too; the pick is kept while within 0.75 of the best);
  a mark bearer with no safe drop takes the least-bad drop (members first, `carried_least_bad`); the party healer takes
  the healer band whatever its strategy posture (`BotAI::IsMeleeHealer` is false in a boss encounter).
- Charge blocking: still Echoes are no runners any more; while the Fury comes (Nalorakk at 80 energy) or runs, the
  blockers no moving Echo takes wait near Zul'jarra (`BotHazard::PlanChargeWaits`: `TargetReach + 2.5` yd from her, on
  the bearings that cover the most still Echoes, out of their reach; `block_wait`), and each moving Echo gets a blocker
  from the cover pass. Block and wait spots may stand within 12 yd of Zul'jarra past the arena disc (she stands 39 yd
  from the `bot_boss_arena` centre, radius 28).
- Drop spot: an earlier Echo's reach is a shape; a spot near the earlier Echoes' centroid ranks first (`side`).

## Rounds

- single (banner 6e52748b96, 1 party, instance 14): `single-tally.txt`. Script per reference: Fury start-to-start
  56.0 / 59.9 s, 47.9-48.0 s after the channel end, 2 Mauls per Fury, channels 8.1 s (6 Echoes) / 11.9 s (12) / 12.6 s
  (9), activation gap median 503 ms. Misses: 3248 `least_bad` lines (the pick flapped between two spots each tick) and
  three members stacked on one least-bad spot; a mark bearer with no safe spot dropped in place 0.1 yd from another
  bearer (2 marks on one spot, both killed); 0 `block_wait` while 6 Echoes were prepared (every wait spot near
  Zul'jarra was outside the arena disc). Fixed in 9554f1897d and 3d9619b318.
- round 1 (banner 3d9619b318, 9 parties, instances 1-9): 5 of 8 engaged parties defeated Nalorakk; instances 1 and 4
  wiped, then pulled the Echoes their wipe left standing (`Group.pull.pull` entry 247301 after the evade) and wedged in
  `false_combat tank_no_fightable`; instance 5 wedged before the Sentinel (Fractured Shivercore 244759, not Nalorakk).
  Reached Zul'jarra 2.15 per Fury, Spectral Slash 1.89 per member per fight-minute, expiries clear 120/124.
  Fixed: 68add589fe (least-bad pick kept across sources), 8e143e0ba8 (an evade despawns the Echoes).
- round 2 (banner 8e143e0ba8, the acceptance round, instances 1-9; 10+ are the finder's next round, excluded): 9 of 9
  parties defeated Nalorakk, 11 fights, 2 wipes (instances 3 and 7) recovered on the next pull; 0 stood down.
  Fury start-to-start 53-65 s (after the channel end 47.8-49.8 s), 2 Mauls per Fury in every cycle; channel 5-17 s;
  activation gap median 502 ms; reached Zul'jarra 52 over 43 Furies (1.21 per Fury; run 2 round d 3.05); intercepts 222
  of 310 sent (run 2: 398 of 638); Spectral Slash 1.36 per member per fight-minute (run 2: 1.22); mark expiries clear of
  8 yd 177/188 (run 2: 233/339); 1242887 hits per member in the first 60 s at most 4 (run 2: up to 15); escape_too_far
  204 (run 2: 1101), least_bad 4252. Instance 8 reached Nalorakk 57 min in (a member 490 yd behind,
  `Group.lead.regroup gave_up`) and its tank fought alone for 11.6 min (every Maul marked 1 player) and won.
  `round2-*.txt`.

Tallies: `run3-tally.py <Server.log>`, `run3-events.py <sqlite> --since-ms A --until-ms B`, `b-summary.py` (raw files:
`RAW-WINDOWS.md`).
