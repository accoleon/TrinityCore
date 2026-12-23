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

#include "tc_catch2.h"
#include "BotEventLog.h"
#include <sqlite3.h>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <unistd.h>

namespace
{
    /// A log file of its own in a new directory, gone with the object.
    struct LogFile
    {
        std::filesystem::path Dir;
        std::string Path;
        LogFile()
        {
            char name[] = "/tmp/bot-event-log-XXXXXX";
            REQUIRE(mkdtemp(name) != nullptr);
            Dir = name;
            Path = (Dir / "events.sqlite").string();
        }
        ~LogFile()
        {
            sBotEventLog->Stop();
            std::error_code ignored;
            std::filesystem::remove_all(Dir, ignored);
        }
        /// The first column of every row, one line each.
        std::string Query(char const* sql) const
        {
            sqlite3* db = nullptr;
            REQUIRE(sqlite3_open(Path.c_str(), &db) == SQLITE_OK);
            sqlite3_stmt* st = nullptr;
            int const prepared = sqlite3_prepare_v2(db, sql, -1, &st, nullptr);
            INFO(sqlite3_errmsg(db));
            CHECK(prepared == SQLITE_OK);
            std::string out;
            int step = SQLITE_DONE;
            while (prepared == SQLITE_OK && (step = sqlite3_step(st)) == SQLITE_ROW)
            {
                unsigned char const* const text = sqlite3_column_text(st, 0);
                out += (out.empty() ? "" : "\n") + std::string(text ? reinterpret_cast<char const*>(text) : "NULL");
            }
            CHECK(step == SQLITE_DONE);
            sqlite3_finalize(st);
            sqlite3_close(db);
            return out;
        }
    };

    /// The cells BotRow::Bot gives.
    BotRow& Bot(BotRow& row)
    {
        return row.Int(7).Int(3).Int(2825).Scaled(123.45, 100.0).Scaled(-2.0, 100.0).Scaled(0.5, 100.0).Int(90);
    }

    constexpr char const* UNITS = "INSERT INTO unit VALUES (1, 'Creature-0-1', 1, 77, 'A \"quoted\" name'), (2, 'Pet-0-2', 2, 88, 'Wolf'), "
        "(3, 'Player-1-00000009', 9, 0, 'Healed')";
}

TEST_CASE("BotEventLog: the view event shows a typed row as the JSON event it stands for", "[boteventlog]")
{
    LogFile file;
    REQUIRE(sBotEventLog->StartAt(file.Path, 0, 0, true));

    BotEvent("Pool", "login", "first").Str("who", "x").Emit();
    {
        BotRow row(BotRowTable::DamageDone);
        Bot(row).Int(17).Int(1).Int(1234).Int(5).Int(1).Int(1 | 2).Null().Emit();
    }
    {
        BotRow row(BotRowTable::DamageDone);
        Bot(row).Int(0).Int(1).Int(10).Int(0).Int(0).Int(4).Int(2).Emit();
    }
    BotEvent("Pool", "login", "second").Instance(3).Emit();
    {
        BotRow row(BotRowTable::HealDone);
        Bot(row).Int(18).Int(3).Int(100).Int(60).Int(10).Int(2).Int(500).Int(1000).Null().Emit();
    }
    {
        BotRow row(BotRowTable::DamageTaken);
        Bot(row).Int(1).Int(19).Int(4).Text("spell").Text("normal").Int(900).Int(800).Scaled(0.75, 1000000.0).Scaled(1.0, 1000000.0).Int(700).Int(0)
            .Int(100).Text("17:100").Int(0).Int(0).Int(0).Int(0).Int(300).Int(1000).Int(0);
        for (int i = 0; i < 10; ++i)
            row.Null();
        row.Emit();
    }
    {
        BotRow row(BotRowTable::DamageTaken);
        Bot(row).Null().Int(0).Int(1).Text("melee").Text("parry").Int(0).Int(0).Scaled(1.0, 1000000.0).Scaled(1.0, 1000000.0).Int(0).Int(0)
            .Int(0).Text("").Int(0).Int(0).Int(0).Int(0).Int(300).Int(1000).Int(0)
            .Int(950).Int(40).Milli(1.5).Text("").Milli(20.25).Milli(0.0).Milli(12.0).Milli(3.0).Int(1).Int(0).Emit();
    }
    {
        BotRow row(BotRowTable::DamageWhite);
        Bot(row).Int(0).Text("main").Text("crit").Int(19091).Int(0).Int(1).Milli(4814.732).Scaled(1.0, 1000000.0).Scaled(4.77, 1000000.0)
            .Scaled(1.0, 1000000.0).Milli(2.278).Milli(31.13).Int(1202).Milli(2649.0).Text("1:6.0").Emit();
    }
    {
        BotRow row(BotRowTable::DamagePetWhite);
        Bot(row).Int(2).Int(1).Text("normal").Int(543).Int(0).Emit();
    }
    {
        BotRow row(BotRowTable::HealProjection);
        Bot(row).Int(3);
        for (int i = 1; i <= 25; ++i)
            row.Int(i * 1000);
        row.Text("p").Opt(11).Opt(0).Emit();
    }
    {
        BotRow row(BotRowTable::MemberSample);
        row.Int(7).Int(3).Int(2825).Int(1).Int(2).Int(3).Milli(3.142).Int(50).Int(100).Int(1).Null().Null().Emit();
    }
    {
        BotRow row(BotRowTable::CreatureSample);
        row.Int(3).Int(1).Int(1).Int(2).Int(3).Milli(3.142).Int(50).Int(100).Int(32).Null().Null().Emit();
    }
    // An aura applied, a hit, the aura's end: the ids say which hit it stood at.
    BotRow(BotRowTable::MemberAura).Int(7).Int(3).Int(188290).Int(0).Int(1).Int(10000).Null().Emit();
    {
        BotRow row(BotRowTable::DamageDone);
        Bot(row).Int(49998).Int(1).Int(20).Int(0).Int(1).Int(0).Null().Emit();
    }
    BotRow(BotRowTable::MemberAura).Int(7).Int(3).Int(188290).Int(2).Int(1).Int(0).Null().Emit();
    sBotEventLog->Stop();
    file.Query(UNITS);

    CHECK(file.Query("SELECT group_concat(name) FROM (SELECT DISTINCT feature || '.' || type AS name FROM event ORDER BY id)")
        == "login.first,damage.done,login.second,heal.done,damage.taken,damage.white,damage.pet_white,heal.projection");
    CHECK(file.Query("SELECT count(*) || ' ' || count(DISTINCT id) || ' ' || sum(json_valid(payload)) FROM event") == "11 11 11");
    CHECK(file.Query("SELECT DISTINCT guid || ' ' || map || ' ' || x || ' ' || y || ' ' || z || ' ' || level || ' ' || instance_id "
        "FROM event WHERE feature IN ('damage', 'heal')") == "7 2825 123.45 -2.0 0.5 90 3");
    CHECK(file.Query("SELECT instance_id FROM event WHERE type = 'second'") == "3");

    CHECK(file.Query("SELECT payload FROM event WHERE feature = 'damage' AND type = 'done' AND payload NOT LIKE '%49998%' ORDER BY id") ==
        R"({"spell":17,"target":"A \"quoted\" name","target_guid":"Creature-0-1","target_entry":77,"amount":1234,"absorbed":5,)"
        R"("kind":"spell","killed":true,"crit":true})" "\n"
        R"({"spell":0,"target":"A \"quoted\" name","target_guid":"Creature-0-1","target_entry":77,"amount":10,"absorbed":0,)"
        R"("kind":"melee","killed":false,"crit":false,"source":"Wolf","source_entry":88,"reflected":true})");
    CHECK(file.Query("SELECT payload FROM event WHERE feature = 'heal' AND type = 'done'") ==
        R"({"spell":18,"target":"Healed","target_guid":"Player-1-00000009","target_entry":0,"amount":100,"effective":60,"overheal":30,)"
        R"("absorbed":10,"crit":false,"periodic":true,"target_hp":500,"target_max_hp":1000,"target_hp_pct":50.0})");
    CHECK(file.Query("SELECT payload FROM event WHERE feature = 'damage' AND type = 'taken' ORDER BY id") ==
        R"({"source":"A \"quoted\" name","source_guid":"Creature-0-1","source_entry":77,"spell":19,"school":4,"kind":"spell",)"
        R"("outcome":"normal","original":900,"damage":800,"damage_mult":0.75,"health_mult":1.0,"health_removed":700,"overkill":0,)"
        R"("absorbed":100,"absorbs":"17:100","blocked":0,"resisted":0,"staggered":0,"own_absorbed":0,"hp":300,"max_hp":1000,"killed":false})" "\n"
        R"({"source":"","source_guid":"","source_entry":0,"spell":0,"school":1,"kind":"melee","outcome":"parry","original":0,"damage":0,)"
        R"("damage_mult":1.0,"health_mult":1.0,"health_removed":0,"overkill":0,"absorbed":0,"absorbs":"","blocked":0,"resisted":0,)"
        R"("staggered":0,"own_absorbed":0,"hp":300,"max_hp":1000,"killed":false,"clean":950,"armor":40,"vers_dr":1.5,"taken_auras":"",)"
        R"("block_pct":20.25,"crit_block_pct":0.0,"parry_pct":12.0,"dodge_pct":3.0,"front":true,"cast_no_defense":false})");
    CHECK(file.Query("SELECT payload FROM event WHERE type = 'white'") ==
        R"({"spell":0,"hand":"main","outcome":"crit","original":19091,"absorbed":0,"target_entry":77,"ap":4814.732,"phys_pct":1.0,)"
        R"("auto_pct":4.77,"total_pct":1.0,"vers_pct":2.278,"crit_pct":31.13,"crit_rating":1202,"primary":2649.0,"auras":"1:6.0"})");
    CHECK(file.Query("SELECT payload FROM event WHERE type = 'pet_white'") ==
        R"({"caster":"Wolf","caster_entry":88,"outcome":"normal","original":543,"absorbed":0,"target_entry":77})");
    CHECK(file.Query("SELECT payload FROM event WHERE type = 'projection'") ==
        R"({"member":"Healed","member_guid":9,"now_pct":1.0,"projected_pct":2.0,"loss_pct":3.0,"random_hit_pct":4.0,"rate_loss_pct":5.0,)"
        R"("due_pct":6.0,"melee_pct":7.0,"swings":8.0,"arriving_pct":9.0,"arriving":10000,"periodic_pct":11.0,"stagger_pct":12.0,)"
        R"("own_shield_pct":13.0,"own_heal_spell":14000,"own_heal_pct":15.0,"cast_pct":16.0,"health_share":17.0,"health_share_other":18.0,)"
        R"("stagger_left":19.0,"hits_scale":20.0,"sure_pct":21.0,"heal_rate_pct_per_sec":22.0,"look_ahead_ms":23000,)"
        R"("party_incoming_6s_pct":24.0,"pack_arrivals_3s":25000,"periodic":"p"})");
    CHECK(file.Query("SELECT coalesce(attempt_id, '-') || ' ' || coalesce(trip_id, '-') FROM event WHERE type = 'projection'") == "11 -");
    CHECK(file.Query("SELECT group_concat((SELECT a.what FROM member_aura a WHERE a.guid = d.guid AND a.spell = 188290 AND a.id < d.id "
        "ORDER BY a.id DESC LIMIT 1) IS 0) FROM (SELECT * FROM damage_done ORDER BY id) d") == "0,0,1");
    CHECK(file.Query("SELECT guid || ' ' || o || ' ' || hp || ' ' || coalesce(target, '-') FROM member_sample") == "7 3142 50 -");
    CHECK(file.Query("SELECT unit || ' ' || instance_id || ' ' || flags FROM creature_sample") == "1 3 32");
}

TEST_CASE("BotEventLog: a restart goes on with the ids, a file of another version is set aside", "[boteventlog]")
{
    LogFile file;
    REQUIRE(sBotEventLog->StartAt(file.Path, 0, 0, true));
    BotRow row(BotRowTable::DamagePetWhite);
    Bot(row).Int(2).Int(1).Text("normal").Int(543).Int(0).Emit();
    uint64 const keystone = sBotEventLog->NextKeystoneRunId();
    CHECK(keystone == 1);
    sBotEventLog->Stop();
    std::string const last = file.Query("SELECT max(id) FROM event");
    file.Query(UNITS);

    REQUIRE(sBotEventLog->StartAt(file.Path, 0, 0, true));
    BotEvent("Pool", "login", "again").Emit();
    sBotEventLog->Stop();
    CHECK(file.Query("SELECT count(*) FROM run") == "2");
    CHECK(file.Query(("SELECT count(*) FROM event WHERE type = 'again' AND id > " + last).c_str()) == "1");
    CHECK(file.Query("SELECT count(*) = count(DISTINCT id) FROM event") == "1");

    file.Query("PRAGMA user_version = 8");
    REQUIRE(sBotEventLog->StartAt(file.Path, 0, 0, true));
    sBotEventLog->Stop();
    CHECK(file.Query("SELECT count(*) FROM run") == "1");
    std::size_t aside = 0;
    for (auto const& entry : std::filesystem::directory_iterator(file.Dir))
        if (entry.path().filename().string().find("events.sqlite.v8.") == 0 && entry.path().extension() != ".sqlite-wal")
            ++aside;
    CHECK(aside >= 1);
}

// The cost of a hit's row as a JSON event and as a typed row: run with the tag, it prints and checks nothing.
TEST_CASE("BotEventLog: the cost of a hit's row", "[.][boteventlogcost]")
{
    constexpr int ROWS = 150000;
    using Clock = std::chrono::steady_clock;
    auto const run = [&](char const* name, auto&& emit)
    {
        LogFile file;
        REQUIRE(sBotEventLog->StartAt(file.Path, 0, 0, true));
        Clock::time_point const begin = Clock::now();
        for (int i = 0; i < ROWS; ++i)
            emit(i);
        Clock::time_point const queued = Clock::now();
        sBotEventLog->Stop();
        Clock::time_point const written = Clock::now();
        std::printf("%s: %.0f ns a row on the calling thread, %.0f ns a row until the file is closed, %.0f bytes a row\n", name,
            std::chrono::duration<double, std::nano>(queued - begin).count() / ROWS,
            std::chrono::duration<double, std::nano>(written - begin).count() / ROWS, double(std::filesystem::file_size(file.Path)) / ROWS);
    };
    run("JSON event", [](int i)
    {
        BotEvent("Combat", "damage", "done").GuidCounter(7).UInt("spell", 17).Str("target", "Ravenous Beast")
            .Str("target_guid", "Creature-0-1-2825-3-77-0000001234").UInt("target_entry", 77).UInt("amount", uint32(i))
            .Str("kind", "spell").Bool("killed", false).Bool("crit", true).Emit();
    });
    run("typed row", [](int i)
    {
        BotRow row(BotRowTable::DamageDone);
        Bot(row).Int(17).Int(1).Int(i).Int(0).Int(1).Int(2).Null().Emit();
    });
}
