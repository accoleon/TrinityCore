# The Hoardmonger: Spoiled Supplies throws and Toxic Spores against the bots

Eight keys of the event database run_id 2 (`po`), ten pulls at +24 of run_id 3 (`no`), eight logged +24 kills.
The files are the output of the readers of the same name in `readers/` (they load the pickles named in `RAW-WINDOWS.md`).

| file | what |
|---|---|
| `ours.txt`, `three.txt` | throws per set, their targets, damage and timing; three throws on one member |
| `kb.txt` | every killing blow of both abilities, the damage and deaths before it |
| `death8.txt` | the defensives used before each, and the soak orders of the eight seconds before it |
| `hold.txt` | the healer's cures of Toxic Spores while the throws land, the time left to the last throw |
| `touch.txt`, `soakord.txt` | when each role steps on the mushrooms, and when it is ordered to, after the Supplies |
| `circles.txt` | the mushrooms ordered per set |
| `offline-tests.txt` | the offline suite on the committed tree |
