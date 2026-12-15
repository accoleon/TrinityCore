# Item 1712: Unholy Death Knight on The Twin Fangs (3421, raid finder): plague erupts, Magus/Lord of the Dead, Blightfall

Slice `i1712au`, base slice/i1712ar daacfea98a. Each wave: `wave.stage` = `stage-library compose` of
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` three times (3 concurrent raids, 3 Unholy bots), logged out with
`park.stage` before each restart (0 staged bots online after each restart).

| wave | build | pulls |
|---|---|---|
| before | daacfea98a (base) | 1 2 3 |
| after1 | 1b6181bd2e erupt = one tick, magus Necrotic Bolt on 6 s and Withering Grasp between, Blightfall at Dark Transformation's end, Festering Strike under 3 stacks at 2+ enemies | 4 5 6 |
| after2 | 4c5923bf75 + erupt against the erupt spell's own done modifiers, Withering Grasp keeps its tick timer | 7 8 9 |
| after3 | 7ab7f73004 + magus/Lord casts ignore the 1 energy cost | 10 11 12 |

Files: `pulls.txt`; `after3-unholy-abilities.txt` (before / after2 / after3 per ability: k/s, hits/min, per hit, crit%,
casts/min), `after1-`/`after2-unholy-abilities.txt`; `after3-erupt-by-trigger.txt` (`ours_erupt.py`: erupts by the strike at
the same millisecond on the same target, ratio to the last plague tick); `retail-unholy.txt`; `erupt.py` (the same split on the
retail reference events); telemetry `*-enc<N>.txt|json`; `acceptance.check` + `acceptance-result.txt`; `RAW-WINDOWS.md`.

Retail erupt per trigger (vNkXcCVTYx2p8BZD#1, erupt / the previous tick of that plague on that target): Scourge Strike 1.00,
Vampiric Strike 1.75 (Infliction of Sorrow effect 5 = 75%), Putrefy explosion (Blightburst) 0.72-0.76; Blightfall consumes
(no strike at that time) 7.9 (Virulent) and 14.4 (Dread) ticks. After3: 1.00, 1.75, 0.72, 10.8 / 10.1.
