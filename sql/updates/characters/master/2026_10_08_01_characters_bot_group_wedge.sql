--
-- Player bots (local/out-of-tree): triage ledger of *group wedges* - a party inside
-- an instance that stopped making progress through no fight of its own (roadmap
-- item 223, the read-only watchdog half of the port of Voidspark's
-- `GroupWedgeWatchdog`).
--
-- The watchdog itself changes no bot behaviour: it watches every grouped bot on a
-- dungeon map, classifies a party that has stood still past the window, writes one
-- row here per distinct *kind* of wedge and logs exactly one line per episode. The
-- remediation half (a teleport, an abandon, a re-group) is a later item, gated
-- separately, exactly as the reference gates it.
--
-- Shaped like `bot_problematic_quests` (the quest-defect ledger), with one
-- deliberate difference forced by its key: the key is `(map_id, classification,
-- detail)`, and `detail` is a short *machine* token, so the human-readable live
-- context moves to `context` (the column the quest ledger calls `detail`).
--
--   map_id                 : the instance map the party stands on (Stockade = 34).
--   classification         : the wedge kind, from BotWedgeMgr's own vocabulary:
--                            false_combat (the tank is in combat with nothing
--                            fightable - the SFK shape), stranded (a member is cut
--                            off with no path back to the party), split (the party
--                            is spread out but still connected), cohered_idle (the
--                            party stands together and nothing advances),
--                            stranded_member (a bot on an instance map in no group
--                            and no LFG state - the 0296 parked state).
--   detail                 : the machine sub-kind of that classification:
--                            tank_no_fightable / nopath / haspath / tank_forward /
--                            idle / parked. Written by the scan, except `parked`,
--                            which `BotLfgMgr::CheckBotsLeftInInstances` writes.
--   context                : the human-readable live context of the latest
--                            sighting (the measurement sentence the scan logs, and
--                            the run's counters when the party is a run this
--                            process drives). Refreshed by the writer while the
--                            row is open; frozen once a `proof` is set, like the
--                            quest ledger.
--   occurrences            : how many episodes of this kind have been seen (once
--                            per scan that crossed the window, not per tick).
--   first_seen / last_seen : when the kind was first and last seen.
--   fixed                  : triage bookkeeping (a fixed row stays as history);
--                            the writer never changes it. `.bots wedge fix ...`.
--   Decision               : the *triage state* of a row (`undecided` until judged);
--                            the vocabulary is BotMgr::GetProblemDecisions, shared
--                            with the quest ledger (one vocabulary, never a second).
--   proof                  : the row's closure proof, exactly as in
--                            `bot_problematic_quests` (2026_09_27_01): the writer
--                            never touches it, and once it is set the writer stops
--                            refreshing `context` too, so a triage pass's verdict is
--                            not destroyed by the next live sighting.
--
-- Loaded into memory once by BotWedgeMgr::Load (CHAR_SEL_BOT_WEDGES) and written by
-- BotWedgeMgr::RecordWedge/RecordStrandedMember (CHAR_UPS_BOT_WEDGE): the first
-- sighting inserts the row and logs an error, a known one only counts up. Not part
-- of upstream TrinityCore; the file is carried by the local C++ patch series in
-- local_sql_fixes/cpp/patches/.
--

CREATE TABLE IF NOT EXISTS `bot_group_wedge`
(
    `map_id`         INT UNSIGNED NOT NULL,
    `classification` VARCHAR(32)  NOT NULL,
    `detail`         VARCHAR(32)  NOT NULL DEFAULT '',
    `context`        TEXT         NOT NULL,
    `occurrences`    INT UNSIGNED NOT NULL DEFAULT 1,
    `first_seen`     TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    `last_seen`      TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    `fixed`          TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `Decision`       VARCHAR(32)  NOT NULL DEFAULT 'undecided',
    `proof`          TEXT         NULL,
    PRIMARY KEY (`map_id`, `classification`, `detail`),
    KEY `idx_last_seen` (`last_seen`),
    KEY `idx_fixed` (`fixed`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
