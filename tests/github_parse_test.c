#include <stdio.h>
#include <string.h>
#include "../src/github_parse.h"

int main(void)
{
    const char *json =
        "{\"full_name\":\"Gr3nja/PromDock\",\"description\":\"PromDock \\u30c7\\u30b9\\u30af\\u30c8\\u30c3\\u30d7\","
        "\"language\":\"C\",\"html_url\":\"https://github.com/Gr3nja/PromDock\","
        "\"updated_at\":\"2026-12-11T12:00:00Z\",\"stargazers_count\":42,"
        "\"forks_count\":7,\"open_issues_count\":3}";
    GitHubParsedData data;

    if (!GitHubParseRepositoryJson(json, &data))
        return 1;
    if (strcmp(data.fullName, "Gr3nja/PromDock") != 0 ||
        strcmp(data.description, "PromDock \xe3\x83\x87\xe3\x82\xb9\xe3\x82\xaf\xe3\x83\x88\xe3\x83\x83\xe3\x83\x97") != 0 ||
        strcmp(data.language, "C") != 0 ||
        strcmp(data.htmlUrl, "https://github.com/Gr3nja/PromDock") != 0 ||
        strcmp(data.updatedAt, "2026-12-11T12:00:00Z") != 0 ||
        data.stars != 42 || data.forks != 7 || data.issues != 3)
        return 2;
    if (GitHubParseRepositoryJson("{\"description\":\"missing name\"}", &data))
        return 3;

    const char *contributions =
        "<td data-date=\"2026-12-01\" data-level=\"0\"></td>"
        "<td data-date=\"2026-12-02\" data-level=\"2\"></td>"
        "<td data-date=\"2026-12-03\" data-level=\"4\"></td>";
    GitHubContributionData graph;
    if (!GitHubParseContributionHtml(contributions, &graph) ||
        graph.count != 3 || graph.level[0] != 0 ||
        graph.level[1] != 2 || graph.level[2] != 4)
        return 4;
    if (GitHubParseContributionHtml("<td data-date=\"2026-12-01\"></td>", &graph))
        return 5;
    return 0;
}
