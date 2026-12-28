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

#include "BotEncounterReport.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotLfgMgr.h"
#include "BotRotationMgr.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "Group.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
    bool g_enabled = true;

    enum class Kind : uint8 { Damage, Heal, Absorb, Taken, Cast };

    char const* KindName(Kind k)
    {
        switch (k)
        {
            case Kind::Damage: return "damage";
            case Kind::Heal:   return "heal";
            case Kind::Absorb: return "absorb";
            case Kind::Taken:  return "taken";
            case Kind::Cast:   return "cast";
        }
        return "?";
    }

    struct SpellKey
    {
        uint64 Guid;
        uint32 SourceEntry;
        uint32 Spell;
        Kind K;
        bool operator==(SpellKey const& o) const
        {
            return Guid == o.Guid && SourceEntry == o.SourceEntry && Spell == o.Spell && K == o.K;
        }
    };

    struct SpellKeyHash
    {
        std::size_t operator()(SpellKey const& k) const
        {
            uint64 h = k.Guid * 0x9E3779B97F4A7C15ull;
            h ^= (uint64(k.SourceEntry) << 32 | k.Spell) + 0x7F4A7C159E3779B9ull + (h << 6) + (h >> 2);
            h ^= uint64(k.K) + (h << 6) + (h >> 2);
            return std::size_t(h);
        }
    };

    struct SpellRow
    {
        int64 Amount = 0, Overkill = 0, Absorbed = 0, Overheal = 0, Hits = 0, Crits = 0, MaxHit = 0;
    };

    struct PlayerRow
    {
        std::string Name;
        uint32 Class = 0;
        uint32 Spec = 0;
        char const* Role = "dps";
        char const* QueuedRole = "";    // the role the LFG group seated the player in; empty outside one
        bool IsBot = false;
        std::string Strategy;
        double ItemLevel = 0.0;
        int64 PresentSince = 0;         // 0 = not in the map now
        int64 PresentMs = 0;
        int64 ActiveMs = 0;
        int64 ActiveUntil = 0;          // end of the union of active intervals so far
        uint32 Deaths = 0;
        // the last hit taken, for the death row
        uint32 LastSpell = 0;
        uint32 LastEntry = 0;
        std::string LastName;
        // the lowest health percent a hit left (Combat.heal.tank_low / raid_low), when, and who was hitting
        double LowPct = 101.0;
        int64 LowMs = 0;
        std::string LowBy;
        std::string LowBoss;
        bool IsTank() const { return QueuedRole[0] ? std::string_view(QueuedRole) == "tank" : std::string_view(Role) == "tank"; }
    };

    /// One healer's healing of one tank in one pull.
    struct TankHealRow
    {
        int64 Amount = 0, Overheal = 0, Heals = 0;
    };

    /// One second of the pull: the damage enemies dealt to the players (health removed plus absorbed), by spell, the
    /// players hit and the lowest health percent a hit left.
    struct RaidDamageSecond
    {
        int64 Amount = 0;
        double LowPct = 101.0;
        std::unordered_map<uint32, int64> BySpell;
        std::set<uint64> Hit;
    };

    /// A raid healing cooldown or external a player cast in the pull (Combat.heal.cooldown_used).
    struct HealCooldownRow
    {
        int64 T = 0;                // from the pull
        uint64 Caster = 0;
        uint32 Spell = 0;
        int64 EffectMs = 0;
        char const* Lane = "group";  // group: a raid cooldown of the group cooldown rows; other: another raid cooldown; external
        bool Ordered = false;
        uint64 OrderId = 0;
        std::string Target;
    };

    /// The raid healing cooldowns of the healers' group cooldown rows (lane `group`), the other raid healing cooldowns
    /// (lane `other`) and the externals.
    char const* HealCooldownLane(uint32 spell)
    {
        switch (spell)
        {
            case 740: case 108280: case 98008: case 64843: case 62618: case 31821: case 115310: case 388615: case 359816: case 363534:
                return "group";
            case 33891: case 391528: case 200183: case 197721: case 114052: case 47536: case 246287: case 370960: case 325197:
                return "other";
            case 102342: case 6940: case 33206: case 47788: case 116849: case 357170:
                return "external";
            default:
                return nullptr;
        }
    }

    /// A raid damage window: the 3 s rolling damage enemies dealt to the players reaches this share of the players'
    /// summed maximum health, and it lasts until the rolling damage falls below the closing share.
    constexpr double RaidWindowOpenPct = 12.0;
    constexpr double RaidWindowClosePct = 6.0;

    struct TargetRow
    {
        uint32 Entry = 0;
        std::string Name;
        int64 MaxHealth = 0, HealthStart = 0, HealthEnd = 0, DamageAll = 0, DamagePlayers = 0, Healed = 0;
        bool Killed = false;
    };

    struct NoteRow
    {
        int64 T;
        std::string Key;
        double Value;
        std::string Text;
    };

    /// A player's cast that the encounter's `cooldown` notes carry: a spell whose own or category cooldown is this long
    /// or longer (Bloodlust and its kind, the healers' raid cooldowns, the defensives and the damage cooldowns).
    constexpr uint32 NoteCooldownMinMs = 90000;

    /// One aura received: the receiving player, the spell, the source player and the entry of the source's pet, guardian
    /// or totem that cast it (0: the player itself).
    struct ReceivedAuraKey
    {
        uint64 Guid;
        uint32 Spell;
        uint64 Source;
        uint32 SourceEntry;
        bool operator==(ReceivedAuraKey const& o) const
        {
            return Guid == o.Guid && Spell == o.Spell && Source == o.Source && SourceEntry == o.SourceEntry;
        }
    };

    struct ReceivedAuraKeyHash
    {
        std::size_t operator()(ReceivedAuraKey const& k) const
        {
            uint64 h = k.Guid * 0x9E3779B97F4A7C15ull;
            h ^= k.Source + 0x7F4A7C159E3779B9ull + (h << 6) + (h >> 2);
            h ^= (uint64(k.SourceEntry) << 32 | k.Spell) + (h << 6) + (h >> 2);
            return std::size_t(h);
        }
    };

    struct ReceivedAuraRow
    {
        std::string SourceName;
        bool Self = false;
        int64 Applications = 0;
        int64 Refreshes = 0;
        int64 UptimeMs = 0;
        int64 Since = 0;
        uint32 Open = 0;    // applications on now; the uptime runs while it is above 0
        std::unordered_map<std::string, int64> Sources;    // self auras: what applied or refreshed it, per label
    };

    /// One SourceScope: a proc (ProcAura != 0) of an event of Spell with TypeMask, or a spell being cast or hitting.
    struct SourceFrame
    {
        uint32 Spell;
        uint32 ProcAura;
        uint32 TypeMask;
    };

    thread_local std::vector<SourceFrame> t_sourceFrames;

    /// The source label of a self aura of spell \a auraSpell applied or refreshed now (see the header's class comment).
    std::string SourceLabel(uint32 auraSpell)
    {
        for (auto itr = t_sourceFrames.rbegin(); itr != t_sourceFrames.rend(); ++itr)
        {
            if (itr->ProcAura)
            {
                if (itr->Spell)
                    return Trinity::StringFormat("proc:{}/{}", itr->ProcAura, itr->Spell);
                if (itr->TypeMask & PROC_FLAG_DEAL_MELEE_SWING)
                    return Trinity::StringFormat("proc:{}/swing", itr->ProcAura);
                return Trinity::StringFormat("proc:{}/t{:x}", itr->ProcAura, itr->TypeMask);
            }
            if (itr->Spell != auraSpell)
                return Trinity::StringFormat("spell:{}", itr->Spell);
        }
        return "none";
    }

    std::string JoinSources(std::unordered_map<std::string, int64> const& sources)
    {
        std::vector<std::pair<std::string, int64>> sorted(sources.begin(), sources.end());
        std::sort(sorted.begin(), sorted.end(), [](auto const& a, auto const& b) { return a.second != b.second ? a.second > b.second : a.first < b.first; });
        std::string out;
        for (auto const& [label, n] : sorted)
        {
            if (!out.empty())
                out += ';';
            out += Trinity::StringFormat("{}={}", label, n);
        }
        return out;
    }

    /// The raid-wide haste buffs, recorded on every player the caster included.
    bool IsRaidHasteBuff(uint32 spellId)
    {
        switch (spellId)
        {
            case 2825:      // Bloodlust
            case 32182:     // Heroism
            case 80353:     // Time Warp
            case 264667:    // Primal Rage
            case 390386:    // Fury of the Aspects
                return true;
            default:
                return false;
        }
    }

    struct DeathRow
    {
        uint64 Guid;
        int64 T;
        uint32 Spell;
        uint32 KillerEntry;
        std::string KillerName;
    };

    std::mutex g_openMutex;
    std::set<BotEncounterBook*> g_open;    // guarded by g_openMutex

    int64 NowMs() { return BotEventLog::NowMs(); }

    char const* RoleOf(Player const* player)
    {
        if (ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry())
        {
            switch (spec->Role)
            {
                case 0: return "tank";
                case 1: return "healer";
                default: return "dps";
            }
        }
        return "dps";
    }

    /// The role \a player's LFG group seated it in (`BotLfgMgr::GetRole`), spelled like `RoleOf`; empty when the
    /// player is in no LFG group.
    char const* QueuedRoleOf(Player const* player)
    {
        Group const* group = player->GetGroup();
        if (!group || !group->isLFGGroup())
            return "";
        uint8 const role = sBotLfgMgr->GetRole(player);
        if (role & lfg::PLAYER_ROLE_TANK)
            return "tank";
        if (role & lfg::PLAYER_ROLE_HEALER)
            return "healer";
        if (role & lfg::PLAYER_ROLE_DAMAGE)
            return "dps";
        return "";
    }

    /// The entry a row's source_entry carries: 0 for the player itself, the creature entry of a pet/guardian/totem.
    uint32 SourceEntryOf(Unit const* unit)
    {
        return unit->IsPlayer() ? 0 : unit->GetEntry();
    }

    /// A unit whose damage counts as the encounter's target damage: a creature not controlled by a player.
    bool IsEnemyCreature(Unit const* unit)
    {
        return unit->IsCreature() && !unit->IsControlledByPlayer();
    }
}

struct BotEncounterBook
{
    Map* Owner = nullptr;
    uint32 BossId = 0;
    uint64 Id = 0;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    uint32 Difficulty = 0;
    uint32 EncounterId = 0;
    std::string Name;
    uint32 LfgDungeon = 0;
    uint32 GroupSize = 0;
    int64 OpenedMs = 0;
    std::unordered_map<uint64, PlayerRow> Players;
    std::unordered_map<SpellKey, SpellRow, SpellKeyHash> Spells;
    std::unordered_map<ObjectGuid, TargetRow> Targets;
    std::vector<DeathRow> Deaths;
    std::vector<NoteRow> Notes;
    std::unordered_map<ReceivedAuraKey, ReceivedAuraRow, ReceivedAuraKeyHash> Auras;
    std::map<std::pair<uint64, uint64>, TankHealRow> TankHeals;    // (healer, tank) player counters
    std::map<int64, RaidDamageSecond> RaidDamage;                  // by second from the pull
    std::map<std::pair<uint64, uint32>, int64> DamageByTarget;     // (player counter, enemy entry): the damage it took off
    std::unordered_map<uint64, int64> MaxHealth;                   // each player's maximum health when last hit
    std::unordered_map<uint32, std::string> SpellSource;           // the first enemy seen dealing each spell
    std::vector<HealCooldownRow> HealCooldowns;
    std::vector<HealCooldownRow> HealCooldownNotes;                // an order's fire noted before its cast hook (a channel)
    // the hooks' own cost
    uint64 HookCalls = 0;
    uint64 HookNs = 0;

    PlayerRow& Ensure(Player* player, int64 now)
    {
        auto [itr, added] = Players.try_emplace(player->GetGUID().GetCounter());
        PlayerRow& row = itr->second;
        if (added)
        {
            row.Name = player->GetName();
            row.Class = player->GetClass();
            row.Spec = uint32(player->GetPrimarySpecialization());
            row.Role = RoleOf(player);
            row.QueuedRole = QueuedRoleOf(player);
            row.IsBot = player->GetSession() && player->GetSession()->IsBotSession();
            row.Strategy = row.IsBot ? sBotRotationMgr->GetStrategyName(player) : std::string();
            row.ItemLevel = std::round(double(player->GetAverageItemLevel()) * 10.0) / 10.0;
            if (player->FindMap() == Owner)
                row.PresentSince = now;
        }
        return row;
    }

    SpellRow& Row(uint64 guid, uint32 sourceEntry, uint32 spell, Kind kind)
    {
        return Spells[SpellKey{ guid, sourceEntry, spell, kind }];
    }

    /// The aura row \a aura on \a target counts in, nullptr when the encounter does not record it: a positive, non-passive
    /// aura from a player or its pet, guardian or totem (the target's own: a self row), or a raid-wide haste buff from
    /// anyone (never a self row).
    /// \a create false: an existing row only (a removal).
    ReceivedAuraRow* AuraRowOf(Player* target, Aura const* aura, Unit* caster, bool create = true)
    {
        SpellInfo const* info = aura->GetSpellInfo();
        if (info->IsPassive() || !info->IsPositive())
            return nullptr;
        ObjectGuid const casterGuid = aura->GetCasterGUID();
        uint64 source = 0;
        uint32 sourceEntry = 0;
        std::string sourceName;
        if (caster)
        {
            Player* owner = caster->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (!owner)
                return nullptr;
            source = owner->GetGUID().GetCounter();
            sourceEntry = caster->IsPlayer() ? 0 : caster->GetEntry();
            sourceName = owner->GetName();
        }
        else if (casterGuid.IsPlayer())
        {
            source = casterGuid.GetCounter();
            auto itr = Players.find(source);
            sourceName = itr != Players.end() ? itr->second.Name : std::string();
        }
        else
            return nullptr;
        uint64 const guid = target->GetGUID().GetCounter();
        ReceivedAuraKey const key{ guid, info->Id, source, sourceEntry };
        if (!create)
        {
            auto found = Auras.find(key);
            return found != Auras.end() ? &found->second : nullptr;
        }
        auto [itr, added] = Auras.try_emplace(key);
        if (added)
        {
            itr->second.SourceName = std::move(sourceName);
            itr->second.Self = source == guid && !IsRaidHasteBuff(info->Id);
        }
        return &itr->second;
    }

    void AuraOn(ReceivedAuraRow& row, int64 now)
    {
        if (row.Open++ == 0)
        {
            row.Since = now;
            ++row.Applications;
        }
    }

    void AuraOff(ReceivedAuraRow& row, int64 now)
    {
        if (!row.Open || --row.Open)
            return;
        row.UptimeMs += now - row.Since;
        row.Since = 0;
    }
};

namespace
{
    /// Measures one hook call into the book's own cost counters.
    struct HookTimer
    {
        BotEncounterBook* Book;
        std::chrono::steady_clock::time_point Start;
        explicit HookTimer(BotEncounterBook* book) : Book(book), Start(std::chrono::steady_clock::now()) { }
        ~HookTimer()
        {
            ++Book->HookCalls;
            Book->HookNs += uint64(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - Start).count());
        }
    };

    void Write(BotEncounterBook& book, char const* result)
    {
        int64 const end = NowMs();
        Map* map = book.Owner;

        // the boss with no DungeonEncounter row: the hostile creature with the largest max health
        if (book.Name.empty())
        {
            int64 best = -1;
            for (auto const& [guid, t] : book.Targets)
                if (t.MaxHealth > best)
                {
                    best = t.MaxHealth;
                    book.Name = t.Name;
                }
            if (book.Name.empty())
                book.Name = Trinity::StringFormat("boss {}", book.BossId);
        }

        for (auto& [guid, t] : book.Targets)
        {
            if (t.Killed)
                t.HealthEnd = 0;
            else if (Creature* c = map ? map->GetCreature(guid) : nullptr)
                t.HealthEnd = c->IsAlive() ? int64(c->GetHealth()) : 0;
        }

        for (auto& [guid, p] : book.Players)
        {
            if (p.PresentSince)
            {
                p.PresentMs += end - p.PresentSince;
                p.PresentSince = 0;
            }
            if (p.ActiveUntil > end)
                p.ActiveMs -= std::min(p.ActiveMs, p.ActiveUntil - end);
        }

        TC_LOG_INFO("server.encounter", "BotEncounterReport: encounter {} '{}' (DungeonEncounter {}) map {} instance {} difficulty {} closed {} after {:.1f} s: "
            "{} players, {} spell rows, {} targets, {} deaths, {} notes; hooks {} calls, mean {:.0f} ns",
            book.Id, book.Name, book.EncounterId, book.MapId, book.InstanceId, book.Difficulty, result, double(end - book.OpenedMs) / 1000.0,
            book.Players.size(), book.Spells.size(), book.Targets.size(), book.Deaths.size(), book.Notes.size(), book.HookCalls,
            book.HookCalls ? double(book.HookNs) / double(book.HookCalls) : 0.0);

        for (auto& [k, a] : book.Auras)
            if (a.Open)
            {
                a.UptimeMs += end - a.Since;
                a.Open = 0;
                a.Since = 0;
            }

        if (!book.Id || !sBotEventLog->Enabled())
            return;

        // Each player's damage by enemy entry, and its power at the pull's end (the stats row holds it at the start).
        for (auto const& [key, amount] : book.DamageByTarget)
        {
            auto const player = book.Players.find(key.first);
            std::string targetName;
            for (auto const& [guid, t] : book.Targets)
                if (t.Entry == key.second)
                {
                    targetName = t.Name;
                    break;
                }
            std::string const playerName = player != book.Players.end() ? player->second.Name : std::string();
            BotEvent("Encounter", "pull", "target_damage").GuidCounter(key.first).By("framework").UInt("encounter", book.Id)
                .UInt("encounter_id", book.EncounterId).UInt("entry", key.second)
                .Str("target", targetName).Str("name", playerName).Int("amount", amount).Emit();
        }
        if (map)
            map->DoOnPlayers([&](Player* player)
            {
                BotEvent("Encounter", "pull", "power").Bot(player).By("framework").UInt("encounter", book.Id)
                    .Str("at", "end").Int("mana", player->GetPower(POWER_MANA)).Int("mana_max", player->GetMaxPower(POWER_MANA))
                    .Str("power_type", std::to_string(uint32(player->GetPowerType())))
                    .Int("power", player->GetPower(player->GetPowerType())).Int("power_max", player->GetMaxPower(player->GetPowerType()))
                    .Emit();
            });

        using SV = BotEventLog::SqlVal;
        int64 const id = int64(book.Id);
        sBotEventLog->PushSql("INSERT INTO encounter (id, run_id, map, instance_id, difficulty, encounter_id, name, lfg_dungeon, group_size,"
            " opened_ms, ended_ms, result) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
            { SV::Integer(id), SV::RunId(), SV::Integer(book.MapId), SV::Integer(book.InstanceId), SV::Integer(book.Difficulty),
              SV::Integer(book.EncounterId), SV::Str(book.Name), SV::Integer(book.LfgDungeon), SV::Integer(book.GroupSize),
              SV::Integer(book.OpenedMs), SV::Integer(end), SV::Str(result) });
        for (auto const& [guid, p] : book.Players)
            sBotEventLog->PushSql("INSERT INTO encounter_player (encounter, guid, name, class, spec, role, queued_role, is_bot, strategy,"
                " item_level, present_ms, active_ms, deaths) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(int64(guid)), SV::Str(p.Name), SV::Integer(p.Class), SV::Integer(p.Spec), SV::Str(p.Role),
                  SV::Str(p.QueuedRole), SV::Integer(p.IsBot ? 1 : 0), SV::Str(p.Strategy), SV::Number(p.ItemLevel), SV::Integer(p.PresentMs),
                  SV::Integer(p.ActiveMs), SV::Integer(p.Deaths) });
        for (auto const& [k, r] : book.Spells)
            sBotEventLog->PushSql("INSERT INTO encounter_spell (encounter, guid, source_entry, spell, kind, amount, overkill, absorbed,"
                " overheal, hits, crits, max_hit) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(int64(k.Guid)), SV::Integer(k.SourceEntry), SV::Integer(k.Spell), SV::Str(KindName(k.K)),
                  SV::Integer(r.Amount), SV::Integer(r.Overkill), SV::Integer(r.Absorbed), SV::Integer(r.Overheal), SV::Integer(r.Hits),
                  SV::Integer(r.Crits), SV::Integer(r.MaxHit) });
        for (auto const& [guid, t] : book.Targets)
            sBotEventLog->PushSql("INSERT INTO encounter_target (encounter, target_guid, entry, name, max_health, health_start, health_end,"
                " damage_all, damage_players, healed, killed) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(int64(guid.GetCounter())), SV::Integer(t.Entry), SV::Str(t.Name), SV::Integer(t.MaxHealth),
                  SV::Integer(t.HealthStart), SV::Integer(t.HealthEnd), SV::Integer(t.DamageAll), SV::Integer(t.DamagePlayers),
                  SV::Integer(t.Healed), SV::Integer(t.Killed ? 1 : 0) });
        for (DeathRow const& d : book.Deaths)
            sBotEventLog->PushSql("INSERT INTO encounter_death (encounter, guid, t_ms, spell, killer_entry, killer_name) VALUES (?, ?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(int64(d.Guid)), SV::Integer(d.T), SV::Integer(d.Spell), SV::Integer(d.KillerEntry),
                  SV::Str(d.KillerName) });
        for (auto const& [k, a] : book.Auras)
            if (a.Applications)
                sBotEventLog->PushSql("INSERT INTO encounter_aura (encounter, guid, spell, source_guid, source_entry, source_name,"
                " applications, uptime_ms, self, refreshes, sources) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(int64(k.Guid)), SV::Integer(k.Spell), SV::Integer(int64(k.Source)),
                  SV::Integer(k.SourceEntry), SV::Str(a.SourceName), SV::Integer(a.Applications), SV::Integer(a.UptimeMs),
                  SV::Integer(a.Self ? 1 : 0), SV::Integer(a.Refreshes), SV::Str(JoinSources(a.Sources)) });
        // The healing of the tanks: always on, one row per tank and one per healer-tank pair, at the pull's end.
        auto const nameOf = [&](uint64 guid) { auto const found = book.Players.find(guid); return found != book.Players.end() ? found->second.Name : std::string(); };
        for (auto const& [guid, p] : book.Players)
        {
            if (p.LowPct > 100.0)
                continue;
            BotEvent("Combat", "heal", p.IsTank() ? "tank_low" : "raid_low").GuidCounter(guid).By("framework")
                .UInt("encounter", book.Id).UInt("encounter_id", book.EncounterId).Str("name", p.Name).UInt("guid", guid)
                .Str("role", p.QueuedRole[0] ? p.QueuedRole : p.Role).Real("low_pct", std::round(p.LowPct * 10.0) / 10.0)
                .Int("t_ms", p.LowMs).Str("by", p.LowBy).Str("boss", p.LowBoss).Str("result", result).Emit();
        }
        for (auto const& [pair, row] : book.TankHeals)
            BotEvent("Combat", "heal", "to_tank").GuidCounter(pair.first).By("framework")
                .UInt("encounter", book.Id).UInt("encounter_id", book.EncounterId).Str("healer", nameOf(pair.first)).UInt("healer_guid", pair.first)
                .Str("tank", nameOf(pair.second)).UInt("tank_guid", pair.second).Int("amount", row.Amount).Int("overheal", row.Overheal)
                .Int("heals", row.Heals).Str("result", result).Emit();
        // The raid damage windows the enemies produced and the raid healing cooldowns and externals cast: always on, at the pull's end.
        {
            int64 raidMax = 0;
            for (auto const& [guid, maxHealth] : book.MaxHealth)
                raidMax += maxHealth;
            struct Window { int64 From = 0, To = 0; };
            std::vector<Window> windows;
            if (raidMax > 0 && !book.RaidDamage.empty())
            {
                int64 const first = book.RaidDamage.begin()->first, last = book.RaidDamage.rbegin()->first;
                auto const amountAt = [&](int64 sec) { auto const found = book.RaidDamage.find(sec); return found != book.RaidDamage.end() ? found->second.Amount : 0; };
                bool open = false;
                Window current;
                for (int64 sec = first; sec <= last + 2; ++sec)
                {
                    double const pct = 100.0 * double(amountAt(sec - 2) + amountAt(sec - 1) + amountAt(sec)) / double(raidMax);
                    if (!open && pct >= RaidWindowOpenPct)
                    {
                        open = true;
                        current.From = sec;
                        for (int64 back = sec - 2; back <= sec; ++back)
                            if (amountAt(back) > 0) { current.From = back; break; }
                        current.To = sec;
                    }
                    else if (open && pct >= RaidWindowClosePct)
                        current.To = sec;
                    else if (open)
                    {
                        windows.push_back(current);
                        open = false;
                    }
                }
                if (open)
                    windows.push_back(current);
            }
            auto const spellName = [](uint32 spell)
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
                return info && info->SpellName ? std::string((*info->SpellName)[LOCALE_enUS]) : std::to_string(spell);
            };
            auto const nameOf2 = [&](uint64 guid) { auto const found = book.Players.find(guid); return found != book.Players.end() ? found->second.Name : std::string(); };
            std::vector<uint32> cooldownWindow(book.HealCooldowns.size(), 0);
            for (size_t w = 0; w < windows.size(); ++w)
            {
                Window const& window = windows[w];
                int64 total = 0;
                double low = 101.0;
                std::unordered_map<uint32, int64> bySpell;
                std::set<uint64> hit;
                for (int64 sec = window.From; sec <= window.To + 1; ++sec)
                {
                    auto const found = book.RaidDamage.find(sec);
                    if (found == book.RaidDamage.end())
                        continue;
                    low = std::min(low, found->second.LowPct);
                    if (sec > window.To)
                        continue;
                    total += found->second.Amount;
                    for (auto const& [spell, amount] : found->second.BySpell)
                        bySpell[spell] += amount;
                    hit.insert(found->second.Hit.begin(), found->second.Hit.end());
                }
                uint32 driver = 0;
                int64 driverAmount = -1;
                for (auto const& [spell, amount] : bySpell)
                    if (amount > driverAmount || (amount == driverAmount && spell < driver))
                    {
                        driver = spell;
                        driverAmount = amount;
                    }
                std::string group, other, externals;
                uint32 groupCount = 0;
                int64 const fromMs = window.From * 1000, toMs = (window.To + 1) * 1000;
                for (size_t c = 0; c < book.HealCooldowns.size(); ++c)
                {
                    HealCooldownRow const& row = book.HealCooldowns[c];
                    if (row.T >= toMs || row.T + row.EffectMs <= fromMs)
                        continue;
                    if (!cooldownWindow[c])
                        cooldownWindow[c] = uint32(w + 1);
                    std::string const item = Trinity::StringFormat("{}:{}:{}", row.Spell, nameOf2(row.Caster), row.Ordered ? "ordered" : "own");
                    std::string& list = std::string_view(row.Lane) == "group" ? group : std::string_view(row.Lane) == "other" ? other : externals;
                    list += (list.empty() ? "" : ";") + item;
                    if (std::string_view(row.Lane) == "group")
                        ++groupCount;
                }
                auto const source = book.SpellSource.find(driver);
                BotEvent("Combat", "heal", "window").By("framework")
                    .UInt("encounter", book.Id).UInt("encounter_id", book.EncounterId).UInt("instance", book.InstanceId).UInt("window", w + 1)
                    .Str("boss", source != book.SpellSource.end() ? source->second : std::string()).UInt("driver", driver).Str("driver_name", spellName(driver))
                    .Int("t_ms", fromMs).Int("end_ms", toMs).UInt("members_hit", uint32(hit.size()))
                    .Real("low_pct", low > 100.0 ? 100.0 : std::round(low * 10.0) / 10.0)
                    .Real("damage_pct", std::round(1000.0 * double(total) / double(raidMax)) / 10.0)
                    .UInt("group_cooldowns", groupCount).Str("cooldowns", group).Str("other_cooldowns", other).Str("externals", externals)
                    .Str("result", result).Emit();
            }
            for (size_t c = 0; c < book.HealCooldowns.size(); ++c)
            {
                HealCooldownRow const& row = book.HealCooldowns[c];
                BotEvent("Combat", "heal", "cooldown_used").GuidCounter(row.Caster).By("framework")
                    .UInt("encounter", book.Id).UInt("encounter_id", book.EncounterId).UInt("instance", book.InstanceId)
                    .Str("caster", nameOf2(row.Caster)).UInt("spell", row.Spell).Str("spell_name", spellName(row.Spell)).Str("lane", row.Lane)
                    .Int("t_ms", row.T).Int("effect_ms", row.EffectMs).Str("how", row.Ordered ? "ordered" : "own").UInt("order_id", row.OrderId)
                    .Str("target", row.Target).UInt("window", cooldownWindow[c]).Str("result", result).Emit();
            }
            for (auto const& [sec, second] : book.RaidDamage)
            {
                uint32 top = 0;
                int64 topAmount = -1;
                for (auto const& [spell, amount] : second.BySpell)
                    if (amount > topAmount) { top = spell; topAmount = amount; }
                BotEvent("Combat", "heal", "raid_damage").By("framework").UInt("encounter", book.Id).UInt("encounter_id", book.EncounterId)
                    .Int("sec", sec).Real("damage_pct", raidMax ? std::round(1000.0 * double(second.Amount) / double(raidMax)) / 10.0 : 0.0)
                    .UInt("hit", uint32(second.Hit.size())).Real("low_pct", second.LowPct > 100.0 ? 100.0 : std::round(second.LowPct * 10.0) / 10.0)
                    .UInt("top_spell", top).Emit();
            }
        }
        for (NoteRow const& n : book.Notes)
            sBotEventLog->PushSql("INSERT INTO encounter_note (encounter, t_ms, key, value, text) VALUES (?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(n.T), SV::Str(n.Key), SV::Number(n.Value), SV::Str(n.Text) });
    }

    /// The player's stats at the pull: an event of type `stats` (Encounter.pull.stats) whose payload carries the spec's
    /// primary stat, the secondary ratings, stamina and the average equipped item level.
    void EmitStats(Player* player, uint64 encounterId)
    {
        static char const* const StatNames[] = { "Strength", "Agility", "Stamina", "Intellect" };
        Stats const primary = player->GetPrimaryStat();
        auto const& apd = player->m_activePlayerData;
        auto rating = [&](std::initializer_list<CombatRating> ratings)
        {
            int32 best = 0;
            for (CombatRating cr : ratings)
                best = std::max(best, int32(apd->CombatRatings[cr]));
            return int64(best);
        };
        BotEvent("Encounter", "pull", "stats").Bot(player).By("framework")
            .UInt("encounter", encounterId)
            .Str("primary", primary <= STAT_INTELLECT ? StatNames[primary] : "?")
            .Int("primary_value", std::lround(player->GetStat(primary)))
            .Int("crit", rating({ CR_CRIT_MELEE, CR_CRIT_RANGED, CR_CRIT_SPELL }))
            .Int("haste", rating({ CR_HASTE_MELEE, CR_HASTE_RANGED, CR_HASTE_SPELL }))
            .Int("mastery", rating({ CR_MASTERY }))
            .Int("versatility", rating({ CR_VERSATILITY_DAMAGE_DONE }))
            .Int("stamina", std::lround(player->GetStat(STAT_STAMINA)))
            .Real("item_level", std::round(double(player->GetAverageItemLevel()) * 10.0) / 10.0)
            .Int("mana", player->GetPower(POWER_MANA)).Int("mana_max", player->GetMaxPower(POWER_MANA))
            .Emit();
    }

    /// Writes \a book, detaches it from its map and frees it.
    void Finish(BotEncounterBook* book, char const* result)
    {
        {
            std::lock_guard<std::mutex> lock(g_openMutex);
            g_open.erase(book);
        }
        Write(*book, result);
        if (book->Owner && book->Owner->GetEncounterBook() == book)
            book->Owner->SetEncounterBook(nullptr);
        delete book;
    }
}

void BotEncounterReport::Load()
{
    g_enabled = sBotConfig->EncounterReport.Enabled;
    TC_LOG_INFO("server.loading", "BotEncounterReport: {} (Bot.EncounterReport.Enabled)", g_enabled ? "on" : "off");
}

bool BotEncounterReport::IsEnabled()
{
    return g_enabled;
}

void BotEncounterReport::Open(InstanceScript* /*script*/, Map* map, uint32 bossId, DungeonEncounterEntry const* encounter)
{
    if (!g_enabled || !map)
        return;

    if (BotEncounterBook* open = map->GetEncounterBook())
        Finish(open, "interrupted");

    BotEncounterBook* book = new BotEncounterBook();
    book->Owner = map;
    book->BossId = bossId;
    book->Id = sBotEventLog->NextEncounterId();
    book->MapId = map->GetId();
    book->InstanceId = map->GetInstanceId();
    book->Difficulty = uint32(map->GetDifficultyID());
    if (encounter)
    {
        book->EncounterId = encounter->ID;
        book->Name = encounter->Name[sWorld->GetDefaultDbcLocale()];
        if (book->Name.empty())
            book->Name = encounter->Name[LOCALE_enUS];
    }
    book->GroupSize = map->GetPlayersCountExceptGMs();
    book->OpenedMs = NowMs();

    map->DoOnPlayers([&](Player* player)
    {
        book->Ensure(player, book->OpenedMs);
        EmitStats(player, book->Id);
        if (!book->LfgDungeon)
            if (Group* group = player->GetGroup())
                if (group->isLFGGroup())
                    book->LfgDungeon = sLFGMgr->GetDungeon(group->GetGUID());
    });

    // the auras already on at the pull: one application each, from the pull
    map->DoOnPlayers([&](Player* player)
    {
        for (auto const& [spellId, app] : player->GetAppliedAuras())
            if (!app->GetRemoveMode())
                if (ReceivedAuraRow* row = book->AuraRowOf(player, app->GetBase(), app->GetBase()->GetCaster()))
                {
                    book->AuraOn(*row, book->OpenedMs);
                    if (row->Self)
                        ++row->Sources["pull"];
                }
    });

    {
        std::lock_guard<std::mutex> lock(g_openMutex);
        g_open.insert(book);
    }
    map->SetEncounterBook(book);

    TC_LOG_INFO("server.encounter", "BotEncounterReport: encounter {} '{}' (DungeonEncounter {}) map {} instance {} difficulty {} opened: {} players, lfg dungeon {}",
        book->Id, book->Name, book->EncounterId, book->MapId, book->InstanceId, book->Difficulty, book->Players.size(), book->LfgDungeon);
}

void BotEncounterReport::NoteHealCooldownOrder(Map* map, Player* caster, uint32 spell, uint64 orderId, bool ordered)
{
    BotEncounterBook* const book = map ? map->GetEncounterBook() : nullptr;
    if (!book || !caster)
        return;
    uint64 const guid = caster->GetGUID().GetCounter();
    int64 const now = NowMs() - book->OpenedMs;
    for (auto row = book->HealCooldowns.rbegin(); row != book->HealCooldowns.rend(); ++row)
        if (row->Caster == guid && row->Spell == spell && now - row->T <= 2000)
        {
            row->Ordered = ordered;
            row->OrderId = orderId;
            return;
        }
    // A channel's cast hook comes after the rotation's fire: the cast takes the note.
    HealCooldownRow note;
    note.T = now;
    note.Caster = guid;
    note.Spell = spell;
    note.Ordered = ordered;
    note.OrderId = orderId;
    book->HealCooldownNotes.push_back(std::move(note));
}

void BotEncounterReport::Close(Map* map, uint32 bossId, char const* result)
{
    if (!map)
        return;
    BotEncounterBook* book = map->GetEncounterBook();
    if (!book || book->BossId != bossId)
        return;
    Finish(book, result);
}

void BotEncounterReport::OnMapUnload(Map* map)
{
    if (BotEncounterBook* book = map->GetEncounterBook())
    {
        Finish(book, "interrupted");
        map->SetEncounterBook(nullptr);
    }
}

void BotEncounterReport::CloseAll()
{
    std::vector<BotEncounterBook*> open;
    {
        std::lock_guard<std::mutex> lock(g_openMutex);
        open.assign(g_open.begin(), g_open.end());
    }
    for (BotEncounterBook* book : open)
        Finish(book, "interrupted");
}

void BotEncounterReport::OnPlayerEnter(BotEncounterBook* book, Player* player)
{
    int64 const now = NowMs();
    PlayerRow& row = book->Ensure(player, now);
    if (!row.PresentSince)
        row.PresentSince = now;
}

void BotEncounterReport::OnPlayerLeave(BotEncounterBook* book, Player* player)
{
    auto itr = book->Players.find(player->GetGUID().GetCounter());
    if (itr == book->Players.end() || !itr->second.PresentSince)
        return;
    int64 const now = NowMs();
    itr->second.PresentMs += now - itr->second.PresentSince;
    itr->second.PresentSince = 0;
}

namespace
{
    thread_local uint32 t_forwardedDamageDepth = 0;
    thread_local Unit* t_reflector = nullptr;
    thread_local ObjectGuid t_departedSummon;
}

BotEncounterReport::DepartedSummonScope::DepartedSummonScope(ObjectGuid summon) : _outer(t_departedSummon)
{
    t_departedSummon = summon;
}

BotEncounterReport::DepartedSummonScope::~DepartedSummonScope()
{
    t_departedSummon = _outer;
}

ObjectGuid const& BotEncounterReport::DepartedSummon()
{
    return t_departedSummon;
}

BotEncounterReport::ReflectedDamageScope::ReflectedDamageScope(Unit* reflector) : _outer(t_reflector)
{
    t_reflector = reflector;
}

BotEncounterReport::ReflectedDamageScope::~ReflectedDamageScope()
{
    t_reflector = _outer;
}

Unit* BotEncounterReport::ReflectorOf(Unit const* attacker, Unit const* victim)
{
    return attacker && attacker == victim ? t_reflector : nullptr;
}

BotEncounterReport::ForwardedDamageScope::ForwardedDamageScope()
{
    ++t_forwardedDamageDepth;
}

BotEncounterReport::ForwardedDamageScope::~ForwardedDamageScope()
{
    --t_forwardedDamageDepth;
}

BotEncounterReport::SourceScope::SourceScope(uint32 spell, uint32 procAura, uint32 typeMask)
{
    t_sourceFrames.push_back({ spell, procAura, typeMask });
}

BotEncounterReport::SourceScope::~SourceScope()
{
    t_sourceFrames.pop_back();
}

bool BotEncounterReport::IsForwardingDamage()
{
    return t_forwardedDamageDepth != 0;
}

void BotEncounterReport::OnDamage(BotEncounterBook* book, Unit* attacker, Unit* victim, uint32 health, uint32 applied, bool killed,
    uint32 absorbed, SpellInfo const* spell, bool crit)
{
    HookTimer timer(book);
    if (Unit* const reflector = ReflectorOf(attacker, victim))
        attacker = reflector;
    int64 const removed = killed ? int64(health) : int64(applied);
    int64 const overkill = killed && applied > health ? int64(applied) - int64(health) : 0;
    uint32 const spellId = spell ? spell->Id : 0;
    Player* owner = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;

    if (IsEnemyCreature(victim))
    {
        auto [itr, added] = book->Targets.try_emplace(victim->GetGUID());
        TargetRow& t = itr->second;
        if (added)
        {
            t.Entry = victim->GetEntry();
            t.Name = victim->GetName();
            t.MaxHealth = int64(victim->GetMaxHealth());
            t.HealthStart = int64(health);
        }
        t.DamageAll += removed;
        t.HealthEnd = int64(health) - removed;
        if (killed)
            t.Killed = true;

        if (owner)
        {
            t.DamagePlayers += removed;
            book->DamageByTarget[{ owner->GetGUID().GetCounter(), victim->GetEntry() }] += removed;
            SpellRow& r = book->Row(owner->GetGUID().GetCounter(), attacker == owner && !DepartedSummon().IsEmpty() ? DepartedSummon().GetEntry() : SourceEntryOf(attacker),
                spellId, Kind::Damage);
            book->Ensure(owner, NowMs());
            r.Amount += removed;
            r.Overkill += overkill;
            r.Absorbed += absorbed;
            ++r.Hits;
            if (crit)
                ++r.Crits;
            r.MaxHit = std::max(r.MaxHit, removed);
        }
        return;
    }

    if (Player* victimPlayer = victim->ToPlayer())
    {
        uint32 const sourceEntry = attacker && !attacker->IsPlayer() ? attacker->GetEntry() : 0;
        PlayerRow& p = book->Ensure(victimPlayer, NowMs());
        SpellRow& r = book->Row(victimPlayer->GetGUID().GetCounter(), sourceEntry, spellId, Kind::Taken);
        r.Amount += removed;
        r.Absorbed += absorbed;
        ++r.Hits;
        if (crit)
            ++r.Crits;
        r.MaxHit = std::max(r.MaxHit, removed);
        p.LastSpell = spellId;
        p.LastEntry = sourceEntry;
        p.LastName = attacker ? attacker->GetName() : std::string();

        if (victimPlayer->GetMaxHealth() && attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            int64 const left = killed ? 0 : std::max<int64>(int64(health) - removed, 0);
            RaidDamageSecond& second = book->RaidDamage[(NowMs() - book->OpenedMs) / 1000];
            second.Amount += removed + int64(absorbed);
            second.BySpell[spellId] += removed + int64(absorbed);
            second.Hit.insert(victimPlayer->GetGUID().GetCounter());
            second.LowPct = std::min(second.LowPct, 100.0 * double(left) / double(victimPlayer->GetMaxHealth()));
            book->MaxHealth[victimPlayer->GetGUID().GetCounter()] = int64(victimPlayer->GetMaxHealth());
            book->SpellSource.try_emplace(spellId, attacker->GetName());
        }

        if (victimPlayer->GetMaxHealth())
        {
            int64 const left = killed ? 0 : std::max<int64>(int64(health) - removed, 0);
            double const pct = 100.0 * double(left) / double(victimPlayer->GetMaxHealth());
            if (pct < p.LowPct)
            {
                p.LowPct = pct;
                p.LowMs = NowMs() - book->OpenedMs;
                p.LowBy = attacker ? attacker->GetName() : std::string();
                p.LowBoss.clear();
                // the boss whose victim the player is when it reaches a new low
                for (auto const& [guid, t] : book->Targets)
                    if (Creature* boss = book->Owner ? book->Owner->GetCreature(guid) : nullptr)
                        if (boss->IsAlive() && boss->GetVictim() == victimPlayer && boss->GetMaxHealth() >= 10000000)
                        {
                            p.LowBoss = boss->GetName();
                            break;
                        }
            }
        }
    }
}

void BotEncounterReport::OnHeal(BotEncounterBook* book, Unit* healer, Unit* target, uint32 heal, uint32 gain, SpellInfo const* spell, bool crit)
{
    HookTimer timer(book);
    if (IsEnemyCreature(target))
    {
        auto itr = book->Targets.find(target->GetGUID());
        if (itr != book->Targets.end())
            itr->second.Healed += gain;
        // A heal of a tenth of a percent or more of a creature of 10 M health or more (a boss) is named: who healed it, with what.
        if (Creature const* creature = target->ToCreature(); creature && creature->GetMaxHealth() >= 10000000
            && uint64(gain) * 1000 >= creature->GetMaxHealth())
            TC_LOG_INFO("server.encounter", "BotEncounterReport: {} ({}) healed {} ({:.2f}% health) by {} ({}) spell {}", target->GetName(),
                target->GetEntry(), gain, 100.0 * gain / std::max<uint64>(creature->GetMaxHealth(), 1), healer ? healer->GetName() : "none",
                healer ? healer->GetEntry() : 0, spell ? spell->Id : 0);
        return;
    }

    Player* owner = healer ? healer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!owner)
        return;
    book->Ensure(owner, NowMs());
    if (Player* targetPlayer = target->ToPlayer())
        if (book->Ensure(targetPlayer, NowMs()).IsTank())
        {
            TankHealRow& pair = book->TankHeals[{ owner->GetGUID().GetCounter(), targetPlayer->GetGUID().GetCounter() }];
            pair.Amount += gain;
            pair.Overheal += heal > gain ? int64(heal - gain) : 0;
            ++pair.Heals;
        }
    SpellRow& r = book->Row(owner->GetGUID().GetCounter(), SourceEntryOf(healer), spell ? spell->Id : 0, Kind::Heal);
    r.Amount += gain;
    r.Overheal += heal > gain ? int64(heal - gain) : 0;
    ++r.Hits;
    if (crit)
        ++r.Crits;
    r.MaxHit = std::max(r.MaxHit, int64(gain));
}

void BotEncounterReport::OnAbsorb(BotEncounterBook* book, Unit* victim, ObjectGuid casterGuid, uint32 absorbSpell, uint32 amount)
{
    HookTimer timer(book);
    if (!amount || IsEnemyCreature(victim))
        return;
    Unit* caster = casterGuid == victim->GetGUID() ? victim : ObjectAccessor::GetUnit(*victim, casterGuid);
    Player* owner = caster ? caster->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!owner)
        return;
    book->Ensure(owner, NowMs());
    SpellRow& r = book->Row(owner->GetGUID().GetCounter(), SourceEntryOf(caster), absorbSpell, Kind::Absorb);
    r.Amount += amount;
    ++r.Hits;
    r.MaxHit = std::max(r.MaxHit, int64(amount));
}

void BotEncounterReport::OnCast(BotEncounterBook* book, Unit* caster, Spell const* spell)
{
    HookTimer timer(book);
    Player* owner = caster->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner)
        return;
    int64 const now = NowMs();
    PlayerRow& p = book->Ensure(owner, now);
    SpellRow& r = book->Row(owner->GetGUID().GetCounter(), SourceEntryOf(caster), spell->GetSpellInfo()->Id, Kind::Cast);
    ++r.Hits;

    if (caster != owner)
        return;

    SpellInfo const* const info = spell->GetSpellInfo();
    if (char const* const lane = HealCooldownLane(info->Id))
    {
        HealCooldownRow row;
        row.T = now - book->OpenedMs;
        row.Caster = owner->GetGUID().GetCounter();
        row.Spell = info->Id;
        int32 const duration = std::max<int32>(spell->GetChannelDuration(), info->GetDuration());
        row.EffectMs = duration > 0 ? std::clamp<int64>(duration, 4000, 15000) : 6000;
        row.Lane = lane;
        if (Unit const* const target = spell->m_targets.GetUnitTarget(); target && target != caster)
            row.Target = target->GetName();
        for (auto note = book->HealCooldownNotes.begin(); note != book->HealCooldownNotes.end(); ++note)
            if (note->Caster == row.Caster && note->Spell == row.Spell && row.T - note->T <= 2000)
            {
                row.Ordered = note->Ordered;
                row.OrderId = note->OrderId;
                book->HealCooldownNotes.erase(note);
                break;
            }
        book->HealCooldowns.push_back(std::move(row));
    }
    uint32 recovery = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
    if (info->ChargeCategoryId)
        if (SpellCategoryEntry const* charge = sSpellCategoryStore.LookupEntry(info->ChargeCategoryId))
            recovery = std::max(recovery, uint32(std::max(charge->ChargeRecoveryTime, 0)));
    if (recovery >= NoteCooldownMinMs)
        book->Notes.push_back({ now - book->OpenedMs, "cooldown", double(info->Id),
            Trinity::StringFormat("{} ({}) {}", owner->GetName(), RoleOf(owner), info->SpellName ? (*info->SpellName)[LOCALE_enUS] : "?") });

    // active time: [start, start + max(cast or channel time, GCD)], overlaps counted once
    // A cast pushed back by damage taken ran longer than its cast time: it counts from when its cast bar started.
    int64 castMs = std::max<int64>(spell->GetCastTime(), 0);
    if (castMs > 0 && spell->GetCastStartMs())
        castMs = std::clamp<int64>(getMSTimeDiff(spell->GetCastStartMs(), getMSTime()), castMs, castMs * 2 + 1000);
    int64 const channelMs = std::max<int64>(spell->GetChannelDuration(), 0);
    int64 const gcdLeftMs = std::max<int64>(std::chrono::duration_cast<std::chrono::milliseconds>(
        caster->GetSpellHistory()->GetRemainingGlobalCooldown(spell->GetSpellInfo())).count(), 0);
    int64 start = std::max(now - castMs, book->OpenedMs);
    int64 const end = now + std::max(channelMs, gcdLeftMs);
    if (end <= start)
        return;
    // A bot's stretch of a second or more with no cast, channel or global cooldown running: its own line, so a reader
    // finds what the bot did in it.
    if (int64 const idleFrom = std::max(p.ActiveUntil, book->OpenedMs); p.IsBot && start - idleFrom >= 1000)
        BotEvent("Combat", "metrics", "idle_gap").Bot(owner).Int("from_t", idleFrom).Int("to_t", start)
            .Int("gap_ms", start - idleFrom).UInt("spell", info->Id).Emit();
    if (start < p.ActiveUntil)
        start = p.ActiveUntil;
    if (end > start)
    {
        p.ActiveMs += end - start;
        p.ActiveUntil = end;
    }
}

namespace
{
    // A speed or personal defensive aura (movement speed, damage taken, maximum health): its apply and remove lines
    // show a speed buff's or a defensive's amount, duration and expiry per pull.
    bool IsSpeedOrDefensiveAura(Aura const* aura)
    {
        for (AuraEffect const* effect : aura->GetAuraEffects())
            if (effect)
                switch (effect->GetAuraType())
                {
                    case SPELL_AURA_MOD_INCREASE_SPEED:
                    case SPELL_AURA_MOD_SPEED_ALWAYS:
                    case SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN:
                    case SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT:
                        return true;
                    default:
                        break;
                }
        return false;
    }

    void EmitSpeedOrDefensiveAura(char const* what, Player* target, Aura const* aura)
    {
        if (!IsSpeedOrDefensiveAura(aura))
            return;
        BotEvent ev("Combat", "metrics", "aura");
        ev.Bot(target).Str("what", what).UInt("spell", aura->GetId()).Str("caster", aura->GetCaster() ? aura->GetCaster()->GetName() : "")
            .Int("max_duration_ms", aura->GetMaxDuration()).Int("remaining_ms", aura->GetDuration());
        static char const* const AmountKeys[] = { "amount0", "amount1", "amount2", "amount3" };
        for (AuraEffect const* effect : aura->GetAuraEffects())
            if (effect && effect->GetEffIndex() < std::size(AmountKeys))
                ev.Int(AmountKeys[effect->GetEffIndex()], effect->GetAmountAsInt());
        ev.Emit();
    }
}

void BotEncounterReport::OnAuraApply(BotEncounterBook* book, Player* target, Aura const* aura, Unit* caster)
{
    HookTimer timer(book);
    EmitSpeedOrDefensiveAura("apply", target, aura);
    if (ReceivedAuraRow* row = book->AuraRowOf(target, aura, caster))
    {
        bool const opened = !row->Open;
        book->AuraOn(*row, NowMs());
        if (row->Self && opened)
            ++row->Sources[SourceLabel(aura->GetId())];
    }
}

void BotEncounterReport::OnAuraRefresh(BotEncounterBook* book, Player* target, Aura const* aura)
{
    HookTimer timer(book);
    if (ReceivedAuraRow* row = book->AuraRowOf(target, aura, aura->GetCaster()))
    {
        if (!row->Open)
            return;
        ++row->Refreshes;
        if (row->Self)
            ++row->Sources[SourceLabel(aura->GetId())];
    }
}

void BotEncounterReport::OnAuraRemove(BotEncounterBook* book, Player* target, Aura const* aura)
{
    HookTimer timer(book);
    EmitSpeedOrDefensiveAura("remove", target, aura);
    if (ReceivedAuraRow* row = book->AuraRowOf(target, aura, aura->GetCaster(), false))
        book->AuraOff(*row, NowMs());
}

void BotEncounterReport::OnPlayerDeath(BotEncounterBook* book, Player* victim, Unit* attacker)
{
    HookTimer timer(book);
    PlayerRow& p = book->Ensure(victim, NowMs());
    ++p.Deaths;
    DeathRow d;
    d.Guid = victim->GetGUID().GetCounter();
    d.T = NowMs();
    d.Spell = p.LastSpell;
    if (attacker && attacker != victim)
    {
        d.KillerEntry = attacker->IsPlayer() ? 0 : attacker->GetEntry();
        d.KillerName = attacker->GetName();
    }
    else
    {
        d.KillerEntry = p.LastEntry;
        d.KillerName = p.LastName;
    }
    book->Deaths.push_back(std::move(d));
}

void BotEncounterReport::Note(Map* map, std::string_view key, double value, std::string_view text)
{
    BotEncounterBook* const book = map ? map->GetEncounterBook() : nullptr;
    if (!book)
        return;
    book->Notes.push_back({ NowMs() - book->OpenedMs, std::string(key), value, std::string(text) });
}
