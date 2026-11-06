# Item 961 - 14222 Last Stand: rebels hold the near stalkers; organic phase watch

- `watcher-setup.test` / `watcher-far.test`: the GM-invisible client watcher (phase 179 via 14221 rewarded), parked
  at (-1633, 1433), 88 yd from the nearest stalker, to keep the cathedral cells updating.
- `stalker-scan.sh`: the client nameplate scan - abandoned: `issecretvalue(UnitHealth("nameplate1"))` is true.
- `creaturehp-scan.sh`: the server-side scan (`.debug creaturehp 654 -1619.57 1498.06 70 35627 41015`), 10 samples
  19 s apart. Before: 9 of 11 alive near stalkers dead between 09:04:47Z and 09:05:08Z, 5 alive in samples 2-6.
  After: 14/14 alive at 2404/2404 in all 10 samples, 7 in combat with a rebel.
- `acceptance.check`: the vplan rev 2 checks for the organic bot Vpwolf - 4 pass, 3 fail (the bot stopped at
  step 101, quest 14212, before 14221: item 959).
- Raw windows: `RAW-WINDOWS.md`.
