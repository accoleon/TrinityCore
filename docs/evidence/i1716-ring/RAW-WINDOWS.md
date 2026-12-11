# Raw windows for i1716-ring

- `stacks/evidence-archive-20261211/docs/evidence/i1716-ring/bots-events-snapshot.sqlite` (md5 381300ed0ac565e05e1450269316c753):
  slice i1716c bot event log after the fourth pull. Encounter rows 1-4: Nek'zali pulls on the 26/24 yd rings and the
  40 yd Essence Rend carry (rosters suffixed b, c, d, e). `pull-compare.py <file> <row>` and `cast-moves.py <file> <row>`
  read it; the before rows (5, 6, 8) are in `../i1716-stand/RAW-WINDOWS.md`'s snapshot.
- `stacks/evidence-archive-20261211/docs/evidence/i1716-ring/Server.log` (md5 7943d250bd50c41644c44678d76bda89): the same
  boot's worldserver log: the `Latent Cultist ... circles the well at ...: N yd out` and `Essence Rend dispelled|expires`
  lines of every pull (instances i2-i5).

Files in this set: `retail-positions.{py,txt,json}` (Warcraft Logs positions of the reference and 9 ranked raid finder
kills), `the-venomous-abyss.guide` (the guide the migration is compiled from), `before-rows-5-6-8.txt`,
`pull{1..4}-compare.txt`, `pull{1..4}-ref.{txt,json}` (`telemetry encounter N --ref --players --stage nekzali.stage`),
`cast-moves-{before,after}.txt`.
