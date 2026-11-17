# timeline-1033-c - item 1033 phase C (the consumers of the survival projection)

Slice `slice-i1033`. Party: Halsey (Protection Warrior 73), Korban (Discipline 256, level 22), Waylen (Frost Mage), Phillip (Assassination Rogue),
native strategy; Elwynn Forest spot (-9494 79 56.8), the staging scripts here (`stage.sh`, `stage3.sh`, `stage5.sh`, `setkeys.sh`) use only the
task's staging lines. Events are in the slice's `bots-events.sqlite` (raw copy: `RAW-WINDOWS.md`); extracts: `phase-c-events.tsv`, `gate-events.tsv`;
`ev.sh N` lists the last N seconds. `root-repo.patch` = the DSL + vocabulary + `docs/bot-events.md` diff for the root repo (applies with `git apply`);
the compiled rows are the migration `2026_11_16_06_characters_bot_rotation_timeline_consumers.sql` (state RELEASED in `updates`).

Results (acceptance details in the report):
- C1: Pain Suppression 33206 on Halsey from rotation line 63 (the new external row) before the hit: `Combat.timeline.external` driver Shadow Bolt 12739
  (by_ability true, 21.4% of max health), before_lowest 4.1% -> after_lowest 12.7% (claim 40%, after_deadly false), then `external_release` (hit_landed),
  `followup`. Halsey does not know a wall at level 22 (its `self_deadly` rows are never evaluated), so its defensive row is not reached.
- C2: the assigned cast reads `kicked_entries 1, deadly false, deadly_if_no_kick true` (gate-events.tsv); the external that follows is for the next predicted
  Shadow Bolt (update_ic), which has no assignment (the kicker's interrupt is spent).
- C3: 0 externals on melee-driven deadly (gate 161 `deadly_by_ability` false in every read); the emergency rows are unchanged.
- C5/C4/C6 (Holy): see the report.

Follow-up (fix before landing): the six native healer external rows (256 33206, 257 47788, 105 102342, 270 116849, 1468 357170, 65 6940) drop
`and not external_claimed`; the `deadly` element already walks every standing claim. Migration regenerated in place (updates hash 591784E1...), `c1-rerun-events.tsv` =
the C1 re-run (Pain Suppression line 63 at the staged Shadow Bolt, before the hit).
