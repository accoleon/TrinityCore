# i1052-unholy-dk raw windows

Raw files live in the evidence archive, not in the tree:

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-2026-11-16/docs/evidence/i1052-unholy-dk/Server.log` | `2eaa17ac477860c0b7417d480ad01af8` | slice i1052 Server.log of the boot running d0d2276429 (`spell_dk_` load errors, `Raise Dead:` / `Lesser Ghoul:` lines of logger `spells.dk` at debug) |
| `stacks/evidence-archive-2026-11-16/docs/evidence/i1052-unholy-dk/telemetry-timeline-run11.log` | `8da1d4466f51e7f71ec2413a0dd3b411` | `tools/telemetry/telemetry i1052 timeline Unholytest --limit 0 --since "2026-11-16 20:25:30"` (bot events of that boot, run 11) |

Accepted rotation casts by spell (run 11, `Bot.Rotation.Debug = 1`), read from the slice's `bots-events.sqlite`:

```
SELECT json_extract(e.payload,'$.spell') AS spell, COUNT(*) AS n FROM event e JOIN bot b ON b.guid=e.guid
WHERE b.name='Unholytest' AND e.run_id=11 AND e.subsystem='Combat' AND e.feature='rotation' AND e.type='cast'
  AND json_extract(e.payload,'$.what')='cast' GROUP BY spell ORDER BY n DESC
```
