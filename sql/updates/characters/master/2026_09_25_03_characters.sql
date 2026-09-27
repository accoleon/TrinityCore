--
-- Player bots (local/out-of-tree): triage ledger of structural quest defects.
--
-- A questing bot that hits a *content* defect - a quest the guide names but the
-- server cannot run - either spins until a step watchdog fires or silently skips
-- the step. BotQuestMgr records those defects here, one row per distinct defect
-- (not per occurrence), so the table doubles as the work list for questing
-- fixes.
--
--   quest_id, reason       : the defect. `reason` is a stable machine key, see
--                            the PROBLEM_* constants in BotQuestMgr.cpp:
--                            quest_missing (the guide names a quest with no
--                            quest_template row), no_starter / no_ender (no
--                            creature_queststarter / _questender row; the detail
--                            says when the quest has no starter at all versus
--                            only a gameobject one, which the controller cannot
--                            click), prereq_missing (a PrevQuestID / breadcrumb
--                            target the bot cannot take), not_takeable (another
--                            CanTakeQuest gate), no_drop_source (an ITEM
--                            objective whose item no creature loots; the detail
--                            says when it is obtainable from a gameobject
--                            instead, which the hunt cannot loot),
--                            objective_unhandled (a GAMEOBJECT/CRITERIA_TREE/
--                            PROGRESS_BAR objective the controller cannot
--                            credit), objective_no_credit (a handleable
--                            objective that earned no credit within its step
--                            budget), quest_item_missing (a `use`/`cast` step
--                            with no resolvable quest item), areatrigger_stale
--                            (an AREATRIGGER objective whose
--                            areatrigger_involvedrelation rows are unusable),
--                            step_kills_bot (a step whose content killed the
--                            bot three times with no objective progress in
--                            between - `Bot.CorpseRecovery` revives the bot at
--                            full health a few seconds later, so the step must
--                            stop being handed a fresh watchdog budget).
--   race, class            : 0 = any; the compiler flattens the guide's
--                            class/race conditionals into one step group, so
--                            many defects only occur for one variant. The
--                            observing bot's race/class is recorded; *correct*
--                            variant skips are never recorded.
--   detail                 : the human-readable context the step diagnostics
--                            already build (the failing CanTakeQuest gates, the
--                            objective types, the stale trigger rows, ...).
--   guide_key, step_index  : where the defect was hit (latest sighting).
--   occurrences            : how many times a bot hit it (once per step entry,
--                            not once per tick).
--   first_seen / last_seen : when the defect was first and last seen.
--   fixed                  : triage bookkeeping (a fixed row stays as history);
--                            the writer never changes it, so a row that comes
--                            back after being fixed is visible by its last_seen.
--                            Reserved for a defect that is *actually* fixed: a
--                            shipped code or data fix removed the mechanism that
--                            produced it (so the row can be cleaned up later).
--   Decision               : the *triage state* of a row (added 2026_09_26_03),
--                            'undecided' until someone judges it:
--                            not_a_defect / bot_gap / data_gap / route_artifact
--                            / needs_recheck / wont_fix. BotMgr::
--                            IsKnownProblemDecision owns the vocabulary and
--                            `.bots problems decide <questId> <reason> <value>`
--                            sets it; the writer never changes it. `fixed` and
--                            `Decision` are independent: a row can be fixed with
--                            a decision left for the history (`undecided`).
--   proof                  : the row's closure proof, added 2026_09_27_01 - a
--                            triage pass's verdict text. The writer never touches
--                            it, and once it is set the writer stops refreshing
--                            `detail` too, so the proof an item appends is not
--                            destroyed by the next live sighting (roadmap item 122:
--                            `detail` alone is transient by construction, which is
--                            how item 121 found five rows whose item-113 proof had
--                            been overwritten). `occurrences`/`last_seen` keep
--                            counting either way.
--
-- Loaded into memory once by BotMgr::LoadBotProblems (CHAR_SEL_BOT_PROBLEMS) and
-- written by BotMgr::RecordQuestProblem (CHAR_UPS_BOT_PROBLEM): the first
-- sighting of a defect inserts the row and logs an error, a known one only
-- counts up. `Bot.Questing.LogProblems = 0` keeps the error lines but turns the
-- persistence off. Not part of upstream TrinityCore; the file is carried by the
-- local C++ patch series in local_sql_fixes/cpp/patches/.
--

CREATE TABLE IF NOT EXISTS `bot_problematic_quests`
(
    `quest_id` INT UNSIGNED NOT NULL,
    `reason` VARCHAR(64) NOT NULL,
    `race` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `class` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `detail` TEXT NOT NULL,
    `guide_key` VARCHAR(255) NOT NULL DEFAULT '',
    `step_index` INT UNSIGNED NOT NULL DEFAULT 0,
    `occurrences` INT UNSIGNED NOT NULL DEFAULT 1,
    `first_seen` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    `last_seen` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    `fixed` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `Decision` VARCHAR(32) NOT NULL DEFAULT 'undecided',
    `proof` TEXT NULL,
    PRIMARY KEY (`quest_id`, `reason`, `race`, `class`),
    KEY `idx_last_seen` (`last_seen`),
    KEY `idx_fixed` (`fixed`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
