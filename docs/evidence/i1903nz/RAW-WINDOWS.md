# i1903nz raw windows

Under `/home/accoleon/wowmidnight-runtime/evidence/i1903nz/`.

| file | md5 | content |
|---|---|---|
| `bots-events-i1903nz.sqlite.zst` | 2e3e54cb57b8e97619245924749cea1f | the slice's own events: three single summoned creatures |
| `offline-tests.txt` | ab2bac577db91451a2aba641db08555c | the unit test run |
| `dev-loop.txt` | 07814c0bd1b384c744042bdc5385f575 | the last build and boot |
| `work/retail.json` | 7f20f431957b85107299bd271e2f2cac | 61 stored retail runs, extract_retail.py |
| `work/more.json` | b7b8ad93aa8ddd7741afdfec5c57baf2 | their players, enemy heals and buffs, extract_more.py |
| `work/ours.json` | eaf6893cc8fb8d84968601f9e0aab948 | the 8 keys, i1903ja/readers/extract_ours.py |
| `work/spawns.tsv` | 523b36497062e5cbcaf2453d38632049 | the map's spawns |
| `work/pairs.json` | a76a17ae4fc9f51b34a9fe600726c396 | spawns fought together in the logs, pairs.py |

The 8 keys (run_id 3) are `/home/accoleon/wowmidnight-runtime/evidence/i1903no/bots-events.sqlite.zst`, md5 eddbaff3c757420caf3c5e38431da18c;
the readers open it unpacked as `work/no.sqlite`.
