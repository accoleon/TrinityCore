# Item 714 - bots accept a quest a QUEST_START spell offers

Slice `slice-i714`. Baseline on the unpatched tip c39e7522ea, everything else on 4dc701b55e.

## Change
`Spell::EffectQuestStart` (src/server/game/Spells/SpellEffects.cpp): when the quest is not auto-accept and the
target's session is a bot session, `CanAddQuest(quest, false)` -> `AddQuestAndCheckCompletion(quest, player)` and
`Bot '<name>' accepted quest <q> offered by spell <s>` on the `bots` logger (else `cannot take quest`). No details
packet for a bot. A real player still gets `SendQuestGiverQuestDetails(..., true, false)`. The auto-accept branch is
unchanged. `spell_dracthyr_stasis_quest_start` (366636) and its registration are removed; the migration
`2026_10_18_04_world_dracthyr_stasis_quest_start.sql` keeps only the DELETE (re-applied, hash 14F398B4...).

## Checks
1. Baseline (`baseline.check`, `baseline.out`): Horde bot Scchgoywrfp (Nightborne, level 50) with
   `.bots quest Scchgoywrfp add|complete|reward 57010`: 57010 rewarded, no 58582 row, 0 `offered by spell`.
2. Patched (`patched.check`, `patched.out`): Horde bot Myrm (Orc, 50) and Alliance bot Halsey (Human, 50):
   `accepted quest 58582 offered by spell 310656` / `accepted quest 58496 offered by spell 310656`, status 3 each,
   no cross-faction quest (CanTakeQuest's race gate returns before the bot branch, so no `cannot take` line).
   After the read, each bot's own quest-log sweep took the quest off (`swept 1 quest(s) no step of its current
   route names`): their routes (Westfall, Felwood) have no step for it. A bot on `Magni's Plan` has it at step 3.
3. Real player (`realplayer.test`, run-test exit 0): Rayna (Human, levelled to 50) types `.quest add|complete|reward
   57010` on herself: QUEST_DETAIL 58496 fired, `QuestFrame:IsShown()` true, `GetQuestID()` 58496,
   `IsOnQuest(58496)` false. A first try on Mabel showed no QuestFrame: the client had a What's New splash open
   (screenshot in RAW-WINDOWS); no event listener ran on that try, so the cause is not proven. Mabel and Rayna have
   no 58496/58582 row and no bot accept line.
4. Dracthyr: `startcheck --race 52 --class 13 ...` -> `PASS 52/13 bot Scfcbdottnqb after 12s`; Bots.log
   `accepted quest 64864 offered by spell 366636` precedes `zone intro gave quest 64864`; no 366636 binding.
5. ASSERT 0; no `spell_dracthyr_stasis_quest_start` line in Server.log or DBErrors.log.

`acceptance.check` / `acceptance.out` is the final table (15 PASS).

## Setup
Bots set to `.bots mode <name> staged` so the pool cap (`Bot.AutoLogin.Max = 3`) does not log them out; Myrm
created with `.bots create random 2 1`. Levels by `.levelup` typed from the client character's chat
(`levelup.test`; `.levelup` is not a console command).
