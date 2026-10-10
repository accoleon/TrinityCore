# Roadmap item 356 - open-world party assist, Questing half: A/B evidence

Slice `assist356`, branch `slice/assist356`. Fixture: client character **Chana** (GM), grouped with the
two roster bots **Halian** (Human Starter step 16/185) and **Dallin** (step 28/185), both goal `questing`,
outdoors in Northshire (map 0) at `(-9100,-212)`; the key is flipped with `.reload config` in the slice
conf (`Bot.Assist.OpenWorld.Questing`, quiet read, default 0). `Bot.Questing.Debug=1`, `Bot.Rotation.Debug=1`.
Trigger: the reverted scaffold `.bots attacktest` (`player->Attack(player->GetSelectedUnit(), true)`, as in item 324);
it is in no commit.

## Key 0 (control)
`attacktest: 'Chana' attacks 'Blackrock Invader' (entry 42937)`; count of `hold:|release:|assists '` lines: **0**.
`.bots list`: Halian `Human Starter@16/185` unchanged.

## Key 1
```
Bot 'Halian' hold: guide route '...Human Starter' held for the party assist at step 16/185 (budget clock 10 ms started, travel charged 251 ms, interact charged 20137 ms; no move, no skip, no cursor write)
Bot 'Halian' assists 'Chana': attacking 'Blackrock Spy' (entry 49874) - the followed player's victim
Bot 'Dallin' rotation cast verified: spell 193315 landed on 'Blackrock Spy' (hp 3667 -> 2359)
Bot 'Halian' questing assist ends after 8108 ms: the followed player's fight ended (no victim, victim dead or out of reach)
Bot 'Halian' release: guide route '...Human Starter' resumes at step 16/185 after 8108 ms held (budget clock 10 ms started, travel charged 251 ms, interact charged 20137 ms; the held interval is not charged)
... Bot 'Halian' step 16 (kill) quest 28766: arrived - the walk charged 502 ms to travel (budget 900000 ms); its 240000 ms interaction budget runs from here (40275 ms of it spent)
```
Halian: step 16 before and after; interact charged 20137 ms at hold and at release (not advanced over the
8108 ms held); no abandon/skip line for the step. Dallin: hold at step 28 (`budget clock 11757 ms started`),
release after 11355 ms held with the same `11757 ms started` (the clock was shifted by the held time);
Dallin then turned quest 28764 in on the resumed step (progress, not a skip).
`RestartCount` 0 on db/worldserver/bnetserver/client; `Missing name` 0 in Server.log.

## Defects found and fixed while testing
(1) the pre-existing `if (!openWorldAssist) StopPartyAssist();` cleared the pick every tick (hold/release flap);
(2) the assist returns false while it "holds its swing" (wait-for-attack), which must not release;
(3) `EngageHoldActive` (a walk to a less crowded spawn) is not a held target and does not block the assist.

Raw windows: `stacks/evidence-archive-2026-10-10/docs/evidence/356-assist-openworld-questing/` (RAW-WINDOWS.md there).
Caveat: Halian stood ~100 yd from the victim (bot leash is measured from party members), so only Dallin cast.
