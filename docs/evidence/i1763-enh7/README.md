# i1763-enh7: Enhancement totemic defects against the retail player (YrXcwT3CxzbGtPQg#1)

Slice i1763e7. Builds: 0fd020ddcb (Totemic Rebound proc flags, Amplification Core, Feral Spirit 469314; encounters 1, 2,
raids a/b), 7e48b37d45 (+ Storm Unleashed Crash Lightning resets, Ride the Lightning; encounters 3, 4, raids c/d).
Raids staged from `docs/reference/wcl/3470-raid-finder-nekzali.stage`, suffixes 25 s apart; `teardown-ab.stage` deleted
raids a/b before the restart. Raw windows: RAW-WINDOWS.md.

Causes found (client data / Warcraft Logs):
- Totemic Rebound 445025: the spell_proc row limited the proc to Lightning Bolt/Chain Lightning/Elemental Blast. Retail
  stacks of 458269 follow Lava Lash, Stormstrike and Splitstream with no Lightning Bolt (`retail-enh-totemic-rebound.json`
  of i1763-enh6, timeline against the casts), as the client data's proc flags 0x11010 allow. Now the client flags.
- Amplification Core 445029: no script. Retail 456369 is up 36961-62655, 101373-126725 (the totems' lifetime).
- Feral Spirit 469314: no script. Retail summons 469322 + Molten Weapon 224125 at each Sundering, 469332 + Crackling
  Surge 224127 at each Doom Winds, 8 s each (`retail-summons.json`, `retail-buff-224125/224127.json`).
- Storm Unleashed 1262713: no source of 1262830 (2% per Maelstrom Weapon stack spent; the next Crash Lightning ignores
  its charge cooldown). Retail: 5 buffs, each consumed by the next Crash Lightning (`retail-buff-1262830.json`).
- Ride the Lightning 289874: no script; retail Chain Lightning 211094 6.5 k/s, 68 hits. Its hits are flat (12.6-14.1 k),
  so the Maelstrom Weapon modifier 187881 that its class mask matches is undone.

Files:
- `stacknorm.py` -> `retail-stacknorm.txt`: retail Surging Bolt/Tremor per AP divided by the Totemic Rebound multiplier.
- `clnorm.py` -> `retail-crash-lightning-per-application.txt`: retail discharge per AP per weapon application count.
- `ours-stacknorm.py` -> `before-ours-stacknorm.txt` (i1763-enh6 after window), `mid-ours-stacknorm.txt`, `after-ours-stacknorm.txt`.
- `ours-perap.py` (from i1763-enh6) -> `mid-ours-perap.txt`, `after-ours-perap.txt`.
- `spellmix-vs-retail.py`: per-ability k/s of one bot against the retail player (`*-encounter-N-<bot>.json` inputs).
- `modmatch.py` + `talents.txt`: the bot's talent damage modifiers that match each spell, from client data.
- `wclbuffid.py` (and i1763-enh6's `wclres.py`, `wclcast.py`, `wclbuff.py`): the Warcraft Logs queries.
- `mid-encounter-{1,2}-ref.*`, `after-encounter-{3,4}-ref.*`: `telemetry i1763e7 encounter N --ref [--json]`.
