# Mirror Image, areas under an immunity, slow enders, staged gear and the boss's door

Readers are in `readers/`, their output in `tables/`, the scenes' stage files beside this file, the raw windows in `RAW-WINDOWS.md`.

| subject | result | proof |
|---|---|---|
| Mirror Image | three images, 15 s, plain strike 96.8 (logs 83 to 94), Refractive Images' delayed share 9.1 to 13.3 percent of the damage taken (logs 9.3 to 12.5) | `images-scene.txt`, `images-logs*.txt`, `refraction-logs.txt` |
| Mirror Image's use | pressed by the rotation about once a minute in the scenes, against 0.33 in the logs: not met | `images-scene.txt`, `images-when.txt` |
| Areas under an immunity | read from the code; no scene showed an unapplied aura being taken off: not seen | `exit-auras.txt`, `exit-effects.txt` |
| Slow enders | no barrier or Berserker Rage was cast while a slow stood: not seen | `scene-lines.log.zst` |
| Staged gear | the two causes repaired, not staged again; the remaining sheets differ in `stage-library` | `sheets-all.txt` |
| The boss's door | 36 logs show no member shut out: left as it is | `door-logs.txt` |

`exit-effects.txt` reads Anti-Magic Shell's rule only. It overstates `REAL` for a spell whose other difficulty rows leave out an effect of the
base row, since the core fills those in. An aura that also has a screen effect (260) at target 25 stays applied under the shell: Rotten Ground
1297701 did so in run 6.

The scenes ran with `Bot.Avoid.CombatHazards` 0, and with `Bot.Timeline.KickAssign` 0 from `scene2`'s second staging on, so press rates and deaths in them are not
those of a key. Run 7 ran a build with temporary log lines in `Unit::RemoveOwnedAura` and the two slow enders; they are in no commit.
