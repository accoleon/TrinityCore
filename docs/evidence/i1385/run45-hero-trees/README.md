# Run 45: default builds from the Nek'zali raid finder reference players

`hero_census.py <out> 3470 3 Class:Spec:specId:oldExport ...` takes 3 ranking pages (100 players each) per spec of encounter 3470, difficulty 1,
metric dps, reads each ranked fight's `playerDetails` talent tree, encodes it as the client loadout export string and groups identical strings
(largest group, a tie to the higher median dps). `census-<spec>.json` holds each spec's sample size, top 5 groups (count, median dps, string),
the pick and the nodes changed against the old default. `write_migration.py` writes `sql/updates/characters/master/2026_12_09_18_*`.

| spec | sampled | distinct | pick (players, median dps) | hero tree old -> new | nodes changed |
|---|---|---|---|---|---|
| Affliction 265 | 297 | 216 | 26, 134192 | Soul Harvester -> Soul Harvester | 0 (old build is the most common) |
| Protection 73 | 295 | 231 | 13, 75673 | compiled row (Colossus) -> Mountain Thane | new named row |
| Windwalker 269 | 297 | 201 | 15, 144421 | Shado-Pan -> Shado-Pan | 16 |
| Discipline 256 | 299 | 225 | 22, 97272 | Voidweaver -> Voidweaver | 0 |

Next groups: Affliction 22 players Hellcaller median 154792, 6 Hellcaller 165062; Windwalker 13 Conduit of the Celestials 180811, 8 Conduit 222261;
Discipline 16 Voidweaver 92203, 7 Oracle 90022, 5 Oracle 114164.

Dummy windows (180 s from the first hit): `dummy-before.txt` (`dummy.stage`), `dummy-after-prot.txt` (`after-prot.stage`), `dummy-after-ww.txt` (`after-ww.stage`);
`dummy-after-prot-noproc.txt` is the warrior before the Lightning Strikes proc row got Chance 100.
