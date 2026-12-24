# Blood Death Knight and Holy Paladin while a gather stands

Eight +24 keys a set, played to 300 s; reference log 26968381. Archives: `RAW-WINDOWS.md`. The readers in `readers/` expect the unpacked archives as
`/tmp/ck/<set>/be.sqlite` (a15 to a18: the sets i1903lq15 to i1903lq18; w1, w2: this slice).

| file | what |
|---|---|
| `split-before.txt`, `split-after.txt` | damage of the first 30 s by ability: hits, casts, size of a hit, critical share, log against ours |
| `cmp.a18.txt`, `surv.a18.txt` | per key: damage of both gathers, casts, survival, healing; i1903lq18 against w1 + w2, with a permutation chance |
| `cmp.pool.txt`, `surv.pool.txt` | the same against i1903lq15 to i1903lq18 |
| `log-windows.txt` | the log's damage and casts over the same windows |
| `procs.txt` | Divine Purpose and Rune Mastery: chance by casts since the last proc, and by ability |
| `essence.txt` | when Essence of the Blood Queen falls off |
| `arrival.txt` | yards of each member from the tank around the stand |
| `gather2-blood.txt` | the second gather of the Blood Death Knight, before and after |

i1903lq18 has one commit this slice lacks (ac25513c4f2, the party runs with its tank while a gather is drawn); i1903lq15 to 17 lack cef9283baf4, which this
slice has. No set differs from w1 and w2 by this slice's changes alone. w1 was built without the Avenging Wrath reach condition, w2 with it. Rune
Mastery's roll on casts a buff makes free is in neither.
