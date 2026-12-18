# Raw windows (item 1811)

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1811/bots-events.sqlite.zst` | 8743dcb1db1641f75aa13a2bc01f6179 | slice i1811 event log, final copy: the before window (1797571550825..1797571733273 ms, no spell_proc row), the after window (1797571777463..1797571960033, row applied) and the Fade window at the Dornogal Dungeoneer's Training Dummy (1797572440000..1797572606681); `dps.sql` reads it |
| `$RUNTIME_ROOT/evidence/i1811/Server-fix-boot.log.zst` | 2c1085a8f35ab4d498b8aaa469d195c1 | Server.log of the boot with the row applied (`Logger.spells.aura.effect=1`): 0 `Triggering spell 1250385` lines in the after dummy window, 2 for the 2 Fade casts |
