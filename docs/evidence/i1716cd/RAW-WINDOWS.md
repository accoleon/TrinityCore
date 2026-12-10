# Raw windows of the i1716cd set

- `stacks/evidence-archive-2026-12-10/docs/evidence/i1716cd/bots-events-pull3.sqlite` md5 d7ced7d7c57e330476451a90d5ecdac7
- `stacks/evidence-archive-2026-12-10/docs/evidence/i1716cd/bots-events.sqlite` md5 469c3ee71a8e090b6e006be3e5f0ac71
- `stacks/evidence-archive-2026-12-10/docs/evidence/i1716cd/Server-freeze-1845.log` md5 e7713db65099fb6830af28ec5ff3a502
- `stacks/evidence-archive-2026-12-10/docs/evidence/i1716cd/worldserver-stdout.log` md5 39272eb20c5e1e03a85639f7539be61c
- `stacks/evidence-archive-2026-12-10/docs/evidence/i1716cd/worldserver-stdout-pull3.log` md5 4f0c906392e458b6b523a22e27d5e8b2

- bots-events.sqlite: pull 1 (encounter 1, kill 211 s) and pull 2 (encounter 2, interrupted at 20.2 s; the stdout ends with "Halting process...", and docker events retains nothing for that window).
- bots-events-pull3.sqlite: pull 3 (encounter 3, the pw reference roster, wipe 394 s).
- Server-freeze-1845.log: the boot after the merge; it ends "World Thread hangs for 60001 ms, forcing a crash!" during the LFG role check of the pz premade raid (the stage's own raid block, 25 members, goal questing).
- `stacks/evidence-archive-2026-12-10/docs/evidence/i1716cd/bots-events-pull4.sqlite` md5 3f6c4121ffd9057c77fb164c58a1d412 (pull 4, the pv roster, kill 217 s)
