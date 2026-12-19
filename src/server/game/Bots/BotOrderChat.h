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

#ifndef TRINITYCORE_BOT_ORDER_CHAT_H
#define TRINITYCORE_BOT_ORDER_CHAT_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <cstddef>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

/// The chat view of the instance controller: the lines its leader posts to the party or raid chat while a human is a member
/// of the group. Output only: a line tells the human what the controller ordered the bots; no line orders a bot, and no
/// reply is read.
///
/// The controller turns each order change a person can act on into an `Item` (`Describe`, with the names resolved), notes
/// it here, and posts what `Flush` returns. Items of one label (`Kick`, `Soak`, ...) noted within `MergeMs` of each other
/// form one line, grouped by what they are about: `Kick: Brorzel on Icebound Flames (Scrollsage Iku); Vorgufen on Frost
/// Bolt (Iku)`. A label posts at most one line per `LabelGapMs`, the view at most `Lines` lines per `WindowMs`, and a line
/// identical to the label's last within `RepeatMs` is not posted again; items held back by these limits join the label's
/// next line, and an item whose order closed or whose moment passed (`ExpireMs`) is dropped. A line is at most `MaxBytes`
/// bytes: the lowest-priority items are left out and counted (`+N more`).
///
/// Nothing here reads the world. Times are `getMSTime()` milliseconds.
namespace BotOrderChat
{
    struct Config
    {
        uint32 MergeMs = 300;           // items noted within this of the label's first pending item share its line
        uint32 LabelGapMs = 2000;       // one line per label per this
        uint32 WindowMs = 2000;         // and at most `Lines` lines in any window of this length
        uint32 Lines = 3;
        uint32 RepeatMs = 10000;        // a line identical to the label's last within this is not posted again
        std::size_t MaxBytes = 255;     // the client's chat line
    };

    /// One order's part of a line: `Who Joiner Topic`, grouped with the other items of its label by (`Joiner`, `Topic`).
    struct Item
    {
        std::string Label;              // the line's head: "Kick", "Soak", "Walk out", ...
        std::string Who;                // the bot, and its ability where the line names it ("Raereil Pain Suppression")
        std::string Joiner;             // "on", "in", "from", "off", ... (empty: `Who` alone, or `Who Topic`)
        std::string Topic;              // the cast, the member, the unit the order is about
        uint64 OrderId = 0;
        BotOrder::OrderKind Kind = BotOrder::OrderKind::Kick;
        uint8 Priority = 5;             // 1 first .. 9 last: the items a full line leaves out first are the highest
        uint32 NotedMs = 0;
        uint32 ExpireMs = 0;            // not posted after this (0: the item's moment does not pass)
        bool Notice = false;            // an announcement of the run (no order): `OrderId` and `Kind` mean nothing
        bool Latest = false;            // a notice that states the label's current state: it replaces the label's pending notices
    };

    /// One line to post.
    struct Line
    {
        std::string Label;
        std::string Text;
        std::vector<uint64> Orders;     // the orders the line names
        std::vector<BotOrder::OrderKind> Kinds;
        uint32 Dropped = 0;             // items left out of the line for its length
        uint32 Notices = 0;             // the announcements the line names (they carry no order)
    };

    /// The text of one line from \a items of one label (in noted order), at most \a maxBytes bytes; \a used gets the items
    /// the line names and \a dropped the count left out.
    std::string Compose(std::string const& label, std::vector<Item> const& items, std::size_t maxBytes, std::vector<Item>* used,
        uint32* dropped);

    /// "1st", "2nd", "3rd", "4th", ...
    std::string Ordinal(uint32 n);

    class View
    {
    public:
        /// Queues \a item; a pending item of the same order is replaced, and a notice identical to a pending one is not
        /// queued twice.
        void Note(Item item, uint32 nowMs);
        /// Drops the pending item of \a orderId (its order closed before its line was posted).
        void Forget(uint64 orderId);
        /// The lines to post now, under the limits of \a config.
        std::vector<Line> Flush(uint32 nowMs, Config const& config);
        /// Drops every pending item (no reader: the group has no human now).
        void Clear() { _pending.clear(); }
        bool Pending() const { return !_pending.empty(); }
        /// The lines not posted because they repeated the label's last (for the `Group.controller.chat` totals).
        uint32 Repeats() const { return _repeats; }
        uint32 Expired() const { return _expired; }

    private:
        std::vector<Item> _pending;
        std::map<std::string, uint32> _labelMs;                             // the label's last line
        std::map<std::string, std::pair<std::string, uint32>> _labelText;   // and its text
        std::deque<uint32> _posted;                                         // the lines of the last window
        uint32 _repeats = 0;
        uint32 _expired = 0;
    };
}

#endif // TRINITYCORE_BOT_ORDER_CHAT_H
