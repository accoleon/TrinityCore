# i981-sailor-vision-click raw windows

Archived under `stacks/evidence-archive-2026-11-13/docs/evidence/i981-sailor-vision-click/`:

| file | md5 | what |
|---|---|---|
| fixed-Tealth.log | 0f03db3f0ad29554fc98bb8cb10adaa7 | Bots.log lines for Tealth since the boot of the fixed build (movie 858 started after the click) |
| telemetry-Tealth.log | 45f327dd3bfa7502cecfd1fd104d2f17 | `tools/telemetry/telemetry slice-i981 timeline Tealth --limit 0 --full`: `Guide.interact.click` entry 139645 quest 46727 `credited` total 1 -> 2 (00:09:34 PST); an earlier give-up (00:03 PST, before the quest was restaged) now lists 337818's source as `spellclick spell 274244 of creature 139645` |

Baseline (unfixed `no spawn anywhere` text, step 106042): `stacks/evidence-archive-2026-11-12/docs/evidence/i980-objective-floor/telemetry-Tealth.log` (md5 0f3ee92af9267d51c77d98937177fad9).

Acceptance: `tools/observe/observe slice-i981 check --since-boot docs/evidence/i981-sailor-vision-click/acceptance.check` (4 passed).
