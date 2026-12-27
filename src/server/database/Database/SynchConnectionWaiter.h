/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef SYNCH_CONNECTION_WAITER_H
#define SYNCH_CONNECTION_WAITER_H

#include "Errors.h"
#include <condition_variable>
#include <cstddef>
#include <mutex>

// Coordinates acquisition of synchronous database connections without busy-spinning.
// Every unlock of a synchronous connection in the pool must go through Release() so waiting
// threads never miss a wakeup.
class SynchConnectionWaiter
{
public:
    template <typename Container, typename LockFn>
    auto Acquire(Container const& connections, LockFn&& lockIfReady) -> decltype(connections[0].get())
    {
        ASSERT(!connections.empty());

        std::unique_lock<std::mutex> lock(_mutex);
        std::size_t const numCons = connections.size();
        decltype(connections[0].get()) connection = nullptr;

        _cv.wait(lock, [&]
        {
            for (std::size_t i = 0; i < numCons; ++i)
            {
                std::size_t const idx = _nextIndex % numCons;
                _nextIndex = (idx + 1) % numCons;

                auto* candidate = connections[idx].get();
                if (lockIfReady(candidate))
                {
                    connection = candidate;
                    return true;
                }
            }

            return false;
        });

        return connection;
    }

    template <typename UnlockFn>
    void Release(UnlockFn&& unlock)
    {
        {
            std::lock_guard<std::mutex> lock(_mutex);
            unlock();
        }

        _cv.notify_one();
    }

    void Reset()
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _nextIndex = 0;
    }

private:
    std::mutex _mutex;
    std::condition_variable _cv;
    std::size_t _nextIndex{0};
};

#endif // SYNCH_CONNECTION_WAITER_H
