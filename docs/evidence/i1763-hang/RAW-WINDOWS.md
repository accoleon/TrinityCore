# i1763-hang raw windows

Raw logs, full backtraces and the telemetry copy live outside the tree, under the checkout's
`stacks/evidence-archive-2026-12-13/docs/evidence/i1763-hang/`. Paths below are relative to that directory.

| file | md5 | what |
|---|---|---|
| crash-run1/Server.log | d8f965cd5af011f50f3c000c0a89b7db | i1763t10 attempt 1 (bots 3e3141cecb), ends at "World Thread hangs for 60001 ms, forcing a crash!" |
| crash-run1/gdb-bt-all-threads.txt | da4908fa88e2cead2d90a22d3b46b00f | `thread apply all bt 40` of systemd-coredump core 1256984 (wow-i1763t10-worldserver) |
| repro-prefix/Server.log | b78d283258f0e47c2db81c45a6706383 | i1763h at e5bc9f087d (SanguinationDiag): raids base and b (no Runeforging) clean, raid c (Thaedrelxc with Runeforging 53428) hangs; 300 SanguinationDiag lines then the hang line |
| repro-prefix/Bots.log | 9448d485acfa8f46f4f4bf8b0ba1494f | the same boot's bot lines |
| repro-prefix/gdb-bt-all-threads.txt | c8c6abc6f9fcb30e366c1af3ba6e13df | `thread apply all bt 40` of core 1443493 (wow-i1763h-worldserver) |
| arm-a-chain-guard/Server.log | b44ca3d860647fa5c2190d1c75d2f520 | 5c79a658fd (0 ms trigger carries the proc chain length, no script): raids d and e with Runeforging, 648 "Possible infinite proc loop detected ... 'Satiated'" lines, no hang |
| arm-a-chain-guard/Bots.log | 8c1a2cb8c138e97d662acf277077e8a4 | the same boot's bot lines |
| arm-a2-script-unregistered/Server.log | 5aa71b4e6f02f06e4bca88c8faa19a83 | 857a7dc7da (script compiled, no spell_script_names row yet): raids f, g (Runeforging), h; 12 loop-guard lines, no hang |
| arm-a2-script-unregistered/Bots.log | 5825abe6b8457e3b8e351994170aff27 | the same boot's bot lines |
| arm-b-fixed/Server.log | 594986476b6d1d4df435e00c66c46799 | 93912b3253 (full fix): raids i, j (Runeforging), k; three Nek'zali kills, 0 hang lines, 0 loop-guard lines |
| arm-b-fixed/Bots.log | a19dac5689a8797812b5a0be9755b65b | the same boot's bot lines |
| arm-b-fixed/bots-events.sqlite | 19f2babec7113b93247101ce509976c0 | slice telemetry copy (encounters 1-9; death-knight-pulls.txt is read from it) |
