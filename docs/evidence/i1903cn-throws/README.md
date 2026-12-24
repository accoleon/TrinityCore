# Hits at random members: the size a member is planned for, and its own answer (item 1903)

One wave of eight +24 parties at The Hoardmonger (48 channels of Spoiled Supplies 1234233, throws 1234734) against the full keys of
i1903lq15 to i1903lq18 (232 channels). Staged: `set24x8.stage`, then `atboss.stage` once every keystone runs. `.bots atboss` gives full
health and mana and ready cooldowns; the full keys arrive with theirs partly spent, so kill time, mana, potions and deaths are not like for like.

- `base.txt`, `w1.txt`: channels by throws, sizes, members under the size of a throw with a volley to come (`readers/expo2.py`, `run1.py`).
- `size.txt`: the projected random hit against the health the next throw took, per member (`cal.py`).
- `answers.txt`: every `throw_answer` row of the wave with the defensives' last use and the potion's (`none.py`).
- `kills.txt`, `mana.txt`: kill times, results, the healer's mana at the kill.
- The readers name `/tmp/i1903cn/<set>.sqlite`: the archives unpacked, `sup*.txt` the "event Spoiled Supplies" lines of their Server.log.
