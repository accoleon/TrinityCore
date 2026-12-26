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

#include "BotInstanceLog.h"
#include "BotEncounterBoss.h"
#include "BotEventLog.h"
#include "BotIds.h"
#include "BotPerf.h"
#include "CombatManager.h"
#include "Creature.h"
#include "DB2Structure.h"
#include "Group.h"
#include "Map.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "UnitAICommon.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <unordered_set>
#include <vector>

using SV = BotEventLog::SqlVal;

namespace
{
    // The flags of `member_sample` and `creature_sample`.
    enum SampleFlag : uint32
    {
        SAMPLE_ALIVE      = 1,
        SAMPLE_MOVING     = 2,
        SAMPLE_COMBAT     = 4,
        SAMPLE_CASTING    = 8,
        SAMPLE_CHANNELING = 16,
        SAMPLE_BOSS       = 32,
        SAMPLE_CONTROLLED = 64
    };

    std::mutex g_logsMutex;
    std::unordered_set<BotInstanceLog*> g_logs;    // guarded by g_logsMutex

    // The reasons of the puller's tick that runs on this thread.
    thread_local char const* t_why = nullptr;
    thread_local char const* t_else = nullptr;

    char const* EvadeName(EvadeReason why)
    {
        switch (why)
        {
            case EvadeReason::NoHostiles:    return "no_hostiles";
            case EvadeReason::Boundary:      return "boundary";
            case EvadeReason::NoPath:        return "no_path";
            case EvadeReason::SequenceBreak: return "sequence_break";
            case EvadeReason::Other:         break;
        }
        return "other";
    }

    char const* RoleName(ChrSpecializationEntry const* spec)
    {
        return !spec ? "" : spec->Role == 0 ? "tank" : spec->Role == 1 ? "healer" : "dps";
    }

    /// What \a unit casts or channels now, with its flag.
    uint32 CastOf(Unit const* unit, uint32& flags)
    {
        if (Spell const* const cast = unit->GetCurrentSpell(CURRENT_GENERIC_SPELL))
        {
            flags |= SAMPLE_CASTING;
            return cast->GetSpellInfo()->Id;
        }
        if (Spell const* const channel = unit->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
        {
            flags |= SAMPLE_CHANNELING;
            return channel->GetSpellInfo()->Id;
        }
        return 0;
    }

    /// The cells both samples share: position, facing, health, flags, cast and target.
    void FillState(BotRow& row, Unit const* unit, uint32 flags)
    {
        uint32 const spell = CastOf(unit, flags);
        if (unit->isMoving())
            flags |= SAMPLE_MOVING;
        row.Scaled(unit->GetPositionX(), 100.0).Scaled(unit->GetPositionY(), 100.0).Scaled(unit->GetPositionZ(), 100.0)
            .Milli(unit->GetOrientation()).Int(int64(unit->GetHealth())).Int(int64(unit->GetMaxHealth())).Int(flags).Opt(spell)
            .Who(unit->GetVictim());
    }

    /// An aura `member_aura` holds: a beneficial one that comes and goes, or one that bars targeting between those that carry it and those
    /// that do not. The other effect types are not asked: a third of the buffs that change damage do it through a dummy effect a script reads.
    bool IsRecordedAura(AuraApplication const* application)
    {
        Aura const* const aura = application->GetBase();
        return !aura->IsPassive() && (application->IsPositive() || aura->HasEffectType(SPELL_AURA_INTERFERE_ENEMY_TARGETING)
            || aura->HasEffectType(SPELL_AURA_INTERFERE_ALL_TARGETING));
    }

    /// Whether a player of the map fights \a creature; false for a player's own pet, guardian or totem.
    bool FightsPlayers(Creature const* creature)
    {
        if (creature->IsControlledByPlayer())
            return false;
        for (auto const& [guid, reference] : creature->GetCombatManager().GetPvECombatRefs())
            if (reference->GetOther(creature)->IsControlledByPlayer())
                return true;
        return false;
    }
}

std::unique_ptr<BotInstanceLog> BotInstanceLog::Create(InstanceMap* map)
{
    return sBotEventLog->Enabled() ? std::make_unique<BotInstanceLog>(map) : nullptr;
}

BotInstanceLog::BotInstanceLog(InstanceMap* map) : _map(map)
{
    std::lock_guard<std::mutex> lock(g_logsMutex);
    g_logs.insert(this);
}

BotInstanceLog::~BotInstanceLog()
{
    {
        std::lock_guard<std::mutex> lock(g_logsMutex);
        g_logs.erase(this);
    }
    CloseOpen("unloaded", "unloaded");
}

void BotInstanceLog::CloseAll()
{
    std::lock_guard<std::mutex> lock(g_logsMutex);
    for (BotInstanceLog* log : g_logs)
        log->CloseOpen("unloaded", "server_stopped");
}

void BotInstanceLog::CloseOpen(char const* fights, char const* keystone)
{
    int64 const now = BotEventLog::NowMs();
    SettleEnds(now + COMBAT_END_SETTLE_MS);
    for (auto const& [guid, fight] : _fights)
        End(fight, _map->GetCreature(guid), now, fights);
    _fights.clear();
    _hasBot = false;
    if (_keystone.Id)
        KeystoneEnded(keystone, uint32(now - _keystone.StartedMs) + _keystone.PenaltyMs);
}

void BotInstanceLog::Update(uint32 diff)
{
    _memberMs += diff;
    _creatureMs += diff;
    bool const members = _memberMs >= MEMBER_SAMPLE_MS;
    bool const creatures = _creatureMs >= CREATURE_SAMPLE_MS;
    if (!members && !creatures)
        return;

    BotPerf::Scope const perfScope(BotPerf::Id::EventLogSample);
    _hasBot = false;
    _map->DoOnPlayers([this](Player* player) { _hasBot = _hasBot || !BotIds::IsRealPlayer(player); });
    // The part of the interval past its end counts for the next, so a long tick moves no later sample; a second interval
    // missed is not made up.
    if (members)
    {
        _memberMs %= MEMBER_SAMPLE_MS;
        if (_hasBot)
            SampleMembers();
    }
    if (creatures)
    {
        _creatureMs %= CREATURE_SAMPLE_MS;
        if (_hasBot)
            SampleCreatures();
        SettleEnds(BotEventLog::NowMs());
    }
    if (_hasBot)
        BotPerf::CountActed(BotPerf::Id::EventLogSample);
}

BotInstanceLog::Member& BotInstanceLog::MemberOf(Player* player)
{
    auto const [itr, added] = _members.try_emplace(player->GetGUID());
    if (added)
        for (auto const& [spell, application] : player->GetAppliedAuras())
            if (!application->GetRemoveMode() && IsRecordedAura(application))
            {
                itr->second.Auras[application->GetBase()] = application->GetBase()->GetStackAmount();
                WriteAura(player, application->GetBase(), AuraRow::Present);
            }
    return itr->second;
}

void BotInstanceLog::WriteAura(Player* player, Aura const* aura, AuraRow what)
{
    Unit const* const caster = aura->GetCaster();
    BotRow row(BotRowTable::MemberAura);
    row.Int(int64(player->GetGUID().GetCounter())).Int(_map->GetInstanceId()).Int(aura->GetId()).Int(int64(what)).Int(aura->GetStackAmount())
        .Int(aura->GetDuration()).Who(caster != player ? caster : nullptr).Emit();
}

void BotInstanceLog::NoteAura(Player* player, AuraApplication const* application, bool ends)
{
    if (!_hasBot || !IsRecordedAura(application))
        return;
    BotPerf::Scope const perfScope(BotPerf::Id::EventLogRow);
    Member& member = MemberOf(player);
    Aura const* const aura = application->GetBase();
    auto const itr = member.Auras.find(aura);
    if (ends)
    {
        if (itr == member.Auras.end())
            return;
        WriteAura(player, aura, AuraRow::Ended);
        member.Auras.erase(itr);
        return;
    }
    uint8 const stacks = aura->GetStackAmount();
    if (itr == member.Auras.end())
    {
        member.Auras.emplace(aura, stacks);
        WriteAura(player, aura, AuraRow::Applied);
    }
    else if (itr->second != stacks)
    {
        itr->second = stacks;
        WriteAura(player, aura, AuraRow::Stacks);
    }
}

void BotInstanceLog::SampleMembers()
{
    for (auto& [guid, member] : _members)
        member.Here = false;
    _map->DoOnPlayers([this](Player* player)
    {
        MemberOf(player).Here = true;
        BotRow row(BotRowTable::MemberSample);
        row.Int(int64(player->GetGUID().GetCounter())).Int(player->GetInstanceId()).Int(player->GetMapId());
        FillState(row, player, (player->IsAlive() ? SAMPLE_ALIVE : 0) | (player->IsInCombat() ? SAMPLE_COMBAT : 0));
        row.Emit();
    });
    // One that left comes back with whatever auras it has then.
    std::erase_if(_members, [](auto const& entry) { return !entry.second.Here; });
}

void BotInstanceLog::SampleCreatures()
{
    std::vector<Creature*> fighting;
    _map->DoOnPlayers([&fighting](Player* player)
    {
        for (auto const& [guid, reference] : player->GetCombatManager().GetPvECombatRefs())
            if (Creature* const creature = reference->GetOther(player)->ToCreature(); creature && !creature->IsControlledByPlayer())
                fighting.push_back(creature);
    });
    std::sort(fighting.begin(), fighting.end());
    fighting.erase(std::unique(fighting.begin(), fighting.end()), fighting.end());

    for (Creature* const creature : fighting)
    {
        // A creature that fought another creature first entered combat before a player joined.
        if (!_fights.contains(creature->GetGUID()))
            Open(creature);
        BotRow row(BotRowTable::CreatureSample);
        row.Int(creature->GetInstanceId()).Who(creature);
        FillState(row, creature, (BotDungeonDetail::IsEncounterBoss(creature) ? SAMPLE_BOSS : 0)
            | (creature->HasUnitState(UNIT_STATE_CONTROLLED) ? SAMPLE_CONTROLLED : 0));
        row.Emit();
    }
}

namespace
{
    thread_local char const* WakeHow = nullptr;
    thread_local Unit const* WakeCaller = nullptr;
}

BotInstanceLog::WakeScope::WakeScope(char const* how, Unit const* caller) : _outerHow(WakeHow), _outerCaller(WakeCaller)
{
    WakeHow = how;
    WakeCaller = caller;
}

BotInstanceLog::WakeScope::~WakeScope()
{
    WakeHow = _outerHow;
    WakeCaller = _outerCaller;
}

void BotInstanceLog::Open(Creature* creature)
{
    Fight& fight = _fights[creature->GetGUID()];
    fight = Fight();
    fight.Id = sBotEventLog->NextCreatureCombatId();
    sBotEventLog->PushSql("INSERT INTO creature_combat (id, run_id, instance_id, unit, boss, begin_ms, begin_hp, max_hp, begin_x, begin_y, begin_z) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(fight.Id)), SV::RunId(), SV::Integer(_map->GetInstanceId()), SV::Integer(int64(sBotEventLog->UnitId(creature))),
          SV::Integer(BotDungeonDetail::IsEncounterBoss(creature) ? 1 : 0), SV::Integer(BotEventLog::NowMs()), SV::Integer(int64(creature->GetHealth())),
          SV::Integer(int64(creature->GetMaxHealth())), SV::Number(creature->GetPositionX()), SV::Number(creature->GetPositionY()),
          SV::Number(creature->GetPositionZ()) });

    Unit* enemy = nullptr;
    for (auto const& [guid, reference] : creature->GetCombatManager().GetPvECombatRefs())
        if (Unit* const other = reference->GetOther(creature); other->IsControlledByPlayer() && (!enemy || creature->GetExactDist(other) < creature->GetExactDist(enemy)))
            enemy = other;
    if (!enemy)
        return;
    sBotEventLog->PushSql("INSERT OR IGNORE INTO creature_woken (combat, run_id, instance_id, how, enemy, owner, enemy_yd, enemy_x, enemy_y, notice_yd, caller) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(fight.Id)), SV::RunId(), SV::Integer(_map->GetInstanceId()), SV::Str(WakeHow ? WakeHow : "other"),
          SV::Integer(int64(sBotEventLog->UnitId(enemy))), SV::Integer(int64(enemy->GetCharmerOrOwnerOrOwnGUID().GetCounter())),
          SV::Number(creature->GetExactDist(enemy)), SV::Number(enemy->GetPositionX()), SV::Number(enemy->GetPositionY()),
          SV::Number(creature->GetAttackDistance(enemy) + creature->GetCombatReach() + enemy->GetCombatReach()),
          WakeCaller ? SV::Integer(int64(sBotEventLog->UnitId(WakeCaller))) : SV::Nul() });
}

void BotInstanceLog::End(Fight const& fight, Creature const* creature, int64 endMs, char const* by)
{
    bool const killed = std::string_view(by) == "killed";
    sBotEventLog->PushSql("UPDATE creature_combat SET end_ms = ?, end_by = ?, reason = ?, end_hp = ?, end_x = ?, end_y = ?, end_z = ?, killer = ? WHERE id = ?",
        { SV::Integer(endMs), SV::Str(by), fight.Evade && !killed ? SV::Str(fight.Evade) : SV::Nul(),
          killed ? SV::Integer(0) : fight.ExitMs ? SV::Integer(fight.ExitHealth) : creature ? SV::Integer(int64(creature->GetHealth())) : SV::Nul(),
          creature ? SV::Number(creature->GetPositionX()) : SV::Nul(), creature ? SV::Number(creature->GetPositionY()) : SV::Nul(),
          creature ? SV::Number(creature->GetPositionZ()) : SV::Nul(), killed ? SV::IdOrNull(fight.Killer) : SV::Nul(), SV::Integer(int64(fight.Id)) });
}

void BotInstanceLog::CombatChanged(Creature* creature, bool inCombat)
{
    auto const itr = _fights.find(creature->GetGUID());
    if (inCombat)
    {
        if (itr != _fights.end())
        {
            // Back in combat before its end was settled: the same fight, unless it evaded in between.
            if (!itr->second.Evade)
            {
                itr->second.ExitMs = 0;
                return;
            }
            End(itr->second, creature, itr->second.ExitMs ? itr->second.ExitMs : BotEventLog::NowMs(), "evaded");
            _fights.erase(itr);
        }
        if (_hasBot && FightsPlayers(creature))
            Open(creature);
        return;
    }
    if (itr == _fights.end())
        return;

    int64 const now = BotEventLog::NowMs();
    char const* const by = !creature->IsAlive() ? "killed" : creature->IsDuringRemoveFromWorld() || !creature->IsInWorld() ? "despawned"
        : itr->second.Evade ? "evaded" : nullptr;
    if (by)
    {
        End(itr->second, creature, now, by);
        _fights.erase(itr);
    }
    else
    {
        itr->second.ExitMs = now;
        itr->second.ExitHealth = int64(creature->GetHealth());
    }
}

void BotInstanceLog::NoteKilled(Creature* creature, Unit* killer)
{
    if (auto const itr = _fights.find(creature->GetGUID()); itr != _fights.end())
        itr->second.Killer = sBotEventLog->UnitId(killer);
}

void BotInstanceLog::NoteEvade(Creature* creature, EvadeReason why)
{
    if (auto const itr = _fights.find(creature->GetGUID()); itr != _fights.end())
        itr->second.Evade = EvadeName(why);
}

void BotInstanceLog::SettleEnds(int64 now)
{
    for (auto itr = _fights.begin(); itr != _fights.end();)
    {
        Fight const& fight = itr->second;
        if (!fight.ExitMs || now - fight.ExitMs < COMBAT_END_SETTLE_MS)
        {
            ++itr;
            continue;
        }
        Creature const* const creature = _map->GetCreature(itr->first);
        End(fight, creature, fight.ExitMs, !creature ? "despawned" : !creature->IsAlive() ? "killed"
            : fight.Evade || creature->IsInEvadeMode() ? "evaded" : "yielded");
        itr = _fights.erase(itr);
    }
}

void BotInstanceLog::KeystoneStarted(uint32 challengeMode, uint32 level, uint32 limitMs)
{
    std::vector<Player*> members;
    bool bot = false;
    _map->DoOnPlayers([&](Player* player)
    {
        if (player->IsGameMaster())
            return;
        members.push_back(player);
        bot = bot || !BotIds::IsRealPlayer(player);
    });
    if (!bot || _keystone.Id)
        return;

    _keystone.Id = sBotEventLog->NextKeystoneRunId();
    _keystone.StartedMs = BotEventLog::NowMs();
    _keystone.Forces = _keystone.ForcesNeeded = 0;
    _keystone.Deaths = _keystone.PenaltyMs = 0;
    Group const* const group = members.front()->GetGroup();
    sBotEventLog->PushSql("INSERT INTO keystone_run (id, run_id, instance_id, map, challenge_mode, level, party, route, started_ms, limit_ms) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(_keystone.Id)), SV::RunId(), SV::Integer(_map->GetInstanceId()), SV::Integer(_map->GetId()), SV::Integer(challengeMode),
          SV::Integer(level), SV::Str(group ? group->GetGUID().ToString() : std::string()),
          _keystone.Route.empty() ? SV::Nul() : SV::Str(_keystone.Route), SV::Integer(_keystone.StartedMs), SV::Integer(limitMs) });
    for (Player* const member : members)
    {
        ChrSpecializationEntry const* const spec = member->GetPrimarySpecializationEntry();
        sBotEventLog->PushSql("INSERT OR IGNORE INTO keystone_member (keystone_run, guid, name, race, class, spec, role, item_level, is_bot) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
            { SV::Integer(int64(_keystone.Id)), SV::Integer(int64(member->GetGUID().GetCounter())), SV::Str(member->GetName()),
              SV::Integer(member->GetRace()), SV::Integer(member->GetClass()), spec ? SV::Integer(spec->ID) : SV::Nul(), SV::Str(RoleName(spec)),
              SV::Number(std::round(member->GetAverageItemLevel() * 10.0) / 10.0), SV::Integer(BotIds::IsRealPlayer(member) ? 0 : 1) });
    }
}

void BotInstanceLog::KeystoneRoute(std::string_view route)
{
    _keystone.Route = route;
    if (_keystone.Id)
        sBotEventLog->PushSql("UPDATE keystone_run SET route = ? WHERE id = ?",
            { route.empty() ? SV::Nul() : SV::Str(route), SV::Integer(int64(_keystone.Id)) });
}

void BotInstanceLog::KeystoneForces(uint64 forces, uint64 needed)
{
    _keystone.Forces = forces;
    _keystone.ForcesNeeded = needed;
}

void BotInstanceLog::KeystoneDeaths(uint32 deaths, uint32 penaltyMs)
{
    _keystone.Deaths = deaths;
    _keystone.PenaltyMs = penaltyMs;
}

void BotInstanceLog::KeystoneEnded(char const* result, uint32 elapsedMs)
{
    if (!_keystone.Id)
        return;
    sBotEventLog->PushSql("UPDATE keystone_run SET ended_ms = ?, result = ?, elapsed_ms = ?, penalty_ms = ?, deaths = ?, forces = ?, forces_need = ? WHERE id = ?",
        { SV::Integer(BotEventLog::NowMs()), SV::Str(result), SV::Integer(elapsedMs), SV::Integer(_keystone.PenaltyMs), SV::Integer(_keystone.Deaths),
          SV::Integer(int64(_keystone.Forces)), _keystone.ForcesNeeded ? SV::Integer(int64(_keystone.ForcesNeeded)) : SV::Nul(),
          SV::Integer(int64(_keystone.Id)) });
    _keystone.LastId = _keystone.Id;
    _keystone.Id = 0;
}

void BotInstanceLog::KeystoneRunEnd(std::string_view endedBy)
{
    if (uint64 const id = _keystone.Id ? _keystone.Id : _keystone.LastId)
        sBotEventLog->PushSql("UPDATE keystone_run SET run_ended_by = ? WHERE id = ?", { SV::Str(endedBy), SV::Integer(int64(id)) });
}

BotInstanceLog::StandScope::StandScope(Player* puller) : _puller(puller), _outerWhy(t_why), _outerElse(t_else)
{
    t_why = nullptr;
    t_else = nullptr;
}

BotInstanceLog::StandScope::~StandScope()
{
    if (_puller && _puller->IsInWorld())
        if (BotInstanceLog* const log = _puller->GetMap()->GetBotInstanceLog())
            log->PullerStands(_puller, _puller->IsAlive() && _puller->isMoving() ? "moves" : t_why ? t_why
                : !_puller->IsInCombat() ? "none" : t_else ? t_else : "fight");
    t_why = _outerWhy;
    t_else = _outerElse;
}

void BotInstanceLog::Because(char const* why)
{
    if (!t_why)
        t_why = why;
}

void BotInstanceLog::Else(char const* why)
{
    if (!t_else)
        t_else = why;
}

void BotInstanceLog::PullerStands(Player* puller, char const* why)
{
    int64 const now = BotEventLog::NowMs();
    std::string_view const reason = why;
    if (reason == _stand.Why)
    {
        _stand.Next = "";
        return;
    }
    if (reason != _stand.Next)
    {
        _stand.Next = why;
        _stand.NextMs = now;
        return;
    }
    if (now - _stand.NextMs < STAND_REASON_MIN_MS)
        return;
    BotEvent("Group", "pull", "stand_reason").Bot(puller).At(_stand.NextMs).UInt("instance_id", _map->GetInstanceId()).Str("reason", why)
        .Str("was", _stand.Why).Int("was_ms", _stand.SinceMs ? _stand.NextMs - _stand.SinceMs : 0).Bool("in_combat", puller->IsInCombat()).Emit();
    _stand.Why = why;
    _stand.SinceMs = _stand.NextMs;
    _stand.Next = "";
}
