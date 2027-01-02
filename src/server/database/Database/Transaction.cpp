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

#include "Transaction.h"
#include "Duration.h"
#include "Errors.h"
#include "Log.h"
#include "MySQLConnection.h"
#include "PreparedStatement.h"
#include "Timer.h"
#include <algorithm>
#include <mysqld_error.h>
#include <sstream>
#include <thread>
#include <utility>

std::mutex TransactionTask::_deadlockLock;

constexpr Milliseconds DEADLOCK_MAX_RETRY_TIME_MS = 1min;
constexpr Milliseconds DEADLOCK_INITIAL_BACKOFF_MS = 5ms;
constexpr Milliseconds DEADLOCK_MAX_BACKOFF_MS = 100ms;

//- Append a raw ad-hoc query to the transaction
void TransactionBase::Append(std::string_view sql)
{
    SQLElementData data = {};
    data.type = SQL_ELEMENT_RAW;
    data.element = std::string(sql);
    m_queries.emplace_back(data);
}

//- Append a prepared statement to the transaction
void TransactionBase::AppendPreparedStatement(PreparedStatementBase* stmt)
{
    SQLElementData data = {};
    data.type = SQL_ELEMENT_PREPARED;
    data.element = stmt;
    m_queries.emplace_back(data);
}

void TransactionBase::AddAfterCommit(std::function<void()> callback)
{
    if (callback)
        _afterCommitCallbacks.push_back(std::move(callback));
}

void TransactionBase::NotifyCommitted()
{
    std::vector<std::function<void()>> callbacks;
    callbacks.swap(_afterCommitCallbacks);
    for (std::function<void()>& callback : callbacks)
        callback();
}

void TransactionBase::Cleanup()
{
    // This might be called by explicit calls to Cleanup or by the auto-destructor
    if (_cleanedUp)
        return;

    _afterCommitCallbacks.clear();

    for (SQLElementData& data : m_queries)
    {
        switch (data.type)
        {
            case SQL_ELEMENT_PREPARED:
            {
                try
                {
                    PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(data.element);
                    ASSERT(stmt);

                    delete stmt;
                }
                catch (std::bad_variant_access const& ex)
                {
                    LOG_FATAL("sql.sql", "> PreparedStatementBase not found in SQLElementData. {}", ex.what());
                    ABORT();
                }
            }
            break;
            case SQL_ELEMENT_RAW:
            {
                try
                {
                    std::get<std::string>(data.element).clear();
                }
                catch (std::bad_variant_access const& ex)
                {
                    LOG_FATAL("sql.sql", "> std::string not found in SQLElementData. {}", ex.what());
                    ABORT();
                }
            }
            break;
        }
    }

    m_queries.clear();
    _cleanedUp = true;
}

bool TransactionTask::Execute()
{
    if (ExecuteWithDeadlockRetry())
    {
        NotifyCommitted();
        return true;
    }

    // Clean up now.
    CleanupOnFailure();

    return false;
}

bool TransactionTask::ExecuteWithDeadlockRetry()
{
    int errorCode = TryExecute();
    if (!errorCode)
        return true;

    if (errorCode == ER_LOCK_DEADLOCK)
    {
        std::ostringstream threadIdStream;
        threadIdStream << std::this_thread::get_id();
        std::string threadId = threadIdStream.str();

        Milliseconds backoff = DEADLOCK_INITIAL_BACKOFF_MS;
        Milliseconds const startMSTime = GetTimeMS();

        // Serialize deadlock retries across async workers so they do not keep deadlocking each other,
        // releasing the lock during backoff sleeps so unrelated transactions can retry immediately.
        std::unique_lock<std::mutex> lock(_deadlockLock);

        for (Milliseconds loopDuration{}; loopDuration <= DEADLOCK_MAX_RETRY_TIME_MS;
            loopDuration = GetMSTimeDiffToNow(startMSTime))
        {
            errorCode = TryExecute();
            if (!errorCode)
                return true;

            if (errorCode != ER_LOCK_DEADLOCK)
                break;

            LOG_WARN("sql.sql", "Deadlocked SQL Transaction, retrying in {} ms. Loop timer: {} ms, Thread Id: {}",
                backoff.count(), loopDuration.count(), threadId);

            lock.unlock();
            std::this_thread::sleep_for(backoff);
            backoff = std::min(backoff * 2, DEADLOCK_MAX_BACKOFF_MS);
            lock.lock();
        }

        if (errorCode == ER_LOCK_DEADLOCK)
            LOG_ERROR("sql.sql", "Fatal deadlocked SQL Transaction, it will not be retried anymore. Thread Id: {}",
                threadId);
    }

    return false;
}

int TransactionTask::TryExecute()
{
    return m_conn->ExecuteTransaction(m_trans);
}

void TransactionTask::NotifyCommitted()
{
    m_trans->NotifyCommitted();
}

void TransactionTask::CleanupOnFailure()
{
    m_trans->Cleanup();
}

bool TransactionWithResultTask::Execute()
{
    bool const success = ExecuteWithDeadlockRetry();
    if (success)
        NotifyCommitted();
    else
        CleanupOnFailure();

    m_result.set_value(success);
    return success;
}

bool TransactionCallback::InvokeIfReady()
{
    if (m_future.valid() && m_future.wait_for(0s) == std::future_status::ready)
    {
        m_callback(m_future.get());
        return true;
    }

    return false;
}
