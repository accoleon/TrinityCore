# sky448d raw windows (not in the tree)

Boot 1 (binary 658d673c29) Server.log/Opcode.log were overwritten by boot 2 (the logs open with `w`);
its lines are quoted verbatim in README.md.

| file | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-10-12/docs/evidence/sky448d/Server-skyriding-boot2.log | 88cac4e43ba75b7633e8fb8e6591c770 | boot 2 (8f6cba7f2b): every `skyriding` Server.log line - flight-style, skip-bot, samples, impulses |
| stacks/evidence-archive-2026-10-12/docs/evidence/sky448d/Opcode-boot2.log | 4dfc8647073c45b4753341773ddfe34b | boot 2: full opcode trace (steady mount without CAN_ADV_FLY, 2 SMSG_MOVE_ADD_IMPULSE) |
| stacks/evidence-archive-2026-10-12/docs/evidence/sky448d/20261012-123430-mirrorlake.png | 37d9235a03f7e5c7c912c18224a02df7 | boot 1: mounted on the Mirror Lake shore after `.tele MirrorLake` |
| stacks/evidence-archive-2026-10-12/docs/evidence/sky448d/20261012-123443-inwater.png | 75a379124e5d9f1014246f8ae04a72cf | boot 1: mounted in the lake after `.go xyz -9380 450 46` |
| stacks/evidence-archive-2026-10-12/docs/evidence/sky448d/20261012-123509-switch.png | fa02dab0039e1b1a8e911fcd560c81aa | boot 1: after `/cast Switch Flight Style` (client dismounted to cast) |
