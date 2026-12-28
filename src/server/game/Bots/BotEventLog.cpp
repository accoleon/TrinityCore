/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotEventLog.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "GitRevision.h"
#include "Log.h"
#include "Map.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "StringFormat.h"
#include "WorldSession.h"
#include <sqlite3.h>
#include <chrono>
#include <cmath>
#include <ctime>
#include <algorithm>
#include <array>
#include <functional>
#include <initializer_list>
#include <filesystem>
#include <map>
#include <tuple>
#include <vector>

namespace
{
    // Rows of one bot that share a commit share the index pages it writes, so a longer wait costs less for the same rows.
    constexpr auto FLUSH_MS = std::chrono::milliseconds(1000);
    constexpr size_t MAX_QUEUED = 200000;

    int64 NowMs()
    {
        return BotEventLog::NowMs();
    }

    // The per-update accounting's totals, the same columns on attempt, trip, hop and segment.
#define BOT_TOTALS_COLS \
        "  dead_ms INTEGER, transit_ms INTEGER, combat_ms INTEGER, retreat_ms INTEGER, rest_ms INTEGER, cast_ms INTEGER," \
        "  walking_ms INTEGER, moving_other_ms INTEGER, standing_ms INTEGER, unclassified_ms INTEGER, odometer_yd REAL," \
        "  max_step_yd REAL, repaths INTEGER"
#define BOT_TOTALS_SET \
        "dead_ms = ?, transit_ms = ?, combat_ms = ?, retreat_ms = ?, rest_ms = ?, cast_ms = ?, walking_ms = ?," \
        " moving_other_ms = ?, standing_ms = ?, unclassified_ms = ?, odometer_yd = ?, max_step_yd = ?, repaths = ?"


    // The columns every typed event table starts with (BotRow::Bot gives them after the time): the position in hundredths of a yard.
#define BOT_ROW_COLS \
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, t INTEGER NOT NULL, guid INTEGER NOT NULL, instance_id INTEGER," \
        "  map INTEGER, x INTEGER, y INTEGER, z INTEGER, level INTEGER,"
    // One typed event table's rows as rows of the view `event`: its feature and type, the payload's members.
#define BOT_ROW_VIEW(feature, type, spans, payload) \
        " UNION ALL SELECT d.id, d.run_id, d.t, d.guid, 'Combat', '" feature "', '" type "', 'bot', d.map, d.x / 100.0," \
        " d.y / 100.0, d.z / 100.0, d.level, '{" payload "}', " spans ", d.instance_id FROM "
    // One member of a payload: a number, a truth value, a text.
#define BOT_JSON_NUM(key, value) "\"" key "\":'||coalesce(" value ", 'null')||'"
#define BOT_JSON_BOOL(key, value) "\"" key "\":'||iif(" value ", 'true', 'false')||'"
#define BOT_JSON_STR(key, value) "\"" key "\":'||json_quote(coalesce(" value ", ''))||'"
#define BOT_JSON_MILLI(key, column) BOT_JSON_NUM(key, "d." column " / 1000.0")
#define BOT_JSON_MICRO(key, column) BOT_JSON_NUM(key, "d." column " / 1000000.0")

    char const* const SCHEMA_SQL =
        "CREATE TABLE IF NOT EXISTS run ("
        "  run_id INTEGER PRIMARY KEY, started_ms INTEGER NOT NULL, build TEXT NOT NULL, label TEXT);"
        "CREATE TABLE IF NOT EXISTS bot ("
        "  guid INTEGER PRIMARY KEY, name TEXT NOT NULL, race INTEGER, class INTEGER);"
        // The JSON events. `event` is the view over them and the typed event tables below.
        "CREATE TABLE IF NOT EXISTS event_row ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, t INTEGER NOT NULL, guid INTEGER,"
        "  subsystem TEXT NOT NULL, feature TEXT NOT NULL, type TEXT NOT NULL, by TEXT NOT NULL,"
        "  map INTEGER, x REAL, y REAL, z REAL, level INTEGER, payload TEXT NOT NULL,"
        "  attempt_id INTEGER, trip_id INTEGER, instance_id INTEGER);"
        "CREATE INDEX IF NOT EXISTS event_guid_t ON event_row (guid, t);"
        "CREATE INDEX IF NOT EXISTS event_kind ON event_row (subsystem, feature, type);"
        "CREATE INDEX IF NOT EXISTS event_attempt ON event_row (attempt_id) WHERE attempt_id IS NOT NULL;"
        "CREATE INDEX IF NOT EXISTS event_trip ON event_row (trip_id) WHERE trip_id IS NOT NULL;"
        // The units the typed rows name: one row per unit and creature entry (0: a player), `low` its guid's counter.
        "CREATE TABLE IF NOT EXISTS unit ("
        "  id INTEGER PRIMARY KEY, guid TEXT NOT NULL, low INTEGER NOT NULL, entry INTEGER NOT NULL, name TEXT NOT NULL);"
        // A hit of a bot, its pet or its guardian. kind: 0 melee, 1 spell, 2 periodic, 3 other; flags: 1 killed, 2 critical,
        // 4 reflected; source: the pet or guardian that landed it (NULL: the bot).
        "CREATE TABLE IF NOT EXISTS damage_done (" BOT_ROW_COLS
        "  spell INTEGER, target INTEGER, amount INTEGER, absorbed INTEGER, kind INTEGER, flags INTEGER, source INTEGER);"
        "CREATE INDEX IF NOT EXISTS damage_done_guid_t ON damage_done (guid, t);"
        // A heal of a bot, its pet or its guardian. flags: 1 critical, 2 periodic.
        "CREATE TABLE IF NOT EXISTS heal_done (" BOT_ROW_COLS
        "  spell INTEGER, target INTEGER, amount INTEGER, effective INTEGER, absorbed INTEGER, flags INTEGER, target_hp INTEGER,"
        "  target_max_hp INTEGER, source INTEGER);"
        "CREATE INDEX IF NOT EXISTS heal_done_guid_t ON heal_done (guid, t);"
        // A hit on a bot. The multipliers are in millionths, the percents in thousandths; the columns from `clean` on are a
        // melee swing's (NULL for any other hit).
        "CREATE TABLE IF NOT EXISTS damage_taken (" BOT_ROW_COLS
        "  source INTEGER, spell INTEGER, school INTEGER, kind TEXT, outcome TEXT, original INTEGER, damage INTEGER,"
        "  damage_mult INTEGER, health_mult INTEGER, health_removed INTEGER, overkill INTEGER, absorbed INTEGER, absorbs TEXT,"
        "  blocked INTEGER, resisted INTEGER, staggered INTEGER, own_absorbed INTEGER, hp INTEGER, max_hp INTEGER, killed INTEGER,"
        "  clean INTEGER, armor INTEGER, vers_dr INTEGER, taken_auras TEXT, block_pct INTEGER, crit_block_pct INTEGER,"
        "  parry_pct INTEGER, dodge_pct INTEGER, front INTEGER, cast_no_defense INTEGER);"
        "CREATE INDEX IF NOT EXISTS damage_taken_guid_t ON damage_taken (guid, t);"
        // A white hit of a bot with what made its size. The multipliers phys_pct, auto_pct and total_pct are in millionths; ap,
        // vers_pct, crit_pct and primary_stat in thousandths.
        "CREATE TABLE IF NOT EXISTS damage_white (" BOT_ROW_COLS
        "  spell INTEGER, hand TEXT, outcome TEXT, original INTEGER, absorbed INTEGER, target INTEGER, ap INTEGER, phys_pct INTEGER,"
        "  auto_pct INTEGER, total_pct INTEGER, vers_pct INTEGER, crit_pct INTEGER, crit_rating INTEGER, primary_stat INTEGER,"
        "  auras TEXT);"
        "CREATE INDEX IF NOT EXISTS damage_white_guid_t ON damage_white (guid, t);"
        // A white hit of a bot's pet or guardian (`source`), on the bot.
        "CREATE TABLE IF NOT EXISTS damage_pet_white (" BOT_ROW_COLS
        "  source INTEGER, target INTEGER, outcome TEXT, original INTEGER, absorbed INTEGER);"
        "CREATE INDEX IF NOT EXISTS damage_pet_white_guid_t ON damage_pet_white (guid, t);"
        // The party healer's projection of one member. Every percent, share and scale is in thousandths.
        "CREATE TABLE IF NOT EXISTS heal_projection (" BOT_ROW_COLS
        "  member INTEGER, now_pct INTEGER, projected_pct INTEGER, loss_pct INTEGER, random_hit_pct INTEGER, rate_loss_pct INTEGER,"
        "  due_pct INTEGER, melee_pct INTEGER, swings INTEGER, arriving_pct INTEGER, arriving INTEGER, periodic_pct INTEGER,"
        "  stagger_pct INTEGER, own_shield_pct INTEGER, own_heal_spell INTEGER, own_heal_pct INTEGER, cast_pct INTEGER,"
        "  health_share INTEGER, health_share_other INTEGER, stagger_left INTEGER, hits_scale INTEGER, sure_pct INTEGER,"
        "  heal_rate_pct_per_sec INTEGER, look_ahead_ms INTEGER, party_incoming_6s_pct INTEGER, pack_arrivals_3s INTEGER,"
        "  periodic TEXT, attempt_id INTEGER, trip_id INTEGER);"
        "CREATE INDEX IF NOT EXISTS heal_projection_guid_t ON heal_projection (guid, t);"
        // Every player of an instance a bot is in, at a fixed interval. The position is in hundredths of a yard, o in thousandths
        // of a radian; flags: 1 alive, 2 moving, 4 in combat, 8 casting, 16 channeling; spell: what it casts or channels;
        // target: the unit it attacks.
        "CREATE TABLE IF NOT EXISTS member_sample ("
        "  run_id INTEGER NOT NULL, t INTEGER NOT NULL, guid INTEGER NOT NULL, instance_id INTEGER, map INTEGER, x INTEGER,"
        "  y INTEGER, z INTEGER, o INTEGER, hp INTEGER, max_hp INTEGER, flags INTEGER, spell INTEGER, target INTEGER);"
        "CREATE INDEX IF NOT EXISTS member_sample_guid_t ON member_sample (guid, t);"
        // Every creature in combat with a player of such an instance, at a fixed interval: `unit` its row, flags: 2 moving,
        // 8 casting, 16 channeling, 32 an encounter's boss, 64 stunned, confused or fleeing.
        "CREATE TABLE IF NOT EXISTS creature_sample ("
        "  run_id INTEGER NOT NULL, t INTEGER NOT NULL, instance_id INTEGER, unit INTEGER NOT NULL, x INTEGER, y INTEGER, z INTEGER,"
        "  o INTEGER, hp INTEGER, max_hp INTEGER, flags INTEGER, spell INTEGER, target INTEGER);"
        "CREATE INDEX IF NOT EXISTS creature_sample_instance_t ON creature_sample (instance_id, t);"
        // The beneficial auras of every player of such an instance, passive ones left out: a row when one is there as the player
        // comes in (what 3), is applied (0), changes its stacks (1) or ends (2). `id` is of the events' counter: an aura stands at a
        // hit when its last row before the hit's id is no end. duration_ms: what is left of it (-1: no end), caster: NULL its own.
        "CREATE TABLE IF NOT EXISTS member_aura ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, t INTEGER NOT NULL, guid INTEGER NOT NULL, instance_id INTEGER,"
        "  spell INTEGER NOT NULL, what INTEGER NOT NULL, stacks INTEGER, duration_ms INTEGER, caster INTEGER);"
        "CREATE INDEX IF NOT EXISTS member_aura_guid_t ON member_aura (guid, t);"
        // One creature's fight with the players of such an instance, INSERTed when it enters combat and UPDATEd at its end:
        // end_by killed / evaded / despawned / yielded / unloaded, reason an evade's cause, killer the unit whose blow it was.
        "CREATE TABLE IF NOT EXISTS creature_combat ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, instance_id INTEGER NOT NULL, unit INTEGER NOT NULL, boss INTEGER NOT NULL,"
        "  begin_ms INTEGER NOT NULL, begin_hp INTEGER, max_hp INTEGER, begin_x REAL, begin_y REAL, begin_z REAL, end_ms INTEGER,"
        "  end_by TEXT, reason TEXT, end_hp INTEGER, end_x REAL, end_y REAL, end_z REAL, killer INTEGER);"
        "CREATE INDEX IF NOT EXISTS creature_combat_instance ON creature_combat (instance_id, begin_ms);"
        // Why such a fight began, one row per `creature_combat` row: how notice (it came within notice_yd, the range that counts both
        // combat reaches) / assist (caller called it) / aid (it helps caller) / other (a blow, a spell or a script), the enemy that brought it in (a member, a
        // pet, a totem), that one's owner's guid and its distance and place.
        "CREATE TABLE IF NOT EXISTS creature_woken ("
        "  combat INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, instance_id INTEGER NOT NULL, how TEXT NOT NULL, enemy INTEGER, owner INTEGER,"
        "  enemy_yd REAL, enemy_x REAL, enemy_y REAL, notice_yd REAL, caller INTEGER);"
        // One keystone run, INSERTed when its timer starts and UPDATEd at its end: result in_time / over_time / abandoned /
        // unloaded / server_stopped; run_ended_by the reason of the party's own run end (`Group.run.end`).
        "CREATE TABLE IF NOT EXISTS keystone_run ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, instance_id INTEGER NOT NULL, map INTEGER NOT NULL,"
        "  challenge_mode INTEGER NOT NULL, level INTEGER NOT NULL, party TEXT NOT NULL, route TEXT, started_ms INTEGER NOT NULL,"
        "  limit_ms INTEGER NOT NULL, ended_ms INTEGER, result TEXT, elapsed_ms INTEGER, penalty_ms INTEGER, deaths INTEGER,"
        "  forces INTEGER, forces_need INTEGER, run_ended_by TEXT);"
        "CREATE TABLE IF NOT EXISTS keystone_member ("
        "  keystone_run INTEGER NOT NULL, guid INTEGER NOT NULL, name TEXT NOT NULL, race INTEGER, class INTEGER, spec INTEGER,"
        "  role TEXT, item_level REAL, is_bot INTEGER NOT NULL, PRIMARY KEY (keystone_run, guid));"
        // The spans. A step is one row per (character, guide, step index), kept across logins and runs.
        // An attempt / trip / hop row is INSERTed when it opens (ended_ms NULL) and UPDATEd when it closes.
        "CREATE TABLE IF NOT EXISTS step ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, guide TEXT NOT NULL, step_index INTEGER NOT NULL,"
        "  zygor_step INTEGER, action TEXT, quest_id INTEGER, UNIQUE (guid, guide, step_index));"
        "CREATE TABLE IF NOT EXISTS attempt ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, step_id INTEGER, run_id INTEGER NOT NULL,"
        "  opened_ms INTEGER NOT NULL, opened_by TEXT NOT NULL, ended_ms INTEGER, ended_by TEXT, reason TEXT,"
        "  framework_attempts INTEGER, target_npc INTEGER, target_go INTEGER, target_item INTEGER," BOT_TOTALS_COLS ");"
        "CREATE INDEX IF NOT EXISTS attempt_step ON attempt (step_id);"
        "CREATE INDEX IF NOT EXISTS attempt_guid ON attempt (guid, opened_ms);"
        "CREATE TABLE IF NOT EXISTS trip ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, attempt_id INTEGER, run_id INTEGER NOT NULL, trip_no INTEGER,"
        "  site TEXT, opened_ms INTEGER NOT NULL, ended_ms INTEGER, outcome TEXT, detail TEXT,"
        "  from_uimap INTEGER, to_uimap INTEGER, to_map INTEGER, to_x REAL, to_y REAL, to_z REAL, cost_s REAL,"
        "  hops INTEGER, hops_done INTEGER, replans INTEGER," BOT_TOTALS_COLS ");"
        "CREATE INDEX IF NOT EXISTS trip_attempt ON trip (attempt_id);"
        "CREATE INDEX IF NOT EXISTS trip_guid ON trip (guid, opened_ms);"
        "CREATE TABLE IF NOT EXISTS hop ("
        "  id INTEGER PRIMARY KEY, trip_id INTEGER NOT NULL, hop INTEGER NOT NULL, kind TEXT, edge_id INTEGER, title TEXT,"
        "  opened_ms INTEGER NOT NULL, ended_ms INTEGER, outcome TEXT, how TEXT," BOT_TOTALS_COLS ");"
        "CREATE INDEX IF NOT EXISTS hop_trip ON hop (trip_id);"
        // One row per stretch of a bot's timeline with one goal, situation, target, activity and movement
        // command; a segment never crosses an attempt/trip/hop boundary.
        "CREATE TABLE IF NOT EXISTS segment ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, run_id INTEGER NOT NULL, attempt_id INTEGER, trip_id INTEGER,"
        "  hop_id INTEGER, opened_ms INTEGER NOT NULL, ended_ms INTEGER, ended_by TEXT, goal TEXT, situation TEXT,"
        "  target_guid INTEGER, target_entry INTEGER, activity TEXT," BOT_TOTALS_COLS ", path_result INTEGER, path_left_yd REAL);"
        "CREATE INDEX IF NOT EXISTS segment_guid ON segment (guid, opened_ms);"
        "CREATE INDEX IF NOT EXISTS segment_trip ON segment (trip_id);"
        "CREATE INDEX IF NOT EXISTS segment_attempt ON segment (attempt_id);"
        // One boss encounter pull (BotEncounterReport), its rows written once at the encounter's end. Amounts are
        // 64-bit integers, *_ms UTC epoch ms, guid the player's guid counter.
        "CREATE TABLE IF NOT EXISTS encounter ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, map INTEGER NOT NULL, instance_id INTEGER NOT NULL,"
        "  difficulty INTEGER NOT NULL, encounter_id INTEGER NOT NULL, name TEXT NOT NULL, lfg_dungeon INTEGER NOT NULL,"
        "  group_size INTEGER NOT NULL, opened_ms INTEGER NOT NULL, ended_ms INTEGER NOT NULL, result TEXT NOT NULL);"
        "CREATE TABLE IF NOT EXISTS encounter_player ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, name TEXT NOT NULL, class INTEGER, spec INTEGER, role TEXT,"
        "  queued_role TEXT, is_bot INTEGER NOT NULL, strategy TEXT NOT NULL, item_level REAL, present_ms INTEGER NOT NULL,"
        "  active_ms INTEGER NOT NULL, deaths INTEGER NOT NULL, PRIMARY KEY (encounter, guid));"
        "CREATE TABLE IF NOT EXISTS encounter_spell ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, source_entry INTEGER NOT NULL, spell INTEGER NOT NULL,"
        "  kind TEXT NOT NULL, amount INTEGER NOT NULL, overkill INTEGER NOT NULL, absorbed INTEGER NOT NULL,"
        "  overheal INTEGER NOT NULL, hits INTEGER NOT NULL, crits INTEGER NOT NULL, max_hit INTEGER NOT NULL,"
        "  UNIQUE (encounter, guid, source_entry, spell, kind));"
        "CREATE TABLE IF NOT EXISTS encounter_target ("
        "  encounter INTEGER NOT NULL, target_guid INTEGER NOT NULL, entry INTEGER NOT NULL, name TEXT NOT NULL,"
        "  max_health INTEGER NOT NULL, health_start INTEGER NOT NULL, health_end INTEGER NOT NULL,"
        "  damage_all INTEGER NOT NULL, damage_players INTEGER NOT NULL, healed INTEGER NOT NULL, killed INTEGER NOT NULL);"
        "CREATE INDEX IF NOT EXISTS encounter_target_enc ON encounter_target (encounter);"
        "CREATE TABLE IF NOT EXISTS encounter_death ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, t_ms INTEGER NOT NULL, spell INTEGER NOT NULL,"
        "  killer_entry INTEGER NOT NULL, killer_name TEXT NOT NULL);"
        "CREATE INDEX IF NOT EXISTS encounter_death_enc ON encounter_death (encounter);"
        // An encounter's own lines (BotEncounterReport::Note): t_ms since the pull, a key, a number and a text.
        "CREATE TABLE IF NOT EXISTS encounter_note ("
        "  encounter INTEGER NOT NULL, t_ms INTEGER NOT NULL, key TEXT NOT NULL, value REAL NOT NULL, text TEXT NOT NULL);"
        "CREATE INDEX IF NOT EXISTS encounter_note_enc ON encounter_note (encounter);"
        // The auras a player received during the encounter: per (player, spell, source player, source pet entry) the
        // applications and the uptime in ms; self = the player's own aura (source_guid = guid), with its refreshes and
        // sources (BotEncounterReport's class comment).
        "CREATE TABLE IF NOT EXISTS encounter_aura ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, spell INTEGER NOT NULL, source_guid INTEGER NOT NULL,"
        "  source_entry INTEGER NOT NULL, source_name TEXT NOT NULL, applications INTEGER NOT NULL, uptime_ms INTEGER NOT NULL,"
        "  self INTEGER NOT NULL DEFAULT 0, refreshes INTEGER NOT NULL DEFAULT 0, sources TEXT NOT NULL DEFAULT '');"
        "CREATE INDEX IF NOT EXISTS encounter_aura_enc ON encounter_aura (encounter);"
        "CREATE VIEW IF NOT EXISTS event AS"
        " SELECT id, run_id, t, guid, subsystem, feature, type, by, map, x, y, z, level, payload, attempt_id, trip_id, instance_id"
        " FROM event_row"
        BOT_ROW_VIEW("damage", "done", "NULL, NULL",
            BOT_JSON_NUM("spell", "d.spell") "," BOT_JSON_STR("target", "u.name") "," BOT_JSON_STR("target_guid", "u.guid") ","
            BOT_JSON_NUM("target_entry", "u.entry") "," BOT_JSON_NUM("amount", "d.amount") "," BOT_JSON_NUM("absorbed", "d.absorbed") ","
            BOT_JSON_STR("kind", "CASE d.kind WHEN 0 THEN 'melee' WHEN 1 THEN 'spell' WHEN 2 THEN 'periodic' ELSE 'other' END") ","
            BOT_JSON_BOOL("killed", "d.flags & 1") "," BOT_JSON_BOOL("crit", "d.flags & 2")
            "'||iif(d.source IS NULL, '', '," BOT_JSON_STR("source", "s.name") "," BOT_JSON_NUM("source_entry", "s.entry") "')"
            "||iif(d.flags & 4, ',\"reflected\":true', '')||'")
        "damage_done d LEFT JOIN unit u ON u.id = d.target LEFT JOIN unit s ON s.id = d.source"
        BOT_ROW_VIEW("heal", "done", "NULL, NULL",
            BOT_JSON_NUM("spell", "d.spell") "," BOT_JSON_STR("target", "u.name") "," BOT_JSON_STR("target_guid", "u.guid") ","
            BOT_JSON_NUM("target_entry", "u.entry") "," BOT_JSON_NUM("amount", "d.amount") "," BOT_JSON_NUM("effective", "d.effective") ","
            BOT_JSON_NUM("overheal", "max(0, max(0, d.amount - d.absorbed) - d.effective)") ","
            BOT_JSON_NUM("absorbed", "d.absorbed") "," BOT_JSON_BOOL("crit", "d.flags & 1") "," BOT_JSON_BOOL("periodic", "d.flags & 2") ","
            BOT_JSON_NUM("target_hp", "d.target_hp") "," BOT_JSON_NUM("target_max_hp", "d.target_max_hp") ","
            BOT_JSON_NUM("target_hp_pct", "100.0 * d.target_hp / d.target_max_hp")
            "'||iif(d.source IS NULL, '', '," BOT_JSON_STR("source", "s.name") "," BOT_JSON_NUM("source_entry", "s.entry") "')||'")
        "heal_done d LEFT JOIN unit u ON u.id = d.target LEFT JOIN unit s ON s.id = d.source"
        BOT_ROW_VIEW("damage", "taken", "NULL, NULL",
            BOT_JSON_STR("source", "s.name") "," BOT_JSON_STR("source_guid", "s.guid") ","
            BOT_JSON_NUM("source_entry", "coalesce(s.entry, 0)") "," BOT_JSON_NUM("spell", "d.spell") "," BOT_JSON_NUM("school", "d.school") ","
            BOT_JSON_STR("kind", "d.kind") "," BOT_JSON_STR("outcome", "d.outcome") "," BOT_JSON_NUM("original", "d.original") ","
            BOT_JSON_NUM("damage", "d.damage") "," BOT_JSON_MICRO("damage_mult", "damage_mult") ","
            BOT_JSON_MICRO("health_mult", "health_mult") "," BOT_JSON_NUM("health_removed", "d.health_removed") ","
            BOT_JSON_NUM("overkill", "d.overkill") "," BOT_JSON_NUM("absorbed", "d.absorbed") "," BOT_JSON_STR("absorbs", "d.absorbs") ","
            BOT_JSON_NUM("blocked", "d.blocked") "," BOT_JSON_NUM("resisted", "d.resisted") "," BOT_JSON_NUM("staggered", "d.staggered") ","
            BOT_JSON_NUM("own_absorbed", "d.own_absorbed") "," BOT_JSON_NUM("hp", "d.hp") "," BOT_JSON_NUM("max_hp", "d.max_hp") ","
            BOT_JSON_BOOL("killed", "d.killed")
            "'||iif(d.clean IS NULL, '', '," BOT_JSON_NUM("clean", "d.clean") "," BOT_JSON_NUM("armor", "d.armor") ","
            BOT_JSON_MILLI("vers_dr", "vers_dr") "," BOT_JSON_STR("taken_auras", "d.taken_auras") "," BOT_JSON_MILLI("block_pct", "block_pct") ","
            BOT_JSON_MILLI("crit_block_pct", "crit_block_pct") "," BOT_JSON_MILLI("parry_pct", "parry_pct") ","
            BOT_JSON_MILLI("dodge_pct", "dodge_pct") "," BOT_JSON_BOOL("front", "d.front") ","
            BOT_JSON_BOOL("cast_no_defense", "d.cast_no_defense") "')||'")
        "damage_taken d LEFT JOIN unit s ON s.id = d.source"
        BOT_ROW_VIEW("damage", "white", "NULL, NULL",
            BOT_JSON_NUM("spell", "d.spell") "," BOT_JSON_STR("hand", "d.hand") "," BOT_JSON_STR("outcome", "d.outcome") ","
            BOT_JSON_NUM("original", "d.original") "," BOT_JSON_NUM("absorbed", "d.absorbed") "," BOT_JSON_NUM("target_entry", "u.entry") ","
            BOT_JSON_MILLI("ap", "ap") "," BOT_JSON_MICRO("phys_pct", "phys_pct") "," BOT_JSON_MICRO("auto_pct", "auto_pct") ","
            BOT_JSON_MICRO("total_pct", "total_pct") "," BOT_JSON_MILLI("vers_pct", "vers_pct") "," BOT_JSON_MILLI("crit_pct", "crit_pct") ","
            BOT_JSON_NUM("crit_rating", "d.crit_rating") "," BOT_JSON_MILLI("primary", "primary_stat") "," BOT_JSON_STR("auras", "d.auras"))
        "damage_white d LEFT JOIN unit u ON u.id = d.target"
        BOT_ROW_VIEW("damage", "pet_white", "NULL, NULL",
            BOT_JSON_STR("caster", "s.name") "," BOT_JSON_NUM("caster_entry", "s.entry") "," BOT_JSON_STR("outcome", "d.outcome") ","
            BOT_JSON_NUM("original", "d.original") "," BOT_JSON_NUM("absorbed", "d.absorbed") "," BOT_JSON_NUM("target_entry", "u.entry"))
        "damage_pet_white d LEFT JOIN unit u ON u.id = d.target LEFT JOIN unit s ON s.id = d.source"
        BOT_ROW_VIEW("heal", "projection", "d.attempt_id, d.trip_id",
            BOT_JSON_STR("member", "u.name") "," BOT_JSON_NUM("member_guid", "u.low") "," BOT_JSON_MILLI("now_pct", "now_pct") ","
            BOT_JSON_MILLI("projected_pct", "projected_pct") "," BOT_JSON_MILLI("loss_pct", "loss_pct") ","
            BOT_JSON_MILLI("random_hit_pct", "random_hit_pct") "," BOT_JSON_MILLI("rate_loss_pct", "rate_loss_pct") ","
            BOT_JSON_MILLI("due_pct", "due_pct") "," BOT_JSON_MILLI("melee_pct", "melee_pct") "," BOT_JSON_MILLI("swings", "swings") ","
            BOT_JSON_MILLI("arriving_pct", "arriving_pct") "," BOT_JSON_NUM("arriving", "d.arriving") ","
            BOT_JSON_MILLI("periodic_pct", "periodic_pct") "," BOT_JSON_MILLI("stagger_pct", "stagger_pct") ","
            BOT_JSON_MILLI("own_shield_pct", "own_shield_pct") "," BOT_JSON_NUM("own_heal_spell", "d.own_heal_spell") ","
            BOT_JSON_MILLI("own_heal_pct", "own_heal_pct") "," BOT_JSON_MILLI("cast_pct", "cast_pct") ","
            BOT_JSON_MILLI("health_share", "health_share") "," BOT_JSON_MILLI("health_share_other", "health_share_other") ","
            BOT_JSON_MILLI("stagger_left", "stagger_left") "," BOT_JSON_MILLI("hits_scale", "hits_scale") ","
            BOT_JSON_MILLI("sure_pct", "sure_pct") "," BOT_JSON_MILLI("heal_rate_pct_per_sec", "heal_rate_pct_per_sec") ","
            BOT_JSON_NUM("look_ahead_ms", "d.look_ahead_ms") "," BOT_JSON_MILLI("party_incoming_6s_pct", "party_incoming_6s_pct") ","
            BOT_JSON_NUM("pack_arrivals_3s", "d.pack_arrivals_3s") "," BOT_JSON_STR("periodic", "d.periodic"))
        "heal_projection d LEFT JOIN unit u ON u.id = d.member;";

    /// A typed table: its columns in the order of a BotRow's cells after the time, and which of them hold a text.
    struct RowDef
    {
        char const* Table;
        char const* Columns;
        uint64 Texts;           // bit n: cell n is an index into the buffer's texts
        bool Event;             // its rows are events: they start with what BotRow::Bot gives
        bool Id;                // its rows carry an id of the events' counter
    };

    constexpr std::size_t EVENT_CELLS = 8;      // the time and what BotRow::Bot gives
    constexpr uint64 Bits(std::initializer_list<std::size_t> cells)
    {
        uint64 out = 0;
        for (std::size_t cell : cells)
            out |= uint64(1) << cell;
        return out;
    }

    constexpr char const* EVENT_COLUMNS = "guid, instance_id, map, x, y, z, level, ";
    constexpr std::array<RowDef, BOT_ROW_TABLES> ROW_DEFS =
    {{
        { "damage_done", "spell, target, amount, absorbed, kind, flags, source", 0, true, true },
        { "heal_done", "spell, target, amount, effective, absorbed, flags, target_hp, target_max_hp, source", 0, true, true },
        { "damage_taken", "source, spell, school, kind, outcome, original, damage, damage_mult, health_mult, health_removed, overkill, "
            "absorbed, absorbs, blocked, resisted, staggered, own_absorbed, hp, max_hp, killed, clean, armor, vers_dr, taken_auras, "
            "block_pct, crit_block_pct, parry_pct, dodge_pct, front, cast_no_defense",
            Bits({ EVENT_CELLS + 3, EVENT_CELLS + 4, EVENT_CELLS + 12, EVENT_CELLS + 23 }), true, true },
        { "damage_white", "spell, hand, outcome, original, absorbed, target, ap, phys_pct, auto_pct, total_pct, vers_pct, crit_pct, "
            "crit_rating, primary_stat, auras", Bits({ EVENT_CELLS + 1, EVENT_CELLS + 2, EVENT_CELLS + 14 }), true, true },
        { "damage_pet_white", "source, target, outcome, original, absorbed", Bits({ EVENT_CELLS + 2 }), true, true },
        { "heal_projection", "member, now_pct, projected_pct, loss_pct, random_hit_pct, rate_loss_pct, due_pct, melee_pct, swings, "
            "arriving_pct, arriving, periodic_pct, stagger_pct, own_shield_pct, own_heal_spell, own_heal_pct, cast_pct, health_share, "
            "health_share_other, stagger_left, hits_scale, sure_pct, heal_rate_pct_per_sec, look_ahead_ms, party_incoming_6s_pct, "
            "pack_arrivals_3s, periodic, attempt_id, trip_id", Bits({ EVENT_CELLS + 26 }), true, true },
        { "member_sample", "guid, instance_id, map, x, y, z, o, hp, max_hp, flags, spell, target", 0, false, false },
        { "creature_sample", "instance_id, unit, x, y, z, o, hp, max_hp, flags, spell, target", 0, false, false },
        { "member_aura", "guid, instance_id, spell, what, stacks, duration_ms, caster", 0, false, true }
    }};

    constexpr std::size_t ColumnsIn(char const* list)
    {
        std::size_t n = 1;
        for (; *list; ++list)
            n += *list == ',' ? 1 : 0;
        return n;
    }

    /// The cells of a table's row: the time and one per column.
    constexpr std::array<std::size_t, BOT_ROW_TABLES> ROW_CELLS = []
    {
        std::array<std::size_t, BOT_ROW_TABLES> out{};
        for (std::size_t i = 0; i < BOT_ROW_TABLES; ++i)
            out[i] = ColumnsIn(ROW_DEFS[i].Columns) + (ROW_DEFS[i].Event ? EVENT_CELLS : 1);
        return out;
    }();
    static_assert(*std::max_element(ROW_CELLS.begin(), ROW_CELLS.end()) <= BotEventLog::MAX_ROW_CELLS);

    bool Exec(sqlite3* db, char const* sql)
    {
        char* err = nullptr;
        if (sqlite3_exec(db, sql, nullptr, nullptr, &err) == SQLITE_OK)
            return true;
        TC_LOG_ERROR("bots", "BotEventLog: `{:.80}` failed: {}", sql, err ? err : "?");
        sqlite3_free(err);
        return false;
    }

    int32 UserVersion(std::string const& path)
    {
        sqlite3* db = nullptr;
        int32 version = -1;
        if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK)
        {
            sqlite3_stmt* st = nullptr;
            if (sqlite3_prepare_v2(db, "PRAGMA user_version", -1, &st, nullptr) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW)
                version = sqlite3_column_int(st, 0);
            sqlite3_finalize(st);
        }
        sqlite3_close(db);
        return version;
    }

    /// First run's start (UTC epoch ms) of a file at the current schema; -1 when it has no `run` row.
    int64 FirstRunMs(std::string const& path)
    {
        sqlite3* db = nullptr;
        int64 first = -1;
        if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK)
        {
            sqlite3_stmt* st = nullptr;
            if (sqlite3_prepare_v2(db, "SELECT MIN(started_ms) FROM run", -1, &st, nullptr) == SQLITE_OK
                && sqlite3_step(st) == SQLITE_ROW && sqlite3_column_type(st, 0) != SQLITE_NULL)
                first = sqlite3_column_int64(st, 0);
            sqlite3_finalize(st);
        }
        sqlite3_close(db);
        return first;
    }

    /// A file is kept beside the new one, renamed with its version and the UTC time it was set aside (its
    /// -wal/-shm with it). `reason` completes the log line.
    void SetAside(std::string const& path, int32 version, std::string const& reason)
    {
        std::time_t const now = std::time(nullptr);
        std::tm utc{};
        gmtime_r(&now, &utc);
        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y%m%dT%H%M%SZ", &utc);
        std::string const aside = Trinity::StringFormat("{}.v{}.{}", path, version, stamp);
        std::error_code ec;
        for (char const* suffix : { "", "-wal", "-shm" })
            if (std::filesystem::exists(path + suffix, ec))
                std::filesystem::rename(path + suffix, aside + suffix, ec);
        TC_LOG_INFO("bots", "BotEventLog: {} {}; kept as {}", path, reason, aside);
    }

    /// True for `<base>.v<digits>.<YYYYmmddTHHMMSSZ>` exactly.
    bool IsAsideName(std::string const& name, std::string const& base)
    {
        std::string const prefix = base + ".v";
        if (name.size() <= prefix.size() || name.compare(0, prefix.size(), prefix) != 0)
            return false;
        size_t i = prefix.size();
        size_t const digits = i;
        while (i < name.size() && name[i] >= '0' && name[i] <= '9')
            ++i;
        if (i == digits || i >= name.size() || name[i] != '.')
            return false;
        std::string const stamp = name.substr(i + 1);
        if (stamp.size() != 16 || stamp[8] != 'T' || stamp[15] != 'Z')
            return false;
        for (size_t k = 0; k < 15; ++k)
            if (k != 8 && (stamp[k] < '0' || stamp[k] > '9'))
                return false;
        return true;
    }

    /// Removes all but the newest `keep` set-aside files (by stamp) with their -wal/-shm.
    void PruneAsides(std::string const& path, int32 keep)
    {
        if (keep <= 0)
            return;
        namespace fs = std::filesystem;
        std::error_code ec;
        fs::path const file(path);
        fs::path dir = file.parent_path();
        if (dir.empty())
            dir = ".";
        std::string const base = file.filename().string();
        std::vector<std::pair<std::string, fs::path>> asides;      // stamp, path
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        {
            std::string const name = it->path().filename().string();
            if (IsAsideName(name, base))
                asides.emplace_back(name.substr(name.rfind('.') + 1), it->path());
        }
        if (ec)
            TC_LOG_ERROR("bots", "BotEventLog: cannot list {}: {}", dir.string(), ec.message());
        if (asides.size() <= size_t(keep))
            return;
        std::sort(asides.begin(), asides.end());
        for (size_t i = 0; i + size_t(keep) < asides.size(); ++i)
        {
            fs::path const& victim = asides[i].second;
            for (char const* suffix : { "", "-wal", "-shm" })
            {
                std::error_code rc;
                fs::path const target = victim.string() + suffix;
                if (fs::exists(target, rc) && !fs::remove(target, rc) && rc)
                    TC_LOG_ERROR("bots", "BotEventLog: cannot remove {}: {}", target.string(), rc.message());
            }
            TC_LOG_INFO("bots", "BotEventLog: removed {} (Bot.EventLog.KeepFiles = {})", victim.string(), keep);
        }
    }
}

char const* BotActivityClassName(BotActivityClass c)
{
    switch (c)
    {
        case BotActivityClass::Dead:         return "dead";
        case BotActivityClass::Transit:      return "transit";
        case BotActivityClass::Combat:       return "combat";
        case BotActivityClass::Retreat:      return "retreat";
        case BotActivityClass::Rest:         return "rest";
        case BotActivityClass::Cast:         return "cast";
        case BotActivityClass::Walking:      return "walking";
        case BotActivityClass::MovingOther:  return "moving_other";
        case BotActivityClass::Standing:     return "standing";
        case BotActivityClass::Unclassified: return "unclassified";
        case BotActivityClass::Count:        break;
    }
    return "unclassified";
}

int64 BotEventLog::NowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

BotEventLog* BotEventLog::instance()
{
    static BotEventLog log;
    return &log;
}

BotEventLog::~BotEventLog()
{
    Stop();
}

void BotEventLog::Start()
{
    if (_running.load())
        return;

    int32 const level = sBotConfig->EventLog.Level;
    if (level <= 0)
    {
        TC_LOG_INFO("bots", "BotEventLog: off (Bot.EventLog.Level = {})", level);
        return;
    }

    StartAt(sBotConfig->EventLog.File, sBotConfig->EventLog.MaxAgeDays, sBotConfig->EventLog.KeepFiles, sBotConfig->EventLog.HealAmounts);
}

bool BotEventLog::StartAt(std::string const& path, int32 maxAgeDays, int32 keepFiles, bool healAmounts)
{
    if (_running.load() || !Open(path, maxAgeDays, keepFiles))
        return false;

    _healAmounts.store(healAmounts);
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _stop = false;
        _queue = Batch();
        _queuedRows = 0;
        _unitIds.clear();
        _dropped = 0;
    }
    _running.store(true);
    _writer = std::thread(&BotEventLog::WriterLoop, this);
    TC_LOG_INFO("bots", "BotEventLog: writing {} (schema v{}, run {})", path, SCHEMA_VERSION, _runId);
    return true;
}

bool BotEventLog::Open(std::string const& path, int32 maxAgeDays, int32 keepFiles)
{
    std::error_code ec;
    if (std::filesystem::exists(path, ec))
    {
        int32 const version = UserVersion(path);
        if (version != SCHEMA_VERSION)
            SetAside(path, version, Trinity::StringFormat("was written under schema v{} (this build writes v{})",
                version, SCHEMA_VERSION));
        else if (maxAgeDays > 0)
        {
            int64 const first = FirstRunMs(path);
            int64 const ageMs = NowMs() - first;
            if (first >= 0 && ageMs > int64(maxAgeDays) * 86400000)
                SetAside(path, version, Trinity::StringFormat("first run {} days ago, past Bot.EventLog.MaxAgeDays = {}",
                    ageMs / 86400000, maxAgeDays));
        }
    }
    PruneAsides(path, keepFiles);

    if (sqlite3_open_v2(path.c_str(), &_db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) != SQLITE_OK)
    {
        TC_LOG_ERROR("bots", "BotEventLog: cannot open {}: {}; the event log is off", path, _db ? sqlite3_errmsg(_db) : "?");
        Close();
        return false;
    }

    sqlite3_busy_timeout(_db, 2000);    // a reader's checkpoint, never another writer
    // Every bot's rows go to a place of their own in each index, so a commit writes many pages again and again: the pages
    // stay in the cache (64 MiB) and are copied into the file once in 16000 WAL pages.
    if (!Exec(_db, "PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL; PRAGMA cache_size=-65536; PRAGMA wal_autocheckpoint=16000;")
        || !Exec(_db, SCHEMA_SQL)
        || !Exec(_db, Trinity::StringFormat("PRAGMA user_version = {}", SCHEMA_VERSION).c_str()))
    {
        Close();
        return false;
    }

    auto const lastId = [this](char const* table)
    {
        sqlite3_stmt* max = nullptr;
        int64 last = 0;
        if (sqlite3_prepare_v2(_db, Trinity::StringFormat("SELECT COALESCE(MAX(id), 0) FROM {}", table).c_str(), -1, &max, nullptr) == SQLITE_OK
            && sqlite3_step(max) == SQLITE_ROW)
            last = sqlite3_column_int64(max, 0);
        sqlite3_finalize(max);
        return last;
    };
    for (auto const& [table, counter] : { std::pair<char const*, std::atomic<uint64>*>{ "attempt", &_lastAttempt },
            { "trip", &_lastTrip }, { "hop", &_lastHop }, { "segment", &_lastSegment }, { "encounter", &_lastEncounter },
            { "keystone_run", &_lastKeystoneRun }, { "creature_combat", &_lastCreatureCombat } })
        counter->store(uint64(lastId(table)));
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _lastUnit = lastId("unit");
        _lastEvent = lastId("event_row");
        for (RowDef const& def : ROW_DEFS)
            if (def.Id)
                _lastEvent = std::max(_lastEvent, lastId(def.Table));
    }

    sqlite3_stmt* run = nullptr;
    if (sqlite3_prepare_v2(_db, "INSERT INTO run (started_ms, build) VALUES (?, ?)", -1, &run, nullptr) != SQLITE_OK)
    {
        Close();
        return false;
    }
    sqlite3_bind_int64(run, 1, NowMs());
    sqlite3_bind_text(run, 2, GitRevision::GetHash(), -1, SQLITE_TRANSIENT);
    bool const inserted = sqlite3_step(run) == SQLITE_DONE;
    sqlite3_finalize(run);
    if (!inserted)
    {
        Close();
        return false;
    }
    _runId = sqlite3_last_insert_rowid(_db);

    if (sqlite3_prepare_v2(_db,
            "INSERT INTO event_row (run_id, t, guid, subsystem, feature, type, by, map, x, y, z, level, payload, attempt_id, trip_id, "
            "instance_id, id) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)", -1, &_insertEvent, nullptr) != SQLITE_OK
        || sqlite3_prepare_v2(_db, "INSERT INTO unit (id, guid, low, entry, name) VALUES (?, ?, ?, ?, ?)", -1, &_insertUnit, nullptr) != SQLITE_OK
        || sqlite3_prepare_v2(_db, "INSERT OR REPLACE INTO bot (guid, name, race, class) VALUES (?, ?, ?, ?)", -1,
            &_upsertBot, nullptr) != SQLITE_OK)
    {
        TC_LOG_ERROR("bots", "BotEventLog: cannot prepare the inserts: {}", sqlite3_errmsg(_db));
        Close();
        return false;
    }
    for (std::size_t i = 0; i < BOT_ROW_TABLES; ++i)
    {
        RowDef const& def = ROW_DEFS[i];
        std::string marks = "?, ?";
        for (std::size_t cell = def.Id ? 0 : 1; cell < ROW_CELLS[i]; ++cell)
            marks += ", ?";
        std::string const sql = Trinity::StringFormat("INSERT INTO {} (run_id, {}t, {}{}) VALUES ({})", def.Table, def.Id ? "id, " : "",
            def.Event ? EVENT_COLUMNS : "", def.Columns, marks);
        if (sqlite3_prepare_v2(_db, sql.c_str(), -1, &_insertRow[i], nullptr) != SQLITE_OK)
        {
            TC_LOG_ERROR("bots", "BotEventLog: cannot prepare `{:.80}`: {}", sql, sqlite3_errmsg(_db));
            Close();
            return false;
        }
    }
    _botsSeen.clear();
    return true;
}

void BotEventLog::Stop()
{
    if (!_running.exchange(false))
        return;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _stop = true;
    }
    _wake.notify_one();
    if (_writer.joinable())
        _writer.join();
    Close();
}

void BotEventLog::Close()
{
    sqlite3_finalize(_insertEvent);
    sqlite3_finalize(_upsertBot);
    sqlite3_finalize(_insertUnit);
    _insertUnit = nullptr;
    for (sqlite3_stmt*& st : _insertRow)
    {
        sqlite3_finalize(st);
        st = nullptr;
    }
    for (auto& [sql, st] : _spanStmts)
        sqlite3_finalize(st);
    _spanStmts.clear();
    _insertEvent = nullptr;
    _upsertBot = nullptr;
    if (_db)
        sqlite3_close(_db);
    _db = nullptr;
}

void BotEventLog::Push(Record&& record)
{
    std::lock_guard<std::mutex> lock(_mutex);
    if (_stop)
        return;
    if (_queue.Records.size() + _queuedRows >= MAX_QUEUED)
    {
        ++_dropped;
        return;
    }
    if (!record.Sql)
        record.Id = ++_lastEvent;
    _queue.Records.push_back(std::move(record));
}

std::size_t BotEventLog::UnitKeyHash::operator()(UnitKey const& key) const
{
    return std::hash<ObjectGuid>()(key.Guid) ^ (std::size_t(key.Entry) * 0x9E3779B97F4A7C15ull);
}

int64 BotEventLog::UnitIdLocked(Unit const* unit)
{
    // A server that runs for days names every creature its bots met: past this many the ids start over, and a unit
    // named again gets a second row.
    constexpr std::size_t MAX_UNITS = 200000;
    if (_unitIds.size() >= MAX_UNITS)
        _unitIds.clear();
    // Player::GetEntry is 0: a creature that takes another entry is another row, under its new name.
    auto const [itr, added] = _unitIds.try_emplace(UnitKey{ unit->GetGUID(), unit->GetEntry() }, 0);
    if (added)
    {
        itr->second = ++_lastUnit;
        _queue.Units.push_back({ itr->second, unit->GetGUID(), unit->GetEntry(), unit->GetName() });
    }
    return itr->second;
}

int64 BotEventLog::UnitIdLocked(ObjectGuid const& guid)
{
    auto const [itr, added] = _unitIds.try_emplace(UnitKey{ guid, guid.GetEntry() }, 0);
    if (added)
    {
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(guid.GetEntry());
        itr->second = ++_lastUnit;
        _queue.Units.push_back({ itr->second, guid, guid.GetEntry(), info ? info->Name : std::string() });
    }
    return itr->second;
}

uint64 BotEventLog::UnitId(Unit const* unit)
{
    if (!unit || !Enabled())
        return 0;
    std::lock_guard<std::mutex> lock(_mutex);
    return _stop ? 0 : uint64(UnitIdLocked(unit));
}

void BotEventLog::PushRow(BotRowTable table, int64* cells, std::size_t count, RowUnit const* units, std::size_t unitCount,
    RowText* texts, std::size_t textCount)
{
    std::size_t const index = std::size_t(table);
    ASSERT(count == ROW_CELLS[index], "BotEventLog: a row of %s has %zu cells, not %zu", ROW_DEFS[index].Table, ROW_CELLS[index], count);

    std::lock_guard<std::mutex> lock(_mutex);
    if (_stop)
        return;
    if (_queue.Records.size() + _queuedRows >= MAX_QUEUED)
    {
        ++_dropped;
        return;
    }
    RowBuffer& rows = _queue.Rows[index];
    for (std::size_t i = 0; i < unitCount; ++i)
        cells[units[i].Cell] = units[i].Who ? UnitIdLocked(units[i].Who) : UnitIdLocked(units[i].Departed);
    for (std::size_t i = 0; i < textCount; ++i)
    {
        cells[texts[i].Cell] = int64(rows.Texts.size());
        rows.Texts.push_back(std::move(texts[i].Text));
    }
    if (ROW_DEFS[index].Id)
        rows.Cells.push_back(++_lastEvent);
    rows.Cells.insert(rows.Cells.end(), cells, cells + count);
    ++rows.Rows;
    ++_queuedRows;
}

void BotEventLog::PushSql(char const* sql, std::vector<SqlVal>&& args)
{
    Record r;
    r.Sql = sql;
    r.Args = std::move(args);
    Push(std::move(r));
}

void BotEventLog::SetRunLabel(std::string label)
{
    if (!Enabled())
        return;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _runLabel = label;
    }
    std::vector<SqlVal> args;
    args.push_back(SqlVal::Str(label));
    args.push_back(SqlVal::RunId());
    PushSql("UPDATE run SET label = ? WHERE run_id = ?", std::move(args));
}

std::string BotEventLog::GetRunLabel() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _runLabel;
}

void BotEventLog::WriterLoop()
{
    // Swapped with the queue, so both keep the space their rows took.
    Batch batch;
    for (;;)
    {
        uint64 dropped = 0;
        bool stop = false;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _wake.wait_for(lock, FLUSH_MS, [this] { return _stop; });
            std::swap(batch, _queue);
            _queuedRows = 0;
            dropped = _dropped;
            _dropped = 0;
            stop = _stop;
        }

        if (dropped)
        {
            Record r;
            r.T = NowMs();
            r.Subsystem = "Debug";
            r.Feature = "eventlog";
            r.Type = "dropped";
            r.By = "framework";
            r.Payload = Trinity::StringFormat("{{\"n\":{},\"max_queued\":{}}}", dropped, MAX_QUEUED);
            {
                std::lock_guard<std::mutex> lock(_mutex);
                r.Id = ++_lastEvent;
            }
            batch.Records.push_back(std::move(r));
        }

        if (!batch.Records.empty() || !batch.Units.empty()
            || std::any_of(batch.Rows.begin(), batch.Rows.end(), [](RowBuffer const& rows) { return rows.Rows != 0; }))
        {
            BotPerf::Scope const perfScope(BotPerf::Id::EventLogWrite);
            WriteBatch(batch);
        }
        batch.Records.clear();
        batch.Units.clear();
        for (RowBuffer& rows : batch.Rows)
            rows.Clear();

        if (stop)
            return;
    }
}

void BotEventLog::WriteRows(BotRowTable table, RowBuffer const& rows)
{
    std::size_t const index = std::size_t(table);
    RowDef const& def = ROW_DEFS[index];
    sqlite3_stmt* const st = _insertRow[index];
    int64 const* cell = rows.Cells.data();
    for (std::size_t row = 0; row < rows.Rows; ++row)
    {
        int column = 1;
        sqlite3_bind_int64(st, column++, _runId);
        if (def.Id)
            sqlite3_bind_int64(st, column++, *cell++);
        for (std::size_t i = 0; i < ROW_CELLS[index]; ++i, ++column, ++cell)
        {
            if (*cell == NULL_CELL)
                sqlite3_bind_null(st, column);
            else if (def.Texts >> i & 1)
                sqlite3_bind_text(st, column, rows.Texts[*cell].c_str(), int(rows.Texts[*cell].size()), SQLITE_STATIC);
            else
                sqlite3_bind_int64(st, column, *cell);
        }
        if (sqlite3_step(st) != SQLITE_DONE)
            TC_LOG_ERROR("bots", "BotEventLog: insert into {} failed: {}", def.Table, sqlite3_errmsg(_db));
        sqlite3_reset(st);
    }
}

void BotEventLog::WriteBatch(Batch& batch)
{
    if (!Exec(_db, "BEGIN"))
        return;

    for (UnitRow const& unit : batch.Units)
    {
        std::string const guid = unit.Guid.ToString();
        sqlite3_bind_int64(_insertUnit, 1, unit.Id);
        sqlite3_bind_text(_insertUnit, 2, guid.c_str(), int(guid.size()), SQLITE_STATIC);
        sqlite3_bind_int64(_insertUnit, 3, int64(unit.Guid.GetCounter()));
        sqlite3_bind_int64(_insertUnit, 4, unit.Entry);
        sqlite3_bind_text(_insertUnit, 5, unit.Name.c_str(), int(unit.Name.size()), SQLITE_STATIC);
        if (sqlite3_step(_insertUnit) != SQLITE_DONE)
            TC_LOG_ERROR("bots", "BotEventLog: insert into unit failed: {}", sqlite3_errmsg(_db));
        sqlite3_reset(_insertUnit);
    }
    for (std::size_t i = 0; i < BOT_ROW_TABLES; ++i)
        WriteRows(BotRowTable(i), batch.Rows[i]);

    for (Record const& r : batch.Records)
    {
        if (r.Sql)
        {
            sqlite3_stmt*& st = _spanStmts[r.Sql];
            if (!st && sqlite3_prepare_v2(_db, r.Sql, -1, &st, nullptr) != SQLITE_OK)
            {
                TC_LOG_ERROR("bots", "BotEventLog: cannot prepare `{:.80}`: {}", r.Sql, sqlite3_errmsg(_db));
                st = nullptr;
                continue;
            }
            int i = 0;
            for (SqlVal const& v : r.Args)
            {
                ++i;
                switch (v.K)
                {
                    case SqlVal::Null: sqlite3_bind_null(st, i); break;
                    case SqlVal::Int: sqlite3_bind_int64(st, i, v.I); break;
                    case SqlVal::Real: sqlite3_bind_double(st, i, v.R); break;
                    case SqlVal::Text: sqlite3_bind_text(st, i, v.S.c_str(), int(v.S.size()), SQLITE_STATIC); break;
                    case SqlVal::Run: sqlite3_bind_int64(st, i, _runId); break;
                }
            }
            if (sqlite3_step(st) != SQLITE_DONE)
                TC_LOG_ERROR("bots", "BotEventLog: `{:.60}` failed: {}", r.Sql, sqlite3_errmsg(_db));
            sqlite3_reset(st);
            continue;
        }

        if (r.Guid && !r.Name.empty() && _botsSeen.insert(r.Guid).second)
        {
            sqlite3_bind_int64(_upsertBot, 1, int64(r.Guid));
            sqlite3_bind_text(_upsertBot, 2, r.Name.c_str(), int(r.Name.size()), SQLITE_STATIC);
            sqlite3_bind_int(_upsertBot, 3, r.Race);
            sqlite3_bind_int(_upsertBot, 4, r.Class);
            sqlite3_step(_upsertBot);
            sqlite3_reset(_upsertBot);
        }

        sqlite3_stmt* st = _insertEvent;
        sqlite3_bind_int64(st, 1, _runId);
        sqlite3_bind_int64(st, 2, r.T);
        if (r.Guid) sqlite3_bind_int64(st, 3, int64(r.Guid)); else sqlite3_bind_null(st, 3);
        sqlite3_bind_text(st, 4, r.Subsystem, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 5, r.Feature, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 6, r.Type, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 7, r.By, -1, SQLITE_STATIC);
        if (r.HasPos)
        {
            sqlite3_bind_int64(st, 8, r.Map);
            sqlite3_bind_double(st, 9, r.X);
            sqlite3_bind_double(st, 10, r.Y);
            sqlite3_bind_double(st, 11, r.Z);
        }
        else
            for (int i = 8; i <= 11; ++i)
                sqlite3_bind_null(st, i);
        if (r.Level) sqlite3_bind_int(st, 12, int(r.Level)); else sqlite3_bind_null(st, 12);
        sqlite3_bind_text(st, 13, r.Payload.c_str(), int(r.Payload.size()), SQLITE_STATIC);
        if (r.AttemptId) sqlite3_bind_int64(st, 14, int64(r.AttemptId)); else sqlite3_bind_null(st, 14);
        if (r.TripId) sqlite3_bind_int64(st, 15, int64(r.TripId)); else sqlite3_bind_null(st, 15);
        if (r.Instance) sqlite3_bind_int64(st, 16, r.Instance); else sqlite3_bind_null(st, 16);
        sqlite3_bind_int64(st, 17, r.Id);
        if (sqlite3_step(st) != SQLITE_DONE)
            TC_LOG_ERROR("bots", "BotEventLog: insert of {}.{}.{} failed: {}", r.Subsystem, r.Feature, r.Type, sqlite3_errmsg(_db));
        sqlite3_reset(st);
    }

    Exec(_db, "COMMIT");
}

using SV = BotEventLog::SqlVal;

namespace
{
    /// The totals' 13 values in BOT_TOTALS_SET order, NULLs when there are none.
    void AppendTotals(std::vector<SV>& args, BotSpanTotals const* t)
    {
        for (size_t i = 0; i < BOT_ACTIVITY_CLASSES; ++i)
            args.push_back(t ? SV::Integer(t->Ms[i]) : SV::Nul());
        args.push_back(t ? SV::Number(t->OdometerYd) : SV::Nul());
        args.push_back(t ? SV::Number(t->MaxStepYd) : SV::Nul());
        args.push_back(t ? SV::Integer(t->Repaths) : SV::Nul());
    }
}

uint64 BotEventLog::OpenAttempt(int64 nowMs, StepKey const& step, char const* openedBy, uint32 targetNpc, uint32 targetGo, uint32 targetItem)
{
    if (!Enabled())
        return 0;
    uint64 const id = ++_lastAttempt;
    PushSql("INSERT OR IGNORE INTO step (guid, guide, step_index, zygor_step, action, quest_id) VALUES (?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(step.Guid)), SV::Str(step.Guide), SV::Integer(step.Index), SV::Integer(step.ZygorStep), SV::Str(step.Action),
          SV::Integer(step.QuestId) });
    PushSql("INSERT INTO attempt (id, guid, step_id, run_id, opened_ms, opened_by, target_npc, target_go, target_item) "
        "VALUES (?, ?, (SELECT id FROM step WHERE guid = ? AND guide = ? AND step_index = ?), ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(step.Guid)), SV::Integer(int64(step.Guid)), SV::Str(step.Guide), SV::Integer(step.Index),
          SV::RunId(), SV::Integer(nowMs), SV::Str(openedBy), SV::Integer(targetNpc), SV::Integer(targetGo), SV::Integer(targetItem) });
    return id;
}

void BotEventLog::CloseAttempt(int64 nowMs, uint64 id, char const* endedBy, std::string_view reason, uint32 frameworkAttempts,
    BotSpanTotals const* totals)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(endedBy), SV::Str(reason), SV::Integer(frameworkAttempts) };
    AppendTotals(args, totals);
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE attempt SET ended_ms = ?, ended_by = ?, reason = ?, framework_attempts = ?, " BOT_TOTALS_SET " WHERE id = ?",
        std::move(args));
}

uint64 BotEventLog::OpenTrip(int64 nowMs, TripOpen const& t)
{
    if (!Enabled())
        return 0;
    uint64 const id = ++_lastTrip;
    PushSql("INSERT INTO trip (id, guid, attempt_id, run_id, trip_no, site, opened_ms, from_uimap, to_uimap, to_map, to_x, to_y, to_z, cost_s, hops) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(t.Guid)), SV::IdOrNull(t.AttemptId), SV::RunId(), SV::Integer(t.TripNo), SV::Str(t.Site),
          SV::Integer(nowMs), SV::Integer(t.FromUiMap), SV::Integer(t.ToUiMap), SV::Integer(t.ToMap), SV::Number(t.ToX), SV::Number(t.ToY),
          SV::Number(t.ToZ), SV::Number(t.CostS), SV::Integer(t.Hops) });
    return id;
}

void BotEventLog::CloseTrip(int64 nowMs, uint64 id, char const* outcome, std::string_view detail, uint32 hopsDone, uint32 hops, uint32 replans,
    BotSpanTotals const* totals)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(outcome), SV::Str(detail), SV::Integer(hopsDone), SV::Integer(hops), SV::Integer(replans) };
    AppendTotals(args, totals);
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE trip SET ended_ms = ?, outcome = ?, detail = ?, hops_done = ?, hops = ?, replans = ?, " BOT_TOTALS_SET " WHERE id = ?",
        std::move(args));
}

uint64 BotEventLog::OpenHop(int64 nowMs, uint64 tripId, uint32 hop, std::string_view kind, uint32 edgeId, std::string_view title)
{
    if (!tripId || !Enabled())
        return 0;
    uint64 const id = ++_lastHop;
    PushSql("INSERT INTO hop (id, trip_id, hop, kind, edge_id, title, opened_ms) VALUES (?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(tripId)), SV::Integer(hop), SV::Str(kind), SV::Integer(edgeId), SV::Str(title),
          SV::Integer(nowMs) });
    return id;
}

void BotEventLog::CloseHop(int64 nowMs, uint64 id, char const* outcome, std::string_view how, BotSpanTotals const* totals)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(outcome), SV::Str(how) };
    AppendTotals(args, totals);
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE hop SET ended_ms = ?, outcome = ?, how = ?, " BOT_TOTALS_SET " WHERE id = ?", std::move(args));
}

uint64 BotEventLog::OpenSegment(SegmentOpen const& g)
{
    if (!Enabled())
        return 0;
    uint64 const id = ++_lastSegment;
    PushSql("INSERT INTO segment (id, guid, run_id, attempt_id, trip_id, hop_id, opened_ms, goal, situation, target_guid, target_entry, activity) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(g.Guid)), SV::RunId(), SV::IdOrNull(g.AttemptId), SV::IdOrNull(g.TripId), SV::IdOrNull(g.HopId),
          SV::Integer(g.OpenedMs), SV::Str(g.Goal), SV::Str(g.Situation), SV::IdOrNull(g.TargetGuid),
          g.TargetGuid ? SV::Integer(g.TargetEntry) : SV::Nul(), SV::Str(g.Activity) });
    return id;
}

void BotEventLog::CloseSegment(int64 nowMs, uint64 id, char const* endedBy, BotSpanTotals const& totals, int32 pathResult, double pathLeftYd)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(endedBy) };
    AppendTotals(args, &totals);
    args.push_back(pathResult >= 0 ? SV::Integer(pathResult) : SV::Nul());
    args.push_back(pathLeftYd >= 0.0 ? SV::Number(pathLeftYd) : SV::Nul());
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE segment SET ended_ms = ?, ended_by = ?, " BOT_TOTALS_SET ", path_result = ?, path_left_yd = ? WHERE id = ?", std::move(args));
}

namespace
{
    /// The instance \a unit stands in, 0 outside one.
    uint32 InstanceOf(Unit const* unit)
    {
        Map const* const map = unit->FindMap();
        return map && map->Instanceable() ? map->GetInstanceId() : 0;
    }
}

BotRow::BotRow(BotRowTable table) : _on(sBotEventLog->Enabled()), _table(table)
{
}

BotRow& BotRow::Int(int64 value)
{
    if (_on)
    {
        ASSERT(_count < _cells.size());
        _cells[_count++] = value;
    }
    return *this;
}

BotRow& BotRow::Null()
{
    return Int(BotEventLog::NULL_CELL);
}

BotRow& BotRow::Scaled(double value, double scale)
{
    // Past this a double is no exact whole number.
    constexpr double LIMIT = 9.0e15;
    if (!std::isfinite(value))
        return Null();
    return Int(std::llround(std::clamp(value * scale, -LIMIT, LIMIT)));
}

BotRow& BotRow::Bot(Player const* bot)
{
    if (!_on)
        return *this;
    return Int(int64(bot->GetGUID().GetCounter())).Opt(InstanceOf(bot)).Int(bot->GetMapId()).Scaled(bot->GetPositionX(), 100.0)
        .Scaled(bot->GetPositionY(), 100.0).Scaled(bot->GetPositionZ(), 100.0).Int(bot->GetLevel());
}

BotRow& BotRow::Who(Unit const* unit)
{
    if (_on && unit)
    {
        ASSERT(_units < _unit.size());
        _unit[_units++] = { _count, unit, ObjectGuid::Empty };
    }
    return Null();
}

BotRow& BotRow::Departed(ObjectGuid const& creature)
{
    if (_on)
    {
        ASSERT(_units < _unit.size());
        _unit[_units++] = { _count, nullptr, creature };
    }
    return Null();
}

BotRow& BotRow::Text(std::string text)
{
    if (_on && !text.empty())
    {
        ASSERT(_texts < _text.size());
        _text[_texts].Cell = _count;
        _text[_texts++].Text = std::move(text);
    }
    return Null();
}

void BotRow::Emit()
{
    if (!_on)
        return;
    _on = false;    // one Emit per row
    _cells[0] = NowMs();
    sBotEventLog->PushRow(_table, _cells.data(), _count, _unit.data(), _units, _text.data(), _texts);
}

BotEvent::BotEvent(char const* subsystem, char const* feature, char const* type) : _on(sBotEventLog->Enabled())
{
    if (!_on)
        return;
    _r.Subsystem = subsystem;
    _r.Feature = feature;
    _r.Type = type;
    _r.Payload = "{";
}

BotEvent& BotEvent::Bot(Player const* bot)
{
    if (!_on || !bot)
        return *this;
    _r.Guid = bot->GetGUID().GetCounter();
    _r.Name = bot->GetName();
    _r.Race = bot->GetRace();
    _r.Class = bot->GetClass();
    _r.Level = bot->GetLevel();
    _r.HasPos = true;
    _r.Map = bot->GetMapId();
    _r.X = bot->GetPositionX();
    _r.Y = bot->GetPositionY();
    _r.Z = bot->GetPositionZ();
    _r.Instance = InstanceOf(bot);
    return *this;
}

BotEvent& BotEvent::Instance(uint32 instanceId)
{
    if (_on && instanceId)
        _r.Instance = instanceId;
    return *this;
}

BotEvent& BotEvent::Guid(ObjectGuid const& guid)
{
    if (_on)
        _r.Guid = guid.GetCounter();
    return *this;
}

BotEvent& BotEvent::GuidCounter(uint64 counter)
{
    if (_on)
        _r.Guid = counter;
    return *this;
}

BotEvent& BotEvent::By(char const* by)
{
    if (_on)
        _r.By = by;
    return *this;
}

BotEvent& BotEvent::Span(uint64 attemptId, uint64 tripId)
{
    if (_on)
    {
        _r.AttemptId = attemptId;
        _r.TripId = tripId;
    }
    return *this;
}

void BotEvent::Key(char const* key)
{
    if (_r.Payload.size() > 1)
        _r.Payload += ',';
    _r.Payload += Quote(key);
    _r.Payload += ':';
}

BotEvent& BotEvent::Str(char const* key, std::string_view value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += Quote(value);
    return *this;
}

BotEvent& BotEvent::Int(char const* key, int64 value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += Trinity::StringFormat("{}", value);
    return *this;
}

BotEvent& BotEvent::UInt(char const* key, uint64 value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += Trinity::StringFormat("{}", value);
    return *this;
}

BotEvent& BotEvent::Real(char const* key, double value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += std::isfinite(value) ? Trinity::StringFormat("{}", value) : std::string("null");
    return *this;
}

BotEvent& BotEvent::Bool(char const* key, bool value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += value ? "true" : "false";
    return *this;
}

BotEvent& BotEvent::Json(char const* key, std::string_view json)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += json.empty() ? std::string_view("null") : json;
    return *this;
}

void BotEvent::Emit()
{
    if (!_on)
        return;
    _on = false;    // one Emit per event
    _r.Payload += '}';
    _r.T = _atMs ? _atMs : NowMs();
    sBotEventLog->Push(std::move(_r));
}

std::string BotEvent::Quote(std::string_view value)
{
    std::string o;
    o.reserve(value.size() + 2);
    o += '"';
    for (char c : value)
    {
        switch (c)
        {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (uint8(c) < 0x20)
                    o += Trinity::StringFormat("\\u{:04x}", uint32(uint8(c)));
                else
                    o += c;
        }
    }
    o += '"';
    return o;
}

namespace
{
    // The last Travel.door row per (mover, door, bot); a chase re-paths every tick its target moves.
    std::mutex DoorRowLock;
    std::map<std::tuple<ObjectGuid, uint64, uint64>, int64> DoorRowLast;

    bool DoorRowDue(ObjectGuid const& mover, uint64 door, uint64 bot)
    {
        int64 const now = BotEventLog::NowMs();
        std::lock_guard<std::mutex> lock(DoorRowLock);
        if (DoorRowLast.size() > 4096)
            for (auto it = DoorRowLast.begin(); it != DoorRowLast.end();)
                it = now - it->second > BotDoorRows::DOOR_ROW_MS ? DoorRowLast.erase(it) : std::next(it);
        int64& last = DoorRowLast[std::make_tuple(mover, door, bot)];
        if (last && now - last < BotDoorRows::DOOR_ROW_MS)
            return false;
        last = now;
        return true;
    }
}

Player const* BotDoorRows::AsBot(Unit const* unit)
{
    Player const* const player = unit ? unit->ToPlayer() : nullptr;
    if (!player || !player->GetSession() || !player->GetSession()->IsBotSession())
        return nullptr;
    return player;
}

BotDoorRows::PreparedCut::PreparedCut() = default;
BotDoorRows::PreparedCut::PreparedCut(PreparedCut&&) noexcept = default;
BotDoorRows::PreparedCut& BotDoorRows::PreparedCut::operator=(PreparedCut&&) noexcept = default;
BotDoorRows::PreparedCut::~PreparedCut() = default;

BotDoorRows::PreparedCut BotDoorRows::PrepareCut(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry,
    float x, float y, float z, uint32 pathType, float dstX, float dstY, float dstZ)
{
    PreparedCut cut;
    if (!bot || !mover || !sBotEventLog->Enabled())
        return cut;
    Creature const* const creature = mover->ToCreature();
    cut.Event = std::make_unique<BotEvent>("Travel", "door", "cut");
    cut.Event->At(BotEventLog::NowMs()).Bot(bot).Str("unit", mover->GetGUID().ToString()).UInt("entry", creature ? creature->GetEntry() : 0)
        .Str("name", mover->GetName()).Str("via", via).UInt("door_spawn", doorSpawnId).UInt("door_entry", doorEntry)
        .Real("cut_x", x).Real("cut_y", y).Real("cut_z", z).UInt("path_type", pathType)
        .Real("dst_x", dstX).Real("dst_y", dstY).Real("dst_z", dstZ)
        .UInt("motion", uint32(mover->GetMotionMaster()->GetCurrentMovementGeneratorType()))
        .Real("unit_x", mover->GetPositionX()).Real("unit_y", mover->GetPositionY()).Real("unit_z", mover->GetPositionZ());
    cut.Mover = mover->GetGUID();
    cut.DoorSpawnId = doorSpawnId;
    cut.BotCounter = bot->GetGUID().GetCounter();
    return cut;
}

void BotDoorRows::EmitCut(PreparedCut& cut, bool launched)
{
    std::unique_ptr<BotEvent> event = std::move(cut.Event);
    if (!event)
        return;
    // A probe row is deduplicated under its own key (bit 60), so it never suppresses a launched row.
    if (!DoorRowDue(cut.Mover, launched ? cut.DoorSpawnId : (cut.DoorSpawnId | (uint64(1) << 60)), cut.BotCounter))
        return;
    event->UInt("launched", launched ? 1 : 0).Emit();
}

void BotDoorRows::Cut(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry,
    float x, float y, float z, uint32 pathType, bool launched, float dstX, float dstY, float dstZ)
{
    PreparedCut cut = PrepareCut(bot, mover, via, doorSpawnId, doorEntry, x, y, z, pathType, dstX, dstY, dstZ);
    EmitCut(cut, launched);
}

void BotDoorRows::FormationSkip(Player const* bot, Creature const* member, Creature const* leader, uint64 formationId,
    uint64 doorSpawnId, uint32 doorEntry)
{
    if (!bot || !member || !sBotEventLog->Enabled())
        return;
    if (!DoorRowDue(member->GetGUID(), doorSpawnId | (uint64(1) << 63), bot->GetGUID().GetCounter()))
        return;
    BotEvent("Travel", "door", "formation_skip").Bot(bot).Str("member", member->GetGUID().ToString()).UInt("entry", member->GetEntry())
        .Str("name", member->GetName()).Str("leader", leader ? leader->GetGUID().ToString() : std::string())
        .UInt("leader_entry", leader ? leader->GetEntry() : 0).UInt("formation", formationId)
        .UInt("door_spawn", doorSpawnId).UInt("door_entry", doorEntry)
        .Real("member_x", member->GetPositionX()).Real("member_y", member->GetPositionY()).Real("member_z", member->GetPositionZ()).Emit();
}

int BotDoorRows::CutBotMove(Player const* bot, std::vector<G3D::Vector3>& points, char const* via)
{
    if (!bot || points.size() < 2)
        return 0;
    PathGenerator::DoorCut cut;
    PathGenerator::DoorCutResult const result = PathGenerator::CutPointsAtClosedDoor(bot, points, cut);
    if (result == PathGenerator::DoorCutResult::None)
        return 0;
    bool const nothing = result == PathGenerator::DoorCutResult::Nothing;
    Cut(bot, bot, via, cut.DoorSpawnId, cut.DoorEntry, cut.Point.x, cut.Point.y, cut.Point.z,
        uint32(nothing ? PATHFIND_NOPATH : PATHFIND_INCOMPLETE), true);
    return nothing ? 2 : 1;
}

int BotDoorRows::CutBotPoint(Player const* bot, float& x, float& y, float& z, char const* via)
{
    if (!bot || !bot->IsInWorld() || !bot->GetMap()->HasDoors())
        return 0;
    std::vector<G3D::Vector3> points{ G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()), G3D::Vector3(x, y, z) };
    int const result = CutBotMove(bot, points, via);
    if (result == 1)
    {
        x = points.back().x;
        y = points.back().y;
        z = points.back().z;
    }
    return result;
}

void BotDoorRows::Unreachable(Player const* bot, Creature const* creature, uint32 pathType, uint64 doorSpawnId, float dist, uint32 stallMs)
{
    if (!bot || !creature || !sBotEventLog->Enabled())
        return;
    if (!DoorRowDue(creature->GetGUID(), doorSpawnId | (uint64(1) << 62), bot->GetGUID().GetCounter()))
        return;
    BotEvent("Combat", "target", "unreachable").Bot(bot).Str("unit", creature->GetGUID().ToString()).UInt("entry", creature->GetEntry())
        .Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId()).UInt("path_type", pathType).UInt("door_spawn", doorSpawnId)
        .Real("dist", dist).UInt("stall_ms", stallMs)
        .Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY()).Real("unit_z", creature->GetPositionZ()).Emit();
}

void BotDoorRows::Around(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry, uint32 pathType,
    float endX, float endY, float endZ)
{
    if (!bot || !mover || !sBotEventLog->Enabled())
        return;
    if (!DoorRowDue(mover->GetGUID(), doorSpawnId | (uint64(3) << 61), bot->GetGUID().GetCounter()))
        return;
    Creature const* const creature = mover->ToCreature();
    BotEvent("Travel", "door", "around").Bot(bot).Str("unit", mover->GetGUID().ToString()).UInt("entry", creature ? creature->GetEntry() : 0)
        .Str("via", via).UInt("door_spawn", doorSpawnId).UInt("door_entry", doorEntry).UInt("path_type", pathType)
        .Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ)
        .Real("unit_x", mover->GetPositionX()).Real("unit_y", mover->GetPositionY()).Real("unit_z", mover->GetPositionZ()).Emit();
}
