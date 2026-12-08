# Raw windows of the i1408-craft-item set

Archived under `stacks/evidence-archive-2026-12-07/docs/evidence/i1408-craft-item/`:

- `20261207-210910-recipe.png` md5 ac874d2107f8914fb868645006345acd
- `20261207-211911-craft2-fail.png` md5 e61bded3a3dc8268891e87908812b055
- `craft1-20261208T051737Z.wth.log` md5 f15d0e81d9725c3ccd25af2c56fd3f37
- `craft2-20261208T051827Z.wth.log` md5 5a509a3fea3905fdc5cce5f3cdade135
- `craft-gap-20261208T050230Z.wth.log` md5 4ccaa885d795bdae4bcac060f678916d
- `opcodes-rerun-boot.log` md5 dcd18f6cf33924a2e4adc4aa3302f489
- `opcodes-since-boot.log` md5 428d7d095d537f3fb7cd6384bb50190c
- `server-crafting-lines.log` md5 972ba57d790ab486e30a4fa603bd0ccd
- `stage-20261208T045348Z.wth.log` md5 5b38d0b8c004ed53b7352fc87091f9ee
- `stage2-20261208T050613Z.wth.log` md5 489005f15c4731a499c67c19cb07210e
- `stage3-20261208T051711Z.wth.log` md5 d8d2f0789c4f7bf7383c5986cda46cfe

- `stage*.wth.log`, `craft*.wth.log`, `craft-gap*.wth.log`: every request/reply of the matching `.test`.
- `server-crafting-lines.log`: the `spells.crafting` lines of the acceptance boot (craft 1 only; craft 2 never reached the server).
- `opcodes-*.log`: opcode traces; `opcodes-rerun-boot.log` holds CMSG_CAST_SPELL at 05:10:16 and 05:13:11 (the two slot-base probe crafts) and 05:17:54 (craft 1), each answered by a 234-byte SMSG_ITEM_PUSH_RESULT carrying CraftingData, and none for the craft 2 Create click (05:18).
- `20261207-211911-craft2-fail.png`: the client's refusal 'You have not unlocked the necessary Optional Reagent Slots.' after the craft 2 Create click.
- `20261207-210910-recipe.png`: the profession UI on Martyr's Crown with the three optional slots locked.

Modifier persistence run (binary 49f22e22f3):

- `persist-20261208T052717Z.wth.log` md5 e07d97a382f3fda075ee0b1b646d016c
- `persist-relog-20261208T052748Z.wth.log` md5 976b2d593a26e613853df61b2e4de674
- `server-persist-boot.log` md5 4a1d1e1bbbaabb625fca4bc7fce6d3e3

- `persist-*.wth.log`: `persist.test` (craft, stopped at a link check that expected modifier 39, which the client link does not carry) and `persist-relog.test` (link, saveall, item_instance_modifiers row 7/52173/2556, /camp, enter-world, link again).
- `server-persist-boot.log`: the migration apply line and the craft line of that boot.
