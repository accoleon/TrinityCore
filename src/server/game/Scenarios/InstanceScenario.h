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

#ifndef InstanceScenario_h__
#define InstanceScenario_h__

#include "Scenario.h"
#include <unordered_map>

class InstanceMap;

class TC_GAME_API InstanceScenario : public Scenario
{
    public:
        InstanceScenario(InstanceMap* map, ScenarioData const* scenarioData);

        void LoadInstanceData();

        void CompleteScenario() override;

        // the current step's progress bar (a ProgressBar criteria tree, the Enemy Forces of a challenge scenario):
        // the weighted kills so far, the amount it needs and the weight of each creature id it counts
        bool GetProgressBar(uint64& progress, uint64& required, std::unordered_map<uint32, uint32>* creatureWeights = nullptr);

    protected:
        std::string GetOwnerInfo() const override;
        void OnCriteriaProgressChanged(Criteria const* criteria, uint64 changeValue, ProgressType progressType, CriteriaProgress const& progress) override;
        void SendPacket(WorldPacket const* data) const override;

    private:
        InstanceMap* _instanceMap;
};

#endif // InstanceScenario_h__
