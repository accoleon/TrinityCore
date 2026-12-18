# Item 1871: encounter boss lookup cache (slice i1871a)
Fix a918defbcd (BotEncounter.cpp): `EngagedBosses` takes each boss entry's `FindNearestCreature(entry, 150 yd, alive)` result
from a per-bot, per-world-tick cache (thread_local table keyed by bot guid; valid for the same GameTime ms, map and bot
position; stores the creature guid, resolved with Map::GetCreature and re-checked alive; combat state is read live on every
call). ActivePolicy's logic is unchanged. Hit count: `encounter_policy_cache` (calls = boss-entry lookups, acted = answered from the cache).
(An earlier commit d9af16f1d9 cached ActivePolicy's whole answer; the parity probe showed 117 mismatches in 11.9M (a boss
entering combat later in the same tick), so it was replaced.)

## Method
One slice, rebuilt between arms (arm A base files, arm B fix). Load per arm: den.stage + raids-3470-3421.stage (arm B with
--suffix b), 56 bots in instances, `Bot.AutoLogin.Min/Max = 0`, `Bot.Stage.SkipFinderItemLevel = 1`. 15-minute window from staging+8 min.
Earlier two-/three-slice windows were discarded. Tables: botperf-base.tsv / botperf-after.tsv, per-window windows-*.tsv.

## Before / after (same staged load; ActivePolicy calls per in-instance tick 6.8 vs 7.0)
| metric | base | after |
|---|---|---|
| encounter_active_policy calls/min | 780 467 | 735 417 |
| encounter_active_policy mean us | 1.74 | 0.59 (-66 %) |
| encounter_active_policy core % | 2.261 | 0.724 (-68 %) |
| boss-entry lookups/min | 7 453 849 | 6 947 128 |
| FindNearestCreature actually run/min | 7 453 849 | 980 000 (cache hit 85.9 %) (-87 %) |
| ai_instance_party core % (drift) | 6.41 | 4.31 |
| ai_update mean us / core % (drift control) | 27.87 / 15.16 | 23.21 / 12.61 |
ai_update fell too, so part of the ai_* gain is host drift between arms; the encounter_active_policy fall is larger and direct.

## Parity (probe build, temporary)
Same code plus a probe that recomputed ActivePolicy uncached beside every cached call and compared policy + boss: **22 900 000
compared, 0 mismatches** (probe-Bots.log.zst, last line "ActivePolicy parity probe: 22900000 compared, 0 mismatches"; MISMATCH lines 0), on the raid + Den load.

## Regression
Arm A: Nek'zali, Twin Fangs x2 raid kills; Hoardmonger, Sentinel of Winter, Nalorakk kills (Den complete). Arm B: Nek'zali 2:38,
Twin Fangs 2:48 and 3:23 kills; Den three bosses killed (0:16, 0:23, 0:30). No wipes either arm. The diff touches no rotation code.
