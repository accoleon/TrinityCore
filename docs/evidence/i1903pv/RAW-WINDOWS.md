# Raw windows

The readers of our keys read the archive of the set `i1903no` (run_id 3) unpacked and the tables of `i1903ps`. `readers/ref.py` fetches the casts, heals, first damage page and deaths of the 30 logged runs with their positions; `rides2.py` and `summ.py` read them. `probe/area_probe.cpp` links libcommon and asks the vmaps for the world model under every recorded position; `terr.py` joins it with the grid areas and WMOAreaTable.

| path | md5 |
|---|---|
| /home/accoleon/wowmidnight-runtime/evidence/i1903no/bots-events.sqlite.zst | eddbaff3c757420caf3c5e38431da18c |
| /home/accoleon/wowmidnight-runtime/evidence/i1903pv/reference-events.json.zst | ec0ebc233f73e7efda2ddeb161f2613b |
| /home/accoleon/wowmidnight-runtime/evidence/i1903pv/area-probe-out.txt.zst | e70256ac4bcc81770cd76048c5febe8f |
