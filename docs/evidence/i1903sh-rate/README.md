# Damage at the same number of creatures struck: the logged members' presses beside ours

Den of Nalorakk, +20, seconds 0 to 620. Logs 23320902, 24460440, 24953478. Ours before: the archive of i1903rs-keys; its keys sb, si, sj and sk are the comparison. The wave: `set.stage`, twelve keys, archive in `RAW-WINDOWS.md`.

The wave ran on 119c2231112f. The Shadow Dance row was changed after it (last section): no key has played that row.

## Causes, from the logs

- Secret Technique always goes out with the finisher Ancient Arts readies (69 of 69 in the three logs); ours in 152 of 207 (`aa.py`, `tables/ancient-arts.txt`). In the wave 263 of 274.
- Infernal Bolt 433891 has one charge for any harmful spell: the impact of the Hand of Gul'dan that granted it took it 0.7 s later. Log 11 gained and 11 cast; ours 7 to 10 gained, 3 to 7 cast. In the wave 38 gained, 36 cast.
- Missing in the core: Tyrant's Oblation 1276746 (8 percent haste while the Demonic Tyrant is out) and Wavecaller's Seastone 1295058 (Tidal Insight 1295057, up to six stacks and down again).
- Overflowing Energy 390218 counted Arcane Barrage's first target only; the log gains and loses it on every target (91 gains against 27).
- Power Infusion of the burst plan went to the priest itself; the logs cast it on a damage dealer.
- Avatar goes out 0.3 to 1.0 s before Colossus Smash in 13 of 15 logged uses.

## Result

- `tables/rate.txt` (`rate.py`): damage at the same number of creatures struck, weighted with the log's seconds. `tables/party.txt` (`party.py`): party damage a fight second (over 0.2 M). `tables/burstmix.txt` (`burstmix.py`): lost seconds against lost rate, in and out of the own major cooldown. `tables/deaths.txt` (`deaths.py`): empty, nobody died in the twelve keys.
- The stage check saw the 23320902 and 24953478 bots as staged before their keys; of the 24460440 parties the Warlock differed by Intellect (Tidal Insight runs), and the check's last reading came after their keys had started.

## The second Shadow Dance

The wave's row let a Shadow Dance without Secret Technique go only with more than 8 s of Shadow Blades left. Shadow Blades last 16 s and the first Dance 8 s, so it refused the second Dance the logs cast 8.2 to 11.1 s after the Blades (17 of 17). The row now asks for more than 4 s.

## Open

- Key wd's rogue stands at an Earthwhisper Tender outside the stack from second 50 to 62, on the way to a kick, with Shadow Blades up: 22 M in that window against 43 to 57 M in the other four keys. `BotBurstOrders::StaysAtPack` looks at presses that are due, not at a burst that runs.
- Arcanoweave Insight 1229746 comes more often in ours (0.74 to 0.86 of the time against 0.38 to 0.58).
- Seconds in which a member deals nothing at seven creatures and more while the gather closes on its stand.
