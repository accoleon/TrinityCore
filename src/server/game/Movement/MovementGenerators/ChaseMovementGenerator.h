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

#ifndef TRINITY_CHASEMOVEMENTGENERATOR_H
#define TRINITY_CHASEMOVEMENTGENERATOR_H

#include "AbstractFollower.h"
#include "MovementDefines.h"
#include "MovementGenerator.h"
#include "Optional.h"
#include "Position.h"
#include "Timer.h"

class Creature;
class PathGenerator;
class Unit;

class ChaseMovementGenerator : public MovementGenerator, public AbstractFollower
{
    public:
        explicit ChaseMovementGenerator(Unit* target, Optional<ChaseRange> range = {}, Optional<ChaseAngle> angle = {});
        ~ChaseMovementGenerator();

        bool Initialize(Unit*) override;
        bool Reset(Unit*) override;
        bool Update(Unit*, uint32) override;
        void Deactivate(Unit*) override;
        void Finalize(Unit*, bool, bool) override;
        MovementGeneratorType GetMovementGeneratorType() const override { return CHASE_MOTION_TYPE; }

        void UnitSpeedChanged() override { _lastTargetPosition.reset(); }

        // the band and bearing this chase holds (a bot's facing hold re-installs the chase it replaced)
        Optional<ChaseRange> const& GetRange() const { return _range; }
        Optional<ChaseAngle> const& GetAngle() const { return _angle; }

    private:
        static constexpr uint32 RANGE_CHECK_INTERVAL = 100; // time (ms) until we attempt to recalculate

        Optional<ChaseRange> const _range;
        Optional<ChaseAngle> const _angle;

        std::unique_ptr<PathGenerator> _path;
        Optional<Position> _lastTargetPosition;
        TimeTracker _rangeCheckTimer;
        bool _movingTowards = true;
        bool _mutualChase = true;

        // A creature whose path ends short of its victim (PATHFIND_INCOMPLETE, or cut before a closed door) and
        // that stands out of attack reach without closing in for SHORT_PATH_STALL_MS is set cannot-reach, so the
        // CREATURE_NOPATH_EVADE_TIME evade resets it as it does a NOPATH chase.
        static constexpr uint32 SHORT_PATH_STALL_MS = 5000;
        static constexpr float SHORT_PATH_PROGRESS_YD = 1.0f;
        bool _shortPath = false;
        uint32 _shortPathType = 0;
        uint64 _shortDoorSpawn = 0;
        uint32 _shortStallMs = 0;
        float _shortBestDist = 0.0f;
        bool _shortReported = false;
        void ResetShortPath(float dist);

        // Creatures on one victim step apart (CreatureMeleePlace): the time to the next look for one beside this one.
        TimeTracker _placeTimer;
        void StepApart(Creature* owner, Unit* target, uint32 diff);
};

#endif
