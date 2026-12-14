# item 1782 raw windows

Archived under `stacks/evidence-archive-2026-12-14/docs/evidence/i1782a/` (root repo), md5:

```
52146b12645b91940cbb3efa824de390  bots-events.sqlite
a4e2e09517db0c243459d5d7b790c0d9  Server.log
3d3d1de1709e5bda336dbcc3aacba19d  Server.log.2026-12-14_19-45-29
c4ebc473adc77bce6f51a4a6874c87b7  Server.log.2026-12-14_19-54-36
```

- `bots-events.sqlite`: the slice's event log over all three boots (sqlite `.backup` after the after-2 wave);
  `plan_share.py` and `windows.py` read it. Group.controller.plan / plan_pull / plan_actual / plan_end and the
  plan fields of Group.controller.order are in it.
- `Server.log.2026-12-14_19-45-29`: boot of bots tip af111e03bc6e = the before wave (raids a-e, encounters 1-5).
- `Server.log.2026-12-14_19-54-36`: boot of 78cf96a90b = after-1 (raids f-j and a, encounters 10-15).
- `Server.log`: boot of cc54c2cb33 = after-2 (raids k-o, encounters 16-20).
