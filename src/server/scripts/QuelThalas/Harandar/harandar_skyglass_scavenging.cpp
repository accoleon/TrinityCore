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

#include "Creature.h"
#include "CreatureAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include <cmath>

namespace Scripts::QuelThalas::Harandar::SkyglassScavenging
{
namespace Quests
{
    static constexpr uint32 SkyglassScavenging = 90470;
}

namespace Creatures
{
    static constexpr uint32 DisplacedSkyshards = 242742;
    static constexpr uint32 AgitatedRootbat    = 242773;
    static constexpr uint32 DisgruntledLashroom = 242785;
    static constexpr uint32 MildewedEnmity     = 242787;
    static constexpr uint32 OozingRootmuck     = 242794;
}

struct PileKind
{
    std::string_view StringId;  // of the pile's spawn
    uint32 ButtonAura;          // gives the button that signals Kuri
    uint32 Attacker;
    uint32 AttackerCount;
    uint32 CreditSpell;         // cast by the last attacker to die; 0 = the deaths give the credit themselves
    uint32 CreditCreature;      // what that spell credits
};

static constexpr PileKind PileKinds[] =
{
    { .StringId = "SkyglassPileRootbat",  .ButtonAura = 1231367, .Attacker = Creatures::AgitatedRootbat,     .AttackerCount = 1, .CreditSpell = 0,       .CreditCreature = 0 },
    { .StringId = "SkyglassPileRootmuck", .ButtonAura = 1231460, .Attacker = Creatures::OozingRootmuck,      .AttackerCount = 3, .CreditSpell = 1231474, .CreditCreature = 242800 },
    { .StringId = "SkyglassPileEnmity",   .ButtonAura = 1231463, .Attacker = Creatures::MildewedEnmity,      .AttackerCount = 1, .CreditSpell = 0,       .CreditCreature = 0 },
    { .StringId = "SkyglassPileLashroom", .ButtonAura = 1231467, .Attacker = Creatures::DisgruntledLashroom, .AttackerCount = 3, .CreditSpell = 1231451, .CreditCreature = 242798 },
};

static constexpr uint32 DataPileIdle = 1;
static constexpr int32 GuidGatherer = 1;
static constexpr int32 ActionGathered = 1;
static constexpr uint32 PointPile = 1;

static constexpr float OfferRange = 10.0f;
static constexpr float SameFloorHeight = 6.0f;
static constexpr float LeaveRange = 60.0f;
static constexpr float CreditRange = 25.0f;     // radius of the credit spells
static constexpr Milliseconds OfferDuration = 3s;
static constexpr Milliseconds GatherTimeout = 10s;
static constexpr Milliseconds RestAfterWave = 60s;
static constexpr Milliseconds RestAfterReset = 5s;

// 242742 - Displaced Skyshards
// The pile offers the button to players near it while it is idle. Kuri claims it for the player who pressed it, the
// attackers come when she reaches it, and it rests before it is offered again.
struct npc_harandar_displaced_skyshards : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    enum class State { Idle, Claimed, Fighting, Resting };

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);

        for (PileKind const& kind : PileKinds)
            if (me->HasStringId(kind.StringId))
                _kind = &kind;

        ScheduleWatch();
    }

    void Reset() override { }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

    uint32 GetData(uint32 id) const override
    {
        return id == DataPileIdle && _kind && _state == State::Idle ? 1 : 0;
    }

    // Kuri is on her way for this player.
    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != GuidGatherer || !_kind || _state != State::Idle)
            return;

        _state = State::Claimed;
        _gatherer = guid;
        WithdrawOffers();

        _scheduler.Schedule(GatherTimeout, _wave, [this](TaskContext const& /*task*/)
        {
            StartWave();
        });
    }

    void DoAction(int32 action) override
    {
        if (action != ActionGathered || _state != State::Claimed)
            return;

        _scheduler.CancelGroup(_wave);
        _scheduler.Schedule(1ms, _wave, [this](TaskContext const& /*task*/)
        {
            StartWave();
        });
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (_state != State::Fighting || !_attackers.erase(summon->GetGUID()) || !_attackers.empty())
            return;

        CreditWave(summon);
        Rest(RestAfterWave);
    }

private:
    void ScheduleWatch()
    {
        _scheduler.Schedule(500ms, [this](TaskContext task)
        {
            if (_state == State::Idle)
                UpdateOffers();
            else if (_state == State::Fighting)
                CheckWave();

            task.Repeat(500ms);
        });
    }

    bool CanOffer(Player* player) const
    {
        return player->IsAlive() && player->GetQuestStatus(Quests::SkyglassScavenging) == QUEST_STATUS_INCOMPLETE
            && me->GetExactDist2d(player) <= OfferRange && std::fabs(me->GetPositionZ() - player->GetPositionZ()) <= SameFloorHeight
            && me->IsWithinLOSInMap(player);
    }

    void UpdateOffers()
    {
        if (!_kind)
            return;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, OfferRange + 5.0f, false);

        GuidSet offered;
        for (Player* player : players)
        {
            if (!CanOffer(player))
                continue;

            if (!player->HasAura(_kind->ButtonAura))
                player->CastSpell(player, _kind->ButtonAura, true);    // the spell targets its caster

            // The offer expires on its own when the pile stops refreshing it.
            if (Aura* aura = player->GetAura(_kind->ButtonAura))
            {
                aura->SetMaxDuration(OfferDuration.count());
                aura->SetDuration(OfferDuration.count());
                offered.insert(player->GetGUID());
            }
        }

        for (ObjectGuid const& guid : _offered)
            if (!offered.contains(guid))
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                    player->RemoveAurasDueToSpell(_kind->ButtonAura);

        _offered = std::move(offered);
    }

    void WithdrawOffers()
    {
        for (ObjectGuid const& guid : _offered)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                player->RemoveAurasDueToSpell(_kind->ButtonAura);
        _offered.clear();
    }

    Player* GetGatherer() const
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _gatherer);
        return player && player->IsAlive() && me->IsWithinDist(player, LeaveRange) ? player : nullptr;
    }

    void StartWave()
    {
        if (_state != State::Claimed)
            return;

        Player* player = GetGatherer();
        if (!player)
        {
            Rest(RestAfterReset);
            return;
        }

        _state = State::Fighting;
        for (uint32 i = 0; i < _kind->AttackerCount; ++i)
        {
            Position const position = me->GetNearPosition(2.0f, float(2.0 * M_PI) * i / _kind->AttackerCount);
            TempSummon* attacker = me->SummonCreature(_kind->Attacker, position, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 30s);
            if (!attacker)
                continue;

            _attackers.insert(attacker->GetGUID());
            attacker->AI()->AttackStart(player);
        }

        if (_attackers.empty())
            Rest(RestAfterReset);
    }

    // The wave ends without credit when its player dies or leaves, or an attacker gives up the fight.
    void CheckWave()
    {
        bool lost = !GetGatherer();
        for (ObjectGuid const& guid : _attackers)
        {
            Creature* attacker = ObjectAccessor::GetCreature(*me, guid);
            lost = lost || !attacker || (attacker->IsAlive() && (attacker->IsInEvadeMode() || !attacker->IsEngaged()));
        }

        if (!lost)
            return;

        for (ObjectGuid const& guid : _attackers)
            if (Creature* attacker = ObjectAccessor::GetCreature(*me, guid))
                attacker->DespawnOrUnsummon();
        Rest(RestAfterReset);
    }

    void CreditWave(Creature* last)
    {
        if (!_kind->CreditSpell)
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _gatherer);
        if (!player)
            return;

        // The spell reaches the players around the last attacker; a player who fought from farther off is credited
        // directly.
        last->CastSpell(last, _kind->CreditSpell, true);
        if (!last->IsWithinDist(player, CreditRange))
            player->KilledMonsterCredit(_kind->CreditCreature);
    }

    void Rest(Milliseconds duration)
    {
        _scheduler.CancelGroup(_wave);
        _attackers.clear();
        _state = State::Resting;
        _scheduler.Schedule(duration, _wave, [this](TaskContext const& /*task*/)
        {
            _state = State::Idle;
        });
    }

    static constexpr uint32 _wave = 1;

    TaskScheduler _scheduler;
    PileKind const* _kind = nullptr;
    State _state = State::Idle;
    ObjectGuid _gatherer;
    GuidSet _offered;
    GuidSet _attackers;
};

// 242746 - Kuri, signaled by a player. She walks to an idle pile near them and stays out of the fight.
struct npc_harandar_skyglass_kuri : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
    }

    void Reset() override { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (TempSummon* summon = me->ToTempSummon())
            summon->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
        me->DespawnOrUnsummon(20s);

        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        std::list<Creature*> piles;
        player->GetCreatureListWithEntryInGrid(piles, Creatures::DisplacedSkyshards, 25.0f);
        Creature* best = nullptr;
        for (Creature* pile : piles)
            if (pile->IsAIEnabled() && pile->AI()->GetData(DataPileIdle) && std::fabs(pile->GetPositionZ() - player->GetPositionZ()) <= SameFloorHeight
                && (!best || player->GetExactDist(pile) < player->GetExactDist(best)))
                best = pile;

        if (!best)
        {
            me->DespawnOrUnsummon(2s);
            return;
        }

        _pile = best->GetGUID();
        best->AI()->SetGUID(player->GetGUID(), GuidGatherer);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(PointPile, best->GetNearPosition(1.0f, best->GetRelativeAngle(me)));
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != PointPile)
            return;

        if (Creature* pile = ObjectAccessor::GetCreature(*me, _pile))
            pile->AI()->DoAction(ActionGathered);
        me->DespawnOrUnsummon(3s);
    }

private:
    ObjectGuid _pile;
};

// 242831 - Stray Skyshards, taken by the click.
struct npc_harandar_stray_skyshards : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
    }

    void Reset() override { }

    void OnSpellClick(Unit* /*clicker*/, bool spellClickHandled) override
    {
        if (!spellClickHandled)
            return;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->DespawnOrUnsummon(1s);
    }
};
}

void AddSC_harandar_skyglass_scavenging()
{
    using namespace Scripts::QuelThalas::Harandar::SkyglassScavenging;

    RegisterCreatureAI(npc_harandar_displaced_skyshards);
    RegisterCreatureAI(npc_harandar_skyglass_kuri);
    RegisterCreatureAI(npc_harandar_stray_skyshards);
}
