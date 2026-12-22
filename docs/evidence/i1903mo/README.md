# A creature in combat with the party that nobody fights

Code work: no party ran on the corrections, one build compiled and booted. Before: 16 archives of Den of Nalorakk parties, builds older than this branch.

The case: archive i1903ky run_id 3, party `oa` (+24), Spirit of Hunger spawn 11000504. After a wipe the tank opened on it from 45.6 yd
(`Combat.rotation.engage`, its health 100%), two Starvation Effigies of the lost fight attacked, and the pull was let go 1.8 s later (`engaged_elsewhere`).
No hit on it or by it is recorded for 492 s, until another pull met it 84 yd from where the
party had first engaged it; the `hold_spot` row shows it walking with no victim.

- `silent.txt`: creatures named by target orders, `engage` or `engaged` rows over more than 60 s with no hit given or taken (`readers/silent.py`). `named_by` counts
  those rows. The archives hold no combat state: a creature that a wipe sent home and that was opened on later is in the list too.
- `loops.txt`: the assist's pick and drop rows of the same creature within 1 s, and the rows left when both rules answer alike (`readers/loops.py`):
  a replay of the rows, not of the fight.
- `unit-tests.txt`: `BotAssistRules.cpp` with the small stand-in for Catch2 of i1903mk; the full suite was not run.

The log nMqTCFLx9XH31vG6#14 is not among the stored references of encounter 12825, and a log has no row for a creature that does nothing. In the stored
reference Rq8vjW6TXLaMwYPA#1 the Spirits of Hunger cast from the pull on, Starvation Effigy every 25-26 s within a pull.

Raw and work files: `/home/accoleon/wowmidnight-runtime/evidence/i1903mo/work/` (`build1.log` the failed first build, `build2.log`, `spirit-log.txt`, `silent.tsv`).
