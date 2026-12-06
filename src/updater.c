#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "localization.h"
#include "updater.h"
#include "version.h"

#ifdef _MSC_VER
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")
#endif

#define UPDATER_MESSAGE (WM_APP + 0x361)
#define UPDATER_TIMER 0x6A11
#define UPDATER_CHECK_INTERVAL_MINUTES 1440UL
#define UPDATER_CHECK_INTERVAL_MS (UPDATER_CHECK_INTERVAL_MINUTES * 60UL * 1000UL)
#define UPDATER_MAX_RESPONSE (1024 * 1024)
#define UPDATER_MAX_INSTALLER (50 * 1024 * 1024)

typedef enum
{
    UPDATE_CHECK_ERROR,
    UPDATE_NO_RELEASE,
    UPDATE_UP_TO_DATE,
    UPDATE_NO_INSTALLER,
    UPDATE_AVAILABLE,
    UPDATE_DOWNLOAD_ERROR,
    UPDATE_LAUNCH_ERROR,
    UPDATE_STARTED
} UpdateStatus;

typedef enum
{
    DOWNLOAD_STAGE_NONE,
    DOWNLOAD_STAGE_URL,
    DOWNLOAD_STAGE_REQUEST,
    DOWNLOAD_STAGE_HTTP,
    DOWNLOAD_STAGE_VERIFY,
    DOWNLOAD_STAGE_TEMP_PATH,
    DOWNLOAD_STAGE_TEMP_FILE,
    DOWNLOAD_STAGE_WRITE,
    DOWNLOAD_STAGE_RENAME
} DownloadFailureStage;

typedef struct
{
    DownloadFailureStage stage;
    DWORD winError;
    DWORD httpStatus;
} DownloadFailure;

typedef struct
{
    HWND owner;
    BOOL automatic;
    BOOL downloading;
    wchar_t version[32];
    char downloadUrl[1024];
} UpdateTask;

typedef struct
{
    BOOL automatic;
    UpdateStatus status;
    wchar_t version[32];
    char downloadUrl[1024];
    DownloadFailure downloadFailure;
} UpdateResult;

static volatile LONG g_updateBusy;
static HWND g_timerOwner;

static BOOL CopyWideString(wchar_t *destination, size_t capacity, const wchar_t *source)
{
    size_t length = wcslen(source);
    if (length >= capacity)
        return FALSE;
    memcpy(destination, source, (length + 1) * sizeof(*source));
    return TRUE;
}

static BOOL CopyString(char *destination, size_t capacity, const char *source)
{
    size_t length = strlen(source);
    if (length >= capacity)
        return FALSE;
    memcpy(destination, source, length + 1);
    return TRUE;
}

static BOOL CopyDownloadTaskValues(UpdateResult *result, const UpdateTask *task)
{
    if (!task->downloading)
        return TRUE;
    return CopyWideString(result->version, sizeof(result->version) / sizeof(result->version[0]), task->version) &&
           CopyString(result->downloadUrl, sizeof(result->downloadUrl), task->downloadUrl);
}

static DWORD CurrentMinuteKey(void)
{
    FILETIME now;
    ULARGE_INTEGER ticks;
    GetSystemTimeAsFileTime(&now);
    ticks.LowPart = now.dwLowDateTime;
    ticks.HighPart = now.dwHighDateTime;
    return (DWORD)(ticks.QuadPart / 600000000ULL);
}

static BOOL GetSettingsPath(wchar_t path[MAX_PATH])
{
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return FALSE;
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash || (size_t)(slash - path) + 1 + (sizeof(L"settings.ini") / sizeof(wchar_t)) >
                      MAX_PATH)
        return FALSE;
    return CopyWideString(slash + 1, MAX_PATH - (size_t)(slash + 1 - path), L"settings.ini");
}

static BOOL StartupCheckDue(void)
{
    wchar_t path[MAX_PATH];
    if (!GetSettingsPath(path))
        return TRUE;
    DWORD lastCheck = GetPrivateProfileIntW(L"Updater", L"LastCheckMinute", 0, path);
    DWORD currentMinute = CurrentMinuteKey();
    return !lastCheck || currentMinute < lastCheck ||
           currentMinute - lastCheck >= UPDATER_CHECK_INTERVAL_MINUTES;
}

static UINT NextTimerInterval(void)
{
    wchar_t path[MAX_PATH];
    if (!GetSettingsPath(path))
        return UPDATER_CHECK_INTERVAL_MS;
    DWORD lastCheck = GetPrivateProfileIntW(L"Updater", L"LastCheckMinute", 0, path);
    DWORD currentMinute = CurrentMinuteKey();
    if (!lastCheck || currentMinute < lastCheck ||
        currentMinute - lastCheck >= UPDATER_CHECK_INTERVAL_MINUTES)
        return UPDATER_CHECK_INTERVAL_MS;
    return (UPDATER_CHECK_INTERVAL_MINUTES - (currentMinute - lastCheck)) * 60UL * 1000UL;
}

static void ResetPeriodicTimer(void)
{
    if (g_timerOwner && IsWindow(g_timerOwner))
        SetTimer(g_timerOwner, UPDATER_TIMER, NextTimerInterval(), NULL);
}

static void SaveLastCheckMinute(void)
{
    wchar_t path[MAX_PATH], date[16];
    if (!GetSettingsPath(path))
        return;
    swprintf(date, sizeof(date) / sizeof(date[0]), L"%lu", (unsigned long)CurrentMinuteKey());
    WritePrivateProfileStringW(L"Updater", L"LastCheckMinute", date, path);
}

static void PostResult(HWND owner, UpdateResult *result)
{
    if (!PostMessageW(owner, UPDATER_MESSAGE, 0, (LPARAM)result))
    {
        InterlockedExchange(&g_updateBusy, 0);
        free(result);
    }
}

static BOOL HttpGet(const wchar_t *host, const wchar_t *path, size_t maxBytes, char **out, size_t *outLength,
                    DWORD *statusCode, DWORD *errorCode)
{
    BOOL ok = FALSE;
    char *buffer = NULL;
    size_t length = 0, capacity = 0;
    *out = NULL;
    *outLength = 0;
    *statusCode = 0;
    *errorCode = 0;
    HINTERNET session = WinHttpOpen(L"PromDock/" PROMDOCK_VERSION_W, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session)
    {
        *errorCode = GetLastError();
        return FALSE;
    }
    WinHttpSetTimeouts(session, 5000, 5000, 10000, 15000);

    HINTERNET connection = WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET", path, NULL, WINHTTP_NO_REFERER,
                                                        WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)
                                   : NULL;
    if (request && WinHttpSendRequest(request, L"Accept: application/vnd.github+json\r\n", (DWORD)-1,
                                      WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(request, NULL))
    {
        DWORD code = 0, size = sizeof(code);
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX))
        {
            *statusCode = code;
            if (code != 200)
                ok = TRUE;
            else
            {
                ok = TRUE;
                for (;;)
                {
                    DWORD available = 0, received = 0;
                    if (!WinHttpQueryDataAvailable(request, &available))
                    {
                        *errorCode = GetLastError();
                        ok = FALSE;
                        break;
                    }
                    if (available == 0)
                        break;
                    if (length + available > maxBytes)
                    {
                        *errorCode = ERROR_FILE_TOO_LARGE;
                        ok = FALSE;
                        break;
                    }
                    if (length + available + 1 > capacity)
                    {
                        size_t nextCapacity = capacity ? capacity * 2 : 4096;
                        while (nextCapacity < length + available + 1)
                            nextCapacity *= 2;
                        if (nextCapacity > maxBytes + 1)
                            nextCapacity = maxBytes + 1;
                        char *next = (char *)realloc(buffer, nextCapacity);
                        if (!next)
                        {
                            *errorCode = ERROR_NOT_ENOUGH_MEMORY;
                            ok = FALSE;
                            break;
                        }
                        buffer = next;
                        capacity = nextCapacity;
                    }
                    if (!WinHttpReadData(request, buffer + length, available, &received) || received == 0)
                    {
                        *errorCode = received == 0 ? ERROR_INVALID_DATA : GetLastError();
                        ok = FALSE;
                        break;
                    }
                    length += received;
                }
                if (ok && buffer)
                    buffer[length] = 0;
                else if (ok)
                {
                    *errorCode = ERROR_INVALID_DATA;
                    ok = FALSE;
                }
            }
        }
        else
            *errorCode = GetLastError();
    }
    else
        *errorCode = GetLastError();

    if (request)
        WinHttpCloseHandle(request);
    if (connection)
        WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (!ok)
    {
        if (!*errorCode)
            *errorCode = ERROR_INVALID_DATA;
        free(buffer);
        return FALSE;
    }
    *out = buffer;
    *outLength = length;
    return TRUE;
}

static const char *FindJsonField(const char *begin, const char *end, const char *key, char *value, size_t capacity)
{
    char needle[64];
    int needleLength = snprintf(needle, sizeof(needle), "\"%s\"", key);
    if (needleLength <= 0 || (size_t)needleLength >= sizeof(needle))
        return NULL;

    const char *field = begin;
    while (field < end)
    {
        field = strstr(field, needle);
        if (!field || field >= end)
            return NULL;
        const char *cursor = field + needleLength;
        while (cursor < end && (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n'))
            cursor++;
        if (cursor >= end || *cursor++ != ':')
        {
            field++;
            continue;
        }
        while (cursor < end && (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n'))
            cursor++;
        if (cursor >= end || *cursor++ != '"')
            return NULL;

        size_t used = 0;
        while (cursor < end && *cursor != '"')
        {
            if (*cursor == '\\')
            {
                cursor++;
                if (cursor >= end || (*cursor != '\\' && *cursor != '"' && *cursor != '/'))
                    return NULL;
            }
            if (used + 1 >= capacity)
                return NULL;
            value[used++] = *cursor++;
        }
        if (cursor >= end)
            return NULL;
        value[used] = 0;
        return cursor + 1;
    }
    return NULL;
}

static BOOL ParseVersion(const char *value, wchar_t *normalized, size_t capacity, unsigned long parts[3])
{
    const char *cursor = value;
    if (*cursor == 'v' || *cursor == 'V')
        cursor++;

    size_t output = 0;
    for (int i = 0; i < 3; i++)
    {
        if (*cursor < '0' || *cursor > '9')
            return FALSE;
        unsigned long number = 0;
        do
        {
            unsigned int digit = (unsigned int)(*cursor++ - '0');
            if (number > (ULONG_MAX - digit) / 10)
                return FALSE;
            number = number * 10 + digit;
        } while (*cursor >= '0' && *cursor <= '9');
        parts[i] = number;
        if (i < 2)
        {
            if (*cursor++ != '.')
                return FALSE;
        }
        else if (*cursor != 0)
            return FALSE;

        wchar_t digits[16];
        int written = swprintf(digits, sizeof(digits) / sizeof(digits[0]), L"%lu", number);
        if (written <= 0 || output + (size_t)written + (i < 2 ? 1 : 0) >= capacity)
            return FALSE;
        if (i > 0)
            normalized[output++] = L'.';
        memcpy(normalized + output, digits, (size_t)written * sizeof(wchar_t));
        output += (size_t)written;
    }
    normalized[output] = 0;
    return TRUE;
}

static int CompareVersion(const unsigned long left[3], const unsigned long right[3])
{
    for (int i = 0; i < 3; i++)
    {
        if (left[i] != right[i])
            return left[i] > right[i] ? 1 : -1;
    }
    return 0;
}

static BOOL FindInstaller(const char *json, const char *jsonEnd, const wchar_t *version, char *downloadUrl,
                          size_t urlCapacity)
{
    char versionAscii[32], expectedName[64];
    int converted = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, version, -1, versionAscii,
                                        sizeof(versionAscii), NULL, NULL);
    if (!converted)
        return FALSE;
    int nameLength = snprintf(expectedName, sizeof(expectedName), "PromDock_Setup_%s.exe", versionAscii);
    if (nameLength <= 0 || (size_t)nameLength >= sizeof(expectedName))
        return FALSE;

    const char *assetsField = strstr(json, "\"assets\"");
    if (!assetsField || assetsField >= jsonEnd)
        return FALSE;
    const char *array = strchr(assetsField, '[');
    if (!array || array >= jsonEnd)
        return FALSE;
    const char *cursor = array + 1;
    while (cursor < jsonEnd)
    {
        while (cursor < jsonEnd && (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n' ||
                                    *cursor == ','))
            cursor++;
        if (cursor >= jsonEnd || *cursor == ']')
            return FALSE;
        if (*cursor != '{')
        {
            cursor++;
            continue;
        }

        const char *objectStart = cursor++;
        int depth = 1;
        BOOL inString = FALSE, escaped = FALSE;
        while (cursor < jsonEnd && depth > 0)
        {
            char ch = *cursor++;
            if (inString)
            {
                if (escaped)
                    escaped = FALSE;
                else if (ch == '\\')
                    escaped = TRUE;
                else if (ch == '"')
                    inString = FALSE;
            }
            else if (ch == '"')
                inString = TRUE;
            else if (ch == '{')
                depth++;
            else if (ch == '}')
                depth--;
        }
        if (depth != 0)
            return FALSE;

        char name[128], url[1024];
        if (FindJsonField(objectStart, cursor, "name", name, sizeof(name)) &&
            strcmp(name, expectedName) == 0 &&
            FindJsonField(objectStart, cursor, "browser_download_url", url, sizeof(url)))
        {
            static const char prefix[] = "https://github.com/Gr3nja/PromDock/releases/download/";
            if (strncmp(url, prefix, sizeof(prefix) - 1) != 0 || strlen(url) >= urlCapacity)
                return FALSE;
            return CopyString(downloadUrl, urlCapacity, url);
        }
    }
    return FALSE;
}

static BOOL CheckLatestRelease(UpdateResult *result)
{
    char *json = NULL;
    size_t jsonLength = 0;
    DWORD statusCode = 0, errorCode = 0;
    if (!HttpGet(L"api.github.com", L"/repos/Gr3nja/PromDock/releases/latest", UPDATER_MAX_RESPONSE,
                 &json, &jsonLength, &statusCode, &errorCode))
        return FALSE;
    if (statusCode == 404)
    {
        result->status = UPDATE_NO_RELEASE;
        return TRUE;
    }
    if (statusCode != 200 || !json || jsonLength == 0)
    {
        free(json);
        return FALSE;
    }

    char tag[64];
    const char *jsonEnd = json + jsonLength;
    unsigned long latestParts[3], currentParts[3];
    wchar_t latestVersion[32], currentVersion[32];
    BOOL valid = FindJsonField(json, jsonEnd, "tag_name", tag, sizeof(tag)) &&
                 ParseVersion(tag, latestVersion, sizeof(latestVersion) / sizeof(latestVersion[0]), latestParts) &&
                 ParseVersion(PROMDOCK_VERSION, currentVersion,
                              sizeof(currentVersion) / sizeof(currentVersion[0]), currentParts);
    if (!valid)
    {
        free(json);
        return FALSE;
    }

    int compare = CompareVersion(latestParts, currentParts);
    if (compare <= 0)
        result->status = UPDATE_UP_TO_DATE;
    else if (!FindInstaller(json, jsonEnd, latestVersion, result->downloadUrl, sizeof(result->downloadUrl)))
        result->status = UPDATE_NO_INSTALLER;
    else
    {
        result->status = UPDATE_AVAILABLE;
        if (!CopyWideString(result->version, sizeof(result->version) / sizeof(result->version[0]),
                            latestVersion))
        {
            free(json);
            return FALSE;
        }
    }
    free(json);
    return TRUE;
}

static BOOL DownloadInstaller(const char *url, wchar_t *installerPath, size_t pathCapacity,
                              DownloadFailure *failure)
{
    static const char prefix[] = "https://github.com/Gr3nja/PromDock/releases/download/";
    memset(failure, 0, sizeof(*failure));
    if (strncmp(url, prefix, sizeof(prefix) - 1) != 0)
    {
        failure->stage = DOWNLOAD_STAGE_URL;
        failure->winError = ERROR_INVALID_DATA;
        return FALSE;
    }
    const char *relativePath = url + strlen("https://github.com");
    wchar_t requestPath[1024];
    int pathLength = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, relativePath, -1, requestPath,
                                         sizeof(requestPath) / sizeof(requestPath[0]));
    if (!pathLength)
    {
        failure->stage = DOWNLOAD_STAGE_URL;
        failure->winError = GetLastError();
        return FALSE;
    }

    char *data = NULL;
    size_t dataLength = 0;
    DWORD statusCode = 0, errorCode = 0;
    if (!HttpGet(L"github.com", requestPath, UPDATER_MAX_INSTALLER, &data, &dataLength, &statusCode, &errorCode))
    {
        failure->stage = DOWNLOAD_STAGE_REQUEST;
        failure->winError = errorCode;
        free(data);
        return FALSE;
    }
    if (statusCode != 200)
    {
        failure->stage = DOWNLOAD_STAGE_HTTP;
        failure->httpStatus = statusCode;
        free(data);
        return FALSE;
    }
    if (dataLength < 2 || data[0] != 'M' || data[1] != 'Z')
    {
        failure->stage = DOWNLOAD_STAGE_VERIFY;
        failure->winError = ERROR_BAD_EXE_FORMAT;
        free(data);
        return FALSE;
    }

    wchar_t tempDirectory[MAX_PATH], tempPath[MAX_PATH];
    DWORD tempLength = GetTempPathW((DWORD)(sizeof(tempDirectory) / sizeof(tempDirectory[0])), tempDirectory);
    if (!tempLength || tempLength >= sizeof(tempDirectory) / sizeof(tempDirectory[0]))
    {
        failure->stage = DOWNLOAD_STAGE_TEMP_PATH;
        failure->winError = tempLength ? ERROR_INSUFFICIENT_BUFFER : GetLastError();
        free(data);
        return FALSE;
    }
    if (!GetTempFileNameW(tempDirectory, L"pdu", 0, tempPath))
    {
        failure->stage = DOWNLOAD_STAGE_TEMP_PATH;
        failure->winError = GetLastError();
        free(data);
        return FALSE;
    }
    HANDLE file = CreateFileW(tempPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        failure->stage = DOWNLOAD_STAGE_TEMP_FILE;
        failure->winError = GetLastError();
        DeleteFileW(tempPath);
        free(data);
        return FALSE;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(file, data, (DWORD)dataLength, &written, NULL);
    DWORD fileError = ok ? (written == dataLength ? 0 : ERROR_WRITE_FAULT) : GetLastError();
    if (ok && written == dataLength)
    {
        ok = FlushFileBuffers(file);
        if (!ok)
            fileError = GetLastError();
    }
    CloseHandle(file);
    free(data);
    if (!ok)
    {
        failure->stage = DOWNLOAD_STAGE_WRITE;
        failure->winError = fileError;
        DeleteFileW(tempPath);
        return FALSE;
    }

    wchar_t exePath[MAX_PATH];
    if (!CopyWideString(exePath, sizeof(exePath) / sizeof(exePath[0]), tempPath))
    {
        failure->stage = DOWNLOAD_STAGE_TEMP_PATH;
        failure->winError = ERROR_INSUFFICIENT_BUFFER;
        DeleteFileW(tempPath);
        return FALSE;
    }
    wchar_t *extension = wcsrchr(exePath, L'.');
    if (!extension || (size_t)(extension - exePath) + 5 >= pathCapacity)
    {
        failure->stage = DOWNLOAD_STAGE_TEMP_PATH;
        failure->winError = ERROR_INSUFFICIENT_BUFFER;
        DeleteFileW(tempPath);
        return FALSE;
    }
    memcpy(extension, L".exe", sizeof(L".exe"));
    if (!MoveFileExW(tempPath, exePath, MOVEFILE_REPLACE_EXISTING))
    {
        failure->stage = DOWNLOAD_STAGE_RENAME;
        failure->winError = GetLastError();
        DeleteFileW(tempPath);
        return FALSE;
    }
    if (!CopyWideString(installerPath, pathCapacity, exePath))
    {
        failure->stage = DOWNLOAD_STAGE_TEMP_PATH;
        failure->winError = ERROR_INSUFFICIENT_BUFFER;
        DeleteFileW(exePath);
        return FALSE;
    }
    return TRUE;
}

static DWORD WINAPI UpdateWorker(void *parameter)
{
    UpdateTask *task = (UpdateTask *)parameter;
    UpdateResult *result = (UpdateResult *)calloc(1, sizeof(*result));
    if (!result)
    {
        InterlockedExchange(&g_updateBusy, 0);
        free(task);
        return 0;
    }
    result->automatic = task->automatic;
    if (!task->downloading)
    {
        if (!CheckLatestRelease(result))
            result->status = UPDATE_CHECK_ERROR;
        else
            SaveLastCheckMinute();
    }
    else
    {
        wchar_t tempPath[MAX_PATH];
        if (DownloadInstaller(task->downloadUrl, tempPath, sizeof(tempPath) / sizeof(tempPath[0]),
                              &result->downloadFailure))
        {
            SHELLEXECUTEINFOW execute;
            memset(&execute, 0, sizeof(execute));
            execute.cbSize = sizeof(execute);
            execute.fMask = SEE_MASK_NOCLOSEPROCESS;
            execute.lpVerb = L"open";
            execute.lpFile = tempPath;
            execute.nShow = SW_SHOWNORMAL;
            if (ShellExecuteExW(&execute))
            {
                if (execute.hProcess)
                    CloseHandle(execute.hProcess);
                MoveFileExW(tempPath, NULL, MOVEFILE_DELAY_UNTIL_REBOOT);
                result->status = UPDATE_STARTED;
            }
            else
            {
                DeleteFileW(tempPath);
                result->status = UPDATE_LAUNCH_ERROR;
            }
        }
        else
            result->status = UPDATE_DOWNLOAD_ERROR;
    }
    if (!CopyDownloadTaskValues(result, task))
        result->status = UPDATE_DOWNLOAD_ERROR;
    PostResult(task->owner, result);
    free(task);
    return 0;
}

static BOOL StartWorker(HWND owner, BOOL automatic, BOOL downloading, const wchar_t *version, const char *url)
{
    UpdateTask *task = (UpdateTask *)calloc(1, sizeof(*task));
    if (!task)
        return FALSE;
    task->owner = owner;
    task->automatic = automatic;
    task->downloading = downloading;
    if (version)
    {
        if (!CopyWideString(task->version, sizeof(task->version) / sizeof(task->version[0]), version))
        {
            free(task);
            return FALSE;
        }
    }
    if (url)
    {
        if (!CopyString(task->downloadUrl, sizeof(task->downloadUrl), url))
        {
            free(task);
            return FALSE;
        }
    }
    HANDLE thread = CreateThread(NULL, 0, UpdateWorker, task, 0, NULL);
    if (!thread)
    {
        free(task);
        return FALSE;
    }
    CloseHandle(thread);
    return TRUE;
}

static void ShowUpdateMessage(HWND owner, const UpdateResult *result)
{
    const wchar_t *text = NULL;
    wchar_t detail[512];
    UINT type = MB_OK | MB_ICONINFORMATION;
    switch (result->status)
    {
    case UPDATE_NO_RELEASE:
        text = L"GitHub Releases に公開済みのアップデートはありません。";
        break;
    case UPDATE_UP_TO_DATE:
        text = L"PromDock は最新バージョンです。";
        break;
    case UPDATE_NO_INSTALLER:
        text = L"新しいバージョンはありますが、インストーラーが公開されていません。";
        type = MB_OK | MB_ICONWARNING;
        break;
    case UPDATE_CHECK_ERROR:
        text = L"アップデートを確認できませんでした。ネットワーク接続を確認してください。";
        type = MB_OK | MB_ICONWARNING;
        break;
    case UPDATE_DOWNLOAD_ERROR:
    {
        const wchar_t *stage = L"不明";
        switch (result->downloadFailure.stage)
        {
        case DOWNLOAD_STAGE_URL:
            stage = L"URL の確認";
            break;
        case DOWNLOAD_STAGE_REQUEST:
            stage = L"ネットワーク通信";
            break;
        case DOWNLOAD_STAGE_HTTP:
            stage = L"HTTP 応答";
            break;
        case DOWNLOAD_STAGE_VERIFY:
            stage = L"ダウンロードデータの検証";
            break;
        case DOWNLOAD_STAGE_TEMP_PATH:
            stage = L"一時フォルダーの準備";
            break;
        case DOWNLOAD_STAGE_TEMP_FILE:
            stage = L"一時ファイルの作成";
            break;
        case DOWNLOAD_STAGE_WRITE:
            stage = L"一時ファイルへの書き込み";
            break;
        case DOWNLOAD_STAGE_RENAME:
            stage = L"実行ファイル名への変更";
            break;
        default:
            break;
        }
        Locale_Snwprintf(detail, sizeof(detail) / sizeof(detail[0]),
                         L"アップデートのダウンロードに失敗しました。\n処理段階: %s\nHTTP ステータス: %lu\nWindows エラー: %lu\nこの情報をサポートにお知らせください。",
                         Locale_Translate(stage), (unsigned long)result->downloadFailure.httpStatus,
                         (unsigned long)result->downloadFailure.winError);
        text = detail;
        type = MB_OK | MB_ICONWARNING;
        break;
    }
    case UPDATE_LAUNCH_ERROR:
        text = L"ダウンロードしたインストーラーを起動できませんでした。";
        type = MB_OK | MB_ICONWARNING;
        break;
    case UPDATE_STARTED:
        text = L"インストーラーを起動しました。画面の案内に従って更新してください。";
        break;
    default:
        return;
    }
    Locale_MessageBoxW(owner, text, L"アップデート", type);
}

void Updater_CheckOnStartup(HWND owner)
{
    if (!owner)
        return;
    g_timerOwner = owner;
    ResetPeriodicTimer();
    if (StartupCheckDue() && InterlockedCompareExchange(&g_updateBusy, 1, 0) == 0 &&
        !StartWorker(owner, TRUE, FALSE, NULL, NULL))
        InterlockedExchange(&g_updateBusy, 0);
}

BOOL Updater_CheckNow(HWND owner)
{
    if (!owner || InterlockedCompareExchange(&g_updateBusy, 1, 0) != 0)
        return FALSE;
    if (!StartWorker(owner, FALSE, FALSE, NULL, NULL))
    {
        InterlockedExchange(&g_updateBusy, 0);
        return FALSE;
    }
    return TRUE;
}

BOOL Updater_HandleMessage(HWND owner, UINT message, WPARAM wParam, LPARAM param)
{
    if (message == WM_TIMER && wParam == UPDATER_TIMER)
    {
        if (StartupCheckDue())
        {
            SetTimer(owner, UPDATER_TIMER, UPDATER_CHECK_INTERVAL_MS, NULL);
            if (InterlockedCompareExchange(&g_updateBusy, 1, 0) == 0 &&
                !StartWorker(owner, TRUE, FALSE, NULL, NULL))
                InterlockedExchange(&g_updateBusy, 0);
        }
        else
            ResetPeriodicTimer();
        return TRUE;
    }
    if (message != UPDATER_MESSAGE)
        return FALSE;
    UpdateResult *result = (UpdateResult *)param;
    if (!result)
    {
        InterlockedExchange(&g_updateBusy, 0);
        return TRUE;
    }

    if (result->status == UPDATE_AVAILABLE)
    {
        wchar_t prompt[256];
        Locale_Snwprintf(prompt, sizeof(prompt) / sizeof(prompt[0]),
                         L"新しいバージョン %s が公開されています (現在: %s)。アップデートしますか？",
                         result->version, PROMDOCK_VERSION_W);
        HWND dialogOwner = IsWindowVisible(owner) ? owner : NULL;
        int answer = Locale_MessageBoxW(dialogOwner, prompt, L"アップデート",
                                        MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND);
        if (answer == IDYES)
        {
            if (!StartWorker(owner, result->automatic, TRUE, result->version, result->downloadUrl))
            {
                InterlockedExchange(&g_updateBusy, 0);
                Locale_MessageBoxW(dialogOwner, L"アップデートを開始できませんでした。", L"アップデート",
                                   MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
            }
        }
        else
            InterlockedExchange(&g_updateBusy, 0);
    }
    else
    {
        InterlockedExchange(&g_updateBusy, 0);
        if (!result->automatic || result->status == UPDATE_DOWNLOAD_ERROR ||
            result->status == UPDATE_LAUNCH_ERROR)
            ShowUpdateMessage(IsWindowVisible(owner) ? owner : NULL, result);
    }

    if (result->status <= UPDATE_AVAILABLE)
        ResetPeriodicTimer();
    free(result);
    return TRUE;
}
