The recorded pulls are the telemetry databases of three earlier sets (read-only), kept under /home/accoleon/.claude-personal/jobs/25936b7b/tmp:

| file | run_id | md5 |
|---|---|---|
| qf.sqlite | 2 | 8b8dcd27557dd5b65a6a0a1d691a9295 |
| po.sqlite | 2 | 9e959ca6b6889584cf56b8bf73db11f5 |
| no.sqlite | 3 | 192970a772335af76edf16cf09e53202 |

readers/load.py and ext.py cut the +24 Hoardmonger pulls out of them, table.py writes tables/bellow-members.txt (the 18 counted deaths marked *), replay_in.py
tables/replay-in.txt, and replay.sh TREE replay-in.txt OUTDIR OLDREV the two replays.
