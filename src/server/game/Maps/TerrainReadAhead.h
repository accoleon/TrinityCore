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

#ifndef TRINITY_TERRAINREADAHEAD_H
#define TRINITY_TERRAINREADAHEAD_H

#include "Define.h"
#include "Duration.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

/// One grid's ground files of one map: heights, vmap tile with its models, navmesh tile.
struct TerrainTile
{
    uint32 MapId = 0;
    int32 X = 0;
    int32 Y = 0;

    uint64 Key() const { return uint64(MapId) << 16 | uint64(uint8(X)) << 8 | uint64(uint8(Y)); }
};

/// Which tiles were asked for, which of them are read, and which is read next. Not synchronized.
class TC_GAME_API TerrainReadAheadBook
{
public:
    /// A tile read longer ago than this is read again when asked for: the system may have dropped its pages.
    static constexpr Seconds FRESH = 300s;
    /// An asker waits no longer than this for a tile; the update that needs it then reads it itself.
    static constexpr Seconds LONGEST_WAIT = 5s;

    /// Asks for \a tile at \a now; an urgent one is read before those that are not. True when nobody has to wait for it:
    /// it is read, or it was asked for LONGEST_WAIT ago.
    bool Ask(TerrainTile const& tile, bool urgent, TimePoint now);
    /// The next tile to read.
    std::optional<TerrainTile> Next();
    void Done(TerrainTile const& tile, TimePoint now);

private:
    struct State
    {
        TimePoint Asked;
        TimePoint ReadAt;
        bool Read = false;
        bool Urgent = false;
    };

    void Prune(TimePoint now);

    std::unordered_map<uint64, State> _tiles;
    std::deque<TerrainTile> _urgent;
    std::deque<TerrainTile> _queue;
};

/// Reads the ground files of grids that are about to be loaded on a thread of its own, so the system holds their pages when a
/// map update or the world update loads the grid. It keeps nothing: loading stays where it was and gives the same result.
class TC_GAME_API TerrainReadAhead
{
public:
    static TerrainReadAhead& Instance();

    TerrainReadAhead(TerrainReadAhead const&) = delete;
    TerrainReadAhead& operator=(TerrainReadAhead const&) = delete;

    /// Any thread. True when every tile of \a tiles is read or has been waited for long enough.
    bool Ask(std::vector<TerrainTile> const& tiles, bool urgent);
    void Stop();

private:
    TerrainReadAhead() = default;
    ~TerrainReadAhead();

    void Run();
    void ReadTile(TerrainTile const& tile);
    void ReadFiles(std::vector<std::string> const& files);

    std::mutex _mutex;
    std::condition_variable _wake;
    TerrainReadAheadBook _book;
    bool _stop = false;
    std::thread _thread;

    // the reader thread's own
    std::unordered_map<std::string, TimePoint> _readFiles;
    std::vector<char> _buffer;
};

#endif
