# item 954 raw windows

Archived under `stacks/evidence-archive-2026-11-12/docs/evidence/item954-dh-annihilation/` (times UTC,
Bots.log appender with the timestamp flag, `Appender.Bots=2,2,19` in the slice's worldserver.conf).

| file | md5 | boot / build | windows in it |
|---|---|---|---|
| baseline-Bots.log | 4a493d0b2821bb59d5ed9bc9d1523672 | bots tip ed3f229e44 | level 35 04:38:49-04:48:30, level 24 04:49:35-04:52:10 |
| baseline-bots-events.sqlite | 1566d5cc403913b1d7fb062458b48cac | same boot | `cast_unverified` events |
| after-Bots.log | 3f55e3d463453ad864cf9d61c6fe26fa | fix fc1cb431bd | level 35 04:53:39-05:02:02; level 24 05:02:19-05:11:49 (broken weapons, no Demon's Bite accepted) |
| after-bots-events.sqlite | 8f9a0ab67b74c709c23f1051007af10d | same boot | |
| after-boot2-Bots.log | def69ac088636c96dde881072d56358b | fix fc1cb431bd (restart) | level 24 05:13:26-05:17:32, level 35 05:17:50-05:22:46 |
| after-boot2-bots-events.sqlite | a2cb0d266123410084df17cd06c5a82b | same boot | |

Re-run a table: copy a `*-Bots.log` to `<dir>/Bots.log` and its sqlite to `<dir>/bots-events.sqlite`, then
`python3 count.py Elrond <dir> <from> <to>`.
