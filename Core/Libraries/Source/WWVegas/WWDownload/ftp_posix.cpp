/*
**      Command & Conquer Generals Zero Hour(tm)
**      Copyright 2026 TheSuperHackers
**
**      This program is free software: you can redistribute it and/or modify
**      it under the terms of the GNU General Public License as published by
**      the Free Software Foundation, either version 3 of the License, or
**      (at your option) any later version.
**
**      This program is distributed in the hope that it will be useful,
**      but WITHOUT ANY WARRANTY; without even the implied warranty of
**      MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**      GNU General Public License for more details.
**
**      You should have received a copy of the GNU General Public License
**      along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "ftp.h"

Cftp::Cftp()
{
    m_iCommandSocket = -1;
    m_iDataSocket = -1;
    m_iFilePos = 0;
    m_iBytesRead = 0;
    m_iFileSize = 0;
    m_szRemoteFilePath[0] = '\0';
    m_szRemoteFileName[0] = '\0';
    m_szLocalFilePath[0] = '\0';
    m_szLocalFileName[0] = '\0';
    m_szServerName[0] = '\0';
    m_szUserName[0] = '\0';
    m_szPassword[0] = '\0';
    m_pfLocalFile = nullptr;
    m_iStatus = 0;
    m_sendNewPortStatus = 0;
    m_findStart = 0;
}

Cftp::~Cftp()
{
}
