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

#include "tc_catch2.h"

#include "DetourAlloc.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include <cstring>
#include <vector>

namespace
{
    constexpr float TILE_SIZE = 12.0f;

    // A tile of one column of `rows` rectangles across its whole width, with portals to its x neighbours.
    dtTileRef AddColumn(dtNavMesh& mesh, int tileX, int rows)
    {
        constexpr int NVP = 6;
        constexpr float CELL = 1.0f;
        std::vector<unsigned short> verts, polys, flags(rows, 1);
        std::vector<unsigned char> areas(rows, 0);
        unsigned short const width = static_cast<unsigned short>(TILE_SIZE);
        for (int z = 0; z <= rows; ++z)
            for (unsigned short x : { static_cast<unsigned short>(0), width })
                verts.insert(verts.end(), { x, 0, static_cast<unsigned short>(z * width / rows) });
        for (int z = 0; z < rows; ++z)
        {
            unsigned short const a = static_cast<unsigned short>(z * 2);
            unsigned short const vertices[NVP] = { a, static_cast<unsigned short>(a + 2), static_cast<unsigned short>(a + 3), static_cast<unsigned short>(a + 1), 0xffff, 0xffff };
            // edge 0 is the x- border, edge 2 the x+ border; 0x8000 | dir marks a portal
            unsigned short const neighbours[NVP] = { 0x8000, z + 1 < rows ? static_cast<unsigned short>(z + 1) : static_cast<unsigned short>(0x800f),
                0x8002, z ? static_cast<unsigned short>(z - 1) : static_cast<unsigned short>(0x800f), 0xffff, 0xffff };
            polys.insert(polys.end(), vertices, vertices + NVP);
            polys.insert(polys.end(), neighbours, neighbours + NVP);
        }

        dtNavMeshCreateParams params;
        std::memset(&params, 0, sizeof(params));
        params.verts = verts.data();
        params.vertCount = static_cast<int>(verts.size() / 3);
        params.polys = polys.data();
        params.polyFlags = flags.data();
        params.polyAreas = areas.data();
        params.polyCount = rows;
        params.nvp = NVP;
        params.tileX = tileX;
        params.bmin[0] = tileX * TILE_SIZE;
        params.bmax[0] = (tileX + 1) * TILE_SIZE;
        params.bmax[1] = 1.0f;
        params.bmax[2] = TILE_SIZE;
        params.walkableClimb = 1.0f;
        params.walkableHeight = 2.0f;
        params.cs = CELL;
        params.ch = CELL;
        unsigned char* data = nullptr;
        int size = 0;
        REQUIRE(dtCreateNavMeshData(&params, &data, &size));
        dtTileRef ref = 0;
        REQUIRE(dtStatusSucceed(mesh.addTile(data, size, DT_TILE_FREE_DATA, 0, &ref)));
        return ref;
    }

    // The polygon indices of the neighbour tile each polygon of `ref` links to, in link order.
    std::vector<std::vector<unsigned int>> ExternalLinks(dtNavMesh const& mesh, dtTileRef ref)
    {
        dtMeshTile const* tile = mesh.getTileByRef(ref);
        std::vector<std::vector<unsigned int>> links(tile->header->polyCount);
        for (int i = 0; i < tile->header->polyCount; ++i)
            for (unsigned int l = tile->polys[i].firstLink; l != DT_NULL_LINK; l = tile->links[l].next)
                if (tile->links[l].side != 0xff)
                    links[i].push_back(mesh.decodePolyIdPoly(tile->links[l].ref));
        return links;
    }
}

TEST_CASE("Neighbouring navmesh tiles link every touching border polygon", "[DetourTileLinks]")
{
    dtNavMesh mesh;
    dtNavMeshParams params{};
    params.tileWidth = TILE_SIZE;
    params.tileHeight = TILE_SIZE;
    params.maxTiles = 4;
    params.maxPolys = 64;
    REQUIRE(dtStatusSucceed(mesh.init(&params)));

    dtTileRef const left = AddColumn(mesh, 0, 2);
    CHECK((ExternalLinks(mesh, left) == std::vector<std::vector<unsigned int>>{ {}, {} }));

    // two rectangles of 6 against four of 3; a link is pushed to the front, so the later polygon comes first
    dtTileRef const right = AddColumn(mesh, 1, 4);
    CHECK((ExternalLinks(mesh, right) == std::vector<std::vector<unsigned int>>{ { 0 }, { 0 }, { 1 }, { 1 } }));
    CHECK((ExternalLinks(mesh, left) == std::vector<std::vector<unsigned int>>{ { 1, 0 }, { 3, 2 } }));

    REQUIRE(dtStatusSucceed(mesh.removeTile(right, nullptr, nullptr)));
    CHECK((ExternalLinks(mesh, left) == std::vector<std::vector<unsigned int>>{ {}, {} }));
}
