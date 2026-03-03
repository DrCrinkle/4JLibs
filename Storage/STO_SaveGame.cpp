/*
MIT License

Copyright (c) 2026 Patoke

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include "STO_SaveGame.h"

#include <filesystem>
#include <fstream>
#include <chrono>
#include <ctime>
namespace fs = std::filesystem;

CSaveGame::CSaveGame()
{
    m_pSaveData = nullptr;
    m_uiSaveSize = 0;
    m_bIsSafeDisabled = false;

    memset(m_szSaveUniqueName, 0, sizeof(m_szSaveUniqueName));
    memset(m_szSaveTitle, 0, sizeof(m_szSaveTitle));

    m_pSaveDetails = nullptr;
    m_bHasSaveDetails = false;

    auto curPath = fs::current_path();
    snprintf(m_szSaveUniqueName, sizeof(m_szSaveUniqueName), "%s", curPath.string().c_str());

    fs::create_directories(fs::current_path() / "Windows64" / "GameHDD");
}

void CSaveGame::SetSaveDisabled(bool bDisable)
{
    m_bIsSafeDisabled = bDisable;
}

bool CSaveGame::GetSaveDisabled(void)
{
    return m_bIsSafeDisabled;
}

void CSaveGame::ResetSaveData()
{
    free(m_pSaveData);
    m_pSaveData = nullptr;
    m_uiSaveSize = 0;
}

C4JStorage::ESaveGameState CSaveGame::GetSavesInfo(int iPad, int (*Func)(LPVOID lpParam, SAVE_DETAILS *pSaveDetails, const bool), LPVOID lpParam,
                                                   char *pszSavePackName)
{
    if (!m_pSaveDetails)
    {
        m_pSaveDetails = new SAVE_DETAILS();
        memset(m_pSaveDetails, 0, sizeof(SAVE_DETAILS));
    }

    delete[] m_pSaveDetails->SaveInfoA;
    m_pSaveDetails->SaveInfoA = nullptr;
    m_pSaveDetails->iSaveC = 0;

    auto curDir = fs::current_path();
    fs::path saveDir = curDir / "Windows64" / "GameHDD";

    int resultCount = 0;
    if (fs::exists(saveDir) && fs::is_directory(saveDir))
    {
        for (const auto &entry : fs::directory_iterator(saveDir))
        {
            if (entry.is_directory())
            {
                resultCount++;
            }
        }
    }
    else
    {
        printf("Error finding save dirs: directory does not exist\n");
    }

    if (resultCount > 0)
    {
        m_pSaveDetails->SaveInfoA = new SAVE_INFO[resultCount];
        memset(m_pSaveDetails->SaveInfoA, 0, 184LL * resultCount);

        m_pSaveDetails->iSaveC = 0;
        int i = 0;
        for (const auto &entry : fs::directory_iterator(saveDir))
        {
            if (entry.is_directory())
            {
                std::string filename = entry.path().filename().string();
                snprintf(m_pSaveDetails->SaveInfoA[i].UTF8SaveFilename,
                         sizeof(m_pSaveDetails->SaveInfoA[i].UTF8SaveFilename),
                         "%s", filename.c_str());
                snprintf(m_pSaveDetails->SaveInfoA[i].UTF8SaveTitle,
                         sizeof(m_pSaveDetails->SaveInfoA[i].UTF8SaveTitle),
                         "%s", filename.c_str());

                fs::path saveFilePath = entry.path() / "saveData.ms";
                if (fs::exists(saveFilePath))
                {
                    m_pSaveDetails->SaveInfoA[i].metaData.dataSize = static_cast<unsigned int>(fs::file_size(saveFilePath));
                }
                else
                {
                    m_pSaveDetails->SaveInfoA[i].metaData.dataSize = 0;
                }
                i++;
                m_pSaveDetails->iSaveC++;
            }
        }
    }

    m_bHasSaveDetails = true;
    if (Func)
    {
        Func(lpParam, m_pSaveDetails, true);
    }

    return C4JStorage::ESaveGame_Idle;
}

PSAVE_DETAILS CSaveGame::ReturnSavesInfo()
{
    if (m_bHasSaveDetails)
        return m_pSaveDetails;
    else
        return nullptr;
}

void CSaveGame::ClearSavesInfo()
{
    m_bHasSaveDetails = false;
    if (m_pSaveDetails)
    {
        if (m_pSaveDetails->SaveInfoA)
        {
            delete[] m_pSaveDetails->SaveInfoA;
            m_pSaveDetails->SaveInfoA = nullptr;
            m_pSaveDetails->iSaveC = 0;
        }
        delete m_pSaveDetails;
        m_pSaveDetails = 0;
    }
}

C4JStorage::ESaveGameState CSaveGame::LoadSaveDataThumbnail(PSAVE_INFO pSaveInfo,
                                                            int (*Func)(LPVOID lpParam, PBYTE pbThumbnail, DWORD dwThumbnailBytes), LPVOID lpParam)
{
    Func(lpParam, pSaveInfo->thumbnailData, pSaveInfo->metaData.thumbnailSize);
    return C4JStorage::ESaveGame_GetSaveThumbnail;
}

C4JStorage::ESaveGameState CSaveGame::LoadSaveData(PSAVE_INFO pSaveInfo, int (*Func)(LPVOID lpParam, const bool, const bool), LPVOID lpParam)
{
    SetSaveUniqueFilename(pSaveInfo->UTF8SaveFilename);

    if (m_pSaveData)
    {
        free(m_pSaveData);
    }

    m_pSaveData = malloc(pSaveInfo->metaData.dataSize);
    m_uiSaveSize = pSaveInfo->metaData.dataSize;

    auto curDir = fs::current_path();
    fs::path dirPath = curDir / "Windows64" / "GameHDD" / m_szSaveUniqueName;
    fs::create_directories(dirPath);
    fs::path filePath = dirPath / "saveData.ms";

    bool success = false;
    std::ifstream file(filePath, std::ios::binary);
    if (file.is_open())
    {
        file.read(static_cast<char*>(m_pSaveData), m_uiSaveSize);
        success = (file.gcount() == static_cast<std::streamsize>(m_uiSaveSize));
    }

    if (Func)
    {
        Func(lpParam, 0, success);
    }

    return C4JStorage::ESaveGame_Idle;
}

unsigned int CSaveGame::GetSaveSize()
{
    return m_uiSaveSize;
}

void CSaveGame::GetSaveData(void *pvData, unsigned int *puiBytes)
{
    if (pvData)
    {
        memmove(pvData, m_pSaveData, m_uiSaveSize);
        *puiBytes = m_uiSaveSize;
    }
    else
    {
        *puiBytes = 0;
    }
}

bool CSaveGame::GetSaveUniqueNumber(INT *piVal)
{
    return false;
}

bool CSaveGame::GetSaveUniqueFilename(char *pszName)
{
    return false;
}

void CSaveGame::SetSaveTitle(LPCWSTR pwchDefaultSaveName)
{
    CreateSaveUniqueName();
    memmove(m_szSaveTitle, pwchDefaultSaveName, sizeof(m_szSaveTitle));
}

PVOID CSaveGame::AllocateSaveData(unsigned int uiBytes)
{
    free(m_pSaveData);

    m_pSaveData = malloc(uiBytes);
    if (m_pSaveData)
    {
        m_uiSaveSize = uiBytes;
    }

    return m_pSaveData;
}

void CSaveGame::SetSaveImages(PBYTE pbThumbnail, DWORD dwThumbnailBytes, PBYTE pbImage, DWORD dwImageBytes, PBYTE pbTextData, DWORD dwTextDataBytes)
{
    ;
}

C4JStorage::ESaveGameState CSaveGame::SaveSaveData(int (*Func)(LPVOID, const bool), LPVOID lpParam)
{
    auto curDir = fs::current_path();
    fs::path dirPath = curDir / "Windows64" / "GameHDD" / m_szSaveUniqueName;
    fs::create_directories(dirPath);
    fs::path filePath = dirPath / "saveData.ms";

    std::ofstream file(filePath, std::ios::binary);
    file.write(static_cast<const char*>(m_pSaveData), m_uiSaveSize);

    Func(lpParam, true);

    return C4JStorage::ESaveGame_Idle;
}

C4JStorage::ESaveGameState CSaveGame::DeleteSaveData(PSAVE_INFO pSaveInfo, int (*Func)(LPVOID lpParam, const bool), LPVOID lpParam)
{
    return C4JStorage::ESaveGame_Idle;
}

void CSaveGame::SetSaveUniqueFilename(char *szFilename)
{
    snprintf(m_szSaveUniqueName, sizeof(m_szSaveUniqueName), "%s", szFilename);
}

void CSaveGame::CreateSaveUniqueName(void)
{
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf;
#ifdef _WIN32
    gmtime_s(&tm_buf, &time);
#else
    gmtime_r(&time, &tm_buf);
#endif
    snprintf(m_szSaveUniqueName, sizeof(m_szSaveUniqueName),
             "%4d%02d%02d%02d%02d%02d",
             tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday,
             tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec);
}
