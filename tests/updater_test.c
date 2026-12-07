#include "../src/updater.c"

int main(void)
{
    UpdateResult result = {0};
    UpdateTask task = {0};
    const char *url = "https://github.com/Gr3nja/PromDock/releases/download/v1.3.22/PromDock_Setup_1.3.22.exe";

    if (!CopyWideString(result.version, sizeof(result.version) / sizeof(result.version[0]), L"1.3.22") ||
        !CopyString(result.downloadUrl, sizeof(result.downloadUrl), url) ||
        !CopyDownloadTaskValues(&result, &task))
        return 1;
    if (wcscmp(result.version, L"1.3.22") != 0 || strcmp(result.downloadUrl, url) != 0)
        return 2;

    task.downloading = TRUE;
    if (!CopyWideString(task.version, sizeof(task.version) / sizeof(task.version[0]), L"1.3.23") ||
        !CopyString(task.downloadUrl, sizeof(task.downloadUrl),
                    "https://github.com/Gr3nja/PromDock/releases/download/v1.3.23/PromDock_Setup_1.3.23.exe") ||
        !CopyDownloadTaskValues(&result, &task))
        return 3;
    if (wcscmp(result.version, L"1.3.23") != 0 ||
        strcmp(result.downloadUrl,
               "https://github.com/Gr3nja/PromDock/releases/download/v1.3.23/PromDock_Setup_1.3.23.exe") != 0)
        return 4;

    return 0;
}
