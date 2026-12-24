# Four specs of the logged Guardian parties in the first gather of Den of Nalorakk

Damage of Frost, Retribution, Subtlety and Havoc over 35-70 s and 0-100 s of the key beside each spec's own log.

- `damage-before.txt`, `damage-wave1.txt`, `damage-wave2.txt`, `damage-after.txt`: log, then each key (millions, ratio), 35-70 s then 0-100 s
- `abilities-<spec>-<log>-{before,after}.txt`: hits, mean hit and total per ability over 35-70 s, largest difference first
- `gather-and-deaths-{before,after}.txt`: last damage on the first Spirit of Hunger 245855 and on the first gather, deaths to 150 s
- `align-<log>-<party>.md`: `mplus-compare align` of the last wave
- `dungeon-target-swaps.txt`: target changes per member over 35-70 s of the last wave
- `script-rows.check`: `observe <slice> check --since-boot` over the script rows; `tidy.txt`: the clang-tidy gate

Wave 1 plays one key per log and carries two faults its Frost figures rest on: Cryogenic Chamber gathered casts instead of hits (48.4 M
against 3.4 M in the log over 0-100 s), and the class set's Freezing Tempest stacked on every spell (82 stacks against 32). Wave 2 is
without them; its Exterminate still lacks its script row on Frostscythe. The last wave has all of it. One key against another of the same
build differs by up to 0.4 of the log.
