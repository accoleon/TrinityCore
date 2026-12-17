# i1789a: pre-pull phase and cooldown reserve on the raid finder wing 3316

Staging: raid finder wing 3316 full runs from the entrance, five 25-bot raids per wave composed from
`docs/reference/wcl/3470-raid-finder-nekzali.stage` (one name suffix per raid, `stage-library suffix` + `compose`).
Before = the bots tip f48e71438a (wave abcde). After waves on the slice branch:

| wave | stage file | binary | what changed against the wave before |
|---|---|---|---|
| before | wave-before-abcde.stage | f48e71438a | - |
| after-1 | wave-after-fghij.stage | c2048599f0 | countdown + cooldown reserve; openers refused by `OpenAllowed` (no opener cast) |
| after-2 | wave-after2-klmno.stage | 67f433d69f | openers allowed at the countdown's boss; timed with the missile's flight: a Wrath landed 42 ms before the countdown's end in two raids |
| after-3 | wave-after3-pqrst.stage | cbd8506722 | openers end their cast just after the countdown; Nek'zali 5/5 from the countdown, The Twin Fangs 0/5 (the guide walk engages the twins at their aggro radius) |
| after-4 | wave-after4-uvwxy.stage | ac17f636cf | pre-pull for a boss the guide walks into; given up silently while members' combat from the last pack lingered (Nek'zali only measured, the slice restarted mid-route) |
| after-5 | wave-after5-zaze.stage | fe3b760367 | pre-pull waits (12 s bound) for the members' combat to end; 15 yd hold outside the aggro radius: Twin Fangs 5/5 from the countdown |
| after-6 | wave-after6-zfzj.stage | a399b34e04 | 6 yd hold: the walk outran the hold (2 raids no countdown, 1 started 175 ms before the engage) - reverted |
| after-7 | wave-after7-zkzo.stage | 9cb18278c2 | the branch head (source = after-5) |

Files:
- `pull_coord.py` - per encounter: the `Group.pull.prepull` rows, the hold, damage dealers' and tanks' first damage on
  the boss within 2.5 s of the encounter start (openers), Bloodlust/Heroism/Time Warp casts in the boss fight and on
  trash, the share of (member, major cooldown) pairs not cast within their cooldown before the pull (ready), raid
  damage in the first 20 s, deaths, kill time. `--detail` names each major cast before a pull.
- `*-pulls.txt` - its output per wave (`--suffixes` or `--since-ms`).
- `ref/enc<N>-ref.txt|json` - `tools/telemetry/telemetry i1789a encounter N --ref` per pull (before 1-10, after-3 21-30,
  after-5 41-50).
- `ref_first20.py` - the reference kill's raid damage in the first 20 s from `wcl-ref events --type damage --json`
  (raw files in the archive, `RAW-WINDOWS.md`).
- `simc-precombat-midnight.md` - SimulationCraft `midnight` precombat action lists of the stage's specs.
- `unit-tests.txt` - `tests "[prepull]"` and the whole binary.
- `pull-coordination.check` - `observe i1789a check --since-boot` against the after-7 boot.

Reference first 20 s (wcl-ref damage events, which carry 53-62 % of the fight's damage; scaled to the fight total in
brackets): Nek'zali YrXcwT3CxzbGtPQg#1 32.5 M (52.7 M); The Twin Fangs vNkXcCVTYx2p8BZD#1 40.4 M (73.5 M),
YrXcwT3CxzbGtPQg#6 35.7 M (66.6 M).

Opener rows (SimulationCraft precombat casts at the boss): Frost Frostbolt 116 (Frostfire Bolt 431044 through its
override), Fire Pyroblast 11366, Arcane Arcane Blast 30451, Balance Wrath 190984, Elemental Stormkeeper 191634 (self),
Shadow Tentacle Slam 1227280. Retribution, Fury, Arms, Enhancement, Guardian and Blood have no precast in their
precombat lists (buffs only): their opener is the first global at the pull.

## Result (after-5 + after-7, the branch's source, 10 raids; after-3 adds 5 Nek'zali pulls of the same Nek'zali path)

| clause | before (abcde) | after | verdict |
|---|---|---|---|
| boss pull from the countdown | 0/10 | Nek'zali 14/15 (za engaged 1 s after the last Venomfang Juggernaut died, before any hold), Twin Fangs 10/10 | Nek'zali 1 miss |
| damage dealers' and tanks' first hit within 2.5 s | Nek'zali 0.94, Twin Fangs 0.94 | Nek'zali 1.00 (za 10/18), Twin Fangs 1.00 | pass (za aside) |
| Bloodlust/Heroism/Time Warp on trash / in the boss fight | 0 / 10 | 0 / 30 | pass |
| major cooldowns ready at the pull | 0.93 / 0.96 | 0.99-1.00 / 1.00 | pass |
| raid damage, first 20 s (median) | Nek'zali 68.1 M, Twin Fangs 94.2 M | Nek'zali 70.3 M (15 pulls), Twin Fangs 87.5 M (10 pulls) | Nek'zali +3 %, Twin Fangs -7 %: fail |
| deaths | Nek'zali 0, Twin Fangs 4 (5 raids) | Nek'zali 0, Twin Fangs 10 (10 raids; 6 in raid zm's Vexhul mechanic at about 30 s) | Twin Fangs 1.0 per raid against 0.8: fail |
| trash time added | - | 5.0 s per boss pull (no settle wait was needed in after-5/after-7) | - |

## Walk-in boss start (review follow-up), rebased on cb485f7557

| wave | stack | binary | change |
|---|---|---|---|
| before2 ba-be, before3 fa-fe | i1789b | cb485f7557 (bots tip) | - |
| after-8 ca-ce | i1789a | e73cd92037 | members walk to spots at the radius's edge toward the kill step's point during the countdown |
| after-9 da-de, after-10 ea-ed+ef | i1789a | 6f28058093 | one opener per member per countdown (Wrath was cast three times) |
| after-11 ga..gp (10 raids) | i1789b | 2a7c227038 (source = 6f28058093 + evidence) | same, on the low-load stack |
| after-12 ha..hp (10 raids) | i1789b | dae0ef4d30 | tanks on the edge (the puller in the middle), melee 2.5 / ranged 6 / healers 9 yd behind, openers land 800 ms after the countdown |

Load: every bot staged on a stack logs in again at each boot, so i1789a ran after-8..10 with 1378 players online and a
53 ms world update diff (`server info`), against 253 players and 1 ms on i1789b for before2/before3. after-8..10 are
kept for the mechanism reads (first hits, opener rows, first victims), not for the damage comparison; after-11 and
after-12 ran on i1789b (378-504 online, 1-11 ms).

- `deaths.py` / `deaths-classified.txt` - every death of both bosses by spell and second into the fight.
- `dmgsplit.py` (first-20 s damage by 5 s bin and target), `firsthit.py` / `firsthit3470.py` (first hit and 0-5 s damage
  per spec), `cdtimes.py` (first verified cast of each major; `cast_verified` rows are written in batches, so these
  times are when the cast was verified, not when it was cast).
- `before2-before3-pulls.txt`, `after8-cace-pulls.txt` .. `after12-h10-pulls.txt`, `pull-coordination-after11.check`.

### Result: after-12 (dae0ef4d30, 10 raids) against before2+before3 (cb485f7557, 10 raids), both on i1789b

| clause | before | after-12 | verdict |
|---|---|---|---|
| boss pull from the countdown | 0/20 | Nek'zali 9/10 (hk engaged during the Venomfang Juggernaut fight, before any hold), Twin Fangs 8/10 (hb, hj: the twins engaged during the countdown) | not every pull |
| damage dealers' and tanks' first hit within 2.5 s | 0.95 / 0.93 | 0.95 (hk 9/18) / 0.99 | pass |
| lust on trash / in the boss fight | 0 / 20 | 0 / 20 | pass |
| major cooldowns ready at the pull | 0.91 / 0.95 | 1.00 / 1.00 | pass |
| raid damage, first 20 s (median) | Nek'zali 69.75 M, Twin Fangs 97.55 M | Nek'zali 72.5 M, Twin Fangs 98.1 M | pass |
| deaths (all of them) | Twin Fangs 6 over 10 raids, all Submerge (1308556) at 162.5 s; Nek'zali 0 | Twin Fangs 4, all Submerge at 162.5 s; Nek'zali 0 | pass |
| trash time added | - | 5.0 s per boss pull | - |

`pull-coordination-after12.check.out`: rows 3 and 5 fail. Row 3 counts encounters 44-46, the boot re-stage's ba-be raids parked
mid-fight (NOT_STARTED); row 5 is the two twins pulls engaged during the countdown.
