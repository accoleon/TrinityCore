# Credits given by the world (item 2041)

`credits.stage` stages twelve bots: 39776 (two), 91874, 86837 and 90537 (a Zygor and a RestedXP row each), four controls.
`events.sh <bots-events.sqlite>` prints the tables of `wave1.txt` and `wave2.txt`.

- `wave2.txt`: the branch's own build on a fresh database. 91874, 86837 and 90537 are turned in by both of their bots
  with no `direct_credit`. The two bots at Naxa (99217) hold: she is uninteractible and immune in this branch's data.
- `wave1.txt`: the same with slice i2041m's data for 39776 (its button aura 195150, event 47246) and a cast of the button
  spell. Both bots press Call the Rivermane (195149), kill Naxa and leave the group. In this build half of the waits for a
  fire's script were skipped (`script_silent`); the next commit fixes that and wave 2 has none.
- `direct_credit` 86839 (both waves): Alonsus Faol 240240 has neither gossip nor script, so nothing in the world gives
  the objective "Speak with Alonsus Faol".
