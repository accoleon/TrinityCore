# Item 1712: Demonology Hand of Gul'dan shards, Dominion of Argus, Dreadbite, Diabolic Oculi on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712u`, base bots cd472caf0e. Each Twin Fangs wave is three raids at once (vNkX twice + YrXcwT3CxzbGtPQg#6, `finder` +
`cleared` + `worldstate 31740 5` from the reference stage files), composed by `mkwave.py` with two-letter suffixes; the final
build also ran two Nek'zali raids (`3470-raid-finder-nekzali.stage`, which has no Demonology warlock). Every wave was logged out
(`park-*.stage`) before the next restart. `Logger.spells.warlock=2` and `Logger.spells.dmgcalc` (own DmgCalc.log) in the slice
config only. The third copy's warlock (YrXc, Relgak, item level 300) is the low column of every side.

| wave | build | pulls |
|---|---|---|
| before | cd472caf0e | 1 2 3 |
| after | 88c3e02f5f (ritual shards, Dominion of Argus, Dreadbite, rotation) | 4 5 6 |
| final | a9c7b69145 (+ Reign of Tyranny, Dreadbite weapon damage, Diabolic Oculi) | 7 8 9; Nek'zali 10 11 |
| final2 | ba67d7e6a9 (+ Dreadstalker weapon from its owner's spell power) | 12 13 14 |

Files: `pulls.txt`, `demonology-abilities.txt` (per player k/s, hits/min, per hit, crit %, casts/min), `casts-per-min.txt`,
telemetry per pull `*-enc*.txt|json` (`telemetry encounter N --ref`), `final.check` with `final-check.txt` / `final2-check.txt`.

## Causes and fixes

- Hand of Gul'dan's AfterCast called `GetEffectValue`, which has no value in that hook (Server.log error on every cast): the shard
  cap read 0, so Diabolic Ritual was shortened by 1 Soul Shard a cast. The cast itself always cost 3 (SpellPower 4987: 30) and
  summoned 3 Wild Imps. Fix: the cap reads effect 0 from the spell info; the ritual now sees `shards 3`.
- Dominion of Argus (1276163/1276190/1276222) had no script: the Tyrant now opens 1276166; each Hand of Gul'dan or Ruination
  under it refunds a Soul Shard (1276318) and every second one summons an Antoran Jailer (Soul Barrage 1292384 -> 1292391),
  Antoran Inquisitor (Mind Sear 1280457), Lady Sacrolash (Shadow Nova 1282507) or Grand Warlock Alythess (Blaze 1282533),
  with SimulationCraft's redirect of a second Alythess/Sacrolash.
- Dreadstalkers never cast Dreadbite: one on arrival, one more per melee swing at Carnivorous Stalkers' 10 %, all targets in 8 yd
  and +10 % only with Dreadlash; weapon damage plus 1.035 x attack power (1.06769 x owner spell power). Their melee hit was 14.9k
  against retail's 3.4k: the weapon is now attack power / 6 x 2 s. They swing at their owner's spell haste; Reign of Tyranny
  1276748 adds 15 s to the Dreadstalkers out when the Tyrant arrives.
- Diabolic Oculi 1268709: each ritual shortening adds an Oculus (1269643, 3 at most); the Demonic Art spend explodes them at the
  target as Eye Explosion 1269800, damage once per Oculus; Mind's Eyes 1268716 gives 1269879 per Oculus.
- Rotation (SimulationCraft midnight diabolist list): Hand of Gul'dan first under Dominion of Argus, otherwise at 3 shards when
  the Tyrant is more than 5 s away or at 5; the Tyrant at 5 shards (or after 8 s ready).

## Open

1. Dreadbite 24.5 hits/min against 43.1: the Dreadstalkers swing at 1.1-1.45 s (owner spell haste at the summon) against
   retail's 1.0-1.3 s (melee 53.7 against 86.9 hits/min).
2. Burning Cleave 19-21 hits/min against 34.5 (75-84k per hit against 54.5k): the Tyrant walks to the twins; not traced here.
3. Grimoire: Imp Lord 1276452 (0.37 casts/min) and Touch of Rancora not implemented.
