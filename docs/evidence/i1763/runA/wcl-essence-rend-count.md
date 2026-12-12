# Essence Rend per cast, retail raid finder (Nek'zali the Soulcoiler, DungeonEncounter 3470)

Source: `tools/wcl-ref/wcl-ref events 3470 --difficulty raid-finder --ability 1287427,1287434 --type applydebuff --kills 8`
(the first 8 ranked raid finder kills; the stored reference is Qd8PDF6ZC7MtLWXG#22). Raw: `wcl-essence-rend-8-kills.txt`.

| kill | length | casts (1287427 volleys) | targets per cast (1287427 / 1287434) | cast times (1287427) |
|---|---|---|---|---|
| Qd8PDF6ZC7MtLWXG#22 | 192.0 s | 3 | 4 / 4 each | 14.5, 54.5, 186.5 s |
| D6ztC3fcP7Vm8gkG#47 | 158.6 s | 1 | 4 / 4 | 14.5 s |
| H4wtVGLF7BWpdfR9#2 | 163.3 s | 1 | 4 / 4 | 14.6 s |
| 9jXMR2nTZcqfwVrv#2 | 109.0 s | 1 | 4 / 4 | 14.6 s |
| m29XzjhbKJ6FMALr#14 | 148.3 s | 1 | 4 / 4 | 14.6 s |
| LxV1ZW9pAcqhtNX4#1 | 158.0 s | 1 | 4 / 4 | 14.6 s |
| 1Tt8nmHzCyW3J24X#3 | 209.3 s | 3 | 4 / 4 each | 14.6, 54.6, 198.6 s (interval 40.0 then 144.0) |
| 87mQYW4CK39Gbf2y#5 | 116.6 s | 1 | 4 / 4 | 15.7 s |

Every cast links 4 players (1287427 applied by "Environment", removed 5.0 s later) and lands 1287434 on the same 4
players 0.5 s after the link ends (1287434's 0.5 s missile delay). Stage One casts at 14.5 s and 40 s later; Stage Two
casts once in these kills. The server's count (MaxTargets 4) and timers (15 s, +40 s; Stage Two +54.5 s, then 80 s) match:
no change. A longer kill gives more Latent Cultists (the video's 6-7 come from more casts, not more targets per cast).
