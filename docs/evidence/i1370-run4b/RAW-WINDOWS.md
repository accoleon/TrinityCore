# i1370-run4b raw windows

Raw logs, client request/reply logs, SavedVariables and Ghidra outputs are archived outside the tree under
`stacks/evidence-archive-2026-12-04/docs/evidence/i1370-run4b/` (slice i1370d). Every file below is cited by path and md5.

| file | md5 | what it holds |
|---|---|---|
| Server-boot-0159949ef3.log | 4e895a6ca1b3ccf740759ada018a31a1 | the one boot of binary 0159949ef3: run4.check 23/23 and run4b.check 13/13 pass on it |
| run4-check-output.txt | e9e30bf478d4a938560a80f5670ca945 | `observe i1370d check --since-boot ../i1370-run4/run4.check` |
| run4b-check-output.txt | c2574f80a3b2f4f35344dbd1ab549fc0 | `observe i1370d check --since-boot run4b.check` |
| GM.log | 23fb16cbafd2ff8e94e51ad7e079c819 | every GM command run |
| WowTestHarness-SavedVariables-plus12-death.lua | bd7dfe04d789137b1105c7f15c41c689 | `/wth mplus` probes: +7 after Agdem's death deathCount 1 deathTimeLost 5 (03:09:18Z); +12 after Agdem's death deathCount 1 deathTimeLost 15 (03:11:50Z, 03:11:53Z) |
| WowTestHarness-SavedVariables-final.lua | f50598139e82d727041e5cc30ce53543 | the same file at the end of the run |
| ghidra/ripref-getdeathcount-string.txt | 20c4e658a392ea66e061d375c2466eee | `RipRef.java 0x14401e2c0`: the three `lea r8` references to the `GetDeathCount` string |
| ghidra/disasm-getdeathcount-refs.txt | 056b45e5f030160f1cd91b6e2add237d | `Disasm.java` around the references: the registration (`0x140c1c0e0`) and the `imul` by the death count |
| ghidra/disasm-getdeathcount-entry.txt | e6f73908474cbbc97511d5e7b5b9acf7 | `Disasm.java 0x140c1c0e0..0x140c1c1c4`: the aura walk for 206151 and the spell-data fallback |
| ghidra/disasm-getdeathcount-aura-branch.txt | d88fbb0835b0bdf9a80366efd4b25fd1 | `Disasm.java 0x140c1c31f..`: aura found, `call 0x1420bf9d0(entry, 0)` |
| ghidra/decomp-1420bf9d0.c | 1399cbc271636a22a95f90d1394baab3 | `Decomp.java fn 0x1420bf9d0`: points[index] as an integer, 0 past the vector |
| client-evidence/*.wth.log | see `md5sum` in the archive | one request/reply log per run-test (setup-party, run-plus7-*, run-plus12-*, reset-plus12-resilient, overtime-plus12-resilient-tail, andra-overtime-no-resilience) |

Key lines of Server-boot-0159949ef3.log: 17549 Challenger's Burden on Rayna +12 15 s; 17557 Agdem +12 death 15 s;
17600 resilient reset kept +12; 22060 resilient over time kept +12; 27170 Andra +0 not resilient -> +11 (over time).

Staging notes: the client harness gets no `.wth` reply while a keystone runs, so the client's GetDeathCount() is read from
`/wth mplus` probes in SavedVariables (`./client.sh addon dump`), as run 4 did. The Font of Power soft-interact target is
missing on the first arrival in most runs; `run-*-from-font.test` resume at the interact key after one more `.go`.
After the resilient over-time run Rayna died to the added Ghostly Brutes (god mode was not on in the resumed run), so a
console `tele name Rayna Stormwind` and `revive Rayna` took her out before the second +7 run.
