# Item 1235: Sentinel of Winter 244100 sometimes never lands Glacial Torment

## Cause

The boss had no creature immunities (`creature_template.CreatureImmunitiesId` 0). A Protection Warrior tank's
Shield Charge (385952 -> 385953 -> 385954: effect 2 SPELL_AURA_MOD_STUN, mechanic 12, SpellDuration 35 = 4000 ms)
stunned it. When an ability's event ran during the stun, `DoCastAOE` returned 172
(SPELL_FAILED_PREVENTED_BY_MECHANIC, from Spell::CheckCasterAuras) and the script consumed the event, so the cast was
lost. A stun during Frozen Tempest's channel cancelled the channel (`spell failed 1235656`). The tanks open with
Shield Charge and use it again about once a minute, which lines up with the ~11 s and ~73 s Glacial Torment gaps
item 1219's archive shows. Moving and interrupts do not cause it: every event line shows `moving 0`.

Trace lines (build e9876f280b, staged fights, archived `trace-e9876f280b-sentinel-lines.log`):

    INFO [1950338] Sentinel of Winter ...: event Raging Squall spell 1235623 result 172 | moving 0 movegen 5 casting 0 stunned 1 root 0 ... victim Cotankc
    INFO [1999125] Sentinel of Winter ...: spell failed 1235656 | ... root 1 ... victim Cotankc
    INFO [1999815] Sentinel of Winter ...: event Glacial Torment spell 1235548 result 172 | moving 0 movegen 5 casting 0 stunned 1 root 0 ... victim Cotankb

Bot event log, same window: Cotankc cast Shield Charge 385952 on the Sentinel 2.7 s before the 1950338 refusal, and
Cotankb cast it 3.3 s before the 1999815 refusal (both inside the 4 s stun).

## Fix

- `sql/updates/world/master/2026_11_26_02_world_den_of_nalorakk_boss_immunities.sql`: upstream's
  `creature_immunities` -172 (MechanicsMask 1234599670, which is -164 plus grip) on the three bosses (241812, 244100,
  246404), the five creatures Method's guide lists as immune to crowd control (245855, 245146, 244889, 241869,
  250478) and Starvation Effigy 245567. Source: Warcraft Logs IMMUNE results in 12 top Mythic+ runs (snare, grip,
  root, stun, silence and disorient are all IMMUNE on these). Fractured Shivercore 244759 keeps no immunity.
  `immunities.check` -> `immunities-check.txt` reads it back.
- `boss_sentinel_of_winter.cpp`: a refused cast schedules its event again 500 ms later and logs the
  SpellCastResult; Frozen Tempest roots the boss and schedules the next cycle only once its cast started. INFO
  `scripts.nalorakk` lines log each event (spell, result, boss state), spell start/cast/failed, a cast cancelled
  without OnSpellCast, and Glacial Torment's selected targets and hits. `boss_the_hoardmonger.cpp` logs each ability
  event's SpellCastResult at INFO (Nalorakk's script already logs its own). The slice's worldserver.conf needs
  `Logger.scripts.nalorakk=3,Console Server`, because `Logger.root` is 5 (error).

## Files

- `sentinel-tally.py <Server.log> <bots-events.sqlite> --since-ms T`: one row per fight with each ability's
  events, refusals, casts, Glacial Torment casts that selected a target, and 1235549 damage rows.
- `parties.sh` / `create.sh` / `level.sh` / `gear90.sh` / `con.sh`: item 1219's 15 bots. `parties9.sh`, `create9.sh`,
  `level9.sh` and `gear9.sh` add 30 more for nine parties. `stage.check`: clean state plus item 1219's Den guide path
  rows (the slice's guides come from the live DB, which has none of them:
  `DB_CONTAINER=wow-slice-i1235-db tools/guide-compiler/import-routes.sh` imports them).
- `soak3x3-partial-tally.txt`: the first round of the 3x3 layout on the fixed build (3 runs, stopped when the soak
  switched to nine parties at once). `soak9-tally.txt` / `soak9-runs.txt`: the acceptance round.

## Acceptance round (build 491cd93f68, 9 parties at once)

8 of 9 runs finished 3/3. In all 8, Glacial Torment had 2 events, 2 casts and 2 landed casts with 3 targets each,
and 45-54 rows of 1235549. In the window no boss event was refused (0 lines with a non-zero result) and no Sentinel
line shows `stunned 1`, although the tanks cast Shield Charge 385952 on The Hoardmonger 19 times, on the Sentinel 16
times and on Nalorakk 8 times. Instance 4 (Cotankd) never summoned The Hoardmonger: the offering gate stalled 33 yd
from the last Barrel of Apples (spawn 11000479, `gate.use gave_up reason stalled`, then `gate.failed value 5/6
timeout`). That is a bot framework defect, not this item's, so the run had no Sentinel fight.
