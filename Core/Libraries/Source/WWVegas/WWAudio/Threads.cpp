/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : WWAudio                                                      *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/WWAudio/Threads.cpp                                                                                                                                                                                                                                                                                                                               $Modtime:: 7/17/99 3:32p                                               $*
 *                                                                                             *
 *                    $Revision:: 5                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "WWLib/always.h"
#include "Threads.h"
#include "Utils.h"
#include "WWLib/refcount.h"

#include <chrono>
#include <cstdlib>

namespace
{
uint32_t WWAudio_Now_Milliseconds()
{
    using namespace std::chrono;
    return static_cast<uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
}

WWAudioThreadsClass::DELAYED_RELEASE_INFO *WWAudioThreadsClass::m_ReleaseListHead = nullptr;
CriticalSectionClass WWAudioThreadsClass::m_ListMutex;
std::thread WWAudioThreadsClass::m_DelayedReleaseThread;
std::mutex WWAudioThreadsClass::m_DelayedReleaseMutex;
std::condition_variable WWAudioThreadsClass::m_DelayedReleaseCV;
bool WWAudioThreadsClass::m_DelayedReleaseThreadRunning = false;
bool WWAudioThreadsClass::m_DelayedReleaseShutdown = false;
CriticalSectionClass WWAudioThreadsClass::m_CriticalSection;
std::atomic<bool> WWAudioThreadsClass::m_IsShuttingDown{false};

WWAudioThreadsClass::WWAudioThreadsClass()
{
}

WWAudioThreadsClass::~WWAudioThreadsClass()
{
}

void WWAudioThreadsClass::Create_Delayed_Release_Thread(void *param)
{
    std::lock_guard<std::mutex> lock(m_DelayedReleaseMutex);
    if (m_DelayedReleaseThreadRunning) {
        return;
    }
    m_DelayedReleaseThreadRunning = true;
    m_DelayedReleaseShutdown = false;
    m_DelayedReleaseThread = std::thread(Delayed_Release_Thread_Proc, param);
}

void WWAudioThreadsClass::End_Delayed_Release_Thread(uint32_t /*timeout*/)
{
    m_IsShuttingDown = true;
    {
        std::lock_guard<std::mutex> lock(m_DelayedReleaseMutex);
        m_DelayedReleaseShutdown = true;
    }
    m_DelayedReleaseCV.notify_all();
    if (m_DelayedReleaseThread.joinable()) {
        m_DelayedReleaseThread.join();
    }
    std::lock_guard<std::mutex> lock(m_DelayedReleaseMutex);
    m_DelayedReleaseThreadRunning = false;
}

void WWAudioThreadsClass::Add_Delayed_Release_Object(RefCountClass *object, uint32_t delay)
{
    if (m_IsShuttingDown) {
        REF_PTR_RELEASE(object);
        return;
    }
    Create_Delayed_Release_Thread();
    CriticalSectionClass::LockClass lock(m_ListMutex);
    DELAYED_RELEASE_INFO *info = W3DNEW DELAYED_RELEASE_INFO;
    info->object = object;
    info->time = WWAudio_Now_Milliseconds() + delay;
    info->next = m_ReleaseListHead;
    m_ReleaseListHead = info;
}

void WWAudioThreadsClass::Flush_Delayed_Release_Objects()
{
    CriticalSectionClass::LockClass lock(m_CriticalSection);
    DELAYED_RELEASE_INFO *info = m_ReleaseListHead;
    while (info != nullptr) {
        DELAYED_RELEASE_INFO *next = info->next;
        REF_PTR_RELEASE(info->object);
        SAFE_DELETE(info);
        info = next;
    }
    m_ReleaseListHead = nullptr;
}

void WWAudioThreadsClass::Delayed_Release_Thread_Proc(void * /*param*/)
{
    const uint32_t base_timeout = 2000;
    uint32_t timeout = base_timeout + rand() % 1000;

    std::unique_lock<std::mutex> lock(m_DelayedReleaseMutex);
    while (!m_DelayedReleaseShutdown) {
        m_DelayedReleaseCV.wait_for(lock, std::chrono::milliseconds(timeout));
        if (m_DelayedReleaseShutdown) {
            break;
        }
        lock.unlock();
        {
            CriticalSectionClass::LockClass list_lock(m_ListMutex);
            const uint32_t current_time = WWAudio_Now_Milliseconds();
            DELAYED_RELEASE_INFO *curr = m_ReleaseListHead;
            DELAYED_RELEASE_INFO *prev = nullptr;
            while (curr != nullptr) {
                DELAYED_RELEASE_INFO *next = curr->next;
                if (current_time >= curr->time) {
                    if (prev == nullptr) {
                        m_ReleaseListHead = next;
                    } else {
                        prev->next = next;
                    }
                    REF_PTR_RELEASE(curr->object);
                    SAFE_DELETE(curr);
                } else {
                    prev = curr;
                }
                curr = next;
            }
        }
        lock.lock();
        timeout = base_timeout + rand() % 1000;
    }
    lock.unlock();
    Flush_Delayed_Release_Objects();
}
