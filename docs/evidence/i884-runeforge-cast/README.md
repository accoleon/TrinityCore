# i884 - Runeforging cast step (quest 12842, DK Starter step 12)

Slice `slice-i884`, `Bot.Questing.Debug = 1`, pool `Min = 0`, `Max = 2`, bots staged with `./stack.sh party`.

## Baseline - unmodified tip e6e57f8ac316 (fresh DKs Dkbasea race 1, Dkbaseh race 2)

Bots.log `DiagStep` on the first open of step 12 (75 = SPELL_FAILED_MOVING):

    INFO Bot 'Dkbasea' step 12 (cast) quest 12842: cast step spell 53344 (step spell 53428) failed: 75
    INFO Bot 'Dkbaseh' step 12 (cast) quest 12842: cast step spell 53344 (step spell 53428) failed: 75

bot-events (telemetry timeline, UTC):

    18:31:39.842 Dkbasea Guide.step.open step 12 cast 12842
    18:31:47.956 Dkbasea Guide.quest.problem reason quest_item_missing "no usable ITEM_CLASS_QUEST on-use item ..."
    18:31:47.956 Dkbasea Guide.step.failed step 12 reason quest_item_missing
    18:31:52.272 Dkbasea Guide.step.retry fail_step 12 -> interact.cast 53344 at 18:31:52.273
    18:32:07.503 Dkbaseh Guide.quest.problem / Guide.step.failed quest_item_missing; retry -> cast 18:32:12

Counts per bot (step 12 / quest 12842): failed=1 problem=1 retry=1 cast=1 objectives_done=1 turned_in=1.
The sword (38707) was equipped before the cast: the rune ability was found, the cast itself returned MOVING.

## Fix - 08d72a0989 (fresh DKs Dkfixa race 1, Dkfixh race 2)

    INFO Bot 'Dkfixa' step 12 (cast) quest 12842: cast step spell 53344 (step spell 53428) waits for the bot to stop moving
    18:35:54.298 Dkfixa Guide.step.open step 12 -> 18:35:59.577 interact.cast spell 53344 step_spell 53428 -> objectives_done 18:36:04 -> turned_in 18:36:12
    18:35:56.808 Dkfixh Guide.step.open step 12 -> 18:36:03.098 interact.cast spell 53344 step_spell 53428 -> objectives_done 18:36:08 -> turned_in

Counts per bot: failed=0 problem=0 retry=0 cast=1 objectives_done=1 turned_in=1.
`acceptance.check` (observe check --since-boot): 5 passed, 0 failed.

## Fix (b) - code path

`DoUse`: a `cast` step with a spell id returns after `CastStepSpell` in every case where the cast
reports a failure: `RecordProblem` + `FailStep` with reason `cast_step_failed` and the cast's detail
(not known / no item-enchant ability / `failed: <SpellCastResult>` / credited nothing). The
quest-item paths (`TryUseQuestItemOnObjective` .. `DescribeQuestItemUseBlocker` ->
`quest_item_missing`) are reached by a cast step only when `CastStepSpell` returns false with an empty
reason (the quest is not open), which has no incomplete objective to misreport.
