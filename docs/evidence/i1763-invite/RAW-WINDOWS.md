# Self-bot party invite popup: raw windows

Archived under `$RUNTIME_ROOT/evidence/i1763/invite/` (md5 in `MD5.txt` there).

| file | md5 | what |
|---|---|---|
| 20261212-174732-before-raid-popup.png | 52724b1d50a1c60d441d85d5f7ca7a2c | before the fix: loading screen right after the raid block |
| 20261212-174759-before-raid-popup-inworld.png | 8660e6720a5688994da6d0803eac2452 | before the fix: "Dardreliam invites you to a group." Accept/Decline over the raid in 3316 |
| 20261212-175102-after-raid-nopopup.png | bebedd8270f33167d4030570251fe971 | after the fix: right after the raid block, no popup |
| 20261212-175132-after-raid-inworld.png | ab16d60191148c2cddda3e24665ace54 | after the fix: in The Venomous Abyss (3316), 25 members, no popup |
| 20261212-175419-after-raid-combat.png | 87ee601bf3cad8b12369c9e029eb0892 | after the fix: the run in combat, no popup |
| stage-before.out | 91bffc82ac0ecd3563f276c13531eafb | `./stack.sh stage` output of full.stage (before) |
| stage-after-noraid.out | dc4ab5b0ee42f1f57510a37db4e88f98 | after-noraid.stage |
| stage-after-full.out | 2d6e8180735c10b83c05c2a4b56a3f4f | after-full.stage |

Client reads (`observe i1763inv wth eval`, the visible StaticPopup frames' `which` and text):

- before, camera Neshovlaen after full.stage: `{"results":[true,23,"PARTY_INVITE|Dardreliam invites you to a group."]}`
- after, camera Neshovlaena after after-full.stage: `{"results":[true,25,""]}`
- after, inside the instance: `{"results":["The Venomous Abyss",17,3004,3316,"TANK",25,"nil"]}`
