# Den of Nalorakk +22: the tank beside the marked places

Read from the recorded keys only; no key was played with this build.

| place | keys | cause | state |
|---|---|---|---|
| Nalorakk's pack | e, i | Loa Speaker Nanea is dead before the pull, so the chain is the committed pull alone and adds nobody: no gather was planned and the pack was fought where it stands, 160 yd short | changed: `BringsToPlace` |
| snow field | a, e, i, m | two Glacial Revenants (12195069, 12195070) come with the Frostfang 12195064; the draw ended at a chance of 0.34-0.46, the gather had been begun at 0.34-0.46 | changed: `StopsForJoined` |
| ridge | b | the same stop, 0.58 against 0.51 | changed: `StopsForJoined` |
| second gather | d | a patrol raises the chance from 0.41 to 1.0 | the stop stays |
| second gather | a, e, i, m | the stand moves 16-25 yd for the patrol 11000565 | radius 20 |
| valley | i, c, k | the capacity choice spends spare time to leave packs out, and the trimmed gather drops its place | unchanged, a design choice |

Files:

- `den-of-nalorakk-phases.txt`: the guide's phase lines to take, without the "Nalorakk's pack" lines of log-27700909 and log-27915621.
- `compile_dungeon_guide.txt`: `radius` in the `--phase` output.
- `mark-reach.txt`: per gather, when the recorded tank came inside the proposed mark, in seconds from the moment the phase stood. Negative: the
  mark lies on the way to the stand. `BotRoutePhase` counts a tank that still walks to a stand of its own only once it is near that stand too.
