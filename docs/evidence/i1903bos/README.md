# Den of Nalorakk +22: damage a second at the three bosses, ours beside the logs

Ours: the 14 keys of set i1903zaz-set22; the reference: logs 24504698, 26218741, 27700909, 27915621.

- `commands.tsv`: the `mplus-compare` commands (audit, cooldowns, census, buffs, uses, idle, power) of each log and boss; `audit-md5.txt`: their audit outputs.
- `members-ranked.txt` (`split.py`): the damage missing over all keys by boss, group and member, split into fewer creatures struck at once and
  less damage at the same number of creatures.
- `abilities-by-creatures.txt` (`agg2.py`): the abilities behind the second part. `ab.py`: casts, hits and damage a hit of one member.
- `lunar-beam-log-hits.txt` (`beam.py`, the cached log pages) and `lunar-beam-struck.txt`: the area damage 414613 hits the beam's own target.
- `subtlety-finishers-dance.txt`: Subtlety's finishers hit as hard as the log's inside and outside Shadow Dance.
