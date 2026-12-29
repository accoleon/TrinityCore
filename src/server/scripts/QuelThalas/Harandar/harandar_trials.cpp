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

#include "GameObject.h"
#include "GameObjectAI.h"
#include "Player.h"
#include "ScriptMgr.h"

namespace Scripts::QuelThalas::Harandar::Trials
{
struct VisionstoneTrial
{
    std::string_view StringId;      // of the gameobject spawn
    uint32 CreditCreature;          // the creature of the trial quest's talk objective
};

static constexpr VisionstoneTrial VisionstoneTrials[] =
{
    { .StringId = "VisionstoneFirstTrial", .CreditCreature = 243305 },
    { .StringId = "VisionstoneSecondTrial", .CreditCreature = 243306 },
    { .StringId = "VisionstoneThirdTrial", .CreditCreature = 243307 },
};

// The trials share one visionstone template: the spawn's StringId tells which trial's objective a use credits.
struct go_harandar_visionstone : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        for (VisionstoneTrial const& trial : VisionstoneTrials)
            if (me->HasStringId(trial.StringId))
                player->TalkedToCreature(trial.CreditCreature, me->GetGUID());

        // Skips the default use: the template has no auto close time, so the door would stay open for every other player.
        return true;
    }
};
}

void AddSC_harandar_trials()
{
    using namespace Scripts::QuelThalas::Harandar::Trials;

    RegisterGameObjectAI(go_harandar_visionstone);
}
