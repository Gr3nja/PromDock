#include "../src/updater.c"

int main(void)
{
    UpdateResult result = {0};
    UpdateTask task = {0};
    const char *url = "https://github.com/Gr3nja/PromDock/releases/download/v1.3.20/PromDock_Setup_1.3.20.exe";

    if (!CopyWideString(result.version, sizeof(result.version) / sizeof(result.version[0]), L"1.3.20") ||
        !CopyString(result.downloadUrl, sizeof(result.downloadUrl), url) ||
        !CopyDownloadTaskValues(&result, &task))
        return 1;
    if (wcscmp(result.version, L"1.3.20") != 0 || strcmp(result.downloadUrl, url) != 0)
        return 2;

    task.downloading = TRUE;
    if (!CopyWideString(task.version, sizeof(task.version) / sizeof(task.version[0]), L"1.3.21") ||
        !CopyString(task.downloadUrl, sizeof(task.downloadUrl),
                    "https://github.com/Gr3nja/PromDock/releases/download/v1.3.21/PromDock_Setup_1.3.21.exe") ||
        !CopyDownloadTaskValues(&result, &task))
        return 3;
    if (wcscmp(result.version, L"1.3.21") != 0 ||
        strcmp(result.downloadUrl,
               "https://github.com/Gr3nja/PromDock/releases/download/v1.3.21/PromDock_Setup_1.3.21.exe") != 0)
        return 4;

    return 0;
}
