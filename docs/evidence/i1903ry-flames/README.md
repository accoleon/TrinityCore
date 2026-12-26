# Loa Speaker Nanea: the strikes of the Volatile Totems in the timeline

One wave of fourteen parties (ten of the log groups at +20, four of `blood` at +21) on da6a986589ae, from the last gather before her (`set.stage`).
`tables/check.txt` (`readers/check.py`) has every number below; `tables/check-i1903rp.txt` is the same reader on the wave of i1903rp, which was played at
+21 by all parties and is no like for like comparison.

| | asked | wave |
|---|---|---|
| first tries won / without a death | 14 / 13 | 14 / 13 |
| strikes of 20 percent and more reported 1.5 s or longer before | 0.75 | 0.97 (492 of 507) |
| presses a specialization against the logs | 0.75 to 1.33 | outside for seven of nine with a log: see below |
| damage before reductions against the logs | 0.75 to 1.33 | not decided: see below |

## What the logs do (`tables/logs/`, `tables/logs-defensives.txt`)

- The first strike of three totems lands 2.5 s after their summon and 5.5 s after its cast begins. Aura Mastery goes out 4.7 s before it (24953478, second summon) or 0.8 s
  (24460440, first), Die by the Sword 1.8 to 3.2 s before it, Astral Shift 2.6 to 3.7 s, Feint 0.3 to 4.0 s before a strike or an Earthquake; Cloak of Shadows after a
  strike. A cooldown is used for one summon and is not ready for the next.
- Members stand at full health at the start of nearly every strike and Earthquake. The two that carry an Earthquake stand 7 to 62 yd apart; none is struck twice.

## Causes and changes

- No entry of the timeline stood for a creature that strikes by its own periodic aura, nor for a circle that a cast leaves at the members its script marked. The value
  rule, the party rows of the group cooldowns and the healer's orders read only the timeline. Both are entries now.
- A burning creature strikes until it is dead by its loss of health, else by the damage ordered on it. The summon's cast itself is not read: no data links it to the totems.
- Aura Mastery was cast in her fights before: in three of the ten paladin fights of i1903rp. The older reader looks at `rotation/cast` rows alone, and Aura Mastery by order has
  none. In this wave it went out in three fights of twelve; in nine it was spent 30 to 73 s before her, in the last gather, and was on cooldown. Not changed.
- Two Earthquakes on one member (i1903rp party 9, 252 s): the search for the floor of the bearer's spot began at its own lower height and ended 40 yd under the room, so the walk
  led away. 11 of 758 such walks before, 0 of 1093 now; 84 landings, none twice on one member.
- `StrikesBurnerOn` read the time run of the aura's period as the time left.

## What is left

- The one death: party 3, 257.7 s, the Arms Warrior by Earthquake (52 percent at 52 percent health). Seven totem strikes in the 7 s before; its health went 100, 22, 52, 34, 52 percent. Die by the Sword was on
  cooldown (pressed 41 s before) and Blessing of Sacrifice too (cast at 249 s). Impending Victory was ready: `burner_first` weighs the totems' next strike alone, not the Earthquake known
  2.9 s before.
- Presses a 100 s, wave over logs: Arms 1.14, Demonology 1.18; Enhancement 0.72, Subtlety 1.41, Holy Paladin 1.48, Arcane 1.83, Guardian 2.01, Holy Priest 3.24, Brewmaster 0 of 0.35.
  Blood and Elemental have no log here.
- `original` in the telemetry holds the member's standing reductions, so its median (0.58 of the logs for Volatile Flames, 0.68 for Earthquake) is no strike before reductions. Its upper tenth
  is 225 k against 278 k and 523 k against 632 k (0.81 and 0.83). No damage of hers was changed here.
