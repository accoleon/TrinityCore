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

#ifndef TRINITYCORE_TRIANGLE_TREE_H
#define TRINITYCORE_TRIANGLE_TREE_H

#include "BoundingIntervalHierarchy.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <vector>

#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#define TRINITY_TRIANGLE_TREE_SSE2
#endif

/// The BIH of a mesh with nodes of four boxes over its triangles, which a ray tests together. A node takes one cache line: the sides of its
/// boxes are steps of the mesh's own box. They have a margin for rounding, so a ray is handed every triangle it meets.
class TriangleTree : public BIH
{
public:
    /// The nodes over the objects of the BIH; \a boundsOf gives the box of one.
    template <typename BoundsOf>
    void BuildNodes(BoundsOf&& boundsOf)
    {
        _nodes.clear();
        if (objects.empty() || bounds.low().x > bounds.high().x)
            return;

        /// A node of the BIH, or some of the objects of one of its leaves.
        struct Part
        {
            uint32 At = 0;
            uint32 First = 0;
            uint32 Count = 0;   // 0 for a node
            G3D::AABox Box;
        };

        auto const axisOf = [this](uint32 at) { return tree[at] >> 30; };
        auto const below = [this](uint32 at) { return tree[at] & ~(7u << 29); };
        auto const add = [&](uint32 at, std::vector<Part>& parts)
        {
            // Past the nodes that only cut empty space off.
            while (axisOf(at) < 3 && (tree[at] & (1u << 29)))
                at = below(at);
            Part part{ .At = at };
            if (axisOf(at) == 3)
            {
                part.First = below(at);
                part.Count = tree[at + 1];
                if (!part.Count)
                    return;
            }
            parts.push_back(part);
        };

        // The parts of all nodes, those of one node side by side; a node comes after the one that holds it.
        std::vector<std::vector<Part>> held;
        std::vector<Part> wholes;
        add(0, wholes);
        for (uint32 at = 0; at < wholes.size(); ++at)
        {
            std::vector<Part> parts = { wholes[at] };
            while (parts.size() < 4)
            {
                // Nodes of the BIH open before a leaf's objects are parted, the first of them first.
                auto open = std::find_if(parts.begin(), parts.end(), [](Part const& part) { return !part.Count; });
                if (open == parts.end())
                    open = std::find_if(parts.begin(), parts.end(), [](Part const& part) { return part.Count > LEAF_OBJECTS; });
                if (open == parts.end())
                    break;

                Part const whole = *open;
                parts.erase(open);
                if (whole.Count)
                {
                    uint32 const half = whole.Count / 2;
                    parts.push_back({ .First = whole.First, .Count = half });
                    parts.push_back({ .First = whole.First + half, .Count = whole.Count - half });
                }
                else
                {
                    // A node with one half has the other's plane outside itself and no node there.
                    if (std::isfinite(std::bit_cast<float>(tree[whole.At + 1])))
                        add(below(whole.At), parts);
                    if (std::isfinite(std::bit_cast<float>(tree[whole.At + 2])))
                        add(below(whole.At) + 3, parts);
                }
            }

            Node& node = _nodes.emplace_back();
            node.Child.fill(0);
            for (uint32 child = 0; child < parts.size(); ++child)
            {
                Part const& part = parts[child];
                if (part.Count && part.Count <= LEAF_OBJECTS)
                    node.Child[child] = LEAF | ((part.Count - 1) << COUNT_SHIFT) | part.First;
                else
                {
                    node.Child[child] = uint32(wholes.size());
                    wholes.push_back(part);
                }
            }
            held.push_back(std::move(parts));
        }

        G3D::Vector3 const extent = bounds.extent() + G3D::Vector3(2.0f * MARGIN, 2.0f * MARGIN, 2.0f * MARGIN);
        _base = bounds.low() - G3D::Vector3(MARGIN, MARGIN, MARGIN);
        for (uint32 axis = 0; axis < 3; ++axis)
            _steps[axis] = float(LAST_STEP - 2) / extent[axis];

        // From the last node to the first: the boxes of a node's children are known before its own.
        std::vector<G3D::AABox> boxes(_nodes.size(), G3D::AABox::empty());
        for (uint32 at = uint32(_nodes.size()); at-- > 0;)
        {
            Node& node = _nodes[at];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                // A place without a child has its sides the wrong way round: no ray is in it.
                node.Sides[axis * 2].fill(LAST_STEP);
                node.Sides[axis * 2 + 1].fill(0);
            }
            for (uint32 child = 0; child < held[at].size(); ++child)
            {
                G3D::AABox box = G3D::AABox::empty();
                if (node.Child[child] & LEAF)
                {
                    for (uint32 object = 0; object < held[at][child].Count; ++object)
                        box.merge(boundsOf(objects[held[at][child].First + object]));
                }
                else
                    box = boxes[node.Child[child]];
                boxes[at].merge(box);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    node.Sides[axis * 2][child] = StepOf(box.low()[axis] - MARGIN, axis, false);
                    node.Sides[axis * 2 + 1][child] = StepOf(box.high()[axis] + MARGIN, axis, true);
                }
            }
        }
        _nodes.shrink_to_fit();
    }

    /// Hands \a callback the triangles near \a ray up to \a maxDist, which the callback shortens at a hit; as `BIH::intersectRay`, in
    /// another order.
    template <typename RayCallback>
    void IntersectNodes(G3D::Ray const& ray, RayCallback& callback, float& maxDist, bool stopAtFirst) const
    {
        if (_nodes.empty())
            return;

        std::array<float, 3> origin;
        std::array<float, 3> inverse;
        std::array<uint32, 3> nearSide;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            origin[axis] = (ray.origin()[axis] - _base[axis]) * _steps[axis];
            // Bounded, so that a direction along another axis gives a large distance and never none.
            float const along = ray.direction()[axis];
            inverse[axis] = (std::fabs(along) > SMALLEST_PART ? 1.0f / along : std::copysign(1.0f / SMALLEST_PART, along)) / _steps[axis];
            nearSide[axis] = axis * 2 + (inverse[axis] < 0.0f ? 1 : 0);
        }

        std::array<Waiting, MAX_WAITING> stack;
        std::size_t waiting = 0;
        uint32 at = 0;
        while (true)
        {
            Node const& node = _nodes[at];
            alignas(16) std::array<float, 4> enters;
            for (uint32 crossed = CrossedBy(node, origin, inverse, nearSide, maxDist, enters); crossed; crossed &= crossed - 1)
            {
                uint32 const child = uint32(std::countr_zero(crossed));
                uint32 const held = node.Child[child];
                if (!(held & LEAF))
                {
                    stack[waiting++] = { held, enters[child] };
                    continue;
                }

                uint32 const* object = &objects[held & FIRST_MASK];
                for (uint32 const* const end = object + ((held & ~LEAF) >> COUNT_SHIFT) + 1; object != end; ++object)
                    if (callback(ray, *object, maxDist, stopAtFirst) && stopAtFirst)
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

private:
    static constexpr uint32 LEAF = 1u << 31;
    static constexpr uint32 COUNT_SHIFT = 29;
    static constexpr uint32 FIRST_MASK = (1u << COUNT_SHIFT) - 1;
    static constexpr uint32 LEAF_OBJECTS = 3;
    static constexpr uint16 LAST_STEP = 65535;
    static constexpr float SMALLEST_PART = 1e-12f;
    static constexpr float MARGIN = 0.01f;      // in the model's own scale
    // A node taken from the stack puts four on it at the most, and a node lies at the most one deeper than its BIH's.
    static constexpr std::size_t MAX_WAITING = 3 * (MAX_STACK_SIZE + 1) + 4;

    struct alignas(64) Node
    {
        std::array<std::array<uint16, 4>, 6> Sides; // low x, high x, low y, high y, low z, high z of the four boxes, in steps from `_base`
        std::array<uint32, 4> Child;                // the child's node, or with LEAF its objects: their number less one, the first
    };

    struct Waiting
    {
        uint32 Node;
        float Enters;
    };

    uint16 StepOf(float at, uint32 axis, bool up) const
    {
        float const step = (at - _base[axis]) * _steps[axis];
        return uint16(std::clamp(up ? std::ceil(step) + 1.0f : std::floor(step) - 1.0f, 0.0f, float(LAST_STEP)));
    }

    /// The boxes of \a node the ray is in between its origin and \a maxDist, one bit each, and where it \a enters them.
    static uint32 CrossedBy(Node const& node, std::array<float, 3> const& origin, std::array<float, 3> const& inverse, std::array<uint32, 3> const& nearSide, float maxDist,
        std::array<float, 4>& enters)
    {
#ifdef TRINITY_TRIANGLE_TREE_SSE2
        auto const reaches = [&](uint32 axis, uint32 side)
        {
            __m128i const steps = _mm_loadl_epi64(reinterpret_cast<__m128i const*>(node.Sides[side].data()));
            __m128 const at = _mm_cvtepi32_ps(_mm_unpacklo_epi16(steps, _mm_setzero_si128()));
            return _mm_mul_ps(_mm_sub_ps(at, _mm_set1_ps(origin[axis])), _mm_set1_ps(inverse[axis]));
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
                from = std::max(from, (float(node.Sides[nearSide[axis]][child]) - origin[axis]) * inverse[axis]);
                to = std::min(to, (float(node.Sides[nearSide[axis] ^ 1][child]) - origin[axis]) * inverse[axis]);
            }
            enters[child] = from;
            crossed |= uint32(from <= to) << child;
        }
        return crossed;
#endif
    }

    std::vector<Node> _nodes;
    G3D::Vector3 _base;     // the low corner of the mesh's box, and how many steps a yard has along each axis
    G3D::Vector3 _steps;
};

#endif
