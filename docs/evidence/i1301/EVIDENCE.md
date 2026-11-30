# Item 1301: cut teleport loop onto an anchor in an unmeshed pit (Den of Nalorakk)

Slice slice-i1301, 15 level-90 bots (`create9.sh`, `level9.sh`, `gear9.sh`, `parties9.sh`: 3 Protection Warrior, 3 Holy
Paladin, 9 Frost Mage), slice bots.conf `Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 3051`,
`Bot.Dungeon.PartiesPerDungeon = 3`; a round ends with `QueueWithoutPlayer = 0` + `reload config`; `stage.check` is
the clean-state gate. Tallies: `cut-tally.py`; raw windows: `RAW-WINDOWS.md`.

## Staged (`stage-pit.py`: once a finder party's tank writes an out-of-combat `Group.lead.regroup`, the tank is placed
at the pit floor (4237.6, -5546.6, 46.6) and its four members at (4240.5, -5546.7, 58.5))

- pass 1 (31a9642707, tanks placed at the hover point 59.4 while in combat - not a clean case): Cotankb fell and was
  recovered `kind=below` after 24.8 s; Cotanka and Cotankc walked off the deck (no fall to the floor).
- pass 2 (31a9642707): party 1 4/4 `mode=hold reason=anchor_off_mesh`, tank `kind=below` 65 s after placement.
  Party 3's tank dropped (floor_exit `drop`) to a pit island (4218.8, -5567.5, 49.2) and was recovered `kind=above`
  onto a floor 49 yd below (z 0.1): the probe's first-box hit. Fixed in c7ef0e72fb (closest poly in 3D).
- pass 3 (c7ef0e72fb): `staged-tally.txt` - 3/3 tanks `kind=below method=nearest_poly` to (4240.5, -5546.7, 58.8),
  0 cut teleports, party 4's four `mode=hold reason=anchor_off_mesh` while the tank was in the pit.

## Organic (c7ef0e72fb): `organic-tally.txt` - finder parties 5, 6, 7 from step 0, all `Group.run.end ended_by=finished`;
0 cut teleports, 0 repeats under 5 yd within 30 s, 0 holds, 0 `Travel.steer.fall`.
