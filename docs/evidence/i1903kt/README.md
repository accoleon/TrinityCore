# i1903kt: the Blood Death Knight and the Holy Paladin of nMqTCFLx9XH31vG6#14

Base e55552ce9ad9. The two loadouts are staged with `stage-library from-report nMqTCFLx9XH31vG6 --fight 14`; names are generated.

- `effects-deathknight-blood.txt`, `effects-paladin-holy.txt`: every talent, hero talent, passive, set, trinket and enchant with its verdict. "has a script"
  means a script was there before this run and was not measured again. "script read" in a corrected row means no separate measurement.
- `keys-before.txt`: the first 170 s of the six +20 keys of i1903ks (run_id 4). `keys-after.txt`: three +20 keys on this branch.
  The two differ in more than the branch: i1903ks ran with `Bot.Dungeon.GatherMaxCreatures` 10 and `GatherLearn` 0, this slice with 0 and 1, so the
  after keys gather 17 creatures and area damage grows with them. Three keys, one window each.
- `dummies-after.txt`: hit and heal sizes on five dummies against the log. The staged Paladin's unchanged spells hit for 0.82-0.90 of the log's.
  The dummies hit for about 400, so its absorb medians say nothing about shield sizes.
- `tank-rows-ab.txt`: the tank's rows before and after on one build, both windows 118 s after staging (299.6k and 352.0k a second). Taken
  before the Anti-Magic Shell, Lichborne, Death Pact and gather rows, which only the keys cover.
- `root-in-dungeon.txt`: Glacial Tomb 1241464 and Pulverize 1240280 cast at the tank and at the Warrior inside the dungeon: Blessing of
  Freedom ended both roots and neither took Pulverize. Wraith Walk was staged outside only (Encasing Webs 4962): cast 2.0 s before the
  strike; the tank stayed in it, as members without a root did there (it takes about 6 % of their health).

Readers are in `readers/`; raw files in `RAW-WINDOWS.md`.
