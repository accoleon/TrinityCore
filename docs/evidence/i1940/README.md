# Item 1940: South Hold signets from gossip hello

Stage: `south-hold.stage` (two bots, guids 95 Holdone and 96 Holdtwo, on the `collect` row, step_order 91).

- `guide-events.txt`: step open/done, talk rows, objective counts and turn-in of both bots (UTC).
- `dberrors-lines.txt`: the lines of DBErrors.log naming the two creatures: SmartAI load advisories that a
  kill-credit or create-item spell exists; the rows load and run.
- Both bots reach 427551 and 427555 8/8 (225 s and 246 s) and turn the quest in. 16 clicks on 187516, none on 187518
  (its spawns are over 40 yd from the row's point).
- While no body within 40 yd of the point is alive, the `collect` row walks to other 187516 spawns (the item's loot
  source hunt) up to about 100 yd from the point, then returns.
