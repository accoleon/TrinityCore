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

// Parses every committed rotation file with the engine's own parser (BotRotationDsl::Parse), so the Python
// compiler (contrib/bots/rotation-dsl/dslcheck.py) and the C++ parser cannot drift. The tree path is a
// compile definition (BOT_ROTATIONS_DIR, set by tests/CMakeLists.txt or tests/run-offline-tests.sh), so the
// test does not depend on the working directory.

#include "tc_catch2.h"
#include "BotRotationDsl.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <set>
#include <map>
#include <sstream>
#include <vector>

#ifndef BOT_ROTATIONS_DIR
#error "BOT_ROTATIONS_DIR must name contrib/bots/rotations"
#endif

namespace
{
    namespace fs = std::filesystem;

    // The header directives (dslcheck.DIRECTIVES): the row's own columns, never part of the rotation text.
    std::set<std::string> const DIRECTIVES = { "strategy", "spec", "comment", "threat_ceiling", "threat_ceiling_aoe",
        "hold_tank_swing", "wait_for_attack_ms", "out_of_melee_rotation", "posture", "posture_from", "melee_while_aura",
        "boss_melee_from", "target", "ready" };

    std::string Slurp(fs::path const& path)
    {
        std::ifstream in(path);
        std::stringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    std::string Trim(std::string const& s)
    {
        size_t const b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos)
            return {};
        return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
    }

    std::string FirstWord(std::string const& line)
    {
        return line.substr(0, line.find_first_of(" \t"));
    }

    // compile_dsl.py _load_file: header directives dropped, an `include <path>` line replaced by that block's rules.
    // `readyCondition` receives the file's own `ready <condition>` line.
    std::string RotationText(fs::path const& root, fs::path const& file, std::string* readyCondition)
    {
        std::string out;
        bool header = true;
        std::istringstream in(Slurp(file));
        for (std::string raw; std::getline(in, raw);)
        {
            std::string const line = Trim(raw);
            if (line.empty())
                continue;
            std::string const word = FirstWord(line);
            if (header && DIRECTIVES.count(word))
            {
                if (word == "ready" && readyCondition)
                    *readyCondition = Trim(line.substr(5));
                continue;
            }
            if (line[0] != '#')
                header = false;
            if (word == "include")
            {
                // `include _kits/<kit>.dsl <arg> ...`: the kit's rules with `$n` replaced by the words, its comments dropped.
                std::istringstream words(Trim(line.substr(7)));
                std::string path;
                words >> path;
                std::vector<std::string> args;
                for (std::string arg; words >> arg;)
                    args.push_back(arg);
                if (path.rfind("_kits/", 0) != 0)
                {
                    out += Slurp(root / path);
                    out += '\n';
                    continue;
                }
                std::istringstream kit(Slurp(root / path));
                for (std::string kitRaw; std::getline(kit, kitRaw);)
                {
                    std::string rule = Trim(kitRaw);
                    if (rule.empty() || rule[0] == '#')
                        continue;
                    for (size_t at = rule.find('$'); at != std::string::npos; at = rule.find('$', at))
                    {
                        size_t const index = size_t(rule[at + 1] - '1');
                        std::string const& arg = index < args.size() ? args[index] : std::string("?");
                        rule.replace(at, 2, arg);
                        at += arg.size();
                    }
                    out += rule + '\n';
                }
                continue;
            }
            out += line + '\n';
        }
        return out;
    }

    struct Tally
    {
        uint32 Files = 0;
        uint32 Errors = 0;
        // The parser asks the spell store about an `empower` stage; an offline test has no spell data, so
        // that one refusal is counted apart, never as a parse error.
        uint32 EmpowerNeedsSpellData = 0;
        /// Parsed programs with an interrupt rule, and those whose `InterruptRules` differ from the full walk.
        uint32 Kicking = 0;
        uint32 InterruptIndexMismatch = 0;
        uint32 GateBitsMismatch = 0;
    };

    // The gate of every node, by a full walk.
    void CollectGates(BotRotationDsl::Expr const& expr, std::set<uint32>& gates)
    {
        if (expr.Type == BotRotationDsl::Expr::Kind::Gate)
            gates.insert(expr.Gate);
        for (BotRotationDsl::Expr const* const arg : expr.Args)
            if (arg)
                CollectGates(*arg, gates);
    }

    void ParseOne(fs::path const& root, fs::path const& file, BotRotationDsl::ParseMode mode, Tally& tally)
    {
        ++tally.Files;
        std::string ready;
        std::string const text = RotationText(root, file, &ready);
        std::string const rel = fs::relative(file, root).string();

        std::vector<std::pair<std::string, std::string>> inputs = { { rel, text } };
        if (!ready.empty())
            inputs.emplace_back(rel + " (ready)", "when " + ready + " -> noop");
        for (auto const& [name, body] : inputs)
        {
            BotRotationDsl::Program program;
            std::string error;
            if (BotRotationDsl::Parse(body, program, error, mode))
            {
                // The kick-spell lookups walk `InterruptRules`; it holds exactly the rules the per-rule test picks.
                std::vector<uint32> walked;
                for (uint32 index = 0; index < program.Rules().size(); ++index)
                    if (BotRotationDetail::RuleIsInterruptAction(program.Rules()[index]))
                        walked.push_back(index);
                if (program.InterruptRules() != walked
                    || program.InterruptRules().empty() == BotRotationMgr::ProgramHasInterruptRule(program))
                {
                    ++tally.InterruptIndexMismatch;
                    UNSCOPED_INFO(name << ": interrupt rule indices differ from the full walk");
                }
                if (!walked.empty())
                    ++tally.Kicking;
                // The gate tests that skip a tree by its gate bits answer as the full walk does.
                for (BotRotationDsl::Rule const& rule : program.Rules())
                    for (BotRotationDsl::Expr const* const expr : { rule.Guard, rule.Action.TargetExpr })
                        if (expr)
                        {
                            std::set<uint32> gates;
                            CollectGates(*expr, gates);
                            for (uint32 gate = 0; gate < 512; ++gate)
                                if (BotRotationDetail::ExprReferencesGate(*expr, gate) != gates.contains(gate))
                                    ++tally.GateBitsMismatch;
                        }
                continue;
            }
            if (error.find("'empower") != std::string::npos
                && (error.find("unknown spell") != std::string::npos))
            {
                ++tally.EmpowerNeedsSpellData;
                continue;
            }
            ++tally.Errors;
            UNSCOPED_INFO(name << ": " << error);
            std::cerr << "PARSE ERROR " << name << ": " << error << '\n';
        }
    }
}

TEST_CASE("Every rotation file parses with the engine parser", "[BotRotationDsl]")
{
    fs::path const root = BOT_ROTATIONS_DIR;
    REQUIRE(fs::is_directory(root));

    Tally rotations, shared, targeting;
    for (fs::directory_entry const& entry : fs::recursive_directory_iterator(root))
    {
        if (!entry.is_regular_file() || entry.path().extension() != ".dsl")
            continue;
        std::string const top = fs::relative(entry.path(), root).begin()->string();
        if (top == "_templates" || top == "_fixtures" || top == "_kits")
            continue;   // reference shapes, compiler fixtures and parameterised kits (spliced by their includes), never compiled alone
        if (top == "_targeting")
            ParseOne(root, entry.path(), BotRotationDsl::ParseMode::Targeting, targeting);
        else if (top == "_shared")
            ParseOne(root, entry.path(), BotRotationDsl::ParseMode::Rotation, shared);
        else
            ParseOne(root, entry.path(), BotRotationDsl::ParseMode::Rotation, rotations);
    }

    std::cerr << "rotation files parsed: strategy rows " << rotations.Files << ", shared " << shared.Files
        << ", targeting " << targeting.Files << "; empower rules needing spell data (not checked offline): "
        << rotations.EmpowerNeedsSpellData + shared.EmpowerNeedsSpellData << "; rows with an interrupt rule " << rotations.Kicking << '\n';

    // The tree ships 54 native rows, the shared blocks and the target blocks.
    CHECK(rotations.Files >= 50);
    CHECK(shared.Files >= 10);
    CHECK(targeting.Files >= 5);
    CHECK(rotations.Errors == 0);
    CHECK(shared.Errors == 0);
    CHECK(targeting.Errors == 0);
    CHECK(rotations.InterruptIndexMismatch + shared.InterruptIndexMismatch + targeting.InterruptIndexMismatch == 0);
    CHECK(rotations.GateBitsMismatch + shared.GateBitsMismatch + targeting.GateBitsMismatch == 0);
    // Most native rows carry a kick (their own or the shared kit's).
    CHECK(rotations.Kicking >= 20);
}

TEST_CASE("The party healer's Nature's Swiftness opens the heals for an endangered member", "[BotRotationDsl]")
{
    fs::path const root(BOT_ROTATIONS_DIR);
    std::istringstream rows(RotationText(root, root / "native" / "264_restoration.dsl", nullptr));
    std::string const endangered = "projected_hp_pct <= 0 or (hp_pct <= 80 and projected_hp_pct <= 20)";
    std::vector<std::string> order;
    for (std::string row; std::getline(rows, row);)
        if (row.rfind("when ", 0) == 0 && row.find("dispellable_dot") == std::string::npos && row.find(endangered) != std::string::npos)
        {
            std::istringstream action(row.substr(row.rfind("-> cast ") + 8));
            std::string spell;
            action >> spell;
            order.push_back(spell);
            INFO(row);
            // Only Healing Wave may take it: every other heal of these rows waits while it is up.
            if (spell != "8004")
                CHECK(row.find("not has_aura(378081)") != std::string::npos);
        }
    CHECK(order == std::vector<std::string>{ "378081", "5394", "61295", "73685", "1064", "8004" });
}

TEST_CASE("The Arcane mage calls its images for a pack or its own health, and only where they wake nothing", "[BotRotationDsl]")
{
    fs::path const root(BOT_ROTATIONS_DIR);
    std::istringstream rows(RotationText(root, root / "native" / "62_arcane.dsl", nullptr));
    uint32 images = 0;
    for (std::string row; std::getline(rows, row);)
    {
        if (row.rfind("when ", 0) != 0 || row.find("-> cast 55342 ") == std::string::npos)
            continue;
        ++images;
        INFO(row);
        CHECK(row.find(" and summons_fit(40) and ") != std::string::npos);
        CHECK(row.find("(self_hp_pct <= 60 or self_deadly or ((boss_fight or enemy_cluster_count(12, 40) >= 5)") != std::string::npos);
    }
    CHECK(images == 1);
}

TEST_CASE("Subtlety's cooldowns go out one after the other in the guide's order", "[BotRotationDsl]")
{
    fs::path const root(BOT_ROTATIONS_DIR);
    std::string const text = RotationText(root, root / "native" / "261_subtlety.dsl", nullptr);
    std::map<std::string, std::vector<std::string>> of;
    std::istringstream rows(text);
    for (std::string row; std::getline(rows, row);)
        if (std::size_t const at = row.find(" -> "); row.rfind("when ", 0) == 0 && at != std::string::npos)
            for (std::string const action : { "use_trinket", "use_item damage_potion", "cast 426591", "cast 185313", "cast 121471", "cast 280719" })
                if (row.compare(at + 4, action.size(), action) == 0)
                    of[action].push_back(row);
    auto has = [&of](std::string const& action, std::string const& part)
    {
        INFO(action << ": " << part);
        REQUIRE(of[action].size() == 1);
        CHECK(of[action].front().find(part) != std::string::npos);
    };
    // Shadow Dance outside a global cooldown, for a ready Secret Technique or in Shadow Blades, not seconds before them.
    has("cast 185313", " and ready(196819) and ");
    has("cast 185313", "(has_aura(121471) or (not burst_waits(185313)");
    has("cast 185313", "cd_remaining(280719) == 0");
    has("cast 185313", "cd_remaining(121471) >= 10000 or (burst_waits(121471) and (burst_in_ms(121471) < 0 or burst_in_ms(121471) > 10000))");
    // Goremaw's Bite is not kept in Shadow Blades, nor for ones that wait themselves.
    has("cast 426591", "(has_aura(121471) or (not burst_waits(426591)");
    has("cast 426591", "cd_remaining(121471) >= 10000 or burst_waits(121471)");
    has("cast 121471", "(has_aura(185313) or not knows(185313))");
    has("use_trinket", "(has_aura(121471) or ");
    has("use_item damage_potion", "(has_aura(121471) or ");
    has("cast 280719", "(not knows(1268939) or has_aura(1269163) or (has_aura(185313) and self_aura_remaining(185313) < 3000))");
    CHECK(text.find("-> cast 426591") < text.find("-> cast 185313"));
    CHECK(text.find("-> cast 185313") < text.find("-> cast 121471"));
    CHECK(text.find("-> cast 121471") < text.find("-> cast 280719"));
    // Shadowstep brings the rogue back to a boss before any Shuriken Toss.
    std::size_t const step = text.find("-> cast 36554 victim");
    std::size_t const toss = text.find("-> cast 114014 victim");
    REQUIRE(step != std::string::npos);
    REQUIRE(toss != std::string::npos);
    CHECK(step < toss);
}

TEST_CASE("The Arcane mage keeps its Salvo on the move until it is worth a Barrage", "[BotRotationDsl]")
{
    fs::path const root(BOT_ROTATIONS_DIR);
    std::istringstream rows(RotationText(root, root / "native" / "62_arcane.dsl", nullptr));
    std::string last;
    for (std::string row; std::getline(rows, row);)
        if (row.rfind("when ", 0) == 0 && row.find("-> cast 44425 ") != std::string::npos)
            last = row;
    INFO(last);
    CHECK(last.find("(aura_stacks(1242974) >= 8 or not knows(448601))") != std::string::npos);
}

TEST_CASE("The Lightsmith beside a tank that defers its damage heals before it attacks", "[BotRotationDsl]")
{
    fs::path const root(BOT_ROTATIONS_DIR);
    std::istringstream rows(RotationText(root, root / "native" / "65_holy.dsl", nullptr));
    std::string const defers = "any(party_members, role == tank and has_aura(115069))";
    std::string const pack = "(" + defers + " and enemies_within(15) >= 5)";
    std::vector<std::string> healing, attacks, beacons;
    for (std::string row; std::getline(rows, row);)
    {
        if (row.rfind("when ", 0) != 0)
            continue;
        std::string const action = row.substr(row.rfind("-> ") + 3);
        std::string const spell = action.substr(0, action.find(' ', action.find(' ') + 1));
        INFO(row);
        if (row.find("group_members >= 3 and group_members < 10 and knows(432459)") != std::string::npos && row.find(pack) != std::string::npos)
        {
            if (row.find("not " + pack) == std::string::npos)
            {
                healing.push_back(spell);
                // With Infusion of Light up and the Holy Power not full, Flash of Light goes before Word of Glory.
                if (spell == "cast 85673")
                    CHECK(row.find("(power(9) >= 5 or has_aura(223819) or not has_aura(54149))") != std::string::npos);
            }
            else
                attacks.push_back(spell);
        }
        // Its Holy Power goes to Word of Glory in a party.
        if (spell == "cast 85222" && row.find("group_members < 10") != std::string::npos)
            CHECK(row.find("not knows(432459)") != std::string::npos);
        if ((spell == "cast 53563" || spell == "cast 156910") && row.find("group_members < 10") != std::string::npos)
        {
            std::string const target = action.substr(action.find("first("));
            beacons.push_back(spell + (target.find("role == tank") != std::string::npos ? " tank" : target.find("is_ranged") != std::string::npos ? " ranged" : " any"));
            // No damage dealer takes Beacon of Light from the tank that needs it.
            if (spell == "cast 53563" && target.find("role == tank") == std::string::npos)
                CHECK(row.find("not " + defers) != std::string::npos);
        }
    }
    CHECK(healing == std::vector<std::string>{ "cast 85673", "cast 19750" });
    // Judgment has a row at a creature that burns the party before the one at the victim.
    CHECK(attacks == std::vector<std::string>{ "cast 275773", "cast 275773", "cast 415091", "cast 275773", "cast 275773", "cast 415091" });
    CHECK(beacons == std::vector<std::string>{ "cast 53563 tank", "cast 53563 ranged", "cast 53563 any", "cast 156910 ranged", "cast 156910 any" });
}

TEST_CASE("Blood strikes every pack of a gather walk before Bone Shield and keeps its Runes for the next", "[BotRotationDsl]")
{
    fs::path const root(BOT_ROTATIONS_DIR);
    std::istringstream rows(RotationText(root, root / "native" / "250_blood.dsl", nullptr));
    std::vector<std::string> opens;
    bool vampiricBlood = false;
    for (std::string row; std::getline(rows, row);)
    {
        if (row.rfind("when ", 0) != 0)
            continue;
        std::string const action = row.substr(row.rfind("-> ") + 3);
        INFO(row);
        if (row.find("enemy_cluster_count(") != std::string::npos && row.find(", 1) >= ") != std::string::npos)
        {
            CHECK(row.find("pull_gather == 1") != std::string::npos);
            opens.push_back(action.substr(0, action.find(' ', action.find(' ') + 1)));
        }
        if (action.rfind("cast 195182", 0) == 0 && row.find("aura_stacks(195181) < 7") != std::string::npos)
            CHECK(opens.size() == 3);
        // Heart Strike of the builder and filler rows: on the walk only with a full set of Runes coming back.
        if (action == "cast 206930 victim" && row.find("has_aura(") == std::string::npos)
            CHECK((row.find("pull_gather != 1 or power(5) >= 4") != std::string::npos || row.find("victim and pull_gather != 1 and") != std::string::npos));
        if (action.rfind("cast 55233", 0) == 0 && row.find("stand_in_ms >= 0 and stand_in_ms <= 1500") != std::string::npos)
        {
            // The hold for a boss's deadly hit stands above it.
            CHECK(row.find("tank_hit_ms(50) >= 25000") != std::string::npos);
            vampiricBlood = true;
        }
    }
    CHECK(opens == std::vector<std::string>{ "cast_at 43265", "cast 50842", "cast 195292" });
    CHECK(vampiricBlood);
}

namespace
{
    // Counts enemies by the unit asked about. The units are addresses only, never read.
    class CountingSource final : public BotRotationDsl::TargetSource
    {
    public:
        Unit* Boss = nullptr;
        uint32 AtBoss = 0;
        uint32 Elsewhere = 0;

        Unit* UnitFor(Player*, Unit* victim, BotRotationDsl::TargetKind, uint8, uint32) const override { return victim; }
        uint32 EnemiesWithin(Player*, WorldObject* center, float) const override
        {
            return static_cast<void*>(center) == static_cast<void*>(static_cast<WorldObject*>(Boss)) ? AtBoss : Elsewhere;
        }
        void CollectSet(Player*, Unit*, BotRotationDsl::Set, std::vector<BotRotationDsl::Element>&) const override { }
        Unit* LowestHpOnMapFiltered(Player*, uint8, float, uint32) const override { return nullptr; }
        Unit* PeelTargetFiltered(Player*, float) const override { return nullptr; }
    };
}

TEST_CASE("A row that waits for no deadly hit is no wall", "[BotRotationDsl]")
{
    BotRotationDsl::Program program;
    std::string error;
    REQUIRE(BotRotationDsl::Parse("when in_combat and self_deadly and not has_aura(22812) -> cast 61336\n"
        "when in_combat and not self_deadly -> cast 768\n"
        "when in_combat and not (attackers >= 3 or not self_deadly) -> cast 22812\n", program, error));
    REQUIRE(program.Rules().size() == 3);
    uint32 const deadly = BotRotationDsl::G_SelfDeadly;
    CHECK(BotRotationDetail::ExprAsksGate(*program.Rules()[0].Guard, deadly));
    CHECK_FALSE(BotRotationDetail::ExprAsksGate(*program.Rules()[1].Guard, deadly));
    CHECK(BotRotationDetail::ExprReferencesGate(*program.Rules()[1].Guard, deadly));
    CHECK(BotRotationDetail::ExprAsksGate(*program.Rules()[2].Guard, deadly));
}

TEST_CASE("A rule's early match reads the victim, not the target of the rule before it", "[BotRotationDsl]")
{
    BotRotationDsl::Program program;
    std::string error;
    REQUIRE(BotRotationDsl::Parse("when target_enemies_within(10) >= 1 -> cast 57934 group_tank\n"
        "when target_enemies_within(10) >= 1 -> cast 1752 victim\n", program, error));
    REQUIRE(program.Rules().size() == 2);

    alignas(16) static unsigned char memory[2][64];
    Unit* const boss = reinterpret_cast<Unit*>(memory[0]);
    Unit* const tank = reinterpret_cast<Unit*>(memory[1]);
    CountingSource source;
    source.Boss = boss;
    BotRotationDsl::Rule const& builder = program.Rules()[1];

    SECTION("the victim answers yes while the earlier target answers no")
    {
        source.AtBoss = 1;
        BotRotationDsl::Context ctx(nullptr, boss, source);
        ctx.StepTarget = tank;
        CHECK_FALSE(BotRotationDsl::Program::Match(builder, ctx));
        CHECK(BotRotationDsl::Program::EarlyMatch(builder, ctx));
    }
    SECTION("the victim answers no while the earlier target answers yes")
    {
        source.Elsewhere = 1;
        BotRotationDsl::Context ctx(nullptr, boss, source);
        ctx.StepTarget = tank;
        CHECK_FALSE(BotRotationDsl::Program::EarlyMatch(builder, ctx));
    }
    SECTION("the match after it reads the rule's own target")
    {
        source.Elsewhere = 1;
        BotRotationDsl::Context ctx(nullptr, boss, source);
        CHECK_FALSE(BotRotationDsl::Program::EarlyMatch(program.Rules()[0], ctx));
        ctx.StepTarget = tank;
        CHECK(BotRotationDsl::Program::Match(program.Rules()[0], ctx));
    }
}
