# item 758 - ModifierTree 158/159 on a PROGRESS_BAR objective read the bar percent

Fix: `Player::GetQuestSlotObjectiveData` returns `floor(min(GetQuestSlotProgressBarPercent, 100))` for a
`QUEST_OBJECTIVE_PROGRESS_BAR` objective (StorageIndex -1) instead of logging `invalid StorageIndex -1` and
returning 0. `GetQuestSlotProgressBarPercent` sums data x ProgressBarWeight over the PART_OF_PROGRESS_BAR
objectives (skipping a bar-typed or unslotted one); `IsQuestObjectiveProgressBarComplete` is `>= 100` over it.

Slice slice-758, binary rev 93d4061247, GM client character Mabel (guid 33). Recipe: `wildseed-bands.test`
(`./client.sh slice-758 run-test .../wildseed-bands.test`), exit 0, 68 commands. Every verdict is the client's
own last chat line (the `.debug modifiertree` system reply) or a client API, read over `.wth`.

| step | command | reply (verbatim WTH reply json) |
|---|---|---|
| 1 | `.quest add 60764`, `.quest objective complete 404546` (the bar is SEQUENCED behind it), `.debug modifiertree 160305` | `ModifierTree 160305 met` (req=65) |
| 1 | `.debug modifiertree 160307` | `ModifierTree 160307 not met` (req=66) |
| 3 | `.quest objective complete 404593` -> `GetQuestProgressBarPercent(60764)` | `100` (req=67); progressbar objective `finished` = true (req=68) |
| 3 | `.debug modifiertree 160305` | `ModifierTree 160305 not met` (req=69) - flipped by the credit; the unfixed read is always 0 |
| 3 | `.debug modifiertree 160315` | `ModifierTree 160315 not met` (req=70) |
| supp. | quest 78544, objectives 446543 + 446556 done, `.debug modifiertree 271364` (SingleTrue, 158 == 100) | `ModifierTree 271364 not met` (req=73) |
| supp. | `.quest objective complete 446545` (17 x 6 = 102) -> bar | `100` (req=74) |
| supp. | `.debug modifiertree 271364` | `ModifierTree 271364 met` (req=75) - only through the clamp |
| 4 | `observe slice-758 logs --match count --grep 'invalid StorageIndex -1'` (whole boot) | `0	invalid StorageIndex -1`; `acceptance.check` PASS |

Not run: brief step 2 (one Spirit Cradle 170155 credit = 15 %, roots 160307 met / 160309 not met). The cradle is
drawn but not selectable in the client: `/target Spirit Cradle`, `/targetexact Spirit Cradle`, `/targetfriend`
(lands on Grove Defender) and mouseover over its pixels (mouseover finds Niya elsewhere) all miss it; `.die` and
`.damage` need a selection; its credit spell 331681 "Kill Credit (DNT)" (SpellEffect 826045, KILL_CREDIT 170155)
has no caster in the world DB. Also: `Die.Command.Mode = 1` makes `.die` call `Unit::Kill` with an empty tap list
(no credit), so `.damage` is the single-kill command. A temp spawn in phased Gilneas (map 654) is not drawn at
all, hence the `.go` to Ardenweald. Not measured: the unfixed tip's error count.
