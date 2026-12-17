# i1780b: the raid's lust at the reference kill's moment (item 1780)

## The reference (`ref-lust-casts.txt`)

`wcl-ref events <boss> --difficulty raid-finder --ability 2825,32182,80353,264667,390386 --type cast --kills 10`, the first
raid haste cast from the pull of each ranked kill:

- Nek'zali 3470 (8 kills, 7 with a lust): 2.7, 2.9, 4.2, 4.5, 7.2, 32.6, 184.1 s (one kill none).
- The Twin Fangs 3421 (8 kills): 2.1, 2.2, 2.8, 3.6, 4.4, 9.9, 10.2, 14.9 s.

Both bosses: at the pull (13 of 15 within 15 s; median about 4 s). The two Nek'zali outliers (32.6 s, 184.1 s at 90 % of a
204 s kill) are single kills. The pull phase is the moment, spread 2.1 .. 14.9 s; the order fires at the pull + 3 s.

## Stacks and waves

- before = `i1780bt` (bots tip 09efa35485), after = `i1780b` (ccb1b5ded3 for waves 1-2, 1866f8e1d6 for wave 3).
- Each wave: 10 raids of 25 from `3470-raid-finder-nekzali.stage` x5 and `3421-raid-finder-twin-fangs.stage` x5
  (`stage-library suffix` + `compose`; suffixes a-e, f-j, k-o, the same file on both stacks), `finder 3316`. A Nek'zali
  raid walks on to The Twin Fangs after its kill (the run's second boss).
- Wave 1 ran one side after the other (before at about 00:16, after at about 00:25 PST, other slices' load in between).
  Waves 2 and 3 were staged on both stacks at the same moment, at equal load (503 then 753 players online on each;
  world update diff 47-51 ms on both during wave 3).
- After wave 2 the after stack restarted on 1866f8e1d6: the wave-2 Nek'zali raids there had no second-boss pull.

## Files

- `lust_moment.py` - per pull: the raid haste cast from the encounter's opening and its source (row: the rotation's
  `lust_caster` row; order: the lust order), the aura seen by the pull plan, trash casts, the lust order rows, damage in
  the lust's 40 s and the first 20 s, first hits within 2.5 s, kill time, deaths. `wave{1,2,3}-<stack>.txt` its output.
- `pooled.py` - the waves pooled per side and group (first boss, second boss): `pooled-all.txt` (waves 1-3),
  `pooled-w2w3.txt` (the equal-load waves).
- `dmg_bins.py` - raid damage per 2 s bin and per spec (the wave 1 kill-time read).
- `ref-after-w3/`, `ref-before-w3/` - `telemetry <stack> encounter N --ref` (and `--json`) of every wave 3 pull.
- `unit-tests.txt` - `[botlust]`, `[botpullplan]`, the whole binary.

## Result

| clause | before | after |
|---|---|---|
| lust in the pull phase and the retail spread (2.1-14.9 s) | 2/45 (0.08-0.76 s; two pulls that started away from the countdown at 4.35, 4.89 s) | first bosses 30/30 (3.03-4.49 s); second bosses 5/5 on 1866f8e1d6, 0/5 on ccb1b5ded3 (no pull plan: the fix in 1866f8e1d6) |
| lust on trash | 0 | 0 |
| lust orders | - | 35 issued, 35 accepted, 35 fired, 35 landed (25 members buffed each); 0 refused, expired or own |
| fire vs the moment | - | 2-1474 ms late (the caster's cast in progress or global cooldown ends first) |
| deaths (waves 2-3, equal load) | Nek'zali 0, Twin Fangs 7 (first) / 5 (second) | 0, 6 / 2 |
| kill median (waves 2-3) | 148.8 s, 204.6 s, 209.3 s | 147.7 s, 204.9 s, 208.2 s |
| first-20 s damage (waves 2-3) | 68.6 M, 87.8 M, 96.1 M | 67.2 M, 85.4 M, 93.5 M (the lust 3 s later) |
| opener (damage dealers' and tanks' first hit within 2.5 s) | 1.00 median | 1.00 median |

Wave 1 alone (sequential, unequal load) had the after side 7.7 s slower on Nek'zali; the equal-load waves 2 and 3 show
no difference (`pooled-all.txt`, `pooled-w2w3.txt`).

Against the reference band (`telemetry --ref`, wave 3, both sides alike): Nek'zali 148-155 s is faster than the reference
156.1 s, The Twin Fangs 197-220 s slower than its band's 200.3 s; the lust moment does not move either.
