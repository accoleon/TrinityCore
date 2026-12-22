# i1903iv: raw files

| path | md5 | content |
|---|---|---|
| /home/accoleon/wowmidnight-runtime/evidence/i1903iv/bots-events-waves.sqlite.zst | 1db23b4a1272053cd0031310d5b3e41a | structured bot events of both waves: run_id 3 build b3cf4e4bed3, run_id 5 build 61ec827458a |
| /home/accoleon/wowmidnight-runtime/evidence/i1903iv/logs-waves.tar.zst | 66c7df1dfee77187deb3ac4f919d198d | Bots.log and Server.log of every boot, stage and carry logs |
| /home/accoleon/wowmidnight-runtime/evidence/i1903im/bots-events-party-run-7.sqlite.zst | b87d1379c98e3792f509fac6a842d445 | party run 7, read here (run_id 5) |

The archive names a guid once. The second wave's characters took the first wave's guids, so its `bot` rows show xe-xh and ye-yh for xa-xd and ya-yd of run_id 3; `readers/wave.py` maps them back.
Readers: unpack into `work/run7.sqlite` (linked as `work/raw/run7.sqlite`) and `work/raw/wave.sqlite` under /home/accoleon/wowmidnight-runtime/evidence/i1903iv/, run `streams.py`, then the others.
