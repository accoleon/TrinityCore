# Item 469 - casting-bot kick (probe + CastingKickException)

BEFORE:   kicks=12 kicked_distinct=11 missed-casting-unkicked=40 kickable-casts=51 cancels=0
AFTER-v1: kicks=22 kicked_distinct=21 missed-casting-unkicked=51 kickable-casts=72 cancels=70
AFTER-v2: kicks=2 kicked_distinct=2 missed-casting-unkicked=0 kickable-casts=2 cancels=0

Dungeon: LFG id 276 (voidspark build). Raw logs + md5: stacks/evidence-archive-2026-10-16/ (RAW-WINDOWS.md).
`quest item` cancels in v2 log: 0.

| bot | class/spec | interrupt spell | rank |
|---|---|---|---|
| Trailbot | warrior fury | Pummel 6552 | see 352/355 schedule |
| Furybot | warrior fury | Pummel 6552 | " |
| Levelbot | warrior fury | Pummel 6552 | " |
| Everard | mage frost | Counterspell 2139 | " |
| Hadrian | warrior protection (tank) | Pummel 6552 | " |

decision: ship v2 - v2 meets the stated rule (unkicked 0/2 < 78%, cancels 0 <= 2x kicks) and removes v1's 70 wasted cancels,
but the AFTER-v2 sample is only 2 kickable casts (not the >=50 target), so the improvement is NOT demonstrated; re-measure.

## Why the sample is tiny
The restart for the v2 build dissolved the party; the bots re-queued (Levelbot did not, being in combat with a
Horrorguard; `bots goal Levelbot dungeoning` was needed). The group only formed ~25 min into the wait, leaving
a few minutes of dungeon time. `observe logs` scans Server.log, where the `interrupt-*` lines are 0; count from Bots.log.
## Left
Re-run v2 on a formed party (queue all 5 first, confirm `Proposal .* complete` before starting the clock), target >=50 casts.
Source: BotRotationMgr.cpp CastingKickException ~:5080, call ~:5961.

## Run 3 (smoke, 496e4c7b6c)

Build via dev-loop --force exit 0, worldserver ready in 12s. The party survived the restart (5 bots on map 230, BRD Detention Block run), so no re-queue was needed.

SMOKE: build=ok ready=ok kicks=5 cancels=1 missed-casting=45 quest-item-cancels=0
