# Raw windows

- `stacks/evidence-archive-2026-12-10/docs/evidence/i1716p/bots-events.sqlite` md5 a63a2f97a79ab4256615a330b0dc89b8: the slice's bot event log
  (Combat.damage.taken rows, encounter, encounter_aura) for encounters 1-5 on Nek'zali the Soulcoiler (3470) raid finder.
  Encounter 1 (roster b), 2 (roster c, wipe) and 3 (roster c) ran before the fix; 4 (roster d) and 5 (roster e) on the
  final code. Encounter 1 rows predate the mitigation fields (clean, armor, chances).
  Reproduce: `python3 docs/evidence/i1716p/perhit.py i1716p <encounter> /tmp/ret.json` against a slice holding this file,
  with `/tmp/ret.json` from `tools/wcl-ref/wcl-ref events 3470 --difficulty raid-finder --ability 1 --type damage --limit 0 --json`.
