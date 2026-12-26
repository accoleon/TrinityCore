# Razor Dive in gathers 1 and 2 of Den of Nalorakk, +21

Two waves of 14 keys (7 `blood`, 7 `log-22980036`), each 330 s from the key's start. **The check fails.**

| wave | commit | stage | deaths | by Razor Dive | wipes |
|---|---|---|---|---|---|
| 1 | d728e2c2eb0 | `set1.stage` | 1 (`wa`) | 1 | 0 |
| 2 | da8e3135754 | `set2.stage` | 7 (`vn` 5, `wj` 2) | 2 (both `vn`) | 1 (`vn`) |

The two waves ran different code, so they are not 28 plays of one build. Each death with second, killer, health over 6 s,
distances and what stood ready: `tables/deaths-after.txt`. Rates against the 72 earlier keys: `tables/pvalues.txt`; no difference shows.

## Changed

1. Bots: a damage dealer out of the healer's reach that dies without a heal walks back whatever it strikes, without a standing tank.
2. Core: `KeepVictimPct` 27 to 35 (logs: the free member of the dive before is dived again 56 %; ours 51 % and 56 % after).
3. Core, da8e3135754: Call the Swarm, Void Eruption and Breath of Corruption no longer proc from a spell that neither damages nor heals.
   A tank's Death Grip set them off and the strike woke the pack beside its target. Strikes without a blow of the wearer on a
   struck creature: 8 of 2331 in wave 1, 0 of 2568 in wave 2 (`tables/trigger-*.txt`).

## Causes of the deaths

- `wa`: the draw of Thornclaw Gatherer 11000603 woke 11000594, 11000600 and 11000601 through change 3's defect. Addressed by it; 7 keys are too few to show a rate.
- `vn`: at 272.3 s a gate order sent the Elemental, in combat, to use creature 11000492. At 275.1 s, 74 yd from the tank, its Void Eruption
  on an Earthwhisper Tender that followed it also struck Keen-Eyed Striker 11000580 and three Strikers joined. All five died. Not corrected here.
- `wj`: the tank's Void Eruption struck the patrol, Spirit of Hunger 11000565, at 141.1 s; two Spirits then fought at once. Holy died under Feast of
  Misery with a bleed, the Arms Warrior 4 s later. That the second Spirit caused it is likely, not proved. Not corrected here.

Open: in `vn` the Paladin's bleed ticks doubled at 304.3 s, 9 s after it began, in the second of a stall. Not explained.

## Not comparable

- Wave 2 had stalls of 1.0 to 1.9 s at about 3, 50, 58 and 304 s (`tables/stalls-after.txt`, which reads all rows; the gap count in
  `tables/updates.txt` reads member samples only and is higher). One death (`vn` Holy, 306.3 s) is within 6 s after one, with three members already dead.
- `mplus-run` could not read two wave 2 parties before their key and reports 63 of 70 bots as staged.
- `tables/spans.txt`: medians of The Hoardmonger count only the keys that reached it by 330 s (wave 2 `log-22980036`: 3 of 7).

Readers: `readers/run NAME.py FILE.sqlite` on an unpacked archive of `RAW-WINDOWS.md`.
