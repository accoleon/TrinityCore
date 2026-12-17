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
