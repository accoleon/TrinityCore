# i998-r3 raw windows

Logs of slice-i998 (Stormwind Stockade, dungeon 12, map 34), archived under
`stacks/evidence-archive-2026-11-13/docs/evidence/i998-r3/`. Times are UTC. Binary: the working tree of
`7b8ece099d` (banner `85729008c56f+`, built 20:43 with the metrics change uncommitted; the source has not
changed since), `Bot.Debug.CombatMetrics = 1`.

| file | md5 | window | tanks |
|---|---|---|---|
| Bots.r3-boot-2043.log | 37d67e2d30bf143707ad2bf3ab5cdf16 | 20:43:24-21:16:37 (`Bots.log.2026-11-13_21-15-34` + `Bots.log`) | Elrond (Vengeance) 20:45-21:05 and 21:07-21:16 (Party-0-1, Party-0-4); Halsey (Protection) 21:06-21:07 (Party-0-2, 60 s) |
| Server.r3-boot-2043.log | 277f03df7c77e3772339fc7bdb4be4f7 | boot 20:43 to 21:16 | - |

Reads over `Bots.r3-boot-2043.log`: `metrics-read.txt` (`metrics_read.py Elrond Halsey`: v1 threat per point
of damage, v2 taunt windows, v3 holds and tank-held rows), `oscillation.txt` (the item's oscillation read),
`tank-read.txt` (`../i998-r2/tank_read.py`: casts, refusals, taunts). `acceptance.check` passes 9/9 on this boot.
`weapon-type.md` is the `SPELL_FAILED_EQUIPPED_ITEM_CLASS` trace.
