# timeline-1033 - item 1033 phase A (party enemy ability timeline core)

Slice slice-i1033, party Halsey (Protection 73), Korban (Discipline 256), Waylen (Frost), level 22, Shadowfang Keep map 33
pack at (-250, 2278, 75) and The Stockade map 34 (entrance 66, 2, -23). Events read from the slice's bots-events.sqlite
(Combat.timeline.*, Combat.heal.*, Combat.metrics.spellhit); the raw sqlite is not archived (the files here are the extracts).

- a1-bots-timeline-line.txt: `.bots timeline Halsey` during the SFK pull (Shadow Bolt 12739 cast bar + update_ic, Haunting Spirits 7057,
  melee streams, each member's projection). a1-drain-life-entry-events.txt: Combat.timeline.entry for Drain Life 91291 (cast_bar, periodic,
  4 hits over 4000 ms, estimate). Drain Life/Shadow Bolt are listed by the same fields; the SmartAI timer of Drain Life (3875 event 1) is NOT
  predicted (only 7057 appears as update_ic for 3875) - open.
- a2-*: Overheat 86633 per-cast learning, pairs by caster guid (Combat.heal.learn_cast vs Combat.metrics.spellhit):
  caster 145/Korban 649 vs 118+177+177+177 = 649; 146/Korban 649 vs 649; 146/Halsey 631 vs amounts 99+149+0+149 = 397 plus absorbed 234 = 631;
  147/Korban 649 vs 649; 147/Halsey 333 vs 99+0 + absorbed 234 = 333. The learned total counts the damage before absorbs.
  Drain Life 91291 (earlier build, ticks credited from the amount only): learned 1076 over 6 casts vs logged per-cast sums 1195/1195/1125/1125/1195.
- a3-a5-heal-terms.txt: Shadow Bolt 12739 percentages in Combat.heal.cast, per victim and halving, PeriodicCounting = 0 (p0) vs Bot.Timeline.Enable = 0 (off).
- a4-summary-events.txt: 11 Combat.timeline.summary, all within_cadence = true.
- a6-deadly-events.txt: 27 Combat.timeline.deadly, projection_pct -70.3 .. 8.99 (all < 10); healing_source none / healers 0 while Korban was out of range (map 0), measured after its heals.
