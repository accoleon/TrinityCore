# Raw windows (item 1686, logout segfault in Unit::RemoveFromWorld)

Archived under the root repo's `stacks/evidence-archive-2026-12-11/docs/evidence/i1686/`:

| file | md5 | what |
|---|---|---|
| asan-uaf-vehicle-raw.txt | 9b25f1759bdaea45cca48eedc85347d4 | ASan heap-use-after-free in Vehicle::RemovePassenger (Quel'Danas dragonhawk EndRide), a questing host bot; not the logout stack (asan-uaf-vehicle-quel-danas.txt) |
| asan-ubsan-startup-segv-raw.txt | 4406fb497766bea9af533ad971473a6a | ASan+UBSan build: SEGV at startup in protobuf descriptor init (asan-ubsan-startup-segv.txt) |
| fix-boot1-Bots.log | d606c1d58ce2e2a260ab39ce11161b57 | fixed binary 957da1260d, boot 1: Bots.log (Sarsamgck relog + gck roster logout, relog-gck.stage) |
| fix-boot1-Server.log | 126eac3ede710b0c015b4289d4c8c871 | fixed binary, boot 1: Server.log |
| fix-boot2-Server.log | 9649f9ed7146ad1245c746ef5018f175 | fixed binary, boot 2: Server.log (gcl roster logged out at its post-restart login, logout-gcl.stage) |
| fix-boots-container-stdout.txt | be6f63d55fbb52ce7a88bfa0e2aeef37 | fixed binary, both boots: container stdout (ASan; only two LeakSanitizer summaries at shutdown, no ERROR) |
| repro-asan-logout-uaf-raw.txt | d1076ccbb726d212df0b290a8965bd1e | unfixed bots tip 613d8169ba (ASan): the heap-use-after-free report of .bots logout Sarsamgck (backtrace-repro-asan.txt) |
| repro-container-stdout-window.txt | cc7d508e160b4763815334bc4483819f | the same, the container stdout window around it |
| repro-crash-boot-Bots.log | f70d0f24a1e3e2a359053834f73b64cc | unfixed: Bots.log of the boot that stopped at the logout |
| repro-crash-boot-Server.log | 7c3ac67cc7e1d8b1b50183a95464e0b3 | unfixed: Server.log of that boot (ends at Player-1-000000C5 left (player)) |

Events: the slice's `logs/worldserver/bots-events.sqlite` (Pool login/logout, Combat death/damage rows of the gc*, gch, gci, gcj, gck, gcl rosters).
