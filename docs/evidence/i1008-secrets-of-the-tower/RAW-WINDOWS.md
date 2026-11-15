# i1008-secrets-of-the-tower raw windows

Raw output for quest 26290 'Secrets of the Tower' on bot Halsey (slice-i1008, worldserver run 6, binary dacb2d5117 + SQL 2026_11_14_03), archived outside the tree:

| file | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-11-14/docs/evidence/i1008-secrets-of-the-tower/server-scene-window.log | b1c981d14459049caf67ce307884690d | Server.log lines (scripts.ai debug) from the last trigger 5994 enter: summon, the 9 say lines, teleport visual |
| stacks/evidence-archive-2026-11-14/docs/evidence/i1008-secrets-of-the-tower/telemetry-halsey-run6-attempt3.json | 40865434b17aec2bcd30ec41644128fa | Halsey's events 17:28:10-17:35:00 PST: step 53 potion, step 54 floor rule area-trigger-parent z 70.40, objectives_done, turned_in to 7024 |
| stacks/evidence-archive-2026-11-14/docs/evidence/i1008-secrets-of-the-tower/telemetry-halsey-earlier-attempts.json | bfdecbf2761838db4961d909092c6834 | Halsey's events 17:13:00-17:28:10 PST: the earlier staged attempts |
| stacks/evidence-archive-2026-11-14/docs/evidence/i1008-secrets-of-the-tower/DBErrors.log | 655694ba916d7fdfd5784531794ec780 | DBErrors.log of run 6 (no row names 5994, 42662, 42655, 42754, 42656, 26290 or 4266200) |

Acceptance: `tools/observe/observe slice-i1008 check --since-boot stacks/active/slice-i1008/tree/docs/evidence/i1008-secrets-of-the-tower/acceptance.check` (after `saveall`).
