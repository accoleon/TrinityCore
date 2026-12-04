# i1370-run4 raw windows

Raw logs, screenshots and client request/reply logs are archived outside the tree under
`stacks/evidence-archive-2026-12-04/docs/evidence/i1370-run4/` (slice i1370d). Every file below is cited by path and md5.

| file | md5 | what it holds |
|---|---|---|
| Server-boot-final.log | da253bd53cd029aa3eb1dd8a35bd7b43 | final boot (binary f9edc3c5ff, AffixLevels 5 7 10 12): run4.check passes 23/23 on it |
| run4-check-output.txt | e365514f4547a682277697b0200b0d06 | `observe i1370d check --since-boot run4.check` output |
| Server-boot-plus12-resilient.log | b73940890b6b912f52a26c8c12098b5f | previous boot, same binary: first resilient over-time +12 (kept +12) |
| Server-boot-6ce69725dd.log | 868d96ab99c5fea92cd0076eeb45a021 | boot of binary 6ce69725dd (Bargain slot +4 then): resilience 0 reset +12 -> +11 (lines 20916-20917), client Gift points [10,0,-20] (line 22145) |
| GM-final.log / GM-to-plus12-resilient.log | 77f5d3b603ac0615be6a47a4809104ce / 84cfc75663d8c5321b69e468c523841b | every GM command run |
| WowTestHarness-SavedVariables.lua | 1b9e5d479f7dc42a313e1c553ea5cf08 | client mplus probes: deathCount/deathTimeLost per keystone level |
| client-evidence/20261203-182600-plus12-bot-death-timer.png | 85a417ce939b6d00fcea73461578af11 | +12 run after Agdem's death |
| client-evidence/20261203-183707-plus7-void-pulsar-orbit.png | 5fac9710cceb0eb08ebd87514775cbae | +7 run, Void Pulsar cast |
| client-evidence/20261203-180114-plus7-void-pulsar-orbit.png | f796b8154515ab2c05f84fd201475404 | +7 run, Void Pulsar orbit (earlier boot) |
| client-evidence/keystone-levels-20261204T020513Z.wth.log | 38eaa640e43e29bdb0865f9df71d6517 | keystone link and tooltip at +4, +5, +7, +10, +12 |
| client-evidence/run-plus12-party-20261204T023749Z.wth.log | 1860d74300bd1b31a81f5d14851ae71b | +12 party run start |
| client-evidence/reset-plus12-resilient-20261204T023902Z.wth.log | 281fd35ea6c2911d10f08f87c28bf7c7 | resilient reset: owned keystone level 12 |
| client-evidence/overtime-plus12-resilient-20261204T024119Z.wth.log | 3c1047a31583665db047024da7534ac7 | resilient over time: owned keystone level 12 |
| client-evidence/reset-plus12-no-resilience-20261204T014805Z.wth.log | 27e2669f9af26828a6a31753cb8a03dc | no resilience: owned keystone level 11 |
| client-evidence/pctail-20261204T023736Z.wth.log | d02f8d3e3d5364344df3f5d57cb55148 | Xal'atath's Gift on a Ghostly Brute: 2 stacks, points [20,0,-40] |
| client-evidence/pulsar-client-20261204T020057Z.wth.log | 01a6f58aa7a015c0053169a35d77a92d | Xal'atath's Gift: 1 stack, points [10,0,-20] |
| client-evidence/after-plus12-20261204T014835Z.wth.log | 0e0842dfd06c58e2ce6bd97b5b00162e | after-plus12 on binary 6ce69725dd (6 of 8 expects) |
| client-evidence/aptail-20261204T023925Z.wth.log | 92c3e239f924e84cf594d888a0a83d97 | after-plus12 on f9edc3c5ff: power level mods pass, aura read refused (target name secret) |
| client-evidence/p7tail-20261204T023018Z.wth.log | 1bc8a34edf5741c846e1f9bc78973b45 | +7 Pulsar run, owner contact |

Key lines of Server-boot-final.log: 16504 Pulsar active +7; 16506 Agdem +7 5 s; 16543 owner contact not removed;
16567 soaked by Rayna (Sarsam's pulsar); 16839 Kula +12 boss; 17028 Pulsar not active +12; 17031 Agdem +12 15 s;
17036 resilient reset kept +12; 21521-21522 resilient over time kept +12.
