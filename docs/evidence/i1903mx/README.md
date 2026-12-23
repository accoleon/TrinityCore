# Blood Death Knight against the logged tank

"Log" is the reference fight; "keys" are the archives of `docs/evidence/i1903mj`; "dummies" are `dummies.stage` at Cleave Training Dummies
225982, one (a, b) or eight (h, i). No party ran: whether the tank's damage in a key rises is not measured. The keys predate the corrections of
`docs/evidence/i1903mw`, which this branch is based on.

## Where the gap is

Damage in k/s, `tables/split.txt` and `tables/boss.txt`:

* About half of the gap at the bosses is other creatures: the logged tank fought trash beside them (108, 138 and 95 k/s on other targets at The
  Hoardmonger, Sentinel and Nalorakk; ours 0, 8 to 15 and 0). On the boss itself 112, 112 and 93 against 73-87, 74-92 and 71-83.
* Per hit over attack power and versatility (`log-readings.txt`, coef.py) the own strikes are 0.95 to 1.03. Death Strike was 0.85.
* About 8 % on every hit is versatility 1271545 (5 %, a consumable our party lacks) and attack power (5735 against 5961).
* The healing is no missing mechanic: the logged tank takes 284 k/s, ours 128 to 182.

## Corrected here

| what | log | before (keys) | after (dummies) |
|---|---|---|---|
| Boiling Point echo 1265982 spends a waiting 1265968 and leaves the next echo | 123 of 237 echoes do | never | chains: 21 and 17 of 50 and 49 strikes have one 3 s before and after |
| the echo gives Hemostasis and is repeated by the rune weapons | Hemostasis at 231 of 231 | neither | weapon / own Blood Boil hits .87 and .65 on eight (keys .55 on trash); Hemostasis not read |
| Dance of Midnight's weapon | one at a time | several | the new one replaces the last; read in the code, not counted apart |
| a rune weapon's Heart Strike | 228645 | 206930 | 228645 |
| Death Strike's 2nd and 3rd enemy | 60 % each | 60 %, 36 % | 57 to 62 % each |
| Vampiric Strike's own enemies | 2, 5 in Death and Decay | not read | 3 and 6 on the first build, 2 and 5 on the last |

Blood Boil at its charge cap waits until two or fewer Runes are ready, and an empowered one waits for a waiting echo (`250_blood.dsl`).
At the dummies Heart and Vampiric Strike are 24 to 26 a minute (log 23.6, keys about 19.5), Death Strike 14 to 18 (17.6, 14), but Blood Boil is still
8 to 11 (log 6 to 7, keys 11 to 12). There is no dummy window of the old rows, so how much of this is the rotation is not known.

Corrupted Blood 434574 is right: the log's unmitigated hit is 3.2 to 3.5 times 1.3125 of the owner's attack power (`readers/cb.py`), the core's share
3.0 with versatility about 3.3. The 32-35k at the dummies is attack power, not the factor.

## Open

* The Blood is Life's eruption was .68 of the log per hit in the keys, with 2.4 beasts a cast replacing each other. Not compared since.
* The logged beast's explosion, Rune Mastery, Visceral Strength and Arcanoweave Insight uptimes were not compared.
* The unit case `ChainUndo` was not built with the test binary; `rules-standalone.txt` checks the same function.
* Rune of Unleashed Fire 1286970 1.17, Venomfang 1306635 1.59 and 1306639 1.58 times the log per hit (gear effects).
