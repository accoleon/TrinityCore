# The third gather and The Hoardmonger 241812 at +20

Seconds from the gather's first blow to the boss's death, and damage to other creatures in his first 150 s, against each party's own log.

- `tables/reasons.txt`: what stood between the gather and the boss in i1903mb and i1903nd, with its cost; `keys.txt`, `tl.txt`, `lo.txt` and `lo2.txt` are the rows behind it.
- `tables/before.txt`: the two sets before; `wave1-stopped.txt`, `wave2-result.txt`, `wave3-result.txt`: the three waves. Wave 3 is the committed code.
- `tables/spirit-split.txt`: waves 2 and 3 split by whether a patrol Spirit of Hunger 245855 fought the party in the window.
- `tables/wave2-both.txt`, `wave3-both.txt`: damage to the boss and to the rest in 20 s steps beside the log. `wave2-deaths.txt`, `wave3-deaths.txt`: the last hits before each death.
- `tables/calibration.txt`: projected chance of a death against fights with one. It holds no fight of a boss beside a summoner: such a bound of 0.20 wiped three of three parties.
- `set.stage`: the wave. A party line `pulls_done N` kills the pulls of its `keystone_route` up to number N once the key's clock runs and stands the party at the last one.
  Offerings start at zero there, so the parties gather them first, a Spirit of Hunger often beside them; a whole key gathers most of them on its way.
