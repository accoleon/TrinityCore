# Run 22 raw windows

Archived under `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run22-damage-modifiers/` (slice i1385ae, the
boot of binary df01189567 that ran the after-fix dummy window and both wing 4 raid finder attempts).

| file | md5 | what |
|---|---|---|
| `Server.log.gz` | a75841b85dd392bbce0f374cfbb055d9 | the fix boot's Server.log: the hotfixes updater line for `2026_12_09_01_hotfixes_stale_class_spell_effect_hotfixes.sql` and the four `BotEncounterReport: encounter N ... closed kill` lines |
| `Bots.log.gz` | f4b9479bddee3ab205cd4f077d5b59b4 | the fix boot's Bots.log (both attempts) |
| `bots-events.sqlite` | c0bac96a4eeae17c65dfd98ba7345fdf | `sqlite3 .backup` of the slice event log: the `spellhit` rows of the before (id <= 22011) and after dummy windows (`dummy-hits-before.txt`), encounters 1-4 |

The before/after dummy figures in this set are read from `bots-events.sqlite` with
`json_extract(payload,'$.caster'|'$.spell'|'$.crit'|'$.amount')` over `type='spellhit'` rows of Wgwarrae, Gunnarae and
Yvesae, split at event id 22011 (the last row before the fix boot's dummy window).
