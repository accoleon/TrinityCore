# Brewmaster brews, Elevated Stagger and the Restoration Shaman's trinket, against four logged Brewmasters

- `survival.txt`, `healing.txt`, `census.txt`, `kills.txt`, `tank-gather.txt`: `tools/mplus-compare/mplus-compare <name> --ref 26218741
  --ours i1903zar-set22/bots-events.sqlite.zst --level 22 --party ab,af,aj,an --window 0-170`, before the change. `survival` leaves out
  the absorbs taken off our Stagger ticks and so shows our shields too small; `healing` counts them.
- `brew-charges.txt`: brews the logged player casts with no charge left in a simulated recharge (count/seconds missing), for readings of Anvil
  and Stave 386937's "additional recent attacker". Recharges are the client data's 20 s (Purifying Brew, hasted) and 90 s (Celestial Infusion):
  none of the four builds holds Light Brewing 325093. `pow5` compounds the 50 percent cut (the tooltip), `recip` adds it to a divisor, `flat1`
  cuts nothing and so shows what the simulation itself leaves unexplained. `all-swings` counts the attackers that swung in the last N seconds,
  `avoided-only` those whose swing was avoided. The core counted every attacker: `all-swings` at 3 to 5 s. PB = Purifying Brew, CI = Celestial
  Infusion, BOB = Black Ox Brew, FB = Fortifying Brew (its 330 s is not explained by any reading).
- `elevated-stagger.txt`: Purifying Brews cast at Elevated Stagger 1260619 by the threshold on the pool against its 5 s average, with and
  without the brew ending the aura. Logged: 130/185, 157/219, 148/219, 80/107 in the order of the file.
- `readers/`: the scripts behind the last two, on the cached Warcraft Logs events (`dump.py` writes their input).
