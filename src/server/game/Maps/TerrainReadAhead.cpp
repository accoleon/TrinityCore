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

#include "TerrainReadAhead.h"
#include "Log.h"
#include "MMapManager.h"
#include "Memory.h"
#include "StringFormat.h"
#include "VMapFactory.h"
#include "VMapManager.h"
#include "World.h"
#include <algorithm>
#include <cstdio>
#ifdef __linux__
#include <fcntl.h>
#endif

namespace
{
    constexpr std::size_t MAX_TILES = 4096;
    constexpr std::size_t MAX_FILES = 65536;
    constexpr std::size_t FILES_AT_ONCE = 64;
    constexpr std::size_t BUFFER_BYTES = 256 * 1024;
}

bool TerrainReadAheadBook::Ask(TerrainTile const& tile, bool urgent, TimePoint now)
{
    if (_tiles.size() >= MAX_TILES)
        Prune(now);

    auto [itr, isNew] = _tiles.try_emplace(tile.Key());
    State& state = itr->second;
    if (isNew || (state.Read && now - state.ReadAt > FRESH))
    {
        state = { .Asked = now, .ReadAt = {}, .Read = false, .Urgent = urgent };
        (urgent ? _urgent : _queue).push_back(tile);
        return false;
    }

    if (state.Read)
        return true;

    // it waits behind the others: an urgent asker moves it to the front and waits from now on
    if (urgent && !state.Urgent)
    {
        state.Urgent = true;
        state.Asked = now;
        _urgent.push_back(tile);
    }
    return now - state.Asked >= LONGEST_WAIT;
}

std::optional<TerrainTile> TerrainReadAheadBook::Next()
{
    for (std::deque<TerrainTile>* queue : { &_urgent, &_queue })
    {
        while (!queue->empty())
        {
            TerrainTile const tile = queue->front();
            queue->pop_front();
            // a tile moved to the front is still in the other queue
            if (auto itr = _tiles.find(tile.Key()); itr != _tiles.end() && !itr->second.Read)
                return tile;
        }
    }
    return std::nullopt;
}

void TerrainReadAheadBook::Done(TerrainTile const& tile, TimePoint now)
{
    if (auto itr = _tiles.find(tile.Key()); itr != _tiles.end())
    {
        itr->second.Read = true;
        itr->second.ReadAt = now;
    }
}

void TerrainReadAheadBook::Prune(TimePoint now)
{
    std::erase_if(_tiles, [now](auto const& entry) { return entry.second.Read && now - entry.second.ReadAt > FRESH; });
}

TerrainReadAhead& TerrainReadAhead::Instance()
{
    static TerrainReadAhead instance;
    return instance;
}

TerrainReadAhead::~TerrainReadAhead()
{
    Stop();
}

bool TerrainReadAhead::Ask(std::vector<TerrainTile> const& tiles, bool urgent)
{
    if (tiles.empty())
        return true;

    bool ready = true;
    {
        std::scoped_lock lock(_mutex);
        if (_stop)
            return true;

        TimePoint const now = std::chrono::steady_clock::now();
        for (TerrainTile const& tile : tiles)
            ready &= _book.Ask(tile, urgent, now);

        if (!ready && !_thread.joinable())
            _thread = std::thread(&TerrainReadAhead::Run, this);
    }
    if (!ready)
        _wake.notify_one();
    return ready;
}

void TerrainReadAhead::Stop()
{
    {
        std::scoped_lock lock(_mutex);
        _stop = true;
    }
    _wake.notify_one();
    if (_thread.joinable())
        _thread.join();
}

void TerrainReadAhead::Run()
{
    _buffer.resize(BUFFER_BYTES);
    std::unique_lock lock(_mutex);
    while (!_stop)
    {
        std::optional<TerrainTile> const tile = _book.Next();
        if (!tile)
        {
            _wake.wait(lock);
            continue;
        }

        lock.unlock();
        ReadTile(*tile);
        lock.lock();
        _book.Done(*tile, std::chrono::steady_clock::now());
    }
}

void TerrainReadAhead::ReadTile(TerrainTile const& tile)
{
    std::string const& data = sWorld->GetDataPath();
    ReadFiles({
        Trinity::StringFormat("{}maps/{:04}_{:02}_{:02}.map", data, tile.MapId, tile.X, tile.Y),
        MMAP::MMapManager::GetMapFileName(data, tile.MapId),
        MMAP::MMapManager::GetTileFileName(data, tile.MapId, tile.X, tile.Y)
    });

    VMAP::VMapManager* vmaps = VMAP::VMapFactory::createOrGetVMapManager();
    if (vmaps->isMapLoadingEnabled())
        ReadFiles(vmaps->GetTileFiles(data + "vmaps/", tile.MapId, tile.X, tile.Y));
}

void TerrainReadAhead::ReadFiles(std::vector<std::string> const& files)
{
    using File = decltype(Trinity::make_unique_ptr_with_deleter<&::fclose>(static_cast<FILE*>(nullptr)));

    TimePoint const now = std::chrono::steady_clock::now();
    if (_readFiles.size() >= MAX_FILES)
        _readFiles.clear();

    std::vector<File> open;
    auto readOpen = [&]
    {
        for (File const& file : open)
            while (fread(_buffer.data(), 1, _buffer.size(), file.get()) == _buffer.size())
                ;
        open.clear();
    };

    for (std::string const& name : files)
    {
        auto [itr, isNew] = _readFiles.try_emplace(name, now);
        if (!isNew && now - itr->second <= TerrainReadAheadBook::FRESH)
            continue;

        itr->second = now;
        File file = Trinity::make_unique_ptr_with_deleter<&::fclose>(fopen(name.c_str(), "rb"));
        if (!file)
            continue;

        setvbuf(file.get(), nullptr, _IONBF, 0);
#ifdef __linux__
        // the disk reads the files of a batch side by side
        posix_fadvise(fileno(file.get()), 0, 0, POSIX_FADV_WILLNEED);
#endif
        open.push_back(std::move(file));
        if (open.size() >= FILES_AT_ONCE)
            readOpen();
    }
    readOpen();
}
