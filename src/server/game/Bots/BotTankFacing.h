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

#ifndef TRINITYCORE_BOT_TANK_FACING_H
#define TRINITYCORE_BOT_TANK_FACING_H

#include "BotPackShape.h"
#include "ConeReach.h"
#include <cmath>
#include <vector>

/// A tank's facing toward its pack as a free function of bearings (radians, absolute): a player dodges, parries and
/// blocks only an attacker inside its front half (`Unit::RollMeleeOutcomeAgainst`, `HasInArc(pi)`), so the tank turns as
/// far as its swing arc lets it toward the attackers in melee reach that stand outside that half. BotAIFacing.cpp calls
/// it; tests/game/BotTankFacing.cpp checks it offline.
namespace BotTankFacing
{
    /// \a a - \a b folded into (-pi, pi].
    inline float AngleDiff(float a, float b)
    {
        constexpr float Pi = 3.14159265358979323846f;
        float d = a - b;
        if (!(std::fabs(d) < 2.0f * Pi))    // less than a turn is its own remainder
            d = std::fmod(d, 2.0f * Pi);
        if (d <= -Pi)
            d += 2.0f * Pi;
        else if (d > Pi)
            d -= 2.0f * Pi;
        return d;
    }

    /// How many of \a attackers lie inside the front half of facing \a orientation.
    inline unsigned InFront(float orientation, std::vector<float> const& attackers)
    {
        constexpr float HalfPi = 1.57079632679489661923f;
        unsigned count = 0;
        for (float const bearing : attackers)
            if (std::fabs(AngleDiff(bearing, orientation)) < HalfPi)
                ++count;
        return count;
    }

    /// The facing within \a maxOffset of \a targetBearing (the swing arc the target must stay in, less a margin) that puts
    /// the most of \a attackers in front, the one nearest the target's bearing among equals; \a targetBearing itself when
    /// no turn puts more in front. Offsets are tried in steps of \a step.
    inline float PackFacing(float targetBearing, std::vector<float> const& attackers, float maxOffset, float step = 0.0436f)
    {
        unsigned best = InFront(targetBearing, attackers);
        float bestOffset = 0.0f;
        if (best == attackers.size() || step <= 0.0f)
            return targetBearing;
        for (float magnitude = step; magnitude <= maxOffset + 1e-4f; magnitude += step)
            for (float const sign : { 1.0f, -1.0f })
            {
                unsigned const count = InFront(targetBearing + sign * magnitude, attackers);
                if (count > best)
                {
                    best = count;
                    bestOffset = sign * magnitude;
                }
            }
        return targetBearing + bestOffset;
    }

    /// Whether the tank turns from a target it strikes for the party's sake to its pack: with the target in its swing arc most of the \a attackers
    /// that reach it are behind it (\a front in front of it), where it neither dodges nor parries.
    constexpr bool TurnsFromTarget(unsigned front, unsigned attackers) { return front * 2 < attackers; }
}

/// A cone or line ability's facing toward a pack, as a free function of the enemies' bearings and distances: the facing that
/// strikes the most of them, the target kept inside the shape. BotAIFacing.cpp calls it before a bot's cone or line cast.
namespace BotConeFacing
{
    struct Enemy
    {
        float Bearing = 0.0f;   // absolute, radians
        float Dist = 0.0f;      // 2D centre distance from the caster
        float Reach = 0.0f;     // the enemy's combat reach
    };

    /// Whether \a enemy is struck faced at \a facing: its body inside the cone's half angle \a halfCone (`ConeReach`), or with \a lineWidth above 0
    /// inside the front half and within \a lineWidth plus its reach of the line (`Position::HasInLine`). An enemy whose body
    /// overlaps the caster's is struck whatever its bearing (`WorldObjectSpellConeTargetCheck`).
    inline bool Hit(float facing, Enemy const& enemy, float halfCone, float lineWidth)
    {
        constexpr float HalfPi = 1.57079632679489661923f;
        float const off = std::fabs(BotTankFacing::AngleDiff(enemy.Bearing, facing));
        if (lineWidth > 0.0f)
            return off < HalfPi && std::fabs(std::sin(off)) * enemy.Dist < lineWidth + enemy.Reach;
        return off <= halfCone + ConeReach::HalfAngle(enemy.Dist, enemy.Reach) || enemy.Dist <= enemy.Reach;
    }

    inline unsigned Count(float facing, std::vector<Enemy> const& enemies, float halfCone, float lineWidth)
    {
        unsigned count = 0;
        for (Enemy const& enemy : enemies)
            if (Hit(facing, enemy, halfCone, lineWidth))
                ++count;
        return count;
    }

    /// The facing within \a maxOffset of \a centre that strikes the most of \a enemies, the one nearest \a centre among
    /// equals; \a centre itself when no turn strikes more. \a best receives the count struck there.
    inline float BestFacing(float centre, std::vector<Enemy> const& enemies, float halfCone, float lineWidth, float maxOffset,
        unsigned& best, float step = 0.0436f)
    {
        best = Count(centre, enemies, halfCone, lineWidth);
        float bestOffset = 0.0f;
        if (best == enemies.size() || step <= 0.0f)
            return centre;
        for (float magnitude = step; magnitude <= maxOffset + 1e-4f; magnitude += step)
            for (float const sign : { 1.0f, -1.0f })
            {
                unsigned const count = Count(centre + sign * magnitude, enemies, halfCone, lineWidth);
                if (count > best)
                {
                    best = count;
                    bestOffset = sign * magnitude;
                }
            }
        return centre + bestOffset;
    }
}

/// A bot's facing toward a pack scored over every cone and line ability it strikes with and, for a tank, its front half: each
/// shape adds its weight per enemy it strikes at the facing (`BotConeFacing::Hit` inside the shape's radius plus the
/// enemy's reach), and each attacker in melee reach inside the front half adds \a frontWeight (a player dodges, parries
/// and blocks only those: `Unit::RollMeleeOutcomeAgainst`, `HasInArc(pi)`). BotAIFacing.cpp holds a melee bot's facing on
/// it between casts, turns a bot before its cone or line cast with it, and scores the tank's step spots with it.
namespace BotPackFacing
{
    struct Enemy
    {
        float Bearing = 0.0f;   // absolute, radians
        float Dist = 0.0f;      // 2D centre distance
        float Reach = 0.0f;     // the enemy's combat reach
        bool Melee = false;     // an attacker of the bot in melee reach
    };

    inline unsigned Struck(float facing, std::vector<Enemy> const& enemies, Shape const& shape)
    {
        unsigned count = 0;
        for (Enemy const& enemy : enemies)
            if (enemy.Dist <= shape.Radius + enemy.Reach
                && BotConeFacing::Hit(facing, { enemy.Bearing, enemy.Dist, enemy.Reach }, shape.HalfCone, shape.LineWidth))
                ++count;
        return count;
    }

    inline unsigned MeleeInFront(float facing, std::vector<Enemy> const& enemies)
    {
        constexpr float HalfPi = 1.57079632679489661923f;
        unsigned count = 0;
        for (Enemy const& enemy : enemies)
            if (enemy.Melee && std::fabs(BotTankFacing::AngleDiff(enemy.Bearing, facing)) < HalfPi)
                ++count;
        return count;
    }

    /// The scores of the facings toward one pack: what does not depend on the facing is worked out once.
    class Scorer
    {
    public:
        Scorer(std::vector<Enemy> const& enemies, std::vector<Shape> const& shapes, float frontWeight)
            : _enemies(enemies), _shapes(shapes), _frontWeight(frontWeight), _off(enemies.size())
        {
            _within.reserve(enemies.size() * shapes.size());
            // How wide an enemy lies is the same for every shape.
            for (std::size_t i = 0; i < enemies.size(); ++i)
                _off[i] = std::any_of(shapes.begin(), shapes.end(), [&](Shape const& shape) { return shape.LineWidth <= 0.0f && enemies[i].Dist <= shape.Radius + enemies[i].Reach; })
                    ? ConeReach::HalfAngle(enemies[i].Dist, enemies[i].Reach) : 0.0f;
            for (Shape const& shape : shapes)
                for (std::size_t i = 0; i < enemies.size(); ++i)
                    _within.push_back(enemies[i].Dist > shape.Radius + enemies[i].Reach ? Never
                        : shape.LineWidth <= 0.0f && enemies[i].Dist <= enemies[i].Reach ? Always
                        : shape.HalfCone + _off[i]);
        }

        float At(float facing)
        {
            constexpr float HalfPi = 1.57079632679489661923f;
            unsigned front = 0;
            for (std::size_t i = 0; i < _enemies.size(); ++i)
            {
                _off[i] = std::fabs(BotTankFacing::AngleDiff(_enemies[i].Bearing, facing));
                front += _enemies[i].Melee && _off[i] < HalfPi ? 1 : 0;
            }
            float score = _frontWeight * float(front);
            float const* within = _within.data();
            for (Shape const& shape : _shapes)
            {
                unsigned struck = 0;
                for (std::size_t i = 0; i < _enemies.size(); ++i, ++within)
                    struck += shape.LineWidth > 0.0f
                        ? (*within != Never && _off[i] < HalfPi && std::fabs(std::sin(_off[i])) * _enemies[i].Dist < shape.LineWidth + _enemies[i].Reach ? 1 : 0)
                        : (_off[i] <= *within ? 1 : 0);
                score += shape.Weight * float(struck);
            }
            return score;
        }

    private:
        static constexpr float Never = -1.0f;
        static constexpr float Always = 100.0f;     // more than any angle

        std::vector<Enemy> const& _enemies;
        std::vector<Shape> const& _shapes;
        float _frontWeight;
        std::vector<float> _within;                 // per shape and enemy: how far off its bearing a facing still strikes it
        std::vector<float> _off;                    // per enemy: how far the facing asked about is off its bearing
    };

    inline float Score(float facing, std::vector<Enemy> const& enemies, std::vector<Shape> const& shapes, float frontWeight)
    {
        return Scorer(enemies, shapes, frontWeight).At(facing);
    }

    /// What no facing scores more than: every shape strikes each enemy it reaches, every attacker in melee reach is in front.
    inline float Highest(std::vector<Enemy> const& enemies, std::vector<Shape> const& shapes, float frontWeight)
    {
        unsigned melee = 0;
        for (Enemy const& enemy : enemies)
            melee += enemy.Melee ? 1 : 0;
        float score = frontWeight * float(melee);
        for (Shape const& shape : shapes)
        {
            unsigned reached = 0;
            for (Enemy const& enemy : enemies)
                reached += enemy.Dist <= shape.Radius + enemy.Reach ? 1 : 0;
            score += shape.Weight * float(reached);
        }
        return score;
    }

    /// The best-scoring facing within \a maxOffset of \a centre, in steps of \a step; among equal scores the one nearest
    /// \a current, so a held facing does not wander. \a best receives its score.
    /// \a scorer: the pack's own, \a highest: `Highest` of the same pack.
    inline float Best(float centre, float maxOffset, float current, Scorer& scorer, float highest, float& best, float step = 0.0436f)
    {
        float bestFacing = centre;
        best = -1.0f;
        float bestOff = 0.0f;
        int const steps = step > 0.0f ? int(maxOffset / step + 1e-4f) : 0;
        for (int i = -steps; i <= steps; ++i)
        {
            float const facing = centre + float(i) * step;
            float const off = std::fabs(BotTankFacing::AngleDiff(facing, current));
            // No score beats the best one any more, and this facing is no nearer.
            if (highest <= best + 1e-4f && off >= bestOff)
                continue;
            float const score = scorer.At(facing);
            if (score > best + 1e-4f || (std::fabs(score - best) <= 1e-4f && off < bestOff))
            {
                best = score;
                bestFacing = facing;
                bestOff = off;
            }
        }
        return bestFacing;
    }

    inline float Best(float centre, float maxOffset, float current, std::vector<Enemy> const& enemies,
        std::vector<Shape> const& shapes, float frontWeight, float& best, float step = 0.0436f)
    {
        Scorer scorer(enemies, shapes, frontWeight);
        return Best(centre, maxOffset, current, scorer, Highest(enemies, shapes, frontWeight), best, step);
    }
}

#endif // TRINITYCORE_BOT_TANK_FACING_H
