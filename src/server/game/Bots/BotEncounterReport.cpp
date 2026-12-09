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
#include "BotEventLog.h"
#include "BotRotationMgr.h"
#include "Config.h"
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
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <chrono>
#include <cmath>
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
    };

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

        if (!book.Id || !sBotEventLog->Enabled())
            return;

        using SV = BotEventLog::SqlVal;
        int64 const id = int64(book.Id);
        sBotEventLog->PushSql("INSERT INTO encounter (id, run_id, map, instance_id, difficulty, encounter_id, name, lfg_dungeon, group_size,"
            " opened_ms, ended_ms, result) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
            { SV::Integer(id), SV::RunId(), SV::Integer(book.MapId), SV::Integer(book.InstanceId), SV::Integer(book.Difficulty),
              SV::Integer(book.EncounterId), SV::Str(book.Name), SV::Integer(book.LfgDungeon), SV::Integer(book.GroupSize),
              SV::Integer(book.OpenedMs), SV::Integer(end), SV::Str(result) });
        for (auto const& [guid, p] : book.Players)
            sBotEventLog->PushSql("INSERT INTO encounter_player (encounter, guid, name, class, spec, role, is_bot, strategy, item_level,"
                " present_ms, active_ms, deaths) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(int64(guid)), SV::Str(p.Name), SV::Integer(p.Class), SV::Integer(p.Spec), SV::Str(p.Role),
                  SV::Integer(p.IsBot ? 1 : 0), SV::Str(p.Strategy), SV::Number(p.ItemLevel), SV::Integer(p.PresentMs),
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
        for (NoteRow const& n : book.Notes)
            sBotEventLog->PushSql("INSERT INTO encounter_note (encounter, t_ms, key, value, text) VALUES (?, ?, ?, ?, ?)",
                { SV::Integer(id), SV::Integer(n.T), SV::Str(n.Key), SV::Number(n.Value), SV::Str(n.Text) });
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
    g_enabled = sConfigMgr->GetBoolDefault("Bot.EncounterReport.Enabled", true);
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
        if (!book->LfgDungeon)
            if (Group* group = player->GetGroup())
                if (group->isLFGGroup())
                    book->LfgDungeon = sLFGMgr->GetDungeon(group->GetGUID());
    });

    {
        std::lock_guard<std::mutex> lock(g_openMutex);
        g_open.insert(book);
    }
    map->SetEncounterBook(book);

    TC_LOG_INFO("server.encounter", "BotEncounterReport: encounter {} '{}' (DungeonEncounter {}) map {} instance {} difficulty {} opened: {} players, lfg dungeon {}",
        book->Id, book->Name, book->EncounterId, book->MapId, book->InstanceId, book->Difficulty, book->Players.size(), book->LfgDungeon);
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
}

BotEncounterReport::ForwardedDamageScope::ForwardedDamageScope()
{
    ++t_forwardedDamageDepth;
}

BotEncounterReport::ForwardedDamageScope::~ForwardedDamageScope()
{
    --t_forwardedDamageDepth;
}

bool BotEncounterReport::IsForwardingDamage()
{
    return t_forwardedDamageDepth != 0;
}

void BotEncounterReport::OnDamage(BotEncounterBook* book, Unit* attacker, Unit* victim, uint32 health, uint32 applied, bool killed,
    uint32 absorbed, SpellInfo const* spell, bool crit)
{
    HookTimer timer(book);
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
            SpellRow& r = book->Row(owner->GetGUID().GetCounter(), SourceEntryOf(attacker), spellId, Kind::Damage);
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
        return;
    }

    Player* owner = healer ? healer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!owner)
        return;
    book->Ensure(owner, NowMs());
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
    uint32 recovery = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
    if (info->ChargeCategoryId)
        if (SpellCategoryEntry const* charge = sSpellCategoryStore.LookupEntry(info->ChargeCategoryId))
            recovery = std::max(recovery, uint32(std::max(charge->ChargeRecoveryTime, 0)));
    if (recovery >= NoteCooldownMinMs)
        book->Notes.push_back({ now - book->OpenedMs, "cooldown", double(info->Id),
            Trinity::StringFormat("{} ({}) {}", owner->GetName(), RoleOf(owner), info->SpellName ? (*info->SpellName)[LOCALE_enUS] : "?") });

    // active time: [start, start + max(cast or channel time, GCD)], overlaps counted once
    int64 const castMs = std::max<int64>(spell->GetCastTime(), 0);
    int64 const channelMs = std::max<int64>(spell->GetChannelDuration(), 0);
    int64 const gcdLeftMs = std::max<int64>(std::chrono::duration_cast<std::chrono::milliseconds>(
        caster->GetSpellHistory()->GetRemainingGlobalCooldown(spell->GetSpellInfo())).count(), 0);
    int64 start = std::max(now - castMs, book->OpenedMs);
    int64 const end = now + std::max(channelMs, gcdLeftMs);
    if (end <= start)
        return;
    if (start < p.ActiveUntil)
        start = p.ActiveUntil;
    if (end > start)
    {
        p.ActiveMs += end - start;
        p.ActiveUntil = end;
    }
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
