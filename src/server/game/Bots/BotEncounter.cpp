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

#include "BotEncounter.h"
#include "BotEncounterBoard.h"
#include "BotGroundWalk.h"
#include "BotPerf.h"
#include "BotPerfCount.h"
#include "Util.h"
#include "BotEventLog.h"
#include "DatabaseEnv.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotTacticPlanner.h"
#include "BotHealPredict.h"
#include "GameTime.h"
#include "Creature.h"
#include "Map.h"
#include "MoveSpline.h"
#include "Group.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "BotAI.h"
#include "BotLfgMgr.h"
#include "BotRotationMgr.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <list>
#include <memory>
#include <map>
#include <mutex>
#include <tuple>
#include <unordered_map>

namespace BotEncounter
{
namespace
{
    // How far from the bot an engaged boss is searched for.
    constexpr float BossSearchYards = 150.0f;

    // The loaded policies. A reload publishes a new list and keeps the old one alive: a map thread may hold a
    // `Policy const*` of it across its update.
    std::atomic<std::vector<Policy> const*> LoadedPolicies{ nullptr };
    std::mutex RetiredPoliciesLock;
    std::vector<std::unique_ptr<std::vector<Policy> const>> RetiredPolicies;

    std::vector<Policy> const& EmptyPolicies()
    {
        static std::vector<Policy> const empty;
        return empty;
    }

    bool TacticFromName(std::string_view name, Tactic& verb)
    {
        for (uint8 i = 0; i < uint8(Tactic::Max); ++i)
            if (name == TacticName(Tactic(i)))
            {
                verb = Tactic(i);
                return true;
            }
        return false;
    }

    bool TacticTargetFromName(std::string_view name, TacticTarget& target)
    {
        for (TacticTarget candidate : { TacticTarget::WalkingAdd, TacticTarget::WalkingAddGrip })
            if (name == TacticTargetName(candidate))
            {
                target = candidate;
                return true;
            }
        return false;
    }

    /// A comma list of names as their bits; false at the first unknown name.
    bool BitsFromNames(std::string_view names, std::initializer_list<std::pair<std::string_view, uint8>> table, uint8& bits)
    {
        bits = 0;
        for (std::string_view name : Trinity::Tokenize(names, ',', false))
        {
            auto const it = std::find_if(table.begin(), table.end(), [name](auto const& pair) { return pair.first == name; });
            if (it == table.end())
                return false;
            bits |= it->second;
        }
        return true;
    }
}

std::vector<Policy> const& Policies()
{
    std::vector<Policy> const* const loaded = LoadedPolicies.load(std::memory_order_acquire);
    return loaded ? *loaded : EmptyPolicies();
}

uint32 LoadPolicies(bool reload)
{
    struct Loaded
    {
        Policy Rule;
        uint32 Ordinal = 0;
    };
    std::map<uint32, Loaded> byId;
    uint32 rules = 0;
    uint32 dropped = 0;
    auto policyOf = [&byId](uint32 id, char const* table) -> Policy*
    {
        auto const it = byId.find(id);
        if (it == byId.end())
        {
            TC_LOG_ERROR("sql.sql", "BotEncounter: {} row of encounter {} has no bot_encounter row; skipped", table, id);
            return nullptr;
        }
        return &it->second.Rule;
    };

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTERS)))
    {
        do
        {
            Field* const f = result->Fetch();
            Loaded& loaded = byId[f[0].GetUInt32()];
            Policy& p = loaded.Rule;
            p.DungeonEncounterId = f[0].GetUInt32();
            p.MapId = f[1].GetUInt32();
            loaded.Ordinal = f[2].GetUInt32();
            p.BossShieldAura = f[3].GetUInt32();
            p.NoGoRadius = f[4].GetFloat();
            p.Stand.BossYd = f[5].GetFloat();
            p.Stand.Bearing = f[6].GetFloat();
            p.Stand.RangedYd = f[7].GetFloat();
            p.Stand.HealerYd = f[8].GetFloat();
            p.Stand.RangedArc = f[9].GetFloat();
            p.Stand.HealerArc = f[10].GetFloat();
            p.Carried.Aura = f[11].GetUInt32();
            p.Carried.MinYd = f[12].GetFloat();
            p.Carried.DispelMinYd = f[13].GetFloat();
            p.Carried.DispelClearYd = f[14].GetFloat();
            p.Carried.BurstSpell = f[15].GetUInt32();
            p.Carried.BurstDelayMs = f[16].GetUInt32();
            p.Carried.DispelWaitLeftMs = f[17].GetUInt32();
            p.TankSwap.Aura = f[18].GetUInt32();
            p.TankSwap.Stacks = f[19].GetUInt8();
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_UNITS)))
    {
        do
        {
            Field* const f = result->Fetch();
            Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_unit");
            if (!p)
                continue;
            std::string const kind = f[1].GetString();
            std::vector<uint32>* const list = kind == "boss" ? &p->BossEntries : kind == "priority" ? &p->PriorityAdds
                : kind == "intercept" ? &p->InterceptAdds : kind == "spread" ? &p->SpreadAdds : nullptr;
            if (!list)
            {
                TC_LOG_ERROR("sql.sql", "BotEncounter: encounter {} unit kind '{}' is unknown; skipped", p->DungeonEncounterId, kind);
                ++dropped;
                continue;
            }
            list->push_back(f[2].GetUInt32());
            ++rules;
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_SOAKS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_soak"))
            {
                SoakRule rule;
                rule.CasterEntry = f[1].GetUInt32();
                rule.CastSpell = f[2].GetUInt32();
                rule.Radius = f[3].GetFloat();
                rule.Soakers = f[4].GetUInt8();
                rule.AtCaster = f[5].GetUInt8() != 0;
                rule.AtAreaTrigger = f[6].GetUInt8() != 0;
                rule.PreferLowAura = f[7].GetUInt32();
                p->Soaks.push_back(rule);
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_HOLD_CASTS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_hold_cast"))
            {
                p->TankSwap.HoldCasts.push_back(f[1].GetUInt32());
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_WALK_OUTS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_walk_out"))
            {
                p->WalkOuts.push_back({ f[1].GetUInt32(), f[2].GetUInt32(), f[3].GetFloat() });
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_COVERS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_cover"))
            {
                p->Covers.push_back({ f[1].GetUInt32(), f[2].GetUInt32(), f[3].GetUInt32(), f[4].GetFloat(), f[5].GetFloat(), f[6].GetFloat() });
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_RAID_COOLDOWNS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_raid_cooldown"))
            {
                p->RaidCooldowns.push_back({ f[1].GetUInt32(), f[2].GetUInt32(), f[3].GetUInt32() });
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_TACTICS)))
    {
        do
        {
            Field* const f = result->Fetch();
            Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_tactic");
            if (!p)
                continue;
            std::string const verb = f[1].GetString();
            std::string const target = f[2].GetString();
            std::string const roles = f[3].GetString();
            std::string const conditions = f[4].GetString();
            TacticRule rule;
            if (!TacticFromName(verb, rule.Verb) || rule.Verb == Tactic::Max || !TacticTargetFromName(target, rule.Target)
                || !BitsFromNames(roles, { { "tank", TACTIC_ROLE_TANK }, { "healer", TACTIC_ROLE_HEALER }, { "melee", TACTIC_ROLE_MELEE },
                    { "ranged", TACTIC_ROLE_RANGED }, { "damage", TACTIC_ROLE_DAMAGE } }, rule.Roles)
                || !rule.Roles
                || !BitsFromNames(conditions, { { "not_slowed", TACTIC_IF_NOT_SLOWED } }, rule.Conditions))
            {
                TC_LOG_ERROR("sql.sql", "BotEncounter: encounter {} tactic '{} {} roles {} if {}' names an unknown verb, selector, role or condition; skipped",
                    p->DungeonEncounterId, verb, target, roles, conditions);
                ++dropped;
                continue;
            }
            rule.BotGapMs = f[5].GetUInt32();
            p->Tactics.push_back(rule);
            ++rules;
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_ARENAS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_arena"))
            {
                p->Arena = { f[1].GetFloat(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetUInt32() };
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_TANKS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_tanks"))
            {
                std::string const assign = f[1].GetString();
                if (assign != "each_boss")
                {
                    TC_LOG_ERROR("sql.sql", "BotEncounter: encounter {} tanks '{}' is unknown; skipped", p->DungeonEncounterId, assign);
                    ++dropped;
                    continue;
                }
                p->TankEachBoss = true;
                p->TankSwap.PerBoss = f[2].GetUInt8() != 0;
                p->TankSwap.CloseYd = f[3].GetFloat();
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_TANK_SOAKS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_tank_soak"))
            {
                p->TankSoaks.push_back({ f[1].GetUInt32(), f[2].GetUInt32(), f[3].GetFloat(), f[4].GetUInt32() });
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_STILL_HOMES)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_still_home"))
            {
                p->StillHomes.push_back(f[1].GetUInt32());
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_TANK_ATS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_tank_at"))
            {
                p->TankAts.push_back({ f[1].GetUInt32(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat(), f[5].GetFloat(), f[6].GetUInt32(),
                    f[7].GetUInt32() });
                ++rules;
            }
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ENCOUNTER_STAND_PAIRS)))
    {
        do
        {
            Field* const f = result->Fetch();
            if (Policy* const p = policyOf(f[0].GetUInt32(), "bot_encounter_stand_pair"))
            {
                p->StandPair = { f[1].GetUInt32(), f[2].GetUInt32(), f[3].GetFloat() };
                ++rules;
            }
        } while (result->NextRow());
    }

    std::vector<Loaded*> order;
    for (auto& [id, loaded] : byId)
        order.push_back(&loaded);
    std::stable_sort(order.begin(), order.end(), [](Loaded const* a, Loaded const* b)
    {
        return std::tie(a->Rule.MapId, a->Ordinal) < std::tie(b->Rule.MapId, b->Ordinal);
    });
    auto fresh = std::make_unique<std::vector<Policy>>();
    for (Loaded* loaded : order)
        fresh->push_back(std::move(loaded->Rule));
    uint32 const count = uint32(fresh->size());

    std::vector<Policy> const* const published = fresh.release();
    if (std::vector<Policy> const* const old = LoadedPolicies.exchange(published, std::memory_order_acq_rel))
    {
        std::lock_guard<std::mutex> lock(RetiredPoliciesLock);
        RetiredPolicies.emplace_back(old);
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} bot encounter policies ({} rules, {} dropped)", count, rules, dropped);
    BotEvent("Debug", "startup", "encounter_policies").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("policies", count).UInt("rules", rules).UInt("dropped", dropped).Emit();
    return count;
}

namespace
{
    std::string DumpFloat(float value)
    {
        return Trinity::StringFormat("{:.9g}", value);
    }

    std::string DumpList(std::vector<uint32> const& values)
    {
        if (values.empty())
            return "-";
        std::string out;
        for (uint32 value : values)
            out += Trinity::StringFormat("{}{}", out.empty() ? "" : ",", value);
        return out;
    }

    std::string DumpRoles(uint8 roles)
    {
        std::string out;
        for (std::pair<uint8, char const*> const& role : { std::pair<uint8, char const*>(TACTIC_ROLE_TANK, "tank"),
            { TACTIC_ROLE_HEALER, "healer" }, { TACTIC_ROLE_MELEE, "melee" }, { TACTIC_ROLE_RANGED, "ranged" } })
            if (roles & role.first)
                out += Trinity::StringFormat("{}{}", out.empty() ? "" : "|", role.second);
        return out.empty() ? "-" : out;
    }
}

std::vector<std::string> DumpPolicy(Policy const& policy)
{
    std::vector<std::string> lines;
    lines.push_back(Trinity::StringFormat("encounter {} map {}", policy.DungeonEncounterId, policy.MapId));
    lines.push_back(Trinity::StringFormat("  bosses {}", DumpList(policy.BossEntries)));
    lines.push_back(Trinity::StringFormat("  priority {}", DumpList(policy.PriorityAdds)));
    lines.push_back(Trinity::StringFormat("  intercept {}", DumpList(policy.InterceptAdds)));
    lines.push_back(Trinity::StringFormat("  spread {}", DumpList(policy.SpreadAdds)));
    lines.push_back(Trinity::StringFormat("  shield {}", policy.BossShieldAura));
    for (SoakRule const& rule : policy.Soaks)
        lines.push_back(Trinity::StringFormat("  soak caster={} spell={} radius={} soakers={} at_caster={} areatrigger={} prefer_low={}",
            rule.CasterEntry, rule.CastSpell, DumpFloat(rule.Radius), uint32(rule.Soakers), rule.AtCaster ? 1 : 0, rule.AtAreaTrigger ? 1 : 0,
            rule.PreferLowAura));
    lines.push_back(Trinity::StringFormat("  tank_swap aura={} stacks={} hold={} per_boss={} close={}", policy.TankSwap.Aura,
        uint32(policy.TankSwap.Stacks), DumpList(policy.TankSwap.HoldCasts), policy.TankSwap.PerBoss ? 1 : 0, DumpFloat(policy.TankSwap.CloseYd)));
    lines.push_back(Trinity::StringFormat("  tanks {}", policy.TankEachBoss ? "each_boss" : "-"));
    for (TankSoakRule const& rule : policy.TankSoaks)
        lines.push_back(Trinity::StringFormat("  tank_soak caster={} spell={} share={} gap_ms={}", rule.CasterEntry, rule.CastSpell,
            DumpFloat(rule.Share), rule.GapMs));
    lines.push_back(Trinity::StringFormat("  still_home {}", DumpList(policy.StillHomes)));
    for (BotTankAt::Rule const& rule : policy.TankAts)
        lines.push_back(Trinity::StringFormat("  tank_at boss={} x={} y={} from={} to={} cast={} lead_ms={}", rule.BossEntry, DumpFloat(rule.X),
            DumpFloat(rule.Y), DumpFloat(rule.FromPct), DumpFloat(rule.ToPct), rule.CastSpell, rule.LeadMs));
    if (policy.StandPair.BossA)
        lines.push_back(Trinity::StringFormat("  stand between {} {} gap={}", policy.StandPair.BossA, policy.StandPair.BossB,
            DumpFloat(policy.StandPair.GapYd)));
    lines.push_back(Trinity::StringFormat("  no_go {}", DumpFloat(policy.NoGoRadius)));
    lines.push_back(Trinity::StringFormat("  stand boss={} bearing={} ranged={} healer={} ranged_arc={} healer_arc={}",
        DumpFloat(policy.Stand.BossYd), DumpFloat(policy.Stand.Bearing), DumpFloat(policy.Stand.RangedYd),
        DumpFloat(policy.Stand.HealerYd), DumpFloat(policy.Stand.RangedArc), DumpFloat(policy.Stand.HealerArc)));
    lines.push_back(Trinity::StringFormat("  carried aura={} min={} dispel_min={} dispel_clear={} burst={} burst_delay_ms={} dispel_wait_left_ms={}",
        policy.Carried.Aura, DumpFloat(policy.Carried.MinYd), DumpFloat(policy.Carried.DispelMinYd), DumpFloat(policy.Carried.DispelClearYd),
        policy.Carried.BurstSpell, policy.Carried.BurstDelayMs, policy.Carried.DispelWaitLeftMs));
    if (policy.Arena.Radius > 0.0f)
        lines.push_back(Trinity::StringFormat("  arena x={} y={} radius={}", DumpFloat(policy.Arena.X), DumpFloat(policy.Arena.Y),
            DumpFloat(policy.Arena.Radius)));
    if (policy.Arena.HarmSpell)
        lines.push_back(Trinity::StringFormat("  arena_harm spell={}", policy.Arena.HarmSpell));
    for (WalkOutRule const& rule : policy.WalkOuts)
        lines.push_back(Trinity::StringFormat("  walk_out caster={} spell={} yards={}", rule.CasterEntry, rule.CastSpell, DumpFloat(rule.Yards)));
    for (CoverRule const& rule : policy.Covers)
        lines.push_back(Trinity::StringFormat("  cover cover={} caster={} spell={} stand={} tank={} half_arc={}", rule.CoverEntry,
            rule.CasterEntry, rule.CastSpell, DumpFloat(rule.StandYd), DumpFloat(rule.TankYd), DumpFloat(rule.HalfArc)));
    for (RaidCooldownRule const& rule : policy.RaidCooldowns)
        lines.push_back(Trinity::StringFormat("  raid_cooldown spell={} from_ms={} to_ms={}", rule.CastSpell, rule.FromMs, rule.ToMs));
    for (TacticRule const& rule : policy.Tactics)
        lines.push_back(Trinity::StringFormat("  tactic verb={} target={} roles={} conditions={} bot_gap_ms={}", TacticName(rule.Verb),
            TacticTargetName(rule.Target), DumpRoles(rule.Roles), (rule.Conditions & TACTIC_IF_NOT_SLOWED) ? "not_slowed" : "-",
            rule.BotGapMs));
    return lines;
}

namespace
{
    /// How often the creatures of a map changed, by instance id: instances that share a place search once more than they need to.
    std::array<std::atomic<uint32>, 4096> CreatureChanges{};

    std::atomic<uint32>& CreatureChangesOf(Map const* map) { return CreatureChanges[map->GetInstanceId() % CreatureChanges.size()]; }

    /// The policies of one map and the creatures of their boss entries in its world, read by every bot there until a creature enters or
    /// leaves the map. Life, combat, distance and phase are read live on every call, so only the search is shared.
    struct MapBosses
    {
        uint32 Changes = 0;
        uint32 ReadMs = 0;
        uint32 MapId = 0;
        uint32 InstanceId = 0;
        std::vector<Policy> const* Table = nullptr;
        std::vector<Policy const*> Policies;
        std::vector<std::pair<uint32, Creature*>> Creatures;
    };

    /// One thread updates a map at a time, so a per-thread table needs no lock. A map that moves to another thread leaves its entry behind:
    /// the next change of its creatures outdates it, and one unread for a while is given to another map.
    MapBosses const& BossesOf(Map* map)
    {
        constexpr uint32 UNREAD_MS = 60000;

        thread_local std::vector<MapBosses> cache;
        uint32 const now = GameTime::GetGameTimeMS();
        uint32 const changes = CreatureChangesOf(map).load(std::memory_order_acquire);
        std::vector<Policy> const* const table = &Policies();
        // A thread asks for the map it updates again and again.
        thread_local std::size_t last = 0;
        if (last < cache.size() && cache[last].InstanceId == map->GetInstanceId() && cache[last].MapId == map->GetId()
            && cache[last].Changes == changes && cache[last].Table == table)
        {
            cache[last].ReadMs = now;
            return cache[last];
        }
        MapBosses* free = nullptr;
        for (MapBosses& entry : cache)
        {
            if (entry.InstanceId == map->GetInstanceId() && entry.MapId == map->GetId())
            {
                if (entry.Changes == changes && entry.Table == table)
                {
                    entry.ReadMs = now;
                    last = std::size_t(&entry - cache.data());
                    return entry;
                }
                free = &entry;
                break;
            }
            if (getMSTimeDiff(entry.ReadMs, now) > UNREAD_MS)
                free = &entry;
        }
        MapBosses& fresh = free ? *free : cache.emplace_back();
        fresh.Changes = changes;
        fresh.ReadMs = now;
        fresh.MapId = map->GetId();
        fresh.InstanceId = map->GetInstanceId();
        fresh.Table = table;
        fresh.Policies.clear();
        fresh.Creatures.clear();
        for (Policy const& policy : *table)
            if (policy.MapId == fresh.MapId)
                fresh.Policies.push_back(&policy);
        if (fresh.Policies.empty())
            return fresh;
        for (auto const& [guid, creature] : map->GetObjectsStore().Data.FindContainer<Creature>())
            for (Policy const* const policy : fresh.Policies)
                if (std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) != policy->BossEntries.end())
                {
                    fresh.Creatures.emplace_back(creature->GetEntry(), creature);
                    break;
                }
        return fresh;
    }

    /// The nearest live creature of \a entry within BossSearchYards of \a bot, by the tests of FindNearestCreature.
    Creature* NearestBoss(Player const* bot, MapBosses const& bosses, uint32 entry)
    {
        BotPerf::CountShort<BotPerf::Id::EncounterPolicyCache>(true);
        Creature* nearest = nullptr;
        float range = BossSearchYards;
        for (auto const& [bossEntry, boss] : bosses.Creatures)
        {
            if (bossEntry != entry)
                continue;
            if (!boss->IsAlive() || !bot->GetPhaseShift().CanSee(boss->GetPhaseShift()) || !bot->IsWithinDist(boss, range)
                || !boss->CheckPrivateObjectOwnerVisibility(bot))
                continue;
            range = bot->GetDistance(boss);
            nearest = boss;
        }
        return nearest;
    }
}

uint32 CreatureChangesOn(Map const* map)
{
    return CreatureChangesOf(map).load(std::memory_order_acquire);
}

void NoteCreaturesChanged(Map const* map)
{
    CreatureChangesOf(map).fetch_add(1, std::memory_order_acq_rel);
}

std::vector<Creature*> EngagedBosses(Player const* bot, Policy const& policy)
{
    std::vector<Creature*> bosses;
    if (!bot || !bot->IsInWorld() || policy.MapId != bot->GetMapId())
        return bosses;
    MapBosses const& map = BossesOf(bot->GetMap());
    for (uint32 entry : policy.BossEntries)
    {
        Creature* const boss = NearestBoss(bot, map, entry);
        BotPerf::CountShort<BotPerf::Id::EncounterBossFind>(boss && boss->IsInCombat());
        if (boss && boss->IsInCombat())
            bosses.push_back(boss);
    }
    return bosses;
}

Policy const* ActivePolicy(Player const* bot, Creature** bossOut)
{
    if (bossOut)
        *bossOut = nullptr;
    if (!bot || !bot->IsInWorld() || !bot->GetMap()->IsDungeon())
        return nullptr;

    MapBosses const& map = BossesOf(bot->GetMap());
    // Only a boss in combat makes a policy active, so distances are measured only for the entries that have one.
    Creature* fought = nullptr;
    uint32 fighting = 0;
    for (auto const& [entry, boss] : map.Creatures)
        if (boss->IsInCombat())
        {
            fought = boss;
            ++fighting;
        }
    if (!fighting)
    {
        BotPerf::CountShort<BotPerf::Id::EncounterActivePolicy>();
        return nullptr;
    }
    // A boss that fights alone and is the only one of its entry decides by itself: the first policy with its entry, if the bot is in its reach.
    if (fighting == 1 && std::ranges::count(map.Creatures, fought->GetEntry(), &std::pair<uint32, Creature*>::first) == 1)
    {
        Creature* const boss = NearestBoss(bot, map, fought->GetEntry());
        BotPerf::CountShort<BotPerf::Id::EncounterBossFind>(boss != nullptr);
        auto const policy = boss ? std::ranges::find_if(map.Policies, [fought](Policy const* one)
            { return std::ranges::find(one->BossEntries, fought->GetEntry()) != one->BossEntries.end(); }) : map.Policies.end();
        if (policy == map.Policies.end())
        {
            BotPerf::CountShort<BotPerf::Id::EncounterActivePolicy>();
            return nullptr;
        }
        BotPerf::CountShort<BotPerf::Id::EncounterActivePolicy>(true);
        if (bossOut)
            *bossOut = boss;
        return *policy;
    }
    for (Policy const* const policy : map.Policies)
    {
        Creature* nearest = nullptr;
        for (uint32 entry : policy->BossEntries)
        {
            if (std::ranges::none_of(map.Creatures, [entry](std::pair<uint32, Creature*> const& boss) { return boss.first == entry && boss.second->IsInCombat(); }))
                continue;
            Creature* const boss = NearestBoss(bot, map, entry);
            BotPerf::CountShort<BotPerf::Id::EncounterBossFind>(boss && boss->IsInCombat());
            if (boss && boss->IsInCombat() && (!nearest || bot->GetExactDistSq(boss) < bot->GetExactDistSq(nearest)))
                nearest = boss;
        }
        if (!nearest)
            continue;
        BotPerf::CountShort<BotPerf::Id::EncounterActivePolicy>(true);
        if (bossOut)
            *bossOut = nearest;
        return policy;
    }
    BotPerf::CountShort<BotPerf::Id::EncounterActivePolicy>();
    return nullptr;
}

int PriorityRank(uint32 mapId, uint32 entry)
{
    for (Policy const& policy : Policies())
    {
        if (policy.MapId != mapId)
            continue;
        for (std::size_t i = 0; i < policy.PriorityAdds.size(); ++i)
            if (policy.PriorityAdds[i] == entry)
                return int(i);
    }
    return -1;
}

bool OnArenaFloor(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    if (!creature)
        return true;
    for (Policy const& policy : Policies())
        if (policy.MapId == creature->GetMapId() && policy.Arena.Radius > 0.0f
            && std::find(policy.SpreadAdds.begin(), policy.SpreadAdds.end(), creature->GetEntry()) != policy.SpreadAdds.end())
            return std::hypot(creature->GetPositionX() - policy.Arena.X, creature->GetPositionY() - policy.Arena.Y) <= policy.Arena.Radius;
    return true;
}

bool PriorityAddPastRim(Player const* bot, Unit const* unit, float& inward)
{
    if (!unit || !IsPriorityAddInCombat(unit) || IsWalkingSpreadAdd(unit))
        return false;
    Policy const* const policy = ActiveArena(bot);
    if (!policy)
        return false;
    float const dx = policy->Arena.X - unit->GetPositionX();
    float const dy = policy->Arena.Y - unit->GetPositionY();
    float const yd = std::hypot(dx, dy);
    if (!FoughtFromInside(policy->Arena.Radius, yd, unit->GetCombatReach() + bot->GetCombatReach()))
        return false;
    inward = std::atan2(dy, dx);
    return true;
}

bool IsWalkingSpreadAdd(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    if (!creature || !creature->IsAlive() || !creature->GetMap() || creature->movespline->Finalized() || !OnArenaFloor(creature))
        return false;
    for (Policy const& policy : Policies())
        if (policy.MapId == creature->GetMapId()
            && std::find(policy.SpreadAdds.begin(), policy.SpreadAdds.end(), creature->GetEntry()) != policy.SpreadAdds.end())
            return true;
    return false;
}

bool IsPriorityAddInCombat(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    // One under a control that makes it immune to damage (Banish) is nobody's fight until that ends.
    if (creature && creature->HasUnitState(UNIT_STATE_STUNNED) && creature->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
        return false;
    return creature && creature->IsAlive() && creature->IsInCombat() && creature->GetMap()
        && PriorityRank(creature->GetMapId(), creature->GetEntry()) >= 0 && OnArenaFloor(creature);
}

bool ActiveNoGo(Player const* bot, NoGo& noGo)
{
    noGo = NoGo();
    Creature* boss = nullptr;
    Policy const* const policy = ActivePolicy(bot, &boss);
    if (!policy || policy->NoGoRadius <= 0.0f || !boss)
        return false;
    noGo.Rule = policy;
    noGo.Boss = boss;
    noGo.X = boss->GetHomePosition().GetPositionX();
    noGo.Y = boss->GetHomePosition().GetPositionY();
    noGo.Radius = policy->NoGoRadius;
    return true;
}

bool InsideNoGo(NoGo const& noGo, float x, float y, float clearance)
{
    return noGo.Rule && std::hypot(x - noGo.X, y - noGo.Y) < noGo.Radius + clearance;
}

bool NoGoDetour(NoGo const& noGo, float clearance, float fromX, float fromY, float toX, float toY, float& wx, float& wy)
{
    if (!noGo.Rule)
        return false;
    return CircleDetour(noGo.X, noGo.Y, noGo.Radius + clearance, fromX, fromY, toX, toY, wx, wy);
}

bool CircleDetour(float cx, float cy, float radius, float fromX, float fromY, float toX, float toY, float& wx, float& wy)
{
    // A walker already inside leaves by the straight line.
    if (std::hypot(fromX - cx, fromY - cy) < radius)
        return false;
    // The segment's nearest point to the centre.
    float const dx = toX - fromX;
    float const dy = toY - fromY;
    float const lengthSq = dx * dx + dy * dy;
    float t = lengthSq > 0.0f ? ((cx - fromX) * dx + (cy - fromY) * dy) / lengthSq : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    float const nearX = fromX + t * dx;
    float const nearY = fromY + t * dy;
    // A segment that grazes the rim by a hair (a spot picked on the rim) needs no detour.
    constexpr float GrazeYd = 0.25f;
    if (std::hypot(nearX - cx, nearY - cy) >= radius - GrazeYd)
        return false;

    // Round the rim on the shorter side, by the rim points every 30 degrees: the next one ahead of the walker's own
    // bearing (a fixed point, so a walk re-planned every tick keeps its waypoint until it gets there).
    constexpr float RimStep = float(M_PI) / 6.0f;
    float const fromAngle = std::atan2(fromY - cy, fromX - cx);
    float const toAngle = std::atan2(toY - cy, toX - cx);
    float const diff = std::remainder(toAngle - fromAngle, float(2.0 * M_PI));
    float const sign = diff < 0.0f ? -1.0f : 1.0f;
    // The next rim point at least 10 degrees ahead, but never past the destination's own bearing.
    float const ahead = fromAngle + sign * 0.17f;
    float next = sign > 0.0f ? std::ceil(ahead / RimStep) * RimStep : std::floor(ahead / RimStep) * RimStep;
    if (std::fabs(std::remainder(next - fromAngle, float(2.0 * M_PI))) > std::fabs(diff))
        next = toAngle;
    float const ring = radius / std::cos(RimStep / 2.0f) + 1.0f;
    wx = cx + std::cos(next) * ring;
    wy = cy + std::sin(next) * ring;
    return true;
}

bool IsWalkOutCast(Policy const& policy, uint32 creatureEntry, uint32 spellId)
{
    return std::any_of(policy.WalkOuts.begin(), policy.WalkOuts.end(), [creatureEntry, spellId](WalkOutRule const& rule)
    {
        return rule.CasterEntry == creatureEntry && rule.CastSpell == spellId;
    });
}

bool RaidCooldownWindow(Player const* bot, uint32 leadMs)
{
    Policy const* const policy = ActivePolicy(bot);
    if (!policy || policy->RaidCooldowns.empty())
        return false;
    uint32 const now = GameTime::GetGameTimeMS();
    for (Creature const* boss : EngagedBosses(bot, *policy))
        for (RaidCooldownRule const& rule : policy->RaidCooldowns)
            if (uint32 const last = sBotHealPredict->LastCastMs(boss, rule.CastSpell))
                if (now - last >= rule.FromMs && now - last <= rule.ToMs)
                    return true;
    if (leadMs)
        for (Creature const* boss : EngagedBosses(bot, *policy))
            for (RaidCooldownRule const& rule : policy->RaidCooldowns)
                if (Spell const* const cast = boss->FindCurrentSpellBySpellId(rule.CastSpell); cast && cast->getState() == SPELL_STATE_PREPARING)
                    if (uint32(std::max(0, cast->GetTimer())) + rule.FromMs <= leadMs)
                        return true;
    return false;
}

std::vector<OpenRaidCooldown> RaidCooldownWindows(Player const* bot)
{
    std::vector<OpenRaidCooldown> out;
    Policy const* const policy = ActivePolicy(bot);
    if (!policy || policy->RaidCooldowns.empty())
        return out;
    uint32 const now = GameTime::GetGameTimeMS();
    for (Creature const* boss : EngagedBosses(bot, *policy))
        for (RaidCooldownRule const& rule : policy->RaidCooldowns)
            if (uint32 const last = sBotHealPredict->LastCastMs(boss, rule.CastSpell))
                if (now - last >= rule.FromMs && now - last <= rule.ToMs)
                    out.push_back({ boss->GetGUID(), rule.CastSpell, last, last + rule.FromMs, last + rule.ToMs });
    return out;
}

bool DispelHeld(Unit const* unit, uint32 auraId)
{
    Player const* const bearer = unit ? unit->ToPlayer() : nullptr;
    if (!bearer || !auraId || !bearer->IsInWorld())
        return false;
    bool listed = false;
    for (Policy const& policy : Policies())
        if (policy.Carried.Aura == auraId && policy.MapId == bearer->GetMapId())
            listed = true;
    if (!listed)
        return false;

    NoGo noGo;
    if (!ActiveNoGo(bearer, noGo) || noGo.Rule->Carried.Aura != auraId)
        return false;
    // The wait lasts while the bearer can still walk to its drop: past it the area lands where the bearer stands whether
    // the aura is dispelled or expires, and only its damage is left to stop.
    if (Aura const* const aura = bearer->GetAura(auraId); !aura || aura->GetDuration() <= int32(noGo.Rule->Carried.DispelWaitLeftMs))
        return false;
    if (std::hypot(bearer->GetPositionX() - noGo.X, bearer->GetPositionY() - noGo.Y) < noGo.Rule->Carried.DispelMinYd)
        return true;
    if (Group const* const group = bearer->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            // Another bearer of the aura is no reason to wait: its own area lands beside this one either way.
            if (member && member != bearer && member->IsAlive() && member->IsInMap(bearer) && !member->HasAura(auraId)
                && bearer->GetExactDist2d(member) < noGo.Rule->Carried.DispelClearYd)
                return true;
        }
    return false;
}

namespace
{
    /// Whether `hazard` is one a walk of the encounter goes round: a ground area, not a front arc and not the periodic
    /// aura round one of the encounter's own bosses (every melee spot keeps that).
    bool RoutedHazard(BotHazard::Hazard const& hazard, Policy const* policy)
    {
        if (!hazard.Source || hazard.Frontal)
            return false;
        if (Creature const* const creature = hazard.Source->ToCreature(); creature && !hazard.HasPoint && policy
            && std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) != policy->BossEntries.end())
            return false;
        return true;
    }

    /// The side (+1 counter-clockwise, -1 clockwise) each bot last went round a ground hazard by, and the hazard's centre:
    /// a walk re-planned at every rim point keeps that side while the hazard is the one in its way, so a side whose next
    /// rim point another hazard blocks does not send it back to the point it came from.
    /// The process-wide encounter board (bots on a map with no instance controller): its tactic part under
    /// `TacticMutex`, its hazard sides under `HazardSidesLock`.
    BotEncounterBoard& GlobalBoard()
    {
        static BotEncounterBoard board;
        return board;
    }
    std::mutex HazardSidesLock;
    constexpr uint32 HazardSideKeepMs = 10000;

    /// The hazard sides of the board `bot`'s map uses, locked.
    BotBoardRef<BotEncounterBoard> HazardSidesOf(Player const* bot)
    {
        return BotBoardRef<BotEncounterBoard>(BotControllerRef::OfObject(bot), &BotInstanceController::EncounterBoard, HazardSidesLock,
            GlobalBoard());
    }

    /// The floor under a waypoint (x, y) of `bot`'s walk, within a step of the floor the bot stands on: true and its height
    /// in `z`. A point with no floor there (inside a wall or a rock, past the edge of the room's model where only the
    /// terrain far below is found) is no waypoint: a move to it has no path and its straight spline runs into the ground.
    bool WaypointFloor(Player const* bot, float x, float y, float& z)
    {
        constexpr float StepUpYd = 2.5f;
        constexpr float StepDownYd = 3.0f;
        float const botZ = bot->GetPositionZ();
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, botZ + StepUpYd, true, StepUpYd + StepDownYd);
        if (!std::isfinite(ground) || ground <= INVALID_HEIGHT || ground < botZ - StepDownYd || ground > botZ + StepUpYd)
            return false;
        z = ground;
        return true;
    }

    /// A walk of `bot` to (x, y) round the ground hazards of the fight: an end inside one moves to its edge on the bot's
    /// side, and a straight line that crosses one goes round the first it crosses. True when rewritten. `reachOnly`: the
    /// still creatures' reaches (`bot_hazard_creature_reach`) alone.
    bool HazardDetour(Player* bot, Policy const* policy, float& x, float& y, bool reachOnly)
    {
        auto routed = [policy, reachOnly](BotHazard::Hazard const& hazard)
        {
            return RoutedHazard(hazard, policy) && (!reachOnly || hazard.ReachEntry);
        };
        std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE);
        if (hazards.empty())
            return false;
        float const fromX = bot->GetPositionX();
        float const fromY = bot->GetPositionY();
        auto grown = [bot](BotHazard::Hazard const& hazard)
        {
            return hazard.Radius + bot->GetCombatReach() + hazard.SourceReach() + 1.0f;
        };
        bool rewritten = false;
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!routed(hazard))
                continue;
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            float const radius = grown(hazard);
            // A bot inside the hazard is the escape's to move.
            if (std::hypot(fromX - cx, fromY - cy) < radius)
                continue;
            if (std::hypot(x - cx, y - cy) < radius)
            {
                float const angle = std::atan2(fromY - cy, fromX - cx);
                x = cx + std::cos(angle) * (radius + 0.5f);
                y = cy + std::sin(angle) * (radius + 0.5f);
                rewritten = true;
            }
        }
        // The first hazard along the line is gone round, by the rim point on either side that the bot walks to without
        // entering any hazard and that is no hazard's inside itself, the shorter way to the end first. The rim points
        // start at least 10 degrees ahead of the walker's own bearing and a yard from it: a walker standing on a rim
        // point (the last leg's end) is sent on to the next one, not to the point under it.
        struct Disk
        {
            float X;
            float Y;
            float R;
        };
        std::vector<Disk> disks;
        // The hazards the bot stands in: the walk leaves them, so no waypoint of it lies inside one. A rim point of the
        // next hazard inside the one the bot stands in kept a bot walking between two such points while it stood in
        // the area.
        std::vector<Disk> inside;
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!routed(hazard))
                continue;
            Disk disk{ 0.0f, 0.0f, grown(hazard) };
            BotHazard::GetCentre(hazard, disk.X, disk.Y);
            // A hazard the bot stands in is the escape's.
            if (std::hypot(fromX - disk.X, fromY - disk.Y) >= disk.R)
                disks.push_back(disk);
            else
                inside.push_back(disk);
        }
        auto insideAny = [&](float px, float py)
        {
            return std::any_of(inside.begin(), inside.end(), [px, py](Disk const& disk)
            {
                return std::hypot(px - disk.X, py - disk.Y) < disk.R;
            });
        };
        auto crosses = [&](float ax, float ay, float bx, float by, Disk const& disk, float* along)
        {
            float const sx = bx - ax;
            float const sy = by - ay;
            float const lsq = sx * sx + sy * sy;
            float t = lsq > 0.0f ? ((disk.X - ax) * sx + (disk.Y - ay) * sy) / lsq : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            if (along)
                *along = t;
            return std::hypot(ax + t * sx - disk.X, ay + t * sy - disk.Y) < disk.R;
        };
        auto clearWalk = [&](float px, float py)
        {
            for (Disk const& disk : disks)
                if (std::hypot(px - disk.X, py - disk.Y) < disk.R || crosses(fromX, fromY, px, py, disk, nullptr))
                    return false;
            return !insideAny(px, py);
        };
        Disk const* first = nullptr;
        float firstT = 2.0f;
        for (Disk const& disk : disks)
        {
            float t = 0.0f;
            if (crosses(fromX, fromY, x, y, disk, &t) && t < firstT)
            {
                firstT = t;
                first = &disk;
            }
        }
        if (!first)
            return rewritten;
        // In the whole party's circle a way round that leaves it is none.
        std::optional<BotGroundWalk::Disk> const circle = BotAI::PartyCircleOf(bot);
        bool const bound = circle && std::hypot(x - circle->X, y - circle->Y) <= circle->Radius + 0.5f;
        auto const outOfCircle = [&](float px, float py) { return bound && std::hypot(px - circle->X, py - circle->Y) > circle->Radius; };
        // Round still creatures the whole way is searched first, with the usual yard to each of them and then with less: where several stand
        // side by side the rim of the first one shows no gap between the others.
        if (reachOnly && inside.empty())
        {
            constexpr float UsualYd = 1.0f;
            constexpr float LeastYd = 0.25f;
            std::vector<BotGroundWalk::Disk> reaches;
            for (Disk const& disk : disks)
                reaches.push_back({ disk.X, disk.Y, disk.R - UsualYd });
            float wayZ = 0.0f;
            if (std::optional<BotGroundWalk::Step> const way = BotGroundWalk::ClearWay(fromX, fromY, x, y, reaches, { UsualYd, LeastYd });
                way && !outOfCircle(way->X, way->Y) && WaypointFloor(bot, way->X, way->Y, wayZ))
            {
                rewritten = rewritten || way->Around;
                x = way->X;
                y = way->Y;
                return rewritten;
            }
        }
        constexpr float RimStep = float(M_PI) / 6.0f;
        float const ring = first->R / std::cos(RimStep / 2.0f) + 1.0f;
        float const fromAngle = std::atan2(fromY - first->Y, fromX - first->X);
        float bestCost = -1.0f;
        float bestX = 0.0f;
        float bestY = 0.0f;
        float bestSign = 0.0f;
        uint32 const now = GameTime::GetGameTimeMS();
        float keptSign = 0.0f;
        {
            BotBoardRef<BotEncounterBoard> const board = HazardSidesOf(bot);
            auto const kept = board->HazardSides.find(bot->GetGUID());
            if (kept != board->HazardSides.end() && now - kept->second.Ms <= HazardSideKeepMs
                && std::hypot(kept->second.X - first->X, kept->second.Y - first->Y) < 1.0f)
                keptSign = kept->second.Sign;
        }
        float const firstSign = keptSign != 0.0f ? keptSign : 1.0f;
        // A rim point is a waypoint only with a floor under it at the walker's own height (`WaypointFloor`).
        float floorZ = 0.0f;
        // A side whose rim points another hazard blocks goes round both on an outer ring, one disk radius further out:
        // its points 30 degrees apart are reached from the inner ring without entering the first disk, so a walker boxed
        // in between two hazards on the rim does not turn back to the side it came from.
        float const outerRing = ring + first->R;
        for (float const sign : { firstSign, -firstSign })
        {
            // The side kept from the last leg round this hazard goes first, and is taken whenever it has a clear point.
            if (keptSign != 0.0f && sign != keptSign && bestCost >= 0.0f)
                break;
            float const ahead = fromAngle + sign * 0.17f;
            float const startAngle = (sign > 0.0f ? std::ceil(ahead / RimStep) : std::floor(ahead / RimStep)) * RimStep;
            bool found = false;
            for (float const radius : { ring, outerRing })
            {
                for (uint32 step = 1; step <= (radius == ring ? 6u : 3u); ++step)
                {
                    float const angle = startAngle + sign * float(step - 1) * RimStep;
                    float const px = first->X + std::cos(angle) * radius;
                    float const py = first->Y + std::sin(angle) * radius;
                    if (std::hypot(px - fromX, py - fromY) < 1.0f || outOfCircle(px, py) || !clearWalk(px, py) || !WaypointFloor(bot, px, py, floorZ))
                        continue;
                    float const cost = std::hypot(px - fromX, py - fromY) + std::hypot(x - px, y - py);
                    if (bestCost < 0.0f || cost < bestCost)
                    {
                        bestCost = cost;
                        bestX = px;
                        bestY = py;
                        bestSign = sign;
                    }
                    found = true;
                    break;
                }
                if (found)
                    break;
            }
        }
        if (bestSign != 0.0f)
        {
            BotBoardRef<BotEncounterBoard> const board = HazardSidesOf(bot);
            board->HazardSides[bot->GetGUID()] = { first->X, first->Y, bestSign, now };
        }
        if (bestCost < 0.0f)
        {
            // No clear rim point: the plain way round the first hazard, unless that point lies in the hazard the bot
            // stands in (the straight walk out is then shorter in it).
            float px = 0.0f;
            float py = 0.0f;
            if (!CircleDetour(first->X, first->Y, first->R, fromX, fromY, x, y, px, py) || insideAny(px, py) || outOfCircle(px, py))
                return rewritten;
            bestX = px;
            bestY = py;
        }
        x = bestX;
        y = bestY;
        return true;
    }
}

Policy const* ActiveArena(Player const* bot)
{
    Creature* boss = nullptr;
    Policy const* const policy = ActivePolicy(bot, &boss);
    if (!policy || policy->Arena.Radius <= 0.0f || !boss)
        return nullptr;
    // A member on another floor (fallen below the arena) or far from it is not on the arena.
    constexpr float FloorYd = 6.0f;
    constexpr float NearYd = 30.0f;
    if (std::fabs(bot->GetPositionZ() - boss->GetPositionZ()) > FloorYd
        || std::hypot(bot->GetPositionX() - policy->Arena.X, bot->GetPositionY() - policy->Arena.Y) > policy->Arena.Radius + NearYd)
        return nullptr;
    return policy;
}

ArenaRule const* HurtingArena(Creature const* boss)
{
    if (!boss)
        return nullptr;
    for (Policy const& policy : Policies())
        if (policy.MapId == boss->GetMapId() && policy.Arena.HarmSpell && policy.Arena.Radius > 0.0f
            && std::find(policy.BossEntries.begin(), policy.BossEntries.end(), boss->GetEntry()) != policy.BossEntries.end())
            return &policy.Arena;
    return nullptr;
}

namespace
{
    /// The end of a walk outside the engaged arena moves to its rim on the end's bearing from the centre. True when moved.
    bool ArenaClamp(Player* bot, float& x, float& y, float& z, float placeYd)
    {
        Policy const* const policy = ActiveArena(bot);
        if (!policy)
            return false;
        ArenaRule const& arena = policy->Arena;
        // A spot the guide places the tank at (`tank_at`) is floor, past the rim too.
        constexpr float TankSpotYd = 2.0f;
        if (BotTankAt::SpotNear(policy->TankAts, x, y, TankSpotYd) || !KeepOnFloor(arena.X, arena.Y, arena.Radius, placeYd, x, y))
            return false;
        if (!WaypointFloor(bot, x, y, z))
        {
            z = bot->GetPositionZ();
            bot->UpdateAllowedPositionZ(x, y, z);
        }
        return true;
    }

    bool NoGoDetourFor(Player* bot, float& x, float& y, float& z, bool hazards);

    /// A front shape announced or cast toward a direction (a line, or an arc from its source along Facing) that the walks
    /// of the fight go round: a scripted pending line or cone, or a spell-area cast_line row.
    bool RoutedFrontShape(BotHazard::Hazard const& hazard)
    {
        return hazard.Source && hazard.Frontal && hazard.TriggerSpellId != 0 && hazard.Radius > 0.0f;
    }

    float WrapPi(float angle)
    {
        while (angle > float(M_PI))
            angle -= float(2.0 * M_PI);
        while (angle < -float(M_PI))
            angle += float(2.0 * M_PI);
        return angle;
    }

    /// Whether (px, py) lies in the front shape grown by `clearance`.
    bool InsideFrontShape(BotHazard::Hazard const& hazard, float px, float py, float clearance)
    {
        float const dx = px - hazard.Source->GetPositionX();
        float const dy = py - hazard.Source->GetPositionY();
        if (hazard.HalfWidth > 0.0f)
        {
            float const along = dx * std::cos(hazard.Facing) + dy * std::sin(hazard.Facing);
            float const across = -dx * std::sin(hazard.Facing) + dy * std::cos(hazard.Facing);
            return along >= -clearance && along <= hazard.Radius + clearance && std::fabs(across) <= hazard.HalfWidth + clearance;
        }
        float const distance = std::hypot(dx, dy);
        if (distance > hazard.Radius + clearance)
            return false;
        if (distance <= clearance)
            return true;
        float const off = std::fabs(WrapPi(std::atan2(dy, dx) - hazard.Facing)) - hazard.HalfAngle;
        if (off <= 0.0f)
            return true;
        return off < float(M_PI / 2.0) && distance * std::sin(off) <= clearance;
    }

    /// Whether the straight walk from (ax, ay) to (bx, by) enters the front shape grown by `clearance` (sampled every
    /// half yard, both ends included).
    bool WalkEntersFrontShape(BotHazard::Hazard const& hazard, float ax, float ay, float bx, float by, float clearance,
        float* along = nullptr)
    {
        float const length = std::hypot(bx - ax, by - ay);
        uint32 const steps = std::max(1u, uint32(std::ceil(length / 0.5f)));
        for (uint32 i = 0; i <= steps; ++i)
        {
            float const t = float(i) / float(steps);
            if (InsideFrontShape(hazard, ax + t * (bx - ax), ay + t * (by - ay), clearance))
            {
                if (along)
                    *along = t;
                return true;
            }
        }
        return false;
    }

    /// The waypoints round a front shape, `margin` outside it: a line's four corners past its ends; an arc's point
    /// behind its source, and on each side of it a point beside its edge at half and at full reach and one past its rim.
    std::vector<std::pair<float, float>> FrontShapeWaypoints(BotHazard::Hazard const& hazard, float margin)
    {
        std::vector<std::pair<float, float>> points;
        float const sx = hazard.Source->GetPositionX();
        float const sy = hazard.Source->GetPositionY();
        float const c = std::cos(hazard.Facing);
        float const s = std::sin(hazard.Facing);
        auto at = [&](float along, float across)
        {
            points.emplace_back(sx + along * c - across * s, sy + along * s + across * c);
        };
        if (hazard.HalfWidth > 0.0f)
        {
            for (float const along : { -margin, hazard.Radius + margin })
                for (float const sign : { 1.0f, -1.0f })
                    at(along, sign * (hazard.HalfWidth + margin));
            return points;
        }
        auto polar = [&](float radius, float angle)
        {
            points.emplace_back(sx + radius * std::cos(angle), sy + radius * std::sin(angle));
        };
        polar(margin, hazard.Facing + float(M_PI));
        for (float const sign : { 1.0f, -1.0f })
        {
            for (float const radius : { std::max(hazard.Radius * 0.5f, margin * 1.5f), hazard.Radius + margin })
                polar(radius, hazard.Facing + sign * (hazard.HalfAngle + std::asin(std::min(1.0f, margin / radius)) + 0.05f));
            polar(hazard.Radius + margin * 1.5f, hazard.Facing + sign * hazard.HalfAngle * 0.5f);
        }
        return points;
    }

    /// The last time each bot's walk waited for a front shape it had no way round (`FrontShapeDetour`).
    std::mutex FrontHoldLock;
    std::unordered_map<ObjectGuid, uint32> FrontHoldMs;
    constexpr uint32 FrontHoldKeepMs = 600;
    /// The last `front_detour` row per bot: a walk re-planned every tick logs its detour once a second.
    std::unordered_map<ObjectGuid, uint32> FrontLogMs;
    bool FrontLogDue(Player const* bot)
    {
        uint32 const now = GameTime::GetGameTimeMS();
        std::lock_guard<std::mutex> lock(FrontHoldLock);
        uint32& last = FrontLogMs[bot->GetGUID()];
        if (last && now - last < 1000)
            return false;
        last = now | 1u;
        return true;
    }

    /// The boss that holds its ground (no combat movement) and swings at `bot`, or null.
    Creature* StillBossOn(Player* bot)
    {
        for (Unit* const attacker : bot->getAttackers())
        {
            Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
            if (!creature || !creature->IsAlive() || creature->GetVictim() != bot || !creature->IsAIEnabled())
                continue;
            if (ScriptedAI const* const ai = dynamic_cast<ScriptedAI const*>(creature->AI()); ai && !ai->IsCombatMovementAllowed())
                return creature;
        }
        return nullptr;
    }

    /// Whether (px, py) lies in a ground hazard of `hazards`: a circle on the ground (an area trigger, a ground effect, an
    /// announced impact), not a front shape and not a creature's reach.
    bool InsideGroundHazard(std::vector<BotHazard::Hazard> const& hazards, float px, float py, float clearance)
    {
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.Source || hazard.Frontal || hazard.HalfWidth > 0.0f || hazard.Radius <= 0.0f || hazard.ReachEntry)
                continue;
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            if (std::hypot(px - cx, py - cy) <= hazard.Radius + clearance)
                return true;
        }
        return false;
    }

    /// A yard walked inside a ground hazard weighs this many yards walked out of one: a detour round a front shape goes
    /// round the ground hazards when a waypoint allows it, else crosses them where they are narrowest.
    constexpr float GROUND_CROSS_COST = 8.0f;

    /// The yards of the straight walk from (ax, ay) to (bx, by) that lie inside a ground hazard, sampled every half yard.
    float GroundYdOnWalk(std::vector<BotHazard::Hazard> const& hazards, float ax, float ay, float bx, float by, float clearance)
    {
        float const length = std::hypot(bx - ax, by - ay);
        if (length < 0.5f)
            return 0.0f;
        uint32 const steps = uint32(length / 0.5f);
        uint32 inside = 0;
        for (uint32 i = 1; i <= steps; ++i)
        {
            float const t = float(i) / float(steps);
            if (InsideGroundHazard(hazards, ax + (bx - ax) * t, ay + (by - ay) * t, clearance))
                ++inside;
        }
        return length * float(inside) / float(steps);
    }

    /// A walk of `bot` to (x, y) round the front shapes announced in the fight: an end inside one moves out of it on the
    /// bot's side, and a walk that enters one goes by the waypoint round it the bot reaches without entering any, the
    /// shorter way to the end first. With no such waypoint the bot waits where it stands until the shape has landed.
    /// True when rewritten. A shape the bot stands in is the escape's.
    bool FrontShapeDetour(Player* bot, float& x, float& y, float& z)
    {
        std::vector<BotHazard::Hazard> const all = BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE);
        std::vector<BotHazard::Hazard> shapes;
        for (BotHazard::Hazard const& hazard : all)
            if (RoutedFrontShape(hazard))
                shapes.push_back(hazard);
        if (shapes.empty())
            return false;
        float const clearance = bot->GetCombatReach() + 1.0f;
        float const margin = clearance + 1.0f;
        float const fromX = bot->GetPositionX();
        float const fromY = bot->GetPositionY();
        std::erase_if(shapes, [&](BotHazard::Hazard const& hazard) { return InsideFrontShape(hazard, fromX, fromY, clearance); });
        if (shapes.empty())
            return false;

        bool rewritten = false;
        BotHazard::Hazard const* clampedIn = nullptr;
        for (BotHazard::Hazard const& hazard : shapes)
        {
            if (!InsideFrontShape(hazard, x, y, clearance))
                continue;
            float const sx = hazard.Source->GetPositionX();
            float const sy = hazard.Source->GetPositionY();
            if (hazard.HalfWidth > 0.0f)
            {
                float const c = std::cos(hazard.Facing);
                float const s = std::sin(hazard.Facing);
                float const along = (x - sx) * c + (y - sy) * s;
                float const botAcross = -(fromX - sx) * s + (fromY - sy) * c;
                float const across = (botAcross >= 0.0f ? 1.0f : -1.0f) * (hazard.HalfWidth + margin);
                x = sx + along * c - across * s;
                y = sy + along * s + across * c;
            }
            else
            {
                float const distance = std::max(std::hypot(x - sx, y - sy), margin * 1.5f);
                float const botSide = WrapPi(std::atan2(fromY - sy, fromX - sx) - hazard.Facing) >= 0.0f ? 1.0f : -1.0f;
                float const angle = hazard.Facing + botSide * (hazard.HalfAngle + std::asin(std::min(1.0f, margin / distance)) + 0.05f);
                x = sx + distance * std::cos(angle);
                y = sy + distance * std::sin(angle);
            }
            clampedIn = &hazard;
            rewritten = true;
        }

        BotHazard::Hazard const* first = nullptr;
        float firstT = 2.0f;
        for (BotHazard::Hazard const& hazard : shapes)
        {
            float t = 0.0f;
            if (WalkEntersFrontShape(hazard, fromX, fromY, x, y, clearance, &t) && t < firstT)
            {
                firstT = t;
                first = &hazard;
            }
        }
        // A walk held short of a front shape does not end in a ground hazard: it ends at the nearest point out of every ground
        // hazard and every front shape that the bot reaches without entering a front shape, else where it was sent.
        auto outOfGround = [&](float& ex, float& ey, float& ez)
        {
            if (!InsideGroundHazard(all, ex, ey, clearance))
                return false;
            float bestYd = -1.0f;
            float bestX = 0.0f;
            float bestY = 0.0f;
            float bestZ = 0.0f;
            for (float ring = 2.0f; ring <= 16.0f; ring += 2.0f)
            {
                for (uint32 step = 0; step < 16; ++step)
                {
                    float const angle = float(step) * float(M_PI) / 8.0f;
                    float const px = ex + ring * std::cos(angle);
                    float const py = ey + ring * std::sin(angle);
                    float pz = 0.0f;
                    if (InsideGroundHazard(all, px, py, clearance))
                        continue;
                    bool blocked = false;
                    for (BotHazard::Hazard const& hazard : all)
                        if (RoutedFrontShape(hazard) && (InsideFrontShape(hazard, px, py, clearance)
                            || WalkEntersFrontShape(hazard, fromX, fromY, px, py, clearance)))
                            blocked = true;
                    if (blocked || !WaypointFloor(bot, px, py, pz))
                        continue;
                    float const yd = std::hypot(px - fromX, py - fromY);
                    if (bestYd < 0.0f || yd < bestYd)
                    {
                        bestYd = yd;
                        bestX = px;
                        bestY = py;
                        bestZ = pz;
                    }
                }
                if (bestYd >= 0.0f)
                    break;
            }
            if (bestYd < 0.0f)
                return false;
            ex = bestX;
            ey = bestY;
            ez = bestZ;
            return true;
        };

        if (!first)
        {
            if (rewritten && !WaypointFloor(bot, x, y, z))
            {
                x = fromX;
                y = fromY;
                z = bot->GetPositionZ();
            }
            if (rewritten && outOfGround(x, y, z))
            {
                if (FrontLogDue(bot))
                    BotEvent("Combat", "encounter", "front_detour").Bot(bot).UInt("spell", clampedIn->SpellId)
                        .Str("what", "end_out_of_ground").Real("x", x).Real("y", y).Emit();
                return true;
            }
            if (rewritten && FrontLogDue(bot))
                BotEvent("Combat", "encounter", "front_detour").Bot(bot).UInt("spell", clampedIn->SpellId)
                    .Str("what", "end_moved_out").Real("x", x).Real("y", y).Emit();
            return rewritten;
        }

        auto clearWalk = [&](float px, float py)
        {
            for (BotHazard::Hazard const& hazard : shapes)
                if (WalkEntersFrontShape(hazard, fromX, fromY, px, py, clearance))
                    return false;
            return true;
        };
        // The tank of a boss that holds its ground, walking to a spot in the boss's reach, goes round only by a waypoint
        // in that reach too, else waits for the shape to land: the boss swings its ranged attack at it out of reach.
        Creature* const stillBoss = StillBossOn(bot);
        bool const keepReach = stillBoss && bot->IsWithinMeleeRangeAt(Position(x, y, z), stillBoss);
        float bestCost = -1.0f;
        float bestX = 0.0f;
        float bestY = 0.0f;
        float bestZ = 0.0f;
        for (auto const& [px, py] : FrontShapeWaypoints(*first, margin))
        {
            float floorZ = 0.0f;
            if (std::hypot(px - fromX, py - fromY) < 1.0f || !clearWalk(px, py) || !WaypointFloor(bot, px, py, floorZ))
                continue;
            if (keepReach && !bot->IsWithinMeleeRangeAt(Position(px, py, floorZ), stillBoss))
                continue;
            if (InsideGroundHazard(all, px, py, clearance))
                continue;
            float const cost = std::hypot(px - fromX, py - fromY) + std::hypot(x - px, y - py)
                + GROUND_CROSS_COST * (GroundYdOnWalk(all, fromX, fromY, px, py, clearance) + GroundYdOnWalk(all, px, py, x, y, clearance));
            if (bestCost < 0.0f || cost < bestCost)
            {
                bestCost = cost;
                bestX = px;
                bestY = py;
                bestZ = floorZ;
            }
        }
        if (bestCost < 0.0f)
        {
            float wx = fromX;
            float wy = fromY;
            float wz = bot->GetPositionZ();
            if (outOfGround(wx, wy, wz))
            {
                if (FrontLogDue(bot))
                    BotEvent("Combat", "encounter", "front_detour").Bot(bot).UInt("spell", first->SpellId).Str("what", "wait_out_of_ground")
                        .Str("source", first->Source->GetName()).Real("x", wx).Real("y", wy).Emit();
                x = wx;
                y = wy;
                z = wz;
                return true;
            }
            if (FrontLogDue(bot))
                BotEvent("Combat", "encounter", "front_detour").Bot(bot).UInt("spell", first->SpellId).Str("what", "wait")
                .Str("source", first->Source->GetName()).Real("to_x", x).Real("to_y", y).Emit();
            x = fromX;
            y = fromY;
            z = bot->GetPositionZ();
            std::lock_guard<std::mutex> lock(FrontHoldLock);
            FrontHoldMs[bot->GetGUID()] = GameTime::GetGameTimeMS() | 1u;
            return true;
        }
        if (FrontLogDue(bot))
            BotEvent("Combat", "encounter", "front_detour").Bot(bot).UInt("spell", first->SpellId).Str("what", "round")
            .Str("source", first->Source->GetName()).Str("shape", first->HalfWidth > 0.0f ? "line" : "arc")
            .Real("to_x", x).Real("to_y", y).Real("via_x", bestX).Real("via_y", bestY).Emit();
        x = bestX;
        y = bestY;
        z = bestZ;
        return true;
    }
}

bool WalkEntersFrontShape(Player* bot, float x, float y)
{
    if (!bot)
        return false;
    float const clearance = bot->GetCombatReach() + 1.0f;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
        if (RoutedFrontShape(hazard) && !InsideFrontShape(hazard, bot->GetPositionX(), bot->GetPositionY(), clearance)
            && WalkEntersFrontShape(hazard, bot->GetPositionX(), bot->GetPositionY(), x, y, clearance))
            return true;
    return false;
}

bool FrontShapeHeld(Player const* bot)
{
    std::lock_guard<std::mutex> lock(FrontHoldLock);
    auto const it = FrontHoldMs.find(bot->GetGUID());
    return it != FrontHoldMs.end() && uint32(GameTime::GetGameTimeMS()) - it->second <= FrontHoldKeepMs;
}

bool DetourFor(Player* bot, float& x, float& y, float& z, bool hazards, float placeYd)
{
    if (!bot)
        return false;
    bool const clamped = ArenaClamp(bot, x, y, z, placeYd);
    bool const noGo = NoGoDetourFor(bot, x, y, z, hazards);
    bool const front = hazards && FrontShapeDetour(bot, x, y, z);
    return noGo || clamped || front;
}

namespace
{
bool NoGoDetourFor(Player* bot, float& x, float& y, float& z, bool hazards)
{
    NoGo noGo;
    if (!bot)
        return false;
    if (!ActiveNoGo(bot, noGo))
    {
        // An encounter with no no-go disk: a walk goes round the creatures that strike a player who touches them.
        Policy const* const policy = hazards ? ActivePolicy(bot) : nullptr;
        float wx = x;
        float wy = y;
        float wz = z;
        if (!policy || !HazardDetour(bot, policy, wx, wy, true) || !WaypointFloor(bot, wx, wy, wz))
            return false;
        x = wx;
        y = wy;
        z = wz;
        return true;
    }
    float const clearance = bot->GetCombatReach() + 1.0f;
    float const rim = noGo.Radius + clearance;
    float const botYd = std::hypot(bot->GetPositionX() - noGo.X, bot->GetPositionY() - noGo.Y);
    bool rewritten = false;
    // A waypoint with no floor at the bot's height is no rewrite: the walk keeps its own end. The way out of the disk
    // (the bot may stand in the well's pit, a floor below the rim) takes the ground the bot's own z finds there,
    // unless that lies far off its floor.
    float const inX = x;
    float const inY = y;
    float const inZ = z;
    auto settle = [&](bool leaving)
    {
        if (WaypointFloor(bot, x, y, z))
            return true;
        if (leaving)
        {
            constexpr float LeaveFloorYd = 8.0f;
            float const botZ = bot->GetPositionZ();
            z = botZ;
            bot->UpdateAllowedPositionZ(x, y, z);
            if (std::fabs(z - botZ) <= LeaveFloorYd)
                return true;
        }
        x = inX;
        y = inY;
        z = inZ;
        return false;
    };
    if (botYd < rim)
    {
        // A walk that starts inside the grown disk leaves it by the nearest rim point unless it heads straight out
        // (its line never comes nearer the centre than the bot stands).
        float const dx = x - bot->GetPositionX();
        float const dy = y - bot->GetPositionY();
        float const lengthSq = dx * dx + dy * dy;
        float t = lengthSq > 0.0f ? ((noGo.X - bot->GetPositionX()) * dx + (noGo.Y - bot->GetPositionY()) * dy) / lengthSq : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        float const nearYd = std::hypot(bot->GetPositionX() + t * dx - noGo.X, bot->GetPositionY() + t * dy - noGo.Y);
        if (std::hypot(x - noGo.X, y - noGo.Y) < rim || nearYd < botYd - 0.25f)
        {
            float const angle = botYd > 0.5f ? std::atan2(bot->GetPositionY() - noGo.Y, bot->GetPositionX() - noGo.X)
                : noGo.Rule->Stand.Bearing;
            float const leaveX = noGo.X + std::cos(angle) * (rim + 0.5f);
            float const leaveY = noGo.Y + std::sin(angle) * (rim + 0.5f);
            // A bot at the rim (its way out under a yard, which `StandWalkDest` takes as no walk) whose walk crosses the
            // disk to a point beyond it goes round from the rim: the straight walk runs into the hazard, whose avoidance
            // steps the bot back out to the rim, and the next walk starts there again.
            float wx = 0.0f;
            float wy = 0.0f;
            if (std::hypot(x - noGo.X, y - noGo.Y) >= rim && bot->GetExactDist2d(leaveX, leaveY) < 1.0f
                && NoGoDetour(noGo, clearance, leaveX, leaveY, x, y, wx, wy))
            {
                x = wx;
                y = wy;
                return settle(false);
            }
            x = leaveX;
            y = leaveY;
            return settle(true);
        }
        return false;
    }
    // A walk from outside the disk to a point inside it (a chase after a unit in the well) stops at the rim on that
    // point's bearing.
    if (InsideNoGo(noGo, x, y, clearance))
    {
        float const dx = x - noGo.X;
        float const dy = y - noGo.Y;
        float const angle = std::hypot(dx, dy) > 0.5f ? std::atan2(dy, dx)
            : std::atan2(bot->GetPositionY() - noGo.Y, bot->GetPositionX() - noGo.X);
        x = noGo.X + std::cos(angle) * (rim + 0.5f);
        y = noGo.Y + std::sin(angle) * (rim + 0.5f);
        rewritten = true;
    }
    float wx = 0.0f;
    float wy = 0.0f;
    if (NoGoDetour(noGo, clearance, bot->GetPositionX(), bot->GetPositionY(), x, y, wx, wy))
    {
        x = wx;
        y = wy;
        rewritten = true;
    }
    else if (hazards && HazardDetour(bot, noGo.Rule, x, y, false))
        rewritten = true;
    return rewritten && settle(false);
}
}

bool MeleeUnreachableInNoGo(Player const* bot, Unit const* target)
{
    if (!bot || !target)
        return false;
    NoGo noGo;
    if (!ActiveNoGo(bot, noGo))
        return false;
    if (Creature const* const creature = target->ToCreature();
        creature && std::find(noGo.Rule->BossEntries.begin(), noGo.Rule->BossEntries.end(), creature->GetEntry()) != noGo.Rule->BossEntries.end())
        return false;
    float const clearance = bot->GetCombatReach() + 1.0f;
    float const targetYd = std::hypot(target->GetPositionX() - noGo.X, target->GetPositionY() - noGo.Y);
    float const rim = noGo.Radius + clearance;
    if (targetYd >= rim)
        return false;
    // From the rim the bot reaches a unit on its own floor within its melee range of the rim.
    float const reach = bot->GetMeleeRange(target) - 0.5f;
    float const floorDz = std::fabs(target->GetPositionZ() - bot->GetPositionZ());
    return rim - targetYd > reach || floorDz > 4.0f;
}

bool IsCarriedAura(uint32 auraId)
{
    for (Policy const& policy : Policies())
        if (policy.Carried.Aura == auraId && policy.Carried.BurstSpell)
            return true;
    return false;
}

bool IsRaidCooldownCast(uint32 spellId)
{
    for (Policy const& policy : Policies())
        for (RaidCooldownRule const& rule : policy.RaidCooldowns)
            if (rule.CastSpell == spellId)
                return true;
    return false;
}

void NoteCarriedEnd(Player* bearer, uint32 auraId)
{
    if (!bearer || !bearer->IsAlive() || !bearer->IsInWorld() || !auraId)
        return;
    Creature* boss = nullptr;
    Policy const* const policy = ActivePolicy(bearer, &boss);
    if (!policy || !boss || policy->Carried.Aura != auraId || !policy->Carried.BurstSpell)
        return;
    float const radius = BotHazard::GetAreaSpellRadius(policy->Carried.BurstSpell, boss);
    BotHazard::NotePendingImpact(boss, bearer->GetPositionX(), bearer->GetPositionY(), radius, policy->Carried.BurstSpell,
        policy->Carried.BurstDelayMs + 300);
}

Unit* WalkingAddGripTarget(Player* bot)
{
    constexpr float GripRangeYd = 30.0f;
    constexpr float GripGainYd = 5.0f;
    constexpr float GripSeconds = 8.0f;
    constexpr float GripClearYd = 10.0f;
    Creature* boss = nullptr;
    Policy const* const policy = ActivePolicy(bot, &boss);
    if (!policy || policy->SpreadAdds.empty() || !bot->IsInCombat())
        return nullptr;
    Position const home = boss->GetHomePosition();
    float const botYd = bot->GetExactDist2d(home);
    if (Group* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member != bot && member->IsAlive()
                && member->GetMap() == bot->GetMap() && !sBotLfgMgr->IsPartyTank(member)
                && BotAI::ResolveCombatPosture(member) != BotAI::CombatPosture::Melee && member->GetExactDist2d(bot) <= GripClearYd)
                return nullptr;
    Creature* best = nullptr;
    float bestYd = 0.0f;
    for (uint32 entry : policy->SpreadAdds)
    {
        std::list<Creature*> found;
        bot->GetCreatureListWithEntryInGrid(found, entry, GripRangeYd);
        for (Creature* add : found)
        {
            if (!IsWalkingSpreadAdd(add) || add->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB).empty()
                || !bot->IsValidAttackTarget(add) || !bot->IsWithinLOSInMap(add))
                continue;
            float const addYd = add->GetExactDist2d(home);
            float const speed = add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN);
            if (botYd - addYd < GripGainYd || speed <= 0.0f || addYd / speed > GripSeconds)
                continue;
            if (!best || addYd < bestYd)
            {
                best = add;
                bestYd = addYd;
            }
        }
    }
    return best;
}

namespace
{
    /// One ability a class answers a tactic verb with. The lists are the class's own control spells; which verb a spell
    /// does is read from its spell data at load (`SpellDoesTactic`), so a listed spell the data does not back is dropped
    /// with an error line.
    struct TacticAbility
    {
        Tactic Verb;
        uint8 Class;
        uint32 SpellId;
        // The specializations that use it (empty: every specialization of the class that knows it).
        std::vector<uint32> Specs;
        // The verb is done by the spell's script, not its data (Death Grip's dummy, Storm Bolt's stun, Intimidation's pet command).
        bool Scripted = false;
    };

    /// Whether the spell (or a spell it triggers) slows, roots, stuns, knocks back or pulls its target, by its mechanics,
    /// its aura types and its effects.
    bool SpellDoesTactic(SpellInfo const* info, Tactic verb, uint8 depth = 0)
    {
        if (!info)
            return false;
        uint64 const mechanics = info->GetAllEffectsMechanicMask();
        switch (verb)
        {
            case Tactic::Slow: if (mechanics & (UI64LIT(1) << MECHANIC_SNARE)) return true; break;
            case Tactic::Root: if (mechanics & (UI64LIT(1) << MECHANIC_ROOT)) return true; break;
            case Tactic::Stun: if (mechanics & (UI64LIT(1) << MECHANIC_STUN)) return true; break;
            case Tactic::Grip: if (mechanics & (UI64LIT(1) << MECHANIC_GRIP)) return true; break;
            default: break;
        }
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura())
            {
                AuraType const aura = effect.ApplyAuraName;
                if ((verb == Tactic::Slow && aura == SPELL_AURA_MOD_DECREASE_SPEED)
                    || (verb == Tactic::Root && (aura == SPELL_AURA_MOD_ROOT || aura == SPELL_AURA_MOD_ROOT_2))
                    || (verb == Tactic::Stun && (aura == SPELL_AURA_MOD_STUN || aura == SPELL_AURA_MOD_STUN_DISABLE_GRAVITY)))
                    return true;
            }
            if (verb == Tactic::Knockback && (effect.IsEffect(SPELL_EFFECT_KNOCK_BACK) || effect.IsEffect(SPELL_EFFECT_KNOCK_BACK_DEST)))
                return true;
            if (verb == Tactic::Grip && (effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS) || effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS_DEST)))
                return true;
            if (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != info->Id
                && SpellDoesTactic(sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE), verb, depth + 1))
                return true;
        }
        return false;
    }

    std::vector<TacticAbility> const& TacticTable()
    {
        static std::vector<TacticAbility> const table = []
        {
            std::vector<TacticAbility> const listed =
            {
                // Grip
                { Tactic::Grip, CLASS_DEATH_KNIGHT, 49576, { }, true },          // Death Grip
                // Stun
                { Tactic::Stun, CLASS_PALADIN, 853, { } },                       // Hammer of Justice
                { Tactic::Stun, CLASS_WARRIOR, 107570, { }, true },              // Storm Bolt (its stun is the script's 132169)
                { Tactic::Stun, CLASS_MONK, 119381, { } },                       // Leg Sweep
                { Tactic::Stun, CLASS_DRUID, 5211, { } },                        // Mighty Bash
                { Tactic::Stun, CLASS_DEATH_KNIGHT, 221562, { } },               // Asphyxiate
                { Tactic::Stun, CLASS_DEMON_HUNTER, 179057, { } },               // Chaos Nova
                { Tactic::Stun, CLASS_HUNTER, 19577, { 253 }, true },            // Intimidation (Beast Mastery)
                // Root
                { Tactic::Root, CLASS_DRUID, 102359, { } },                      // Mass Entanglement
                { Tactic::Root, CLASS_DRUID, 339, { } },                         // Entangling Roots
                { Tactic::Root, CLASS_MAGE, 122, { } },                          // Frost Nova
                // Slow
                { Tactic::Slow, CLASS_WARRIOR, 1715, { } },                      // Hamstring
                { Tactic::Slow, CLASS_WARRIOR, 12323, { } },                     // Piercing Howl
                { Tactic::Slow, CLASS_HUNTER, 5116, { } },                       // Concussive Shot
                { Tactic::Slow, CLASS_HUNTER, 195645, { 255 } },                 // Wing Clip (Survival)
                { Tactic::Slow, CLASS_MAGE, 31589, { } },                        // Slow
                { Tactic::Slow, CLASS_SHAMAN, 196840, { } },                     // Frost Shock
                { Tactic::Slow, CLASS_DEATH_KNIGHT, 45524, { } },                // Chains of Ice
                { Tactic::Slow, CLASS_MONK, 116095, { } },                       // Disable
                { Tactic::Slow, CLASS_WARLOCK, 334275, { } },                    // Curse of Exhaustion
                { Tactic::Slow, CLASS_PALADIN, 183218, { } },                    // Hand of Hindrance
                // Knockback
                { Tactic::Knockback, CLASS_DRUID, 132469, { } },                 // Typhoon
                { Tactic::Knockback, CLASS_SHAMAN, 51490, { } },                 // Thunderstorm
                { Tactic::Knockback, CLASS_EVOKER, 357214, { } },                // Wing Buffet
            };
            std::vector<TacticAbility> kept;
            for (TacticAbility const& ability : listed)
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(ability.SpellId, DIFFICULTY_NONE);
                if (!info)
                {
                    TC_LOG_ERROR("misc", "BotEncounter: tactic {} spell {} is not in the spell data; dropped", TacticName(ability.Verb), ability.SpellId);
                    continue;
                }
                if (!ability.Scripted && !SpellDoesTactic(info, ability.Verb))
                {
                    TC_LOG_ERROR("misc", "BotEncounter: tactic {} spell {} does not do it by its spell data; dropped", TacticName(ability.Verb),
                        ability.SpellId);
                    continue;
                }
                kept.push_back(ability);
            }
            TC_LOG_INFO("server.loading", ">> Loaded {} of {} bot tactic abilities", kept.size(), listed.size());
            return kept;
        }();
        return table;
    }

    std::mutex& TacticMutex()
    {
        static std::mutex mutex;
        return mutex;
    }

    /// The tactic part of the board the map of `unit` uses, locked.
    BotBoardRef<BotEncounterBoard> TacticBoardOf(WorldObject const* unit)
    {
        return BotBoardRef<BotEncounterBoard>(BotControllerRef::OfObject(unit), &BotInstanceController::EncounterBoard, TacticMutex(),
            GlobalBoard());
    }

    // How long a cast verb holds its target from the other members: the slow, root and knockback until their aura or
    // move shows, the stun over its own length (the diminishing then holds it), the grip until the pull has landed.
    uint32 TacticClaimMs(Tactic verb)
    {
        switch (verb)
        {
            case Tactic::Stun: return 6000;
            case Tactic::Grip: return 5000;
            default:           return 3000;
        }
    }

    bool TacticClaimed(Unit const* target, Tactic verb)
    {
        BotBoardRef<BotEncounterBoard> const board = TacticBoardOf(target);
        auto const it = board->TacticClaims.find({ target->GetGUID(), uint8(verb) });
        return it != board->TacticClaims.end() && int32(it->second.ExpireMs - GameTime::GetGameTimeMS()) > 0;
    }

    /// Whether `target` still needs the verb: a stopped unit needs no slow or root, a stun waits out its diminishing.
    bool TacticNeeded(Unit* target, Tactic verb)
    {
        bool const stunned = target->HasAuraType(SPELL_AURA_MOD_STUN) || target->HasAuraType(SPELL_AURA_MOD_STUN_DISABLE_GRAVITY);
        bool const rooted = target->HasAuraType(SPELL_AURA_MOD_ROOT) || target->HasAuraType(SPELL_AURA_MOD_ROOT_2);
        switch (verb)
        {
            case Tactic::Slow: return !stunned && !rooted && !target->HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED);
            case Tactic::Stun: return !stunned && target->GetDiminishing(DIMINISHING_STUN) == DIMINISHING_LEVEL_1;
            default:           return !stunned && !rooted;
        }
    }
}

char const* TacticName(Tactic verb)
{
    switch (verb)
    {
        case Tactic::Slow:      return "slow";
        case Tactic::Root:      return "root";
        case Tactic::Stun:      return "stun";
        case Tactic::Knockback: return "knockback";
        case Tactic::Grip:      return "grip";
        default:                return "unknown";
    }
}

char const* TacticTargetName(TacticTarget target)
{
    switch (target)
    {
        case TacticTarget::WalkingAdd:     return "walking_add";
        case TacticTarget::WalkingAddGrip: return "walking_add_grip";
        default:                           return "unknown";
    }
}

uint8 TacticRoleOf(Player* bot)
{
    if (sBotLfgMgr->IsPartyTank(bot))
        return TACTIC_ROLE_TANK;
    if (sBotRotationMgr->IsPartyHealer(bot))
        return TACTIC_ROLE_HEALER;
    return BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee ? TACTIC_ROLE_MELEE : TACTIC_ROLE_RANGED;
}

std::vector<uint32> TacticAbilities(Player const* bot, Tactic verb)
{
    std::vector<uint32> spells;
    uint32 const spec = uint32(bot->GetPrimarySpecialization());
    for (TacticAbility const& ability : TacticTable())
        if (ability.Verb == verb && ability.Class == bot->GetClass()
            && (ability.Specs.empty() || std::find(ability.Specs.begin(), ability.Specs.end(), spec) != ability.Specs.end()))
            spells.push_back(ability.SpellId);
    return spells;
}

bool KnockbackPushesOut(Player const* bot, Unit const* unit, Creature const* boss)
{
    // A knockback pushes the unit straight away from the bot: only a bot nearer the boss's home than the unit, on its
    // way in, pushes it back out.
    Position const home = boss->GetHomePosition();
    float const pushX = unit->GetPositionX() - bot->GetPositionX();
    float const pushY = unit->GetPositionY() - bot->GetPositionY();
    float const outX = unit->GetPositionX() - home.GetPositionX();
    float const outY = unit->GetPositionY() - home.GetPositionY();
    float const pushLen = std::hypot(pushX, pushY);
    float const outLen = std::hypot(outX, outY);
    return pushLen > 0.1f && outLen > 0.1f && (pushX * outX + pushY * outY) / (pushLen * outLen) >= 0.5f;
}

Unit* TacticTargetFor(Player* bot, Policy const& policy, Creature* boss, TacticRule const& rule, float reachYd)
{
    auto const pushesOut = [&](Unit* unit)
    {
        return rule.Verb != Tactic::Knockback || !boss || KnockbackPushesOut(bot, unit, boss);
    };
    auto const usable = [&](Unit* unit)
    {
        return unit && unit->IsAlive() && TacticNeeded(unit, rule.Verb) && !TacticClaimed(unit, rule.Verb)
            && (!(rule.Conditions & TACTIC_IF_NOT_SLOWED) || !unit->HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED))
            && bot->GetDistance(unit) <= reachYd && bot->IsValidAttackTarget(unit) && bot->IsWithinLOSInMap(unit) && pushesOut(unit);
    };
    switch (rule.Target)
    {
        case TacticTarget::WalkingAddGrip:
        {
            Unit* const add = WalkingAddGripTarget(bot);
            return usable(add) ? add : nullptr;
        }
        case TacticTarget::WalkingAdd:
        {
            Unit* const victim = bot->GetVictim();
            if (IsWalkingSpreadAdd(victim) && usable(victim))
                return victim;
            if (!boss)
                return nullptr;
            Position const home = boss->GetHomePosition();
            Creature* best = nullptr;
            float bestYd = 0.0f;
            for (uint32 entry : policy.SpreadAdds)
            {
                std::list<Creature*> found;
                bot->GetCreatureListWithEntryInGrid(found, entry, reachYd + 10.0f);
                for (Creature* add : found)
                {
                    if (!IsWalkingSpreadAdd(add) || !usable(add))
                        continue;
                    float const addYd = add->GetExactDist2d(home);
                    if (!best || addYd < bestYd)
                    {
                        best = add;
                        bestYd = addYd;
                    }
                }
            }
            return best;
        }
    }
    return nullptr;
}

void ClaimTactic(Player const* bot, Unit const* target, Tactic verb)
{
    BotBoardRef<BotEncounterBoard> const board = TacticBoardOf(bot);
    uint32 const now = GameTime::GetGameTimeMS();
    auto& claims = board->TacticClaims;
    for (auto it = claims.begin(); it != claims.end();)
        it = int32(it->second.ExpireMs - now) <= 0 ? claims.erase(it) : std::next(it);
    claims[{ target->GetGUID(), uint8(verb) }] = { bot->GetGUID(), now + TacticClaimMs(verb) };
    board->TacticLastCast[{ bot->GetGUID(), uint8(verb) }] = now;
}

bool TacticGapHeld(Player const* bot, Tactic verb, uint32 gapMs)
{
    if (!gapMs)
        return false;
    BotBoardRef<BotEncounterBoard> const board = TacticBoardOf(bot);
    auto const it = board->TacticLastCast.find({ bot->GetGUID(), uint8(verb) });
    return it != board->TacticLastCast.end() && GameTime::GetGameTimeMS() - it->second < gapMs;
}

bool TacticKitDue(Player const* bot, Creature const* boss)
{
    BotBoardRef<BotEncounterBoard> const board = TacticBoardOf(bot);
    ObjectGuid& logged = board->TacticKitLogged[bot->GetGUID()];
    if (logged == boss->GetGUID())
        return false;
    logged = boss->GetGUID();
    return true;
}

Unit* TacticTargetOf(Player const* bot)
{
    ObjectGuid guid;
    {
        BotBoardRef<BotEncounterBoard> const board = TacticBoardOf(bot);
        auto const it = board->TacticTargets.find(bot->GetGUID());
        if (it == board->TacticTargets.end())
            return nullptr;
        guid = it->second;
    }
    return ObjectAccessor::GetUnit(*bot, guid);
}

void SetTacticTarget(Player const* bot, Unit const* target)
{
    BotBoardRef<BotEncounterBoard> const board = TacticBoardOf(bot);
    if (target)
        board->TacticTargets[bot->GetGUID()] = target->GetGUID();
    else
        board->TacticTargets.erase(bot->GetGUID());
}

bool IsSpreadAddEntry(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    if (!creature)
        return false;
    for (Policy const& policy : Policies())
        if (policy.MapId == creature->GetMapId()
            && std::find(policy.SpreadAdds.begin(), policy.SpreadAdds.end(), creature->GetEntry()) != policy.SpreadAdds.end())
            return true;
    return false;
}

namespace
{
    /// Spells whose stun or root is an aura their script casts, not their own data: the cast spell and the aura.
    struct ScriptedHold { uint32 Spell; uint32 Aura; };
    constexpr ScriptedHold ScriptedHolds[] =
    {
        { 100, 105771 },        // Charge (its effect 198337 roots with 105771)
        { 107570, 132169 },     // Storm Bolt
        { 19577, 24394 },       // Intimidation (the pet's stun)
        { 255937, 255941 },     // Wake of Ashes
        { 385952, 385954 },     // Shield Charge
    };

    /// Whether `info` (or the aura its script applies) stuns or roots its target. Read once per spell.
    bool SpellHolds(SpellInfo const* info)
    {
        static std::mutex lock;
        static std::unordered_map<uint32, bool> known;
        std::lock_guard<std::mutex> guard(lock);
        auto const it = known.find(info->Id);
        if (it != known.end())
            return it->second;
        bool holds = SpellDoesTactic(info, Tactic::Stun) || SpellDoesTactic(info, Tactic::Root);
        for (ScriptedHold const& scripted : ScriptedHolds)
            if (!holds && scripted.Spell == info->Id)
            {
                SpellInfo const* const aura = sSpellMgr->GetSpellInfo(scripted.Aura, DIFFICULTY_NONE);
                holds = SpellDoesTactic(aura, Tactic::Stun) || SpellDoesTactic(aura, Tactic::Root);
            }
        known.emplace(info->Id, holds);
        return holds;
    }
}

uint32 ScriptedHoldAura(uint32 spell)
{
    for (ScriptedHold const& scripted : ScriptedHolds)
        if (scripted.Spell == spell)
            return scripted.Aura;
    return 0;
}

char const* RotationHoldRefusal(Player const* bot, Unit const* target, SpellInfo const* info, uint32& leftMs)
{
    leftMs = 0;
    if (!bot || !target || !info || target == bot || !IsSpreadAddEntry(target))
        return nullptr;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller || !SpellHolds(info) || TacticTargetOf(bot))
        return nullptr;
    // A hold that outlasts the cast and a quarter second more: this one would land on it.
    int32 left = 0;
    for (AuraType type : { SPELL_AURA_MOD_STUN, SPELL_AURA_MOD_STUN_DISABLE_GRAVITY, SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 })
        for (AuraEffect const* effect : target->GetAuraEffectsByType(type))
            left = std::max(left, effect->GetBase()->GetDuration() < 0 ? 60000 : effect->GetBase()->GetDuration());
    if (left > int32(info->CalcCastTime()) + 250)
    {
        leftMs = uint32(left);
        return "held";
    }
    for (BotTacticPlan::Order const& order : controller->TacticLane().Orders())
        if (order.Target == target->GetGUID() && order.Bot != bot->GetGUID() && BotTacticPlan::IsHold(order.Tactic.Verb)
            && BotTacticPlan::IsOpen(order.State))
            return "ordered";
    return nullptr;
}

namespace
{
    /// The verb a control aura does on its target by its aura types (stun first), or Tactic::Max.
    Tactic ControlAuraVerb(SpellInfo const* info)
    {
        if (info->HasAura(SPELL_AURA_MOD_STUN) || info->HasAura(SPELL_AURA_MOD_STUN_DISABLE_GRAVITY))
            return Tactic::Stun;
        if (info->HasAura(SPELL_AURA_MOD_ROOT) || info->HasAura(SPELL_AURA_MOD_ROOT_2))
            return Tactic::Root;
        if (info->HasAura(SPELL_AURA_MOD_DECREASE_SPEED))
            return Tactic::Slow;
        return Tactic::Max;
    }

    void ControlRow(BotEvent& event, Player const* player, Unit const* target, uint32 spellId, Tactic verb, char const* what)
    {
        if (player)
            event.Bot(player);
        event.Str("what", what).Str("verb", TacticName(verb)).UInt("spell", spellId)
            .UInt("target_guid", target->GetGUID().GetCounter()).UInt("target_entry", target->GetEntry())
            .UInt("dr_stun", uint32(target->GetDiminishing(DIMINISHING_STUN))).UInt("dr_root", uint32(target->GetDiminishing(DIMINISHING_ROOT)))
            .Bool("on_floor", OnArenaFloor(target)).Bool("moving", !target->movespline->Finalized())
            .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY());
    }
}

namespace
{
    /// The tactic order of `player` on `target` for `verb` takes the outcome (`missReason` 1 immune, 2 diminishing
    /// immune, 3 another miss).
    void TacticOutcome(Player const* player, Unit* target, Tactic verb, bool landed, uint8 missReason)
    {
        BotControllerRef const controller = BotControllerRef::OfObject(target);
        if (!controller)
            return;
        BotTacticPlan::Reason const reason = landed ? BotTacticPlan::Reason::None
            : missReason == 1 ? BotTacticPlan::Reason::Immune
            : missReason == 2 ? BotTacticPlan::Reason::DiminishImmune : BotTacticPlan::Reason::Miss;
        BotTacticPlan::Lane lane = controller->TacticLane();
        lane.Outcome(player->GetGUID(), target->GetGUID(), BotTacticPlan::Verb(verb), landed, reason, getMSTime());
        BotOrder::EmitChanges(controller->OrderBoard(), target->GetMap());
    }
}

void NoteControlAura(Unit* target, Aura const* aura, bool applied, uint8 removeMode)
{
    if (!target || !aura || !IsSpreadAddEntry(target))
        return;
    Tactic const verb = ControlAuraVerb(aura->GetSpellInfo());
    if (verb == Tactic::Max)
        return;
    Unit* const caster = aura->GetCaster();
    Player const* const player = caster ? caster->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!player)
        return;
    BotEvent event("Combat", "encounter", "control");
    ControlRow(event, player, target, aura->GetId(), verb, applied ? "apply" : "remove");
    event.Int("duration_ms", aura->GetDuration()).Int("max_duration_ms", aura->GetMaxDuration()).UInt("remove_mode", removeMode)
        .Bool("pet", caster != player).Emit();    if (applied)
        TacticOutcome(player, target, verb, true, 0);
}

void NoteControlHit(WorldObject const* caster, Unit* target, SpellInfo const* info, uint8 miss)
{
    if (!caster || !target || !info || !IsSpreadAddEntry(target))
        return;
    Unit const* const unit = caster->ToUnit();
    Player const* const player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!player)
        return;
    Tactic verb = Tactic::Max;
    for (Tactic candidate : { Tactic::Stun, Tactic::Root, Tactic::Knockback, Tactic::Grip, Tactic::Slow })
        if (SpellDoesTactic(info, candidate))
        {
            verb = candidate;
            break;
        }
    if (verb == Tactic::Max)
        return;
    // An immune result on a unit whose diminishing for the spell's group is spent is the diminishing's immunity.
    bool drImmune = false;
    if (miss == SPELL_MISS_IMMUNE || miss == SPELL_MISS_IMMUNE2)
        if (DiminishingGroup const group = info->GetDiminishingReturnsGroupForSpell())
            drImmune = target->GetDiminishing(group) >= DIMINISHING_LEVEL_IMMUNE;
    BotEvent event("Combat", "encounter", "control");
    ControlRow(event, player, target, info->Id, verb, miss ? "miss" : "hit");
    event.UInt("miss", miss).Bool("dr_immune", drImmune).Bool("pet", unit != player).Emit();
    // A hold or slow lands with its aura (`NoteControlAura`); a knockback or grip with its hit.
    if (miss)
        TacticOutcome(player, target, verb, false, drImmune ? 2 : (miss == SPELL_MISS_IMMUNE || miss == SPELL_MISS_IMMUNE2) ? 1 : 3);
    else if (verb == Tactic::Knockback || verb == Tactic::Grip)
        TacticOutcome(player, target, verb, true, 0);
}
}
