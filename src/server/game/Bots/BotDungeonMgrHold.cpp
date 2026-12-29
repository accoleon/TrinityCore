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

#include "BotGatherCapacity.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotEncounterBoss.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotPaceOrders.h"
#include "BotPatrolOrders.h"
#include "BotPullApproach.h"
#include "BotPullApproachOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotPullChainOrders.h"
#include "BotPullDensity.h"
#include "BotSteer.h"
#include "BotTravelMgr.h"
#include "BotWakeGate.h"
#include "BotWayRules.h"
#include "TemporarySummon.h"

namespace
{
    /// How far from the landing point the entry settle *looks* for a creature
    /// that would aggro it (`Creature::GetAttackDistance` clamps every aggro
    /// radius at 45 yd, so a scan this wide cannot miss the one that matters).
    /// The scan is a diagnostic, not a gate: what it finds is a fact about the
    /// instance's entrance coordinate (point), which no behaviour can
    /// fix - the run says so instead of pretending the settle keeps a party out
    /// of a fight it never had a choice about.
    constexpr float BOT_DUNGEON_ENTRY_POCKET_YARDS = 45.0f;
}


void BotDungeonMgr::LogEntryPocket(Player* bot, Run const& run) const
{
    struct PocketCheck
    {
        Player* Bot;
        float X;
        float Y;
        float Z;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature))
                return false;

            // The creature's *own* aggro radius (`Creature::GetAttackDistance`,
            // the same number `CanStartAttack` compares against, clamped by the
            // core at 45 yd): this is the range in which the party cannot avoid
            // being seen, whatever they do.
            return creature->GetDistance(X, Y, Z) <= creature->GetAttackDistance(Bot);
        }
    } check{ bot, run.EntranceX, run.EntranceY, run.EntranceZ };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(run.EntranceX, run.EntranceY, bot->GetMap(), searcher, BOT_DUNGEON_ENTRY_POCKET_YARDS);

    if (found.empty())
    {
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
            .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", 0).Str("aggro_names", std::string()).Emit();
        return;
    }

    std::string names;
    for (Unit* unit : found)
        names += Trinity::StringFormat("{}{} (entry {})", names.empty() ? "" : ", ", unit->GetName(), unit->GetEntry());

    RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
        .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", found.size()).Str("aggro_names", names).Emit();
}
