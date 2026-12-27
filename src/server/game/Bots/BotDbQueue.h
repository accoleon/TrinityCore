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

#ifndef TRINITYCORE_BOTDBQUEUE_H
#define TRINITYCORE_BOTDBQUEUE_H

#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

/// Runs jobs one after the other, in the order they were given, on a thread of its own. Without the thread a job runs on the caller's.
class BotDbQueue
{
public:
    ~BotDbQueue()
    {
        // Only a process that never came to `Stop` gets here with the thread running; the database is closed by then.
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _jobs.clear();
        }
        Stop();
    }

    void Start()
    {
        std::lock_guard<std::mutex> lock(_mutex);
        if (_running)
            return;
        _running = true;
        _thread = std::thread([this] { Run(); });
    }

    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (!_running)
                return;
            _running = false;
        }
        _wake.notify_one();
        _thread.join();
    }

    void Give(std::function<void()> job)
    {
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (_running)
            {
                _jobs.push_back(std::move(job));
                _wake.notify_one();
                return;
            }
        }
        job();
    }

private:
    void Run()
    {
        std::unique_lock<std::mutex> lock(_mutex);
        for (;;)
        {
            _wake.wait(lock, [this] { return !_jobs.empty() || !_running; });
            if (_jobs.empty())
                return;
            std::function<void()> const job = std::move(_jobs.front());
            _jobs.pop_front();
            lock.unlock();
            job();
            lock.lock();
        }
    }

    std::mutex _mutex;
    std::condition_variable _wake;
    std::deque<std::function<void()>> _jobs;    // guarded by _mutex
    bool _running = false;                      // guarded by _mutex
    std::thread _thread;
};

#endif // TRINITYCORE_BOTDBQUEUE_H
