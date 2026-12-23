# Murder Row: Harbored Secrets - dockmaster gossip fight

- `dockmaster.stage`: two solo level 81 bots at the harbor, guide step 97. Run 2 stages it with `--suffix b`.
- `events.tsv`: bot event rows (id, UTC time, bot, event, x, y, z, payload) quoted from the archive in `RAW-WINDOWS.md`.

## Run 1 (Tarelin on content tuning 3313, a fixed level 90)

Tarelin had 707411 HP against level 81 bots with 65660 HP and killed both (1581, 1582). After the first kill he went
back to friendly with his gossip option: the second bot picked it on the same creature guid (1682). The dead bot's
kill step met a friendly Tarelin and failed with `interaction_no_credit` (1591, 1592).

## Run 2 (content tuning 3085, the quest's own)

Both bots picked option 134044, were credited 245289, killed Tarelin, looted item 244547 and turned the quest in.
The second bot waited for the respawn (2979) and picked the option on the new creature (2981). No `mechanic_skip`
names objective 462005. `mechanic_skip` still credits objective 462004 (meet Belath), which has no credit source.
