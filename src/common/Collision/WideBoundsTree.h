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

#ifndef TRINITYCORE_WIDE_BOUNDS_TREE_H
#define TRINITYCORE_WIDE_BOUNDS_TREE_H

#include "BoundingIntervalHierarchy.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <vector>

#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#define TRINITY_WIDE_BOUNDS_TREE_SSE2
#endif

/// The objects of a BIH under nodes of four boxes, which a question tests together. Each object has a box of its own, given once it is
/// known (`Place`); a node's box holds those of the objects under it. The boxes have a margin for rounding, so a ray or a point is
/// handed every object whose bounds it meets, and none without a box.
class WideBoundsTree
{
public:
    /// The nodes over the objects of \a tree, none of them placed.
    void Build(BIH const& tree);
    /// Gives \a object the box \a bounds. The boxes only grow, so a question of another thread misses no object placed before.
    void Place(uint32 object, G3D::AABox const& bounds);

    /// Hands \a callback the objects near \a ray up to \a maxDist, which the callback shortens at a hit; as `BIH::intersectRay`.
    template <typename RayCallback>
    void IntersectRay(G3D::Ray const& ray, RayCallback& callback, float& maxDist, bool stopAtFirst) const
    {
        if (_nodes.empty())
            return;

        std::array<float, 3> const origin = { ray.origin().x, ray.origin().y, ray.origin().z };
        std::array<float, 3> inverse;
        std::array<uint32, 3> nearSide;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            // Bounded, so that a direction along another axis gives a large distance and never none.
            float const along = ray.direction()[axis];
            inverse[axis] = std::fabs(along) > SMALLEST_PART ? 1.0f / along : std::copysign(1.0f / SMALLEST_PART, along);
            nearSide[axis] = axis * 2 + (inverse[axis] < 0.0f ? 1 : 0);
        }

        std::array<Waiting, MAX_WAITING> stack;
        std::size_t waiting = 0;
        uint32 at = 0;
        while (true)
        {
            Node const& node = _nodes[at];
            alignas(16) std::array<float, 4> enters;
            uint32 crossed = CrossedBy(node, origin, inverse, nearSide, maxDist, enters);
            for (; crossed; crossed &= crossed - 1)
            {
                uint32 const child = uint32(std::countr_zero(crossed));
                if (!(node.Child[child] & OBJECT))
                    stack[waiting++] = { node.Child[child], enters[child] };
                else if (callback(ray, node.Child[child] & ~OBJECT, maxDist, stopAtFirst) && stopAtFirst)
                    return;
            }

            do
            {
                if (!waiting)
                    return;
                --waiting;
            } while (stack[waiting].Enters > maxDist);
            at = stack[waiting].Node;
        }
    }

    /// Hands \a callback the objects whose part of the tree holds \a point; as `BIH::intersectPoint`.
    template <typename PointCallback>
    void IntersectPoint(G3D::Vector3 const& point, PointCallback& callback) const
    {
        if (_nodes.empty())
            return;

        std::array<Waiting, MAX_WAITING> stack;
        std::size_t waiting = 0;
        uint32 at = 0;
        while (true)
        {
            Node const& node = _nodes[at];
            for (uint32 holding = Holding(node, point); holding; holding &= holding - 1)
            {
                uint32 const child = uint32(std::countr_zero(holding));
                if (!(node.Child[child] & OBJECT))
                    stack[waiting++].Node = node.Child[child];
                else
                    callback(point, node.Child[child] & ~OBJECT);
            }

            if (!waiting)
                return;
            at = stack[--waiting].Node;
        }
    }

private:
    static constexpr uint32 OBJECT = 1u << 31;
    static constexpr uint32 NOWHERE = ~0u;
    static constexpr float SMALLEST_PART = 1e-12f;
    static constexpr float MARGIN_YD = 0.02f;
    // A node taken from the stack puts four on it at the most, and a node lies at the most one deeper than its BIH's.
    static constexpr std::size_t MAX_WAITING = 3 * (MAX_STACK_SIZE + 1) + 4;

    struct alignas(16) Node
    {
        std::array<std::array<float, 4>, 6> Sides;  // low x, high x, low y, high y, low z, high z of the four boxes
        std::array<uint32, 4> Child;                // the child's node, or with OBJECT its object
    };

    struct Waiting
    {
        uint32 Node;
        float Enters;
    };

    /// The boxes of \a node the ray is in between its origin and \a maxDist, one bit each, and where it \a enters them.
    static uint32 CrossedBy(Node const& node, std::array<float, 3> const& origin, std::array<float, 3> const& inverse, std::array<uint32, 3> const& nearSide, float maxDist,
        std::array<float, 4>& enters)
    {
#ifdef TRINITY_WIDE_BOUNDS_TREE_SSE2
        auto const reaches = [&](uint32 axis, uint32 side)
        {
            return _mm_mul_ps(_mm_sub_ps(_mm_load_ps(node.Sides[side].data()), _mm_set1_ps(origin[axis])), _mm_set1_ps(inverse[axis]));
        };
        __m128 const from = _mm_max_ps(_mm_max_ps(reaches(0, nearSide[0]), reaches(1, nearSide[1])), _mm_max_ps(reaches(2, nearSide[2]), _mm_setzero_ps()));
        __m128 const to = _mm_min_ps(_mm_min_ps(reaches(0, nearSide[0] ^ 1), reaches(1, nearSide[1] ^ 1)), _mm_min_ps(reaches(2, nearSide[2] ^ 1), _mm_set1_ps(maxDist)));
        _mm_store_ps(enters.data(), from);
        return uint32(_mm_movemask_ps(_mm_cmple_ps(from, to)));
#else
        uint32 crossed = 0;
        for (uint32 child = 0; child < 4; ++child)
        {
            float from = 0.0f, to = maxDist;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                from = std::max(from, (node.Sides[nearSide[axis]][child] - origin[axis]) * inverse[axis]);
                to = std::min(to, (node.Sides[nearSide[axis] ^ 1][child] - origin[axis]) * inverse[axis]);
            }
            enters[child] = from;
            crossed |= uint32(from <= to) << child;
        }
        return crossed;
#endif
    }

    /// The boxes of \a node that hold \a point, one bit each.
    static uint32 Holding(Node const& node, G3D::Vector3 const& point)
    {
#ifdef TRINITY_WIDE_BOUNDS_TREE_SSE2
        auto const inside = [&node](uint32 axis, float at)
        {
            __m128 const all = _mm_set1_ps(at);
            return _mm_and_ps(_mm_cmple_ps(_mm_load_ps(node.Sides[axis * 2].data()), all), _mm_cmple_ps(all, _mm_load_ps(node.Sides[axis * 2 + 1].data())));
        };
        return uint32(_mm_movemask_ps(_mm_and_ps(_mm_and_ps(inside(0, point.x), inside(1, point.y)), inside(2, point.z))));
#else
        uint32 holding = 0;
        for (uint32 child = 0; child < 4; ++child)
        {
            bool inside = true;
            for (uint32 axis = 0; axis < 3; ++axis)
                inside = inside && node.Sides[axis * 2][child] <= point[axis] && point[axis] <= node.Sides[axis * 2 + 1][child];
            holding |= uint32(inside) << child;
        }
        return holding;
#endif
    }

    std::vector<Node> _nodes;
    std::vector<uint32> _parents;   // by node: the place that holds it, node * 4 + child; NOWHERE for the first
    std::vector<uint32> _places;    // by object: its place, NOWHERE for one the BIH holds in no leaf
};

#endif
