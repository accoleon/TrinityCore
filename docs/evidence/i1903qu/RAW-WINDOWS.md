# Raw windows

No raw window of this set. The readers read the telemetry of set i1903qf (run_id 2 of its database, cited in that set's own RAW-WINDOWS.md) as the
pickles its readers write, and need its `mj.py` (branch slice/i1903qf). `project.cpp` is compiled against the tree's `BotGatherProjection.h` by
`plib.py`. Work directory of the readers: `/tmp/qu`.

`guides/den-of-nalorakk.guide` is the root repository's guide with `den-of-nalorakk.guide.patch.txt` applied; `mkroute.py` writes it, `mkmig.py` takes
the rows of the route out of the compiler's two outputs.
