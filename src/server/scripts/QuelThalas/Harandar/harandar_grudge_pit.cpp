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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"
#include <array>
#include <unordered_map>

namespace Scripts::QuelThalas::Harandar::GrudgePit
{
namespace Quests
{
    static constexpr uint32 ToTheRing = 90620;
}

namespace Objectives
{
    static constexpr uint32 FightInTheGrudgePit = 464793;
    static constexpr uint32 BeDisqualified = 462834;
}

namespace Creatures
{
    // His SmartAI credits his summoner with the fight and then with the disqualification.
    static constexpr uint32 Boletus = 247291;
}

// The fight hides the pit's own fighters, which belong to other quests, from the player.
static constexpr uint32 FightPhase = 170;

// A team that enters the pit sends two of its four fighters. Its defeat scares off one of the player's three teammates.
struct Team
{
    std::array<uint32, 4> Fighters;
    uint32 Teammate;
    uint32 FleeCredit;
};

static constexpr std::array<Team, 3> Teams =
{{
    { .Fighters = { 251570, 251571, 251572, 251573 }, .Teammate = 247260, .FleeCredit = 251515 },   // Fungus Force, Tuktuk
    { .Fighters = { 251754, 251755, 251756, 251758 }, .Teammate = 247259, .FleeCredit = 251514 },   // Spore Storm, Brakko
    { .Fighters = { 251748, 251749, 251750, 251751 }, .Teammate = 247261, .FleeCredit = 251516 }    // Cap Clash, Ziny
}};

static constexpr std::array<Position, 2> FighterPositions =
{{
    { -794.4f, -1812.7f, 910.51f, 4.4f },
    { -804.5f, -1843.0f, 910.65f, 1.2f }
}};

static constexpr Position AnnouncerPosition = { -768.0f, -1832.0f, 910.47f, 3.2f };
static constexpr Position ExitPosition = { -763.6f, -1893.8f, 921.77f, 0.0f };

// To the Ring: each player on the quest who stands in the pit gets a fight of their own, which nobody else sees.
// It ends without a credit when the player dies or leaves the pit, and starts anew when they are back.
struct at_harandar_grudge_pit : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    struct Fight
    {
        std::size_t NextTeam = 0;
        Milliseconds UntilNextTeam = 3s;
        GuidVector Fighters;
        std::array<ObjectGuid, Teams.size()> Teammates;
        bool Over = false;
    };

    void OnUpdate(uint32 diff) override
    {
        _untilCheck -= Milliseconds(diff);
        if (_untilCheck > 0s)
            return;
        _untilCheck = CheckInterval;

        for (ObjectGuid const& guid : at->GetInsideUnits())
            if (Player* player = ObjectAccessor::GetPlayer(*at, guid))
                if (IsContender(player) && !_fights.contains(guid))
                    StartFight(player);

        for (auto itr = _fights.begin(); itr != _fights.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*at, itr->first);
            if (!player || !IsContender(player) || !at->GetInsideUnits().contains(itr->first))
            {
                EndFight(itr->first, itr->second);
                itr = _fights.erase(itr);
                continue;
            }

            UpdateFight(player, itr->second);
            ++itr;
        }
    }

    void OnRemove() override
    {
        for (auto const& [guid, fight] : _fights)
            EndFight(guid, fight);
        _fights.clear();
    }

private:
    static constexpr Milliseconds CheckInterval = 500ms;
    static constexpr Milliseconds TeamPause = 4s;

    static bool IsContender(Player const* player)
    {
        return player->IsAlive() && player->GetQuestStatus(Quests::ToTheRing) == QUEST_STATUS_INCOMPLETE
            && !player->IsQuestObjectiveComplete(Quests::ToTheRing, Objectives::BeDisqualified);
    }

    void StartFight(Player* player)
    {
        Fight& fight = _fights[player->GetGUID()];
        PhasingHandler::AddPhase(player, FightPhase, true);
        // The fight is won and only the announcement is left.
        if (player->IsQuestObjectiveComplete(Quests::ToTheRing, Objectives::FightInTheGrudgePit))
        {
            Announce(player, fight);
            return;
        }

        for (std::size_t i = 0; i < Teams.size(); ++i)
        {
            TempSummon* teammate = player->SummonCreature(Teams[i].Teammate, player->GetNearPosition(3.0f, float(i + 1) * float(M_PI) / 2.0f),
                TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player->GetGUID());
            if (!teammate)
                continue;

            teammate->SetFaction(player->GetFaction());
            teammate->GetMotionMaster()->MoveFollow(player, 3.0f, float(i + 1) * float(M_PI) / 2.0f);
            fight.Teammates[i] = teammate->GetGUID();
        }
    }

    void UpdateFight(Player* player, Fight& fight)
    {
        // A change of area rebuilds the player's phases.
        if (!player->GetPhaseShift().HasPhase(FightPhase))
            PhasingHandler::AddPhase(player, FightPhase, true);

        if (fight.Over)
            return;

        if (!fight.Fighters.empty())
        {
            for (ObjectGuid const& guid : fight.Fighters)
                if (Creature const* fighter = ObjectAccessor::GetCreature(*at, guid); fighter && fighter->IsAlive())
                    return;

            fight.Fighters.clear();
            fight.UntilNextTeam = TeamPause;
            Team const& beaten = Teams[fight.NextTeam - 1];
            if (Creature* teammate = ObjectAccessor::GetCreature(*at, fight.Teammates[fight.NextTeam - 1]))
            {
                teammate->SetReactState(REACT_PASSIVE);
                teammate->CombatStop(true);
                teammate->GetMotionMaster()->Clear();
                teammate->GetMotionMaster()->MovePoint(0, ExitPosition);
                teammate->DespawnOrUnsummon(8s);
            }
            player->KilledMonsterCredit(beaten.FleeCredit);

            if (fight.NextTeam == Teams.size())
                Announce(player, fight);
            return;
        }

        // The last team could not be sent.
        if (fight.NextTeam == Teams.size())
        {
            Announce(player, fight);
            return;
        }

        fight.UntilNextTeam -= CheckInterval;
        if (fight.UntilNextTeam > 0s)
            return;

        SendTeam(player, fight);
    }

    void SendTeam(Player* player, Fight& fight)
    {
        std::array<uint32, 4> fighters = Teams[fight.NextTeam].Fighters;
        Trinity::Containers::RandomShuffle(fighters);
        for (std::size_t i = 0; i < FighterPositions.size(); ++i)
        {
            TempSummon* fighter = player->SummonCreature(fighters[i], FighterPositions[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s, 0, 0, player->GetGUID());
            if (!fighter)
                continue;

            fight.Fighters.push_back(fighter->GetGUID());
            if (CreatureAI* ai = fighter->AI())
                ai->AttackStart(player);

            for (ObjectGuid const& guid : fight.Teammates)
                if (Creature* teammate = ObjectAccessor::GetCreature(*at, guid); teammate && teammate->IsAlive() && !teammate->IsInCombat())
                    if (CreatureAI* ai = teammate->AI())
                        ai->AttackStart(fighter);
        }
        ++fight.NextTeam;
    }

    static void Announce(Player* player, Fight& fight)
    {
        fight.Over = true;
        player->SummonCreature(Creatures::Boletus, AnnouncerPosition, TEMPSUMMON_TIMED_DESPAWN, 20s, 0, 0, player->GetGUID());
    }

    void EndFight(ObjectGuid const& playerGuid, Fight const& fight) const
    {
        if (Player* player = ObjectAccessor::GetPlayer(*at, playerGuid))
            if (player->GetPhaseShift().HasPhase(FightPhase))
                PhasingHandler::RemovePhase(player, FightPhase, true);

        auto const despawn = [this](ObjectGuid const& guid)
        {
            if (Creature* creature = ObjectAccessor::GetCreature(*at, guid))
                creature->DespawnOrUnsummon();
        };
        for (ObjectGuid const& guid : fight.Fighters)
            despawn(guid);
        for (std::size_t i = fight.Fighters.empty() ? fight.NextTeam : fight.NextTeam - 1; i < fight.Teammates.size(); ++i)
            despawn(fight.Teammates[i]);
    }

    std::unordered_map<ObjectGuid, Fight> _fights;
    Milliseconds _untilCheck = 0s;
};
}

void AddSC_harandar_grudge_pit()
{
    using namespace Scripts::QuelThalas::Harandar::GrudgePit;

    RegisterAreaTriggerAI(at_harandar_grudge_pit);
}
