# i980-objective-floor raw windows

Archived under `stacks/evidence-archive-2026-11-12/docs/evidence/i980-objective-floor/`:

| file | md5 | what |
|---|---|---|
| baseline-Tealth.log | 9272c69db19b8c76b03390d93f51a4ef | Bots.log (boot of adb142dd98, unfixed) lines for Tealth: step 1 (id 106041) floor trace `-> walkable-parent z 144.85`, the objective retries |
| fixed-Tealth.log | c802dfddc922e0d322d60b203deb8784 | Bots.log (boot of 05c4c77594, fixed) lines for Tealth: step 1 (id 106041) floor trace `-> objective-target-parent z 147.01` |
| telemetry-Tealth.log | 0f3ee92af9267d51c77d98937177fad9 | `tools/telemetry/telemetry slice-i980 timeline Tealth --limit 0 --full`: baseline landing z 144.854 and `objective_no_credit` give-ups; fixed landing z 147.014 (23:45:40 PST) and `Guide.quest.objective` 337817 0 -> 1 (23:46:03 PST) |

Acceptance: `tools/observe/observe slice-i980 check --since-boot docs/evidence/i980-objective-floor/acceptance.check` (2 passed).
