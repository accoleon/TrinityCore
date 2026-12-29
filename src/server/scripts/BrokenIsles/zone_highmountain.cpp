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

#include "ScriptMgr.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureTextMgr.h"
#include "EventProcessor.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "TemporarySummon.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "WorldSession.h"
#include <unordered_set>

enum HunterAtHeart
{
    NPC_HUNTING_SKILL              = 97441,
    NPC_APPRENTICE_LEVEL_UP        = 97354,
    NPC_JOURNEYMAN_LEVEL_UP        = 99935,
    NPC_EXPERT_LEVEL_UP            = 99936,

    SPELL_APPRENTICE_LEVEL_UP      = 196761,
    SPELL_JOURNEYMAN_LEVEL_UP      = 192396,
    SPELL_EXPERT_LEVEL_UP          = 195713
};

// Quest: A Hunter at Heart
// Each "Hunting Skill" counter follows the level objective it belongs to; a full counter gives that level's credit
// through the level's credit spell.
class quest_a_hunter_at_heart : public QuestScript
{
public:
    quest_a_hunter_at_heart() : QuestScript("quest_a_hunter_at_heart") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID != NPC_HUNTING_SKILL
            || newAmount <= oldAmount || newAmount < objective.Amount)
            return;

        QuestObjectives const& objectives = quest->GetObjectives();
        for (std::size_t i = 1; i < objectives.size(); ++i)
        {
            if (objectives[i].ID != objective.ID)
                continue;

            QuestObjective const& level = objectives[i - 1];
            if (player->IsQuestObjectiveComplete(quest->GetQuestId(), level.ID))
                return;

            // The nested credit updates another objective entry's statuses; the caller's loop over the counter's
            // entry adds and removes none.
            uint32 spellId = 0;
            switch (level.ObjectID)
            {
                case NPC_APPRENTICE_LEVEL_UP: spellId = SPELL_APPRENTICE_LEVEL_UP; break;
                case NPC_JOURNEYMAN_LEVEL_UP: spellId = SPELL_JOURNEYMAN_LEVEL_UP; break;
                case NPC_EXPERT_LEVEL_UP:     spellId = SPELL_EXPERT_LEVEL_UP; break;
                default: return;
            }

            if (player->CastSpell(player, spellId, true) != SPELL_CAST_OK)
                player->KilledMonsterCredit(level.ObjectID);
            return;
        }
    }
};

// The Hunting Skill and level up credit spells.
// The credit effect counts its base points (at least 1) for the player it hits. A creature's cast (on its death)
// counts them for every player who tapped it and their group members near it.
class spell_hunting_skill_credit : public SpellScript
{
    static void Credit(Player* player, uint32 creditEntry, int32 points)
    {
        for (int32 i = 0; i < std::max(points, 1); ++i)
            player->KilledMonsterCredit(creditEntry);
    }

    void HandleCredit(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        // A creature's cast is credited once, in HandleTapList
        if (GetCaster()->IsPlayer())
            if (Player* player = GetHitPlayer())
                Credit(player, GetEffectInfo().MiscValue, GetEffectValue());
    }

    void HandleTapList()
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;

        std::unordered_set<Player*> players;
        for (ObjectGuid const& guid : caster->GetTapList())
        {
            Player* tapper = ObjectAccessor::GetPlayer(*caster, guid);
            if (!tapper)
                continue;

            players.insert(tapper);
            if (Group const* group = tapper->GetGroup())
                for (GroupReference const& itr : group->GetMembers())
                    players.insert(itr.GetSource());
        }

        for (Player* player : players)
        {
            if (!player->IsAtGroupRewardDistance(caster) || (!player->IsAlive() && player->GetCorpse()))
                continue;

            for (SpellEffectInfo const& effect : GetSpellInfo()->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2))
                    Credit(player, effect.MiscValue, effect.CalcValue(caster));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hunting_skill_credit::HandleCredit, EFFECT_ALL, SPELL_EFFECT_KILL_CREDIT2);
        AfterCast += SpellCastFn(spell_hunting_skill_credit::HandleTapList);
    }
};

namespace RappelRope
{
    enum Data
    {
        QUEST_GOING_DOWN_GOING_UP   = 42425,

        NPC_OREN_WINDSTRIDER        = 94068,
        NPC_BUNGEE_CORD             = 107405,
        NPC_THORNBACK_QUEEN         = 107432,

        SPELL_RAPPEL                = 213041,
        SPELL_BUNGEE_CORD           = 213048,

        TEXT_PERFECTLY_SAFE         = 0,
        TEXT_QUEEN_SHOWED_UP        = 1,

        FACTION_QUEEN               = 16,
        POINT_QUEEN_RUSH            = 1
    };

    constexpr uint32 MAP_BROKEN_ISLES = 1220;
    Position const Top = { 5110.4f, 4194.36f, 684.3f, 0.0f };
    Position const OverEdge = { 5113.6f, 4198.4f, 686.0f };
    Position const Hang = { 5113.6f, 4198.4f, 438.9f };
    Position const QueenStart = { 5181.79f, 4254.57f, 437.585f, 3.61402f };
    Position const QueenTarget = { 5113.6f, 4198.4f, 437.5f };

    constexpr float DESCENT_SPEED = 50.0f;
    constexpr float BOUNCE_SPEED = 20.0f;
    constexpr float PULL_SPEED = 45.0f;
    constexpr float QUEEN_PULL_DISTANCE = 12.0f;
    constexpr uint32 QUEEN_PULL_LIMIT_MS = 15000;
    constexpr float LEAVE_DISTANCE = 80.0f;
    constexpr uint32 TICK_MS = 100;

    void Yell(Player* player, uint32 textGroup)
    {
        std::list<Creature*> speakers;
        // Oren stands far above the player on the rope.
        player->GetCreatureListWithEntryInGrid(speakers, NPC_OREN_WINDSTRIDER, 400.0f);
        if (speakers.empty())
            return;
        sCreatureTextMgr->SendChat(speakers.front(), textGroup, player, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

    // The body of a player killed by the rope's ride or the fall off it is taken up: the bottom of the chasm has no
    // way out. A released spirit has left its body where it lies and is left alone.
    void TakeBodyUp(Player* player, uint32 checksLeft)
    {
        player->m_Events.AddEventAtOffset([player, checksLeft]
        {
            if (!player->IsInWorld() || player->GetMapId() != MAP_BROKEN_ISLES || player->GetExactDist2d(Hang) > LEAVE_DISTANCE)
                return;
            if (!player->IsAlive())
            {
                if (!player->HasPlayerFlag(PLAYER_FLAGS_GHOST))
                    player->NearTeleportTo(Top);
                return;
            }
            if (checksLeft)
                TakeBodyUp(player, checksLeft - 1);
        }, 500ms);
    }

    // Moves the player along the rope: the server owns the movement until the spline ends.
    void Swing(Player* player, std::vector<Position> const& points, float speed)
    {
        player->SetControlled(false, UNIT_STATE_ROOT);
        player->SetClientControl(player, false);
        player->SetDisableGravity(true);
        player->GetMotionMaster()->LaunchMoveSpline([player, points, speed](Movement::MoveSplineInit& init)
        {
            Movement::PointsArray path;
            path.emplace_back(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ());
            for (Position const& point : points)
                path.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
            init.MovebyPath(path);
            init.SetFly();
            init.SetUncompressed();
            init.SetVelocity(speed);
        }, 0, MOTION_PRIORITY_HIGHEST);
    }
}

// 213041 - Rappel
class spell_rappel_rope_aura : public AuraScript
{
    enum class Phase : uint8
    {
        Start,
        Lowering,
        Bouncing,
        Hanging,
        Queen,
        PullingUp
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RappelRope::SPELL_BUNGEE_CORD });
    }

    void CalcPeriodic(AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = RappelRope::TICK_MS;
    }

    bool Arrived(Player const* player, Position const& point) const
    {
        return player->movespline->Finalized() && player->GetExactDist(point) < 1.0f;
    }

    void Lower(Player* player)
    {
        using namespace RappelRope;
        std::vector<Position> path;
        if (player->GetPositionZ() > Hang.GetPositionZ() + 20.0f)
            path.push_back(OverEdge);
        path.push_back(Hang);
        Swing(player, path, DESCENT_SPEED);
    }

    void Bounce(Player* player)
    {
        using namespace RappelRope;
        Position high = Hang;
        high.m_positionZ += 6.0f;
        Position low = Hang;
        low.m_positionZ += 2.0f;
        Swing(player, { high, Hang, low, Hang }, BOUNCE_SPEED);
    }

    void Pull(Player* player)
    {
        using namespace RappelRope;
        _phase = Phase::PullingUp;
        Swing(player, { OverEdge, Top }, PULL_SPEED);
    }

    void CallQueen(Player* player)
    {
        using namespace RappelRope;
        _phase = Phase::Queen;
        _queenMs = 0;
        // Seen by this player alone, so two players on the rope never share or interrupt a queen.
        if (TempSummon* queen = player->GetMap()->SummonCreature(NPC_THORNBACK_QUEEN, QueenStart, nullptr, 60s, nullptr, 0, 0, player->GetGUID()))
        {
            _queen = queen->GetGUID();
            queen->SetFaction(FACTION_QUEEN);
            queen->SetReactState(REACT_PASSIVE);
            queen->SetImmuneToPC(true);
            queen->GetMotionMaster()->MovePoint(POINT_QUEEN_RUSH, QueenTarget);
        }
        Yell(player, TEXT_QUEEN_SHOWED_UP);
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _phase = Phase::Start;
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        using namespace RappelRope;
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInWorld() || player->IsBeingTeleported())
            return;

        if (player->GetMapId() != MAP_BROKEN_ISLES || player->GetExactDist2d(Hang) > LEAVE_DISTANCE)
        {
            Remove();
            return;
        }

        QuestStatus const status = player->GetQuestStatus(QUEST_GOING_DOWN_GOING_UP);
        // A quest given up on the rope: the player is brought back up without the queen.
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE && _phase != Phase::PullingUp)
        {
            Pull(player);
            return;
        }

        switch (_phase)
        {
            case Phase::Start:
                // The loot was taken from the floor after leaving the rope: the queen comes at once.
                if (status == QUEST_STATUS_COMPLETE)
                {
                    CallQueen(player);
                    Swing(player, { Hang }, BOUNCE_SPEED);
                    break;
                }
                player->CastSpell(player, SPELL_BUNGEE_CORD, true);
                Yell(player, TEXT_PERFECTLY_SAFE);
                _phase = Phase::Lowering;
                Lower(player);
                break;
            case Phase::Lowering:
                if (Arrived(player, Hang))
                {
                    _phase = Phase::Bouncing;
                    Bounce(player);
                }
                else if (player->movespline->Finalized())
                    Lower(player);
                break;
            case Phase::Bouncing:
                if (player->movespline->Finalized())
                {
                    if (!Arrived(player, Hang))
                    {
                        Swing(player, { Hang }, BOUNCE_SPEED);
                        break;
                    }
                    _phase = Phase::Hanging;
                    player->SetClientControl(player, true);
                    player->SetControlled(true, UNIT_STATE_ROOT);
                }
                break;
            case Phase::Hanging:
                if (status == QUEST_STATUS_COMPLETE)
                    CallQueen(player);
                break;
            case Phase::Queen:
            {
                _queenMs += TICK_MS;
                Creature* queen = ObjectAccessor::GetCreature(*player, _queen);
                if (!queen || queen->GetExactDist2d(player) < QUEEN_PULL_DISTANCE || _queenMs >= QUEEN_PULL_LIMIT_MS)
                {
                    Pull(player);
                }
                break;
            }
            case Phase::PullingUp:
                if (Arrived(player, Top))
                    Remove();
                else if (player->movespline->Finalized())
                    Swing(player, { OverEdge, Top }, PULL_SPEED);
                break;
        }
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        using namespace RappelRope;
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        if (!player->movespline->Finalized())
            player->StopMoving();
        player->SetControlled(false, UNIT_STATE_ROOT);
        player->SetDisableGravity(false);
        player->SetClientControl(player, true);
        player->RemoveAurasDueToSpell(SPELL_BUNGEE_CORD);
        if (Creature* queen = ObjectAccessor::GetCreature(*player, _queen))
            queen->DespawnOrUnsummon();

        AuraRemoveMode const removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode == AURA_REMOVE_BY_DEATH)
        {
            TakeBodyUp(player, 0);
            return;
        }

        if (!player->IsInWorld() || player->GetExactDist(Top) < 5.0f || player->GetExactDist2d(Hang) > LEAVE_DISTANCE)
            return;

        // A client falls by itself once it has gravity again; a falling flag set here would stay until it moves and
        // refuse it every cast. A bot has no client to fall for it.
        if (player->GetSession()->IsBotSession())
            player->GetMotionMaster()->MoveFall();
        else
            player->SetFallInformation(0, player->GetPositionZ());
        // Cut down high above the floor: the fall may kill.
        if (removeMode == AURA_REMOVE_BY_CANCEL)
            TakeBodyUp(player, 30);

        // Cut down with the loot already taken: there is nothing left to loot below, so the rope comes back.
        if (removeMode == AURA_REMOVE_BY_CANCEL && player->GetQuestStatus(QUEST_GOING_DOWN_GOING_UP) == QUEST_STATUS_COMPLETE)
            player->m_Events.AddEventAtOffset([player]
            {
                if (player->IsInWorld() && player->IsAlive() && !player->HasAura(SPELL_RAPPEL))
                    player->CastSpell(player, SPELL_RAPPEL, true);
            }, 5s);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rappel_rope_aura::HandleApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_rappel_rope_aura::CalcPeriodic, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rappel_rope_aura::HandlePeriodic, EFFECT_1, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rappel_rope_aura::HandleRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    Phase _phase = Phase::Start;
    ObjectGuid _queen;
    uint32 _queenMs = 0;
};

// 213048 - Bungee Cord
class spell_rappel_bungee_cord : public SpellScript
{
    // Each player's rope ends on the cord that player's own rappel summoned.
    void SelectOwnCord(WorldObject*& target)
    {
        std::list<Creature*> cords;
        GetCaster()->GetCreatureListWithEntryInGrid(cords, RappelRope::NPC_BUNGEE_CORD, 400.0f);
        for (Creature* cord : cords)
            if (TempSummon const* summon = cord->ToTempSummon(); summon && summon->GetSummonerGUID() == GetCaster()->GetGUID())
                target = cord;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_rappel_bungee_cord::SelectOwnCord, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

// 107405 - Bungee Cord
struct npc_rappel_bungee_cord : public ScriptedAI
{
    npc_rappel_bungee_cord(Creature* creature) : ScriptedAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        _timer += diff;
        if (_timer < 2000)
            return;

        TempSummon const* summon = me->ToTempSummon();
        Player const* owner = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
        if (!owner || !owner->HasAura(RappelRope::SPELL_RAPPEL))
            me->DespawnOrUnsummon();
    }

private:
    uint32 _timer = 0;
};

// 42425 - Going Down, Going Up
class quest_going_down_going_up : public QuestScript
{
public:
    quest_going_down_going_up() : QuestScript("quest_going_down_going_up") { }

    // Loot taken from the floor by a player who left the rope still gets them pulled up.
    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& /*objective*/, int32 oldAmount, int32 newAmount) override
    {
        using namespace RappelRope;
        if (newAmount <= oldAmount || player->HasAura(SPELL_RAPPEL) || player->GetMapId() != MAP_BROKEN_ISLES
            || player->GetExactDist2d(Hang) > LEAVE_DISTANCE || player->GetPositionZ() > Top.GetPositionZ() - 50.0f)
            return;

        player->m_Events.AddEventAtOffset([player]
        {
            if (player->IsInWorld() && player->IsAlive() && !player->HasAura(SPELL_RAPPEL))
                player->CastSpell(player, SPELL_RAPPEL, true);
        }, 1s);
    }
};

class player_rappel_rope_logout : public PlayerScript
{
public:
    player_rappel_rope_logout() : PlayerScript("player_rappel_rope_logout") { }

    // The logout has saved the character where the rope held it: saved again, on the bridge.
    void OnLogout(Player* player) override
    {
        if (!player->HasAura(RappelRope::SPELL_RAPPEL))
            return;

        player->RemoveAurasDueToSpell(RappelRope::SPELL_RAPPEL);
        player->Relocate(RappelRope::Top);
        player->SaveToDB();
    }
};

void AddSC_zone_highmountain()
{
    new quest_a_hunter_at_heart();
    RegisterSpellScript(spell_hunting_skill_credit);
    RegisterSpellScript(spell_rappel_rope_aura);
    RegisterSpellScript(spell_rappel_bungee_cord);
    RegisterCreatureAI(npc_rappel_bungee_cord);
    new quest_going_down_going_up();
    new player_rappel_rope_logout();
}
