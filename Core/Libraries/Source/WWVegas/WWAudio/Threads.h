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
 *                     $Archive:: /Commando/Code/WWAudio/Threads.h                                                                                                                                                                                                                                                                                                                               $Modtime:: 7/17/99 3:32p                                               $*
 *                                                                                             *
 *                    $Revision:: 6                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "WWLib/Vector.h"
#include "WWLib/mutex.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

class RefCountClass;

class WWAudioThreadsClass
{
public:
    WWAudioThreadsClass();
    ~WWAudioThreadsClass();

    static void Create_Delayed_Release_Thread(void *param = nullptr);
    static void End_Delayed_Release_Thread(uint32_t timeout = 20000);
    static void Add_Delayed_Release_Object(RefCountClass *object, uint32_t delay = 2000);
    static void Flush_Delayed_Release_Objects();

private:
    static void Delayed_Release_Thread_Proc(void *param);

    struct DELAYED_RELEASE_INFO
    {
        RefCountClass *object;
        uint32_t time;
        DELAYED_RELEASE_INFO *next;
    };

    static std::thread m_DelayedReleaseThread;
    static std::mutex m_DelayedReleaseMutex;
    static std::condition_variable m_DelayedReleaseCV;
    static bool m_DelayedReleaseThreadRunning;
    static bool m_DelayedReleaseShutdown;
    static CriticalSectionClass m_CriticalSection;
    static DELAYED_RELEASE_INFO *m_ReleaseListHead;
    static CriticalSectionClass m_ListMutex;
    static std::atomic<bool> m_IsShuttingDown;
};
