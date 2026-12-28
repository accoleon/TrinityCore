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

#include "WideBoundsTree.h"
#include <limits>

void WideBoundsTree::Build(BIH const& tree)
{
    /// A node of the BIH, or some of the objects of one of its leaves.
    struct Part
    {
        uint32 At = 0;
        AABound Box;
        uint32 First = 0;
        uint32 Count = 0;   // 0 for a node
    };

    _nodes.clear();
    _parents.clear();
    _places.assign(tree.objects.size(), NOWHERE);

    auto const axisOf = [&tree](uint32 at) { return tree.tree[at] >> 30; };
    auto const below = [&tree](uint32 at) { return tree.tree[at] & ~(7u << 29); };
    auto const plane = [&tree](uint32 at) { return std::bit_cast<float>(tree.tree[at]); };
    // The part itself, past the nodes that only cut empty space off, and a leaf as its objects. A node with one half has the other's
    // plane outside itself and no node there.
    auto const add = [&](Part part, std::vector<Part>& parts)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
            if (part.Box.lo[axis] > part.Box.hi[axis])
                return;
        while (axisOf(part.At) < 3 && (tree.tree[part.At] & (1u << 29)))
        {
            uint32 const axis = axisOf(part.At);
            part.Box.lo[axis] = std::max(part.Box.lo[axis], plane(part.At + 1));
            part.Box.hi[axis] = std::min(part.Box.hi[axis], plane(part.At + 2));
            part.At = below(part.At);
        }
        if (axisOf(part.At) == 3)
        {
            part.First = below(part.At);
            part.Count = tree.tree[part.At + 1];
            if (!part.Count)
                return;
        }
        parts.push_back(part);
    };
    auto const area = [](Part const& part)
    {
        G3D::Vector3 const size = part.Box.hi - part.Box.lo;
        return size.x * size.y + size.y * size.z + size.z * size.x;
    };

    std::vector<Part> wholes;   // what each node holds, in the order of the nodes
    add({ .At = 0, .Box = { tree.bounds.low(), tree.bounds.high() } }, wholes);
    if (!wholes.empty())
        _parents.push_back(NOWHERE);

    std::vector<Part> parts;    // of one node, kept for its memory
    for (uint32 at = 0; at < wholes.size(); ++at)
    {
        parts.assign(1, wholes[at]);
        while (parts.size() < 4)
        {
            // The largest part of more than one object gives its two halves.
            std::vector<Part>::iterator largest = parts.end();
            for (std::vector<Part>::iterator part = parts.begin(); part != parts.end(); ++part)
                if (part->Count != 1 && (largest == parts.end() || area(*part) > area(*largest)))
                    largest = part;
            if (largest == parts.end())
                break;

            Part const whole = *largest;
            parts.erase(largest);
            Part left = whole, right = whole;
            if (whole.Count)
            {
                left.Count = whole.Count / 2;
                right.First += left.Count;
                right.Count -= left.Count;
                parts.push_back(left);
                parts.push_back(right);
            }
            else
            {
                uint32 const axis = axisOf(whole.At);
                left.At = below(whole.At);
                left.Box.hi[axis] = std::min(left.Box.hi[axis], plane(whole.At + 1));
                right.At = below(whole.At) + 3;
                right.Box.lo[axis] = std::max(right.Box.lo[axis], plane(whole.At + 2));
                add(left, parts);
                add(right, parts);
            }
        }

        // No child has a box before an object under it is placed.
        Node& node = _nodes.emplace_back();
        node.Child.fill(OBJECT);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            node.Sides[axis * 2].fill(std::numeric_limits<float>::max());
            node.Sides[axis * 2 + 1].fill(std::numeric_limits<float>::lowest());
        }

        for (uint32 child = 0; child < parts.size(); ++child)
        {
            if (parts[child].Count == 1)
            {
                uint32 const object = tree.objects[parts[child].First];
                node.Child[child] = object | OBJECT;
                _places[object] = at * 4 + child;
            }
            else
            {
                node.Child[child] = uint32(wholes.size());
                _parents.push_back(at * 4 + child);
                wholes.push_back(parts[child]);
            }
        }
    }
}

void WideBoundsTree::Place(uint32 object, G3D::AABox const& bounds)
{
    for (uint32 place = _places[object]; place != NOWHERE; place = _parents[place / 4])
    {
        Node& node = _nodes[place / 4];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            float& low = node.Sides[axis * 2][place % 4];
            float& high = node.Sides[axis * 2 + 1][place % 4];
            low = std::min(low, bounds.low()[axis] - MARGIN_YD);
            high = std::max(high, bounds.high()[axis] + MARGIN_YD);
        }
    }
}
