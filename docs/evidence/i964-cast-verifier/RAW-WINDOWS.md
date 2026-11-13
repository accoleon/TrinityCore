# Raw windows (item 964)

- `stacks/evidence-archive-2026-11-12/docs/evidence/i964-cast-verifier/bots-verifier-window.log` md5 `a62283579bc559eeb6c1e26b657c480b` -
  slice-i964 Bots.log since boot of d8266ce788, lines matching `spell (100|56641) |Hvhunb' attacking|Wvwarb' attacking|cast_unverified`.
- Telemetry: `SELECT COUNT(*) FROM event WHERE type='cast_unverified'` on the slice's bots-events.sqlite = 0.
- Acceptance: `tools/observe/observe slice-i964 check --since-boot docs/evidence/i964-cast-verifier/acceptance.check`.
