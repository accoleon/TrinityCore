# Raw windows

Fourteen keys +21 each, seconds 0 to 480, in `/home/accoleon/wowmidnight-runtime/evidence/i1903zw`: `first` is build ef86719cfd6 (`zw1` in the tables), `final` is build 24d41319b47 (`zw2`).

    c9686a474f04b9144c4822a3ff2b990e  first/bots-events.sqlite.zst
    0a716689448539922ac061477e2dccc0  first/Bots.log.zst
    7a8207695ee605b0705996e32fbb42b2  first/DBErrors.log.zst
    cfa11407a0c8d5ba8ec784061f6bf5a2  first/Server.log.zst
    8b434ca3510a14593614fb5d9ed826cc  final/bots-events.sqlite.zst
    ca5a7138c7e05f3d1d10398edaf2f904  final/Bots.log.zst
    80289c0b61f835603704b22461c4a69b  final/DBErrors.log.zst
    19e92f4f1e8e2ba8361d376b49c250f9  final/Server.log.zst

The sets beside them: `yx` = `i1903yx-work/set`, `zs` = `evidence/i1903zs` (10 keys), `zv` = `evidence/i1903zv-set` (build b15e9ed9daa, whole keys read to second 480).
The tables come from `sql/`: `prep.sql` with the run id of the archive, then `st.sql`, `cl.sql`, `cd.sql`, `sum.sql` in that order; `var.sql` and `cause.sql` after `st.sql`.
