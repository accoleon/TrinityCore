# i1378d: the quests that unlock Prey

`chain.txt`: three level 90 bots (warrior, mage, hunter; `preyunlock-1378.stage`) run 95114 to 92177 side by side
(`run-chain.sh`, `run-chain-2.sh`). Status 0 none, 1 complete, 3 incomplete, 6 rewarded.

- Accept and turn-in go through `.preyprobe`, a command compiled into that run's build only: it sends the client's
  accept and choose-reward opcodes for the bot at the real NPC.
- Clicks go through `.bots open` (lock spell, else `GameObject::Use`).
- `chain.check` / `chain.check.out`: the database after `saveall`.

Estimates: the height of Image of Astalor 259865; the positions of the Coalescing Anguish and the Bloodsworn Cage
(the guide's points lie past the house floor in the vmaps); Gnarldin's level scaling; which click says which of
Astalor's lines. Not checked: what a client sees (visibility conditions, the lines, the delayed Anguish).

After that run 95114 became the breadcrumb of 92926 (`BreadcrumbForQuestId`) instead of its prerequisite: the guides
start the chain at 92926. The run's refusal of 92926 before 95114 is that earlier row; the build loads the new rows,
and the chain was not played again.
