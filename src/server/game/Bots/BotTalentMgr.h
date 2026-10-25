/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#ifndef TRINITY_BOT_TALENT_MGR_H
#define TRINITY_BOT_TALENT_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <mutex>
#include <unordered_map>
#include <vector>

class Player;

// The order in bot_talent_build is purchase order, not an unordered list of
// nodes. One row is one paid rank, including repeated rows for multi-rank nodes.
class BotTalentMgr
{
public:
    static BotTalentMgr* instance();

    void Load();
    void UpdateBot(Player* bot);
    void StopBot(ObjectGuid guid);
    /// True when `bot_talent_build` holds a (validated) build for \a specId.
    /// `_builds` is filled once by `Load` at startup and only read afterwards.
    bool HasBuild(uint32 specId) const;

private:
    struct Step
    {
        int32 Node;
        int32 Entry;
    };

    struct CheckedState
    {
        uint8 Level = 0;
        uint32 Spec = 0;
        int32 Config = 0;
        bool Pending = false;
    };

    std::unordered_map<uint32, std::vector<Step>> _builds;
    /// Guards _checked: UpdateBot runs on map workers, StopBot/Load on the world thread.
    /// Never held across a call into the Player, the world or another manager.
    std::mutex _checkedLock;
    std::unordered_map<ObjectGuid, CheckedState> _checked;
};

#define sBotTalentMgr BotTalentMgr::instance()

#endif // TRINITY_BOT_TALENT_MGR_H
